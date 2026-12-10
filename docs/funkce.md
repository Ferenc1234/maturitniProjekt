# Funkce a specifikace

Bateriově napájený tester součástek na **ESP32-S3** (čip ESP32-S3FN8 přímo na desce, anténa na DPS). Návrh je v EasyEDA Standard (projekt `maturitni_projekt`). Popis zapojení je v [hardware.md](hardware.md), pravidla pro firmware v [firmware.md](firmware.md), srovnání s LCR-T7 a podobnými testery v [porovnani.md](porovnani.md) a historie změn návrhu v [historie-navrhu.md](historie-navrhu.md).

Funkce označené **(FW)** nepotřebují žádný hardware navíc, jen firmware. Postup je popsaný v [firmware.md](firmware.md).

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
- [x] **10 MΩ (1 %)** na kanálu S1 pro rozsah **10–50 MΩ**. Před měřením se nuluje s otevřenými svorkami (svod desky a vstup ADC). Rezistor se jednou zkalibruje proti 1 MΩ 0,1 % (FW).
- [x] Hodnoty pod 100 Ω se měří na rozsahu 1 kΩ. Odpor kontaktů relé a patice se odečte nulováním se zkratovanými svorkami.

### 1.3 Kondenzátory a cívky
- [x] Oscilátor typu AADE s komparátorem **TLV3201**, rezonanční obvod 22 µH + 1 nF C0G (≈ 1,07 MHz). Kmitočet měří čítač (PCNT) ESP32.
- [x] Kalibrační kondenzátor 1 nF (1 %, C0G) se připíná tranzistorem (IO36).
- [x] Měřená součástka se připojí paralelně k obvodu přes kanál S7 multiplexeru.
- [x] Velké kondenzátory (elektrolyty) se měří časovou konstantou nabíjení přes referenční rezistor (FW).
- [x] **ESR elektrolytů od ~100 µF a kapacita 10–100 mF** pulzní metodou přes zátěž baterie (K_BAT1, AO3400A, R_sense 1 Ω), plus na T1 (FW).
- [x] **Vloss** (ztráta napětí po nabití) u všech kondenzátorů: nabít, odpojit multiplexer, sledovat pokles (FW).
- [x] **Velké cívky (≳ 1–2 H)** z časové konstanty RL přes rezistor 1 kΩ, ADS1220 na 2000 SPS (FW).

### 1.4 24V modul (Zenerovy diody, LED, tyristory, U_GS(th))
- [x] Step-up **MT3608** → 24 V (zapíná ho IO47).
- [x] Zdroj proudu **LM317L** s R18 = 220 Ω → **≈ 5,7 mA**, napětí naprázdno ≈ 20–22 V, proud drží do ≈ 18 V na součástce.
- [x] Dělič **100 kΩ / 10 kΩ (0,1 %)** → AIN2 (21 V → 1,9 V).
- [x] Relé K2 odpojí 24V větev od 3,3V jádra. V klidu je svorka T1 na měřicím jádru, po sepnutí na zdroji proudu.

### 1.5 Polovodiče a 3. svorka
- [x] Buzení báze/hradla: PWM (IO4) → RC 10 kΩ / 1 µF → sledovač OPA2333 (polovina B) → **R_B = 1 kΩ (0,1 %)** → T3. Vstup AIN3 měří napětí přímo na bázi/hradle.
- [x] Proud báze/hradla až ≈ 2,4 mA (stačí pro citlivé tyristory a triaky). Napětí hradla 0–3,3 V.
- [x] Patice ZIF-14 v rozložení jako **LCR-T7**: horní řada `1 2 3 1 2 3 2`, dolní řada `K K A 1 2 3 3` (K = T1, A = T2).
- [x] **U_GS(th) MOSFETu až do ~18 V:** N-kanál hradlo + drain na K, source na A; P-kanál obráceně (source na K, hradlo + drain na A); režim 24 V.
- [x] **IGBT:** U_GE(th) stejně jako u MOSFETu (G + C na K, E na A) a dioda v pouzdře (FW). IGBT od MOSFETu firmware spolehlivě nerozliší, typ volí uživatel.

### 1.6 Tester baterií
- [x] Pulzní zátěž: relé K_BAT1 → MOSFET **AO3400A** (hradlo z PWM IO35 přes RC) → **R_sense 1 Ω** → AIN1.
- [x] Zatěžovací proud 1–500 mA, řízený firmwarem, puls 50 ms až několik sekund.
- [x] Vnitřní odpor R_i = ΔU / ΔI, orientační stav nabití (SoC) a odhad zbývající kapacity.

