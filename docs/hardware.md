# Popis zapojení (hardware)

Schéma je v **EasyEDA Standard**, projekt `maturitni_projekt`. Listy jsou propojené globálními návěštími sítí (net labels).

| List | Obsah |
|---|---|
| 1 Napájení | USB-C s ochranou ESD/přepětí, nabíječka TP4056, článek Li-Pol (JST), vypínač, LDO AP2112K, step-up MT3608 (24 V), měření VBAT/VBUS, tlačítka |
| 2 MCU ESP32 | čip ESP32-S3FN8 (8 MB flash v pouzdře), krystal 40 MHz, RF přizpůsobení a anténa na DPS, RC na EN, blokování, konektor displeje, stavová LED |
| 3 Analog | REF5025, ADS1220, TMUX1108 + referenční rezistory (1k–10M), buffer OPA2333 (A), buzení báze/hradla (B) |
| 4 Přepínač 2V5/24V | relé K2 + budič, zdroj proudu LM317L (≈ 5,7 mA) s ochrannou diodou D4, dělič 100k/10k |
| 5 LC oscilátor | komparátor TLV3201, rezonanční obvod 22 µH + 1 nF, kalibrační 1 nF |
| 6 Svorka T1 | patice ZIF J2, ochrana a snímání T1, relé K_ISO1 a K_BAT1, zátěž baterie |
| 7 Svorky T2, T3 | ochrana a snímání T2/T3, relé K_ISO2 a K_ISO3 |

DPS: 100 × 100 mm, 2 vrstvy, součástky jen na horní straně. Kromě patice ZIF a šroubovací svorkovnice je všechno SMD. Rozložení desky je popsané na konci tohoto souboru.

---

## Napájení

- **USB-C** (16pin): CC1/CC2 přes 5,1 kΩ na GND, takže dodá 5 V z jakékoli nabíječky.
- **Ochrana USB:** U11 USBLC6-2SC6 (ESD na D+/D− a VBUS), D5 SMF5.0A (TVS 5 V na VBUS) a sériové rezistory R32/R33 22 Ω mezi konektorem a ESP32 (sítě USB_DP/USB_DN → USB_DP_ESP/USB_DN_ESP).
- **TP4056:** nabíjecí proud 1200 V / R12 = 1200 / 3 kΩ ≈ **400 mA**, pro článek 400–500 mAh. Vstup teploty je uzemněný.
- **Li-Pol 1S** na konektoru JST-PH: pin 1 = +, pin 2 = −. Použijte článek s ochranným obvodem.
- **SW1** (posuvný přepínač) spíná EN pinu LDO **AP2112K-3.3** (600 mA). V poloze vypnuto drží EN na zemi pull-down R27 100 kΩ. Nabíjení funguje i ve vypnutém stavu. Na vstupu LDO (VBAT) je C23 10 µF přímo u U10.
- **MT3608** z VBAT: výstup 0,6 V × (1 + 39k/1k) = **24,0 V**. Zapíná se pinem IO47 (pull-down R16).
- **Cívky relé** a jejich ochranné diody jsou napájené z **VBAT** (ne z 3,3 V), aby nezatěžovaly analogovou větev.
- **VBAT_SENSE:** dělič 100k/100k + 100 nF → IO6.
- **VBUS_DET:** dělič 100k/100k → IO7 (čte se analogově; ≈ 2,5 V = USB připojeno).

## MCU – mapa GPIO

Od 11. kola je na desce samotný čip **ESP32-S3FN8** (QFN-56), ne modul. GPIO jsou přiřazená tak, aby se vývody čipu daly vyvést bez křížení (viz [historie-navrhu.md](historie-navrhu.md)).

