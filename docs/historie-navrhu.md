# Historie změn návrhu (EasyEDA Standard, projekt `maturitni_projekt`)

Záloha stavu před opravami: projekt `maturitni_projekt záloha`. Aktuální rozsahy a přesnost jsou v [funkce.md](funkce.md), kontrola vyrobitelnosti v [vyroba.md](vyroba.md).

## 13. kolo (10. 12. 2026) – opravy po kontrole desky před objednáním

Pět nezávislých kontrol (zapojení, rozvržení a výroba, osazení a kusovník, mechanika, bezpečnost VN). Každé nalezené hlášení bylo ověřeno proti `pcb.json`, netlistu nebo datasheetu, falešná hlášení vypadla. Měřicí obvody a jejich přesnost se nezměnily. Schéma i DPS uložené, „Import Changes“ nehlásí žádnou změnu sítí.

**Musí se opravit (opraveno)**
- **Vývod 3 relé K_BAT1** je rozpínací kontakt, v klidu spojený s TERM_1. Neměl síť, takže ho DRC nehlídalo, a zemní polygon k němu měl 0,2 mm (až 400 V přes 0,2 mm). Teď má síť KBAT_NC_1 ve třídě HV a polygon je od něj ≥ 2,5 mm. Dřívější „výjimka 1,74 mm“ v dokumentaci byla chybná.
- **Středová ploška U8:** vedle 9 prokovů footprintu tam bylo 9 prokovů desky v jiné mřížce, jeden pár splýval a 8 se překrývalo (otvor přes otvor). Prokovy desky smazány, nejmenší vzdálenost otvor–otvor je teď 0,462 mm.
- **Patice J2** měla zapnuté „Add into BOM“ s číslem „DS1044-140G“, JLC by hledal díl. Vypnuto.
- **PTC_1–3** (C3760583) má JLC 0 ks: pájí se ručně, „Add into BOM“ vypnuté.

**Schéma**
- List 1: ochrana USB – U11 USBLC6-2SC6 (C7519) na D+/D− a VBUS, D5 SMF5.0A (C151296) na VBUS; C23 10 µF (C15850) na vstupu AP2112K (dřív nejbližší kondenzátor 22 mm daleko).
- List 2: R32/R33 22 Ω (C25092) v sérii s D+/D− (sítě USB_DP_ESP/USB_DN_ESP na straně ESP32); R31 10 kΩ pull-up na BOOT (spoj vede ≈ 146 mm podél okraje); C24 10 µF před L_VDD (doporučení Espressifu, dřív nejbližší 26 mm); LED1 přejmenována na NCD0805R1 (skutečný díl C84256).
- List 4: D4 1N4148W (C7420318) z OUT na IN LM317L, aby regulátor nedostal závěrné napětí.
- List 5: C25 100 nF (C1525) přímo u napájení TLV3201 (C19 je 7,8 mm a 2 prokovy daleko a nemá kam se posunout).
- List 6: síť KBAT_NC_1, smazané zbytky starých spojů MEASURE_HIGH/GND u J2, poznámka „VN se nikdy nespíná: K_ISO jen při |U| ≤ 0,2 V (nejdřív K_ISO2), K_BAT jen ≤ 15 V“ místo starého pravidla 3 V.

**DPS**
- Nová třída HVM (1,5 mm) pro uzly rozpojených kontaktů KISO_M_n a KBAT_M_1 (dřív v HVC s 1,0 mm).
- Výřezy zemního polygonu u HV plošek relé (horní vrstva) a u J3.1 (obě vrstvy): HV ↔ polygon ≥ 2,5 mm na horní a ≥ 3,0 mm na spodní vrstvě (IPC pro holou měď).
- Otvory patice J2 0,9 → 1,0 mm (rozměr vývodů není v datasheetu jistý), ploška 1,6 mm, mezikruží 0,30 mm.
- Step-up: D2 a C13 otočené o 180°, smyčka SW → D2 → C13 → GND je kratší.
- Q_LOAD1: měděná plocha 2,2 × 3,2 mm na drainu (BAT_1). TP4056: 4 prokovy ve středové plošce. Kelvinovo připojení ISENSE_1 přímo z plošky R_SENSE1.
- Spoje sítí třídy POWER 0,5 mm a prokovy 0,8/0,4 mm; přetrasované +24V, MSR_2 a BAT_1; 11 nových zemních prošívacích prokovů.
- Nové díly: U11 a D5 u USB-C, R32/R33 u U8, C23 u U10, C24 u L_VDD, C25 u U6, D4 u U9, R31 u dolního okraje.
- Potisk: 10 označení, která se překrývala (hlavně kolem U8), posunutá; označení nových dílů mimo plošky a prokovy; označení RF dílů (C_ANT1/2, R_ANT, L_VDD, L_XTAL, C_RF1/2, C_VDD2, C_VDDA1/2) a C25 skrytá (není místo); „páka“ (patkové písmo) → „paka“ (čárové písmo, JLC ho vytiskne); LED1: odstraněna zavádějící čárka, katodu ukazuje zkosení (ploška 1, GND); popisek „PWR“ přesunut pod SW1 (ležel pod novým U11).

