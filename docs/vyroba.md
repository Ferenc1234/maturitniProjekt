# Výroba a osazení

## Parametry DPS
- 100 × 100 mm, 2 vrstvy, 1,6 mm, součástky **jen na horní straně**.
- Osazení: **JLCPCB Economic PCBA** (jednostranné SMD).
- Kromě patice ZIF je všechno SMD.

## Co osadí JLCPCB a co se pájí ručně

| Součástka | Proč ručně | Kde koupit |
|---|---|---|
| U8 ESP32-S3-WROOM-1-N8 | moduly ESP32 vyžadují dražší Standard PCBA | LCSC, TME, GM |
| PTC_1–3 B59907A0120A062 | JLC je nemá skladem | Farnell |
| J2 ZIF-14 CONNFLY DS1044-140G | vývodová (THT) | TME |
| *volitelně* BAT (JST-PH), SW1 (MSK12C02), J_DISP | ušetří 3 × 3,07 USD za výměnu podavačů | TME, GM |

**ESP32 ručně:** ve středu modulu je zemnicí plocha. Na DPS pod ní dejte prokovy, aby se dala propájet ze spodní strany, nebo použijte horkovzdušnou stanici.

## Odhad ceny (5 DPS, 2 osazené, prosinec 2026, bez dopravy a DPH)

| Položka | USD |
|---|---|
| DPS 5 ks | ≈ 2 |
| Setup + šablona | 9,71 |
| Pájecí body (~2 × 435 × 0,0016) | ≈ 1,4 |
| Výměna podavačů za rozšířené díly (19 × 3,07) | 58,33 |
| Součástky pro 2 desky | ≈ 37 |
| **Celkem** | **≈ 108** (≈ 98 s volitelnými ručními díly) |

K tomu doprava (≈ 10–20 USD), 21 % DPH a ručně pájené díly (2 × ESP32, 6 × PTC, 2 × ZIF).

Před objednáním ověřte sklad u JLC hlavně u těchto dílů: relé C5829646, TLV3201 C133590, cívka C168038.

## Poznámky k návrhu DPS (před vedením spojů)
- **Izolační vzdálenosti:**
  - Sítě TERM_1/2/3 (svorky) držte ≥ 2,5 mm od nízkonapěťových sítí, kde to jde s frézovanou drážkou.
  - Řetězec 5 × 100 kΩ držte daleko od ostatních spojů.
- **Patice:**
  - Piny 1-2 a 6-7 sousedí T1/T2 s mezerou ~0,8 mm, proto vysokonapěťové díly dávejte do pinů 8/10.
  - Zvažte ochranný lak.
  - Kolem J2 nechte volné místo na tělo patice a páčku (≈ 15 × 40 mm).
- **ESP32:** anténa na okraji desky, pod ní žádná měď.
- **Teplo:** měď kolem TP4056 (≈ 0,5 W při nabíjení) a kolem drainu Q_LOAD1 (≈ 1 cm²).
- **Zem:** proud zátěže přes R_SENSE vracejte mimo zem ADS1220/REF5025.
- **Montážní otvory a potisk:**
  - Montážní otvory zatím chybí.
  - Potisk u patice: „T1 = C/D/A/+, T2 = E/S/K/−, T3 = B/G“, „5-6-7: U_GS(th) (G+D | S)“.
- **Článek:** Li-Pol s ochranným obvodem. Zkontrolujte polaritu JST (pin 1 = +).