| GPIO | Pin čipu | Signál | Poznámka |
|---|---|---|---|
| EN (CHIP_PU) | 4 | ESP_EN | 10 kΩ + 1 µF, tlačítko RESET SW3 |
| IO0 | 5 | BOOT / BTN1 | tlačítko SW2 u svorek; s RESET = režim nahrávání, jinak uživatelské tlačítko (aktivní v L). Pull-up R31 10 kΩ (spoj vede ≈ 146 mm podél okraje) |
| IO1 / IO2 / IO9 | 6 / 7 / 14 | ADC_1 / ADC_2 / ADC_3 | napětí na svorkách T1/T2/T3 (1 : 168), ADC1 |
| IO3 | 8 | LED_STAT | stavová LED, aktivní v H |
| IO4 | 9 | PWM_B | buzení báze/hradla |
| IO5 | 10 | MUX_EN | povolení TMUX1108, pull-down R_MUX_PD 100 kΩ |
| IO6 | 11 | VBAT_SENSE | ADC |
| IO7 | 12 | VBUS_DET | ADC |
| IO8 | 13 | BASE_DRV | ADC, kontrola buzení báze |
| IO10 | 15 | ADC_DRDY | |
| IO11 / IO12 / IO14 | 16 / 17 / 19 | SPI_SCLK / SPI_MISO / SPI_MOSI | ADS1220 |
| IO13 | 18 | ADC_CS | CS ADS1220, pull-up 10 kΩ |
| IO16 / IO17 / IO21 | 22 / 23 / 27 | MUX_B / MUX_C / MUX_A | adresa TMUX1108 (A1 / A2 / A0) |
| IO18 | 24 | EN_RELAY | relé K2 |
| IO19 / IO20 | 25 / 26 | USB D− / D+ | nativní USB, přes R33/R32 22 Ω |
| IO33 / IO34 | 38 / 39 | DISP_SCK / DISP_MOSI | |
| IO35 | 40 | PWM_1 | hradlo zátěže baterie |
| IO36 | 41 | CCAL_EN | kalibrační kondenzátor LC |
| IO37 | 42 | DISP_CS | |
| IO38 | 43 | KISO_3 | oddělovací relé K_ISO3 |
| IO39 | 44 | BTN2 | tlačítko SW4 u svorek, pull-down 100 kΩ, aktivní v H |
| IO40 | 45 | KISO_2 | oddělovací relé K_ISO2 |
| IO41 | 47 | DISP_DC | |
| IO42 | 48 | KISO_1 | oddělovací relé K_ISO1 |
| IO43 / IO44 | 49 / 50 | DISP_RST / DISP_BL | piny UART0, proto konzole přes USB-CDC; výpis ROM na IO43 při startu jen několikrát resetuje displej, nevadí to |
| IO45 | 51 | KBAT_1 | relé K_BAT1. Strapping pin (napětí VDD_SPI): při resetu musí být v L, drží ho pull-down R_BAT_PD1 10 kΩ |
| IO47 | 37 | EN_BOOST | zapnutí 24 V |
| IO48 | 36 | FREQ_IN | výstup LC oscilátoru → PCNT |

- Nezapojené: IO15 (pin 21), IO46 (pin 52, strapping pin) a IO26 (pin 28), nejsou vyvedené na konektor. Pin 28 (SPICS1) je u FN8 volný, verze s PSRAM ho používají pro PSRAM. Piny 30–35 (IO27–IO32) používá flash uvnitř pouzdra.
- IO39–IO42 jsou zároveň piny JTAG. Ladí se přes USB (USB-Serial-JTAG), takže je firmware může používat jako běžné GPIO.
- Všechny výstupy pro relé a spínače mají pull-down, takže po zapnutí je vše rozepnuté. Relé a spínače mají 10 kΩ, povolení multiplexeru (MUX_EN) 100 kΩ: IO5 nemá při resetu žádný vnitřní pull-up ani pull-down a TMUX1108 nemá vnitřní pull-down na EN.

## ESP32-S3FN8 – napájení, krystal a anténa

