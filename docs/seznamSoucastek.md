# Seznam součástek (BOM)

Stav k 10. 12. 2026 (13. kolo), vytaženo z DPS v EasyEDA (projekt `maturitni_projekt`). Celkem **188 součástek, 60 druhů** (bez neosazovaných C_ANT1/C_ANT2). JLC osadí 184, patice J2 a PTC_1–3 se pájí ručně. Sklad JLCPCB ověřen 9. 12. 2026, nové díly 13. kola 10. 12. 2026 (tabulka na konci).

Sloupec JLC (cena u JLCPCB Economic PCBA):
- **Z/P** = základní nebo preferovaný díl (bez poplatku)
- **Rozš.** = rozšířený díl (+3,07 USD za objednávku)
- **THT** = vývodová součástka, JLC ji v Economic PCBA připájí ručně/vlnou (malý příplatek za vývod)
- **Pre-order** = JLC ji nemá skladem, dá se u JLC předobjednat a pak ji osadí
- **Ručně** = pájí se ručně, JLC ji v Economic PCBA neosadí

## Integrované obvody a moduly

| Funkce | Ozn. | Ks | Díl | LCSC | Pouzdro | JLC |
|---|---|---|---|---|---|---|
| Mikrokontrolér (Wi-Fi/BT, 8 MB flash v pouzdře) | U8 | 1 | Espressif ESP32-S3FN8 | C2913196 | QFN-56 7 × 7 mm | Rozš. |
| 24bit Σ-Δ ADC | U2 | 1 | TI ADS1220IPWR | C48263 | TSSOP-16 | Rozš. |
| Reference 2,5 V | U3 | 1 | TI REF5025AIDR | C11341 | SOIC-8 | Rozš. |
| Zero-drift OZ (buffer + buzení báze) | U4 | 1 | TI OPA2333AIDR | C38732 | SOIC-8 | Rozš. |
| Analogový multiplexer 8:1 | U7 | 1 | TI TMUX1108PWR | C1021800 | TSSOP-16 | Rozš. |
| Komparátor (LC oscilátor) | U6 | 1 | TI TLV3201AIDCKT | C133590 | SC-70-5 | Rozš. |
| Nabíječka Li-Pol | U1 | 1 | TP4056-42-ESOP8 | C16581 | ESOP-8 | Rozš. |
| LDO 3,3 V 600 mA | U10 | 1 | AP2112K-3.3TRG1 | C22365427 | SOT-23-5 | Rozš. |
| Step-up 24 V | U5 | 1 | MT3608 | C84817 | SOT-23-6 | Rozš. |
| Zdroj proudu ≈ 5,7 mA | U9 | 1 | LM317LIPK | C49368358 | SOT-89 | Rozš. |
| Ochrana USB (ESD D+/D−, VBUS) | U11 | 1 | ST USBLC6-2SC6 | C7519 | SOT-23-6 | Rozš. |

## ESP32-S3: krystal, RF a blokování (od 11. kola)

| Funkce | Ozn. | Ks | Díl | LCSC | Pouzdro | JLC |
|---|---|---|---|---|---|---|
| Krystal 40 MHz | X1 | 1 | YXC X322540MPB4SI | C9010 | 3225 | Rozš. |
| Cívka 2,0 nH (filtr VDD3P3, RF přizpůsobení) | L_VDD, L_RF | 2 | Murata LQG15HS2N0S02D | C18216 | 0402 | Rozš. |
| Cívka 24 nH (sériově s XTAL_P) | L_XTAL | 1 | Sunlord SDCL1005C24NJTDF | C74301 | 0402 | Rozš. |
| 1,5 pF C0G (RF přizpůsobení) | C_RF1, C_RF2 | 2 | Murata GRM1555C1H1R5BA01D | C76957 | 0402 | Rozš. |
| 22 pF C0G (krystal) | C_X1, C_X2 | 2 | FH 0402CG220J500NT | C1555 | 0402 | Z/P |
| 100 nF X7R (C25 u TLV3201) | C2, C25, C_CPU, C_RTC, C_SPI1 | 5 | Samsung CL05B104KO5NNNC | C1525 | 0402 | Z/P |
| 1 µF X5R | C_VDD2, C_VDDA1, C_SPI2 | 3 | Samsung CL05A105KA5NQNC | C52923 | 0402 | Z/P |
| 10 nF X7R | C_VDDA2 | 1 | Samsung CL05B103KB5NNNC | C15195 | 0402 | Z/P |
| 0 Ω (přívod antény) | R_ANT | 1 | UNI-ROYAL 0402WGF0000TCE | C17168 | 0402 | Z/P |
| π-článek pro doladění antény | C_ANT1, C_ANT2 | – | neosazuje se | – | 0402 | – |

Anténa je vyleptaná přímo na DPS (TI AN043), nemá vlastní díl.

## Tranzistory, diody, LED

