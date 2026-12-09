# Srovnání s LCR-T7 a podobnými testery

Stav 6. 12. 2026 (po 9. kole úprav). Sloupec „Náš tester“ = cíle návrhu odvozené z parametrů součástek po kalibraci; deska ještě není vyrobená a firmware není napsaný. **(FW)** = stačí firmware, bez dalšího hardwaru. Údaje konkurence = specifikace prodejců a výrobců; přesnost rodiny T7 = měření testeru LCR-T4 (stejný firmware pro AVR) v časopise Silicon Chip.

| Funkce | Náš tester (návrh) | LCR-T7 / TC1 | GM328A | FNIRSI LCR-P1 | Peak Atlas DCA75 Pro | Náš vs T7 |
|---|---|---|---|---|---|---|
| Rozsah odporu | ~1 Ω – 50 MΩ | 0,01 Ω – 50 MΩ | 0 – 50 MΩ | ~0,01 Ω – 50 MΩ | — | stejný horní konec, horší pod 1 Ω |
| Přesnost odporu | ±0,1–0,2 % (100 Ω–1 MΩ), ±0,3–0,5 % (10–100 Ω), ±1–3 % (1–10 Ω, 1–10 MΩ), ±2–3 % (10–50 MΩ) | neuvedeno; T4 změřeno ±2 % (50 Ω–2 MΩ), +7 % při 10 Ω, −4,4 % při 50 MΩ | jako T7 | neuvedeno | — | **lepší (~10×)** |
| Řada E12 / tolerance / barevné pruhy | ano | ne | ne | ne | ne | **lepší** |
| Rozsah kapacity | ~1 pF – 100 mF (10–100 mF pomalu, ≈ 10–30 s, FW nad 10 mF) | 25 pF – 100 mF | 25 pF – 100 mF | 25 pF – 100 mF | — | lepší u malých, stejný horní konec |
| Přesnost kapacity | ±(1 % + 0,5 pF) do 100 nF; ±2–5 % výše; ±5 % pro 10–100 mF | T4 změřeno ±2 % (25 pF–10 µF) | jako T7 | neuvedeno | — | lepší pod 100 nF, podobná/horší výše |
| ESR / Vloss | ESR u kondenzátorů od ~100 µF ±(2 % + 30 mΩ), Vloss u všech (FW) | ano (ESR od ~90 nF) | ano | ano (ESR) | — | stejné u velkých, horší pod 100 µF |
| Indukčnost | 0,5 µH – 1 mH ±2–5 %, 1–10 mH ~±10 %, od ~1–2 H ~±10 % (FW); 10 mH – 1 H hrubě | 0,01 mH – 20 H; T4: ±6 % od 1 mH, pod tím až ±30 % | 0,01 mH – 20 H | uvedeno | — | lepší u malých, horší 10 mH – 1 H |
| Dioda / LED Vf | do 2,4 V ±1 mV; výš v režimu 24 V | < 4,5 V | jako T7 | ano | ±1 % ±6 mV při 5 mA | přesnější |
| Zenerova dioda | 1–20 V při ≈ 5,7 mA, ±0,1–0,2 % | 0,01–30 V (samostatný vstup, zdroj až 50 V) | napěťový vstup 0–50 V | 0,01–32 V | ≈ 1,8–11 V (5 mA do ~9 V) | přesnější, menší rozsah |
| Bipolární tranzistor | hFE (I_C 0,1–2,5 mA) ±2–5 %, U_BE ±1 mV | hFE, U_BE, automatické vývody | jako T7 | ano | hFE ±3 % ±5 při 5 mA, U_BE ±1 % ±6 mV | podobná/lepší přesnost |
| MOSFET | U_th do 3 V přes T3; do ~20 V přes K/A při 5,7 mA; substrátová dioda | U_th, kapacita hradla, N/P | jako T7 + kapacita hradla | ano | U_GS(th) ±2 % ±10 mV, gfs | lepší pro vysoké U_th |
| JFET / IGBT | JFET I_DSS ±1 %; IGBT U_GE(th) do ~20 V + dioda (FW, typ volí uživatel) | JFET, IGBT | jako T7 | JFET | JFET, IGBT | podobné (bez automatického rozpoznání IGBT) |
| Tyristor / triak | jen citlivé typy (anoda ≈ 5,7 mA, hradlo ≈ 2,4 mA) | proud hradla až 6 mA | jako T7 | I_GT < 6 mA | hradlo 10 mA, zátěž 15 mA | podobné/horší |
| Automatické rozpoznání vývodů | ne (pevné role T1/T2/T3, podle popisu patice) | ano | ano | ano | ano (libovolně otočeno) | **horší** |
| Test baterií | OCV 0,5–15 V ±0,05–0,1 %, R_i pulzem do 500 mA, odhad kapacity za 2–5 s ±20–30 % | napětí 0,1–4,5 V | — | 0,1–4,5 V | — | **mnohem lepší** |
| Vnější napětí | do 15 V ±0,1 %; 15–400 V DC / síť jen rozpoznání (hrubě) | — | 0–50 V | — | — | **lepší** |
| Ochrana proti nabitým kondenzátorům / síti | navrženo na 400 V DC / 230 V AC (PTC + relé + snímání před připojením); J3 250 V, ZIF 50 V | neuvedena (kondenzátory nejdřív vybít) | žádná (prodejce: vybít, jinak se může zničit MCU) | „anti-burn“ automatické vybití | — | **lepší** (neověřeno) |
| Navíc | Wi-Fi / web, USB-C; kmitočtoměr ne (chtěl by hardware) | IR dekodér | IR, kmitočet 1 Hz–1 MHz+, generátor obdélníku/PWM do 2 MHz | NEC IR, export dat | PC software, charakteristiky | horší (bez IR / kmitočtu) |
| Rychlost | cíl < 1 s R/C/dioda, 1–2 s tranzistory s rychlou identifikací (FW) | typicky < 1 s | jako T7 | rychlý | několik s | podobná (cíl), neověřeno |
| Napájení | Li-Po 1S, USB-C, skutečný vypínač | Li-Po, USB; při vybitém článku může zamrznout | 9 V / 6,8–12 V DC | Li-Po 300 mAh, USB-C | AAA / USB | lepší (vypínač) |
| Cena | ≈ 1 500–2 000 Kč za kus (odhad) | 850 Kč (hezkyden) | ~12 USD | ~37 USD | ~190 USD | horší |