Zapojení podle *ESP32-S3 Hardware Design Guidelines* (Espressif):
- **VDD3P3 (piny 2, 3, napájení vysílače):** z +3V3 přes L_VDD 2,0 nH, za ní C2 100 nF + C_VDD2 1 µF. Před L_VDD je C24 10 µF (vstup napájení čipu podle Espressifu), na +3V3 u LDO je C15 10 µF.
- **VDDA (55, 56):** C_VDDA1 1 µF + C_VDDA2 10 nF. **VDD3P3_RTC (20):** C_RTC 100 nF. **VDD3P3_CPU (46):** C_CPU 100 nF. **VDD_SPI (29, napájí flash):** C_SPI1 100 nF + C_SPI2 1 µF. Napětí VDD_SPI je 3,3 V, protože IO45 je při startu v L.
- **CHIP_PU:** R9 10 kΩ na +3V3 a C8 1 µF na GND (zpožděný start po zapnutí).
- **Krystal 40 MHz** X1 (YXC X322540MPB4SI, 3225) s kondenzátory C_X1/C_X2 22 pF a cívkou L_XTAL 24 nH v sérii s XTAL_P. Hodnoty kondenzátorů se při oživení doladí podle naměřené odchylky kmitočtu.
- **RF:** LNA_IN (pin 1) → C_RF1 1,5 pF na GND → L_RF 2,0 nH → C_RF2 1,5 pF na GND (přizpůsobení k 50 Ω podle Espressifu) → R_ANT 0 Ω → anténa. Pozice C_ANT1/C_ANT2 (π-článek) jsou na DPS, ale neosazují se; slouží k doladění antény síťovým analyzátorem.
- **Anténa:** meandrovaná anténa typu inverted-F podle TI AN043 (2,4 GHz) vyleptaná na horní vrstvě u horního okraje desky. Uzemňovací rameno je spojené se zemí prokovem; EasyEDA to v DRC hlásí jako zkrat RF_ANT ↔ GND (záměrné, jediné nové hlášení).

**Oddělení vf od zbytku desky:**
- Pod anténou a kolem ní není měď v žádné vrstvě (výřez 16,7 × 6,5 mm až k okraji desky), podél okraje výřezu je řada zemních prokovů.
- RF spoj od pinu 1 k anténě má ≈ 8 mm, vede jen po horní vrstvě nad souvislou zemí; zemní plošky kondenzátorů mají každá vlastní prokov a podél spoje je zemní „plot“ z prokovů.
- Pod čipem, RF větví a krystalem nevedou ve spodní vrstvě žádné signály, je tam souvislá zem. Středová ploška čipu má 9 prokovů do spodní zemní vrstvy.
- Krystal je hned vedle čipu (≈ 5 mm od vývodů), spoje XTAL jsou krátké a nekříží je žádný jiný signál.
- Analogové jádro (ADS1220, REF5025, TMUX1108, OPA2333) je ≈ 20 mm pod čipem a ≈ 30 mm od antény. Wi-Fi je při měření vypnutá (viz [firmware.md](firmware.md)).

**Anténa bez doladění:**
- Anténa podle AN043 má podle TI poměr stojatých vln < 2 v celém pásmu 2,4 GHz a pásmo má rezervu. Espressif ji používá na svých modulech bez doladění pro každou desku.
- Na této desce rezonanci trochu sníží tloušťka 1,6 mm (model TI počítá s 1 mm), krabička a velká zemní plocha. Nejspíš skončí u spodního okraje pásma.
- Ztráta nepřizpůsobením: při −10 dB ≈ 0,5 dB, při −6 dB ≈ 1,3 dB, při −3 dB ≈ 3 dB (≈ o 30 % menší dosah ve volném prostoru). Pro přenos výsledků v místnosti nebo vedlejší místnosti to nevadí.
- Víc než doladění rozhoduje okolí: nylonový šroub v pravém horním rohu, žádný kov (článek, displej) u antény, pár mm vzduchu ke stěně krabičky, žádná kovová krabička.

