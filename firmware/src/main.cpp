#include <Arduino.h>
#include <SPI.h>
#include <Preferences.h>
#include <esp_arduino_version.h>
#include <esp_sleep.h>
#include <esp_timer.h>
#if __has_include("driver/pulse_cnt.h")   // pulse counter: new API (core 3+), old one on core 2
#include "driver/pulse_cnt.h"
#define PCNT_NEW 1
#else
#include "driver/pcnt.h"
#define PCNT_NEW 0
#endif

// Firmware for the component tester (bring-up + first measurements).
// Two ways to control it, same commands and the same JSON answers:
//   USB:   tester-ui.html (Web Serial in Chrome/Edge), one command per line
//   Wi-Fi: join the network "Tester" with a phone - the control page opens by itself
//          (otherwise http://192.168.4.1/). The page calls GET /api?c=<command>.
// Pin map: docs/hardware.md, safety rules: docs/firmware.md (repo).
//
// Commands:
//   hello              firmware version, relay list, calibration
//   status             VBAT, USB, buttons, LED, relay states (+ Wi-Fi phone signal)
//   measure            automatic: resistor, capacitor, diode/LED, transistor (BJT/MOSFET) or open
//   measure d          diode test: Vf at ~2 mA and ~0.2 mA (anode on T1)
//   measure t          transistor test: base/gate on T3
//   measure z          24 V test: voltage at ~5.7 mA (Zener, blue/white LED, MOSFET/IGBT
//                      threshold with gate + drain on K). Only on explicit request.
//   measure r          regulator test (78Lxx): IN on 1 (24 V source), GND on 2, OUT on 3
//                      read through T3's own sense divider. Only on explicit request.
//   measure k          TL431 reference: K on 1 (24 V source), A on 2, REF on 3 (drive sweep)
//   measure p          potentiometer / trimmer: ends on 1 and 2, wiper on 3
//   zero open          calibration with empty terminals (leakage for > 1 MOhm, and the node
//                      capacitance for small capacitors: charge-area method, LC if it runs)
//   zero short         calibration with T1-T2 shorted (contact resistance)
//   lc                 LC oscillator check: FREQ_IN level/edges, f0, f1 (C21), C0, L2
//   trace <0|1>        debug: print every sampling run (range, first/last samples, crossings)
//   relay <1-5> <0|1>  switch one relay (interlocks in setRelay)
//   alloff             all relays off
//   led <0|1>          status LED (it is also on while any relay is on)
//   term               terminal check (50 ms on T1-T3)
//   selftest           ADS1220 + REF5025 self-test
//   bat                battery state: voltage, internal resistance, curve, calibration progress
//   bat rint           measure the battery's internal resistance (K2 coil as a known load)
//   bat dmm <volts>    battery voltage measured with a multimeter -> ADC correction
//   bat start          record the discharge curve (full cell, USB unplugged, runs until empty)
//   bat stop           cancel the recording
//   bat default        forget the learned curve
//   bat rebuild        build the curve again from the saved recording
//   wifi               Wi-Fi state: own network (AP) and the home network (station)
//   wifi scan          list the networks in range
//   wifi join <ssid hex> <password hex>   join a home network (saved in NVS, reconnects by itself)
//   wifi forget        leave the home network and forget it
// BTN2 on the board switches all relays off.

#define FW_VERSION "tester 0.9"

// ---------- Wi-Fi settings ----------
#define ENABLE_WIFI 1                        // 0 = USB only (no radio at all)
const char *AP_SSID = "Tester";              // the tester's own network
const char *AP_PASS = "tester123";           // 8+ characters; anyone with it can switch relays
#define TX_POWER WIFI_POWER_8_5dBm           // plenty for a phone a few metres away, smaller supply spikes
// The tester can also join a home Wi-Fi (set from the page, saved in NVS): then the page is at
// http://tester.local/ or the IP the router gave it, from any device on that network, and the
// phone/laptop keeps its internet. The own network "Tester" stays on in parallel (AP + station).
// Anyone on that network can then switch relays: only on a network you trust.
const char *MDNS_NAME = "tester";

#if ENABLE_WIFI
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <esp_wifi.h>
#include <ESPmDNS.h>
#include "page.h"
WebServer server(80);
DNSServer dns;   // answers every name with the tester's address -> phone opens the page by itself
#endif

// ---------- pins ----------
const int LED_STAT   = 3;   // LED1, on when HIGH
const int BTN1       = 0;   // SW2 (also BOOT), active LOW, pull-up R31
const int BTN2       = 39;  // SW4, active HIGH, external 100k pull-down
const int VBAT_SENSE = 6;   // VBAT through 100k/100k
const int VBUS_DET   = 7;   // USB 5 V through 100k/100k
const int ADC_T[3]   = {1, 2, 9};   // sense taps of T1, T2, T3 (1:168)

const int PIN_SCLK   = 11;  // ADS1220
const int PIN_MISO   = 12;
const int PIN_MOSI   = 14;
const int PIN_ADC_CS = 13;
const int PIN_DRDY   = 10;

// ---------- relays ----------
struct Relay {
  const char* name;
  int pin;
  const char* action;
};

enum { R_ISO1, R_ISO2, R_ISO3, R_BAT1, R_K2, N_RELAYS };

const Relay RELAYS[N_RELAYS] = {
  {"K_ISO1", 42, "T1 -> measuring core (MSR_1)"},
  {"K_ISO2", 40, "T2 -> measuring ground (MSR_2)"},
  {"K_ISO3", 38, "T3 -> base/gate drive (CORE_3)"},
  {"K_BAT1", 45, "T1 -> battery load (AO3400A + 1 ohm)"},
  {"K2",     18, "T1 path -> 24 V current source"},
};

// Other outputs that stay off in this firmware
const int SAFE_LOW[] = {
  47,  // EN_BOOST -> 24 V boost off
  35,  // PWM_1    -> battery load MOSFET off
  36,  // CCAL_EN  -> LC calibration capacitor off
   5,  // MUX_EN   -> TMUX1108 off
   4,  // PWM_B    -> base drive 0 V
};

const uint32_t RELAY_MAX_MS = 10000;  // coils sit on VBAT (140 % at 4.2 V): auto-off
const float DIVIDER    = 167.7;       // terminal divider 503k / 3k
const float TERM_LIMIT = 0.2;         // V on a terminal (firmware rule 3)

bool relayOn[N_RELAYS] = {false};
uint32_t relayOnAt[N_RELAYS] = {0};
bool ledManual = false;

// ---------- output ----------
// Command answers go to `out`: Serial normally, a text buffer while a Wi-Fi request is handled.
Print* out = &Serial;

class TextBuffer : public Print {
 public:
  String s;
  TextBuffer() { s.reserve(768); }
  size_t write(uint8_t c) override { s += (char)c; return 1; }
};

// Events (relay auto-off, buttons) go to USB at once and into a small log
// that Wi-Fi clients pick up with their next request.
const int EV_N = 8;
struct Event { uint32_t id; char msg[64]; };
Event evLog[EV_N];
uint32_t evNext = 1;

Preferences prefs;    // NVS in the ESP32 flash: calibration values survive power-off and reflashing

// ---------- small helpers ----------
float batVfac = 1.0;  // multimeter correction of the VBAT reading (bat dmm)

// Battery voltage at the connector: 100k / 100k divider on VBAT_SENSE, n ADC readings
float readVbatRaw(int n) {
  uint32_t sum = 0;
  for (int i = 0; i < n; i++) sum += analogReadMilliVolts(VBAT_SENSE);
  return (float)sum / n * 2 / 1000.0f * batVfac;
}

float readVbat() { return readVbatRaw(8); }

bool usbPresent() {
  return analogReadMilliVolts(VBUS_DET) > 1500;   // 5 V -> 2.5 V at the pin
}

void sendErr(const char* cmd, const char* msg) {
  out->printf("{\"t\":\"err\",\"cmd\":\"%s\",\"msg\":\"%s\"}\n", cmd, msg);
}

void sendEvent(const char* msg) {
  Serial.printf("{\"t\":\"event\",\"msg\":\"%s\"}\n", msg);
  Event& e = evLog[evNext % EV_N];
  e.id = evNext++;
  strlcpy(e.msg, msg, sizeof(e.msg));
}

void printEventsSince(Print& p, uint32_t since) {
  uint32_t first = evNext > (uint32_t)EV_N ? evNext - EV_N : 1;
  if (since + 1 > first) first = since + 1;
  for (uint32_t id = first; id < evNext; id++) {
    const Event& e = evLog[id % EV_N];
    p.printf("{\"t\":\"event\",\"id\":%lu,\"msg\":\"%s\"}\n", (unsigned long)e.id, e.msg);
  }
}

void relayWrite(int i, bool on) {
  digitalWrite(RELAYS[i].pin, on ? HIGH : LOW);
  if (on && !relayOn[i]) relayOnAt[i] = millis();
  relayOn[i] = on;
}

bool anyRelayOn() {
  for (int i = 0; i < N_RELAYS; i++) if (relayOn[i]) return true;
  return false;
}

void allRelaysOff() {
  // T1/T3 leave the core before T2's ground goes; K2 last, when K_ISO1 is already open
  const int order[] = {R_ISO1, R_ISO3, R_BAT1, R_ISO2, R_K2};
  for (int i : order) relayWrite(i, false);
}

// ======================================================================
// ---------- battery: load compensation, internal resistance, learned discharge curve ----------
// ======================================================================
// Cell: 503440 Li-Po, 600 mAh, 3.7 V. The percentage comes from the cell's resting voltage:
//   U_rest = U_measured + I_load * R_int
// I_load = ESP32 + Wi-Fi (estimate) + relay coils (VBAT / 64.3 ohm each) + 24 V boost.
// R_int is measured with K2's coil as a known load step. The discharge curve is recorded once
// (bat start) from full until the tester switches itself off, and finalized at the next boot.
// Everything is kept in NVS (Preferences, namespace "tester").

const float BAT_MAH = 600;         // nominal capacity (only for the time estimate before a recording)
const float R_COIL = 67.0;         // HFD3/3-SR coil 64.3 ohm + 2N7002K on-resistance
const float I_BASE = 0.10;         // ESP32-S3 + Wi-Fi access point, A (estimate)
const float I_BOOST = 0.035;       // MT3608 making 24 V for the 5.7 mA source, A
const int PIN_BOOST = 47;          // EN_BOOST
const float CAL_END_V = 3.60;      // a recording counts as finished if its last point is below this
const float BAT_CUTOFF = 3.30;     // resting voltage = 0 %: below it the tester sleeps (protects the cell)
const float BAT_WAKE = 3.45;       // after that it only starts again above this, or with USB
const float I_CHG = 0.40;          // TP4056 charge current: 1200 V / R_PROG 3 kOhm
const float BAT_Q = 570;           // usable mAh between the 3.30 V cutoff and full (600 mAh cell)
const float V_CV = 4.17;           // terminal voltage where the TP4056 has reached 4.2 V (constant voltage)

// Typical 1S Li-Po curve, mV at 0, 5, 10 ... 100 % (used until a curve is recorded)
const uint16_t BAT_DEFAULT[21] = {3270, 3610, 3690, 3710, 3730, 3750, 3770, 3790, 3800, 3820, 3840,
                                  3850, 3870, 3910, 3950, 3980, 4020, 4080, 4110, 4150, 4200};
uint16_t batCurve[21];
bool batLearned = false;
uint16_t batRuntimeMin = 0;        // how long the recorded run lasted (with Wi-Fi on)
float batRint = 0.25;              // ohm (connector + protection + cell)
bool batRintMeasured = false;
float vbatAvg = 0;                 // smoothed resting voltage
uint32_t lastLoadMs = 0;           // last time relays / the boost were on

// Discharge recording: one point per minute, 30 points per NVS key ("c0", "c1", ...)
const int CAL_CHUNK = 30, CAL_MAX = 720;   // 12 h max
bool calRunning = false;
uint16_t calN = 0;
uint16_t calBuf[CAL_CHUNK];
uint32_t calLastMs = 0;

float loadCurrent(float v) {
  float i = I_BASE;
  for (int k = 0; k < N_RELAYS; k++) if (relayOn[k]) i += v / R_COIL;
  if (digitalRead(PIN_BOOST) == HIGH) i += I_BOOST;
  return i;
}

// Wi-Fi transmit bursts disturb single readings: median of 9 short averages
float readVbatRobust() {
  float m[9];
  for (int k = 0; k < 9; k++) {
    m[k] = readVbatRaw(32);
    delay(2);
  }
  for (int a = 1; a < 9; a++)
    for (int b = a; b > 0 && m[b] < m[b - 1]; b--) { float t = m[b]; m[b] = m[b - 1]; m[b - 1] = t; }
  return m[4];
}

float restVoltage(float v) { return v + loadCurrent(v) * batRint; }

void updateVbat() {
  if (anyRelayOn() || digitalRead(PIN_BOOST) == HIGH) lastLoadMs = millis();
  // after a measurement the cell needs a few seconds to recover: hold the value meanwhile
  if (vbatAvg > 0 && millis() - lastLoadMs < 10000) return;
  float v = restVoltage(readVbatRaw(16));
  vbatAvg = vbatAvg == 0 ? v : vbatAvg + 0.1f * (v - vbatAvg);
}

int batteryPercent(float v) {
  const uint16_t* V = batLearned ? batCurve : BAT_DEFAULT;
  if (v <= BAT_CUTOFF) return 0;
  float mv = v * 1000;
  if (mv <= V[0]) return 0;
  if (mv >= V[20]) return 100;
  int i = 1;
  while (mv >= V[i]) i++;
  return (int)roundf(5 * (i - 1 + (mv - V[i - 1]) / (float)(V[i] - V[i - 1])));
}

// Minutes left at the normal load (Wi-Fi on): recorded run time, else an estimate from 600 mAh
int batteryMinutesLeft(int pct) {
  float full = batLearned ? batRuntimeMin : BAT_MAH / (I_BASE * 1000) * 60 * 0.9f;
  return (int)(full * pct / 100);
}

// Internal resistance from a known load step: K2's coil switched on and off 4 times.
// K2 only moves MSR_1 behind the open K_ISO1, so nothing reaches the terminals (rule 7).
const char* measureRint() {
  if (usbPresent()) return "unplug USB first (the charger feeds the board)";
  if (anyRelayOn()) return "relays are in use";
  float dv = 0, di = 0;
  for (int k = 0; k < 4; k++) {
    delay(40);
    float v0 = readVbatRobust();
    relayWrite(R_K2, true);
    delay(40);                       // coil current and the 100 nF on VBAT_SENSE settle
    float v1 = readVbatRobust();
    relayWrite(R_K2, false);
    dv += v0 - v1;
    di += v1 / R_COIL;
  }
  float r = dv / di;
  if (!(r > 0.03f && r < 1.5f)) return "reading too noisy, try again";
  batRint = r;
  batRintMeasured = true;
  prefs.putFloat("rint", batRint);
  return nullptr;
}

// ---- discharge recording ----
void calSave() {
  int chunk = (calN - 1) / CAL_CHUNK;
  int count = (calN - 1) % CAL_CHUNK + 1;
  char key[6];
  snprintf(key, sizeof(key), "c%d", chunk);
  prefs.putBytes(key, calBuf, count * sizeof(uint16_t));
  prefs.putUShort("caln", calN);
}

void calAdd(uint16_t mv) {
  int idx = calN % CAL_CHUNK;
  if (idx == 0) memset(calBuf, 0, sizeof(calBuf));
  calBuf[idx] = mv;
  calN++;
  calSave();
}

// Loads the unfinished chunk back after a reboot; returns the last point (mV)
uint16_t calLoadTail() {
  memset(calBuf, 0, sizeof(calBuf));
  if (calN == 0) return 0;
  int chunk = (calN - 1) / CAL_CHUNK;
  int count = (calN - 1) % CAL_CHUNK + 1;
  char key[6];
  snprintf(key, sizeof(key), "c%d", chunk);
  prefs.getBytes(key, calBuf, count * sizeof(uint16_t));
  return calBuf[count - 1];
}

void calEnd() {
  calRunning = false;
  prefs.putBool("calrun", false);
}

