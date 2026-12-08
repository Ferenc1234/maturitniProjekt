# Návrh v EasyEDA Standard

Export projektu `maturitni_projekt` z EasyEDA Standard, stav 6. 12. 2026 (9. kolo: R30 10 MΩ na kanálu S1 multiplexeru). Popis změn je v [../docs/historie-navrhu.md](../docs/historie-navrhu.md).

| Soubor | Obsah |
|---|---|
| `sch1_napajeni` | list 1 – napájení, USB-C, nabíječka, step-up 24 V, tlačítka |
| `sch2_mcu_esp32` | list 2 – ESP32-S3, konektor displeje, LED |
| `sch3_analog` | list 3 – REF5025, ADS1220, TMUX1108 + referenční rezistory, OPA2333 |
| `sch4_prepinac_2v5_24v` | list 4 – relé K2, zdroj proudu LM317L |
| `sch5_lc_oscilator` | list 5 – LC oscilátor TLV3201 |
| `sch6_svorka_t1` | list 6 – svorka T1, patice ZIF, zátěž baterie |
| `sch7_svorky_t2_t3` | list 7 – svorky T2 a T3 |
| `pcb` | DPS 100 × 100 mm, 2 vrstvy |
| `bom.csv` | kusovník seskupený podle čísla LCSC (162 součástek, 48 druhů), vytažený z DPS |

- `*.json` jsou zdrojové soubory EasyEDA Standard. Otevřou se v EasyEDA přes **Soubor → Otevřít → EasyEDA Source** (každý list schématu zvlášť).
- `*.svg` jsou vykreslené listy a DPS pro prohlížení přímo na GitHubu.
- Podklady pro výrobu (Gerber, BOM a osazovací soubor pro JLCPCB) se generují v EasyEDA (Fabrication) z aktuálního projektu, proto tu nejsou.

![DPS](../docs/img/dps.png)