**Ověřeno**
- 0 ratsnest ve všech 152 sítích. Netlist proti 12. kolu: jen nové díly, KBAT_NC_1, D4_1 (U9 OUT, R18) a USB_DP_ESP/USB_DN_ESP (U8).
- DRC 145 se stejnými kategoriemi jako dřív (ploška–ploška 70, spoj–ploška 55, spoj–spoj 14, prokov–ploška 4, spoj–prokov 2), žádné nové hlášení.
- Mezery: nejmenší 0,153 mm, otvor prokovu → cizí měď 0,31 mm, otvor–otvor 0,462 mm, měď → okraj 0,40 mm. Žádné označení na plošce ani na jiném textu.
- Kusovník 188 součástek, 60 druhů. Rozšířených dílů osazovaných JLC 29 (≈ 89 USD za podavače).
- Žádná kolize těl součástek (190 dílů) a žádná ploška pod tělem jiné součástky.
- Sklad JLC (10. 12. večer): všech 58 dílů je skladem alespoň 10× víc, než je potřeba.

**Po 13. kole (10. 12. 2026) – ověřeno a zapsáno**
- Programování: všechny podmínky pro nahrání přes USB jsou splněné, záložní UART0 je na J_DISP. Postup prvního nahrání je ve [firmware.md](firmware.md), kapitola 5.
- Paměť: 8 MB flash stačí, omezením je 512 kB RAM bez PSRAM ([firmware.md](firmware.md), kapitola 6).
- Anténa: očekávání bez doladění a postup doladění jsou v [hardware.md](hardware.md).
- Páka patice ZIF nezasáhne relé K_BAT1 (podle výkresu CONNFLY), podrobnosti v [vyroba.md](vyroba.md).
- Objednávka: v pokladně JLC 10. 12. zboží $151,29. Kvůli clu 3 € platnému od 1. 7. 2026 je výhodnější doprava DDP než IOSS; kupóny a další úspory jsou ve [vyroba.md](vyroba.md).

**Neopraveno (vědomě)**
- C16 (REF_NR u REF5025) zůstává dál od reference, vedle U3 není místo.
- RF spoj k anténě má ≈ 67 Ω místo 50 Ω: je krátký (≈ 8 mm) a na DPS jsou plošky π-článku C_ANT1/C_ANT2 pro doladění.
- Můstky masky u U8 a USB-C ≈ 0,1 mm: objednat zelenou masku.
- Prokov u U2.3 se s ploškou překrývá o 0,06 mm (stejná síť), nechán.

## 12. kolo (9. 12. 2026) – patice ZIF podle skutečných rozměrů

Patice CONNFLY DS1044-140G má tělo 32,6 × 14,9 mm (od krajního sloupce vývodů 6,82 mm, na straně páky 10,54 mm). Footprint DIP-14 ho nezobrazoval a na původním místě tělo zasahovalo do svorkovnice J3 a k montážnímu otvoru M3. Zapojení se nezměnilo.
- J2 posunuta o +3,5 mm (vývody x = 14,88–30,12 mm), páka vpravo ke K_BAT1. Tělo zabírá x = 8,06–40,66 mm, y = 83,55–98,45 mm.
- J3 posunuta o −1,0 mm (vývody x = 3,3 mm), tělo přesahuje levý okraj o 0,4 mm. Mezera mezi tělem J3 a tělem patice je 0,76 mm, mezi tělem patice a hlavou šroubu M3 ≈ 1,8 mm.
- K_BAT1 posunuto o +1,0 mm, mezera mezi tělem patice a ploškami relé 0,64 mm. Spoje VBAT, KBAT_M_1, KBAT_D_1 a BAT_1 dál končí uvnitř plošek.
- Spoje TERM_1/2/3 pod paticí nakreslené znovu se stejnou vzájemnou geometrií, spoje k J3 prodloužené. TERM_2 vede k pinu 1 zprava, aby zůstalo ≥ 2 mm od TERM_3.
- Potisk: obrys skutečného těla patice s popiskem „páka“, popisky sloupců patice posunuté s ní. T1–T3 jsou i na spodním potisku (T2 a T3 na horní straně zakryje tělo patice). Označení K_BAT1 přesunuto do obrysu relé.
- Ověřeno: 0 ratsnest, DRC 145 se stejným seznamem hlášení jako před změnou (žádné nové).

