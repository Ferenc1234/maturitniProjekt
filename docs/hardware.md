# Popis zapojení (hardware)

Schéma je v **EasyEDA Standard**, projekt `maturitni_projekt`. Listy jsou propojené globálními návěštími sítí (net labels).

| List | Obsah |
|---|---|
| 1 Napájení | USB-C, nabíječka TP4056, článek Li-Pol (JST), vypínač, LDO AP2112K, step-up MT3608 (24 V), měření VBAT/VBUS, tlačítka |
| 2 MCU ESP32 | ESP32-S3-WROOM-1-N8, RC na EN, blokování, konektor displeje, stavová LED |
| 3 Analog | REF5025, ADS1220, TMUX1108 + referenční rezistory (1k–10M), buffer OPA2333 (A), buzení báze/hradla (B) |
| 4 Přepínač 2V5/24V | relé K2 + budič, zdroj proudu LM317L (≈ 5,7 mA), dělič 100k/10k |
| 5 LC oscilátor | komparátor TLV3201, rezonanční obvod 22 µH + 1 nF, kalibrační 1 nF |
| 6 Svorka T1 | patice ZIF J2, ochrana a snímání T1, relé K_ISO1 a K_BAT1, zátěž baterie |
| 7 Svorky T2, T3 | ochrana a snímání T2/T3, relé K_ISO2 a K_ISO3 |

DPS: 100 × 100 mm, 2 vrstvy, součástky jen na horní straně. Kromě patice ZIF a šroubovací svorkovnice je všechno SMD. Rozložení desky je popsané na konci tohoto souboru.

---

## Napájení

- **USB-C** (16pin): CC1/CC2 přes 5,1 kΩ na GND, takže dodá 5 V z jakékoli nabíječky.
- **TP4056:** nabíjecí proud 1200 V / R12 = 1200 / 3 kΩ ≈ **400 mA**, pro článek 400–500 mAh. Vstup teploty je uzemněný.
- **Li-Pol 1S** na konektoru JST-PH: pin 1 = +, pin 2 = −. Použijte článek s ochranným obvodem.
- **SW1** (posuvný přepínač) spíná EN pinu LDO **AP2112K-3.3** (600 mA). V poloze vypnuto drží EN na zemi pull-down R27 100 kΩ. Nabíjení funguje i ve vypnutém stavu.
- **MT3608** z VBAT: výstup 0,6 V × (1 + 39k/1k) = **24,0 V**. Zapíná se pinem IO37 (pull-down R16).
- **Cívky relé** a jejich ochranné diody jsou napájené z **VBAT** (ne z 3,3 V), aby nezatěžovaly analogovou větev.
- **VBAT_SENSE:** dělič 100k/100k + 100 nF → IO6.
- **VBUS_DET:** dělič 100k/100k → IO8 (čte se analogově; ≈ 2,5 V = USB připojeno).

## MCU – mapa GPIO

| GPIO | Signál | Poznámka |
|---|---|---|
| IO0 | BOOT / BTN1 | tlačítko SW2 u svorek; s RESET = režim nahrávání, jinak uživatelské tlačítko (aktivní v L) |
| EN | ESP_EN | 10 kΩ + 1 µF, tlačítko RESET SW3 |
| IO1 / IO2 / IO9 | ADC_1 / ADC_2 / ADC_3 | napětí na svorkách T1/T2/T3 (1 : 168), ADC1 |
| IO3 | DISP_DC | |
| IO4 | FREQ_IN | výstup LC oscilátoru → PCNT |
| IO5 | MUX_EN | povolení TMUX1108 |
| IO6 | VBAT_SENSE | ADC |
| IO7 | BASE_DRV | ADC, kontrola buzení báze |
| IO8 | VBUS_DET | ADC |
| IO10 | ADC_CS | CS ADS1220, pull-up 10 kΩ |
| IO11 / IO12 / IO13 | SPI_MOSI / SPI_SCLK / SPI_MISO | ADS1220 |
| IO14 | ADC_DRDY | |
| IO15 / IO16 / IO17 | MUX_A / B / C | adresa TMUX1108 (A0 / A1 / A2) |
| IO18 | EN_RELAY | relé K2 |
| IO19 / IO20 | USB D− / D+ | nativní USB |
| IO21 | DISP_SCK | |
| IO35 | PWM_B | buzení báze/hradla |
| IO36 | PWM_1 | hradlo zátěže baterie |
| IO37 | EN_BOOST | zapnutí 24 V |
| IO38 | CCAL_EN | kalibrační kondenzátor LC |
| IO39 | KBAT_1 | relé K_BAT1 |
| IO40 / IO41 / IO42 | KISO_3 / KISO_2 / KISO_1 | oddělovací relé svorek |
| IO43 / IO44 | DISP_BL / DISP_RST | piny UART0, proto konzole přes USB-CDC |
| IO45 | LED_STAT | stavová LED |
| IO46 | BTN2 | tlačítko SW4 u svorek, pull-down 100 kΩ, aktivní v H. Strapping pin: při resetu nedržet spolu s BOOT. |
| IO47 / IO48 | DISP_MOSI / DISP_CS | |