| Funkce | Ozn. | Ks | Díl | LCSC | Pouzdro | JLC |
|---|---|---|---|---|---|---|
| Spínače cívek relé, kalibrační C | Q3, Q_CCAL, Q_ISO_DRV1–3, Q_BAT_DRV1 | 6 | 2N7002K | C22379475 | SOT-23 | Z/P |
| Zátěž baterie | Q_LOAD1 | 1 | AO3400A | C20917 | SOT-23 | Z/P |
| Ochranné diody cívek relé, ochrana LM317L (D4) | D3, D4, D_ISO1–3, D_BAT1 | 6 | 1N4148W | C7420318 | SOD-123 | Z/P |
| TVS 5 V na VBUS | D5 | 1 | Littelfuse SMF5.0A | C151296 | SOD-123F | Rozš. |
| Svorkové diody ADC | D_CLAMP_1–3 | 3 | BAT54S | C7420333 | SOT-23 | Z/P |
| Dioda step-upu | D2 | 1 | SS16 | C18199176 | SMA | Z/P |
| Stavová LED (červená) | LED1 | 1 | NCD0805R1 | C84256 | 0805 | Z/P |

## Rezistory

| Hodnota | Ozn. | Ks | Díl | LCSC | Pouzdro | JLC |
|---|---|---|---|---|---|---|
| 1 kΩ 0,1 % | R2, R_B3, RB_1_1…RB_3_3 | 11 | RT0805BRD071KL | C110774 | 0805 | Rozš. |
| 10 kΩ 0,1 % | R3, R8 | 2 | RT0805BRD0710KL | C110775 | 0805 | Rozš. |
| 100 kΩ 0,1 % | R4, R10, RD_1_1…RD_3_5 | 17 | RT0805BRD07100KL | C122537 | 0805 | Rozš. |
| 1 MΩ 0,1 % | R5 | 1 | RT0805BRD071ML | C706228 | 0805 | Rozš. |
| 10 MΩ 1 % (rozsah 10–50 MΩ) | R30 | 1 | 0603WAF1005T5E | C7250 | 0603 | Z/P |
| 100 kΩ 1 % | R6, R7, R15, R23–R28, RPD_1, R_BTN2, R_MUX_PD, RDIS_1_1…RDIS_3_6 | 30 | 0805W8F1003T5E | C149504 | 0805 | Z/P |
| 39 kΩ 1 % | R21 | 1 | 0805W8F3902T5E | C25826 | 0805 | Rozš. |
| 10 kΩ 1 % (R31 = pull-up BOOT) | R9, R16, R17, R22, R29, R31, R_BAT_PD1, R_ISO_PD1–3, R_PWM_1, R_PWM_B, R_DSCL, R_DSDA | 14 | 0805W8F1002T5E | C17414 | 0805 | Z/P |
| 5,1 kΩ 1 % | R13, R14 | 2 | 0805W8F5101T5E | C27834 | 0805 | Z/P |
| 4,7 kΩ 1 % | RP_1_1…RP_3_2 | 6 | 0805W8F4701T5E | C17673 | 0805 | Z/P |
| 3 kΩ 1 % | R12 | 1 | 0805W8F3001T5E | C17661 | 0805 | Z/P |
| 1 kΩ 1 % | R20, R_LED | 2 | 0805W8F1001T5E | C17513 | 0805 | Z/P |
| 330 Ω 1 % | R11 | 1 | 0805W8F3300T5E | C17630 | 0805 | Z/P |
| 220 Ω 1 % | R18 | 1 | 0805W8F2200T5E | C17557 | 0805 | Z/P |
| 100 Ω 1 % | R_GATE1 | 1 | 0805W8F1000T5E | C17408 | 0805 | Z/P |
| 22 Ω 5 % (sériově s USB D+/D−) | R32, R33 | 2 | 0402WGF220JTCE | C25092 | 0402 | Z/P |
| 1 Ω 1 % 1/4 W | R_SENSE1 | 1 | 1206W4F100KT5E | C17928 | 1206 | Z/P |
| PTC 400 V (ochrana svorek) | PTC_1–3 | 3 | TDK (EPCOS) B59907A0120A062 | C3760583 | 1210 | Ručně (RS, Farnell, DigiKey) |

## Kondenzátory a cívky

| Hodnota | Ozn. | Ks | Díl | LCSC | Pouzdro | JLC |
|---|---|---|---|---|---|---|
| 100 nF X7R | C3, C5, C6, C7, C14, C19, C22, C_PWM1 | 8 | CC0805KRX7R9BB104 | C49678 | 0805 | Z/P |
| 1 µF X7R 50 V | C8, C16, C17, C18, C_PWM_B | 5 | CL21B105KBFNNNE | C28323 | 0805 | Z/P |
| 10 µF X5R 25 V (C23 vstup LDO, C24 vstup L_VDD) | C1, C4, C9, C10, C11, C15, C23, C24 | 8 | CL21A106KAYNNNE | C15850 | 0805 | Z/P |
| 10 µF X5R 50 V | C13 | 1 | CL31A106KBHNNNE | C13585 | 1206 | Z/P |
| 10 nF X7R | C_ADC_1–3 | 3 | CL21B103KBANNNC | C1710 | 0805 | Z/P |
| 1 nF C0G 1 % (LC obvod) | C20, C21 | 2 | CC0805FRNPO9BN102 | C326587 | 0805 | Rozš. |
| 22 µH (step-up, LC obvod) | L1, L2 | 2 | FNR6028S220MT | C168038 | 6 × 6 mm | Rozš. |

