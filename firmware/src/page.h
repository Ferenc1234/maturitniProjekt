// Control page served by the tester at http://192.168.4.1/
// Talks to the firmware with GET /api?c=<command>&since=<last event id>.
// The answer is the same JSON lines the USB (Web Serial) interface prints.
#pragma once

const char PAGE_HTML[] = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Tester</title>
<style>
:root{--bg:#f4f4f2;--card:#fff;--fg:#1d1d1f;--mut:#6e6e73;--line:#e3e3e0;--on:#1f8a4c;--off:#c9c9c4;--bad:#c0392b;--warn:#b26a00;--acc:#1f5fbf}
@media (prefers-color-scheme:dark){:root{--bg:#141414;--card:#1e1e1e;--fg:#eee;--mut:#9a9a9a;--line:#2e2e2e;--off:#4a4a4a;--acc:#5b8fe0}}
*{box-sizing:border-box}
body{margin:0;font:16px/1.4 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;background:var(--bg);color:var(--fg)}
header{position:sticky;top:0;z-index:1;display:flex;align-items:center;gap:10px;padding:12px 16px;background:var(--card);border-bottom:1px solid var(--line)}
header h1{font-size:18px;margin:0;flex:1}
#dot{width:10px;height:10px;border-radius:50%;background:var(--bad)}
#dot.ok{background:var(--on)}
#fw,.mut{font-size:13px;color:var(--mut)}
.bat{display:flex;align-items:center;gap:6px;font-size:14px;font-variant-numeric:tabular-nums}
.bat i{position:relative;display:block;width:26px;height:13px;border:1.5px solid var(--fg);border-radius:3px;opacity:.85}
.bat i::after{content:"";position:absolute;right:-4px;top:3px;width:2px;height:5px;background:var(--fg);border-radius:0 1px 1px 0}
.bat b{position:absolute;left:1px;top:1px;bottom:1px;width:0;background:var(--on);border-radius:1px}
.bat.low b{background:var(--bad)}
main{max-width:560px;margin:0 auto;padding:12px}
section,details{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:14px;margin-bottom:12px}
h2,summary{font-size:13px;text-transform:uppercase;letter-spacing:.06em;color:var(--mut);margin:0 0 10px;font-weight:600}
summary{margin:0;cursor:pointer}
details[open] summary{margin-bottom:12px}
h3{font-size:13px;color:var(--mut);margin:16px 0 8px;font-weight:600}
.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
.kv b{display:block;font-size:22px;font-variant-numeric:tabular-nums}
.kv span{font-size:12px;color:var(--mut)}
.row{display:flex;align-items:center;gap:12px}
.relay{padding:10px 0;border-top:1px solid var(--line)}
.relay:first-child{border-top:0;padding-top:0}
.txt{flex:1;min-width:0}
.txt b{display:block}
.txt span{display:block;font-size:13px;color:var(--mut)}
.left{font-size:13px;color:var(--warn);font-variant-numeric:tabular-nums;min-width:3em;text-align:right}
.sw{width:56px;height:32px;border-radius:16px;border:0;background:var(--off);position:relative;flex:none;cursor:pointer}
.sw::after{content:"";position:absolute;top:3px;left:3px;width:26px;height:26px;border-radius:50%;background:#fff;transition:left .15s}
.sw.on{background:var(--on)}
.sw.on::after{left:27px}
button{font-family:inherit}
.big{width:100%;margin-top:12px;padding:14px;border:0;border-radius:10px;background:var(--bad);color:#fff;font-weight:600;font-size:16px;cursor:pointer}
.go{flex:1;padding:16px;border:0;border-radius:10px;background:var(--acc);color:#fff;font-weight:600;font-size:18px;cursor:pointer}
.sec{padding:10px 14px;border:1px solid var(--line);border-radius:10px;background:transparent;color:var(--fg);font-weight:500;font-size:15px;cursor:pointer}
button:disabled{opacity:.45;cursor:default}
#mres{min-height:96px}
.mlabel{font-size:14px;color:var(--mut)}
.mval{font-size:40px;font-weight:650;font-variant-numeric:tabular-nums;letter-spacing:-.01em;line-height:1.15;margin:2px 0 4px}
.mval.err{font-size:17px;font-weight:500;color:var(--bad);line-height:1.4}
.mval.hint{font-size:18px;font-weight:550;color:var(--warn);line-height:1.4}
.e12{margin-top:12px;padding-top:12px;border-top:1px solid var(--line);font-size:15px}
.e12 b{font-variant-numeric:tabular-nums}
.warn{color:var(--warn)}
svg.bands{display:block;margin:10px 0 2px}
.inp{flex:1;min-width:0;padding:10px 12px;border:1px solid var(--line);border-radius:10px;background:transparent;color:var(--fg);font:inherit;font-variant-numeric:tabular-nums}
details.help{border:0;padding:0;margin:14px 0 0;background:none}
details.help summary{text-transform:none;letter-spacing:0;font-size:14px;font-weight:500}
table.pins td{font-size:14px}
table{width:100%;border-collapse:collapse;font-variant-numeric:tabular-nums;font-size:14px;margin-top:10px}
td{padding:5px 0;border-top:1px solid var(--line)}
td+td{text-align:right}
.badge{display:inline-block;margin-left:8px;padding:2px 8px;border-radius:6px;font-size:13px;font-weight:600;color:#fff}
.badge.ok{background:var(--on)}
.badge.bad{background:var(--bad)}
.raw{margin-top:8px;font:12px/1.5 ui-monospace,Menlo,Consolas,monospace;color:var(--mut);white-space:pre-wrap}
#log{font:12px/1.5 ui-monospace,Menlo,Consolas,monospace;max-height:200px;overflow:auto;white-space:pre-wrap;color:var(--mut)}
#log .err{color:var(--bad)}
</style>
</head>
<body>
<header><div id="dot"></div><h1>Tester</h1><span id="bat" class="bat"><i><b id="batfill"></b></i><span id="battxt">&ndash;</span></span></header>
<main>

<section>
  <h2>Measure</h2>
  <div id="mres"><div class="mut">Put the part in the socket and press Measure.</div></div>
  <div class="row" style="margin-top:14px;gap:8px">
    <button class="go" id="meas">Measure</button>
    <button class="sec" id="diode">Diode test</button>
  </div>
  <details class="help">
    <summary>Where does the part go?</summary>
    <table class="pins">
      <tr><td>Resistor, capacitor, coil</td><td>K and A</td></tr>
      <tr><td>Diode, LED, electrolytic</td><td>anode / plus to K</td></tr>
      <tr><td>NPN transistor</td><td>C &rarr; 1, B &rarr; 3, E &rarr; 2</td></tr>
      <tr><td>PNP transistor</td><td>E &rarr; 1, B &rarr; 3, C &rarr; 2</td></tr>
      <tr><td>N-channel MOSFET</td><td>D &rarr; 1, G &rarr; 3, S &rarr; 2</td></tr>
      <tr><td>P-channel MOSFET</td><td>S &rarr; 1, G &rarr; 3, D &rarr; 2</td></tr>
      <tr><td>Potentiometer</td><td>ends &rarr; 1 and 2, wiper &rarr; 3</td></tr>
    </table>
    <div class="mut" style="margin-top:8px">Top row reads 1 2 3 1 2 3 2: slide or turn the part until its pins sit on the right numbers.</div>
  </details>
</section>

<details>
  <summary>24 V test</summary>
  <div class="mut">Voltage across the part at about 5.7 mA, up to ~18 V.</div>
  <table class="pins">
    <tr><td>Zener diode</td><td>cathode (band) to K</td></tr>
    <tr><td>Blue / white LED</td><td>anode to K</td></tr>
    <tr><td>MOSFET / IGBT threshold</td><td>gate + drain to K, source to A (N-channel)</td></tr>
  </table>
  <div class="warn" style="margin:10px 0;font-size:14px">K gets up to ~21 V. Never with a small MOSFET in the normal D-G-S order, and no capacitors.</div>
  <button class="sec" id="v24">Start 24 V test</button>
</details>

<details id="regbox">
  <summary>Regulator test (78Lxx)</summary>
  <div class="mut">Positive 3-pin regulators 78L05 to 78L15: input gets about 20 V at 5.7 mA, the output is read on pin 3.</div>
  <table class="pins">
    <tr><td>Input (IN)</td><td>1</td></tr>
    <tr><td>Ground (GND)</td><td>2</td></tr>
    <tr><td>Output (OUT)</td><td>3</td></tr>
  </table>
  <div class="mut" style="margin-top:6px">A 78L in TO-92 reads OUT-GND-IN with the flat side towards you, so it sits mirrored: OUT on 3, GND on 2, IN on 1.</div>
  <div class="warn" style="margin:10px 0;font-size:14px">Only parts whose input takes 25 V or more. Not for low-voltage LDOs (MCP1700, HT73xx …), sensors or 79Lxx.</div>
  <button class="sec" id="reg">Start regulator test</button>
</details>

<details>
  <summary>Potentiometer / trimmer</summary>
  <div class="mut">Track resistance and wiper position. The automatic Measure finds a wiper too when it sits away from the pin-2 end.</div>
  <table class="pins">
    <tr><td>End leg</td><td>1</td></tr>
    <tr><td>Other end leg</td><td>2</td></tr>
    <tr><td>Wiper (middle leg)</td><td>3</td></tr>
  </table>
  <button class="sec" id="pot" style="margin-top:8px">Measure potentiometer</button>
</details>

<details>
  <summary>TL431 reference</summary>
  <div class="mut">Finds the reference voltage (2.495 V): the cathode gets the 5.7 mA source, REF is swept from pin 3.</div>
  <table class="pins">
    <tr><td>Cathode (K)</td><td>1</td></tr>
    <tr><td>Anode (A)</td><td>2</td></tr>
    <tr><td>Reference (REF)</td><td>3</td></tr>
  </table>
  <div class="mut" style="margin-top:6px">TO-92 TL431 reads REF-A-K with the flat side towards you, so it sits mirrored: K on 1, A on 2, REF on 3.</div>
  <div class="warn" style="margin:10px 0;font-size:14px">The cathode sees ~20 V while the part is off: TL431 only, not the TLV431 (6 V max).</div>
  <button class="sec" id="tl431">Start TL431 test</button>
</details>

<section>
  <h2>Status</h2>
  <div class="grid">
    <div class="kv"><b id="pct">&ndash;</b><span id="vbat">Battery</span></div>
    <div class="kv"><b id="usb">&ndash;</b><span>USB</span></div>
    <div class="kv"><b id="rssi">&ndash;</b><span>Phone signal dBm</span></div>
  </div>
  <div class="mut warn" id="lowbat" style="margin-top:8px"></div>
  <div class="mut" id="usbnote" style="margin-top:8px"></div>
  <div class="mut" style="margin-top:8px">Firmware <span id="fw">&ndash;</span></div>
  <div class="mut" id="lanline" style="margin-top:4px"></div>
</section>

<details id="wifisec">
  <summary>Wi-Fi network</summary>
  <div class="mut">Join your home Wi-Fi: then the page also opens from any device on that network (at <b>tester.local</b> or the address below), and the phone or laptop keeps its internet. The tester's own network stays on too.</div>
  <div id="wifistate" style="margin:10px 0">&ndash;</div>
  <div class="row" style="gap:8px;flex-wrap:wrap">
    <button class="sec" id="wscan">Find networks</button>
    <select id="wlist" class="inp" style="min-width:160px"><option value="">&ndash;</option></select>
  </div>
  <div class="row" style="gap:8px;margin-top:8px;flex-wrap:wrap">
    <input id="wssid" type="text" class="inp" placeholder="Network name" autocomplete="off">
    <input id="wpass" type="password" class="inp" placeholder="Password" autocomplete="off">
  </div>
  <div class="row" style="gap:8px;margin-top:8px">
    <button class="go" id="wjoin">Join</button>
    <button class="sec" id="wforget">Forget</button>
  </div>
  <div class="warn" style="margin-top:10px;font-size:13px">Anyone on that network can use the tester, relays included. Only join a network you trust.</div>
</details>

<details id="batsec">
  <summary>Battery</summary>
  <div class="mut" id="batinfo">&ndash;</div>
  <h3>1. Voltage check</h3>
  <div class="mut">Measure the battery with a multimeter at the battery plug while the tester runs, and type the value.</div>
  <div class="row" style="margin-top:8px">
    <input id="dmm" type="text" inputmode="decimal" placeholder="e.g. 3.912" class="inp">
    <span>V</span>
    <button class="sec bb" id="dmmsave">Save</button>
  </div>
  <h3>2. Internal resistance</h3>
  <div class="row">
    <span class="txt">Switches relay K2 on and off a few times (a known 60 mA load)<span>also runs at start-up and before each recording</span></span>
    <button class="sec bb" id="rintbtn">Measure</button>
  </div>
  <h3>3. Discharge curve of this cell</h3>
  <div class="mut">Charge to full, unplug USB, press Start and leave the tester on until it switches itself off
    (about 5&ndash;6 h with the 600 mAh cell). Then charge it again: the new curve is saved and used automatically.</div>
  <div class="row" style="margin-top:10px;gap:8px;flex-wrap:wrap">
    <button class="sec bb" id="calstart">Start recording</button>
    <button class="sec bb" id="calstop">Cancel</button>
    <button class="sec bb" id="caldef">Use the default curve</button>
  </div>
  <div class="mut" id="calprog" style="margin-top:10px"></div>
  <svg id="curvesvg" viewBox="0 0 320 150" width="100%" style="margin-top:8px;display:block"></svg>
</details>

<details>
  <summary>Calibration</summary>
  <div class="row">
    <span class="txt">Nothing in the socket<span>leakage, matters above 1 M&Omega;</span></span>
    <button class="sec zb" id="zopen">Zero open</button>
  </div>
  <div class="row" style="margin-top:12px">
    <span class="txt">K and A shorted with a wire<span>contacts, matters below 100 &Omega;</span></span>
    <button class="sec zb" id="zshort">Zero short</button>
  </div>
  <div class="mut" id="cal" style="margin-top:12px"></div>
</details>

<details>
  <summary>Bring-up tools</summary>
  <div class="row">
    <span class="txt" id="btns" style="font-size:14px;color:var(--mut)">BTN1 &ndash; &middot; BTN2 &ndash;</span>
    <span style="font-size:14px">LED</span><button class="sw" id="led" aria-label="LED"></button>
  </div>
  <h3>Relays <span id="relmax" style="font-weight:400"></span></h3>
  <div id="relays"></div>
  <button class="big" id="alloff">All relays off</button>
  <h3>Terminals</h3>
  <button class="sec" id="term">Check T1&ndash;T3</button><span id="termok"></span>
  <table id="termt"></table>
  <h3>ADS1220 self-test</h3>
  <button class="sec" id="self">Run self-test</button><span id="selfok"></span>
  <table id="selft"></table>
  <h3>LC oscillator</h3>
  <button class="sec" id="lcbtn">Check oscillator</button>
  <div id="lcres" class="mut" style="margin-top:6px"></div>
</details>

<section>
  <h2>Log</h2>
  <div id="log"></div>
</section>

</main>
<script>
const $ = id => document.getElementById(id);
let since = 0, relays = [], relayOn = [], ledOn = false, lastOk = 0, queued = 0, busy = false;
let calRk = 0, calG0 = 0;
let chain = Promise.resolve();

function log(msg, err) {
  const d = document.createElement('div');
  if (err) d.className = 'err';
  d.textContent = new Date().toLocaleTimeString() + '  ' + msg;
  $('log').prepend(d);
  while ($('log').children.length > 60) $('log').lastChild.remove();
}

// Engineering notation: 4700 -> "4.700 k"
function eng(v, unit, digits) {
  digits = digits || 4;
  const steps = [[1e9, 'G'], [1e6, 'M'], [1e3, 'k'], [1, ''], [1e-3, 'm'], [1e-6, 'µ'], [1e-9, 'n'], [1e-12, 'p']];
  for (const [f, p] of steps) {
    if (Math.abs(v) >= f) {
      let s = (v / f).toPrecision(digits);
      if (s.includes('e')) s = String(Number(s));   // 3.3e+2 -> 330
      return s + ' ' + p + unit;
    }
  }
  return v.toPrecision(digits) + ' ' + unit;
}

// One request at a time; the firmware answers with JSON lines.
function send(cmd) {
  queued++;
  chain = chain.then(() => doSend(cmd)).then(() => { queued--; });
  return chain;
}

async function doSend(cmd) {
  const ctl = new AbortController();
  const slow = /^(measure|zero|selftest|wifi scan)/.test(cmd);
  const timer = setTimeout(() => ctl.abort(), slow ? 20000 : 5000);
  try {
    const r = await fetch('/api?c=' + encodeURIComponent(cmd) + '&since=' + since,
                          {cache: 'no-store', signal: ctl.signal});
    const text = await r.text();
    lastOk = Date.now();
    for (const line of text.split('\n')) {
      if (!line.trim()) continue;
      try { handle(JSON.parse(line)); } catch (e) { log('bad line: ' + line, true); }
    }
  } catch (e) {
    if (slow) showError('No answer from the tester.');
  } finally {
    clearTimeout(timer);
  }
}

function handle(m) {
  switch (m.t) {
    case 'hello':
      $('fw').textContent = m.fw;
      $('relmax').textContent = '(auto-off after ' + m.relayMaxS + ' s)';
      if (m.ev !== undefined) since = Math.max(since, m.ev);
      if (m.cal) { calRk = m.cal.rk; calG0 = m.cal.g0; showCal(calRk, calG0); }
      if (m.usbBlock) $('usbnote').textContent = 'Measuring works only with USB unplugged (the charger ties GND to earth).';
      relays = m.relays;
      buildRelays();
      break;
    case 'status': showStatus(m); break;
    case 'wifi': showWifi(m); break;
    case 'wifiscan': showScan(m); break;
    case 'meas': showMeas(m); break;
    case 'zero': showZero(m); break;
    case 'bat': showBat(m); break;
    case 'term': showTerm(m); break;
    case 'selftest': showSelf(m); break;
    case 'lc': showLc(m); break;
    case 'err':
      log(m.cmd + ': ' + m.msg, true);
      if (m.cmd === 'measure' || m.cmd === 'zero') showError(m.msg);
      if (m.cmd === 'bat') $('calprog').textContent = m.msg;
      break;
    case 'event':
      if (m.id !== undefined) { if (m.id <= since) break; since = m.id; }
      log(m.msg);
      break;
  }
}

// ---------- measuring ----------
function setBusy(b) {
  busy = b;
  for (const id of ['meas', 'diode', 'zopen', 'zshort', 'v24', 'dmmsave', 'rintbtn', 'calstart', 'calstop', 'caldef']) $(id).disabled = b;
}

function startMeasure(cmd, text) {
  if (busy) return;
  setBusy(true);
  $('mres').innerHTML = '<div class="mut">' + text + '</div>';
  send(cmd).then(() => setBusy(false));
}

function showError(msg) {
  const box = $('mres');
  box.innerHTML = '';
  const d = document.createElement('div');
  d.className = 'mval err';
  d.textContent = msg;
  box.append(d);
}

function line(box, cls, text) {
  const d = document.createElement('div');
  d.className = cls;
  d.textContent = text;
  box.append(d);
  return d;
}

function showMeas(m) {
  const box = $('mres');
  box.innerHTML = '';
  const notes = [];
  if (m.type === 'resistor') {
    const short = m.ohm < 1;
    line(box, 'mlabel', short ? 'Short circuit' : 'Resistor');
    line(box, 'mval', eng(m.ohm, 'Ω'));
    notes.push('range ' + m.range, 'noise ±' + eng(m.sd, 'Ω', 2));
    line(box, 'mut', notes.join(' · '));
    if (!short) showE12(box, m.ohm);
  } else if (m.type === 'inductor') {
    line(box, 'mlabel', 'Coil (inductance is not measured yet)');
    line(box, 'mval', eng(m.ohm, 'Ω'));
    line(box, 'mut', 'DC resistance · range ' + m.range);
  } else if (m.type === 'capacitor') {
    line(box, 'mlabel', m.below ? 'Capacitor (very small)' : 'Capacitor');
    line(box, 'mval', (m.below ? '< ' : m.rough ? '≈ ' : '') + eng(m.farad, 'F', m.method === 'lc' && m.farad < 1e-11 ? 2 : 3));
    if (m.method === 'area') notes.push('charge area on 10 MΩ', '±' + eng(Math.max(m.se, 1e-14), 'F', 2), 'node ' + eng(m.node, 'F', 3) + ' subtracted');
    else if (m.method === 'lc') notes.push('LC oscillator', (m.f0 / 1e3).toFixed(1) + ' → ' + (m.fx / 1e3).toFixed(1) + ' kHz', 'socket ' + eng(m.copen, 'F', 3) + ' subtracted');
    else notes.push('range ' + m.range);
    if (m.dtms > 0) notes.push('Δt ' + m.dtms.toFixed(1) + ' ms');
    line(box, 'mut', notes.join(' · '));
    if (m.method === 'area' && m.farad < 100e-12) line(box, 'mut', 'Under 100 pF this can also be a diode or LED the wrong way round (its junction capacitance): turn it around to check.');
    if (m.below) line(box, 'mut warn', 'Only an upper limit: the method covers about 10 nF to 10 mF, below ~0.5 nF it cannot tell a capacitor from an empty socket.');
    else if (m.rough) line(box, 'mut warn', 'Rough value: outside the 10 nF – 10 mF range of this method.');
  } else if (m.type === 'diode') {
    if (m.open) {
      line(box, 'mlabel', 'Diode test');
      line(box, 'mval', 'No conduction');
      line(box, 'mut', 'Diode the wrong way round (anode goes to K), open, or Vf above ~2.4 V.');
    } else {
      line(box, 'mlabel', 'Diode / LED (anode on K)');
      line(box, 'mval', 'Vf ' + m.vf.toFixed(3) + ' V');
      line(box, 'mut', vfGuess(m.vf));
      line(box, 'mut', 'at ' + eng(m.if, 'A', 2) + ' · ' + m.vf2.toFixed(3) + ' V at ' + eng(m.if2, 'A', 2));
    }
  } else if (m.type === 'bjt') {
    line(box, 'mlabel', (m.pol === 'npn' ? 'NPN' : 'PNP') + ' transistor');
    line(box, 'mval', 'hFE ' + (m.hfe < 10 ? m.hfe.toFixed(2) : Math.round(m.hfe)));
    line(box, 'mut', (m.pol === 'npn' ? 'Vbe ' : 'Veb ') + m.vbe.toFixed(3) + ' V \u00b7 Ic ' + eng(m.ic, 'A', 3) +
                     ' \u00b7 Ib ' + eng(m.ib, 'A', 3) + ' \u00b7 ' + (m.pol === 'npn' ? 'Vce ' : 'Vec ') + m.vce.toFixed(2) + ' V');
    if (m.vbe < 0.45 && m.hfe >= 1) line(box, 'mut', 'Vbe ' + m.vbe.toFixed(2) + ' V: germanium transistor.');
    else if (m.vbe <= 0.95 && m.hfe >= 1) line(box, 'mut', 'Vbe ' + m.vbe.toFixed(2) + ' V: silicon transistor.');
    if (m.leak > 1e-6) line(box, 'mut', 'Leakage ' + eng(m.leak, 'A', 2) + ' (I_CEO, typical for germanium) subtracted from Ic.');
    if (m.vbe > 1.0 && m.hfe > 500) line(box, 'mut', 'Vbe above 1 V with a high gain: probably a Darlington.');
    else if (m.vbe > 1.0) line(box, 'mut', 'Vbe above 1 V with a low gain: not a normal transistor junction (wrong legs, damaged, or not a transistor).');
    if (m.swapped) line(box, 'mut warn', 'Gain this low usually means emitter and collector are swapped: turn the part around in the same holes and measure again.');
    else if (!m.exact) line(box, 'mut warn', 'Could not reach the 1.25 mA working point: the value is rough.');
  } else if (m.type === 'mosfet') {
    line(box, 'mlabel', (m.ch === 'n' ? 'N' : 'P') + '-channel MOSFET');
    line(box, 'mval', 'Vgs(th) ' + m.vth.toFixed(2) + ' V');
    line(box, 'mut', 'at Id ' + eng(m.id, 'A', 3) + ' \u00b7 no gate current');
    if (!m.exact) line(box, 'mut warn', 'Did not reach 1 mA with the 3 V gate drive: for higher thresholds use the 24 V test.');
  } else if (m.type === 'v24') {
    line(box, 'mlabel', '24 V test');
    if (m.open) {
      line(box, 'mval', 'No conduction');
      line(box, 'mut', 'Nothing conducts up to ' + m.voc.toFixed(1) + ' V: empty, wrong way round, or above ~18 V.');
    } else {
      line(box, 'mval', m.v.toFixed(3) + ' V');
      line(box, 'mut', 'at ' + eng(m.i, 'A', 3) + ' \u00b7 open-circuit ' + m.voc.toFixed(1) + ' V');
      if (m.v < 1.0) line(box, 'mut', 'Below 1 V: a diode forward, or a Zener the wrong way round.');
      else if (m.v >= 2.5 && m.v <= 3.6) line(box, 'mut', 'Blue, white or true-green LED (anode on K), or a Zener of that voltage (cathode on K). A lit LED tells which.');
      if (m.flash) line(box, 'mut warn', 'The voltage jumps between ' + m.vmin.toFixed(2) + ' and ' + m.vmax.toFixed(2) + ' V: a flashing or colour-changing LED (it has a small IC inside).');
      const refs = [[1.235, 'a 1.2 V reference (LM385-1.2, LM4041-1.2)'], [2.495, 'a 2.5 V reference (LM4040-2.5, LM385-2.5, TL431 with REF tied to K)'], [4.096, 'a 4.096 V reference (LM4040-4.1)'], [5.0, 'a 5.0 V reference (LM4040-5.0)']];
      for (const [vr, txt] of refs) if (Math.abs(m.v - vr) < vr * 0.012) line(box, 'mut', 'Matches ' + txt + ' (cathode on K).');
      if (m.v > 2.5 && m.v < 3.5) line(box, 'mut', 'If this is an LM335 temperature sensor: ' + (m.v * 100 - 273.15).toFixed(1) + ' °C.');
      else if (m.v > 3.6) line(box, 'mut', 'Zener / TVS breakdown voltage (cathode on K).');
    }
  } else if (m.type === 'hint') {
    line(box, 'mlabel', 'Move the part');
    const t = m.msg.charAt(0).toUpperCase() + m.msg.slice(1);
    line(box, 'mval hint', t + '.');
    line(box, 'mut', 'Pin 1 is fed, pin 2 is ground and pin 3 drives the base/gate, so the part must sit the right way. Measure again after moving it.');
    const mv = moveSvg(m.move);
    if (mv) box.append(mv);
  } else if (m.type === 'open') {
    line(box, 'mlabel', 'Nothing measurable');
    line(box, 'mval', 'Open');
    if (m.lc === 2) line(box, 'mut warn', 'Small capacitors need the socket zeroed once: Calibration → zero with empty terminals.');
    line(box, 'mut', (m.lc === 1 ? 'Empty socket (nothing above 0.5 pF), ' : 'Empty socket, a capacitor below ~0.5 nF, ') + 'a diode or LED the wrong way round (anode goes to K), or an NPN with its base on 2 (slide it one hole to the right).');
  } else if (m.type === 'notransistor') {
    line(box, 'mlabel', 'No transistor action');
    line(box, 'mval', 'Gain below 1 both ways');
    line(box, 'mut', 'Turning it around did not help, so this is probably not a transistor: a 3-pin regulator (78Lxx), another IC, wrong legs, or a damaged part. Check the marking.');
    const b = document.createElement('button');
    b.className = 'sec'; b.style.marginTop = '8px'; b.textContent = 'Open the regulator test';
    b.onclick = () => { $('regbox').open = true; $('regbox').scrollIntoView({behavior: 'smooth'}); };
    box.append(b);
  } else if (m.type === 'pot') {
    line(box, 'mlabel', 'Potentiometer / trimmer');
    line(box, 'mval', eng(m.ohm, 'Ω') + ' · wiper ' + (m.pos * 100).toFixed(1) + ' %');
    line(box, 'mut', 'track 1–2 · wiper on 3 at ' + (m.pos * 100).toFixed(1) + ' % from pin 2 towards pin 1 · wiper source ' + eng(m.rw, 'Ω', 3) + ' · range ' + m.range);
    const bar = document.createElement('div');
    bar.style.cssText = 'height:10px;border-radius:5px;background:var(--line,#ddd);margin:8px 0;position:relative;max-width:260px';
    const knob = document.createElement('div');
    knob.style.cssText = 'position:absolute;top:-3px;width:6px;height:16px;border-radius:3px;background:currentColor;left:calc(' + (m.pos * 100).toFixed(1) + '% - 3px)';
    bar.append(knob);
    box.append(bar);
    line(box, 'mut', 'Turn it while measuring again to check for scratchy spots.');
  } else if (m.type === 'tl431') {
    if (!m.sw) {
      line(box, 'mlabel', 'TL431 test');
      line(box, 'mval', 'No switching');
      line(box, 'mut', 'The cathode did not collapse with REF up to ~3.1 V (cathode ' + m.vkoff.toFixed(1) + ' V off, ' + m.vkon.toFixed(1) + ' V with REF high). Wrong pins (K on 1, A on 2, REF on 3), damaged, or not a TL431.');
    } else {
      const ok = m.vref > 2.44 && m.vref < 2.55;
      const low = m.vref > 1.2 && m.vref < 1.28;
      line(box, 'mlabel', ok ? 'TL431 – works' : low ? 'Low-voltage shunt reference (1.24 V type)' : 'Shunt reference?');
      line(box, 'mval', 'Vref ' + m.vref.toFixed(3) + ' V');
      line(box, 'mut', 'cathode ' + m.vkoff.toFixed(1) + ' V off → ' + m.vkon.toFixed(2) + ' V on · source ' + m.voc.toFixed(1) + ' V');
      if (ok) line(box, 'mut', 'Within ±2 % of 2.495 V.');
      else if (low) line(box, 'mut warn', 'A TLV431-type part: its cathode is only rated 6 V, do not repeat this test with it.');
      else if (m.vref < 1.0) line(box, 'mut warn', 'Switches at ' + m.vref.toFixed(2) + ' V like a transistor base, not a reference: probably a transistor in the socket.');
      else line(box, 'mut warn', 'Not 2.495 V: a different reference, or a damaged part.');
    }
  } else if (m.type === 'reg') {
    const txt = {
      ok: ['Regulator ' + (m.nom % 1 ? m.nom.toFixed(1) : m.nom) + ' V', 'Output within ±5 % of a standard value: works.'],
      odd: ['Regulator?', 'Output does not match a standard 78Lxx value. Wrong part, damaged, or an adjustable type (LM317L needs its resistors).'],
      dropout: ['No regulation', 'The input was pulled down: the part draws more than 5.7 mA (shorted or damaged), sits the wrong way round, or needs more than ~18 V in (78L18, 78L24).'],
      none: ['No output', 'Dead, the wrong way round (IN on 1, GND on 2, OUT on 3), a negative 79Lxx, or not a regulator.'],
    }[m.st] || ['Regulator test', ''];
    line(box, 'mlabel', txt[0]);
    line(box, 'mval', 'OUT ' + m.vout.toFixed(2) + ' V');
    line(box, 'mut', 'IN ' + m.vin.toFixed(1) + ' V · source open-circuit ' + m.voc.toFixed(1) + ' V · output read to about ±0.15 V');
    line(box, m.st === 'ok' ? 'mut' : 'mut warn', txt[1]);
  } else {
    // never show a result without a heading
    line(box, 'mlabel', 'Unknown result');
    line(box, 'mval', m.type ? String(m.type) : '?');
    line(box, 'mut', 'The page does not know this result type yet: ' + JSON.stringify(m));
    console.warn('unknown measurement result', m);
  }
  const pic = partSvg(m);
  if (pic) box.append(pic);
  if (m.ms !== undefined) line(box, 'mut', 'took ' + (m.ms / 1000).toFixed(2) + ' s');
  if (m.raw) line(box, 'raw', 'Readings: ' + m.raw);
}

// ---------- what a forward voltage suggests (at ~2 mA) ----------
function vfGuess(vf) {
  if (vf < 0.15) return 'Very low: a short, or a germanium point-contact diode.';
  if (vf < 0.45) return 'Schottky or germanium diode.';
  if (vf < 0.95) return 'Silicon diode (or a transistor junction).';
  if (vf < 1.6) return 'Infrared LED, or two silicon diodes in series.';
  if (vf < 2.05) return 'Red, orange or yellow LED.';
  if (vf < 2.35) return 'Yellow-green / old green LED.';
  return 'Close to the 2.5 V limit: blue, white or true-green LEDs need the 24 V test.';
}

// ---------- picture of the part: package, pins, holes ----------
// Pin roles come from the measurement: hole 1 = K side (fed), 2 = ground, 3 = base/gate/output.
function partSvg(m) {
  let kind = null, pins = null, title = '';
  if (m.type === 'capacitor') { kind = 'cap'; pins = ['+ / K', '− / A']; title = 'Capacitor (plus to K if polarised)'; }
  else if (m.type === 'diode' && !m.open) { kind = m.vf > 1.1 ? 'led' : 'diode'; pins = ['anode → K', 'cathode → A']; title = kind === 'led' ? 'LED: long leg (anode) to K' : 'Diode: band (cathode) to A'; }
  else if (m.type === 'inductor') { kind = 'coil'; pins = ['K', 'A']; title = 'Coil'; }
  else if (m.type === 'bjt') { kind = 'to92'; pins = m.pol === 'npn' ? {1: 'C', 2: 'E', 3: 'B'} : {1: 'E', 2: 'C', 3: 'B'}; title = (m.pol === 'npn' ? 'NPN' : 'PNP') + ' in holes 1 2 3'; }
  else if (m.type === 'mosfet') { kind = 'to220'; pins = m.ch === 'n' ? {1: 'D', 2: 'S', 3: 'G'} : {1: 'S', 2: 'D', 3: 'G'}; title = (m.ch === 'n' ? 'N' : 'P') + '-MOSFET in holes 1 2 3'; }
  else if (m.type === 'reg') { kind = 'to92'; pins = {1: 'IN', 2: 'GND', 3: 'OUT'}; title = 'Regulator in holes 1 2 3'; }
  else if (m.type === 'tl431' && m.sw) { kind = 'to92'; pins = {1: 'K', 2: 'A', 3: 'REF'}; title = 'TL431 in holes 1 2 3'; }
  else if (m.type === 'pot') { kind = 'pot'; pins = {1: 'end', 2: 'end', 3: 'wiper'}; title = 'Potentiometer in holes 1 2 3'; }
  if (!kind) return null;
  const ns = 'http://www.w3.org/2000/svg';
  const svg = document.createElementNS(ns, 'svg');
  svg.setAttribute('viewBox', '0 0 260 150');
  svg.setAttribute('width', '260');
  svg.setAttribute('height', '150');
  svg.setAttribute('class', 'bands');
  const el = (name, attrs, text) => {
    const x = document.createElementNS(ns, name);
    for (const k in attrs) x.setAttribute(k, attrs[k]);
    if (text !== undefined) x.textContent = text;
    svg.append(x);
    return x;
  };
  const ink = 'currentColor', body = '#3a3a3a', lead = '#9a9a9a';
  const T = (x, y, t, a) => el('text', {x: x, y: y, 'font-size': 12, fill: ink, 'text-anchor': a || 'middle'}, t);
  T(130, 14, title);
  if (Array.isArray(pins)) {           // two legs, horizontal part, K left / A right
    if (kind !== 'led') el('line', {x1: 20, y1: 70, x2: 240, y2: 70, stroke: lead, 'stroke-width': 3});
    if (kind === 'cap') {
      el('rect', {x: 105, y: 40, width: 50, height: 60, rx: 22, fill: '#e0a040', stroke: '#a06a20'});
    } else if (kind === 'coil') {
      el('rect', {x: 90, y: 50, width: 80, height: 40, rx: 8, fill: '#2f6f3a', stroke: '#1d4a25'});
    } else if (kind === 'diode') {
      el('rect', {x: 95, y: 56, width: 70, height: 28, rx: 6, fill: body});
      el('rect', {x: 150, y: 56, width: 9, height: 28, fill: '#ddd'});
    } else {                           // LED from the side: dome, long leg to K
      el('path', {d: 'M105 95 L105 55 A25 25 0 0 1 155 55 L155 95 Z', fill: '#f2d21b', 'fill-opacity': .55, stroke: '#b8a020'});
      el('line', {x1: 118, y1: 95, x2: 118, y2: 140, stroke: lead, 'stroke-width': 3});
      el('line', {x1: 142, y1: 95, x2: 142, y2: 125, stroke: lead, 'stroke-width': 3});
      T(100, 136, 'K', 'end'); T(160, 122, 'A', 'start');
      return svg;
    }
    T(20, 96, pins[0], 'start'); T(240, 96, pins[1], 'end');
    T(20, 120, 'hole K', 'start'); T(240, 120, 'hole A', 'end');
    return svg;
  }
  // three legs: package front view, legs to holes 1 3 2 drawn in the order 1, 2, 3
  const xs = {1: 90, 2: 130, 3: 170};
  if (kind === 'pot') {
    el('rect', {x: 96, y: 30, width: 68, height: 40, rx: 6, fill: '#2f5fa8'});
    el('circle', {cx: 130, cy: 50, r: 12, fill: '#e8e8e8'});
    el('line', {x1: 130, y1: 50, x2: 130, y2: 40, stroke: '#333', 'stroke-width': 3});
  } else if (kind === 'to92') {
    el('path', {d: 'M100 72 L100 52 A30 30 0 0 1 160 52 L160 72 Z', fill: body});
  } else {
    el('rect', {x: 100, y: 22, width: 60, height: 14, fill: '#b8b8b8'});
    el('circle', {cx: 130, cy: 29, r: 4, fill: '#fff'});
    el('rect', {x: 100, y: 36, width: 60, height: 34, fill: body});
  }
  for (const h of [1, 2, 3]) {
    el('line', {x1: xs[h], y1: 70, x2: xs[h], y2: 110, stroke: lead, 'stroke-width': 3});
    el('text', {x: xs[h], y: 126, 'font-size': 13, 'font-weight': 700, fill: ink, 'text-anchor': 'middle'}, pins[h]);
    T(xs[h], 142, 'hole ' + h);
  }
  return svg;
}

// ---------- how to move a 3-leg part in the top row (1 2 3 1 2 3 2) ----------
function moveSvg(move) {
  if (!move) return null;
  const ns = 'http://www.w3.org/2000/svg';
  const svg = document.createElementNS(ns, 'svg');
  svg.setAttribute('viewBox', '0 0 300 110');
  svg.setAttribute('width', '300');
  svg.setAttribute('height', '110');
  svg.setAttribute('class', 'bands');
  const el = (name, attrs, text) => {
    const x = document.createElementNS(ns, name);
    for (const k in attrs) x.setAttribute(k, attrs[k]);
    if (text !== undefined) x.textContent = text;
    svg.append(x);
    return x;
  };
  const row = [1, 2, 3, 1, 2, 3, 2], x0 = 30, dx = 40;
  row.forEach((n, i) => {
    el('circle', {cx: x0 + i * dx, cy: 80, r: 7, fill: 'none', stroke: 'currentColor', 'stroke-width': 1.5});
    el('text', {x: x0 + i * dx, y: 104, 'font-size': 12, fill: 'currentColor', 'text-anchor': 'middle'}, String(n));
  });
  const legs = ['a', 'b', 'c'];
  const part = (start, cls, op) => {
    el('rect', {x: x0 + start * dx - 14, y: 34, width: 2 * dx + 28, height: 26, rx: 8, fill: cls, 'fill-opacity': op});
    legs.forEach((l, i) => el('text', {x: x0 + (start + i) * dx, y: 52, 'font-size': 12, 'font-weight': 700, fill: '#fff', 'text-anchor': 'middle', 'fill-opacity': op < 1 ? .8 : 1}, l));
  };
  if (move === 'turn') {
    part(0, '#3a3a3a', 1);
    el('text', {x: 150, y: 20, 'font-size': 13, fill: 'currentColor', 'text-anchor': 'middle'}, 'turn around: a b c → c b a in holes 1 2 3');
  } else {
    const from = move === 'right' ? 0 : 1, to = move === 'right' ? 1 : 0;
    part(from, '#9a9a9a', .45);
    part(to, '#3a3a3a', 1);
    el('text', {x: 150, y: 20, 'font-size': 13, fill: 'currentColor', 'text-anchor': 'middle'},
       move === 'right' ? 'slide one hole right: a b c from 1 2 3 to 2 3 1' : 'slide one hole left: a b c from 2 3 1 to 1 2 3');
  }
  return svg;
}

// ---------- E12, tolerance, colour bands ----------
const E12 = [1.0, 1.2, 1.5, 1.8, 2.2, 2.7, 3.3, 3.9, 4.7, 5.6, 6.8, 8.2];
const E24 = [1.0, 1.1, 1.2, 1.3, 1.5, 1.6, 1.8, 2.0, 2.2, 2.4, 2.7, 3.0, 3.3, 3.6, 3.9, 4.3, 4.7, 5.1, 5.6, 6.2, 6.8, 7.5, 8.2, 9.1];
const COLORS = ['#111', '#7a4a1e', '#d01c1c', '#f07c10', '#f2d21b', '#239b3a', '#1f4fd1', '#7b3fbf', '#8a8a8a', '#f4f4f4'];
const GOLD = '#c9a227', SILVER = '#c0c0c0';

function series(R, list) {
  const d = Math.floor(Math.log10(R));
  const out = [];
  for (let e = d - 1; e <= d + 1; e++) for (const m of list) out.push(Math.round(m * Math.pow(10, e) * 1000) / 1000);
  return out;
}

function nearest(R, list) {
  return series(R, list).reduce((a, b) => Math.abs(Math.log(R / b)) < Math.abs(Math.log(R / a)) ? b : a);
}

function showE12(box, R) {
  if (!(R >= 1 && R < 1e10)) return;
  const nom = nearest(R, E12);
  const dev = (R / nom - 1) * 100;
  const tol = [1, 2, 5, 10].find(t => Math.abs(dev) <= t);
  const div = document.createElement('div');
  div.className = 'e12';
  const sign = dev >= 0 ? '+' : '−';
  const t1 = document.createElement('div');
  t1.innerHTML = 'E12: <b></b> <span class="mut"></span>';
  t1.querySelector('b').textContent = eng(nom, 'Ω', 2);
  t1.querySelector('span').textContent = sign + Math.abs(dev).toFixed(2) + ' %' + (tol ? ' → within ±' + tol + ' %' : ' → not an E12 value');
  div.append(t1);
  // a reading that fits two E12 values within 10 % (the E12 tolerance)
  const both = series(R, E12).filter(n => Math.abs(R / n - 1) <= 0.10);
  if (both.length > 1) {
    const w = document.createElement('div');
    w.className = 'warn';
    w.textContent = 'Fits two E12 values within ±10 %: ' + both.map(n => eng(n, 'Ω', 2)).join(' or ');
    div.append(w);
  }
  const n24 = nearest(R, E24);
  const d24 = (R / n24 - 1) * 100;
  if (n24 !== nom && Math.abs(d24) < Math.abs(dev)) {
    {
      const w = document.createElement('div');
      w.className = 'mut';
      w.textContent = 'Nearest E24: ' + eng(n24, 'Ω', 2) + ' (' + (d24 >= 0 ? '+' : '−') + Math.abs(d24).toFixed(2) + ' %)';
      div.append(w);
    }
  }
  if (tol) div.append(bandSvg(nom, tol));
  box.append(div);
}

// 4 bands: digit, digit, multiplier, tolerance (of the E12 value)
function bandSvg(nom, tol) {
  const e = Math.floor(Math.log10(nom) + 1e-9);
  const two = Math.round(nom / Math.pow(10, e - 1));   // 10..82
  const mult = e - 1;
  const mc = mult >= 0 ? COLORS[mult] : (mult === -1 ? GOLD : SILVER);
  const tc = {1: COLORS[1], 2: COLORS[2], 5: GOLD, 10: SILVER}[tol];
  const cols = [COLORS[Math.floor(two / 10)], COLORS[two % 10], mc, tc];
  const ns = 'http://www.w3.org/2000/svg';
  const svg = document.createElementNS(ns, 'svg');
  svg.setAttribute('viewBox', '0 0 220 48');
  svg.setAttribute('width', '220');
  svg.setAttribute('height', '48');
  svg.setAttribute('class', 'bands');
  const el = (name, attrs) => {
    const x = document.createElementNS(ns, name);
    for (const k in attrs) x.setAttribute(k, attrs[k]);
    svg.append(x);
  };
  el('line', {x1: 0, y1: 24, x2: 220, y2: 24, stroke: '#9a9a9a', 'stroke-width': 3});
  el('rect', {x: 40, y: 6, width: 140, height: 36, rx: 14, fill: '#d9c29a', stroke: '#a88d5f'});
  [62, 84, 106, 150].forEach((x, i) => el('rect', {x: x, y: 6, width: 12, height: 36, fill: cols[i], stroke: 'rgba(0,0,0,.25)'}));
  return svg;
}

// ---------- battery ----------
function hm(min) {
  const h = Math.floor(min / 60), m = min % 60;
  return h ? h + ' h ' + m + ' min' : m + ' min';
}

function showBat(m) {
  $('batinfo').textContent = 'Internal resistance ' + (m.rint * 1000).toFixed(0) + ' m\u03a9' + (m.rintOk ? '' : ' (default)') +
    ' \u00b7 voltage correction \u00d7' + m.vfac.toFixed(4) + ' \u00b7 curve: ' +
    (m.learned ? 'recorded on this cell (full battery lasted ' + hm(m.runmin) + ')' : 'typical Li-Po (not recorded yet)');
  $('calprog').textContent = m.cal ? 'Recording: ' + hm(m.caln) + ' so far. Leave it running until it switches off.' : '';
  drawCurve(m.curve, m.learned);
}

// Voltage over charge: recorded (or default) curve, 0 % left, 100 % right
function drawCurve(c, learned) {
  const svg = $('curvesvg');
  const W = 320, H = 150, L = 34, B = 20, T = 8, R = 8;
  const vMin = Math.min(3.2, Math.floor(c[0] / 100) / 10), vMax = 4.25;   // room for a low 0 % point
  const x = p => L + (W - L - R) * p / 100;
  const y = v => T + (H - T - B) * (1 - (v - vMin) / (vMax - vMin));
  let g = '';
  for (const v of [3.0, 3.2, 3.4, 3.6, 3.8, 4.0, 4.2].filter(v => v > vMin)) {
    g += '<line x1="' + L + '" x2="' + (W - R) + '" y1="' + y(v) + '" y2="' + y(v) + '" style="stroke:var(--line)"/>';
    g += '<text x="' + (L - 4) + '" y="' + (y(v) + 4) + '" font-size="10" text-anchor="end" style="fill:var(--mut)">' + v.toFixed(1) + '</text>';
  }
  for (const p of [0, 50, 100]) g += '<text x="' + x(p) + '" y="' + (H - 4) + '" font-size="10" text-anchor="' + (p === 0 ? 'start' : p === 100 ? 'end' : 'middle') + '" style="fill:var(--mut)">' + p + ' %</text>';
  const pts = c.map((mv, k) => x(k * 5).toFixed(1) + ',' + y(mv / 1000).toFixed(1)).join(' ');
  g += '<polyline points="' + pts + '" fill="none" stroke-width="2" style="stroke:' + (learned ? 'var(--on)' : 'var(--mut)') + '"/>';
  svg.innerHTML = g;
}

function batCmd(cmd, text) {
  if (busy) return;
  setBusy(true);
  $('calprog').textContent = text;
  send(cmd).then(() => setBusy(false));
}

// ---------- calibration ----------
function showCal(rk, g0) {
  const leak = g0 > 0 ? eng(1 / g0, 'Ω', 3) : 'none measured';
  $('cal').textContent = 'Contacts ' + (rk > 0 ? rk.toFixed(3) + ' Ω' : 'not zeroed') + ' · leakage ' + leak;
}

function showZero(m) {
  if (m.what === 'short') calRk = m.rk; else calG0 = m.g0;
  showCal(calRk, calG0);
  const box = $('mres');
  box.innerHTML = '';
  line(box, 'mlabel', 'Calibration saved');
  line(box, 'mval', m.what === 'short' ? 'Contacts ' + m.rk.toFixed(3) + ' Ω' : 'Leakage ' + (m.g0 > 0 ? eng(1 / m.g0, 'Ω', 3) : 'none'));
  if (m.what === 'open') {
    if (m.aok) line(box, 'mut', 'Small capacitors: node ' + eng(m.carea, 'F', 4) + ' ±' + eng(Math.max(m.ase, 1e-14), 'F', 2) + ' stored (charge-area method).');
    else line(box, 'mut warn', 'Node capacitance could not be measured: small capacitors stay "open".');
    if (m.lcok) line(box, 'mut', 'LC oscillator ' + (m.f0 / 1e3).toFixed(1) + ' kHz, socket ' + eng(m.copen, 'F', 3));
  }
}

// ---------- status and bring-up tools ----------
function buildRelays() {
  const box = $('relays');
  box.innerHTML = '';
  relays.forEach((r, i) => {
    const row = document.createElement('div');
    row.className = 'relay row';
    const txt = document.createElement('div');
    txt.className = 'txt';
    const b = document.createElement('b'); b.textContent = r.name;
    const s = document.createElement('span'); s.textContent = r.action;
    txt.append(b, s);
    const left = document.createElement('span');
    left.className = 'left'; left.id = 'left' + i;
    const sw = document.createElement('button');
    sw.className = 'sw'; sw.id = 'rel' + i; sw.setAttribute('aria-label', r.name);
    sw.onclick = () => send('relay ' + r.n + ' ' + (relayOn[i] ? 0 : 1));
    row.append(txt, left, sw);
    box.append(row);
  });
}

// ---------- home Wi-Fi ----------
const hex = t => Array.from(new TextEncoder().encode(t)).map(b => b.toString(16).padStart(2, '0')).join('');

function showWifi(m) {
  const st = {connected: 'Connected to ', connecting: 'Connecting to ', failed: 'Cannot join ', off: 'Not joined to a home network.'}[m.state] || m.state;
  let t = m.state === 'off' ? st : st + m.sta;
  if (m.state === 'connected') t += ' · ' + m.ip + ' (' + m.host + ') · ' + m.rssi + ' dBm';
  if (m.state === 'failed') t += ': network not found or wrong password';
  $('wifistate').textContent = t;
  if (m.sta && !$('wssid').value) $('wssid').value = m.sta;
  if (m.state === 'connecting') setTimeout(() => send('wifi'), 2500);
  showLan(m.state, m.ip, m.host);
}

function showLan(state, ip, host) {
  const el = $('lanline');
  el.innerHTML = '';
  if (state !== 'connected' || !ip) return;
  el.append('Home Wi-Fi: ');
  const a = document.createElement('a');
  a.href = 'http://' + ip + '/';
  a.textContent = ip;
  el.append(a, ' · ' + (host || 'tester.local'));
}

function showScan(m) {
  const sel = $('wlist');
  sel.innerHTML = '';
  const o0 = document.createElement('option');
  o0.value = ''; o0.textContent = m.nets.length ? 'Pick a network…' : 'Nothing found';
  sel.append(o0);
  for (const n of m.nets.sort((a, b) => b.rssi - a.rssi)) {
    const o = document.createElement('option');
    o.value = n.ssid;
    o.textContent = n.ssid + ' (' + n.rssi + ' dBm' + (n.open ? ', open' : '') + ')';
    sel.append(o);
  }
  $('wscan').disabled = false;
}

function showStatus(m) {
  const pct = m.pct !== undefined ? m.pct : null;
  $('pct').textContent = pct === null ? m.vbat.toFixed(2) + ' V' : pct + ' %';
  $('vbat').textContent = 'Battery \u00b7 ' + m.vbat.toFixed(2) + ' V';
  $('battxt').textContent = pct === null ? '' : (m.usb ? '\u21af ' : '') + pct + ' %';
  $('batfill').style.width = (pct === null ? 0 : Math.max(2, pct) * 0.21) + 'px';
  $('bat').classList.toggle('low', pct !== null && pct <= 15 && !m.usb);
  $('usb').textContent = m.usb ? 'charging' : 'no';
  $('lowbat').textContent = (pct !== null && pct <= 10 && !m.usb) ? 'Battery low: charge it soon, readings and relays get unreliable near empty.' : '';
  if (m.usb) {
    $('vbat').textContent = 'Charging \u00b7 ' + m.vbat.toFixed(2) + ' V' +
      (m.bfull > 0 ? ' \u00b7 ~' + hm(m.bfull) + ' to full' : (m.bcv ? ' \u00b7 almost full' : ''));
  }
  else if (m.bmin >= 0 && pct !== null) $('vbat').textContent += ' \u00b7 ' + (m.blearned ? '' : '~') + hm(m.bmin) + ' left';
  if (m.bcal >= 0) $('calprog').textContent = 'Recording: ' + hm(m.bcal) + ' so far, ' + m.vbat.toFixed(3) + ' V. Leave it running until it switches off.';
  $('btns').textContent = 'BTN1 ' + (m.btn1 ? 'pressed' : 'up') + ' · BTN2 ' + (m.btn2 ? 'pressed' : 'up');
  ledOn = !!m.led;
  $('led').classList.toggle('on', ledOn);
  if (m.wifi) $('rssi').textContent = m.wifi.rssi === null ? '–' : m.wifi.rssi;
  if (m.sta) showLan(m.sta.state, m.sta.ip, 'tester.local');
  relayOn = m.relays.map(x => !!x);
  relayOn.forEach((on, i) => {
    const sw = $('rel' + i);
    if (sw) sw.classList.toggle('on', on);
    const l = $('left' + i);
    if (l) l.textContent = on ? Math.ceil(m.left[i]) + ' s' : '';
  });
}

function rows(table, list) {
  const t = $(table);
  t.innerHTML = '';
  for (const [k, v] of list) {
    const tr = t.insertRow();
    tr.insertCell().textContent = k;
    tr.insertCell().textContent = v;
  }
}

function badge(id, ok, okText, badText) {
  $(id).innerHTML = '';
  const s = document.createElement('span');
  s.className = 'badge ' + (ok ? 'ok' : 'bad');
  s.textContent = ok ? okText : badText;
  $(id).append(s);
}

function showTerm(m) {
  badge('termok', m.ok, 'below ' + m.limit + ' V', 'VOLTAGE PRESENT');
  rows('termt', m.T.map((x, i) => ['T' + (i + 1) + '  (avg ' + x.avg.toFixed(1) + ' mV, spike ' + x.spike + ' mV)',
                                    x.v.toFixed(3) + ' V']));
}

function showLc(m) {
  const kHz = f => isFinite(f) && f > 0 ? (f / 1e3).toFixed(1) + ' kHz' : 'none';
  let verdict;
  if (!m.pcnt) verdict = 'Pulse counter did not start (firmware).';
  else if (m.edges === 0) verdict = 'FREQ_IN does not toggle: stuck ' + (m.high > 0.5 ? 'HIGH' : 'LOW') + ' → the oscillator does not run (TLV3201, its supply, the tank or the FREQ_IN track).';
  else if (!(m.f0 > 0)) verdict = 'FREQ_IN toggles but the counter reads nothing (last window ' + m.win0 + ').';
  else verdict = 'Oscillator runs.';
  $('lcres').textContent = verdict + ' f0 ' + kHz(m.f0) + ', with C21 ' + kHz(m.f1) +
    (m.c0 > 0 ? ', C0 ' + eng(m.c0, 'F', 3) + ', L2 ' + eng(m.l2, 'H', 3) : '') +
    ' · FREQ_IN high ' + Math.round(m.high * 100) + ' %, ' + m.edges + ' edges seen · counter ' + m.api;
}

function showSelf(m) {
  if (!m.spi) { badge('selfok', false, '', 'SPI FAIL'); rows('selft', [['registers read back', m.regs]]); return; }
  if (!m.drdy) { badge('selfok', false, '', 'NO DRDY'); rows('selft', [['registers read back', m.regs]]); return; }
  badge('selfok', true, 'SPI + conversions OK', '');
  rows('selft', [
    ['Chip temperature', m.temp.toFixed(2) + ' °C'],
    ['REF5025', m.vref.toFixed(5) + ' V'],
    ['AVDD', m.avdd.toFixed(4) + ' V'],
    ['Offset, gain 1', m.g1.off.toFixed(2) + ' µV'],
    ['Noise, gain 1', m.g1.noise.toFixed(2) + ' µV'],
    ['Offset, gain 128', m.g128.off.toFixed(3) + ' µV'],
    ['Noise, gain 128', m.g128.noise.toFixed(3) + ' µV'],
    ['Time', m.ms + ' ms'],
  ]);
}

$('meas').onclick = () => startMeasure('measure', 'Measuring…');
$('diode').onclick = () => startMeasure('measure d', 'Diode test…');
$('v24').onclick = () => startMeasure('measure z', '24 V test\u2026');
$('reg').onclick = () => startMeasure('measure r', 'Regulator test\u2026');
$('pot').onclick = () => startMeasure('measure p', 'Potentiometer\u2026');
$('tl431').onclick = () => startMeasure('measure k', 'TL431 test\u2026');
$('dmmsave').onclick = () => {
  const v = parseFloat($('dmm').value.replace(',', '.'));
  if (!(v > 2.5 && v < 4.5)) { $('calprog').textContent = 'Type the voltage in volts, e.g. 3.912'; return; }
  batCmd('bat dmm ' + v.toFixed(3), 'Saving\u2026');
};
$('rintbtn').onclick = () => batCmd('bat rint', 'Measuring the internal resistance\u2026');
$('calstart').onclick = () => batCmd('bat start', 'Starting\u2026');
$('calstop').onclick = () => batCmd('bat stop', 'Cancelled.');
$('caldef').onclick = () => batCmd('bat default', 'Back to the typical curve.');
$('batsec').addEventListener('toggle', () => { if ($('batsec').open) send('bat'); });
$('zopen').onclick = () => startMeasure('zero open', 'Zeroing with empty terminals…');
$('zshort').onclick = () => startMeasure('zero short', 'Zeroing with K and A shorted…');
$('alloff').onclick = () => send('alloff');
$('led').onclick = () => send('led ' + (ledOn ? 0 : 1));
$('term').onclick = () => send('term');
$('lcbtn').onclick = () => { $('lcres').textContent = 'measuring…'; send('lc'); };
$('self').onclick = () => { $('selfok').innerHTML = ' running…'; send('selftest'); };

send('hello');
send('wifi');
$('wscan').onclick = () => { $('wscan').disabled = true; $('wlist').innerHTML = '<option>searching…</option>'; send('wifi scan'); };
$('wlist').onchange = () => { if ($('wlist').value) { $('wssid').value = $('wlist').value; $('wpass').focus(); } };
$('wjoin').onclick = () => {
  const ss = $('wssid').value.trim();
  if (!ss) { $('wifistate').textContent = 'Type or pick the network name first.'; return; }
  send('wifi join ' + hex(ss) + ' ' + hex($('wpass').value));
  $('wpass').value = '';
};
$('wforget').onclick = () => send('wifi forget');
send('status');
setInterval(() => { if (queued === 0) send('status'); }, 1000);
setInterval(() => $('dot').classList.toggle('ok', Date.now() - lastOk < 3000), 500);
</script>
</body>
</html>
)HTML";