### 1.7 Ochrana svorek (×3, nezávisle)
- [x] V klidu je každá svorka odpojená od měřicího jádra relé **HFD3/3-SR**:
  - v cestě jsou dva rozpojené kontakty v sérii (rozpojený kontakt má podle datasheetu izolační pevnost 1000 VAC; dva v sérii dávají rezervu, ne zaručených 2000 VAC),
  - mezi cívkou a kontakty je izolace 2000 VAC.
- [x] V klidu je na svorce jen **snímací dělič**: PTC B59907A0120A062 → 5 × 100 kΩ → 3 × 1 kΩ (1 : 168, 400 V → 2,38 V). Za ním je 2 × 4,7 kΩ, 10 nF a svorková dioda BAT54S → ADC ESP32.
- [x] **Vybíjení** 6 × 100 kΩ (600 kΩ) na každé svorce.
- [x] Ochrana do 400 V platí jen **při rozepnutých relé**. Sepnuté K_ISO připojí svorku k měřicímu jádru, které snese jen pár voltů; proto firmware spíná relé až po kontrole napětí a drží je sepnutá jen po dobu měření.
- [x] Firmware připne měřicí jádro jen k pasivní součástce: všechny svorky ≤ 0,2 V a postupně (nejdřív T2 na měřicí zem, znovu kontrola napětí T1/T3, pak T1/T3). Plovoucí zdroj se při předtestu rozdělí na ±U/2, proto nestačí kontrola jednotlivých svorek. Baterie do 15 V (plus na T1) mají vlastní vstupní sekvenci, viz [firmware.md](firmware.md).
- [x] **Šroubovací svorkovnice J3** (3 × 5 mm, 250 V) pro měřicí hroty, paralelně k T1/T2/T3. Patice ZIF snese jen 50 V, a protože je paralelně, vidí stejné napětí.

### 1.8 Napájení, rozhraní, signalizace
- [x] Li-Pol 1S (JST-PH), nabíječka **TP4056** (400 mA) přes **USB-C**, LDO **AP2112K-3.3**, vypínač na EN.
- [x] Ochrana USB: ESD dioda USBLC6-2SC6 na D+/D−/VBUS, TVS SMF5.0A na VBUS, 22 Ω v sérii s D+/D−.
- [x] Vypínač a konektor článku míří ven z desky (krabička z 3D tiskárny).
- [x] Měření napětí baterie (IO6) a detekce USB (IO7, analogově).
- [x] Nativní USB ESP32 (programování, data do PC).
- [x] Univerzální konektor displeje 1×8 (SPI TFT ST7735/ST7789 nebo I²C OLED).
- [x] Stavová LED (IO3), tlačítko RESET a dvě uživatelská tlačítka u svorek: **BTN1** (IO0, zároveň BOOT) a **BTN2** (IO39).
- [x] Pull-up 10 kΩ na `ADC_CS` (SPI se při bootu nerozjede).

---

## 2. Měřicí rozsahy a očekávaná přesnost

Odhad z parametrů součástek. Předpokládá jednorázovou kalibraci (přesný rezistor, kalibrační C21, proud 24V zdroje, napěťový zisk přesným zdrojem napětí) a nulování (otevřené / zkratované svorky) před měřením. Bez kalibrace napěťového zisku je přesnost napětí dána tolerancí REF5025 a děliče (≈ ±0,1–0,2 %).

| Součástka | Rozsah | Přesnost |
|---|---|---|
| Rezistory | 100 Ω – 1 MΩ | ±0,1–0,2 % |
| | 10 – 100 Ω | ±0,3–0,5 % |
| | 1 – 10 Ω, 1 – 10 MΩ | ±1–3 % |
| | 10 – 50 MΩ | ±2–3 % |
| Kondenzátory (LC) | ~1 pF – 100 nF | ±(1 % + 0,5 pF) |
| Kondenzátory (nabíjení RC) | ~10 nF – 10 mF | ±2–5 % |
| | 10 – 100 mF (pulzní metoda, FW) | ±5 %, pomalé (≈ 10–30 s) |
| ESR kondenzátorů (FW) | elektrolyty od ~100 µF, plus na T1 | ±(2 % + 30 mΩ) |
| Vloss (FW) | všechny kondenzátory | jako LCR-T7 |
| Cívky | 0,5 µH – 1 mH | ±2–5 % |
| | 1 – 10 mH | ~±10 % |
| | ≳ 1–2 H (časová konstanta RL, FW) | ~±10 % |
| Diody, červené/žluté/zelené LED | Vf do 2,4 V (0,2–2 mA) | ±1 mV |
| Zenerovy diody, modré/bílé LED | 1 – 18 V při ≈ 5,7 mA | ±0,1–0,2 % |
| Bipolární tranzistory | hFE při I_C 0,1–2,5 mA, U_CE ≤ 2,5 V | ±2–5 % při I_B ≳ 10 µA, při menším proudu báze hůř |
| MOSFET N/P | typ, substrátová dioda, spínání, U_GS(th) do ~18 V | ±5 mV / ±0,2 % |
| IGBT (FW) | U_GE(th) do ~18 V, dioda v pouzdře | ±0,2 % |
| JFET | I_DSS | ±1 % |
| Citlivé tyristory a triaky | spouštění (hradlo ≈ 2,4 mA) + přidržení při ≈ 5,7 mA | dobrý / vadný, typ |
| Baterie | napětí 0,5–15 V | ±0,05–0,1 % (po kalibraci zisku) |
| | vnitřní odpor | ±(2 % + 30 mΩ) |
| | orientační kapacita (test 2–5 s) | ±20–30 % |
| Stejnosměrné napětí na svorkách | do 15 V | ±0,1 % (po kalibraci zisku) |
| | 15–400 V DC, síť | jen hrubě, varování |