## Relé, konektory, spínače

| Funkce | Ozn. | Ks | Díl | LCSC | Pouzdro | JLC |
|---|---|---|---|---|---|---|
| Relé 2C, 3 V (oddělení svorek, 24V přepínač, zátěž) | K_ISO1–3, K_BAT1, K2 | 5 | Hongfa HFD3/3-SR | C5829646 | SMD (footprint TX2SA) | Rozš. |
| Patice ZIF-14 | J2 | 1 | CONNFLY DS1044-140G | – (TME) | DIP-14 THT | Ručně |
| Šroubovací svorkovnice 3 × 5 mm, 250 V (hroty, paralelně k T1–T3) | J3 | 1 | KF301-5.0-3P | C474882 | THT | THT (osadí JLC) |
| USB-C 16pin | USBC1 | 1 | XUNPU TYPEC-304YSSW-ACP16 | C2840392 | SMD | Rozš. |
| Konektor článku PH 2,0 mm 2pin, boční (náhrada JST S2B-PH-SM4-TB, stejné plošky) | BAT | 1 | LXWCONN PH2.0mm-2P-WT | C53055418 | SMD | Rozš. |
| Konektor displeje 1×8 | J_DISP | 1 | HX PM2.54-1x8P TP H8.5-ZQ | C48641756 | SMD | Rozš. (lze ručně) |
| Vypínač | SW1 | 1 | MSK12C02 | C431540 | SMD | Rozš. (lze ručně) |
| Tlačítka BTN1 (BOOT) / RESET / BTN2 | SW2, SW3, SW4 | 3 | TS-1187A-B-A-B | C318884 | SMD 5 × 5 mm | Z/P |

Mimo desku: článek Li-Pol 1S 400–500 mAh **s ochranným obvodem** (JST-PH, pin 1 = +) a displej (SPI TFT ST7735/ST7789 nebo I²C OLED).

## Sklad JLCPCB a Economic PCBA (ověřeno 9. 12. 2026)

Pro 2 osazené desky jsou všechny díly skladem kromě níže uvedených. Všechny díly v knihovně JLC jsou označené „Economic and Standard“, takže je JLC osadí v Economic PCBA (v knihovně chybí jen patice ZIF).

| Díl | LCSC | Sklad JLC | Potřeba (2 desky) | Poznámka |
|---|---|---|---|---|
| ESP32-S3FN8 (U8) | C2913196 | 6 123 | 2 | Od 11. kola místo modulu ESP32-S3-WROOM-1-N8 (C2913198), který je u JLC „Standard Only“ jako všechny moduly ESP32-S3. Čip je „Economic and Standard“, 3,24 USD/ks. |
| Krystal X322540MPB4SI (X1) | C9010 | 24 249 | 2 | OK |
| LQG15HS2N0S02D (L_VDD, L_RF) | C18216 | 91 796 | 4 | OK |
| SDCL1005C24NJTDF (L_XTAL) | C74301 | 136 217 | 2 | OK |
| GRM1555C1H1R5BA01D (C_RF1, C_RF2) | C76957 | 68 826 | 4 | OK |
| PTC B59907A0120A062 | C3760583 | 0 | 6 | Od 13. kola se pájí ručně (v EasyEDA „Add into BOM“ vypnuté): koupit 6 ks u RS, Farnell nebo DigiKey. Pre-order u JLC by trval ≈ 27 dní (min. 30 ks). Náhrada skladem není: jediný 400V PTC skladem je vývodový s odporem 18 Ω a přídržným proudem 200 mA, což by změnilo chování ochrany. |
| JST S2B-PH-SM4-TB (BAT) | C295747 | 0 | 2 | Vyprodáno → nahrazeno LXWCONN PH2.0mm-2P-WT (C53055418, 11 617 ks), plošky se liší o < 0,1 mm. |
| TLV3201AIDCKT (U6) | C133590 | 90 | 2 | málo kusů, objednat brzy |
| FNR6028S220MT (L1, L2) | C168038 | 318 | 4 | OK |
| HFD3/3-SR (relé) | C5829646 | 399 | 10 | OK |
| Patice ZIF CONNFLY DS1044-140G (J2) | – | – | 2 | JLC ji nemá v knihovně → pájí se ručně (TME, 10. 12. 465 ks). |
| USBLC6-2SC6 (U11) | C7519 | 2 312 (10. 12.) | 2 | OK, rozšířený díl |
| SMF5.0A (D5) | C151296 | 87 163 (10. 12.) | 2 | OK, rozšířený díl |
| 0402WGF220JTCE (R32, R33) | C25092 | 8 499 314 (10. 12.) | 4 | OK, základní díl |