## Shrnutí
- **Lepší:** přesné rezistory (+ E12/tolerance), malé C (1–25 pF) a malé L (µH), napětí Zenerových diod a LED při definovaném proudu 5,7 mA, U_th MOSFETů/IGBT do ~20 V, baterie (OCV, R_i, rychlý odhad kapacity) do 15 V, rozpoznání napětí a ochrana do 400 V / sítě, Wi-Fi.
- **Zhruba stejné (po 9. kole):** R do 50 MΩ, C do 100 mF, ESR/Vloss u velkých elektrolytů, IGBT, rychlost. Kromě rezistoru 10 MΩ je to všechno práce firmwaru.
- **Horší:** chybí automatické rozpoznání vývodů, ESR pod ~100 µF, L 10 mH – 1 H jen hrubě, Zener nad 20 V, jen citlivé tyristory/triaky, chybí IR dekodér / kmitočtoměr / generátor, vyšší cena, a zatím nic není ověřené měřením.

## Možná vylepšení a rozhodnutí (6. 12. 2026)

Tvrdé limity současného hardwaru: volná zůstávají jen GPIO IO15 a IO46 (od 11. kola), nejsou ale vyvedená na konektor, a všechny 4 vstupy ADS1220 jsou obsazené. Každý další spínaný nebo měřený signál by potřeboval úpravu DPS, rozšiřovač I/O nebo vypuštění něčeho jiného (např. stavová LED1 uvolní IO3). JLC Economic: 3 USD za každý druh rozšířeného dílu v objednávce; základní a preferované díly jsou bez poplatku.

