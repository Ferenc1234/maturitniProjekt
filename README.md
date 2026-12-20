# maturitniProjekt – bateriový tester součástek

Ruční tester elektronických součástek na **ESP32-S3**. Neukazuje jen „přesnou hodnotu“, ale hlavně **do které hodnoty řady E12 součástka patří a jak daleko je od ní**.

Příklad: rezistor naměřený jako 2356 Ω je pro praxi nesmyslné číslo. Tester ukáže **2k2 (E12), odchylka +7,1 %** (odpovídá jen toleranci 10 %) a barevné pruhy. Původní toleranci, se kterou byla součástka vyrobená, z jednoho měření zjistit nejde, jen to, do které třídy se naměřená odchylka vejde. Když hodnota padne do překryvu tolerancí dvou hodnot řady, vypíše obě a upozorní, že je potřeba zkontrolovat značení.

## Co umí změřit

| Součástka | Rozsah | Očekávaná přesnost* |
|---|---|---|
| Rezistory | 1 Ω – 50 MΩ | ±0,1–0,2 % (100 Ω – 1 MΩ), ±2–3 % (10–50 MΩ) |
| Kondenzátory | ~1 pF – 100 mF | ±1 % (malé), ±2–5 % (elektrolyty) |
| ESR a Vloss kondenzátorů | ESR u elektrolytů od ~100 µF | ±(2 % + 30 mΩ) |
| Cívky | 0,5 µH – 1 mH (orientačně do 10 mH), velké od ~1–2 H | ±2–5 % / ~±10 % |
| Diody, LED, Zenerovy diody | Vf do 2,4 V; Zener 1–20 V | ±1 mV / ±0,2 % |
| Bipolární tranzistory NPN/PNP | hFE, U_BE | ±2–5 % |
| MOSFET N/P, IGBT | typ, U_GS(th) / U_GE(th) do ~20 V | ±5 mV / ±0,2 % |
| Citlivé tyristory a triaky | spouštění a přidržení | dobrý / vadný |
| Baterie a akumulátory | napětí 0,5–15 V, vnitřní odpor, orientační kapacita | ±0,1 % / ±(2 % + 30 mΩ) / ±20–30 % |

\*Odhad z parametrů použitých součástek po kalibraci, zatím neověřeno měřením. ESR, Vloss, kondenzátory nad 10 mF, velké cívky a IGBT obstará jen firmware bez dalšího hardwaru. Podrobnosti v [docs/funkce.md](docs/funkce.md), srovnání s LCR-T7 a dalšími testery v [docs/porovnani.md](docs/porovnani.md).

## Hardware v kostce

- **MCU:** ESP32-S3FN8 (čip přímo na desce, 8 MB flash, krystal 40 MHz, anténa vyleptaná na DPS). Displej nebo webové rozhraní; Wi-Fi je při měření vypnutá.
- **Měřicí jádro:** 24bitový A/D převodník TI ADS1220, reference TI REF5025 (2,5 V), buffer OPA2333, ratiometrické měření.
- **Rozsahy:** multiplexer TMUX1108 a referenční rezistory 1k/10k/100k/1M (0,1 %) + 10M (1 %).
- **L/C:** oscilátor s komparátorem TLV3201 (≈ 1,07 MHz), kmitočet měří čítač ESP32.
- **24V modul:** step-up MT3608 a zdroj proudu LM317L (≈ 5,7 mA) pro Zenerovy diody, modré LED, tyristory a U_GS(th).
- **3 měřicí svorky:** patice ZIF-14 v rozložení jako LCR-T7 a šroubovací svorkovnice pro hroty. Každá svorka má ochranu do 400 V DC / 230 V AC (PTC, odporový dělič, vybíjení, oddělovací relé HFD3).
- **Napájení:** Li-Pol 1S, nabíjení TP4056 přes USB-C, LDO AP2112K 3,3 V, vypínač.
- **Ovládání:** dvě uživatelská tlačítka u svorek, RESET, stavová LED.
- **Konektor displeje:** univerzální 8pinový (SPI TFT ST7735/ST7789 nebo I²C OLED); typ displeje se volí jen v kódu.
- **DPS:** 100 × 100 mm, 2 vrstvy, součástky jen nahoře, osazení JLCPCB Economic PCBA (ručně se pájí jen patice ZIF).

Popis zapojení: [docs/hardware.md](docs/hardware.md).

## Struktura repozitáře

| Cesta | Obsah |
|---|---|
| `docs/funkce.md` | funkce, rozsahy, přesnost, záměrně vynechané funkce |
| `docs/hardware.md` | popis zapojení po blocích, mapa GPIO, multiplexer, patice, relé, rozložení DPS |
| `docs/firmware.md` | pravidla pro firmware: bezpečnost, kalibrace, postupy měření |
| `docs/vyroba.md` | výroba DPS a osazení u JLCPCB, ruční pájení, cena, kontrola vyrobitelnosti |
| `docs/seznamSoucastek.md` | kusovník (BOM) s čísly LCSC |
| `docs/porovnani.md` | srovnání s testery LCR-T7, GM328A, FNIRSI LCR-P1 a Peak DCA75 |
| `docs/historie-navrhu.md` | historie změn schématu a DPS (kola 1–11) |
| `easyeda/` | **aktuální návrh**: zdrojové soubory EasyEDA (7 listů schématu + DPS), náhledy SVG, kusovník CSV |
| `firmware/` | firmware pro ESP32-S3 (PlatformIO): měření, ovládací stránka pro telefon přes Wi-Fi, kalibrace baterie |
| `kicad/`, `scripts/`, `PROJECT_STATE.md`, `GEMINI.md` | **starší verze** návrhu v KiCadu a pomocné skripty (archiv) |

Aktuální schéma a DPS jsou v **EasyEDA Standard** (projekt `maturitni_projekt`, 7 listů schématu + DPS). Export je ve složce [easyeda/](easyeda/), listy schématu jdou prohlížet přímo jako SVG (např. [analogové jádro](easyeda/sch3_analog.svg)).

![DPS 100 × 100 mm, horní vrstva červeně, spodní modře](docs/img/dps.png)

## Stav projektu

- [x] Koncept a výběr součástek
- [x] Schéma (7 listů) včetně kontroly a oprav
- [x] Kusovník optimalizovaný pro JLCPCB Economic PCBA
- [x] Rozmístění součástek na DPS 100 × 100 mm (jednostranně, 2 vrstvy)
- [x] Vedení spojů na DPS + DRC
- [ ] Krabička (3D tisk)
- [ ] Výroba a oživení
- [ ] Firmware (měření, E12 klasifikace, displej, web) – rozpracovaný, viz [firmware/](firmware/)
- [ ] Ověření přesnosti měřením

## ⚠️ Bezpečnost

- Svorky jsou navržené tak, aby přežily nabitý kondenzátor do 400 V DC nebo omylem připojenou síť 230 V. Jde ale o **studentský projekt bez certifikace**. Síť ani vysoké napětí záměrně neměřte.
- Šroubovací svorkovnice snese 250 V, patice ZIF jen 50 V. Jsou zapojené paralelně, takže na patici je vždy stejné napětí jako na svorkovnici.
- Velké nabité kondenzátory před měřením vybijte. Vestavěné vybíjení je pomalé (stovky kΩ).
- Během měření má být odpojené USB (nabíječka spojuje zem testeru s ochranným vodičem).
- Používejte Li-Pol článek **s ochrannou elektronikou** (deska nemá vlastní ochranu článku).