**Doladění antény (po výrobě, jen když je dosah slabý):**
- Ladicí π-článek: C_ANT1 (RF_50 → GND, paralelně s C_RF2), pozice R_ANT v sérii (místo 0 Ω jde osadit cívku nebo kondenzátor 0402) a C_ANT2 (RF_ANT → GND u antény). Přizpůsobení čipu (C_RF1, L_RF, C_RF2) zůstává podle Espressifu.
- **Se síťovým analyzátorem** do 2,5 GHz (NanoVNA V2, LiteVNA; původní NanoVNA-H nestačí):
  1. Ladit v hotové krabičce s článkem a displejem.
  2. Odpájet R_ANT. Tenký koax: střed na plošku R_ANT na straně antény, stínění na zemní plošku C_ANT2. Kabel vést kolmo od antény.
  3. Kalibrovat analyzátor na konci jeho kabelu a zpoždění přídavného koaxu odečíst (otevřený konec koaxu = jeden bod ve Smithově diagramu).
  4. Měřit S11 v rozsahu 2,3–2,6 GHz. Cíl: lepší než −10 dB v celém pásmu 2,400–2,484 GHz. Když to platí, vrátit R_ANT 0 Ω.
  5. Jinak odečíst impedanci při 2,44 GHz a navrhnout přizpůsobení (C_ANT2 + díl na místě R_ANT, nebo díl na místě R_ANT + C_ANT1). Typicky desetiny až jednotky pF a jednotky nH, vf díly 0402 (např. Murata).
  6. Ověření: dočasně odpájet L_RF a C_RF2, změřit z uzlu RF_50 (to je zátěž, kterou vidí čip), pak je vrátit.
  - Když rezonance vyjde hluboko pod pásmem, krajní možnost je zkrátit konec antény skalpelem (kmitočet stoupne), po malých krocích a s měřením.
- **Bez analyzátoru (hrubě):** deska na pevném místě pár metrů od hotspotu telefonu, firmware průměruje RSSI ze ≈ 100 měření; porovnat s vývojovou deskou ESP32-S3 na stejném místě. Do ≈ 3 dB horší = nechat. Jinak zkoušet malé kondenzátory na C_ANT2 a nechat ten s nejlepším RSSI (údaje kolísají o 2–3 dB).
- Nejdřív změřit odchylku kmitočtu krystalu; velká odchylka zhoršuje Wi-Fi také.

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

Adresa 000 už není „nic“. Klidový stav je MUX_EN = 0 (drží ho i R_MUX_PD 100 kΩ, než firmware nastaví IO5), otevřený kanál je S6 nebo S8.

**Měření odporu:**
- `TEST_2V5` (buffer reference) → R_ref → MEASURE_HIGH → svorka T1 → součástka → T2 → GND.
- U = U_t · R_x / (R_ref + R_x), takže R_x = R_ref · U / (U_t − U), vše vůči stejné referenci (U_t = TEST_2V5 ≈ 2,5 V).
- R_on multiplexeru je nad měřicím bodem, takže patří do R_ref (kalibruje se jako R_ref,ef = R_ref + R_on). Kontakty relé a patice jsou pod měřicím bodem, v sérii s R_x, a odečítají se nulováním se zkratem.
- Na rozsahu 10 MΩ se navíc odečítá svod naměřený s otevřenými svorkami (viz [firmware.md](firmware.md)).

**Buzení báze/hradla:**
- IO4 PWM → 10 kΩ / 1 µF → OPA2333 (B) sledovač (`BASE_DRV`, zpětně i na IO8) → R_B3 1 kΩ 0,1 % → CORE_3 → relé K_ISO3 → T3.
- NPN: I_B = (U_DRV − U_AIN3) / 1 kΩ (proud do báze). PNP: I_B = (U_AIN3 − U_DRV) / 1 kΩ (proud z báze) a přes R_ref teče proud emitoru, takže I_C = I_E − I_B. U_DRV se kalibruje přes AIN3 při rozepnutém K_ISO3.
- Maximální proud hradla ≈ 2,4 mA (napájení 3,3 V, OPA2333 dá nejvýš ≈ 5 mA).

## 24V modul (list 4)

- K2 v klidu: `MSR_1` (T1) → MEASURE_HIGH (3,3V jádro), `MSR_2` (T2) → GND.
- K2 sepnuto: `MSR_1` → `MSR_HI_1` (výstup zdroje proudu + dělič), `MSR_2` → GND.
- Zdroj proudu: +24 V → LM317L → R18 220 Ω → ADJ = `MSR_HI_1`, I ≈ 1,25 V / 220 Ω + I_ADJ ≈ **5,7 mA**. Napětí naprázdno je ≈ 20–22 V (podle úbytku LM317L), proud drží s rezervou do ≈ 18 V na součástce.
- D4 1N4148W z výstupu (OUT) na vstup (IN) LM317L: když je výstup výš než vstup (např. při vypnutém step-upu), proud teče diodou a ne závěrně přes regulátor.
- Dělič R10 100k / R8 10k (0,1 %) → AIN2. Proud součástkou: I_DUT = I_zdroj − U / 110 kΩ.