// Turns the recorded points into the 21-point curve. Current is nearly constant (linear LDO),
// so time left = charge left: point k sits where (100 - 5k) % of the run time has passed.
bool calFinalize() {
  static uint16_t s[CAL_MAX];
  int n = calN;
  if (n < 60) return false;
  for (int c = 0; c * CAL_CHUNK < n; c++) {
    char key[6];
    snprintf(key, sizeof(key), "c%d", c);
    int count = min(CAL_CHUNK, n - c * CAL_CHUNK);
    prefs.getBytes(key, s + c * CAL_CHUNK, count * sizeof(uint16_t));
  }
  // a multimeter correction saved after the recording scales its points the same way
  float scale = batVfac / prefs.getFloat("calvfac", batVfac);
  if (fabsf(scale - 1) > 1e-4f)
    for (int i = 0; i < n; i++) s[i] = (uint16_t)(s[i] * scale + 0.5f);
  // 0 % = where the cell reached the cutoff. The run may have gone on lower (the ESP32 keeps
  // running down to ~3.0 V); that tail is cut off, since the tester now sleeps at the cutoff.
  for (int i = 2; i < n - 2; i++) {
    float avg = (s[i - 2] + s[i - 1] + s[i] + s[i + 1] + s[i + 2]) / 5.0f;
    if (avg < BAT_CUTOFF * 1000) { n = i; break; }
  }
  if (n < 60) return false;
  uint16_t curve[21];
  for (int k = 0; k <= 20; k++) {
    float pos = (1 - k / 20.0f) * (n - 1);       // 100 % = first point, 0 % = last point
    int i = (int)pos;
    // average of 5 points around it (smooths ADC noise and Wi-Fi bursts)
    float sum = 0;
    int cnt = 0;
    for (int j = i - 2; j <= i + 2; j++) if (j >= 0 && j < n) { sum += s[j]; cnt++; }
    curve[k] = (uint16_t)(sum / cnt);
  }
  for (int k = 1; k <= 20; k++) if (curve[k] <= curve[k - 1]) curve[k] = curve[k - 1] + 1;   // rising
  memcpy(batCurve, curve, sizeof(curve));
  batLearned = true;
  batRuntimeMin = n;
  prefs.putBytes("curve", batCurve, sizeof(batCurve));
  prefs.putUShort("runmin", batRuntimeMin);
  prefs.putUChar("curvev", 2);       // built with the cutoff (older firmware did not trim)
  calEnd();
  return true;
}

// Empty cell: everything off, deep sleep, look again every minute (charger plugged in?)
void batterySleep() {
  allRelaysOff();
  digitalWrite(5, LOW);              // MUX_EN
  digitalWrite(PIN_BOOST, LOW);
  digitalWrite(35, LOW);             // load MOSFET
  esp_sleep_enable_timer_wakeup(60ULL * 1000000ULL);
  esp_deep_sleep_start();
}

// Called from loop: resting voltage below the cutoff for 30 s (and no charger) -> 0 %, sleep
void batteryGuard() {
  static uint32_t lowSince = 0;
  if (usbPresent() || vbatAvg <= 0 || vbatAvg >= BAT_CUTOFF) { lowSince = 0; return; }
  if (!lowSince) { lowSince = millis(); return; }
  if (millis() - lowSince < 30000) return;
  if (calRunning) calFinalize();     // a recording ends here: this is the 0 % point
  batterySleep();
}

// ---- percentage while charging ----
// The charger lifts the voltage, so while USB is in the percentage is counted instead:
//   constant current (until ~4.2 V):  + (I_CHG - tester load) * time / BAT_Q
//   constant voltage (at 4.2 V):      the rest up to 100 % with a falling current,
//                                     % = 100 - gap * exp(-t / tau), tau = gap * BAT_Q / I_net
// It starts from the real (battery-only) percentage at the moment USB was plugged in.
float socCount = -1;               // counted % while charging
float pctShown = -1;               // what the page shows (smoothed)
bool wasUsb = false;
bool inCV = false;
uint32_t cvStartMs = 0;
float socCvStart = 0, tauCvH = 0.5f;
uint32_t unplugMs = 0, lastTickMs = 0;
int savedSoc = -1;

void saveSoc(float pct) {          // survives power-off: start value for charging after a restart
  int p = (int)roundf(pct);
  if (p != savedSoc) {
    savedSoc = p;
    prefs.putUChar("soc", (uint8_t)constrain(p, 0, 100));
  }
}

void startCount(float pct) {
  socCount = constrain(pct, 0.0f, 100.0f);
  inCV = false;
}

void batteryTick() {
  uint32_t now = millis();
  float dtH = lastTickMs ? (now - lastTickMs) / 3600000.0f : 0;
  lastTickMs = now;
  bool usb = usbPresent();
  if (usb && !wasUsb) startCount(vbatAvg > 0 ? batteryPercent(vbatAvg) : savedSoc);   // just plugged in
  if (!usb && wasUsb) unplugMs = now ? now : 1;                                        // just unplugged
  wasUsb = usb;

  float target;
  if (usb) {
    float vt = readVbatRaw(16);    // terminal voltage, lifted by the charger
    float iNet = I_CHG - loadCurrent(vt);
    if (!inCV && vt >= V_CV) {     // charger now holds 4.2 V: the current tapers off
      inCV = true;
      cvStartMs = now;
      socCvStart = socCount;
      float gap = 100 - socCount;
      tauCvH = fmaxf(gap / 100 * BAT_Q / 1000 / fmaxf(iNet, 0.05f), 0.08f);
    }
    if (!inCV) socCount = fminf(socCount + fmaxf(iNet, 0) * dtH * 1000 / BAT_Q * 100, 99);
    else socCount = 100 - (100 - socCvStart) * expf(-(float)(now - cvStartMs) / 3600000.0f / tauCvH);
    target = socCount;
    saveSoc(socCount);
  } else {
    updateVbat();                  // battery-only resting voltage
    float pv = batteryPercent(vbatAvg);
    // right after unplugging the cell still shows surface charge: keep the counted value 3 min
    bool justUnplugged = unplugMs && now - unplugMs < 180000 && socCount >= 0;
    target = justUnplugged ? socCount : pv;
    if (!justUnplugged) saveSoc(pv);
  }
  if (pctShown < 0) pctShown = target;
  pctShown += 0.02f * (target - pctShown);   // ~12 s smoothing, no jumps
}

int shownPercent() { return pctShown < 0 ? batteryPercent(vbatAvg) : (int)roundf(pctShown); }

// Rough time to full while charging (minutes)
int minutesToFull() {
  if (!wasUsb || socCount < 0) return -1;
  if (inCV) {
    float elapsedH = (millis() - cvStartMs) / 3600000.0f;
    return (int)(fmaxf(3 * tauCvH - elapsedH, 0) * 60);      // ~95 % of the gap after 3 tau
  }
  float iNet = fmaxf(I_CHG - loadCurrent(vbatAvg > 0 ? vbatAvg : 3.8f), 0.05f);
  float ccPart = fmaxf(80 - socCount, 0) / 100 * BAT_Q / 1000 / iNet;   // CC until ~80 %
  float cvPart = 3 * fmaxf((100 - fmaxf(socCount, 80)) / 100 * BAT_Q / 1000 / iNet, 0.08f);
  return (int)((ccPart + cvPart) * 60);
}

const char* calStart() {
  if (calRunning) return "already recording";
  if (usbPresent()) return "unplug USB first: the curve must come from the battery alone";
  const char* e = measureRint();     // fresh R_int for this run
  if (e) return e;
  float v = restVoltage(readVbatRobust());
  vbatAvg = v;
  if (v < 4.08f) return "charge the battery to full first (the recording must start at 100 %)";
  calN = 0;
  calRunning = true;
  prefs.putFloat("calvfac", batVfac);   // points are stored with today's ADC correction
  prefs.putBool("calrun", true);
  prefs.putUShort("caln", 0);
  calAdd((uint16_t)(v * 1000));
  calLastMs = millis();
  return nullptr;
}

// Called from loop: one point per minute; stops if USB comes back
void calTick() {
  if (!calRunning) return;
  if (usbPresent()) {
    calEnd();
    sendEvent("battery recording stopped: USB was plugged in");
    return;
  }
  if (millis() - calLastMs < 60000) return;
  calLastMs += 60000;
  float v = restVoltage(readVbatRobust());
  calAdd((uint16_t)(v * 1000));
  if (calN >= CAL_MAX) {
    if (calFinalize()) sendEvent("battery recording finished (12 h limit)");
  }
}

// At boot: load values, finish or resume a recording, protect an empty cell
void batteryInit() {
  batVfac = prefs.getFloat("vfac", 1.0f);
  batRint = prefs.getFloat("rint", 0.25f);
  batRintMeasured = prefs.isKey("rint");
  batLearned = prefs.getBytes("curve", batCurve, sizeof(batCurve)) == sizeof(batCurve);
  batRuntimeMin = prefs.getUShort("runmin", 0);
  if (!batLearned) memcpy(batCurve, BAT_DEFAULT, sizeof(batCurve));

  bool usb = usbPresent();
  float vNow = readVbatRobust();   // light load: Wi-Fi is not on yet
  calRunning = prefs.getBool("calrun", false);
  calN = prefs.getUShort("caln", 0);
  if (calRunning) {
    uint16_t last = calLoadTail();
    if (calN >= 60 && last < CAL_END_V * 1000) {
      calFinalize();                 // the run ended with the battery empty: new curve
      sendEvent("battery curve recorded and saved");
    } else if (!usb && fabsf(vNow - last / 1000.0f) < 0.1f) {
      calLastMs = millis();          // short interruption (reset): carry on
    } else {
      calEnd();                      // charged or interrupted in between: not usable
      sendEvent("battery recording was interrupted and has been dropped");
    }
  }
  // curve built by older firmware without the cutoff: rebuild it from the points still in NVS
  if (!calRunning && batLearned && calN >= 60 && prefs.getUChar("curvev", 0) < 2) {
    if (calFinalize()) sendEvent("battery curve rebuilt with the 3.30 V cutoff");
  }
  // empty cell and no charger: sleep instead of browning out over and over
  if (!usb && restVoltage(vNow) < BAT_WAKE) batterySleep();
  savedSoc = prefs.getUChar("soc", 255);
  if (savedSoc > 100) savedSoc = -1;
  if (usb) {
    // started on the charger: last known percentage, unless the voltage says it charged meanwhile
    float rough = batteryPercent(vNow - 0.09f);   // typical lift by the charge current
    startCount(savedSoc >= 0 && rough < savedSoc + 15 ? savedSoc : rough);
    wasUsb = true;
    pctShown = socCount;
  } else {
    vbatAvg = restVoltage(vNow);
    pctShown = batteryPercent(vbatAvg);
    if (!batRintMeasured) measureRint();
  }
}

void cmdBat(const char* sub, float val) {
  const char* e = nullptr;
  if (!strcmp(sub, "rint")) e = measureRint();
  else if (!strcmp(sub, "dmm")) {
    float raw = readVbatRobust() / batVfac;          // uncorrected reading right now
    float f = val / raw;
    if (!(val > 2.5f && val < 4.5f) || !(f > 0.9f && f < 1.1f)) e = "use: bat dmm <volts>, within 10 % of the reading";
    else {
      // the learned curve was recorded with the old correction: scale it along
      if (batLearned) {
        for (int k = 0; k <= 20; k++) batCurve[k] = (uint16_t)(batCurve[k] * f / batVfac + 0.5f);
        prefs.putBytes("curve", batCurve, sizeof(batCurve));
      }
      batVfac = f;
      prefs.putFloat("vfac", batVfac);
      vbatAvg = restVoltage(readVbatRobust());
    }
  }
  else if (!strcmp(sub, "start")) e = calStart();
  else if (!strcmp(sub, "rebuild")) { if (calRunning || !calFinalize()) e = "no finished recording to rebuild from"; }
  else if (!strcmp(sub, "stop")) { if (calRunning) calEnd(); }
  else if (!strcmp(sub, "default")) {
    batLearned = false;
    batRuntimeMin = 0;
    memcpy(batCurve, BAT_DEFAULT, sizeof(batCurve));
    prefs.remove("curve");
    prefs.remove("runmin");
  }
  else if (sub[0]) e = "use: bat | bat rint | bat dmm <volts> | bat start | bat stop | bat default";
  if (e) { sendErr("bat", e); return; }
  float v = vbatAvg > 0 ? vbatAvg : restVoltage(readVbat());
  int pct = shownPercent();
  out->printf("{\"t\":\"bat\",\"v\":%.3f,\"raw\":%.3f,\"pct\":%d,\"min\":%d,\"rint\":%.3f,\"rintOk\":%d,"
              "\"vfac\":%.4f,\"learned\":%d,\"runmin\":%u,\"cal\":%d,\"caln\":%u,\"curve\":[",
              v, readVbat(), pct, batteryMinutesLeft(pct), batRint, batRintMeasured ? 1 : 0,
              batVfac, batLearned ? 1 : 0, (unsigned)batRuntimeMin, calRunning ? 1 : 0, (unsigned)calN);
  for (int k = 0; k <= 20; k++) out->printf("%s%u", k ? "," : "", (unsigned)batCurve[k]);
  out->println("]}");
}

// ---------- terminal check ----------
struct TermResult {
  float avgMv[3];
  uint32_t spikeMv[3];   // highest single sample
  uint32_t peakMv[3];    // highest level held for 3 samples in a row
  float volts[3];        // peak converted to the terminal
  uint32_t n;
  bool ok;
};

uint32_t lowest3(const uint32_t s[3]) {
  uint32_t lo = s[0];
  if (s[1] < lo) lo = s[1];
  if (s[2] < lo) lo = s[2];
  return lo;
}

// Watch T1-T3 for 50 ms (catches AC peaks, firmware rule 2).
// A real voltage lasts dozens of samples, a stray ADC spike one,
// so only a level held for 3 samples in a row counts.
TermResult checkTerminals() {
  TermResult r = {};
  uint32_t sum[3] = {0, 0, 0};
  uint32_t last[3][3] = {{0}};
  uint32_t t0 = millis();
  while (millis() - t0 < 50) {
    for (int i = 0; i < 3; i++) {
      uint32_t mv = analogReadMilliVolts(ADC_T[i]);
      sum[i] += mv;
      if (mv > r.spikeMv[i]) r.spikeMv[i] = mv;
      last[i][r.n % 3] = mv;
      if (r.n >= 2) {
        uint32_t lo = lowest3(last[i]);
        if (lo > r.peakMv[i]) r.peakMv[i] = lo;
      }
    }
    r.n++;
  }
  r.ok = true;
  for (int i = 0; i < 3; i++) {
    r.avgMv[i] = (float)sum[i] / r.n;
    r.volts[i] = r.peakMv[i] * DIVIDER / 1000.0;
    if (r.volts[i] > TERM_LIMIT) r.ok = false;
  }
  return r;
}

// ---------- relay interlocks (docs/firmware.md, chapter 1) ----------
// Returns nullptr on success, otherwise the reason it was refused.
const char* setRelay(int i, bool on) {
  if (!on) {
    if (i == R_K2 && relayOn[R_K2] && relayOn[R_ISO1])
      return "switch K2 only while K_ISO1 is open (rule 7)";
    if (i == R_ISO2) {           // T1/T3 leave the core before T2's ground goes
      relayWrite(R_ISO1, false);
      relayWrite(R_ISO3, false);
    }
    relayWrite(i, false);
    return nullptr;
  }
  if (relayOn[i]) return nullptr;

  switch (i) {
    case R_ISO2: {
      if (relayOn[R_BAT1]) return "K_ISO2 not while K_BAT1 is on";
      if (!checkTerminals().ok) return "voltage on a terminal above 0.2 V (rule 4)";
      relayWrite(i, true);
      return nullptr;
    }
    case R_ISO1:
    case R_ISO3: {
      if (!relayOn[R_ISO2]) return "close K_ISO2 first (rule 4)";
      if (i == R_ISO1 && relayOn[R_BAT1]) return "never K_ISO1 together with K_BAT1 (rule 5)";
      delay(10);   // K_ISO2 settled; T1/T3 sense still connected, now referenced to T2
      if (!checkTerminals().ok) return "voltage on T1/T3 above 0.2 V after K_ISO2 (rule 4)";
      relayWrite(i, true);
      return nullptr;
    }
    case R_BAT1: {
      if (relayOn[R_ISO1] || relayOn[R_ISO2] || relayOn[R_ISO3])
        return "K_BAT1 only while all K_ISO are open";
      if (!checkTerminals().ok) return "voltage on a terminal above 0.2 V";
      relayWrite(i, true);   // load MOSFET stays off (PWM_1 low), so no current flows
      return nullptr;
    }
    case R_K2: {
      if (relayOn[R_ISO1]) return "switch K2 only while K_ISO1 is open (rule 7)";
      relayWrite(i, true);
      return nullptr;
    }
  }
  return "unknown relay";
}

// ---------- ADS1220 ----------
SPISettings adsSpi(1000000, MSBFIRST, SPI_MODE1);

void adsCommand(uint8_t c) {
  SPI.beginTransaction(adsSpi);
  digitalWrite(PIN_ADC_CS, LOW);
  SPI.transfer(c);
  digitalWrite(PIN_ADC_CS, HIGH);
  SPI.endTransaction();
}