### Doplněk (10. 12. 2026) – pull-down na MUX_EN

Kontrola nezávislé revize proti netlistu našla jedinou mezeru: vstup EN multiplexeru TMUX1108 neměl pull-down. IO5 nemá při resetu vnitřní pull-up ani pull-down a TMUX1108 nemá vnitřní pull-down na logických vstupech, takže EN při startu plaval. Škodu to nedělalo (multiplexer je za rozepnutými relé K_ISO), ale TI pull-down doporučuje.
- Schéma list 3: R_MUX_PD 100 kΩ 1 % 0805 (C149504, stejný díl jako R_BTN2, RPD_1, R23–R27) z MUX_EN na GND.
- DPS: R_MUX_PD vedle spoje MUX_EN na (61,5; 28,5) mm, ploška GND na horní zemní ploše, MUX_EN krátkým spojem 0,2 mm na existující spoj.
- Ověřeno: 0 ratsnest, DRC 145 se stejným seznamem hlášení. Kusovník 179 součástek, 57 druhů (nový druh nepřibyl).
- Ostatní body revize (cesta 20 V přes AIN2, Q_LOAD AO3400A, krystal s 24 nH, pull-downy relé, GPIO45, Form-C K_ISO a seznam z 2. 12.) netlist potvrdil jako vyřešené.

## 11. kolo (9. 12. 2026) – ESP32-S3 jako čip, anténa na DPS

Cíl: celou desku kromě patice ZIF osadí JLCPCB v Economic PCBA. Moduly ESP32-S3 jsou u JLC „Standard Only“, samotný čip ne. Schéma (listy 2 a 3) i DPS uložené, „Update PCB“ proveden, 178 součástek.

**Schéma (list 2)**
- U8: modul ESP32-S3-WROOM-1-N8 → čip **ESP32-S3FN8** (C2913196, QFN-56 7 × 7 mm, 8 MB flash v pouzdře).
- Okolí čipu podle *ESP32-S3 Hardware Design Guidelines*:
  - VDD3P3: L_VDD 2,0 nH + C2 100 nF + C_VDD2 1 µF; VDDA: C_VDDA1 1 µF + C_VDDA2 10 nF; VDD3P3_RTC: C_RTC 100 nF; VDD3P3_CPU: C_CPU 100 nF; VDD_SPI: C_SPI1 100 nF + C_SPI2 1 µF (blokovací kondenzátory 0402).
  - CHIP_PU: R9 10 kΩ + C8 1 µF (beze změny).
  - Krystal 40 MHz X1 (C9010) s C_X1/C_X2 22 pF, L_XTAL 24 nH v sérii s XTAL_P.
  - RF: C_RF1 1,5 pF – L_RF 2,0 nH – C_RF2 1,5 pF, R_ANT 0 Ω, neosazený π-článek C_ANT1/C_ANT2 pro doladění antény.
- GPIO přeřazená tak, aby se vývody čipu daly na DPS vyvést bez křížení. Platná mapa je v [hardware.md](hardware.md). Pravidla zůstala:
  - vstupy ADC (ADC_1–3, VBAT_SENSE, VBUS_DET, BASE_DRV) na ADC1 (IO1–IO9),
  - IO45 (strapping pin, napětí VDD_SPI) budí relé K_BAT1 a má pull-down, takže je při startu v L,
  - na IO43 (U0TXD, při startu výpis ROM) je jen reset displeje, ne relé,
  - nezapojené zůstávají IO15 a IO46.
- Opravené poznámky na listech 2 a 3 (IO7 = VBUS_DET, PWM_B na IO4, BASE_DRV na IO8).