Volné GPIO už nezbývá. Všechny výstupy pro relé a spínače mají pull-down, takže po zapnutí je vše rozepnuté.

## Analogové jádro

**ADS1220** (reference REFP0 = 2,5 V z REF5025, REFN0 = GND, hodiny CLK = GND → interní oscilátor):

| Vstup | Síť | Co měří |
|---|---|---|
| AIN0 | MEASURE_HIGH (přes 330 Ω) | napětí na měřené součástce (R, diody, kolektor/drain) |
| AIN1 | ISENSE_1 | proud zátěže baterie (1 Ω → 1 mV/mA) |
| AIN2 | MEASURE_24V | 24V větev přes dělič 100k/10k (Zener, baterie > 2,4 V) |
| AIN3 | CORE_3 | napětí báze/hradla na T3 |

**TMUX1108** (výstup D = MEASURE_HIGH, napájení 3,3 V, adresa A2 A1 A0 = MUX_C MUX_B MUX_A):

| A2 A1 A0 | Kanál | Pin | Připojí |
|---|---|---|---|
| 000 | S1 | 4 | R30 **10 MΩ 1 %** z `TEST_2V5` (síť REF_10M) |
| 001 | S2 | 5 | R2 1 kΩ 0,1 % |
| 010 | S3 | 6 | R3 10 kΩ 0,1 % |
| 011 | S4 | 7 | R4 100 kΩ 0,1 % |
| 100 | S5 | 12 | R5 1 MΩ 0,1 % |
| 101 | S6 | 11 | nezapojeno (otevřený kanál) |
| 110 | S7 | 10 | LC_NODE (L/C oscilátor) |
| 111 | S8 | 9 | nezapojeno (otevřený kanál) |

Adresa 000 už není „nic“. Klidový stav je MUX_EN = 0, otevřený kanál je S6 nebo S8.

**Měření odporu:**
- `TEST_2V5` (buffer reference) → R_ref → MEASURE_HIGH → svorka T1 → součástka → T2 → GND.
- U = U_t · R_x / (R_ref + R_x), takže R_x = R_ref · U / (U_t − U), vše vůči stejné referenci (U_t = TEST_2V5 ≈ 2,5 V).
- R_on multiplexeru je nad měřicím bodem, takže patří do R_ref (kalibruje se jako R_ref,ef = R_ref + R_on). Kontakty relé a patice jsou pod měřicím bodem, v sérii s R_x, a odečítají se nulováním se zkratem.
- Na rozsahu 10 MΩ se navíc odečítá svod naměřený s otevřenými svorkami (viz [firmware.md](firmware.md)).

**Buzení báze/hradla:**
- IO35 PWM → 10 kΩ / 1 µF → OPA2333 (B) sledovač (`BASE_DRV`, zpětně i na IO7) → R_B3 1 kΩ 0,1 % → CORE_3 → relé K_ISO3 → T3.
- NPN: I_B = (U_DRV − U_AIN3) / 1 kΩ (proud do báze). PNP: I_B = (U_AIN3 − U_DRV) / 1 kΩ (proud z báze) a přes R_ref teče proud emitoru, takže I_C = I_E − I_B. U_DRV se kalibruje přes AIN3 při rozepnutém K_ISO3.
- Maximální proud hradla ≈ 2,4 mA (napájení 3,3 V, OPA2333 dá nejvýš ≈ 5 mA).