void adsWriteRegs(uint8_t r0, uint8_t r1, uint8_t r2, uint8_t r3) {
  SPI.beginTransaction(adsSpi);
  digitalWrite(PIN_ADC_CS, LOW);
  SPI.transfer(0x43);   // WREG from register 0, 4 registers
  SPI.transfer(r0);
  SPI.transfer(r1);
  SPI.transfer(r2);
  SPI.transfer(r3);
  digitalWrite(PIN_ADC_CS, HIGH);
  SPI.endTransaction();
}

void adsReadRegs(uint8_t r[4]) {
  SPI.beginTransaction(adsSpi);
  digitalWrite(PIN_ADC_CS, LOW);
  SPI.transfer(0x23);   // RREG from register 0, 4 registers
  for (int i = 0; i < 4; i++) r[i] = SPI.transfer(0xFF);
  digitalWrite(PIN_ADC_CS, HIGH);
  SPI.endTransaction();
}

int32_t adsReadData() {
  SPI.beginTransaction(adsSpi);
  digitalWrite(PIN_ADC_CS, LOW);
  uint32_t v = (uint32_t)SPI.transfer(0xFF) << 16;
  v |= (uint32_t)SPI.transfer(0xFF) << 8;
  v |= SPI.transfer(0xFF);
  digitalWrite(PIN_ADC_CS, HIGH);
  SPI.endTransaction();
  if (v & 0x800000) v |= 0xFF000000;   // sign-extend 24 -> 32 bit
  return (int32_t)v;
}

// One single-shot conversion. False if DRDY never went low.
bool adsConvert(int32_t& result) {
  if (digitalRead(PIN_DRDY) == LOW) adsReadData();   // drop old data
  adsCommand(0x08);                                   // START/SYNC
  uint32_t t0 = millis();
  while (digitalRead(PIN_DRDY) == HIGH) {
    if (millis() - t0 > 250) return false;            // 20 SPS needs ~51 ms
    delayMicroseconds(100);
  }
  result = adsReadData();
  return true;
}

// Mean and standard deviation of n conversions, in volts.
bool adsStats(int n, float fullScale, float& mean, float& sd) {
  float vals[16];
  if (n > 16) n = 16;
  double s = 0;
  for (int i = 0; i < n; i++) {
    int32_t raw;
    if (!adsConvert(raw)) return false;
    vals[i] = raw / 8388608.0 * fullScale;
    s += vals[i];
  }
  mean = s / n;
  double q = 0;
  for (int i = 0; i < n; i++) q += (vals[i] - mean) * (vals[i] - mean);
  sd = n > 1 ? sqrt(q / (n - 1)) : 0;
  return true;
}

// Register values (datasheet SBAS501):
//   reg0 = MUX[7:4] GAIN[3:1] PGA_BYPASS[0]
//   reg1 = DR[7:5] MODE[4:3] CM[2] TS[1] BCS[0]      0x00 = 20 SPS, single-shot
//   reg2 = VREF[7:6] 50/60[5:4] PSW[3] IDAC[2:0]     0x50 = REFP0/REFN0 (REF5025), 50+60 Hz rejection
void cmdSelftest() {
  uint32_t t0 = millis();
  allRelaysOff();                 // nothing switches during the test
  adsCommand(0x06);               // RESET
  delay(2);

  // 1) SPI: write a test pattern and read it back
  const uint8_t test[4] = {0x81, 0x04, 0x50, 0x00};
  adsWriteRegs(test[0], test[1], test[2], test[3]);
  uint8_t rb[4];
  adsReadRegs(rb);
  bool spiOk = memcmp(rb, test, 4) == 0;
  char regs[16];
  snprintf(regs, sizeof(regs), "%02X %02X %02X %02X", rb[0], rb[1], rb[2], rb[3]);
  if (!spiOk) {
    out->printf("{\"t\":\"selftest\",\"spi\":0,\"regs\":\"%s\",\"ms\":%lu}\n",
                regs, (unsigned long)(millis() - t0));
    return;
  }

  // 2) temperature sensor (TS = 1): 14-bit result, 0.03125 C per step
  adsWriteRegs(0x00, 0x02, 0x00, 0x00);
  int32_t raw;
  if (!adsConvert(raw)) {
    out->printf("{\"t\":\"selftest\",\"spi\":1,\"regs\":\"%s\",\"drdy\":0,\"ms\":%lu}\n",
                regs, (unsigned long)(millis() - t0));
    adsCommand(0x06);
    return;
  }
  float temp = (raw >> 10) * 0.03125f;

  // 3) REF5025: (REFP0 - REFN0) / 4, the ADS1220 measures it with its internal 2.048 V
  float vref = 0, sdRef = 0;
  adsWriteRegs(0xC1, 0x00, 0x50, 0x00);
  bool ok = adsStats(4, 2.048 * 4, vref, sdRef);

  // 4) AVDD: (AVDD - AVSS) / 4, also against the internal 2.048 V
  float avdd = 0, sdAvdd = 0;
  adsWriteRegs(0xD1, 0x00, 0x50, 0x00);
  ok = ok && adsStats(4, 2.048 * 4, avdd, sdAvdd);

  // 5) inputs shorted to mid-supply, external reference: offset and noise
  float off1 = 0, noise1 = 0, off128 = 0, noise128 = 0;
  float vr = (vref > 2.0 && vref < 3.0) ? vref : 2.5;
  adsWriteRegs(0xE0, 0x00, 0x50, 0x00);              // gain 1, PGA on
  ok = ok && adsStats(8, vr / 1, off1, noise1);
  adsWriteRegs(0xEE, 0x00, 0x50, 0x00);              // gain 128
  ok = ok && adsStats(8, vr / 128, off128, noise128);

  adsCommand(0x06);   // back to defaults, idle

  out->printf("{\"t\":\"selftest\",\"spi\":1,\"regs\":\"%s\",\"drdy\":%d,\"temp\":%.2f,"
              "\"vref\":%.5f,\"avdd\":%.4f,"
              "\"g1\":{\"off\":%.2f,\"noise\":%.2f},\"g128\":{\"off\":%.3f,\"noise\":%.3f},"
              "\"ms\":%lu}\n",
              regs, ok ? 1 : 0, temp, vref, avdd,
              off1 * 1e6, noise1 * 1e6, off128 * 1e6, noise128 * 1e6,
              (unsigned long)(millis() - t0));
}

// ======================================================================
// ---------- component measurement (two-terminal parts on T1-T2) ----------
// ======================================================================
// Path: TEST_2V5 -> R_ref (TMUX1108) -> MEASURE_HIGH -> K2 (rest) -> K_ISO1 -> T1 -> part
//       -> T2 -> K_ISO2 -> GND.  AIN0 reads MEASURE_HIGH against the same 2.5 V, so
//       x = code / 2^23 = U / U_t (ratiometric, docs/hardware.md "Měření odporu").
// Resistor: R = 1 / ((1 - x) / (R_ref * x) - G0) - R_k   (G0 leakage, R_k contacts)
// Capacitor: time between two levels while charging through R_ref (2000 SPS turbo),
//            tau = dt / ln((1 - xa) / (1 - xb)), C = tau / R_ref.  Range 10 nF - 10 mF.
// Diode/LED: anode on T1, Vf at ~2 mA (1k) and ~0.2 mA (10k), up to ~2.4 V.

#define BLOCK_MEASURE_ON_USB 1   // rule 8: no measuring while USB is plugged in (0 = bench tests only)

const int MUX_A = 21, MUX_B = 16, MUX_C = 17, MUX_EN = 5;   // TMUX1108 A0, A1, A2, EN
const int PWM_LOAD = 35;   // AO3400A gate; used here only to discharge a capacitor the tester charged
const float VREF = 2.5;    // REF5025 = TEST_2V5

// Base/gate drive: IO4 PWM -> 10k/1uF -> OPA2333B follower (BASE_DRV) -> R_B3 1k -> CORE_3 (AIN3) -> K_ISO3 -> T3
const int PWM_B = 4;
const float R_B3 = 1000.0;       // 0.1 %
const int DUTY_MAX = 3850;       // of 4095 (12 bit): U_DRV about 3.1 V
const int EN_BOOST = 47;         // 24 V boost (MT3608)
const float I_SRC = 5.73e-3;     // LM317L current source: 1.25 V / 220 ohm + I_ADJ (not calibrated yet)
const float DIV24 = 11.0;        // MEASURE_24V divider 100k / 10k -> AIN2
// ADS1220 reg0: AINx against AVSS, gain 1, PGA bypassed
const uint8_t ADS_AIN0 = 0x81, ADS_AIN2 = 0xA1, ADS_AIN3 = 0xB1;

void driveInit() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PWM_B, 9765, 12);    // 80 MHz / 8192 (clock divider 2); the 10k/1uF filter leaves ~3 mV ripple
#else
  ledcSetup(0, 9765, 12);
  ledcAttachPin(PWM_B, 0);
#endif
}

void driveSet(int duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PWM_B, duty);
#else
  ledcWrite(0, duty);
#endif
}

struct Range { const char* name; uint8_t addr; float ohms; };
const Range RANGES[] = {
  {"1k",   0b001, 1e3},   // S2, R2 0.1 %
  {"10k",  0b010, 1e4},   // S3, R3 0.1 %
  {"100k", 0b011, 1e5},   // S4, R4 0.1 %
  {"1M",   0b100, 1e6},   // S5, R5 0.1 %
  {"10M",  0b000, 1e7},   // S1, R30 1 %
};
enum { RG_1K, RG_10K, RG_100K, RG_1M, RG_10M };
const uint8_t MUX_OPEN = 0b101;   // S6, not connected
const uint8_t MUX_LC   = 0b110;   // S7, LC tank: DC path to GND through L2 (freewheel for coils)

float calRk = 0;   // ohm: relay + socket contacts in series with the part (zero with T1-T2 shorted)
float calG0 = 0;   // S: leakage of the measuring node (zero with empty terminals), 20 SPS mode
// The ADS1220 input (PGA bypassed) loads the node much more in turbo 2 kSPS mode: on the board an
// empty socket reads x 0.90 on 10M / 0.988 on 1M in fast runs (~85 MOhm) but 0.977 on 10M in
// 20 SPS mode (~440 MOhm). Fast-run decisions use this conductance (stored by "zero open").
float calGf = 1.1e-8f;

struct Ctx {
  unsigned long t0;
  bool inductive;   // current fell after connecting: freewheel through S7 before switching off
  bool charged;     // a capacitor was charged: discharge it before letting go of T2
};

void muxSet(uint8_t addr) {
  digitalWrite(MUX_A, addr & 1);
  digitalWrite(MUX_B, (addr >> 1) & 1);
  digitalWrite(MUX_C, (addr >> 2) & 1);
}

void muxOn(uint8_t addr) {
  muxSet(addr);
  digitalWrite(MUX_EN, HIGH);
}

void muxOff() {
  digitalWrite(MUX_EN, LOW);
  muxSet(MUX_OPEN);
}

// ADS1220 fast mode: AIN0-AVSS, gain 1, PGA off | 2000 SPS turbo, continuous | REF5025, no 50/60 Hz filter
bool adsContinuous = false;   // fast mode running: reset before single-shot use (no stale DRDY)

void adsFastStart() {
  adsWriteRegs(0x81, 0xD4, 0x40, 0x00);
  adsCommand(0x08);
  adsContinuous = true;
}

void adsLeaveFast() {
  if (!adsContinuous) return;
  adsCommand(0x06);   // RESET stops the conversions and clears DRDY
  delay(1);
  adsContinuous = false;
}

bool adsSample(float& x, uint32_t& tUs) {
  uint32_t t0 = micros();
  while (digitalRead(PIN_DRDY) == HIGH) {
    if (micros() - t0 > 5000) return false;
  }
  tUs = micros();
  x = adsReadData() / 8388608.0f;
  return true;
}

// The ADS1220 stopped delivering: reset it and start fast mode again
void adsRecover() {
  adsCommand(0x06);   // RESET
  delay(2);
  adsContinuous = false;
  adsFastStart();
}

// Precise: 20 SPS single-shot with 50/60 Hz rejection, n conversions (mean and SD of x)
bool adsPrecise(int n, float& x, float& sd) {
  adsLeaveFast();
  for (int attempt = 0; attempt < 2; attempt++) {
    adsWriteRegs(ADS_AIN0, 0x00, 0x50, 0x00);
    if (adsStats(n, 1.0, x, sd)) return true;
    adsCommand(0x06);   // no DRDY: reset and try once more
    delay(2);
  }
  return false;
}

// Same on any input (ADS_AIN0 / ADS_AIN2 / ADS_AIN3); returns volts, NAN if the ADC did not answer
float adsVolts(uint8_t reg0, int n) {
  float x, sd;
  adsLeaveFast();
  for (int attempt = 0; attempt < 2; attempt++) {
    adsWriteRegs(reg0, 0x00, 0x50, 0x00);
    if (adsStats(n, 1.0, x, sd)) return x * VREF;
    adsCommand(0x06);   // no DRDY: reset and try once more
    delay(2);
  }
  return NAN;
}

// Resistance from a fast (2 kSPS) run: corrected with the fast-mode input conductance
float resistanceFast(int r, float x) {
  if (x <= 0) return 0;
  float g = (1 - x) / (RANGES[r].ohms * x) - calGf;
  if (g <= 1e-10f) return 1e30f;
  float R = 1 / g - calRk;
  return R < 0 ? 0 : R;
}

float resistance(int r, float x) {
  if (x <= 0) return 0;
  float g = (1 - x) / (RANGES[r].ohms * x) - calG0;
  if (g <= 1e-10f) return 1e30f;   // above 10 GOhm: open
  float R = 1 / g - calRk;
  return R < 0 ? 0 : R;
}

// ---------- debug trace (tester 0.9): "trace 1" prints every sampling run as a JSON line ----------
bool traceOn = false;

// ---------- fast sampling runs ----------
enum { F_STOP_B = 1, F_FLAT = 2, F_SLOW = 4, F_RISE = 8 };

struct Run {
  int r;
  bool ok, full, flat;
  int n;                       // usable samples
  float xFirst, tFirst, xLast, tLast, xInf;
  float xa, xb, tA, tB;        // ms after the switch; -1 = not reached, -2 = before the first usable sample
};

float crossTime(float t1, float x1, float t2, float x2, float xc) {
  return t1 + (xc - x1) / (x2 - x1) * (t2 - t1);
}

// When an RC charge would reach xc (ms after the switch), from the first and the last sample.
float predictCross(const Run& run, float xc) {
  if (run.xLast - run.xFirst < 5e-4f || run.xLast >= 0.999f) return 1e9f;
  float tau = (run.tLast - run.tFirst) / logf((1 - run.xFirst) / (1 - run.xLast));
  return run.tFirst + tau * logf((1 - run.xFirst) / (1 - xc));
}

// Switch range r on and sample AIN0 at 2000 SPS (ADS must be in fast mode).
//   F_STOP_B  stop when x crosses xb        F_FLAT  stop when x stops changing
//   F_SLOW    stop at 100 ms if xb would come after maxMs
//   F_RISE    stop as soon as x rose by 0.02 (just a look, keeps a capacitor nearly empty)
Run fastRun(int r, float maxMs, uint8_t flags, float xa, float xb) {
  Run run = {};
  run.r = r;
  run.ok = true;
  run.full = !(flags & F_RISE);
  run.xa = xa;
  run.xb = xb;
  run.tA = run.tB = -1;
  // sinc filter settling after the switch (+ stray C on MEASURE_HIGH, ~1 ms on 10M)
  const int skip = r == RG_10M ? 20 : 5;
  float ring[16] = {0};
  float xPrev = 0, tPrev = 0;
  int k = 0;
  bool recovered = false;
  adsFastStart();      // whatever mode the ADS was left in (single-shot after adsVolts / adsPrecise)
  muxOn(RANGES[r].addr);
  uint32_t t0 = micros();
  while (true) {
    float x;
    uint32_t ts;
    if (!adsSample(x, ts)) {
      if (recovered) { run.ok = false; break; }
      adsRecover();    // once per run; the skipped samples below cover the restart
      recovered = true;
      k = 0;
      continue;
    }
    float t = (ts - t0) / 1000.0f;
    if (++k > skip) {
      run.n++;
      if (run.n == 1) { run.xFirst = x; run.tFirst = t; }
      if (run.tA == -1 && x >= xa) run.tA = run.n == 1 ? -2 : crossTime(tPrev, xPrev, t, x, xa);
      if (run.tB == -1 && x >= xb) run.tB = run.n == 1 ? -2 : crossTime(tPrev, xPrev, t, x, xb);
      ring[run.n & 15] = x;
      run.xLast = x;
      run.tLast = t;
      if ((flags & F_STOP_B) && run.tB != -1) break;
      if ((flags & F_RISE) && x - run.xFirst > 0.02f) break;
      if ((flags & F_FLAT) && run.n >= 16 && t >= 15) {
        float a = 0, b = 0;
        for (int j = 0; j < 8; j++) {
          b += ring[(run.n - j) & 15];
          a += ring[(run.n - 8 - j) & 15];
        }
        if (fabsf(b - a) < 8 * 2e-4f) { run.flat = true; break; }
        // charging and past xb: wait for the end value only if it comes soon
        if (run.tA > 0 && run.tB > 0) {
          float tau = (run.tB - run.tA) / logf((1 - xa) / (1 - xb));
          if (run.tB + 6 * tau > maxMs) break;
        }
      }
      if ((flags & F_SLOW) && t >= 100 && run.tB == -1 && predictCross(run, xb) > maxMs) break;
    }
    xPrev = x;
    tPrev = t;
    if (t >= maxMs) break;
  }
  int m = run.n < 8 ? run.n : 8;
  float s = 0;
  for (int j = 0; j < m; j++) s += ring[(run.n - j) & 15];
  run.xInf = m ? s / m : 0;
  if (traceOn)
    out->printf("{\"t\":\"trace\",\"run\":\"%s\",\"fl\":%d,\"ok\":%d,\"n\":%d,\"x1\":%.5f,\"t1\":%.2f,\"xl\":%.5f,\"tl\":%.1f,"
                "\"xinf\":%.5f,\"xa\":%.2f,\"tA\":%.2f,\"xb\":%.2f,\"tB\":%.2f,\"flat\":%d}\n",
                RANGES[r].name, flags, run.ok, run.n, run.xFirst, run.tFirst, run.xLast, run.tLast, run.xInf,
                xa, run.tA, xb, run.tB, run.flat);
  return run;
}

