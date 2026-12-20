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
| Automatické přepínání rolí svorek (hardwarem) | Každá svorka je za ochranou do 400 V a má pevnou roli; prohazování rolí by chtělo ~9 relé. Místo toho je plánovaná **řízená detekce** (kap. 5.8): firmware součástku pozná a řekne, jak ji v patici posunout nebo otočit. |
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
- [ ] Další typy součástek podle [kapitoly 5](#5-další-součástky--plán-jen-firmware), nejdřív priorita 1.
- [ ] Řízená detekce součástek (kap. 5.8): nejdřív sada LCR-T7 (R, C, L, dioda, BJT, MOSFET), pak postupně typy z kap. 5.
- [ ] Web aplikace ukazuje vzhled součástky, vývody a polohu v patici (kap. 5.10).

---

## 5. Další součástky – plán (jen firmware)

Vzniklo při oživení 18. 12. 2026: stabilizátor **L78L06** (TO-92) vložený jako tranzistor dal v obou otočeních „zesílení“ pod 1 a firmware ho posílal pořád dokola otáčet. Následující součástky jdou změřit **bez změny hardwaru**, jen dalším režimem ve firmwaru. Role svorek se hardwarem nepřepínají (kap. 3). Součástku pozná řízená detekce (kap. 5.8) a řekne, jak ji posunout nebo otočit; typy, které detekce nepozná, vybírá uživatel a režim ukáže nápovědu, jak součástku vložit.

### 5.1 Možnosti a meze hardwaru
- **T1** dostává jen kladné napětí: 2,5 V přes referenční rezistor (1k–10M), zdroj proudu 24V režimu (5,7 mA, max ≈ 20 V) nebo zátěž baterie (AO3400A + 1 Ω).
- **T2** je vždy GND.
- **T3** se budí 0 až ≈ 3,3 V přes 1 kΩ a měří na AIN3. Při rozepnutém K_ISO3 je jen na svém snímání 1 : 168 (bezpečné do 400 V, rozlišení ≈ 0,1 V).
- Nejde: nic nad ≈ 20 V, nic záporného, nic rychlejšího než ADS1220 (≤ 2 kSPS).

### 5.2 Dva postupy, které se opakují
- **Nejdřív změřit, pak připojit T3.** Pokud na vývodu může být napětí (výstup stabilizátoru, senzoru), přečte se nejdřív přes snímací cestu. K_ISO3 se sepne jen při ≤ ~3 V. **V režimu stabilizátorů se K_ISO3 nesmí sepnout nikdy**, až 20 V na CORE_3 by poškodilo AIN3 a výstup OPA2333.
- **Vyvážení na T3 (null-balance).** U_DRV se dolaďuje, dokud U_DRV ≈ U_AIN3, takže přes R_B3 neteče proud. AIN3 pak přesně přečte zdroj do ~3,2 V bez zatížení (jezdec potenciometru, výstup LM35, výstup LM317L).

### 5.3 Bezpečnostní pravidlo 24V režimu
Zdroj 5,7 mA chrání jen součástky, které odeberou ≥ 5,7 mA dřív, než dojdou na své maximální napětí (LED, Zenerky, 78Lxx). Co bere méně (většina IO, reference, senzory), dostane ≈ 20 V. Každý režim proto musí v UI říct, pro jaké součástky je, a firmware **nikdy nepoužije 24V režim pro „neznámou třívývodovou součástku“**. TLV431 (max 6 V) jen na 2,5V jádru.

### 5.4 Priorita 1 – nízké riziko, velký užitek
| Součástka | Zapojení / postup | Výsledek |
|---|---|---|
| **Stabilizátory 78Lxx** (05–15) | IN → T1 (24V režim), GND → T2, OUT → T3 jen snímání. Sekvence: předtest, K_ISO2, K_ISO1, K2, step-up, 50–100 ms, AIN2 = U_IN, průměr ADC_3 = U_OUT. Vypnutí jako u Zenerky: step-up vyp., počkat na pokles AIN2, K_ISO1, až pak K2. | U_OUT ±0,15 V proti normované řadě (3,3/5/6/8/9/10/12/15 V ±5 %). U_IN ≈ U_OUT nebo níž = odběr > 5,7 mA (vadný / otočený). U_OUT ≈ 0 = vadný nebo 79Lxx. 78L18 na hraně, 78L24 nejde. Kalibrace ADC_3 proti AIN2 zpřesní. |
| **LM317L** | IN → T1 (24V), ADJ → T2, OUT → T3: nejdřív snímání, při ≤ 2 V sepnout K_ISO3, U_DRV = 0 V (zátěž 1,25 mA) | U_ref ≈ 1,25 V přesně z AIN3 |
| **TL431** | K → T1 (24V režim), A → T2, REF → T3, rozmítat T3 2,3–2,7 V | Katoda spadne z ~20 V na ~2 V, když REF přejde U_ref → U_ref ±2 mV (ADS1220) |
| **Paralelní reference** (LM4040, LM385, LM336) | Jako Zenerka: 24V režim, nebo 2,5V jádro pro typy ≤ 2 V | Napětí reference; u nízkých velmi přesně ratiometricky na AIN0 |
| **LM335** | 24V režim (5,7 mA, max 15 mA), AIN2 | 10 mV/K, 2,98 V = 25 °C; porovnat s vnitřním teploměrem ADS1220 |
| **LED včetně modrých/bílých** | 24V režim, krátký puls (závěrný průraz při 5,7 mA může některé LED poškodit) | Vf → odhad barvy (IR / červená / zelená / modrá-bílá) |
| **LED s vestavěným rezistorem** (5 V / 12 V) | Vf při dvou proudech (2,5V jádro a 24V režim) | Ze sklonu sériový odpor; jinak by vypadala jako Zenerka |
| **Blikající / RGB LED se dvěma vývody** | 24V režim, sledovat AIN2 ~2 s | Periodické kolísání Vf → „LED s obvodem uvnitř“ + kmitočet blikání |
| **Dvojité diody** (BAT54S/A/C, BAV99, BAV70, BAW56, Schottky se společnou katodou) | T1→T2 přes jádro, T3→T2 přes buzení, T3↔T1 | Zapojení a Vf obou diod na 1–2 vložení |
| **Potenciometry, trimry** | Dráha T1–T2 přes jádro, jezdec T3 vyvážením | Celkový odpor, poloha jezdce v %, graf „škrábání“ při otáčení ve web UI |
| **Termistory NTC / PTC** | Rozsah odporu | R, typ podle znaménka změny při zahřátí prsty; R25 odhadem z teploty ADS1220 |
| **Senzory světla** (fotorezistor, fotodioda, dvouvývodový fototranzistor) | Odpor / svod přes jádro | Poměr tma / světlo („zakryj a odkryj“) |
| **Solární články a malé panely** | Režim baterie: + → T1, − → T2 | Napětí naprázdno a zkratový proud (K_BAT1 + Q_LOAD sepnutý, 1 Ω → AIN1) |
| **Superkondenzátory** | Nabíjení z 2,5 V přes 1 kΩ (REF5025 omezí na 2,5 V, bezpečné pro 2,7 V i 5,5 V) | C z počátečního sklonu za 10–30 s, do ~10 F, orientačně svod. Vyřešit vybití, jinak předtest (> 0,2 V) blokuje další měření. |
| **Elektretový mikrofon** | Drain → T1 přes 1k/10k z 2,5 V, source → T2 | Pracovní bod vnitřního JFETu = funkční; detekce tlesknutí na AIN0 při 1–2 kSPS |
| **UJT** (2N2646) | B2 → T1 přes 1 kΩ (≈ 2,2 V), B1 → T2, E → T3 rozmítat | R_BB, bod zapálení → η (U_P ≈ 2 V je v rozsahu T3) |
| **Reproduktory, cívky relé, magnetické bzučáky, malé stejnosměrné motorky** | R + L (LC oscilátor). U motorku navíc pomalé protáčení rukou při měření R (kolísání odporu = lamely komutátoru) a napětí při protočení **jen přes snímání** (K_ISO rozepnuté), protože motorek může dát víc než 3 V | Např. „8 Ω, 0,3 mH“, ±0,2 Ω (odpor kontaktů ZIF); u motorku počet lamel a „generuje napětí“ |
| **Piezo měniče / bzučáky** | Rozsah C | Desítky nF a rozpojeno pro DC → piezo |
| **Pojistky, tepelné pojistky, jazýčková a náklonová čidla** | Průchodnost | Rozpojeno / sepnuto, orientačně desítky mΩ |
| **Materiál diody: křemík / Schottky / germanium** | 2,5V jádro, U_F při 4 proudech (1k / 10k / 100k / 1M → ≈ 2 mA až 2 µA) + závěrný svod při 2,5 V. Postup v kap. 5.9 | n, I_S, R_S a svod → „křemík“, „Schottky“ (malý / výkonový), „pravděpodobně germanium“, při nejasnosti „Schottky nebo germanium“ |
| **Odporové teploměry Pt100 / Pt1000 / Ni1000** | Rozsah odporu; Pt100 na rozsahu 1 kΩ, Pt1000 a Ni1000 na 10 kΩ (malý proud, vlastní ohřev < 0,1 K) | Typ podle R při teplotě ADS1220 a kladného TK (Pt ≈ +0,385 %/K, Ni ≈ +0,618 %/K) → teplota čidla, odhad ±0,5 K (ověřit) |
| **Typ dielektrika kondenzátoru** (od ~100 nF) | Dielektrická absorpce: nabít na 2,5 V přes 1 kΩ, držet ~10 s, vybít ~1 s přes K_BAT1 + Q_LOAD (1 Ω; K_ISO1 předtím rozepnout), K_BAT1 rozepnout, K_ISO1 sepnout, multiplexer na S6/S8 a sledovat zotavené napětí na AIN0 ~10 s. Elektrolyty jen + na T1 | Zotavené napětí v % z 2,5 V → skupina: fólie / C0G (≲ 0,1 %), PET fólie (≈ 0,2–0,5 %), keramika X7R/X5R (≈ 1–3 %), tantal (≈ 1–5 %), hliníkový elektrolyt (≈ 5–15 %). Prahy jsou z literatury, ladit. Svod vstupu ADC a multiplexeru odečíst měřením naprázdno (proto až od ~100 nF) |
| **Usměrňovací můstky** (4 vývody, hroty J3) | Firmware vede hroty krok za krokem, 3 polohy: (1) + → T1, − → T2, ~a → T3: oba závěrné směry a horní dioda ~a (T3 → T1); (2) − → T1, ~a → T2, ~b → T3: obě dolní diody (T1 → T2, T1 → T3); (3) jako (1) s ~b na T3 | U_F všech 4 diod, zkrat / přerušení, Schottky / křemík |

### 5.5 Úpravy stávajícího režimu tranzistorů
Třívývodové součástky, které do režimu tranzistorů běžně přijdou a dávají matoucí výsledky:
- **„Zesílení“ < 1 v obou otočeních** → zobrazit „není to tranzistor (nebo špatné vývody / vadný kus)“, nabídnout režim stabilizátoru a znovu neposílat k otočení. Firmware si pamatuje výsledek předchozího vložení.
- **hFE < 1** ukazovat skutečným poměrem (např. 0,37 nebo „< 1“), ne „hFE 0“. Výpis po otočení má obsahovat i vypočtené hodnoty.
- **Nápověda „Darlington“** jen když je Vbe > 1 V **a zároveň** vysoké zesílení.
- **Digitální tranzistory** (DTC114, BCR…): s rezistorem B–E teče I_B lineárně od 0 V, sklon pod 0,4 V dá R2; sériový R1 zvedne zdánlivé Vbe → „digitální tranzistor, R1 ≈ 10k“.
- **Darlingtony s vnitřními rezistory** (TIP120…): rezistor B–E bere proud báze, hFE při malém Ic vychází moc nízké → stejná kontrola sklonu a hFE vždy uvádět s Ic.
- **Výkonové BJT s diodou C–E** (BU508DF…): po otočení vedou C–E.
- **MOSFETy se Zenerovou ochranou G–S**: hradlo odebírá proud nad ~10 V nebo v opačném směru, nejde o rozpojené hradlo.
- **Svod (Iceo)** spočítat z měření „T1 alone“ a odečíst od Ic (u germaniových tranzistorů je znát). U PNP to nestačí: báze je v klidu přes snímání (~274 kΩ) na zemi, takže tranzistor mírně otevře. Proto měřit I_CEO s nulovým proudem báze vyvážením na T3 (kap. 5.2), u NPN i PNP stejně.
- **Germaniové tranzistory** (AC/OC/GC…, většinou PNP): U_BE ≈ 0,15–0,35 V při I_B ≈ 10 µA a velký I_CEO (µA až mA, roste s teplotou) → označit „Ge“. hFE vždy po odečtu I_CEO a s uvedeným I_C. Volitelně tvar přechodu B–E při několika proudech báze (U_DRV přes 1 kΩ, 2 µA–2 mA) stejně jako u diod v kap. 5.9.
- **Fototranzistory se třemi vývody**: běžný režim tranzistoru + poměr I_C tma / světlo při rozpojené bázi (vyvážení na T3).

### 5.6 Priorita 2 – jde jen omezeně nebo s rizikem
- **JFET, MOSFET s ochuzeným kanálem** (BSS139, DN2540): T3 neumí záporné napětí, takže U_GS(off) nejde. Jen identifikace (vede při U_G = 0, přechod hradlo–kanál jako dioda), odpor kanálu, malý Idss.
- **Diody s konstantním proudem (CRD)**: jen malé (≤ ~0,5 mA) přes 2,5V jádro. V 24V režimu nejde proud změřit, když je zdroj v saturaci.
- **Hallovy spínače** jen 24V typy (A3144, US5881): VCC → T1 (24V), GND → T2, otevřený kolektor → T3 s pull-upem z buzení (3,3 V / 1 kΩ), přepíná magnetem. 5V typ (SS49E…) by 20 V zničilo, typ musí zvolit uživatel.
- **LM35**: napájení 24V režim (4–30 V v pořádku), výstup vyvážením na T3, 10 mV/°C.
- **Rotační enkodéry**: A → T1, B → T3, společný → T2, střídavě přes ADS1220. Pomalé otáčení, počet kroků a směr ano, zákmity kontaktů ne.
- **Optočleny s tranzistorovým výstupem** (PC817, 4N25/4N35, darlington 4N32): 4 vývody, do patice ZIF nepasují (katoda a emitor musí být obě na T2), zapojit hroty J3 a propojkou. Anoda LED → T3, katoda + emitor → T2, kolektor → T1. I_F = (U_DRV − U_AIN3) / 1 kΩ do ≈ 2 mA, I_C přes referenční rezistor zvolený tak, aby U_CE zůstalo ≳ 1 V. Výsledek: U_F LED, CTR = I_C / I_F při daném I_F (katalog udává CTR často při 5–10 mA, při menším proudu vychází nižší), svod C–E při I_F = 0.
- **Termočlánky (K, J, T) a Peltierovy články**: + → T1, − → T2, K_ISO1 (napětí je ≪ 0,2 V), multiplexer na S6/S8, AIN0 bez PGA (zisk ≤ 4). Studený konec = vnitřní teploměr ADS1220, offset kontaktů a relé se odečte zkratem svorek. Typ volí uživatel. Odhad ±2–3 K. Jen kladné napětí, tedy měřený konec teplejší než deska (jinak „otoč polaritu“). U Peltierova článku R (1–10 Ω, ±1–3 %) + napětí při zahřátí jedné strany rukou → „Peltierův článek“.
- **Síťové a malé transformátory**: R každého vinutí (T1–T2 a T3–T2; vyšší odpor ≈ víc závitů), indukčnost vinutí metodou RL (kap. 1.3). Převod: vinutí s **vyšším** odporem na T1–T2, skok 2,5 V přes 1 kΩ, druhé vinutí mezi T3 a T2 (jeden konec obou vinutí na T2), K_ISO3 sepnuté, U_DRV = 0 V. Převod = poměr obou exponenciál (AIN0 a AIN3 střídavě při 2 kSPS, proložit), opravit o zatížení 1 kΩ změřeným odporem vinutí. Firmware **odmítne** opačné zapojení (nižší odpor na T1): převod nahoru by na T3 dal desítky voltů. Na konci proud z vinutí odvést přes S7 (pravidlo pro velké L v firmware.md), až pak rozepnout. Jde jen u vinutí s τ = L / (1 kΩ + R) ≳ 2 ms, tedy hlavně síťové transformátory.
- **Varikapy**: kapacita jen u velkých (AM ladicí, ≳ 100 pF) jako C(U) v rozsahu 0–2,5 V z průběhu nabíjení přes 10 MΩ (C = I / (dU/dt), I = (U_t − U) / R). Kapacita desky se odečte naprázdno. Menší varikapy (VKV, desítky pF) jsou pro 2 kSPS moc rychlé. Ověřit na prototypu.
- **LED displeje (sedmisegmentovky, sloupcové)**: hroty J3, společný vývod na T2 (společná katoda) nebo T1 (společná anoda, segment pak na T2), druhým hrotem se dotýkat segmentů. Firmware stále měří a hlásí U_F, segment se slabě rozsvítí (≈ 0,5–1 mA). Typ zapojení pozná podle směru, ve kterém segmenty vedou. Červené/zelené segmenty na 2,5V jádru, modré/bílé jen v 24V režimu.

### 5.7 Nejde
- **Potřebují víc než 20 V:** DIAC (≈ 32 V), SIDAC, doutnavky, bleskojistky (GDT), varistory. Jen kontrola „není zkrat“.
- **Potřebují záporné napětí:** stabilizátory 79Lxx, zaškrcení JFETu.
- **Potřebují rychlé nebo taktované signály:** DS18B20 (časování 1-Wire), IR přijímače, krystaly a keramické rezonátory (kmitočet neověří, jen „není zkrat, pár pF“).
- **Nízkonapěťové obvody** (TMP36, hlídače napětí, LDO typu MCP1700, TLV431 ve 24V režimu): podle pravidla v kap. 5.3.
- **Potřebují víc proudu:** kontakty relé (cívka chce desítky mA, zdroj dá 5,7 mA; měří se jen cívka), optotriaky MOC30xx (I_FT 5–15 mA, T3 dá ≈ 2 mA), plynové senzory MQ (topení ≈ 150 mA).
- **Potřebují víc než 3 svorky najednou nebo diferenciální výstup:** tenzometrické můstky a váhové články, lineární Hallovy senzory a obecně integrované obvody s víc vývody (jen dílčí části po dvou až třech vývodech, např. LED v optočlenu).

### 5.8 Řízená automatická detekce součástek
Cíl: uživatel vloží součástku libovolně, tester řekne, co to je, a případně jak ji přesunout, aby šla změřit. **Bez změny hardwaru**, ale je to největší část firmwaru.

**Proč to jde: posun + otočení dá všech 6 pořadí vývodů.** Horní řada ZIF je `1 2 3 1 2 3 2`. Třívývodová součástka v dírách 1-2-3 sedí na T1-T2-T3, posunutá o díru doprava na T2-T3-T1, o dvě díry na T3-T1-T2. Otočení obrátí pořadí. Pokyny jsou proto jen „posuň o jednu díru doprava/doleva“ nebo „otoč ji“. Dvouvývodové součástky (K–A v dolní řadě) potřebují jen „otoč ji“.

**Postup firmwaru**
1. **Sonda v aktuální poloze**, jen bezpečnými signály: T1→T2 (jádro), T3→T2 (buzení), T1→T3 (T3 na 0 V), T3→T1 (T3 na 3,3 V), zda T3 řídí proud T1–T2 (tranzistorový jev), C a L na T1–T2 a snímací cesty (napětí na svorkách).
2. **Porovnání s tabulkou podpisů**: každý typ součástky ve všech 6 pořadích vývodů.
3. **Výsledek:**
   - jediná shoda → typ + „měřím“ nebo „posuň o jednu díru doprava“ / „otoč ji“;
   - víc shod → vyžádat jeden přesun, který kandidáty nejlépe rozdělí (rozhodovací strom), obvykle nanejvýš 1–2 přesuny;
   - žádná shoda → „neznámá / vadná součástka nebo IO, vyber typ“.

T2 nikdy nemůže být kladná, takže jedna poloha neotestuje všechny směry přechodů. To řeší tabulka a volba dalšího přesunu.

**Bezpečnostní žebříček**
| Úroveň | Co | Kdy |
|---|---|---|
| 0 | Jen snímací cesty | Vždy první. Napětí na svorkách → baterie, článek, nabitý kondenzátor → příslušný režim |
| 1 | Jádro 2,5 V přes ≥ 1 kΩ (≤ 2,5 mA), T3 ≤ 3,3 V přes 1 kΩ | Automaticky, prakticky neškodné pro cokoli |
| 2 | 24V režim (5,7 mA, až ~20 V) | **Jen dvouvývodové součástky**, jen když úroveň 1 řekne „nevede, není kondenzátor“. Krátký puls, nejlépe po potvrzení („může to být LED/Zenerka nad 2,5 V, testovat 20 V?“) |
| — | 24V režim na neznámé třívývodové součástce | **Nikdy automaticky.** Jen po výběru typu uživatelem (78Lxx, TL431 ve 24V režimu, Hallův spínač) |

**Co detekce pozná**
| | Součástky |
|---|---|
| **Plně automaticky, s pokyny k přesunu** | Rezistory, kondenzátory (i elektrolyty a superkondenzátory podle hodnoty), cívky, diody, Schottky / křemík / germanium (podle U_F, sklonu a svodu, kap. 5.9), germaniové tranzistory (nízké U_BE + svod), dvojité diody (BAT54S/A/C, BAV99, … včetně zapojení), NPN/PNP (C/E podle přímého a inverzního zesílení), Darlingtony, digitální tranzistory, BJT s diodou C–E, MOSFETy N/P (dioda v pouzdře + hradlo), JFET vs. MOSFET s ochuzeným kanálem (dioda hradla ano/ne), citlivé tyristory, UJT, TL431 (rozmítání REF na 2,5 V), potenciometry (dráha + jezdec), solární články a baterie (napětí na svorkách) |
| **Automaticky po jednom potvrzení** (úroveň 2) | LED včetně modrých/bílých + odhad barvy, LED s rezistorem, blikající LED, Zenerky/TVS, paralelní reference (LM4040, LM385), LM335 |
| **Pozná skupinu, detail chce podnět nebo odhad** | „Rezistor“ může být NTC/PTC/fotorezistor („zahřej / zakryj pro ověření“); ≈ 100 / 1000 Ω s kladným TK může být Pt100 / Pt1000. „Kondenzátor“ od ~100 nF: typ dielektrika po potvrzení (test ≈ 30 s). „Cívka + R“ může být reproduktor nebo cívka relé (odhad z R/L). „Kondenzátor“ může být piezo nebo krystal (odhad). Triak vs. tyristor (jedno otočení). Elektretový mikrofon vs. CRD (oba omezují proud; odhad podle velikosti proudu) |
| **Typ volí uživatel** | 78Lxx a LM317L, Hallovy spínače, LM35: při bezpečném napětí vypadají jen jako „třívývodový IO“, firmware řekne „pravděpodobně stabilizátor nebo senzor, vyber typ“, na 20 V ale naslepo nejde. MOSFET vs. IGBT zůstává na uživateli (kap. 1.5) |
| **Nepozná** | Vše z kap. 5.7: nanejvýš „rozpojeno / není zkrat“. Drain a source JFETu jsou souměrné a nejdou rozlišit (v praxi nevadí) |

**Postup vývoje:** bezpečná sonda → tabulka podpisů a výběr přesunu nejdřív pro sadu LCR-T7 (R, C, L, dioda, BJT, MOSFET) → s každým novým měřicím režimem z kap. 5 přibude řádek tabulky. Prahy a svody se ladí na skutečných součástkách (liší se podle výrobce i kusu).

### 5.9 Materiál diody: křemík / Schottky / germanium
Samotné U_F nestačí: Schottky i germanium mají při 1 mA 0,15–0,45 V. Liší se tvarem charakteristiky a svodem. Postup platí pro diody s U_F ≤ 2,4 V (2,5V jádro), stejně i pro přechod B–E tranzistoru.

**Měření** (anoda → T1, katoda → T2; opačné vložení najde řízená detekce, kap. 5.8)
1. **U_F při 4 proudech** přes referenční rezistory, I = (U_t − U_AIN0) / R_ref, ratiometricky:

   | Rezistor | Proud při U_F ≈ 0,3 V | Proud při U_F ≈ 0,6 V |
   |---|---|---|
   | 1 kΩ | ≈ 2,2 mA | ≈ 1,9 mA |
   | 10 kΩ | ≈ 0,22 mA | ≈ 0,19 mA |
   | 100 kΩ | ≈ 22 µA | ≈ 19 µA |
   | 1 MΩ | ≈ 2,2 µA | ≈ 1,9 µA |

   R_on multiplexeru (jednotky Ω) přičíst k 1 kΩ. Odpor kontaktů se odečte nulováním a ovlivní jen bod 2 mA (≈ 1 mV na 0,5 Ω).
2. **Proložení** U_F = n · U_T · ln(I / I_S) + I · R_S metodou nejmenších čtverců (3 neznámé, 4 body). U_T = kT/q z vnitřního teploměru ADS1220.
3. **Závěrný svod**: katoda → T1, anoda → T2, 2,5 V přes 1 MΩ (svod od ~0,1 µA) nebo 10 MΩ (od ~10 nA). Svod desky se odečte měřením naprázdno.
4. **Kontrola teploty**: U_F germania se mění o ≈ −2 mV/K a prsty součástku ohřejí. Všechny body změřit rychle za sebou a první bod zopakovat na konci. Posun > ~3 mV → měření opakovat s hláškou „nedrž součástku v prstech“.

**Orientační podpisy** (z katalogových a typických hodnot, prahy doladit na skutečných kusech):

| Typ | U_F při ~1 mA | Sklon na dekádu proudu (n) | R_S | Svod při 2,5 V |
|---|---|---|---|---|
| Křemík (1N4148, 1N400x) | 0,55–0,75 V | ≈ 100–120 mV (n ≈ 1,7–2) | jednotky Ω | ≲ 10 nA |
| Schottky malý (BAT54, BAT85) | 0,25–0,40 V | ≈ 60–65 mV (n ≈ 1,0–1,1) | jednotky Ω | ≈ 0,01–1 µA |
| Schottky výkonový (1N5817, SS14) | 0,15–0,30 V | ≈ 60–70 mV | < 1 Ω | jednotky až desítky µA |
| Germanium hrotové (OA90/91, 1N34A, GA20x) | 0,15–0,35 V | strmější, n ≳ 1,5 | desítky až stovky Ω (charakteristika se při 2 mA ohne) | jednotky až desítky µA |
| Germanium plošné / zlacené | 0,15–0,35 V | n ≈ 1,1–1,5 | nízký | jednotky µA |

**Rozhodnutí**
- U_F(1 mA) > 0,5 V → křemík.
- Jinak n ≤ ~1,15 a malý R_S → Schottky; navíc svod > ~5 µA a R_S < 1 Ω → výkonový Schottky.
- n ≳ 1,3 nebo R_S ≳ 20 Ω → „pravděpodobně germanium“ (hrotové).
- Mezi tím → „Schottky nebo germanium“. Ohřátí prsty nerozhodne, svod Schottky i germania roste s teplotou podobně.
- Na displeji / ve web UI vždy ukázat i n, I_S, R_S a svod, aby si uživatel mohl udělat vlastní úsudek.

**Tranzistory**: stejný postup na přechodu B–E přes T3 (proud báze nastavený U_DRV přes 1 kΩ, 2 µA–2 mA). U germaniových tranzistorů rozhodne už nízké U_BE spolu s velkým I_CEO (kap. 5.5).

### 5.10 Web aplikace: jak součástka vypadá
Cíl: ve web aplikaci (Web Serial přes USB i stránka z vlastní Wi-Fi testeru) je u výsledku **obrázek součástky**, ne jen text, aby uživatel hned viděl, co drží v ruce a který vývod je který.

**Co se zobrazí**
- **Typické pouzdro** pro rozpoznaný typ s popsanými vývody: TO-92, TO-220, SOT-23, axiální rezistor/dioda, radiální elektrolyt, keramický kondenzátor, LED 5 mm / 3 mm, cívka, potenciometr… Pouzdro se změřit nedá. Ukáže se nejběžnější a uživatel může přepnout na jiné (např. TO-92 ↔ SOT-23 ↔ TO-220), vývody se překreslí.
- **Popisy vývodů podle měření**: E B C, G D S, A K, IN GND OUT, K A REF… Přiřazení k číslům děr patice 1 / 2 / 3 / K / A podle toho, kde detekce součástku našla.
- **Patice ZIF shora** (rozložení `1 2 3 1 2 3 2` / `K K A 1 2 3 3`) se součástkou ve správné poloze. Když je potřeba přesun, šipka nebo krátká animace „posuň o jednu díru doprava“ / „otoč“ (kap. 5.8).
- **Schematická značka** s hodnotami (hFE, U_BE, Vf, U_GS(th), …) přímo u vývodů.
- **Vzhled podle hodnoty**: barevné pruhy rezistoru (E12, 4 i 5 pruhů), kód kondenzátoru (např. „104“ = 100 nF), barva LED podle Vf, polarita elektrolytu (pruh u minusu).
- **Nejistá rozlišení** (kap. 5.8, „pozná skupinu“) ukázat jako dvě nebo tři varianty vedle sebe, např. rezistor / termistor / fotorezistor s pokynem „zahřej / zakryj pro ověření“.

**Provedení**
- Obrázky jsou **SVG generované v JavaScriptu** ze šablon pouzder, žádné bitmapy. Šablony + skript ≈ desítky kB v LittleFS (místa je dost, kap. 6 ve firmware.md).
- Firmware posílá jen data, např. JSON `{"typ":"npn","vyvody":{"1":"C","2":"E","3":"B"},"presun":"posun_vpravo","hodnoty":{...}}`. Kreslí prohlížeč, ESP32 nemá s grafikou žádnou práci (512 kB RAM).
- **Vše offline**: tester ve vlastní Wi-Fi nemá internet, takže žádné CDN, fonty ani knihovny zvenku. Vše je v souborech na testeru (a ve stránce pro Web Serial).
- Stejné šablony může později použít i displej, ve zjednodušené podobě (bez animací, 1 fps stačí).
