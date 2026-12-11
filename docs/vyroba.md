# Výroba a osazení

## Parametry DPS
- 100 × 100 mm, 2 vrstvy, 1,6 mm, součástky **jen na horní straně**.
- Osazení: **JLCPCB Economic PCBA** (jednostranné SMD).
- Kromě patice ZIF a šroubovací svorkovnice je všechno SMD.
- 188 součástek v kusovníku (C_ANT1/C_ANT2 se neosazují). JLC osadí 184, patice J2 a 3 PTC se pájí ručně.
- 4 montážní otvory M3 (Ø 3,2 mm, neprokovené) v rozích.

## Podklady pro výrobu
- Gerber, BOM a osazovací soubor se generují v EasyEDA (Fabrication → PCB Fabrication File / BOM / Pick and Place), nebo se objednává rovnou z EasyEDA u JLCPCB.
- Zdrojové soubory návrhu a kusovník (`bom.csv`) jsou ve složce [../easyeda/](../easyeda/).

## Co osadí JLCPCB a co se pájí ručně

Economic PCBA dnes osadí i vývodové (THT) díly z knihovny JLC, pokud jsou v ní označené „Economic and Standard“. Stav k 10. 12. 2026:

| Součástka | Kdo osadí | Proč / jak |
|---|---|---|
| U8 ESP32-S3FN8 (C2913196) + krystal, RF díly | JLC | Od 11. kola čip místo modulu (moduly ESP32-S3 jsou u JLC „Standard Only“). Čip je „Economic and Standard“, 9. 12. 6 123 ks skladem. |
| J2 patice ZIF CONNFLY DS1044-140G | **ručně** | JLC ji nemá v knihovně (TME). V EasyEDA má „Add into BOM“ vypnuté. Pájet pákou vpravo, k popisku „paka“ na potisku. |
| PTC_1–3 B59907A0120A062 | **ručně** | U JLC 0 ks skladem. V EasyEDA mají „Add into BOM“ vypnuté, JLC je neosadí. Pro 2 desky koupit 6 ks TDK B59907A0120A062 (RS, Farnell, DigiKey), pouzdro 1210. |
| J3 svorkovnice KF301-5.0-3P (C474882) | JLC (THT) | Skladem, malý příplatek za vývod. |
| BAT konektor PH 2,0 mm (C53055418) | JLC | Náhrada vyprodaného JST S2B-PH-SM4-TB, stejné plošky. |
| *volitelně* BAT, SW1 (MSK12C02), J_DISP | ručně | ušetří 3 × 3,07 USD za výměnu podavačů |

Kompletní kontrola skladu je na konci [seznamSoucastek.md](seznamSoucastek.md).

**ESP32-S3FN8** je QFN-56 s roztečí 0,4 mm a středovou ploškou; osadí ho JLC (šablona + přetavení), ručně se nepájí. C_ANT1/C_ANT2 se neosazují (nejsou v kusovníku), jejich plošky slouží jen pro případné doladění antény.

## Odhad ceny (5 DPS, 2 osazené, prosinec 2026, bez dopravy a DPH)

| Položka | USD |
|---|---|
| DPS 5 ks | ≈ 2 |
| Setup + šablona | 9,71 |
| Pájecí body (~2 × 460 × 0,0016) | ≈ 1,5 |
| Výměna podavačů za rozšířené díly (29 × 3,07) | 89,03 |
| Součástky pro 2 desky (včetně 2 × ESP32-S3FN8 à 3,24) | ≈ 45 |
| **Celkem** | **≈ 147** (≈ 138 s volitelnými ručními díly) |

K tomu doprava (≈ 10–20 USD), 21 % DPH a ručně pájené díly (2 × patice ZIF z TME, 6 × PTC). Modul ESP32 se už nekupuje zvlášť (dříve ≈ 4–5 USD/ks a ruční pájení).

Rozšířených dílů, které osadí JLC, je 29 (řádky „Extended Part“ v `bom.csv` bez J2 a PTC). Proti dřívějšímu odhadu 24:
- 13. kolo přidalo ochranu USB: USBLC6-2SC6 (U11, 0,17 USD) a SMF5.0A (D5, 0,12 USD). Ostatní nové díly 13. kola (C23–C25, D4, R31–R33) jsou základní nebo preferované.
- TP4056 (U1) a R21 39 kΩ jsou u JLC také rozšířené, dřív v součtu chyběly.
- PTC už JLC neosazuje.

Svorkovnice J3 (THT) osadí JLC: + pár USD za vývody.