bool rising(const Run& r)  { return r.n > 1 && r.xLast - r.xFirst > 5e-4f; }
// A capacitor only if the run caught the charging curve below x 0.9. An empty socket still
// shows a small tail high up the curve (board/relay stray capacitance and slow settling on
// 10M, sometimes > 0.01 = 25 mV), which used to give "capacitor < 2xx pF" (0.8) and
// "< ~500 pF" (first 0.9). Below ~0.5 nF this method can only give an upper bound anyway,
// so such parts are reported as open ("or a capacitor below ~0.5 nF").
bool charging(const Run& r) { return rising(r) && r.xFirst < 0.9f; }
bool falling(const Run& r) { return r.n > 1 && r.xFirst - r.xLast > 5e-4f; }

bool preciseOn(int r, float& x, float& sd) {
  muxOn(RANGES[r].addr);
  bool ok = adsPrecise(4, x, sd);
  adsFastStart();
  return ok;
}

int bestRangeR(float R) {
  if (!(R < 3e6f)) return RG_10M;
  int best = RG_1K;
  float bestErr = 1e9f;
  for (int i = RG_1K; i <= RG_1M; i++) {
    float err = fabsf(logf(fmaxf(R, 1.0f) / RANGES[i].ohms));
    if (err < bestErr) { bestErr = err; best = i; }
  }
  return best;
}

// Range where the timing (xa 0.12 -> xb 0.30, factor 0.229) takes about 0.2 s
int bestRangeC(float C) {
  const float K0 = 0.229f;
  int best = -1;
  float bestErr = 1e9f;
  for (int i = RG_1K; i <= RG_10M; i++) {
    float dt = K0 * RANGES[i].ohms * C;
    if (dt > 2.0f || dt < 0.01f) continue;
    float err = fabsf(logf(dt / 0.2f));
    if (err < bestErr) { bestErr = err; best = i; }
  }
  if (best >= 0) return best;
  return K0 * 1e3f * C > 2.0f ? RG_1K : RG_10M;
}

float capFromRun(const Run& run, bool useEnd) {
  if (run.tA <= 0 || run.tB <= 0) return -1;
  // end value below 1 = leakage (ADC input, board, the capacitor itself) in parallel
  float xi = (useEnd && run.flat && run.xInf > run.xb + 0.05f && run.xInf < 1.0f) ? run.xInf : 1.0f;
  float k = logf((xi - run.xa) / (xi - run.xb));
  if (!(k > 0)) return -1;
  float tau = (run.tB - run.tA) / 1000.0f / k;
  return tau / (RANGES[run.r].ohms * xi);
}

// Rough C when the run could not time it properly (for choosing the range)
float capEstimate(const Run& run) {
  float R = RANGES[run.r].ohms;
  if (run.tA > 0 && run.tB > 0) return capFromRun(run, false);
  if (run.tB > 0 && run.xb - run.xFirst > 0.01f) {
    float tau = (run.tB - run.tFirst) / 1000.0f / logf((1 - run.xFirst) / (1 - run.xb));
    return tau / R;
  }
  if (!run.flat && run.xLast < 0.999f && run.xLast - run.xFirst >= 5e-4f) {   // still on the curve
    float tau = (run.tLast - run.tFirst) / 1000.0f / logf((1 - run.xFirst) / (1 - run.xLast));
    return tau / R;
  }
  // upper bound: x went from <= 0.08 (empty or bled down) past 0.9 before the first usable
  // sample, so tau < tFirst / ln(0.92 / 0.1) = tFirst / 2.2  (10M: about 450 pF)
  if (run.tB == -2 || run.xFirst > 0.9f) return run.tFirst / 1000.0f / (2.2f * R);
  return -1;
}

// ---------- connecting and letting go (docs/firmware.md, chapter 1) ----------
char measMsg[120];

// Checks (rules 2, 3, 6, 8) and T2 to measuring ground (rule 4, step 1). T1 and T3 stay open.
const char* connectT2() {
#if BLOCK_MEASURE_ON_USB
  if (usbPresent()) return "unplug USB first: the charger ties GND to earth (rule 8)";
#endif
  allRelaysOff();
  muxOff();
  digitalWrite(EN_BOOST, LOW);   // 24 V off
  digitalWrite(PWM_LOAD, LOW);
  driveSet(0);
  delay(10);
  // rules 2, 3, 6: nothing may sit on the terminals; give a charged part 3 s to bleed down
  TermResult r = checkTerminals();
  uint32_t t0 = millis();
  while (!r.ok && millis() - t0 < 3000) r = checkTerminals();
  if (!r.ok) {
    snprintf(measMsg, sizeof(measMsg),
             "voltage on the terminals (T1 %.2f V, T2 %.2f V, T3 %.2f V): remove or discharge the part",
             r.volts[0], r.volts[1], r.volts[2]);
    return measMsg;
  }
  // rule 4: T2 to measuring ground first, look again, only then T1 / T3
  relayWrite(R_ISO2, true);
  delay(10);
  if (!checkTerminals().ok) {
    allRelaysOff();
    return "voltage on T1/T3 after connecting T2: floating source? (rule 4)";
  }
  return nullptr;
}

const char* connectDut() {
  const char* e = connectT2();
  if (e) return e;
  relayWrite(R_ISO1, true);
  delay(10);
  return nullptr;
}

// T3 to the base/gate drive, with the drive at 0 V (T1/T2 already connected)
const char* connectT3() {
  driveSet(0);
  delay(60);                        // 10k/1uF filter: 6 tau
  if (checkTerminals().volts[2] > TERM_LIMIT) return "voltage on T3 (rule 4)";
  relayWrite(R_ISO3, true);
  delay(10);
  return nullptr;
}

// A part charged by the measurement: T1 back on its ~270 kOhm to bleed down, then reconnect (rule 4)
const char* rearm() {
  muxOff();
  relayWrite(R_ISO1, false);
  delay(10);
  uint32_t t0 = millis();
  TermResult r;
  do { r = checkTerminals(); } while (!r.ok && millis() - t0 < 4000);
  if (!r.ok) return "the part stays charged above 0.2 V";
  relayWrite(R_ISO1, true);
  delay(10);
  return nullptr;
}

// A capacitor the tester charged itself (<= 2.5 V, plus on T1, rule 5):
// K_ISO1 is open, T2 still grounded through K_ISO2 -> discharge through K_BAT1 + AO3400A + 1 ohm.
void dischargeCap() {
  TermResult r = checkTerminals();
  uint32_t t0 = millis();
  while (!r.ok && millis() - t0 < 200) r = checkTerminals();   // small ones bleed by themselves
  if (r.ok || r.volts[0] > 3.0f) return;   // > 3 V is not something the tester put there
  relayWrite(R_BAT1, true);                // contacts close with the MOSFET still off
  delay(10);
  digitalWrite(PWM_LOAD, HIGH);            // gate rises through its 10k / 100 nF filter
  t0 = millis();
  do { r = checkTerminals(); } while (!r.ok && millis() - t0 < 3000);
  digitalWrite(PWM_LOAD, LOW);
  delay(10);                               // MOSFET off before the contacts open
  relayWrite(R_BAT1, false);
  delay(10);
}

void disconnectDut(Ctx& c) {
  driveSet(0);       // base/gate drive down first
  if (relayOn[R_ISO3]) delay(30);
  if (c.inductive && !c.charged) {
    muxOn(MUX_LC);   // coil current runs down through L2 before anything opens (firmware.md, Cívka)
    delay(20);
  }
  muxOff();
  adsCommand(0x06);  // ADS1220 reset: stops continuous conversions
  adsContinuous = false;
  relayWrite(R_ISO1, false);
  relayWrite(R_ISO3, false);
  delay(10);
  if (c.charged) dischargeCap();
  relayWrite(R_ISO2, false);
  delay(10);
}

// ---------- results ----------
unsigned long msSince(const Ctx& c) { return millis() - c.t0; }

// Raw readings of the transistor check, sent with the result so a wrong decision can be traced
char rawInfo[320] = "";

// ---------- LC oscillator: small capacitors (tester 0.9) ----------
// TLV3201 + L2 22 uH || C20 1 nF (~1.07 MHz) -> FREQ_IN (IO48) -> PCNT. The part joins the tank
// through mux S7 (LC_NODE -> MEASURE_HIGH -> K2 rest -> K_ISO1 -> T1). Every measurement
// calibrates itself: f0 tank alone, f1 with C21 (1 nF 1 %) -> C0; fx with S7 on -> C of the path.
// The path with empty terminals (relays, mux, tracks, socket) is stored by "zero open".
const int FREQ_IN = 48;
const int CCAL_EN = 36;
const float C21_F = 1.0e-9f;
const float LC_MIN_F = 1.0e-12f;   // below this: open (raise if an empty socket ever reads above it)
float calCopen = 0;
bool calCopenSet = false;
bool pcntReady = false;
portMUX_TYPE freqMux = portMUX_INITIALIZER_UNLOCKED;

#if PCNT_NEW
pcnt_unit_handle_t pcntUnit = nullptr;
void freqInit() {
  pinMode(FREQ_IN, INPUT);
  pcnt_unit_config_t ucfg = {};
  ucfg.low_limit = -1;
  ucfg.high_limit = 32767;
  pcnt_channel_handle_t ch = nullptr;
  pcnt_chan_config_t ccfg = {};
  ccfg.edge_gpio_num = FREQ_IN;
  ccfg.level_gpio_num = -1;
  pcntReady = pcnt_new_unit(&ucfg, &pcntUnit) == ESP_OK &&
              pcnt_new_channel(pcntUnit, &ccfg, &ch) == ESP_OK &&
              pcnt_channel_set_edge_action(ch, PCNT_CHANNEL_EDGE_ACTION_INCREASE, PCNT_CHANNEL_EDGE_ACTION_HOLD) == ESP_OK &&
              pcnt_unit_enable(pcntUnit) == ESP_OK;
}
void pcntStop()  { pcnt_unit_stop(pcntUnit); }
void pcntClear() { pcnt_unit_clear_count(pcntUnit); }
void pcntStart() { pcnt_unit_start(pcntUnit); }
int pcntRead()   { int v = 0; pcnt_unit_get_count(pcntUnit, &v); return v; }
#else
void freqInit() {
  pinMode(FREQ_IN, INPUT);
  pcnt_config_t cfg = {};
  cfg.pulse_gpio_num = FREQ_IN;
  cfg.ctrl_gpio_num = PCNT_PIN_NOT_USED;
  cfg.lctrl_mode = PCNT_MODE_KEEP;
  cfg.hctrl_mode = PCNT_MODE_KEEP;
  cfg.pos_mode = PCNT_COUNT_INC;   // rising edges
  cfg.neg_mode = PCNT_COUNT_DIS;
  cfg.counter_h_lim = 32767;
  cfg.counter_l_lim = -1;
  cfg.unit = PCNT_UNIT_0;
  cfg.channel = PCNT_CHANNEL_0;
  pcntReady = pcnt_unit_config(&cfg) == ESP_OK;
  pcnt_filter_disable(PCNT_UNIT_0);
  pcnt_counter_pause(PCNT_UNIT_0);
  pcnt_counter_clear(PCNT_UNIT_0);
}
void pcntStop()  { pcnt_counter_pause(PCNT_UNIT_0); }
void pcntClear() { pcnt_counter_clear(PCNT_UNIT_0); }
void pcntStart() { pcnt_counter_resume(PCNT_UNIT_0); }
int pcntRead()   { int16_t v = 0; pcnt_get_counter_value(PCNT_UNIT_0, &v); return v; }
#endif

// Frequency in Hz, averaged over about totalMs in 10 ms windows (16-bit counter: fine up to
// ~3 MHz; 1.07 MHz gives ~10 700 counts per window). Longer = less noise (~1/sqrt(windows)).
int lastWindowCount = -1;
double freqMeasure(int totalMs) {
  if (!pcntReady) return NAN;
  int64_t cnt = 0, us = 0;
  uint32_t t0 = millis();
  while (millis() - t0 < (uint32_t)totalMs) {
    pcntStop();
    pcntClear();
    portENTER_CRITICAL(&freqMux);
    int64_t a = esp_timer_get_time();
    pcntStart();
    portEXIT_CRITICAL(&freqMux);
    delayMicroseconds(10000);        // busy wait: a task switch here could overflow the counter
    portENTER_CRITICAL(&freqMux);
    pcntStop();
    int64_t b = esp_timer_get_time();
    portEXIT_CRITICAL(&freqMux);
    int v = pcntRead();
    lastWindowCount = v;
    if (v < 0 || v > 30000) continue;     // overflowed window: skip it
    cnt += v;
    us += b - a;
  }
  return us > 0 ? cnt * 1e6 / (double)us : NAN;
}

struct LcResult { bool ok; double f0, f1, fx; float c0, cPath; };

// connectDut() done; the mux is off on return. msX = time spent on fx (longer = less noise).
LcResult lcMeasure(int msX) {
  LcResult r = {};
  muxOff();
  digitalWrite(CCAL_EN, LOW);
  delay(5);
  r.f0 = freqMeasure(250);
  digitalWrite(CCAL_EN, HIGH);
  delay(5);
  r.f1 = freqMeasure(250);
  digitalWrite(CCAL_EN, LOW);
  muxOn(MUX_LC);
  delay(10);
  r.fx = freqMeasure(msX);
  muxOff();
  // no oscillation (a resistor or big capacitor kills it) or a coil (fx above f0): not usable
  r.ok = r.f0 > 2e5 && r.f1 > 1e5 && r.f1 < r.f0 * 0.99 && r.fx > 5e4 && r.fx <= r.f0 * 1.0005;
  if (r.ok) {
    r.c0 = C21_F / (float)((r.f0 / r.f1) * (r.f0 / r.f1) - 1);
    r.cPath = r.c0 * (float)((r.f0 / r.fx) * (r.f0 / r.fx) - 1);
  }
  return r;
}

// "lc": oscillator check without touching the terminals (tank alone and with C21).
// Also polls FREQ_IN directly, so a dead counter and a dead oscillator can be told apart.
void cmdLc() {
  muxOff();
  digitalWrite(CCAL_EN, LOW);
  delay(5);
  int highs = 0, edges = 0, last = digitalRead(FREQ_IN);
  for (int i = 0; i < 20000; i++) {
    int v = digitalRead(FREQ_IN);
    highs += v;
    if (v != last) edges++;
    last = v;
  }
  double f0 = freqMeasure(300);
  int w0 = lastWindowCount;
  digitalWrite(CCAL_EN, HIGH);
  delay(5);
  double f1 = freqMeasure(300);
  int w1 = lastWindowCount;
  digitalWrite(CCAL_EN, LOW);
  if (!isfinite(f0)) f0 = 0;          // JSON has no NaN: 0 = not measured
  if (!isfinite(f1)) f1 = 0;
  float c0 = (f0 > 0 && f1 > 0 && f1 < f0) ? C21_F / (float)((f0 / f1) * (f0 / f1) - 1) : 0;
  float l2 = (c0 > 0) ? 1 / (float)(4 * PI * PI * f0 * f0 * c0) : 0;
  out->printf("{\"t\":\"lc\",\"pcnt\":%d,\"api\":\"%s\",\"high\":%.3f,\"edges\":%d,\"f0\":%.0f,\"win0\":%d,"
              "\"f1\":%.0f,\"win1\":%d,\"c0\":%.4g,\"l2\":%.4g}\n",
              pcntReady ? 1 : 0, PCNT_NEW ? "new" : "legacy", highs / 20000.0f, edges, f0, w0, f1, w1, c0, l2);
}

