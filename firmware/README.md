# Firmware testeru (verze 0.9)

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
- **Domácí Wi-Fi:** v sekci *Wi-Fi network* na stránce lze tester připojit k domácí síti (jméno a heslo se uloží do NVS, po startu se připojí sám). Pak je stránka dostupná z celé sítě na `http://tester.local/` nebo na IP adrese z routeru (ukazuje ji stránka i událost v logu) a telefon/notebook zůstává na internetu. Vlastní síť `Tester` běží dál souběžně. Kdokoli v té síti může tester ovládat včetně relé: jen v důvěryhodné síti.
- **USB:** stejné příkazy po řádcích přes sériovou linku (115200 Bd), odpovědi jsou řádky JSON. Wi-Fi stránka volá `GET /api?c=<příkaz>` a dostává totéž.
- **Měření je zablokované, když je připojené USB** (pravidlo 8: nabíječka spojuje GND se zemí). Pro zkoušky na stole lze vypnout `BLOCK_MEASURE_ON_USB`.
- Wi-Fi zůstává zapnutá i během měření (vysílá jen krátké beacony). Jde o odchylku od pravidla 9, vliv na šum se dá porovnat se sestavením `ENABLE_WIFI 0`.

## Příkazy

| Příkaz | Co dělá |
|---|---|
| `measure` | automatické měření: odpor, kondenzátor, dioda/LED, tranzistor, cívka nebo „rozpojeno“ |
| `measure d` | test diody: Vf při ~2 mA a ~0,2 mA (anoda na K) |
| `measure t` | test tranzistoru (báze/hradlo na 3) |
| `measure z` | test 24 V: napětí při ~5,7 mA (Zener, modrá/bílá LED, prahové napětí MOSFET/IGBT s G + D na K), pozná blikající LED, jen na vyžádání |
| `measure r` | stabilizátor 78L05–78L15: IN na 1 (zdroj 24 V), GND na 2, OUT na 3 jen přes snímání (K_ISO3 se nikdy nesepne) |
| `measure k` | TL431: K na 1 (zdroj 24 V), A na 2, REF na 3 (rozmítání buzením), výsledek U_ref |
| `measure p` | potenciometr / trimr: konce na 1 a 2, jezdec na 3 → odpor dráhy a poloha jezdce |
| `lc` | kontrola LC oscilátoru (FREQ_IN, f₀, f s C21) |
| `wifi`, `wifi scan`, `wifi join <ssid hex> <heslo hex>`, `wifi forget` | stav vlastní a domácí sítě, hledání sítí, připojení / zapomenutí domácí sítě (jméno a heslo v hexu kvůli mezerám a znakům) |
| `zero open` / `zero short` | kalibrace s prázdnými svorkami (svod) / se zkratem K–A (přechodový odpor) |
| `bat …` | baterie: `bat`, `bat rint`, `bat dmm <V>`, `bat start`, `bat stop`, `bat default`, `bat rebuild` |
| `hello`, `status` | verze, seznam relé, kalibrace / stav baterie, USB, tlačítek, relé |
| `relay <1-5> <0/1>`, `alloff`, `led <0/1>`, `term`, `selftest` | nástroje pro oživení: relé ručně (s blokováním), kontrola svorek, test ADS1220 + REF5025 |

## Co měří

- **Odpor** asi 0,1 Ω až 1 GΩ, rozsahy 1k / 10k / 100k / 1M / 10M volí sám (poměrové měření proti REF5025). Ukáže nejbližší hodnotu E12, odchylku, třídu tolerance (±1 / 2 / 5 / 10 %), varování při překryvu dvou hodnot E12, nejbližší E24 a barevné proužky.
- **Kondenzátor** asi 10 nF až 10 mF z doby nabíjení přes R_ref, s korekcí svodu. Po měření ho vybije přes K_BAT1 a AO3400A.
- **Malé kondenzátory** od ~0,5 pF do ~2 nF metodou „plochy nad nabíjecí křivkou“ na rozsahu 10 MΩ: uzel se vybije přes S7 (L2), přepne se na 10M přesně na hraně DRDY a sečtou se všechny vzorky 2 kSPS. Filtr sinc v ADS1220 má nuly na kmitočtu vzorků, takže součet vzorků = integrál. Konstanta (zpoždění filtru, kapacita uzlu, injekce náboje) se odečte hodnotou z `zero open`. LC oscilátor na postavených deskách nekmitá (R28 vede IN− z IN+ místo z výstupu), proto tahle metoda.
- **Dioda / LED:** Vf při dvou proudech, do ~2,4 V.
- **Cívka:** jen pozná a změří odpor vinutí, indukčnost zatím ne. Před rozepnutím nechá proud doběhnout přes S7.
- **Tranzistory:** NPN/PNP (h21E při ~1,25 mA, Ube, Ic, Ib, Uce), MOSFET N/P (Ugs(th) při 1 mA, hradlo do ~3 V). Pozná germanium (Ube < 0,45 V) a odečte svod I_CEX změřený se zavřeným tranzistorem. Při špatném zasunutí řekne, kam součástku posunout nebo jak ji otočit (s obrázkem); když žádný známý vzor nesedí, provede uživatele všemi šesti polohami. Zesílení pod 1 v obou otočeních = „není to tranzistor“ (např. stabilizátor 78Lxx).
- **Potenciometr:** odpor dráhy a poloha jezdce (Théveninův zdroj jezdce ze dvou úrovní buzení T3). Automatické měření ho pozná, když jezdec není u konce na pinu 2.
- **TL431:** napětí U_ref (2,495 V ±2 %), pozná i 1,24V typy (TLV431 do tohoto testu nepatří, katoda max. 6 V).
- **LED a reference v testu 24 V:** barva podle Vf, blikající LED, shoda s referencemi 1,2 / 2,5 / 4,096 / 5 V, teplota pro LM335.
- **Tyristor / triak:** zatím jen pozná.

Před každým měřením: kontrola napětí na svorkách (≤ 0,2 V), připojení v pořadí K_ISO2 → K_ISO1 / K_ISO3, relé se vypnou po 10 s, BTN2 vypne všechna relé.

## Baterie (článek 503440, 600 mAh)

- Procenta z klidového napětí: změřené napětí + zátěž × vnitřní odpor (ESP32 + Wi-Fi, cívky relé 64,3 Ω, 24V měnič).
- Vnitřní odpor změří sám (cívka K2 jako známá zátěž), korekce ADC podle multimetru.
- Vlastní vybíjecí křivka článku: záznam po minutách do NVS, 0 % = 3,30 V, pod tím tester usne (chrání článek) a znovu se spustí nad 3,45 V nebo s USB.
- Při nabíjení se procenta počítají z náboje (TP4056 400 mA minus odběr testeru), ne z napětí zvednutého nabíječkou. Ukáže i odhad doby do nabití.

## Zatím chybí

- Indukčnost (LC oscilátor nekmitá, viz výše).
- Kalibrace referenčních rezistorů známými součástkami (R_on multiplexeru, hlavně rozsah 1k) a kalibrace 24V zdroje proudu a děliče.
- Test tyristorů/triaků, test baterie na svorkách (OCV, R_i), ESR.
- Ovládací stránka přes USB (`tester-ui.html`, Web Serial) zatím není v repozitáři.