**Rychlost (FW):** rychlá identifikace při vysoké rychlosti ADS1220, přesný převod (20 SPS) jen pro zobrazenou hodnotu. Cíl: < 1 s pro R/C/diodu, 1–2 s pro tranzistory.

**Klasifikace do řady E12:**
- Interval hodnoty se počítá s kombinovanou nejistotou σ = √(σ_náh² + σ_sys²), k = 3. Nepoužívá se „nejbližší hodnota“.
- Když se interval překrývá se dvěma hodnotami řady, vypíší se obě s varováním.
- Z jednoho měření nejde zjistit, v jaké toleranční třídě byla součástka vyrobená: rezistor ±10 % může mít přesně jmenovitou hodnotu, stejně jako kus ±1 %. Tester ukáže **odchylku od jmenovité hodnoty** a **nejpřísnější třídu (1 / 2 / 5 / 10 %), které tato odchylka odpovídá**. Například +7,1 % odpovídá jen třídě 10 %, takže rezistor nemůže být (nepoškozený) kus 1 % nebo 5 %.
- Mezi třídami 1 % / 5 % / 10 % lze takto spolehlivě rozhodovat zhruba od 10 Ω do 1 MΩ (jinde je nejistota měření srovnatelná s 1 %).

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
| Běžné/výkonové tyristory a triaky | Potřebují 15–50 mA na hradle i pro přidržení, deska dá ≈ 5,7 mA (anoda) a ≈ 2,4 mA (hradlo). Hradlo omezuje napájení OPA2333 3,3 V a R_B3 1 kΩ. Změna R_B3 na 470 Ω by dala jen ≈ 4 mA a zhoršila by rozlišení proudu báze ≈ 2×, proto se nedělá. |
| ESR kondenzátorů pod ~100 µF, krystaly | Vyžadují AC měření na ~100 kHz nebo vlastní oscilátor. |
| Cívky 10 mH – 1 H | LC oscilátor je pro ně na hraně a časová konstanta RL je na ADS1220 příliš krátká. Jen orientačně. |
| Kmitočtoměr | Vstup komparátoru je na referenčním obvodu 22 µH, který vnější signál zkratuje, a volná GPIO (IO15, IO46) nejsou vyvedená. Chtělo by to další hardware. |
| IR dekodér, generátor signálu | Volná GPIO IO15 a IO46 nejsou vyvedená na konektor, chtělo by to úpravu DPS. |

---

## 4. Co zbývá (roadmapa)

### Hardware
- [x] Vedení spojů na DPS + DRC (podrobnosti v [vyroba.md](vyroba.md) a [historie-navrhu.md](historie-navrhu.md)).
- [x] Montážní otvory (4 × M3), potisk rolí svorek u patice.
- [ ] Krabička (3D tisk): otvor pro vypínač a konektor článku, svorkovnice J3, tlačítka, popis patice na víku, varování „J3 max 250 V, ZIF max 50 V“.
- [ ] Objednání (JLCPCB), osazení ručně pájených dílů, oživení.

### Firmware
- [ ] Ovladače: ADS1220 (SPI), TMUX1108, relé, PCNT, PWM, displej, tlačítka.
- [ ] Bezpečnostní předtest svorek a řízení relé podle [firmware.md](firmware.md).
- [ ] Kalibrace (rozsahy včetně 10 MΩ, LC, proud 24V zdroje) a nulování.
- [ ] Měřicí režimy: R, C, L, dioda, tranzistor, MOSFET, IGBT, tyristor/triak, baterie, napětí.
- [ ] ESR, Vloss, velké kondenzátory a velké cívky.
- [ ] Rychlý režim (identifikace) + přesný převod.
- [ ] Klasifikace E12, odchylka od jmenovité hodnoty a barevné pruhy.
- [ ] Web rozhraní (Wi-Fi zapnuté až po měření).