**DPS**
- U8 na (86,4; 18,0) mm, otočený o 270°. Krystal vpravo od čipu, RF větev svisle nad pinem 1, blokovací kondenzátory u napájecích pinů (C_RTC je kvůli místu ≈ 6 mm od pinu 20).
- Anténa: meandrovaná inverted-F podle TI AN043 na horní vrstvě u horního okraje (napájecí bod 90,4; 6,2 mm), uzemňovací rameno s prokovem. Výřez mědi v obou vrstvách x = 76,5–93,2 mm, y = 0–6,45 mm, podél jeho okraje řada zemních prokovů.
- RF spoj ≈ 8 mm jen po horní vrstvě, zemní prokov u každé zemní plošky RF dílů a „plot“ z prokovů podél spoje.
- Spodní vrstva pod čipem, RF větví a krystalem je bez signálů (souvislá zem), středová ploška čipu má 9 prokovů.
- Všech 37 sítí kolem MCU přetrasováno: vlastní router (PathFinder) + ručně schodiště prokovů pro SPI ADS1220 (piny 15–19) a sběrnice displeje/relé vpravo jen po horní vrstvě. Cloudový autorouter EasyEDA se nepoužil (smazal by ruční spoje).
- Opravy nalezené při kontrole:
  - R9 otočen o 180°: změna schématu prohodila sítě jeho plošek a EasyEDA přejmenovala připojené spoje (vznikl zkrat +3V3 ↔ ESP_EN). Spoje vráceny na původní sítě.
  - Smazány zbytky po přesunutém C2 (zemní spoj a prokov v cestě ESP_EN).
  - +3V3: spoje, které dřív vedly přes modul, nahrazeny – blokovací kondenzátory u pinů 46/55/56 jsou napojené na +3V3 u J_DISP po pravém okraji, C3 a C_RTC na přívod k L_VDD.
  - GND: 4 zemní ostrůvky (U3/C5/C6, C4, C_RTC, C8) připojené prošívacími prokovy a krátkým zemním spojem.
  - Potisk „BTN2 IO46“ → „BTN2 IO39“.

**Ověřeno**
- EasyEDA nehlásí žádný nepropojený spoj (0 ratsnest ve všech 148 sítích).
- Mezery mezi spoji, prokovy a ploškami v oblasti MCU ≥ 0,15 mm (skript).
- GND tvoří s polygony jednu síť (skript nad výplní polygonů).
- DRC 145 = 144 dřívějších + 1 záměrné hlášení antény (RF_ANT ↔ GND).
- Nové díly skladem u JLC (9. 12.): ESP32-S3FN8 6 123 ks, krystal 24 249 ks, ostatní desítky tisíc. Cena: +5 rozšířených dílů (≈ +15 USD poplatků), odpadá nákup a ruční pájení modulu.

## 10. kolo (9. 12. 2026) – osazení u JLCPCB a sklad

- **BAT:** JST S2B-PH-SM4-TB (C295747) je u JLC vyprodaný (5 → 0 ks). Nahrazen konektorem LXWCONN PH2.0mm-2P-WT (C53055418, 11 617 ks, Economic). Footprint z knihovny EasyEDA: signálové plošky ±1,00 mm, 1,0 × 3,5 mm (dříve 3,8 mm), posun o 0,08 mm; montážní plošky ±3,35 mm. Zapojení pinů stejné (1 = VBAT, 2 = GND). Po „Update PCB“: spoje končí uvnitř nových plošek, DRC 144 (žádné hlášení u BAT), všech 99 zemních plošek v jedné síti.
- **J3** svorkovnici osadí JLC (THT v Economic PCBA, C474882 skladem).
- **PTC_1–3:** u JLC 0 ks; stejný díl jde u JLC předobjednat (≈ 27 dní, min. 30 ks). Rovnocenná náhrada skladem není.
- **U8 ESP32-S3:** všechny moduly ESP32-S3 jsou u JLC „Standard Only“ (nebo nejsou skladem). V Economic PCBA by šel jen samotný čip ESP32-S3FN8 (8 MB flash v pouzdře) s krystalem, anténou a RF přizpůsobením přímo na desce. V 10. kole beze změny, provedeno v 11. kole.
- **J2** patice ZIF zůstává ručně (JLC ji nemá).
- Kontrola skladu všech 48 druhů: tabulka v [seznamSoucastek.md](seznamSoucastek.md).