void printLcCap(Ctx& c, const LcResult& lc, float cx) {
  out->printf("{\"t\":\"meas\",\"type\":\"capacitor\",\"farad\":%.4g,\"range\":\"LC\",\"dtms\":-1,\"rough\":0,\"below\":0,"
              "\"method\":\"lc\",\"f0\":%.0f,\"fx\":%.0f,\"c0\":%.4g,\"copen\":%.4g,\"ms\":%lu}\n",
              cx, lc.f0, lc.fx, lc.c0, calCopen, msSince(c));
}

// ---------- small capacitors without the LC oscillator: charge area on 10M (tester 0.9) ----------
// The LC oscillator on the built boards does not run (R28 feeds IN- from IN+, not from the output),
// so small capacitors are measured from the charging curve itself:
//   1. discharge MEASURE_HIGH + part through S7 (L2 is a DC path to ground), mux off: the node floats
//      and the ADS reads its start level x0
//   2. switch to 10M exactly at a DRDY edge and record every 2 kSPS sample until it has settled
//   3. area above the curve: S = sum (x_inf - y_k) * T = (x_inf - x0) * (tau + c)
//      The ADS1220 sinc filter has nulls at the data rate, so the sum of its samples equals the
//      integral of the input: the filter shape drops out, only a constant time offset c stays.
//   4. C' = (S / (x_inf - x0)) / (R * x_inf)   (R * x_inf = 10M in parallel with the leakage)
// c, the node's own capacitance and charge injection are the same every time: "zero open" stores
// C' with empty terminals and every result subtracts it. Noise is a few fF per run; the limit is
// how stable the socket/relay capacitance is (~0.5 pF) and R30 (1 %).
float calCarea = 0;
bool calCareaSet = false;
const float AREA_MIN_F = 1.5e-12f;   // board showed ~0.4-0.5 pF drift between runs with an empty socket
float areaBuf[1000];

bool tankQuiet(int maxMs) {           // comparator bursts after the S7 dump: wait until FREQ_IN is still
  if (!pcntReady) { delay(10); return true; }
  int quiet = 0;
  uint32_t t0 = millis();
  while (millis() - t0 < (uint32_t)maxMs) {
    pcntStop(); pcntClear(); pcntStart();
    delayMicroseconds(1000);
    pcntStop();
    if (pcntRead() == 0) { if (++quiet >= 2) return true; } else quiet = 0;
  }
  return false;
}

bool areaRun(float& cOut) {
  float x;
  uint32_t ts;
  adsFastStart();
  muxOn(MUX_LC);                      // discharge through L2
  delay(2);
  muxOff();                           // node floats (leakage ~0.4 GOhm: drifts < 0.1 %/ms)
  tankQuiet(30);
  for (int i = 0; i < 3; i++) if (!adsSample(x, ts)) return false;   // filter settled on the float level
  float x0 = 0;
  for (int i = 0; i < 4; i++) { if (!adsSample(x, ts)) return false; x0 += x / 4; }
  muxSet(RANGES[RG_10M].addr);        // EN still low: one write switches S1 on
  bool edge = false;
  uint32_t lim = (uint32_t)getCpuFrequencyMhz() * 1500, c0 = ESP.getCycleCount();
  portENTER_CRITICAL(&freqMux);
  while (ESP.getCycleCount() - c0 < lim) {
    if (digitalRead(PIN_DRDY) == LOW) { digitalWrite(MUX_EN, HIGH); edge = true; break; }
  }
  portEXIT_CRITICAL(&freqMux);
  uint32_t tStart = micros();
  if (!edge) return false;
  adsReadData();                      // conversion that ended at the switch
  uint32_t tPrev = tStart;
  int n = 0;
  bool settled = false;
  while (n < 600) {                   // at most 0.3 s per run
    if (!adsSample(x, ts)) return false;
    if (ts - tPrev > 800) return false;   // a conversion was missed: the sum would be wrong
    tPrev = ts;
    areaBuf[n++] = x;
    // settled: two 32-sample means agree within 1e-4 (ADC noise allows that; the tail left
    // over is then < 1e-4 * tau, i.e. < 0.1 pF even with a 10 ms node)
    if (n >= 64 && n % 16 == 0) {
      float a = 0, b = 0;
      for (int j = 0; j < 32; j++) { b += areaBuf[n - 1 - j]; a += areaBuf[n - 33 - j]; }
      if (fabsf(b - a) / 32 < 1e-4f) { settled = true; break; }
    }
  }
  if (!settled) return false;
  float xinf = 0;
  for (int j = 0; j < 32; j++) xinf += areaBuf[n - 1 - j] / 32;
  if (!(xinf - x0 > 0.5f)) return false;
  double T = (tPrev - tStart) / 1e6 / n;
  double S = 0;
  for (int k = 0; k < n; k++) S += (xinf - areaBuf[k]) * T;
  cOut = (float)(S / (xinf - x0) / (RANGES[RG_10M].ohms * xinf));
  if (traceOn)
    out->printf("{\"t\":\"trace\",\"run\":\"area\",\"x0\":%.5f,\"y1\":%.5f,\"y2\":%.5f,\"y5\":%.5f,\"xinf\":%.5f,\"n\":%d,\"T\":%.2f,\"c\":%.3f}\n",
                x0, areaBuf[0], areaBuf[1], areaBuf[4], xinf, n, T * 1e6, cOut * 1e12f);
  return true;
}

// Mean of good runs and its standard error. Needs connectDut(); mux off afterwards.
bool areaMeasure(int runs, float& c, float& se) {
  float v[24];
  int n = 0;
  uint32_t t0 = millis();
  for (int i = 0; i < runs + 3 && n < runs && n < 24 && millis() - t0 < 2500; i++) {
    float ci;
    if (areaRun(ci)) v[n++] = ci;
  }
  muxOn(MUX_LC);                      // leave the part discharged (it sat at ~2.4 V after each run)
  delay(3);
  muxOff();
  if (n < (runs + 1) / 2) return false;
  float m = 0, q = 0;
  for (int i = 0; i < n; i++) m += v[i] / n;
  for (int i = 0; i < n; i++) q += (v[i] - m) * (v[i] - m);
  c = m;
  se = n > 1 ? sqrtf(q / (n - 1) / n) : 0;
  return true;
}

void printAreaCap(Ctx& c, float cx, float se) {
  out->printf("{\"t\":\"meas\",\"type\":\"capacitor\",\"farad\":%.4g,\"range\":\"10M\",\"dtms\":-1,\"rough\":0,\"below\":0,"
              "\"method\":\"area\",\"se\":%.3g,\"node\":%.4g,\"raw\":\"%s\",\"ms\":%lu}\n", cx, se, calCarea, rawInfo, msSince(c));
}

// Before calling a part "open": look for a small capacitor (charge area; LC if it ever runs).
void printOpen(Ctx& c, float x) {
  int lcState = 0;   // 0 not tried / failed, 1 nothing above the limit, 2 no socket zero yet
  if (calCareaSet) {
    float cm, se;
    uint32_t ta = millis();
    if (areaMeasure(6, cm, se)) {
      float cx = cm - calCarea;
      size_t L = strlen(rawInfo);
      snprintf(rawInfo + L, sizeof(rawInfo) - L, "%sarea %.2f pF - node %.2f pF = %.2f pF (±%.3f), %lu ms",
               L ? " | " : "", cm * 1e12f, calCarea * 1e12f, cx * 1e12f, se * 1e12f, (unsigned long)(millis() - ta));
      if (cx > AREA_MIN_F && cx > 4 * se) { printAreaCap(c, cx, se); return; }
      lcState = 1;
    } else {
      size_t L = strlen(rawInfo);
      snprintf(rawInfo + L, sizeof(rawInfo) - L, "%sarea method failed (no settled run)", L ? " | " : "");
    }
  } else if (calCopenSet) {
    LcResult lc = lcMeasure(500);
    if (lc.ok) {
      float cx = lc.cPath - calCopen;
      if (cx > LC_MIN_F) { printLcCap(c, lc, cx); return; }
      lcState = 1;
    }
  } else {
    lcState = 2;
  }
  out->printf("{\"t\":\"meas\",\"type\":\"open\",\"x\":%.6f,\"lc\":%d,\"raw\":\"%s\",\"ms\":%lu}\n",
              x, lcState, rawInfo, msSince(c));
}

void printRes(Ctx& c, int r, float x, float sd) {
  float R = resistance(r, x);
  float sdR = RANGES[r].ohms * sd / ((1 - x) * (1 - x));
  out->printf("{\"t\":\"meas\",\"type\":\"%s\",\"ohm\":%.6g,\"sd\":%.3g,\"range\":\"%s\",\"x\":%.6f,\"ms\":%lu}\n",
              c.inductive ? "inductor" : "resistor", R, sdR, RANGES[r].name, x, msSince(c));
}

// flag: 0 = good, 1 = rough (outside a good range), 2 = upper bound
void printCap(Ctx& c, const Run& run, float C, float dt, int flag) {
  if (!(C > 0 && C < 1)) {
    sendErr("measure", "capacitor: no usable charging curve");
    return;
  }
  if (C < 2e-9f && calCareaSet) {    // small: the charge-area method is far more precise
    float cm, se;
    if (areaMeasure(6, cm, se)) {
      float cx = cm - calCarea;
      if (cx > AREA_MIN_F && cx > 4 * se) { printAreaCap(c, cx, se); return; }
      // it sees nothing: the RC estimate came from the node itself, not from a part
      snprintf(rawInfo, sizeof(rawInfo), "RC estimate %.1f pF, area %.2f pF - node %.2f pF = %.2f pF (±%.3f)",
               C * 1e12f, cm * 1e12f, calCarea * 1e12f, cx * 1e12f, se * 1e12f);
      out->printf("{\"t\":\"meas\",\"type\":\"open\",\"x\":%.6f,\"lc\":1,\"raw\":\"%s\",\"ms\":%lu}\n",
                  run.xInf, rawInfo, msSince(c));
      return;
    }
  }
  if (C < 10e-9f && calCopenSet) {   // small: the LC method is far more precise than RC timing
    LcResult lc = lcMeasure(500);
    if (lc.ok && lc.cPath - calCopen > LC_MIN_F) { printLcCap(c, lc, lc.cPath - calCopen); return; }
  }
  out->printf("{\"t\":\"meas\",\"type\":\"capacitor\",\"farad\":%.4g,\"range\":\"%s\",\"dtms\":%.2f,"
              "\"rough\":%d,\"below\":%d,\"ms\":%lu}\n",
              C, RANGES[run.r].name, dt, flag == 1 ? 1 : 0, flag == 2 ? 1 : 0, msSince(c));
}

bool vfAt(Ctx& c, int r, float& vf, float& i) {
  Run q = fastRun(r, 60, F_FLAT, 0.12f, 0.30f);
  if (!q.ok) return false;
  if (falling(q)) c.inductive = true;
  float x, sd;
  if (!preciseOn(r, x, sd)) return false;
  vf = x * VREF;
  i = (1 - x) * VREF / RANGES[r].ohms;
  return true;
}

void diodeResult(Ctx& c) {
  float v1, i1, v2, i2;
  if (!vfAt(c, RG_1K, v1, i1) || !vfAt(c, RG_10K, v2, i2)) {
    sendErr("measure", "ADS1220 not responding");
    return;
  }
  if (v1 > 0.98f * VREF) {
    out->printf("{\"t\":\"meas\",\"type\":\"diode\",\"open\":1,\"ms\":%lu}\n", msSince(c));
    return;
  }
  out->printf("{\"t\":\"meas\",\"type\":\"diode\",\"vf\":%.4f,\"if\":%.4g,\"vf2\":%.4f,\"if2\":%.4g,\"raw\":\"%s\",\"ms\":%lu}\n",
              v1, i1, v2, i2, rawInfo, msSince(c));
}

// ---------- capacitor ----------
// `run` is the first run that showed charging. Up to 4 runs pick the range where the
// timing takes ~0.2 s; a nearly full small capacitor is bled down in between.
void measureCap(Ctx& c, Run run) {
  c.charged = true;
  for (int attempt = 0; attempt < 4; attempt++) {
    if (!run.ok) { sendErr("measure", "ADS1220 not responding"); return; }
    float dt = (run.tA > 0 && run.tB > 0) ? run.tB - run.tA : -1;
    if (run.full && dt >= 10) { printCap(c, run, capFromRun(run, true), dt, 0); return; }
    float cEst = capEstimate(run);
    int r = cEst > 0 ? bestRangeC(cEst) : (run.r < RG_10M ? run.r + 1 : RG_10M);
    if (r == run.r && run.full) {   // already the best range: report what it gives
      if (dt > 0) printCap(c, run, capFromRun(run, true), dt, 1);
      else if (cEst > 0) printCap(c, run, cEst, -1, (r == RG_10M && run.xFirst > 0.9f) ? 2 : 1);
      else sendErr("measure", "capacitor: no usable charging curve");
      return;
    }
    muxOff();   // the capacitor holds about run.xLast now
    float xs = run.xLast;
    float xa = xs + 0.02f;
    if (xs > 0.7f) {   // nearly full: only small capacitors get here, they bleed down fast
      const char* e = rearm();
      if (e) { sendErr("measure", e); return; }
      xa = 0.12f;      // start is now somewhere below 0.08 (0.2 V)
    }
    float tau = RANGES[r].ohms * (cEst > 0 ? cEst : 1e-9f);          // s
    float span = (1 - xa) * (1 - expf(-1.5f / tau));                  // timing <= ~1.5 s
    float xb = xa + constrain(span, 0.05f, 0.18f);
    if (r == RG_10M) {   // 10 ms of samples are skipped on 10M: time higher up the curve
      xa = fmaxf(xa, 0.45f);
      xb = fminf(xa + 0.35f, 0.92f);
    }
    bool slow = r >= RG_1M;   // fast enough to wait for the end value (leakage correction)
    float tB = tau * logf((1 - (xa - 0.02f)) / (1 - xb)) * 1000;     // ms
    float maxMs = constrain(slow ? 7 * tau * 1000 + 100 : 2 * tB + 100, 100.0f, 3000.0f);
    run = fastRun(r, maxMs, slow ? F_FLAT : F_STOP_B, xa, xb);
  }
  sendErr("measure", "capacitor: the range search did not settle");
}

// ---------- transistors (base/gate on T3) ----------
// Pin order (T1-T3-T2): NPN C-B-E, PNP E-B-C, N-MOSFET D-G-S, P-MOSFET S-G-D.
// T1 is fed from 2.5 V through the 1k range, T2 is ground, T3 is driven through R_B3 (1k).
//   NPN:  I_B = (U_DRV - U_B) / R_B3,  I_C = (U_t - U_T1) / R_ref
//   PNP:  I_B = (U_B - U_DRV) / R_B3,  I_E = (U_t - U_T1) / R_ref,  I_C = I_E - I_B
// U_DRV is read on AIN3 with K_ISO3 open (firmware.md: "U_DRV via AIN3 around each hFE point").

// move: "" | "right" (slide one hole right: 1->2, 2->3, 3->1) | "left" (1->3, 2->1, 3->2) | "turn"
void printHint(Ctx& c, const char* msg, const char* move = "") {
  out->printf("{\"t\":\"meas\",\"type\":\"hint\",\"msg\":\"%s\",\"move\":\"%s\",\"raw\":\"%s\",\"ms\":%lu}\n",
              msg, move, rawInfo, msSince(c));
}

// Guided search for 3-leg parts the check cannot place (tester 0.9): the third leg reacts, but no
// known pattern fits this position. Slide / turn through all six pin orders (top row 1 2 3 1 2 3 2).
uint32_t guideMs = 0;
int guideStep = 0;
void guideReset() { guideStep = 0; guideMs = 0; }

void printGuide(Ctx& c) {
  if (!guideMs || millis() - guideMs > 120000) guideStep = 0;
  guideMs = millis();
  guideStep++;
  char msg[200];
  const char* move = "right";
  if (guideStep == 3) {
    move = "turn";
    snprintf(msg, sizeof(msg), "pin 3 reacts but no known pattern fits (position %d of 6): turn the part around in the same holes and measure again", guideStep);
  } else if (guideStep >= 6) {
    move = "";
    snprintf(msg, sizeof(msg), "no transistor, MOSFET or thyristor pattern in any of the six positions: probably an IC, a regulator or a damaged part");
    guideReset();
  } else {
    snprintf(msg, sizeof(msg), "pin 3 reacts but no known pattern fits (position %d of 6): slide the part one hole to the right and measure again", guideStep);
  }
  printHint(c, msg, move);
}