## 24V modul (list 4)

- K2 v klidu: `MSR_1` (T1) → MEASURE_HIGH (3,3V jádro), `MSR_2` (T2) → GND.
- K2 sepnuto: `MSR_1` → `MSR_HI_1` (výstup zdroje proudu + dělič), `MSR_2` → GND.
- Zdroj proudu: +24 V → LM317L → R18 220 Ω → ADJ = `MSR_HI_1`, I ≈ 1,25 V / 220 Ω + I_ADJ ≈ **5,7 mA**. Napětí naprázdno je ≈ 20 V.
- Dělič R10 100k / R8 10k (0,1 %) → AIN2. Proud součástkou: I_DUT = I_zdroj − U / 110 kΩ.

## LC oscilátor (list 5)

- TLV3201:
  - IN+ (`OSC_P`) je nastavený na 1,65 V přes R6/R7 100k a má kladnou zpětnou vazbu R15 100k z výstupu.
  - Rezonanční obvod (`LC_NODE`) je připojený přes C17 1 µF.
  - IN− (`OSC_N`) je střední hodnota přes R28/C18.
- Obvod: L2 22 µH ‖ C20 1 nF C0G 1 % → f₀ ≈ 1,07 MHz.
- Kalibrace: C21 1 nF 1 % připojí Q_CCAL (IO38).
- Měřená součástka se připojí paralelně přes kanál S7: LC_NODE → MEASURE_HIGH → K2 (klid) → K_ISO1 → T1.
- Oscilátor nejde použít jako kmitočtoměr pro vnější signál: L2 vnější signál zkratuje.

## Svorky, ochrana a relé (listy 6, 7)

**Relé HFD3/3-SR** (2× přepínací kontakt, cívka 3 V z VBAT, spínač 2N7002K, ochranná dioda 1N4148W):

| Relé | GPIO | V klidu | Sepnuto |
|---|---|---|---|
| K_ISO1 | IO42 | T1 → snímání + vybíjení | T1 → MSR_1 (oba póly v sérii) |
| K_ISO2 | IO41 | T2 → snímání + vybíjení | T2 → MSR_2 |
| K_ISO3 | IO40 | T3 → snímání + vybíjení | T3 → CORE_3 (báze/hradlo, AIN3) |
| K_BAT1 | IO39 | rozpojeno | T1 → zátěž (AO3400A + 1 Ω) |
| K2 | IO18 | T1 → měřicí jádro 2,5 V | T1 → 24V zdroj proudu |

K_ISO jsou přepínací: když je svorka připojená k jádru, snímací dělič a vybíjení jsou od ní odpojené.

**Ochrana každé svorky (v klidu):**
- Snímání: svorka → PTC → 5 × 100 kΩ 0,1 % → odbočka → 3 × 1 kΩ 0,1 % → GND (1 : 168).
- Odbočka → 2 × 4,7 kΩ → ADC ESP32. Na ADC vstupu je 10 nF a BAT54S omezí napětí na 0–3,3 V.
- Vybíjení: 6 × 100 kΩ → GND.

**Zátěž baterie:**
- K_BAT1 → AO3400A → R_SENSE 1 Ω → GND.
- Hradlo: PWM (IO36) → 10 kΩ / 100 nF → 100 Ω, pull-down 100 kΩ (max ≈ 3 V na hradle).
- Stejná cesta slouží i pro ESR a kapacitu velkých elektrolytů (plus na T1).

## Patice ZIF-14 (J2, CONNFLY DS1044-140G, pájí se ručně)

Rozložení jako u testeru LCR-T7 (K = T1, A = T2):

| Řada (zleva doprava na desce) | Piny | Svorky |
|---|---|---|
| Horní | 7 6 5 4 3 2 1 | 1 2 3 1 2 3 2 |
| Dolní | 8 9 10 11 12 13 14 | K K A 1 2 3 3 |