## 9. kolo (6. 12. 2026) – rozsah 10 MΩ a funkce jen ve firmwaru

Schéma i DPS uložené, „Update PCB“ proveden, 162 součástek.
- Dialog „Update PCB“ hlásil i „nahradit D2 / Q_LOAD1 / U4“. Příčina: schéma a DPS odkazují na různé kopie stejného footprintu v knihovně. Před i po kontrole: stejný díl LCSC, stejné polohy plošek i sítě, nic se nepohnulo.

**Hardware: referenční rezistor 10 MΩ**
- R30 = 10 MΩ 1 % 0603, UNI-ROYAL 0603WAF1005T5E (C7250, základní díl JLC → bez poplatku).
- Zapojení TEST_2V5 → R30 → TMUX1108 **S1 (pin 4)**, síť REF_10M (návěští na listu 3).
- Místo plánovaného S6 je použit S1, protože strana S6 u U7 je ve schématu obklopená vodiči +3V3/GND/LC_NODE. Elektricky je to stejné. S6 a S8 zůstávají volné (otevřené kanály).
- Mapa kanálů multiplexeru je v [hardware.md](hardware.md). Adresa 000 už není „nic“.

**DPS**
- R30 na (61,26; 53,75) mm, 0°, horní strana, pod R4/R5 (ploška 1 TEST_2V5 vlevo, ploška 2 REF_10M vpravo).
- REF_10M: spoj 0,2 mm na horní vrstvě k U7 pin 4, ≈ 7,4 mm.
- TEST_2V5: spoj 1,4 mm na horní vrstvě k existujícímu prokovu TEST_2V5 na (60,50; 52,38).
- Popisek „R30“ svisle pod součástkou, mezi popisky R_ISO_PD2 a L2.
- Ověřeno: DRC 144 (stejná přijatá hlášení, žádné se netýká R30 ani nových spojů); všech 99 zemních plošek v jedné síti; nové spoje mají mezeru ≥ 0,15 mm (nejtěsněji +0,04 mm k zemnímu prokovu).

**Funkce jen ve firmwaru** (ESR, kondenzátory 10–100 mF, Vloss, cívky od ~1–2 H, IGBT, rychlý režim): postupy a bezpečnostní pravidla v [firmware.md](firmware.md).

**„Možná“ – neprovedeno**
- Kmitočtoměr (T1 → TLV3201 → PCNT) nejde bez nového hardwaru:
  - vstup komparátoru je na referenčním obvodu: L2 22 µH z LC_NODE na GND zkratuje každý vnější signál pod MHz,
  - OSC_N je střídavě uzemněný kondenzátorem C18,
  - není volné GPIO ani vstup ADC pro samostatný vstupní obvod.
- Buzení hradla tyristoru jako u T7 (6–10 mA):
  - Dnes dostane hradlo ≈ 2,4 mA: (3,3 V − U_GK) / R_B3 1 kΩ.
  - Sledovač s NPN nepomůže: ztratí 0,7 V z 3,3 V a neumí odebírat proud pro bázi PNP.
  - Jediná levná změna je R_B3 1 kΩ → 470 Ω: ≈ 4 mA (OPA2333 má limit ≈ 5 mA a jeho výstup při tom proudu klesá). Rozlišení proudu báze by se ale zhoršilo ≈ 2× (≈ 20 → 40 nA), což odporuje požadavku „bez ztráty přesnosti“. Nejspíš +3 USD (nový rozšířený díl 0,1 %).
  - Skutečných 10 mA by chtělo tranzistor spínaný z GPIO → rozšiřovač I/O.

## 8. kolo (6. 12. 2026) – svorky jako T7, svorkovnice pro hroty, ovládání na okraji

Schéma i DPS uložené, „Update PCB“ proveden, 161 součástek.

**Schéma**
- Patice ZIF-14 J2 přečíslovaná podle testeru T7 (K = T1, A = T2):

  | Řada (zleva doprava na desce) | Piny | Svorky |
  |---|---|---|
  | Horní | 7 6 5 4 3 2 1 | 1 2 3 1 2 3 2 |
  | Dolní | 8 9 10 11 12 13 14 | K K A 1 2 3 3 |

  - U_th MOSFETu: G+D na K, S na A.