// Average of n fast samples on AIN0 (ADS in fast mode)
float fastAvg(int n) {
  for (int attempt = 0; attempt < 2; attempt++) {
    float x, s = 0;
    uint32_t t;
    int got = 0;
    adsSample(x, t);    // drop results older than the last settle
    adsSample(x, t);
    for (int i = 0; i < n && adsSample(x, t); i++) { s += x; got++; }
    if (got == n) return s / n;
    adsRecover();
    delay(5);
  }
  return NAN;
}

// Successive approximation on the drive duty until AIN0 reads xT.
// dir +1: more duty = more current (NPN, N-MOS); dir -1: less duty = more current (PNP, P-MOS).
int driveSearch(float xT, int dir, float& xEnd) {
  adsFastStart();
  int lo = 0, hi = DUTY_MAX;
  for (int i = 0; i < 12; i++) {
    int mid = (lo + hi) / 2;
    driveSet(mid);
    delay(50);                          // 5 tau of the 10k/1uF filter
    float x = fastAvg(12);
    if (isnan(x)) return -1;
    bool tooLittle = x > xT;            // T1 still too high: not enough current yet
    if (tooLittle == (dir > 0)) lo = mid; else hi = mid;
  }
  int d = (lo + hi) / 2;
  driveSet(d);
  delay(80);
  xEnd = fastAvg(16);
  return isnan(xEnd) ? -1 : d;
}

// Gain below ~15 in one placement (or the "swapped" hint): remembered for 2 minutes. If the next
// placement is low again, the part shows no transistor action either way (tester 0.9).
uint32_t lowGainMs = 0;
bool lowGainBefore() { return lowGainMs && millis() - lowGainMs < 120000; }

void printNoTransistor(Ctx& c) {
  lowGainMs = 0;
  out->printf("{\"t\":\"meas\",\"type\":\"notransistor\",\"raw\":\"%s\",\"ms\":%lu}\n", rawInfo, msSince(c));
}

// Working point ~1.25 mA (T1 at 1.25 V), then hFE and Vbe.
// iLeak: current T1 -> T2 with T3 not connected (I_CEO-like), subtracted from I_C.
void measureBjt(Ctx& c, bool npn, float iLeak) {
  float xEnd;
  if (driveSearch(0.5f, npn ? 1 : -1, xEnd) < 0) { driveSet(0); sendErr("measure", "ADS1220 not responding"); return; }
  float vT1 = adsVolts(ADS_AIN0, 2);   // collector (NPN) / emitter (PNP)
  float uB = adsVolts(ADS_AIN3, 2);
  relayWrite(R_ISO3, false);            // let go of the base: AIN3 now shows U_DRV itself
  delay(15);
  float uDrv = adsVolts(ADS_AIN3, 2);
  driveSet(0);
  if (isnan(vT1) || isnan(uB) || isnan(uDrv)) { sendErr("measure", "ADS1220 not responding"); return; }
  float i1 = (VREF - vT1) / RANGES[RG_1K].ohms;      // through R_ref: I_C (NPN) / I_E (PNP)
  float iB = (npn ? uDrv - uB : uB - uDrv) / R_B3;
  if (!(iB > 1e-7f)) { printHint(c, "no base current: check the pin order"); return; }
  float iC = (npn ? i1 : i1 - iB) - iLeak;
  if (iC < 0) iC = 0;
  float vbe = npn ? uB : vT1 - uB;
  float hfe = iC / iB;
  bool low = hfe < 15;
  if (low && lowGainBefore()) { printNoTransistor(c); return; }   // low in both placements
  lowGainMs = low ? millis() : 0;
  // emitter and collector swapped: the transistor runs backwards with a gain of only ~1-10
  out->printf("{\"t\":\"meas\",\"type\":\"bjt\",\"pol\":\"%s\",\"hfe\":%.4g,\"vbe\":%.4f,\"ic\":%.4g,\"ib\":%.4g,"
              "\"vce\":%.3f,\"leak\":%.4g,\"exact\":%d,\"swapped\":%d,\"raw\":\"%s\",\"ms\":%lu}\n",
              npn ? "npn" : "pnp", hfe, vbe, iC, iB, vT1, iLeak,
              fabsf(xEnd - 0.5f) < 0.1f ? 1 : 0, low ? 1 : 0, rawInfo, msSince(c));
}

// Gate threshold at I_D = 1 mA (T1 at 1.5 V)
void measureMosfet(Ctx& c, bool nch) {
  float xEnd;
  if (driveSearch(0.6f, nch ? 1 : -1, xEnd) < 0) { driveSet(0); sendErr("measure", "ADS1220 not responding"); return; }
  float vT1 = adsVolts(ADS_AIN0, 2);   // drain (N) / source (P)
  float uG = adsVolts(ADS_AIN3, 2);
  driveSet(0);
  if (isnan(vT1) || isnan(uG)) { sendErr("measure", "ADS1220 not responding"); return; }
  float id = (VREF - vT1) / RANGES[RG_1K].ohms;
  float vth = nch ? uG : uG - vT1;     // source at ground (N) / on T1 (P)
  out->printf("{\"t\":\"meas\",\"type\":\"mosfet\",\"ch\":\"%s\",\"vth\":%.4f,\"id\":%.4g,\"exact\":%d,\"raw\":\"%s\",\"ms\":%lu}\n",
              nch ? "n" : "p", vth, id, fabsf(xEnd - 0.6f) < 0.1f ? 1 : 0, rawInfo, msSince(c));
}

// Does T3 switch the T1-T2 path? Prints a result and returns true if it found something.
bool measureTransistor(Ctx& c) {
  muxOn(RANGES[RG_1K].addr);
  float xPre = adsVolts(ADS_AIN0, 1) / VREF;   // T1-T2 with T3 not connected yet
  // drive voltages with K_ISO3 still open (AIN3 = U_DRV)
  driveSet(DUTY_MAX);
  delay(80);
  float uHi = adsVolts(ADS_AIN3, 1);
  driveSet(0);
  delay(80);
  float uLo = adsVolts(ADS_AIN3, 1);
  const char* e = connectT3();
  if (e) { sendErr("measure", e); return true; }
  driveSet(DUTY_MAX);
  delay(80);
  float xHi = adsVolts(ADS_AIN0, 1) / VREF, bHi = adsVolts(ADS_AIN3, 1);
  driveSet(0);
  delay(80);
  float xLo = adsVolts(ADS_AIN0, 1) / VREF, bLo = adsVolts(ADS_AIN3, 1);
  if (isnan(uHi) || isnan(uLo) || isnan(xHi) || isnan(xLo) || isnan(bHi) || isnan(bLo)) {
    sendErr("measure", "ADS1220 not responding");
    return true;
  }
  // volts on pin 1 (T1) and pin 3 (T3); drive = U_DRV with T3 not connected
  snprintf(rawInfo, sizeof(rawInfo),
           "T1 alone %.3f V | drive %.3f / %.3f V | drive high: T1 %.3f V, T3 %.3f V | drive low: T1 %.3f V, T3 %.3f V",
           xPre * VREF, uHi, uLo, xHi * VREF, bHi, xLo * VREF, bLo);
  // Current out of T3 at high drive (iHi) / into T3 at low drive (iLo); 1 mV across R_B3 = 1 uA.
  // A base takes current, a gate none. Pin 2 is ground and pin 1 is fed from 2.5 V, so only
  // these junction directions can be seen: 1->2, 1->3, 3->2 (and 3->1 hidden behind 1's feed).
  float iHi = (uHi - bHi) / R_B3;
  float iLo = (bLo - uLo) / R_B3;
  bool baseHi = iHi > 1e-6f;
  bool baseLo = iLo > 1e-6f;
  // Leakage (I_CEX) with the transistor held off: NPN with the base at 0 V (drive low), PNP with
  // the base above the emitter (drive high). Not "T1 alone": a PNP conducts by itself there,
  // because its base rests on T3's ~270 kOhm to ground. Below 0.1 uA ignored.
  float iLeakN = (1 - xLo) * VREF / RANGES[RG_1K].ohms;
  float iLeakP = (1 - xHi) * VREF / RANGES[RG_1K].ohms;
  if (!(iLeakN > 1e-7f)) iLeakN = 0;
  if (!(iLeakP > 1e-7f)) iLeakP = 0;
  if (xHi < xLo - 0.1f) {          // high drive turns it on: NPN or N-channel
    // switched off it must not conduct: if it does, a body diode / junction sits 1->2
    if (xLo < 0.9f) {
      if (lowGainBefore()) { printNoTransistor(c); return true; }
      lowGainMs = millis();
      printHint(c, baseHi ? "1 and 2 swapped (emitter on 1, collector on 2): turn the part around in the same holes"
                          : "drain and source swapped (body diode conducts 1 to 2): turn the part around in the same holes", "turn");
      return true;
    }
    guideReset();
    if (baseHi) measureBjt(c, true, iLeakN); else { lowGainMs = 0; measureMosfet(c, true); }
    return true;
  }
  if (xLo < xHi - 0.1f) {          // low drive turns it on: PNP or P-channel
    if (xHi < 0.9f) {
      if (lowGainBefore()) { printNoTransistor(c); return true; }
      lowGainMs = millis();
      printHint(c, baseLo ? "1 and 2 swapped (collector on 1, emitter on 2): turn the part around in the same holes"
                          : "source and drain swapped (body diode conducts 1 to 2): turn the part around in the same holes", "turn");
      return true;
    }
    guideReset();
    if (baseLo) measureBjt(c, false, iLeakP); else { lowGainMs = 0; measureMosfet(c, false); }
    return true;
  }
  if (xPre > 0.9f && xHi < 0.5f && xLo < 0.5f) {
    printHint(c, "T1-T2 stays on after the drive on T3 is removed: thyristor/triac? (not supported yet)");
    return true;
  }
  bool static12 = xHi < 0.9f && xLo < 0.9f;   // 1->2 conducts whatever T3 does
  // a silicon junction from pin 1 to ground clamps pin 1 at ~0.45-0.85 V
  bool clamp1 = xLo * VREF > 0.4f && xLo * VREF < 0.9f && xHi * VREF > 0.4f && xHi * VREF < 0.9f;
  // diode from 3 to 2: T3 clamps at a junction voltage while current flows out of it
  bool diode32 = iHi > 50e-6f && bHi > 0.45f && bHi < 0.85f;
  // diode from 1 to 3: current into T3 with a junction voltage between pin 1 and pin 3
  float v13 = xLo * VREF - bLo;
  bool diode13 = iLo > 30e-6f && v13 > 0.35f && v13 < 0.85f;
  if (static12 && clamp1 && diode32) {
    // 1->2 and 3->2: pin 2 is the common cathode -> PNP base
    printHint(c, "PNP with its base on 2: the base belongs on 3. Slide the part one hole to the right (2 to 3, 1 to 2, 3 to 1)", "right");
    return true;
  }
  if (static12 && clamp1 && diode13) {
    // 1->2 and 1->3: pin 1 is the common anode -> NPN base
    printHint(c, "NPN with its base on 1: the base belongs on 3. Slide the part one hole to the left (1 to 3, 2 to 1, 3 to 2)", "left");
    return true;
  }
  // junction from 3 to 1: T3 driven to ~3.1 V pushes current into pin 1 (fed at 2.5 V through 1k)
  float v31 = bHi - xHi * VREF;
  bool diode31 = iHi > 30e-6f && v31 > 0.35f && v31 < 0.85f && !diode32;
  if (!static12 && diode31 && !diode13) {
    // pin 1 is a cathode reached from 3: PNP base on 1 (E/C on 2, 3)
    printHint(c, "PNP with its base on 1 (junction from 3 to 1): the base belongs on 3. Slide the part one hole to the left (1 to 3, 2 to 1, 3 to 2)", "left");
    return true;
  }
  if (!static12 && diode32) {
    printHint(c, "only a diode from 3 to 2 (anode on 3). A transistor? Check that all three legs sit in holes 1, 2 and 3");
    return true;
  }
  // pin 3 takes or gives current, but nothing above fits this position: guide through the others
  if (diode13 || diode31 || iHi > 20e-6f || iLo > 20e-6f) {
    printGuide(c);
    return true;
  }
  return false;
}

// ---------- 24 V mode: voltage across the part at ~5.7 mA ----------
// Sequence (firmware.md rule 7): T2 first, K2 only while K_ISO1 is open, 24 V on, then T1.
// Off: T1 first, 24 V off, K2 back (K_ISO1 open), T2.
// Called with only T2 connected (connectT2).
void measure24(Ctx& c) {
  relayWrite(R_K2, true);          // MSR_1 -> current source (K_ISO1 is open)
  delay(10);
  digitalWrite(EN_BOOST, HIGH);
  delay(60);
  float voc = adsVolts(ADS_AIN2, 1) * DIV24;   // open-circuit voltage, still away from T1
  float v = NAN;
  float vmin = NAN, vmax = NAN;
  int flips = 0;
  if (voc > 15) {
    relayWrite(R_ISO1, true);
    delay(30);
    v = adsVolts(ADS_AIN2, 2) * DIV24;
    // LED range: watch ~1.1 s for a flashing / colour-cycling LED (an IC inside switches the current)
    if (v > 1.5f && v < 8.0f) {
      float w[20];
      int m = 0;
      for (int k = 0; k < 20; k++) { float vk = adsVolts(ADS_AIN2, 1) * DIV24; if (!isnan(vk)) w[m++] = vk; }
      if (m > 4) {
        vmin = vmax = w[0];
        for (int k = 1; k < m; k++) { vmin = fminf(vmin, w[k]); vmax = fmaxf(vmax, w[k]); }
        float mid = (vmin + vmax) / 2;
        for (int k = 1; k < m; k++) if ((w[k] > mid) != (w[k - 1] > mid)) flips++;
      }
    }
    relayWrite(R_ISO1, false);
    delay(10);
  }
  digitalWrite(EN_BOOST, LOW);
  delay(100);                      // let the 24 V node run down before K2 goes back
  relayWrite(R_K2, false);
  delay(10);
  if (isnan(voc)) { sendErr("measure", "ADS1220 not responding"); return; }
  if (voc <= 15) {
    snprintf(measMsg, sizeof(measMsg), "24 V supply not working (open-circuit %.1f V)", voc);
    sendErr("measure", measMsg);
    return;
  }
  if (isnan(v)) { sendErr("measure", "ADS1220 not responding"); return; }
  float i = I_SRC - v / 110e3;     // the divider takes U / 110 kOhm
  bool flash = !isnan(vmin) && vmax - vmin > 0.2f && flips >= 2;
  out->printf("{\"t\":\"meas\",\"type\":\"v24\",\"v\":%.4f,\"i\":%.4g,\"voc\":%.2f,\"open\":%d,\"flash\":%d,"
              "\"vmin\":%.3f,\"vmax\":%.3f,\"flips\":%d,\"ms\":%lu}\n",
              v, i, voc, v > voc - 1.0f ? 1 : 0, flash ? 1 : 0, isnan(vmin) ? 0.0f : vmin, isnan(vmax) ? 0.0f : vmax, flips, msSince(c));
}

// ---------- regulator test (78Lxx): IN on 1, GND on 2, OUT on 3 ----------
// IN gets the 24 V current source (5.7 mA, ~20 V), GND is T2, OUT stays on T3's own sense
// divider (K_ISO3 is NEVER closed here: up to 20 V would reach CORE_3 / AIN3 and the OPA2333).
// Only for regulators whose input takes >= 25 V (78L05-78L15, not LDOs like MCP1700/HT73xx).
float senseVolts(int i, int ms) {   // average of T<i>'s sense tap, in volts at the terminal
  uint32_t sum = 0, n = 0, t0 = millis();
  while (millis() - t0 < (uint32_t)ms) { sum += analogReadMilliVolts(ADC_T[i]); n++; }
  return n ? (float)sum / n * DIVIDER / 1000.0f : NAN;
}