Druhé tlačítko SW4, R_BTN2 a R30 (10 MΩ, základní díl) nepřidávají žádný nový rozšířený díl, cena se nemění.

Před objednáním ověřte sklad u JLC hlavně u těchto dílů: TLV3201 C133590 (9. 12. jen 90 ks), cívka C168038, relé C5829646, USBLC6-2SC6 C7519 (10. 12. 2 312 ks).

## Stav DPS (prosinec 2026)

Rozmístění i vedení spojů je hotové. EasyEDA neukazuje žádný nepropojený spoj (0 ratsnest u všech 152 sítí); GND i +3V3 tvoří každá jednu souvislou síť. „Import Changes“ ze schématu nehlásí žádnou změnu sítí.

**Zóny a izolace:**
- Vysokonapěťová zóna vlevo (ochranné buňky, J2, J3) je bez zemního polygonu. Relé tvoří hranici, kontakty míří do zóny.
- Od nízkonapěťové mědi mají sítě HV (svorky, KBAT_NC_1) ≥ 2,0 mm, HVM (uzly rozpojených kontaktů KISO_M_n, KBAT_M_1) ≥ 1,5 mm a HVC (dělič, vybíjení, PTC) ≥ 1,0 mm. Ověřeno skriptem.
- Zemní polygon má u HV plošek relé a u J3.1 výřezy: od HV mědi je ≥ 2,5 mm na horní vrstvě a ≥ 3,0 mm na spodní (IPC pro holou měď).
- Vývod 3 relé K_BAT1 je rozpínací kontakt, v klidu spojený s TERM_1. Dřív neměl síť a zemní polygon k němu měl jen 0,2 mm (DRC to nehlásilo). Teď má síť KBAT_NC_1 ve třídě HV.

**DRC v EasyEDA: 145 hlášení, všechna přijatelná** (ploška–ploška 70, spoj–ploška 55, spoj–spoj 14, prokov–ploška 4, spoj–prokov 2):
- rozteč vývodů uvnitř jedné součástky (patice ZIF 2,54 mm, vývody relé, řetězec 0805 rezistorů pod pravidly HV),
- uzly stejné svorky (TERM / SNS / řetězec), mezi nimiž není napětí,
- KBAT_NC_1 ↔ TERM_1 1,54 mm (vývody 3 a 4 relé K_BAT1) a 1,74 mm (spoj k vývodu 4): v klidu je to stejný potenciál (sepnutý rozpínací kontakt), po sepnutí K_BAT1 (jen při ≤ 15 V) vývod 3 plave,
- TERM ↔ KISO_M_n / KBAT_M_1 1,38–1,84 mm u vývodů relé: uzel mezi dvěma rozpojenými kontakty v sérii, napětí na něm je přes rozpojený kontakt relé (1000 VAC). Mezi vývody relé je mezera daná pouzdrem, přívody TERM jsou od uzlu ≥ 1,5 mm kromě úseků přímo u plošek (1,38 mm). DRC počítá s 2,0 mm třídy HV,
- TERM↔TERM v rozteči patice ZIF: plošky sousedních pinů mají mezeru 0,94 mm (rozteč 2,54 mm, plošky 1,6 mm), spoje 1,44–1,94 mm. Patice je jen na 50 V; vyšší napětí patří do J3 a HV zóna dostane ochranný lak,
- anténa: napáječ RF_ANT je záměrně spojený s uzemňovacím ramenem antény (GND).

### Kontrola vyrobitelnosti (JLCPCB, 1–2 vrstvy)

| Pravidlo | Limit JLCPCB | Deska |
|---|---|---|
| Šířka spoje | 0,10 mm | min. 0,20 mm |
| Mezera spoj/měď | 0,10 mm (SMD ploška–ploška 0,15) | min. 0,153 mm; plošky jedné součástky 0,20 mm (USB-C) |
| Prokovy | příplatek při otvoru < 0,3 mm A průměru ≤ 0,4 mm | 0,3/0,6 (580 + 9 ve footprintu U8), 0,4/0,8 (26), 0,6/1,2 (5) → bez příplatku |
| Otvor–otvor | prokov 0,2 mm, otvory plošek 0,45 mm | min. 0,462 mm (prokovy LED_STAT / PWM_B) |
| Otvor prokovu → cizí měď | 0,2 mm | min. 0,31 mm |
| Neprokovený otvor → měď | 0,2 mm | min. 0,232 mm (kolík USB-C ↔ USB_DN) |
| Prokovený otvor → měď | 0,28 mm | > 1,0 mm |
| Měď → okraj desky | 0,2 mm (doporučeno 0,3) | 0,40 mm (plošky/spoje), polygon 0,51 mm |
| Neprokovený otvor | 0,5 mm | min. 0,8 mm |
| Mezikruží (J2) | doporučeno 0,25 mm | 0,30 mm (otvor 1,0 mm, ploška 1,6 mm) |
| Potisk | čára 0,15 mm, text 1,0 mm | čáry ≥ 0,15 mm; popisky 1,09 mm (pár 1,02 mm), tah 0,15 mm |