- Přidána J3: KF301-5.0-3P (C474882, 250 V, 5 mm), pájí se ručně, paralelně k TERM_1/2/3.
  - J3 je pro měřicí hroty a vysoké napětí. Patice ZIF snese jen 50 V a protože je paralelně, vidí stejné napětí.
- Druhé uživatelské tlačítko: SW4 (stejné TS-1187A jako SW2) z IO46 (U8 pin 16, síť BTN2) na +3V3, pull-down R_BTN2 100k (kopie R27).
  - Firmware: aktivní v H.
  - IO46 je strapping pin. Při resetu nedržet BTN2 spolu s BOOT.

**DPS**
- SW1 (posuvný vypínač) otočen o 180°. Páčka přesahuje horní okraj asi o 1 mm, ovládá se otvorem ve stěně krabičky. Montážní plošky jsou 0,4 mm od okraje.
- Konektor článku BAT (JST-PH) otočen o 180°, otvor pro zástrčku míří k hornímu okraji a článek leží mimo desku.
- J3 na levém okraji (piny x = 4,3 mm, y = 80,7 / 85,7 / 90,7 = T1 / T2 / T3). Vodiče vedou ven (zkontrolováno ve 3D).
- Výřez polygonu ve vysokonapěťové zóně (obě vrstvy) prodloužen k levému okraji: (12,5; 32,5) – (44,2; 32,5) – (44,2; 99,8) – (−0,5; 99,8) – (−0,5; 77,6) – (12,5; 77,6). Zemní prošívací prokovy v něm odstraněny.
- SW2 (BTN1 = BOOT/IO0) a SW4 (BTN2 = IO46) u dolního okraje vedle svorek (x = 71 / 80 mm, y = 94,5 mm). R_BTN2 na (86; 94,5). SW3 RESET zůstává nahoře.
- Rozvod vysokého napětí:
  - Všechny spoje svorek 0,6 mm, prokovy svorek 1,2 / 0,6 mm.
  - Mezi řadami patice: sběrnice T1 na horní vrstvě (y = 90,3), T2 na spodní vrstvě (y = 91,7).
  - T3 na horní vrstvě: nad paticí (y = 84), svisle (x = 24,08) a pod paticí (y = 98) k J3.
  - Napájení: T1 z kmene x = 37,3 (prokov 37,3/83 a spodní spoj y = 83); T2 z K_ISO2 (spodní x = 30, prokov 30/79,5, horní do pinu 1); T3 z K_ISO3 (spodní x = 21,54, prokov 21,54/80).
- Přetrasováno vlastním bludišťovým routerem:
  - BOOT vede po horní vrstvě podél pravého okraje.
  - BTN2 opouští U8 pin 16 přes prokov.
  - Vývody ADC_3, ADC_CS a BASE_DRV pod U8 předělány.
  - PWM_1, +3V3, VBAT, PWR_EN a VBUS_5V obejdou SW1/BAT.
  - Nové zemní prokovy u SW2, R_BTN2, BAT a J_DISP; zemní propojka pro C5/C6.
- Potisk:
  - J3: „T1 / T2 / T3“.
  - Popis sloupců patice: „1 2 3 1 2 3 2 horni“ a „K K A 1 2 3 3 dolni“.
  - „BTN1 IO0“, „BTN2 IO46“, „PWR“ a „+“ u pinu 1 JST.
- Úklid označení součástek (po 8. kole):
  - Všech 161 označení přemístěno skriptem, cesty textu přepočítané a zkontrolované proti uloženým datům.
  - 159 viditelných, žádné se nepřekrývají: žádný text přes jiný text ani plošku, žádný přes tělo nebo obrys jiné součástky. Každé je u své součástky.
  - 2 skryté, protože vedle nich není volné místo: C_ADC_1 (stejná poloha jako C_ADC_2/3) a RPD_1 (mezi R_GATE1 a C_PWM1).
  - Text 1,09 mm (font 4,5), tah 0,15 mm, mezi sousedními popisky na řádku aspoň 1 mm.