void measureReg(Ctx& c) {
  relayWrite(R_K2, true);          // MSR_1 -> current source (K_ISO1 is open)
  delay(10);
  digitalWrite(EN_BOOST, HIGH);
  delay(60);
  float voc = adsVolts(ADS_AIN2, 1) * DIV24;
  float vin = NAN, vout = NAN;
  if (voc > 15) {
    relayWrite(R_ISO1, true);
    delay(100);                    // regulator start-up
    vin = adsVolts(ADS_AIN2, 2) * DIV24;
    vout = senseVolts(2, 150);
    relayWrite(R_ISO1, false);
    delay(10);
  }
  digitalWrite(EN_BOOST, LOW);
  delay(100);                      // 24 V node down before K2 goes back
  relayWrite(R_K2, false);
  delay(10);
  if (isnan(voc)) { sendErr("measure", "ADS1220 not responding"); return; }
  if (voc <= 15) {
    snprintf(measMsg, sizeof(measMsg), "24 V supply not working (open-circuit %.1f V)", voc);
    sendErr("measure", measMsg);
    return;
  }
  if (isnan(vin) || isnan(vout)) { sendErr("measure", "ADS1220 not responding"); return; }
  static const float NOM[] = {3.3f, 5.0f, 6.0f, 8.0f, 9.0f, 10.0f, 12.0f, 15.0f};
  float nom = 0;
  for (float n : NOM) if (fabsf(vout / n - 1) < 0.06f) nom = n;   // 5 % part + ~1 % reading
  const char* st;
  if (vout < 0.3f) st = "none";                 // dead, wrong way round, 79Lxx, not a regulator
  else if (vin < vout + 1.5f) st = "dropout";   // input pulled down: > 5.7 mA, shorted, or 78L18+
  else if (nom > 0) st = "ok";
  else st = "odd";
  out->printf("{\"t\":\"meas\",\"type\":\"reg\",\"vin\":%.3f,\"vout\":%.3f,\"voc\":%.2f,\"nom\":%.1f,"
              "\"st\":\"%s\",\"ms\":%lu}\n", vin, vout, voc, nom, st, msSince(c));
}

// ---------- potentiometer / trimmer: track on 1-2, wiper on 3 (tester 0.9) ----------
// The wiper is a voltage source with a resistance (Thevenin). T3 is driven at two levels; the
// node voltage where no current flows through R_B3 is the wiper's open-circuit voltage, the slope
// its resistance. Position = U_wiper / U_T1 (pin 2 is ground). With the 1k feed the reading
// includes T3's ~270 kOhm sense path only while K_ISO3 is open (track resistance), not here.
bool measureWiper(Ctx& c, int r, float R1, bool verbose) {
  muxOn(RANGES[r].addr);
  delay(5);
  // U_DRV at two duties, K_ISO3 open (AIN3 shows the drive itself)
  driveSet(DUTY_MAX / 4);  delay(80); float u1 = adsVolts(ADS_AIN3, 1);
  driveSet(DUTY_MAX * 3 / 4); delay(80); float u2 = adsVolts(ADS_AIN3, 1);
  driveSet(0);
  muxOff();                        // T1 unfed: T1/T3 run down through the track (rule 4)
  delay(30);
  const char* e = connectT3();
  if (e) { if (verbose) sendErr("measure", e); return verbose; }
  muxOn(RANGES[r].addr);
  driveSet(DUTY_MAX / 4);  delay(80);
  float b1 = adsVolts(ADS_AIN3, 1), t1 = adsVolts(ADS_AIN0, 1);
  driveSet(DUTY_MAX * 3 / 4); delay(80);
  float b2 = adsVolts(ADS_AIN3, 1), t2 = adsVolts(ADS_AIN0, 1);
  driveSet(0);
  delay(30);
  relayWrite(R_ISO3, false);
  delay(10);
  if (isnan(u1) || isnan(u2) || isnan(b1) || isnan(b2) || isnan(t1) || isnan(t2)) {
    if (verbose) sendErr("measure", "ADS1220 not responding");
    return verbose;
  }
  float i1 = (u1 - b1) / R_B3, i2 = (u2 - b2) / R_B3;   // out of the drive into the wiper
  snprintf(rawInfo, sizeof(rawInfo), "drive %.3f / %.3f V | T3 %.3f / %.3f V | T1 %.3f / %.3f V", u1, u2, b1, b2, t1, t2);
  if (fabsf(i2 - i1) < 3e-6f) {    // T3 takes no current: nothing on pin 3
    if (verbose) printHint(c, "a resistor between 1 and 2 but nothing on 3: put the wiper (middle leg) on 3");
    return verbose;
  }
  float k = -i1 / (i2 - i1);       // interpolate to zero current
  float uw = b1 + k * (b2 - b1);
  float ut = t1 + k * (t2 - t1);
  float rw = -(b2 - b1) / (i2 - i1);
  if (!(ut > 0.05f) || rw < 0) {
    if (verbose) printHint(c, "pin 3 does not behave like a wiper: ends on 1 and 2, wiper on 3");
    return verbose;
  }
  float pos = constrain(uw / ut, 0.0f, 1.0f);
  out->printf("{\"t\":\"meas\",\"type\":\"pot\",\"ohm\":%.6g,\"pos\":%.4f,\"rw\":%.4g,\"uw\":%.4f,\"ut\":%.4f,\"range\":\"%s\",\"raw\":\"%s\",\"ms\":%lu}\n",
              R1, pos, rw, uw, ut, RANGES[r].name, rawInfo, msSince(c));
  return true;
}

void measurePot(Ctx& c) {
  Run p = fastRun(RG_1M, 2000, F_FLAT | F_SLOW, 0.12f, 0.30f);
  if (!p.ok) { sendErr("measure", "ADS1220 not responding"); return; }
  float R0 = resistanceFast(RG_1M, p.xInf);
  if (!(R0 < 1e8f)) { printHint(c, "no track between 1 and 2: the two end legs go on 1 and 2, the wiper on 3"); return; }
  int r = bestRangeR(R0);
  float x1, sd1;
  if (!preciseOn(r, x1, sd1)) { sendErr("measure", "ADS1220 not responding"); return; }
  measureWiper(c, r, resistance(r, x1), true);
}

// ---------- TL431 shunt reference: K on 1, A on 2, REF on 3 (tester 0.9) ----------
// K gets the 24 V current source (5.7 mA, ~20 V when the TL431 is off), REF is driven from T3
// (0 to ~3.1 V through 1 kOhm, read on AIN3). A binary search finds the REF voltage where the
// cathode collapses: that is V_ref (2.495 V for a TL431). Not for the TLV431 (cathode max 6 V).
void measureTL431(Ctx& c) {
  const char* e = connectT3();     // REF on the drive at 0 V (rule 4 check inside)
  if (e) { sendErr("measure", e); return; }
  relayWrite(R_K2, true);          // MSR_1 -> current source (K_ISO1 is open)
  delay(10);
  digitalWrite(EN_BOOST, HIGH);
  delay(60);
  float voc = adsVolts(ADS_AIN2, 1) * DIV24;
  float vkOff = NAN, vkOn = NAN, vref = NAN;
  bool sw = false;
  if (voc > 15) {
    relayWrite(R_ISO1, true);
    delay(30);
    vkOff = adsVolts(ADS_AIN2, 1) * DIV24;          // REF at 0 V: off
    int lo = 0, hi = DUTY_MAX;
    driveSet(hi);
    delay(60);
    vkOn = adsVolts(ADS_AIN2, 1) * DIV24;           // REF at ~3.1 V: should be on
    if (vkOff > voc - 2.0f && vkOn < vkOff / 2) {
      sw = true;
      for (int i = 0; i < 12; i++) {
        int mid = (lo + hi) / 2;
        driveSet(mid);
        delay(60);                                    // 6 tau of the 10k/1uF drive filter
        float vk = adsVolts(ADS_AIN2, 1) * DIV24;
        if (isnan(vk)) break;
        if (vk < vkOff / 2) hi = mid; else lo = mid;
      }
      driveSet(hi);
      delay(60);
      vref = adsVolts(ADS_AIN3, 2);                   // REF pin itself (it takes only ~2 uA)
    }
    relayWrite(R_ISO1, false);
    delay(10);
  }
  driveSet(0);
  digitalWrite(EN_BOOST, LOW);
  delay(100);
  relayWrite(R_K2, false);
  delay(10);
  if (isnan(voc)) { sendErr("measure", "ADS1220 not responding"); return; }
  if (voc <= 15) {
    snprintf(measMsg, sizeof(measMsg), "24 V supply not working (open-circuit %.1f V)", voc);
    sendErr("measure", measMsg);
    return;
  }
  out->printf("{\"t\":\"meas\",\"type\":\"tl431\",\"sw\":%d,\"vref\":%.4f,\"vkoff\":%.3f,\"vkon\":%.3f,\"voc\":%.2f,\"ms\":%lu}\n",
              sw ? 1 : 0, isnan(vref) ? 0.0f : vref, isnan(vkOff) ? 0.0f : vkOff, isnan(vkOn) ? 0.0f : vkOn, voc, msSince(c));
}

// ---------- automatic: resistor / capacitor / diode / open ----------
void measureAuto(Ctx& c) {
  // 1) probe on 1M (at most 2.5 uA): charging = capacitor, otherwise a steady ratio
  Run p = fastRun(RG_1M, 2000, F_FLAT | F_SLOW, 0.12f, 0.30f);
  if (!p.ok) { sendErr("measure", "ADS1220 not responding"); return; }
  if (charging(p)) { measureCap(c, p); return; }

  int r;
  if (!(resistanceFast(RG_1M, p.xInf) < 100e6f)) {   // above ~100 MOhm on 1M: open for this range
    // looks open on 1M: small capacitors (already full) and > 100 MOhm show up on 10M
    const char* e = rearm();
    if (e) { sendErr("measure", e); return; }
    Run q = fastRun(RG_10M, 500, F_FLAT, 0.45f, 0.80f);
    if (!q.ok) { sendErr("measure", "ADS1220 not responding"); return; }
    // Only a curve still low after the 10 ms skip counts here (> ~1.5 nF). The node itself
    // (relays, mux, socket, ADC input) charges with a few ms on 10M and starts wherever the
    // charge sharing after rearm left it, so a "small capacitor" decision from this run is
    // unreliable (0.9 showed ~496 pF on an empty socket). Small ones: area method in printOpen.
    if (charging(q) && q.xFirst < 0.45f) { measureCap(c, q); return; }
    if (!(resistanceFast(RG_10M, q.xInf) < 1e9f)) {
      // T1-T2 open: an NPN / N-MOSFET with its base / gate on T3?
      if (!measureTransistor(c)) printOpen(c, q.xInf);
      return;
    }
    r = RG_10M;
  } else {
    r = bestRangeR(resistanceFast(RG_1M, p.xInf));
    // the best range drives more current: look again for slow charging or a coil
    Run q = fastRun(r, 100, F_FLAT | F_RISE, 0.12f, 0.30f);
    if (!q.ok) { sendErr("measure", "ADS1220 not responding"); return; }
    // slow charging on the best range: a capacitor (in parallel with a resistance). A clear rise,
    // not ~1 mV of drift (that took an empty socket into the capacitor branch on the board).
    if (rising(q) && q.xLast - q.xFirst > 0.003f) { measureCap(c, q); return; }
    if (falling(q)) c.inductive = true;
  }

  float x1, sd1;
  if (!preciseOn(r, x1, sd1)) { sendErr("measure", "ADS1220 not responding"); return; }
  float R1 = resistance(r, x1);
  if (!(R1 < 1e9f)) {
    if (!measureTransistor(c)) printOpen(c, x1);
    return;
  }

  // 2) the same part at another current: a resistor reads the same, a diode does not
  bool nonlinear = false;
  if (x1 > 0.02f && x1 < 0.98f) {
    if (r == RG_10M) {
      if (resistanceFast(RG_1M, p.xInf) < 1e9f) nonlinear = fabsf(resistanceFast(RG_1M, p.xInf) / R1 - 1) > 0.10f;
    } else {
      int r2 = r == RG_1K ? RG_10K : r - 1;
      Run q = fastRun(r2, 100, F_FLAT | F_RISE, 0.12f, 0.30f);
      if (falling(q)) c.inductive = true;
      float x2, sd2;
      if (q.ok && preciseOn(r2, x2, sd2)) nonlinear = fabsf(resistance(r2, x2) / R1 - 1) > 0.05f;
    }
  }
  if (nonlinear && !c.inductive) {
    // a PNP / P-MOSFET conducts by itself (T3 rests on ~270 kOhm to ground) and looks like a diode
    if (!measureTransistor(c)) diodeResult(c);
    return;
  }
  // a third leg on T3 that sits at a voltage while T1 is fed: a potentiometer wiper?
  if (!c.inductive && senseVolts(2, 40) > 0.3f && measureWiper(c, r, R1, false)) return;
  printRes(c, r, x1, sd1);
}

// measure [auto|d|t|z|r|k|p]
void cmdMeasure(const char* mode) {
  Ctx c = {millis(), false, false};
  rawInfo[0] = 0;
  bool v24 = !strcmp(mode, "z") || !strcmp(mode, "r") || !strcmp(mode, "k");   // start with only T2 connected
  const char* e = v24 ? connectT2() : connectDut();
  if (e) { sendErr("measure", e); return; }
  adsCommand(0x06);   // ADS1220 reset
  delay(1);
  adsFastStart();
  if (!strcmp(mode, "r")) measureReg(c);
  else if (!strcmp(mode, "k")) measureTL431(c);
  else if (!strcmp(mode, "p")) measurePot(c);
  else if (v24) measure24(c);
  else if (!strcmp(mode, "d")) diodeResult(c);
  else if (!strcmp(mode, "t")) {
    if (!measureTransistor(c)) printHint(c, "no transistor action: check the pin order (NPN C-B-E / PNP E-B-C on 1-3-2)");
  }
  else measureAuto(c);
  disconnectDut(c);
}

// zero open: empty terminals -> leakage G0 (10M range)
// zero short: T1-T2 shorted -> contact resistance R_k (1k range)
void cmdZero(const char* what) {
  bool open = !strcmp(what, "open");
  bool shorted = !strcmp(what, "short");
  if (!open && !shorted) { sendErr("zero", "use: zero open | zero short"); return; }
  Ctx c = {millis(), false, false};
  const char* e = connectDut();
  if (e) { sendErr("zero", e); return; }
  adsCommand(0x06);
  delay(1);
  float x = 0, sd = 0;
  muxOn(RANGES[open ? RG_10M : RG_1K].addr);
  delay(open ? 20 : 5);
  bool ok = adsPrecise(8, x, sd);
  LcResult lc = {};
  float carea = 0, asd = 0;
  bool aok = false;
  float gf = NAN;
  if (open && ok && x >= 0.95f) {
    Run f = fastRun(RG_10M, 500, F_FLAT, 0.45f, 0.80f);   // fast-mode input load
    if (f.ok && f.xInf > 0.5f) gf = (1 - f.xInf) / (RANGES[RG_10M].ohms * f.xInf);
    lc = lcMeasure(1500);                              // socket capacitance (LC, if it runs)
    aok = areaMeasure(12, carea, asd);                 // node capacitance for the charge-area method
  }
  disconnectDut(c);
  if (!ok) { sendErr("zero", "ADS1220 not responding"); return; }
  if (open) {
    if (x < 0.95f) { sendErr("zero", "the terminals are not empty (reads below ~190 MOhm)"); return; }
    calG0 = constrain((1 - x) / (RANGES[RG_10M].ohms * x), -2e-9f, 2e-8f);
    prefs.putFloat("g0", calG0);
    if (gf > 0 && gf < 1e-7f) {
      calGf = gf;
      prefs.putFloat("gf", calGf);
    }
    if (lc.ok) {
      calCopen = lc.cPath;
      calCopenSet = true;
      prefs.putFloat("copen", calCopen);
    }
    if (aok) {
      calCarea = carea;
      calCareaSet = true;
      prefs.putFloat("carea", calCarea);
    }
    out->printf("{\"t\":\"zero\",\"what\":\"open\",\"g0\":%.4g,\"x\":%.6f,\"lcok\":%d,\"copen\":%.4g,\"c0\":%.4g,\"f0\":%.0f,"
                "\"aok\":%d,\"carea\":%.4g,\"ase\":%.3g,\"gf\":%.4g}\n",
                calG0, x, lc.ok ? 1 : 0, calCopen, isfinite(lc.c0) ? lc.c0 : 0.0f, isfinite(lc.f0) ? lc.f0 : 0.0,
                aok ? 1 : 0, carea, asd, calGf);
  } else {
    float rk = RANGES[RG_1K].ohms * x / (1 - x);
    if (rk > 5) { sendErr("zero", "T1 and T2 are not shorted (reads over 5 ohm)"); return; }
    calRk = rk;
    prefs.putFloat("rk", calRk);
    out->printf("{\"t\":\"zero\",\"what\":\"short\",\"rk\":%.4f}\n", calRk);
  }
}

// ---------- Wi-Fi helpers ----------
#if ENABLE_WIFI
// Signal of the first phone on the tester's network, as received by the tester.
bool phoneRssi(int& rssi, int& clients) {
  wifi_sta_list_t list;
  clients = 0;
  if (esp_wifi_ap_get_sta_list(&list) != ESP_OK) return false;
  clients = list.num;
  if (list.num == 0) return false;
  rssi = list.sta[0].rssi;
  return true;
}
#endif

// ---------- Wi-Fi: home network (station) ----------
#if ENABLE_WIFI
String staSsid, staPass;
wl_status_t staLast = WL_IDLE_STATUS;
uint32_t staBeganMs = 0;

