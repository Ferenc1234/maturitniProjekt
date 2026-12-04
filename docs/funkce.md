# Funkce a specifikace

Bateriově napájený tester součástek na **ESP32-S3-WROOM-1-N8**. Návrh je v EasyEDA Standard (projekt `maturitni_projekt`). Popis zapojení je v [hardware.md](hardware.md), pravidla pro firmware v [firmware.md](firmware.md).

---

## 1. Implementované funkce (hardware)

### 1.1 Analogové měřicí jádro
- [x] **24bitový Σ-Δ převodník TI ADS1220** (SPI, interní oscilátor). Vstupy:
  - AIN0 = měřicí uzel `MEASURE_HIGH` (přes 330 Ω)
  - AIN1 = proud zátěže baterie
  - AIN2 = dělič 24V větve
  - AIN3 = báze/hradlo (svorka T3)
- [x] **Reference TI REF5025** (2,5 V) s 1 µF na vývodu TRIM/NR.
- [x] **Buffer reference OPA2333** (polovina A). Měřicí proud jde z výstupu `TEST_2V5`, ne přímo z reference.
- [x] **Ratiometrické měření:** dělič i ADC mají stejnou referenci, takže absolutní chyba reference se vyruší.

### 1.2 Měření odporu
- [x] Multiplexer **TMUX1108** přepíná referenční rezistory **1 kΩ / 10 kΩ / 100 kΩ / 1 MΩ (0,1 %, 25 ppm/°C)**.
- [x] Hodnoty pod 100 Ω se měří na rozsahu 1 kΩ. Odpor kontaktů relé a patice se odečte nulováním se zkratovanými svorkami.

### 1.3 L/C měření
- [x] Oscilátor typu AADE s komparátorem **TLV3201**, rezonanční obvod 22 µH + 1 nF C0G (≈ 1,07 MHz). Kmitočet měří čítač (PCNT) ESP32.
- [x] Kalibrační kondenzátor 1 nF (1 %, C0G) se připíná tranzistorem (IO38).
- [x] Měřená součástka se připojí paralelně k obvodu přes kanál S7 multiplexeru.
- [x] Velké kondenzátory (elektrolyty) se měří časovou konstantou nabíjení přes referenční rezistor (firmware).

### 1.4 24V modul (Zenerovy diody, LED, tyristory, U_GS(th))
- [x] Step-up **MT3608** → 24 V (zapíná ho IO37).
- [x] Zdroj proudu **LM317L** s R18 = 220 Ω → **≈ 5,7 mA**.
- [x] Dělič **100 kΩ / 10 kΩ (0,1 %)** → AIN2 (21 V → 1,9 V).
- [x] Relé K2 odpojí 24V větev od 3,3V jádra. V klidu je svorka T1 na měřicím jádru, po sepnutí na zdroji proudu.

### 1.5 Polovodiče a 3. svorka
- [x] Buzení báze/hradla: PWM (IO35) → RC 10 kΩ / 1 µF → sledovač OPA2333 (polovina B) → **R_B = 1 kΩ (0,1 %)** → T3. Vstup AIN3 měří napětí přímo na bázi/hradle.
- [x] Proud báze až ≈ 2,5 mA (stačí i pro citlivé triaky). Napětí hradla 0–3,3 V.
- [x] V patici jsou piny **5-6-7 = T1-T1-T2**: hradlo + kolektor MOSFETu na T1 → měření U_GS(th) až do ~20 V v režimu 24 V.

### 1.6 Tester baterií
- [x] Pulzní zátěž: relé K_BAT1 → MOSFET **AO3400A** (hradlo z PWM IO36 přes RC) → **R_sense 1 Ω** → AIN1.
- [x] Zatěžovací proud 1–500 mA, řízený firmwarem, puls 50 ms až několik sekund.
- [x] Vnitřní odpor R_i = ΔU / ΔI, orientační stav nabití (SoC) a odhad zbývající kapacity.

### 1.7 Ochrana svorek (×3, nezávisle)
- [x] V klidu je každá svorka odpojená od měřicího jádra relé **HFD3/3-SR**:
  - v cestě jsou dva rozpojené kontakty v sérii (2 × 1000 VAC),
  - mezi cívkou a kontakty je izolace 2000 VAC.
- [x] V klidu je na svorce jen **snímací dělič**: PTC B59907A0120A062 → 5 × 100 kΩ → 3 × 1 kΩ (1 : 168, 400 V → 2,38 V). Za ním je 2 × 4,7 kΩ, 10 nF a svorková dioda BAT54S → ADC ESP32.
- [x] **Vybíjení** 6 × 100 kΩ (600 kΩ) na každé svorce.
- [x] Firmware připne měřicí jádro až když jsou všechny svorky ≤ 3 V (baterie ≤ 15 V).

### 1.8 Napájení, rozhraní, signalizace
- [x] Li-Pol 1S (JST-PH), nabíječka **TP4056** (400 mA) přes **USB-C**, LDO **AP2112K-3.3**, vypínač na EN.
- [x] Měření napětí baterie (IO6) a detekce USB (IO8, analogově).
- [x] Nativní USB ESP32 (programování, data do PC).
- [x] Univerzální konektor displeje 1×8 (SPI TFT ST7735/ST7789 nebo I²C OLED).
- [x] Stavová LED (IO45), tlačítka BOOT a RESET.
- [x] Pull-up 10 kΩ na `ADC_CS` (SPI se při bootu nerozjede).

---

## 2. Měřicí rozsahy a očekávaná přesnost

