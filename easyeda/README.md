# Návrh v EasyEDA Standard

Export projektu `maturitni_projekt` z EasyEDA Standard, stav 10. 12. 2026 (13. kolo: opravy po kontrole desky, ochrana USB). Popis změn je v [../docs/historie-navrhu.md](../docs/historie-navrhu.md).

| Soubor | Obsah |
|---|---|
| `sch1_napajeni` | list 1 – napájení, USB-C s ochranou ESD, nabíječka, step-up 24 V, tlačítka |
| `sch2_mcu_esp32` | list 2 – ESP32-S3FN8, krystal, RF přizpůsobení a anténa, konektor displeje, LED |
| `sch3_analog` | list 3 – REF5025, ADS1220, TMUX1108 + referenční rezistory, OPA2333 |
| `sch4_prepinac_2v5_24v` | list 4 – relé K2, zdroj proudu LM317L |
| `sch5_lc_oscilator` | list 5 – LC oscilátor TLV3201 |
| `sch6_svorka_t1` | list 6 – svorka T1, patice ZIF, zátěž baterie |
| `sch7_svorky_t2_t3` | list 7 – svorky T2 a T3 |
| `pcb` | DPS 100 × 100 mm, 2 vrstvy |
| `bom.csv` | kusovník seskupený podle čísla LCSC (188 součástek, 60 druhů), vytažený z DPS; neosazované C_ANT1/C_ANT2 v něm nejsou. Patice J2 a PTC_1–3 jsou v něm, ale pájí se ručně (v EasyEDA mají vypnuté „Add into BOM“, takže je BOM pro JLC neobsahuje) |

- `*.json` jsou zdrojové soubory EasyEDA Standard. Otevřou se v EasyEDA přes **Soubor → Otevřít → EasyEDA Source** (každý list schématu zvlášť).
- `*.svg` jsou vykreslené listy a DPS pro prohlížení přímo na GitHubu.
- Podklady pro výrobu (Gerber, BOM a osazovací soubor pro JLCPCB) se generují v EasyEDA (Fabrication) z aktuálního projektu, proto tu nejsou.
- Schematické značky a footprinty součástek jsou ze systémové knihovny EasyEDA / LCSC (JLCPCB) a patří jejich autorům. Tvar antény vychází z aplikační poznámky TI AN043 (*Small Size 2.4 GHz PCB antenna*).

![DPS](../docs/img/dps.png)