**Ověřeno**
- Všechny signálové sítě propojené na 100 %, žádné visící spoje.
- GND: všech 99 plošek tvoří s polygony jednu síť.
- Izolační vzdálenost HV/HVC ↔ nízké napětí ≥ 2,0 / 1,0 mm. Jediná výjimka: TERM_1 ↔ nezapojený vývod 3 relé K_BAT1, 1,74 mm (už dříve).
- DRC v EasyEDA: 144, všechna přijatelného druhu (7 navíc oproti 7. kolu jsou pahýly TERM↔TERM v rozteči patice 1,44 / 1,94 mm).
- Žádný vrták prokovu < 0,3 mm. Měď ↔ okraj ≥ 0,40 mm.

## 7. kolo (4.–6. 12. 2026) – rozmístění a vedení spojů DPS

Deska: 2 vrstvy, 100 × 100 mm, 1,6 mm. Všechny signálové sítě propojené na 100 %, všech 98 (tehdy) zemních plošek v jedné síti s oběma polygony.
- Zóny, třídy sítí a izolační vzdálenosti: viz [hardware.md](hardware.md), kapitola Rozložení DPS.
- Vysokonapěťové spoje vedené ručně, dlouhé úseky svorek na spodní vrstvě. Přívod TERM ke K_ISO/K_BAT posunut ≥ 1,5 mm od uzlu rozpojeného kontaktu KISO_M.
- Ostatní sítě vedené vlastním bludišťovým routerem s přetrasováním, převážně na horní vrstvě, aby spodní vrstva byla skoro souvislá zem.
- Zemní polygony na obou vrstvách s mezerou 0,2 mm, polygon respektuje třídy (HV ≥ 2,0 mm, HVC ≥ 1,0 mm, ověřeno). Prošívací prokovy po ≈ 4 mm, každá zemní ploška má vlastní prokov nebo napojení na polygon. Středová ploška U8: 9 dílčích plošek propojených diagonálními spoji.
- Ověřeno skriptem: v HV zóně není nízkonapěťová měď; HV ↔ nízké napětí ≥ 2,07 mm, HVC ↔ nízké napětí ≥ 1,07 mm (mimo plošky téže součástky).
- Opraveno při trasování: VBUS/USB procházely neprokovenými kolíky USB-C (VBUS teď obchází konektor); VBAT/PWR_EN se dotýkaly kolíků SW1.
- Úpravy pro JLC: z instance footprintu U8 odstraněno 12 nezapojených prokovů 0,25/0,4 mm (příplatek za malé prokovy); odstraněn duplicitní zemní prokov (dva překrývající se otvory na 65,9/40,3 mm).

## 6. kolo (4. 12. 2026) – tyristory/triaky, U_GS(th) do 20 V

158 součástek, 130 sítí, ověřeno po opětovném načtení.

| Změna | Detail | Proč |
|---|---|---|
| R18 620 Ω 0603 → **220 Ω 0805** (C17557, základní) | Zdroj proudu ≈ 1,25 V / 220 Ω + I_ADJ ≈ **5,7 mA** (dříve 2 mA). | Citlivé tyristory sepnou a udrží se (I_H/I_L ≤ ~5 mA). Zener při ≈ 5 mA = I_ZT z datasheetu BZX55/79. LM317L je nad minimálním zatížením (≈ 3,5–5 mA). LM317L ≤ 0,13 W, součástka ≤ 0,11 W. |
| R_B3 10k → **1k 0,1 %** (C110774, už v BOM jako R2) | Buzení hradla/báze až ≈ 2,5 mA (OPA2333 ≤ 5 mA). | Spustí citlivé triaky (např. Z0103). hFE zůstává ±2–5 % (rozlišení I_B ≈ 20 nA po kalibraci BASE_DRV); přesnost ztratí jen Darlingtony s I_B < 1 µA. |
| Patice **J2 pin 6 → TERM_1** | Piny 5-6-7 = T1-T1-T2 (v 8. kole nahrazeno rozložením T7, pár pro U_th je teď K/A v dolní řadě). | Pozice pro U_th MOSFETu až do ≈ 20 V. |

- Cena: +1 druh základního dílu (C17557), žádný nový rozšířený.
- Přijaté riziko: logic-level MOSFET špatně zasunutý do pozice pro U_th může dostat na hradlo až ≈ 20 V. Firmware má nejdřív ukázat obrázek orientace a 24 V zapnout jen ve výslovně zvoleném režimu „U_th MOSFETu“.