| Vylepšení | Jak | Cena | Co se obětuje / riziko | Stav |
|---|---|---|---|---|
| R 10–50 MΩ | R30 10 MΩ 1 % (C7250, základní díl) na kanálu S1 multiplexeru + nulování otevřených svorek + kalibrace proti R5 | ~0,01 USD, bez poplatku | — (S6 a S8 zůstávají volné) | **hotovo** (schéma + DPS, 9. kolo) |
| ESR elektrolytů od ~100 µF | nabít, puls přes K_BAT1/Q_LOAD/R_SENSE, skok + sklon na 2000 SPS | 0 | jen plus na T1 / minus na T2; malé kondenzátory bez ESR | popsáno (FW) |
| C 10–100 mF | stejná pulzní metoda (C = I·Δt/ΔU) | 0 | pomalé nabití (≈ 10–30 s), polarita jako výše | popsáno (FW) |
| Vloss | nabít na 2,5 V, multiplexer na otevřený kanál S6/S8, sledovat pokles | 0 | nic | popsáno (FW) |
| L od ~1–2 H | časová konstanta RL přes 1 kΩ na 2000 SPS | 0 | 10 mH – 1 H zůstává hrubě | popsáno (FW) |
| IGBT | U_GE(th) v pozici K/A (G+C na K, E na A) + dioda v pouzdře | 0 | IGBT/MOSFET nejde spolehlivě rozlišit | popsáno (FW) |
| Rychlejší testy | rychlá identifikace při vysoké rychlosti ADS1220, 20 SPS jen pro výslednou hodnotu | 0 | méně číslic v rychlém režimu | popsáno (FW) |
| Buzení hradla tyristoru jako T7 (~6–10 mA) | jediná levná možnost: R_B3 1 kΩ → 470 Ω → ≈ 4 mA (OPA2333 dá max. ~5 mA). Sledovač s NPN nepomůže (ztratí 0,7 V z 3,3 V a neumí odebírat proud pro PNP). 10 mA by chtělo tranzistor spínaný z GPIO → rozšiřovač I/O. | 470 Ω: nejspíš +3 USD (nový díl 0,1 %) | rozlišení proudu báze ≈ 2× horší | **neprovedeno** (odporuje požadavku „bez ztráty přesnosti“) |
| Kmitočtoměr | T1 → TLV3201 → PCNT | — | komparátor je na referenčním obvodu 22 µH (vnější signál zkratuje), OSC_N je střídavě uzemněný, není volný vstup | **nejde** bez nového hardwaru |
| Zener do ~22 V | step-up 24 V → ~26 V (jeden rezistor) | 0 | MT3608 max. 28 V výstup / 30 V SW → menší rezerva; vyšší napětí na součástkách v K/A | neplánováno |
| Zener do 30 V | step-up ≥ 35–40 V, kondenzátory na vyšší napětí, nový dělič | ~3–6 USD poplatky + 10–20 Kč/deska + nový layout | riziko pro hradla MOSFETů v K/A, teplo | ne |
| Výkonové tyristory/triaky (I_H do ~50 mA) | druhé nastavení proudu LM317L + řídicí signál | rozšiřovač nebo bez LED1, ~5–10 Kč, poplatky | LM317L jen pulzně (≈ 1 W při 50 mA z 24 V), složitost | ne |
| ESR 1–100 µF (AC 100 kHz) | rychlý OZ + budicí pin + vstup ADC | rozšiřovač + 1–2 rozšířené díly (3–6 USD) + 10–20 Kč/deska + nový layout u ADS1220 | místo, riziko šumu | ne |
| IR dekodér | IR přijímač na IO0 přes 1 kΩ, paralelně k BTN1 (ruční pájení) | ~5 Kč | IR záblesk při resetu může spustit režim nahrávání | ne (malý přínos) |
| Generátor signálu | potřebuje výstupní pin | rozšiřovač | — | ne |
| Ověření čísel | sestavit a zkalibrovat s rezistory 0,1 %, kondenzátory C0G, známou L, referenční Zenerovou diodou | pár stovek Kč | — | nutné tak jako tak |

Postupy pro firmware a bezpečnostní pravidla: [firmware.md](firmware.md).

## Zdroje
- https://www.hezkyden.cz/shop/tester-elektro-soucastek-lcr-t7/
- https://siliconchip.com.au/Issue/PE/2022/March/Geekcreit+LCR-T4+Mini+Digital+Multi-Tester
- https://www.scribd.com/document/332192879/ttester-eng111k-pdf (manuál K.-H. Kübblera, ESR od 90 nF)
- https://manuals.plus/m/846f809ee5c52311887b4d9517bd1374b0793878d4dc143a6fb11d66b0de51ec (LCR-TC1)
- https://eleshop.eu/gm328a-component-tester.html, https://www.banggood.com/GM328A-Transistor-Tester-Diode-Capacitance-ESR-Voltage-Frequency-Meter-PWM-Square-Waving-Signal-Generator-Soldering-p-2016819.html
- https://www.fnirsi.com/products/lcr-p1, https://www.manomano.co.uk/p/fnirsi-lcr-p1-multifunction-transistor-capacitor-tester-209546430
- https://www.tester.co.uk/atlas-dca-pro-advanced-semiconductor-analyser-and-curve-tracer, https://www.peakelec.co.uk/acatalog/dca75-dca-pro.html
- https://jlcpcb.com/help/article/98-pcb-assembly-faqs (poplatek za rozšířené díly), https://jlcpcb.com/partdetail/C7250 (10 MΩ 0603, základní díl)
- Datasheet MT3608 (Aerosemi): výstup do 28 V, SW max. 30 V