- Středová ploška U8 (QFN-56) má v footprintu 9 prokovů 0,3/0,6 mm do zemní vrstvy. Dalších 9 prokovů desky, které se s nimi překrývaly (otvor přes otvor), je smazaných; dřív uváděných 0,575 mm otvor–otvor proto neplatilo.
- Středová ploška U1 (TP4056) má 4 prokovy 0,3/0,6 mm do zemní vrstvy.
- Žádný prokov na desce nemá otvor menší než 0,3 mm.
- Maska: objednat **zelenou**. Můstky masky mezi ploškami U8 a USB-C mají ≈ 0,1 mm a JLC je drží jen u zelené masky.

### Součástky blízko okraje
JLC v podmínkách osazení chce ≥ 2,5 mm od těla součástky k okraji.
- USB-C přesahuje horní okraj o 0,8 mm a páčka vypínače SW1 o ≈ 1 mm (záměrně, kvůli krabičce).
- Svorkovnice J3 přesahuje levý okraj o 0,4 mm (vstup vodičů ven, místo pro patici ZIF vedle ní).
- Anténa na DPS je 1,05 mm od horního okraje (měď antény, ne součástka); U8 je ≈ 10 mm od pravého okraje.
- K_BAT1 0,43 mm, čelo BAT ≈ 1,5 mm, J_DISP 0,80 mm, SW3 0,95 mm, R_SENSE1 1,0 mm, R31 ≈ 1,2 mm, LED1 1,5 mm, RPD_1/C_PWM1 1,6 mm, RB_n_3 1,8 mm, SW2/SW4 ≈ 3 mm.
- Economic PCBA uvádí technologické okraje jako „nejsou nutné“. Pokud je JLC při kontrole bude chtít, přijměte jejich okraje nebo panelizaci (USB-C a SW1 potřebují mezeru v horním okraji).

## Krabička a bezpečnost (zbývá)
- Krabička z 3D tiskárny: otvor pro páčku SW1, otvor pro konektor JST u horního okraje, vstup vodičů do J3 na levém okraji, hmatníky pro SW2/SW4, popis patice ZIF na víku (tělo patice zakryje potisk pod ní).
- Páčka SW1 přesahuje okraj desky jen o ≈ 1 mm: stěnu krabičky v místě páčky ztenčit (vypínač zůstává).
- USB-C potřebuje ve stěně zvenku kapsu ≈ 13 × 8 mm pro zástrčku.
- Zástrčka a kabel článku BAT vyčnívají 4–10 mm za horní okraj, kde USB-C a SW1 potřebují stěnu těsně u desky: kapsa ve stěně v pásu x ≈ 21–35 mm, nebo článek pod deskou.
- Displej 2″ na J_DISP by visel ≈ 2 mm nad relé bez opory: na konektor jen 1,3–1,54″, větší displej na víko a propojit vodiči.
- Výška uvnitř ≥ 12,5 mm nad deskou (≥ 16,5 mm s displejem na konektoru), ≥ 3 mm pod deskou. Páka patice ZIF ve svislé poloze má 22,9 mm.
- Šrouby M3 nylonové, hlava ≤ Ø 5,6 mm, bez podložek na horní straně. Pravý horní roh (u antény) musí být nylonový.
- Varování u vysokonapěťové zóny a na víku: „J3 max 250 V, ZIF max 50 V“.
- Ochranný lak na vysokonapěťovou zónu, nylonové šrouby a distanční sloupky.
- Li-Pol článek s ochranným obvodem, pin 1 JST = + (na potisku „+“).
- Dotykový proud může být až ≈ 0,84 mA, když je síťové napětí mezi dvěma svorkami. Kov spojený se zemí (plášť USB-C, displej) musí být zvenku nedostupný a při měření sítě nesmí být připojené USB.
- Chlazení: TP4056 má 4 prokovy ve středové plošce do spodní zemní vrstvy. Q_LOAD1 má na drainu (BAT_1) měděnou plochu 2,2 × 3,2 mm; výkon v něm drží firmware do ~1 W jen na sekundy.