- Tranzistory a třívývodové součástky do horní řady (`1 2 3`), otočení řeší posunutí o pozici.
- Dvouvývodové součástky (R, C, L, diody) mezi K a A.
- **U_GS(th) MOSFETu / U_GE(th) IGBT:** hradlo + drain (kolektor) na K, source (emitor) na A, režim 24 V. Platí pro N-kanál; P-kanál obráceně (source na K, hradlo + drain na A).
- Patice je dimenzovaná jen na **50 V**. Vyšší napětí a měřicí hroty patří do J3.

**Role svorek:**
- T1 (K) = kolektor / drain / anoda / plus
- T2 (A) = emitor / source / katoda / minus
- T3 = báze / hradlo

## Šroubovací svorkovnice J3 (KF301-5.0-3P, pájí se ručně)

- 3 × 5 mm, 250 V, na levém okraji desky, vodiče vedou ven z desky.
- Paralelně k T1 / T2 / T3 (shora dolů), na potisku „T1 / T2 / T3“.
- Pro měřicí hroty a pro součástky, které se nevejdou do patice.

## Tlačítka

| Tlačítko | Signál | Funkce |
|---|---|---|
| SW2 (u svorek) | IO0, BTN1 | uživatelské tlačítko; s RESET režim nahrávání (BOOT) |
| SW4 (u svorek) | IO46, BTN2 | uživatelské tlačítko, aktivní v H |
| SW3 (horní okraj) | EN | RESET |
| SW1 (horní okraj) | EN LDO | vypínač |

## Konektor displeje (J_DISP, 1×8, 2,54 mm)

| Pin | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| Signál | GND | 3V3 | SCK/SCL (IO21) | MOSI/SDA (IO47) | RST (IO44) | DC (IO3) | CS (IO48) | BL (IO43) |

- Pořadí odpovídá běžným SPI TFT modulům (ST7735/ST7789).
- 4pinový I²C OLED (GND, VCC, SCL, SDA) se zasune do pinů 1–4; na SCL/SDA jsou pull-upy 10 kΩ.
- Moduly s jiným pořadím pinů je potřeba připojit kabelem.

## Rozložení DPS

- **Horní pás:** napájení (USB-C, TP4056, MT3608, AP2112K) vlevo, ESP32 vpravo. Anténa ESP32 je u horního okraje, pod ní není měď v žádné vrstvě. Vypínač SW1 a konektor článku míří ven přes horní okraj.
- **Vlevo:** vysokonapěťová zóna (3 ochranné buňky, patice ZIF J2, svorkovnice J3). V této zóně není zemní polygon v žádné vrstvě.
- **Sloupec relé** (x ≈ 45,5 mm) je hranice. Kontakty relé míří do vysokonapěťové zóny, cívky do nízkonapěťové.
- **Vpravo:** budiče, ADS1220/REF5025/TMUX1108, LC oscilátor, K2 + 24 V, zátěž baterie, konektor displeje. Tlačítka BTN1/BTN2 u dolního okraje vedle svorek.
- 4 montážní otvory M3 (Ø 3,2 mm) v rozích.

**Třídy sítí (návrhová pravidla):**

| Třída | Sítě | Spoj | Izolační mezera | Prokov |
|---|---|---|---|---|
| HV | TERM_n, SNS_n | 0,6 mm | 2,0 mm | 1,2 / 0,6 |
| HVC | uzly děliče/vybíjení, PTC, KISO_M, KBAT_M | 0,4 mm | 1,0 mm | 1,0 / 0,5 |
| POWER | VBAT, VBUS_5V, ISENSE_1, BAT_1, MSR_2, U5_1 | 0,5 mm | 0,2 mm | 0,8 / 0,4 |
| SUPPLY | +3V3, GND | 0,2 mm (+3V3 0,3 mm) | 0,15 mm | 0,6 / 0,3 |
| Default | signály | 0,2 mm | 0,15 mm | 0,6 / 0,3 |

Zemní polygony na obou vrstvách, spodní vrstva je téměř souvislá zem, prošívací prokovy po ≈ 4 mm.