## LC oscilátor (list 5)

- TLV3201:
  - IN+ (`OSC_P`) je nastavený na 1,65 V přes R6/R7 100k a má kladnou zpětnou vazbu R15 100k z výstupu.
  - Rezonanční obvod (`LC_NODE`) je připojený přes C17 1 µF.
  - IN− (`OSC_N`) je střední hodnota přes R28/C18.
- Obvod: L2 22 µH ‖ C20 1 nF C0G 1 % → f₀ ≈ 1,07 MHz.
- Blokování: C25 100 nF přímo u napájecího pinu 5 TLV3201.
- Kalibrace: C21 1 nF 1 % připojí Q_CCAL (IO36).
- Měřená součástka se připojí paralelně přes kanál S7: LC_NODE → MEASURE_HIGH → K2 (klid) → K_ISO1 → T1.
- Oscilátor nejde použít jako kmitočtoměr pro vnější signál: L2 vnější signál zkratuje.

## Svorky, ochrana a relé (listy 6, 7)

**Relé HFD3/3-SR** (2× přepínací kontakt, cívka 3 V z VBAT, spínač 2N7002K, ochranná dioda 1N4148W):

| Relé | GPIO | V klidu | Sepnuto |
|---|---|---|---|
| K_ISO1 | IO42 | T1 → snímání + vybíjení | T1 → MSR_1 (oba póly v sérii) |
| K_ISO2 | IO40 | T2 → snímání + vybíjení | T2 → MSR_2 |
| K_ISO3 | IO38 | T3 → snímání + vybíjení | T3 → CORE_3 (báze/hradlo, AIN3) |
| K_BAT1 | IO45 | rozpojeno | T1 → zátěž (AO3400A + 1 Ω) |
| K2 | IO18 | T1 → měřicí jádro 2,5 V | T1 → 24V zdroj proudu |

K_ISO jsou přepínací: když je svorka připojená k jádru, snímací dělič a vybíjení jsou od ní odpojené.

**Ochrana každé svorky (v klidu):**
- Snímání: svorka → PTC → 5 × 100 kΩ 0,1 % → odbočka → 3 × 1 kΩ 0,1 % → GND (1 : 168).
- Odbočka → 2 × 4,7 kΩ → ADC ESP32. Na ADC vstupu je 10 nF a BAT54S omezí napětí na 0–3,3 V.
- Vybíjení: 6 × 100 kΩ → GND.

**Zátěž baterie:**
- K_BAT1 → AO3400A → R_SENSE 1 Ω → GND. Napětí ISENSE_1 se pro AIN1 odebírá samostatným spojem přímo z plošky R_SENSE1 (Kelvinovo připojení), ne ze silového spoje.
- Vývod 3 K_BAT1 (rozpínací kontakt, v klidu spojený s T1) má vlastní síť KBAT_NC_1 ve třídě HV.
- Hradlo: PWM (IO35) → 10 kΩ / 100 nF → 100 Ω, pull-down 100 kΩ (max ≈ 3 V na hradle).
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
- Tělo patice má 32,6 × 14,9 mm a na straně páky přesahuje krajní sloupec vývodů o 10,54 mm (na druhé straně o 6,82 mm). Na horním potisku je obrys skutečného těla.
- **Páka musí být vpravo**, u relé K_BAT1 (na potisku „paka“). Obráceně by tělo zasahovalo do svorkovnice J3.
- Otvory pro vývody mají 1,0 mm (plošky 1,6 mm), mezera mezi ploškami sousedních pinů je 0,94 mm.

**Role svorek:**
- T1 (K) = kolektor / drain / anoda / plus
- T2 (A) = emitor / source / katoda / minus
- T3 = báze / hradlo

## Šroubovací svorkovnice J3 (KF301-5.0-3P, osadí JLC)