void jsonStr(Print& p, const String& v) {   // JSON string with quotes, control chars dropped
  p.print('"');
  for (size_t i = 0; i < v.length(); i++) {
    char ch = v[i];
    if (ch == '"' || ch == '\\') { p.print('\\'); p.print(ch); }
    else if ((uint8_t)ch >= 0x20) p.print(ch);
  }
  p.print('"');
}

bool hexDecode(const char* h, String& out) {
  out = "";
  size_t n = strlen(h);
  if (n % 2) return false;
  for (size_t i = 0; i < n; i += 2) {
    char b[3] = {h[i], h[i + 1], 0};
    char* end;
    long v = strtol(b, &end, 16);
    if (*end) return false;
    out += (char)v;
  }
  return true;
}

void staBegin() {
  if (!staSsid.length()) return;
  WiFi.begin(staSsid.c_str(), staPass.c_str());
  WiFi.setAutoReconnect(true);
  staBeganMs = millis();
}

const char* staState() {
  if (!staSsid.length()) return "off";
  wl_status_t st = WiFi.status();
  if (st == WL_CONNECTED) return "connected";
  if (st == WL_CONNECT_FAILED || st == WL_NO_SSID_AVAIL) return "failed";
  return "connecting";
}

void printWifiState() {
  out->print("{\"t\":\"wifi\",\"ap\":");
  jsonStr(*out, AP_SSID);
  out->printf(",\"apip\":\"%s\",\"sta\":", WiFi.softAPIP().toString().c_str());
  jsonStr(*out, staSsid);
  out->printf(",\"state\":\"%s\",\"ip\":\"%s\",\"rssi\":%d,\"ch\":%d,\"host\":\"%s.local\"}\n",
              staState(), WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "",
              WiFi.status() == WL_CONNECTED ? (int)WiFi.RSSI() : 0, (int)WiFi.channel(), MDNS_NAME);
}

void cmdWifi(const char* line) {
  char sub[8] = "", a[80] = "", b[140] = "";
  int n = sscanf(line, "%*s %7s %79s %139s", sub, a, b);
  if (n < 1) { printWifiState(); return; }
  if (!strcmp(sub, "scan")) {
    int k = WiFi.scanNetworks();     // ~2-4 s; the own network keeps running
    out->print("{\"t\":\"wifiscan\",\"nets\":[");
    int shown = 0;
    for (int i = 0; i < k && shown < 20; i++) {
      String ss = WiFi.SSID(i);
      if (!ss.length()) continue;
      bool dup = false;
      for (int j = 0; j < i; j++) if (WiFi.SSID(j) == ss) { dup = true; break; }
      if (dup) continue;
      out->print(shown++ ? ",{\"ssid\":" : "{\"ssid\":");
      jsonStr(*out, ss);
      out->printf(",\"rssi\":%d,\"open\":%d}", (int)WiFi.RSSI(i), WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? 1 : 0);
    }
    out->println("]}");
    WiFi.scanDelete();
    return;
  }
  if (!strcmp(sub, "join")) {
    String ss, pw;
    if (n < 2 || !hexDecode(a, ss) || !ss.length() || ss.length() > 32 || (n >= 3 && !hexDecode(b, pw)) || pw.length() > 63) {
      sendErr("wifi", "use: wifi join <ssid hex> <password hex>");
      return;
    }
    staSsid = ss;
    staPass = pw;
    prefs.putString("wssid", staSsid);
    prefs.putString("wpass", staPass);
    WiFi.disconnect(false);
    delay(50);
    staBegin();
    staLast = WL_IDLE_STATUS;
    printWifiState();
    return;
  }
  if (!strcmp(sub, "forget")) {
    staSsid = "";
    staPass = "";
    prefs.remove("wssid");
    prefs.remove("wpass");
    WiFi.setAutoReconnect(false);
    WiFi.disconnect(false);
    printWifiState();
    return;
  }
  sendErr("wifi", "use: wifi | wifi scan | wifi join <ssid hex> <password hex> | wifi forget");
}

// Tell the page when the home network connects or drops; mDNS again after each connect.
void wifiTick() {
  static uint32_t last = 0;
  if (millis() - last < 500) return;
  last = millis();
  if (!staSsid.length()) return;
  wl_status_t st = WiFi.status();
  if (st == staLast) return;
  char msg[64];
  if (st == WL_CONNECTED) {
    snprintf(msg, sizeof(msg), "home Wi-Fi: %s.local / %s", MDNS_NAME, WiFi.localIP().toString().c_str());
    MDNS.end();
    if (MDNS.begin(MDNS_NAME)) MDNS.addService("http", "tcp", 80);
    sendEvent(msg);
  } else if (staLast == WL_CONNECTED) {
    sendEvent("home Wi-Fi lost, reconnecting");
  } else if (st == WL_NO_SSID_AVAIL || st == WL_CONNECT_FAILED) {
    sendEvent("home Wi-Fi: network not found or wrong password");
  }
  staLast = st;
}
#endif

// ---------- commands ----------
void cmdHello() {
  out->printf("{\"t\":\"hello\",\"fw\":\"%s\",\"termLimit\":%.2f,\"relayMaxS\":%lu,\"ev\":%lu,\"relays\":[",
              FW_VERSION, TERM_LIMIT, (unsigned long)(RELAY_MAX_MS / 1000), (unsigned long)(evNext - 1));
  for (int i = 0; i < N_RELAYS; i++) {
    out->printf("%s{\"n\":%d,\"name\":\"%s\",\"pin\":%d,\"action\":\"%s\"}",
                i ? "," : "", i + 1, RELAYS[i].name, RELAYS[i].pin, RELAYS[i].action);
  }
  out->printf("],\"cal\":{\"rk\":%.4f,\"g0\":%.4g,\"copen\":%.4g,\"copenSet\":%d,\"carea\":%.4g,\"careaSet\":%d,\"gf\":%.4g},\"usbBlock\":%d}\n",
              calRk, calG0, calCopen, calCopenSet ? 1 : 0, calCarea, calCareaSet ? 1 : 0, calGf, BLOCK_MEASURE_ON_USB);
}

void cmdStatus() {
  uint32_t now = millis();
  bool usbNow = usbPresent();
  // on the charger show the real terminal voltage; on battery the resting voltage
  float vb = usbNow ? readVbat() : (vbatAvg > 0 ? vbatAvg : restVoltage(readVbat()));
  int pct = shownPercent();
  out->printf("{\"t\":\"status\",\"up\":%lu,\"vbat\":%.3f,\"pct\":%d,\"bmin\":%d,\"bfull\":%d,\"bcv\":%d,\"blearned\":%d,\"bcal\":%d,"
              "\"usb\":%d,\"btn1\":%d,\"btn2\":%d,\"led\":%d,\"relays\":[",
              (unsigned long)(now / 1000), vb, pct, batteryMinutesLeft(pct), usbNow ? minutesToFull() : -1, inCV ? 1 : 0,
              batLearned ? 1 : 0, calRunning ? (int)calN : -1,
              usbNow ? 1 : 0,
              digitalRead(BTN1) == LOW ? 1 : 0, digitalRead(BTN2) == HIGH ? 1 : 0,
              (ledManual || anyRelayOn()) ? 1 : 0);
  for (int i = 0; i < N_RELAYS; i++) out->printf("%s%d", i ? "," : "", relayOn[i] ? 1 : 0);
  out->print("],\"left\":[");
  for (int i = 0; i < N_RELAYS; i++) {
    float left = 0;
    if (relayOn[i]) {
      uint32_t elapsed = now - relayOnAt[i];
      left = elapsed < RELAY_MAX_MS ? (RELAY_MAX_MS - elapsed) / 1000.0 : 0;
    }
    out->printf("%s%.1f", i ? "," : "", left);
  }
  out->print("]");
#if ENABLE_WIFI
  int rssi = 0, clients = 0;
  if (phoneRssi(rssi, clients))
    out->printf(",\"wifi\":{\"clients\":%d,\"rssi\":%d}", clients, rssi);
  else
    out->printf(",\"wifi\":{\"clients\":%d,\"rssi\":null}", clients);
  out->printf(",\"sta\":{\"state\":\"%s\",\"ip\":\"%s\"}", staState(),
              WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "");
#endif
  out->println("}");
}

void cmdTerm() {
  TermResult r = checkTerminals();
  out->printf("{\"t\":\"term\",\"ok\":%d,\"limit\":%.2f,\"n\":%lu,\"T\":[",
              r.ok ? 1 : 0, TERM_LIMIT, (unsigned long)r.n);
  for (int i = 0; i < 3; i++) {
    out->printf("%s{\"avg\":%.2f,\"spike\":%lu,\"peak\":%lu,\"v\":%.3f}", i ? "," : "",
                r.avgMv[i], (unsigned long)r.spikeMv[i], (unsigned long)r.peakMv[i], r.volts[i]);
  }
  out->println("]}");
}

void handleLine(char* line) {
  char cmd[16] = {0};
  int a = -1, b = -1;
  int n = sscanf(line, "%15s %d %d", cmd, &a, &b);
  if (n < 1) return;
  for (char* p = cmd; *p; p++) if (*p == '"' || *p == '\\') *p = '_';   // keep JSON valid

  if (!strcmp(cmd, "hello")) {
    cmdHello();
  } else if (!strcmp(cmd, "status")) {
    cmdStatus();
  } else if (!strcmp(cmd, "relay")) {
    if (n < 3 || a < 1 || a > N_RELAYS || (b != 0 && b != 1)) {
      sendErr(cmd, "use: relay <1-5> <0|1>");
      return;
    }
    const char* e = setRelay(a - 1, b == 1);
    if (e) sendErr(cmd, e);
    else cmdStatus();
  } else if (!strcmp(cmd, "alloff")) {
    allRelaysOff();
    cmdStatus();
  } else if (!strcmp(cmd, "led")) {
    if (n < 2 || (a != 0 && a != 1)) {
      sendErr(cmd, "use: led <0|1>");
      return;
    }
    ledManual = a == 1;
    digitalWrite(LED_STAT, (ledManual || anyRelayOn()) ? HIGH : LOW);
    cmdStatus();
  } else if (!strcmp(cmd, "term")) {
    cmdTerm();
  } else if (!strcmp(cmd, "selftest")) {
    cmdSelftest();
  } else if (!strcmp(cmd, "measure")) {
    char mode[8] = "auto";
    sscanf(line, "%*s %7s", mode);
    cmdMeasure(mode);
  } else if (!strcmp(cmd, "bat")) {
    char sub[12] = "";
    float val = 0;
    sscanf(line, "%*s %11s %f", sub, &val);
    cmdBat(sub, val);
#if ENABLE_WIFI
  } else if (!strcmp(cmd, "wifi")) {
    cmdWifi(line);
#endif
  } else if (!strcmp(cmd, "trace")) {
    traceOn = n >= 2 && a == 1;
    out->printf("{\"t\":\"trace\",\"on\":%d}\n", traceOn ? 1 : 0);
  } else if (!strcmp(cmd, "lc")) {
    cmdLc();
  } else if (!strcmp(cmd, "zero")) {
    char what[8] = "";
    sscanf(line, "%*s %7s", what);
    cmdZero(what);
  } else {
    sendErr(cmd, "unknown command");
  }
}

// ---------- Wi-Fi: page, API, captive portal ----------
#if ENABLE_WIFI
void httpPage() {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html", PAGE_HTML);
}

// GET /api?c=<command>&since=<event id>  ->  the command's JSON lines + newer events
void httpApi() {
  TextBuffer buf;
  String c = server.arg("c");
  if (c.length()) {
    char line[360];
    strlcpy(line, c.c_str(), sizeof(line));
    out = &buf;
    handleLine(line);
    out = &Serial;
  }
  printEventsSince(buf, (uint32_t)server.arg("since").toInt());
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/plain", buf.s);
}

// Any other address (the phone's internet checks included) -> the control page.
// That makes the phone show its "sign in to network" page, which is ours.
void httpRedirect() {
  IPAddress here = server.client().localIP();   // the interface the request came in on
  server.sendHeader("Location", "http://" + (here == WiFi.softAPIP() ? WiFi.softAPIP() : here).toString() + "/", true);
  server.send(302, "text/plain", "");
}

void startWifi() {
  staSsid = prefs.getString("wssid", "");
  staPass = prefs.getString("wpass", "");
  WiFi.mode(WIFI_AP_STA);          // own network + (optionally) the home network
  WiFi.setHostname(MDNS_NAME);
  if (!WiFi.softAP(AP_SSID, AP_PASS)) {
    Serial.println("{\"t\":\"event\",\"msg\":\"Wi-Fi network failed to start (password 8+ characters?)\"}");
    return;
  }
  WiFi.setTxPower(TX_POWER);
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", WiFi.softAPIP());
  server.on("/", httpPage);
  server.on("/api", httpApi);
  server.onNotFound(httpRedirect);
  server.begin();
  if (MDNS.begin(MDNS_NAME)) MDNS.addService("http", "tcp", 80);
  staBegin();
}
#endif

// ---------- setup / loop ----------
void setup() {
  for (const Relay& r : RELAYS) {
    pinMode(r.pin, OUTPUT);
    digitalWrite(r.pin, LOW);
  }
  for (int pin : SAFE_LOW) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  pinMode(LED_STAT, OUTPUT);
  digitalWrite(LED_STAT, LOW);
  pinMode(BTN1, INPUT);          // external pull-up R31
  pinMode(BTN2, INPUT);          // no internal pull-up (firmware rule 1)
  pinMode(15, INPUT_PULLDOWN);   // unconnected IO15 (firmware rule 1)

  pinMode(MUX_A, OUTPUT);
  pinMode(MUX_B, OUTPUT);
  pinMode(MUX_C, OUTPUT);
  muxOff();                      // MUX_EN low, address on the open channel S6
  driveInit();                   // base/gate drive PWM on IO4, duty 0
  driveSet(0);

  pinMode(PIN_ADC_CS, OUTPUT);
  digitalWrite(PIN_ADC_CS, HIGH);
  pinMode(PIN_DRDY, INPUT);
  SPI.begin(PIN_SCLK, PIN_MISO, PIN_MOSI, -1);   // CS is driven by hand

  prefs.begin("tester", false);  // calibration survives power-off
  calRk = prefs.getFloat("rk", 0);
  calG0 = prefs.getFloat("g0", 0);
  calGf = prefs.getFloat("gf", 1.1e-8f);
  calCopen = prefs.getFloat("copen", 0);
  calCopenSet = prefs.isKey("copen");
  calCarea = prefs.getFloat("carea", 0);
  calCareaSet = prefs.isKey("carea");
  freqInit();

  // Terminal taps: 0 dB range (0 to ~0.95 V) gives the finest steps near 0 V
  for (int i = 0; i < 3; i++) analogSetPinAttenuation(ADC_T[i], ADC_0db);

  Serial.begin(115200);
  delay(100);
  adsCommand(0x06);   // ADS1220 reset

  batteryInit();                 // may sleep here if the cell is empty and no charger is plugged in

#if ENABLE_WIFI
  startWifi();
#endif
}

void loop() {
  // commands from USB (tester-ui.html)
  static char buf[360];
  static int len = 0;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      buf[len] = 0;
      if (len) handleLine(buf);
      len = 0;
    } else if (len < (int)sizeof(buf) - 1) {
      buf[len++] = c;
    }
  }

  // commands from Wi-Fi (the page on the phone)
#if ENABLE_WIFI
  dns.processNextRequest();
  server.handleClient();
  wifiTick();
#endif

  // relay coil time limit
  uint32_t now = millis();
  for (int i = 0; i < N_RELAYS; i++) {
    if (relayOn[i] && now - relayOnAt[i] > RELAY_MAX_MS) {
      allRelaysOff();
      sendEvent("relays switched off after 10 s (coil time limit)");
      break;
    }
  }

  // battery voltage, smoothed
  static uint32_t lastBat = 0;
  if (now - lastBat >= 250) {
    lastBat = now;
    batteryTick();               // resting voltage on battery, counted percentage on the charger
  }
  calTick();                     // battery curve recording, one point per minute
  batteryGuard();                // empty battery: sleep at the cutoff

  // buttons, checked every 20 ms (debounce)
  static uint32_t lastBtn = 0;
  static bool b1Prev = false, b2Prev = false;
  if (now - lastBtn >= 20) {
    lastBtn = now;
    bool b1 = digitalRead(BTN1) == LOW;
    bool b2 = digitalRead(BTN2) == HIGH;
    if (b1 && !b1Prev) sendEvent("BTN1 pressed");
    if (b2 && !b2Prev) {
      allRelaysOff();
      sendEvent("BTN2 pressed: all relays off");
    }
    b1Prev = b1;
    b2Prev = b2;
  }

  digitalWrite(LED_STAT, (ledManual || anyRelayOn()) ? HIGH : LOW);
}