## 5. kolo (4. 12. 2026) – drobné opravy, stavová LED
- VBUS_DET → IO8 (analogově), EN_BOOST → IO37.
- C8 → 1 µF (C28323).
- LED1 C84256 + R_LED 1k C17513 na IO45.
- Zbylá návěští přejmenována (MSR_LO_2 / MEASURE_LOW / MSR_HI_2 → GND, MSR_LO_1 → MEASURE_HIGH), bez změny zapojení.
- Volné GPIO zůstalo jen IO46 (v 8. kole použité pro BTN2).

## 4. kolo (4. 12. 2026) – celková kontrola
- Opravené footprinty: 2N7002K ×6 SOT-363 → SOT-23; 1N4148W ×5 → oficiální footprint (katoda = ploška 2 = VBAT); R_SENSE1 2512 → 1206. Příčina: zastaralá vazba `pdatastrid`.
- Ověřeno: schéma ↔ DPS, všechny footprinty proti oficiálním z LCSC, zapojení vývodů IO, plošky a polarita cívek HFD3.
- Firmware: záporné napětí na svorce se čte jako 0 V; svorka > 0,2 V = aktivní zdroj, nikdy nespínat K_ISO; režim baterie jen s plusem na T1; konzole přes USB-CDC; kalibrace R_on multiplexeru a kontaktů.
- Záměrně vynechané funkce z repozitáře (rozsah 100 Ω, Kelvin, automatické vývody, vybíjení 100 Ω / 2 W, CC zátěž, plný test kapacity / NTC): důvody v [funkce.md](funkce.md).

## 3. kolo (3.–4. 12. 2026) – snížení ceny pro JLCPCB Economic
- Řada záměn za základní/preferované díly; relé HFD3/3-SR; OPA2333AIDR; R8 0,1 %; přidán C22.
- Ručně pájené / neosazované u JLC: U8 ESP32-S3, PTC_1–3, patice J2, (od 8. kola) svorkovnice J3.
- Cena (5 DPS, 2 osazené, bez dopravy a DPH): ≈ 108 USD; ≈ 98 USD, když se ručně pájí i JST, SW1 a J_DISP. 8. a 9. kolo nepřidaly žádný rozšířený díl.

## 1.–2. kolo (2.–3. 12. 2026)
- 7 listů schématu.
- Baterie T1+ / T2−.
- Cívky relé z VBAT.
- Nový LC oscilátor (referenční obvod, kanál S7).
- MT3608 místo MT3608L.
- Vysokonapěťová relé s oběma póly v sérii.
- Patice ZIF-14.
- Buzení třetí svorky T3.
- Univerzální konektor displeje.
- USB-C.

## Zbývá
- Objednávku u JLC vytvořit znovu z EasyEDA (nové díly, J2 a PTC mimo BOM): maska zelená, doprava FedEx nebo DHL Express (DDP), kupón PCBA $20 (podrobně ve [vyroba.md](vyroba.md)).
- Koupit 6 × PTC TDK B59907A0120A062 (RS, Farnell, DigiKey) a 2 × patici ZIF DS1044-140G (TME), zapájet ručně.
- Po výrobě: změřit odchylku kmitočtu krystalu (případně upravit C_X1/C_X2) a ověřit anténu (RSSI, případně síťový analyzátor a π-článek C_ANT1/C_ANT2).
- Krabička (podrobně v [vyroba.md](vyroba.md)): ztenčená stěna u páčky SW1, kapsa pro USB-C a pro zástrčku článku, vstup vodičů do J3 na levém okraji, hmatníky SW2/SW4, popis patice ZIF na víku, nylonové šrouby.
- Varování u vysokonapěťové zóny a na víku („J3 max 250 V, ZIF max 50 V“).
- Ochranný lak na vysokonapěťovou zónu (patice ZIF má mezi ploškami 0,94 mm).
- Součástky u okraje: potvrdit při kontrole JLC; zkontrolovat K_BAT1 (0,4 mm od dolního okraje) vůči krabičce.
- Před objednáním znovu ověřit sklad JLC: relé C5829646, TLV3201 C133590, cívka C168038, svorkovnice C474882, USBLC6-2SC6 C7519.
- Firmware: pravidla z 13. kola (krátká okna relé, U_DRV u každého bodu hFE, kalibrace napěťového zisku, doběh proudu velkých cívek přes S7, IO39 bez pull-upu) jsou v [firmware.md](firmware.md).
- Rozhodnout o buzení hradla tyristorů (R_B3 → 470 Ω) – zatím neprovedeno, viz 9. kolo.