Odhad z parametrů součástek. Předpokládá jednorázovou kalibraci (přesný rezistor, kalibrační C21, proud 24V zdroje) a nulování (otevřené / zkratované svorky) před měřením.

| Součástka | Rozsah | Přesnost |
|---|---|---|
| Rezistory | 100 Ω – 1 MΩ | ±0,1–0,2 % |
| | 10 – 100 Ω | ±0,3–0,5 % |
| | 1 – 10 Ω, 1 – 10 MΩ | ±1–3 % |
| Kondenzátory (LC) | ~1 pF – 100 nF | ±(1 % + 0,5 pF) |
| Kondenzátory (nabíjení RC) | ~10 nF – 10 mF | ±2–5 % |
| Cívky | 0,5 µH – 1 mH | ±2–5 % |
| | 1 – 10 mH | ~±10 % |
| Diody, červené/žluté/zelené LED | Vf do 2,4 V (0,2–2 mA) | ±1 mV |
| Zenerovy diody, modré/bílé LED | 1 – 20 V při ≈ 5,7 mA | ±0,1–0,2 % |
| Bipolární tranzistory | hFE při I_C 0,1–2,5 mA, U_CE ≤ 2,5 V | ±2–5 % |
| MOSFET N/P | typ, substrátová dioda, spínání, U_GS(th) do ~20 V | ±5 mV |
| JFET | I_DSS | ±1 % |
| Citlivé tyristory a triaky | spouštění + přidržení při ≈ 5,7 mA | dobrý / vadný, typ |
| Baterie | napětí 0,5–15 V | ±0,05–0,1 % |
| | vnitřní odpor | ±(2 % + 30 mΩ) |
| | orientační kapacita (test 2–5 s) | ±20–30 % |
| Stejnosměrné napětí na svorkách | do 15 V | ±0,1 % |
| | 15–400 V DC, síť | jen hrubě, varování |

**Klasifikace do řady E12:**
- Interval hodnoty se počítá s kombinovanou nejistotou σ = √(σ_náh² + σ_sys²), k = 3. Nepoužívá se „nejbližší hodnota“.
- Když se interval překrývá se dvěma hodnotami řady, vypíší se obě s varováním.
- Toleranční třídu 1 % / 5 % / 10 % lze spolehlivě rozlišit zhruba od 10 Ω do 1 MΩ.

---

## 3. Záměrně vynechané funkce (a proč)

| Funkce | Důvod |
|---|---|
| Rozsah 100 Ω (spínání MOSFETem) | Potřeboval by 25 mA z reference, buffer OPA2333 dá ~5 mA. Rozsah 1 kΩ s nulováním pokryje hodnoty do ~10 Ω s přesností ~0,2 %. |
| Skutečné 4vodičové (Kelvinovo) měření | Patice ZIF se dotýká každého vývodu jen jedním kontaktem, Kelvin s ní nejde. Odpor kontaktů se odečítá nulováním. |
| Automatická detekce pořadí vývodů | Každá svorka je za ochranou do 400 V a má pevnou roli; prohazování rolí by chtělo ~9 relé. Firmware pozná typ součástky z diodových testů a řekne, jak ji otočit. |
| Vybíjení 100 Ω / 2 W | Kondenzátor 100 µF / 400 V má 8 J a síť by do rezistoru dala ~500 W, SMD rezistor to nevydrží. Relé HFD3 neumí spínat 400 V DC. Místo toho je bezpečné pomalé vybíjení 600 kΩ. |
| Elektronická zátěž s OPA2333 (CC) | Polovina B zesilovače budí bázi. Pro vnitřní odpor stačí změřený proud (R = ΔU/ΔI), konstantní proud není nutný. |
| Plný test kapacity, NTC | 500 mA trvale = ~1,6 W v pouzdře SOT-23. Relé by vybila vlastní článek testeru dřív, než test doběhne. Zůstává orientační test 2–5 s. |
| R_DS(on) výkonových MOSFETů, miliohmy | Měřicí proud ≤ 2,5 mA a kontakty kolísají ±10–20 mΩ, chyba by byla větší než měřená hodnota. Chtělo by to Kelvinovy svorky a proud v ampérech. |
| Běžné/výkonové tyristory a triaky | Potřebují 15–50 mA na hradle i pro přidržení, deska dá ≈ 5,7 mA (anoda) a ≈ 2,5 mA (hradlo). |
| Krystaly, ESR kondenzátorů | Vyžadují vlastní oscilátor nebo AC měření na ~100 kHz. |

---

## 4. Co zbývá (roadmapa)

### Hardware
- [ ] Vedení spojů na DPS + DRC. Poznámky k layoutu jsou v [vyroba.md](vyroba.md).
- [ ] Montážní otvory, potisk rolí svorek u patice.
- [ ] Objednání (JLCPCB), osazení ručně pájených dílů, oživení.

### Firmware
- [ ] Ovladače: ADS1220 (SPI), TMUX1108, relé, PCNT, PWM, displej.
- [ ] Bezpečnostní předtest svorek a řízení relé podle [firmware.md](firmware.md).
- [ ] Kalibrace (rozsahy, LC, proud 24V zdroje) a nulování.
- [ ] Měřicí režimy: R, C, L, dioda, tranzistor, MOSFET, tyristor/triak, baterie, napětí.
- [ ] Klasifikace E12 s tolerancemi a barevné pruhy.
- [ ] Web rozhraní (Wi-Fi zapnuté až po měření).