- 3 × 5 mm, 250 V, na levém okraji desky, vodiče vedou ven z desky. Tělo přesahuje okraj o 0,4 mm, aby se vedle něj vešla patice ZIF.
- Paralelně k T1 / T2 / T3 (shora dolů). Na horním potisku je jen „T1“ (T2 a T3 by zakrylo tělo patice), na spodním potisku „T1 / T2 / T3“.
- Pro měřicí hroty a pro součástky, které se nevejdou do patice.

## Tlačítka

| Tlačítko | Signál | Funkce |
|---|---|---|
| SW2 (u svorek) | IO0, BTN1 | uživatelské tlačítko; s RESET režim nahrávání (BOOT) |
| SW4 (u svorek) | IO39, BTN2 | uživatelské tlačítko, aktivní v H |
| SW3 (horní okraj) | EN | RESET |
| SW1 (horní okraj) | EN LDO | vypínač |

## Konektor displeje (J_DISP, 1×8, 2,54 mm)

| Pin | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| Signál | GND | 3V3 | SCK/SCL (IO33) | MOSI/SDA (IO34) | RST (IO43) | DC (IO41) | CS (IO37) | BL (IO44) |

- Pořadí odpovídá běžným SPI TFT modulům (ST7735/ST7789).
- 4pinový I²C OLED (GND, VCC, SCL, SDA) se zasune do pinů 1–4; na SCL/SDA jsou pull-upy 10 kΩ.
- Moduly s jiným pořadím pinů je potřeba připojit kabelem.

## Rozložení DPS

- **Horní pás:** napájení (USB-C, TP4056, MT3608, AP2112K) vlevo, ESP32-S3FN8 s krystalem vpravo. Anténa na DPS je u horního okraje (x ≈ 76–93 mm), pod ní není měď v žádné vrstvě. Vypínač SW1 a konektor článku míří ven přes horní okraj.
- **Vlevo:** vysokonapěťová zóna (3 ochranné buňky, patice ZIF J2, svorkovnice J3). V této zóně není zemní polygon v žádné vrstvě.
- **Sloupec relé** (x ≈ 45,5 mm) je hranice. Kontakty relé míří do vysokonapěťové zóny, cívky do nízkonapěťové.
- **Vpravo:** budiče, ADS1220/REF5025/TMUX1108, LC oscilátor, K2 + 24 V, zátěž baterie, konektor displeje. Tlačítka BTN1/BTN2 u dolního okraje vedle svorek.
- 4 montážní otvory M3 (Ø 3,2 mm) v rozích.

**Třídy sítí (návrhová pravidla):**

| Třída | Sítě | Spoj | Izolační mezera | Prokov |
|---|---|---|---|---|
| HV | TERM_n, SNS_n, KBAT_NC_1 | 0,6 mm | 2,0 mm | 1,2 / 0,6 |
| HVM | KISO_M_n, KBAT_M_1 (uzly rozpojených kontaktů) | 0,4 mm | 1,5 mm | 1,0 / 0,5 |
| HVC | uzly děliče/vybíjení, PTC | 0,4 mm | 1,0 mm | 1,0 / 0,5 |
| POWER | VBAT, VBUS_5V, ISENSE_1, BAT_1, MSR_2, U5_1 | 0,5 mm | 0,2 mm | 0,8 / 0,4 |
| SUPPLY | +3V3, GND | 0,2 mm (+3V3 0,3 mm) | 0,15 mm | 0,6 / 0,3 |
| Default | signály | 0,2 mm | 0,15 mm | 0,6 / 0,3 |

Zemní polygony na obou vrstvách, spodní vrstva je téměř souvislá zem, prošívací prokovy po ≈ 4 mm. U HV plošek relé a u J3.1 má polygon výřezy, takže od HV mědi je ≥ 2,5 mm.

**Potisk:** označení C_ANT1, C_ANT2, R_ANT, L_VDD, L_XTAL, C_RF1, C_RF2, C_VDD2, C_VDDA1, C_VDDA2, C25, C_ADC_1 a RPD_1 jsou skrytá, protože vedle součástek není volné místo. Jejich polohu ukazuje EasyEDA (nebo `easyeda/pcb.svg`).
