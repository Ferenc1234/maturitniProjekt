# Firmware testeru (verze 0.8)

Projekt pro **PlatformIO** (VS Code) pro ESP32-S3FN8 na desce testeru. Pravidla, ze kterých firmware vychází (bezpečnost, kalibrace, postupy měření), jsou v [docs/firmware.md](../docs/firmware.md), zapojení a mapa GPIO v [docs/hardware.md](../docs/hardware.md).

> Stav: rozpracované. Části jsou zkontrolované jen překladem a simulací na PC, ne na desce. Přesnost zatím nebyla ověřena měřením.

## Soubory

| Soubor | Obsah |
|---|---|
| `platformio.ini` | deska `esp32-s3-devkitc-1` (8 MB flash, bez PSRAM), oddíly `default_8MB.csv`, `Serial` na USB-C |
| `src/main.cpp` | firmware: bezpečné připojení svorek, měření, relé, kalibrace, baterie, Wi-Fi |
| `src/page.h` | ovládací stránka pro telefon (HTML + JS uložené ve firmwaru) |

## Nahrání

1. Připojit baterii a zapnout SW1 (ESP32 je napájené jen z baterie přes LDO).
2. Ve VS Code otevřít složku `firmware/` a dát **Upload**. Když se deska nepřihlásí, držet SW2 (BOOT) a ťuknout na SW3 (RESET).
3. Kalibrace a naměřená data o baterii jsou v NVS (flash). Běžné nahrání je nesmaže, nepoužívat **Erase Flash**.

## Ovládání

- **Wi-Fi:** tester vytvoří vlastní síť `Tester` s heslem `tester123` (změnit v `main.cpp`, kdo zná heslo, může spínat relé). Po připojení telefonu se stránka otevře sama, jinak `http://192.168.4.1/`.
- **USB:** stejné příkazy po řádcích přes sériovou linku (115200 Bd), odpovědi jsou řádky JSON. Wi-Fi stránka volá `GET /api?c=<příkaz>` a dostává totéž.
- **Měření je zablokované, když je připojené USB** (pravidlo 8: nabíječka spojuje GND se zemí). Pro zkoušky na stole lze vypnout `BLOCK_MEASURE_ON_USB`.
- Wi-Fi zůstává zapnutá i během měření (vysílá jen krátké beacony). Jde o odchylku od pravidla 9, vliv na šum se dá porovnat se sestavením `ENABLE_WIFI 0`.

## Příkazy

| Příkaz | Co dělá |
|---|---|
| `measure` | automatické měření: odpor, kondenzátor, dioda/LED, tranzistor, cívka nebo „rozpojeno“ |
| `measure d` | test diody: Vf při ~2 mA a ~0,2 mA (anoda na K) |
| `measure t` | test tranzistoru (báze/hradlo na 3) |
| `measure z` | test 24 V: napětí při ~5,7 mA (Zener, modrá/bílá LED, prahové napětí MOSFET/IGBT s G + D na K), jen na vyžádání |
| `zero open` / `zero short` | kalibrace s prázdnými svorkami (svod) / se zkratem K–A (přechodový odpor) |
| `bat …` | baterie: `bat`, `bat rint`, `bat dmm <V>`, `bat start`, `bat stop`, `bat default`, `bat rebuild` |
| `hello`, `status` | verze, seznam relé, kalibrace / stav baterie, USB, tlačítek, relé |
| `relay <1-5> <0/1>`, `alloff`, `led <0/1>`, `term`, `selftest` | nástroje pro oživení: relé ručně (s blokováním), kontrola svorek, test ADS1220 + REF5025 |

## Co měří

- **Odpor** asi 0,1 Ω až 1 GΩ, rozsahy 1k / 10k / 100k / 1M / 10M volí sám (poměrové měření proti REF5025). Ukáže nejbližší hodnotu E12, odchylku, třídu tolerance (±1 / 2 / 5 / 10 %), varování při překryvu dvou hodnot E12, nejbližší E24 a barevné proužky.
- **Kondenzátor** asi 10 nF až 10 mF z doby nabíjení přes R_ref, s korekcí svodu. Po měření ho vybije přes K_BAT1 a AO3400A.
- **Dioda / LED:** Vf při dvou proudech, do ~2,4 V.
- **Cívka:** jen pozná a změří odpor vinutí, indukčnost zatím ne. Před rozepnutím nechá proud doběhnout přes S7.
- **Tranzistory:** NPN/PNP (h21E při ~1,25 mA, Ube, Ic, Ib, Uce), MOSFET N/P (Ugs(th) při 1 mA, hradlo do ~3 V). Při špatném zasunutí řekne, kam součástku posunout nebo jak ji otočit.
- **Tyristor / triak:** zatím jen pozná.

Před každým měřením: kontrola napětí na svorkách (≤ 0,2 V), připojení v pořadí K_ISO2 → K_ISO1 / K_ISO3, relé se vypnou po 10 s, BTN2 vypne všechna relé.

## Baterie (článek 503440, 600 mAh)

- Procenta z klidového napětí: změřené napětí + zátěž × vnitřní odpor (ESP32 + Wi-Fi, cívky relé 64,3 Ω, 24V měnič).
- Vnitřní odpor změří sám (cívka K2 jako známá zátěž), korekce ADC podle multimetru.
- Vlastní vybíjecí křivka článku: záznam po minutách do NVS, 0 % = 3,30 V, pod tím tester usne (chrání článek) a znovu se spustí nad 3,45 V nebo s USB.
- Při nabíjení se procenta počítají z náboje (TP4056 400 mA minus odběr testeru), ne z napětí zvednutého nabíječkou. Ukáže i odhad doby do nabití.

## Zatím chybí

- Metoda LC (kondenzátory pod 10 nF, indukčnost).
- Kalibrace referenčních rezistorů známými součástkami (R_on multiplexeru, hlavně rozsah 1k) a kalibrace 24V zdroje proudu a děliče.
- Test tyristorů/triaků, test baterie na svorkách (OCV, R_i), ESR.
- Ovládací stránka přes USB (`tester-ui.html`, Web Serial) zatím není v repozitáři.
