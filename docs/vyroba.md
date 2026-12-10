# Výroba a osazení

## Parametry DPS
- 100 × 100 mm, 2 vrstvy, 1,6 mm, součástky **jen na horní straně**.
- Osazení: **JLCPCB Economic PCBA** (jednostranné SMD).
- Kromě patice ZIF a šroubovací svorkovnice je všechno SMD.
- 179 součástek (C_ANT1/C_ANT2 se neosazují), 4 montážní otvory M3 (Ø 3,2 mm, neprokovené) v rozích.

## Podklady pro výrobu
- Gerber, BOM a osazovací soubor se generují v EasyEDA (Fabrication → PCB Fabrication File / BOM / Pick and Place), nebo se objednává rovnou z EasyEDA u JLCPCB.
- Zdrojové soubory návrhu a kusovník (`bom.csv`) jsou ve složce [../easyeda/](../easyeda/).

## Co osadí JLCPCB a co se pájí ručně

Economic PCBA dnes osadí i vývodové (THT) díly z knihovny JLC, pokud jsou v ní označené „Economic and Standard“. Stav k 9. 12. 2026:

| Součástka | Kdo osadí | Proč / jak |
|---|---|---|
| U8 ESP32-S3FN8 (C2913196) + krystal, RF díly | JLC | Od 11. kola čip místo modulu (moduly ESP32-S3 jsou u JLC „Standard Only“). Čip je „Economic and Standard“, 9. 12. 6 123 ks skladem. |
| J2 patice ZIF CONNFLY DS1044-140G | **ručně** | JLC ji nemá v knihovně (TME). Pájet pákou vpravo, k popisku „páka“ na potisku. |
| PTC_1–3 B59907A0120A062 | JLC po pre-orderu | U JLC 0 ks skladem; pre-order ≈ 27 dní, min. 30 ks (≈ 9 USD). Bez pre-orderu ručně (Farnell, DigiKey). |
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
| Pájecí body (~2 × 440 × 0,0016) | ≈ 1,4 |
| Výměna podavačů za rozšířené díly (24 × 3,07) | 73,68 |
| Součástky pro 2 desky (včetně 2 × ESP32-S3FN8 à 3,24) | ≈ 44 |
| **Celkem** | **≈ 131** (≈ 121 s volitelnými ručními díly) |

K tomu doprava (≈ 10–20 USD), 21 % DPH a ručně pájené díly (2 × ZIF, případně 6 × PTC). Modul ESP32 se už nekupuje zvlášť (dříve ≈ 4–5 USD/ks a ruční pájení). Čip na desce přidal 5 rozšířených dílů (ESP32-S3FN8, krystal, 2 cívky, 1,5 pF), ostatní nové díly jsou základní. Svorkovnice J3 a PTC (po pre-orderu) osadí JLC: + pár USD za vývody a díly.

Druhé tlačítko SW4, R_BTN2 a R30 (10 MΩ, základní díl) nepřidávají žádný nový rozšířený díl, cena se nemění.

Před objednáním ověřte sklad u JLC hlavně u těchto dílů: TLV3201 C133590 (9. 12. jen 90 ks), cívka C168038, relé C5829646.

## Stav DPS (prosinec 2026)

Rozmístění i vedení spojů je hotové. EasyEDA neukazuje žádný nepropojený spoj (0 ratsnest u všech 148 sítí); GND i +3V3 tvoří každá jednu souvislou síť.

**Zóny a izolace:**
- Vysokonapěťová zóna vlevo (ochranné buňky, J2, J3) je bez zemního polygonu. Relé tvoří hranici, kontakty míří do zóny.
- Sítě HV (svorky) mají ≥ 2,0 mm a HVC (dělič, vybíjení) ≥ 1,0 mm od nízkonapěťové mědi. Ověřeno skriptem.
- Jediná výjimka: TERM_1 ↔ nezapojený vývod 3 relé K_BAT1, 1,74 mm (uvnitř stejného relé).

**DRC v EasyEDA: 145 hlášení, všechna přijatelná:**
- rozteč vývodů uvnitř jedné součástky (patice ZIF 2,54 mm, vývody relé, řetězec 0805 rezistorů pod pravidly HV),
- uzly stejné svorky (TERM / SNS / řetězec), mezi nimiž není napětí,
- TERM↔TERM mezi piny patice ZIF (1,44–1,94 mm, daná roztečí patice),
- anténa: napáječ RF_ANT je záměrně spojený s uzemňovacím ramenem antény (GND).

### Kontrola vyrobitelnosti (JLCPCB, 1–2 vrstvy)

| Pravidlo | Limit JLCPCB | Deska |
|---|---|---|
| Šířka spoje | 0,10 mm | min. 0,20 mm |
| Mezera spoj/měď | 0,10 mm (SMD ploška–ploška 0,15) | min. 0,153 mm; plošky jedné součástky 0,20 mm (USB-C) |
| Prokovy | příplatek při otvoru < 0,3 mm A průměru ≤ 0,4 mm | 0,3/0,6, 0,4/0,8, 0,5/1,0, 0,6/1,2 → bez příplatku |
| Otvor–otvor | prokov 0,2 mm, otvory plošek 0,45 mm | min. 0,575 mm |
| Otvor prokovu → cizí měď | 0,2 mm | min. 0,325 mm |
| Neprokovený otvor → měď | 0,2 mm | min. 0,232 mm (kolík USB-C ↔ USB_DN) |
| Prokovený otvor → měď | 0,28 mm | min. 1,29 mm |
| Měď → okraj desky | 0,2 mm (doporučeno 0,3) | 0,40 mm (plošky/spoje), polygon 0,51 mm |
| Neprokovený otvor | 0,5 mm | min. 0,8 mm |
| Mezikruží (J2) | doporučeno 0,25 mm | 0,35 mm |
| Potisk | čára 0,15 mm, text 1,0 mm | čáry ≥ 0,15 mm; popisky 1,09 mm (pár 1,02 mm), tah 0,15 mm |

- Středová ploška U8 (QFN-56) má v footprintu 9 prokovů 0,3/0,6 mm do zemní vrstvy, žádný prokov na desce nemá otvor menší než 0,3 mm.

### Součástky blízko okraje
JLC v podmínkách osazení chce ≥ 2,5 mm od těla součástky k okraji.
- USB-C přesahuje horní okraj o 0,8 mm a páčka vypínače SW1 o ≈ 1 mm (záměrně, kvůli krabičce).
- Svorkovnice J3 přesahuje levý okraj o 0,4 mm (vstup vodičů ven, místo pro patici ZIF vedle ní).
- Anténa na DPS je 1,05 mm od horního okraje (měď antény, ne součástka); U8 je ≈ 10 mm od pravého okraje.
- K_BAT1 0,43 mm, čelo BAT ≈ 1,5 mm, J_DISP 0,80 mm, SW3 0,95 mm, R_SENSE1 1,0 mm, LED1 1,5 mm, RPD_1/C_PWM1 1,6 mm, RB_n_3 1,8 mm, SW2/SW4 ≈ 3 mm.
- Economic PCBA uvádí technologické okraje jako „nejsou nutné“. Pokud je JLC při kontrole bude chtít, přijměte jejich okraje nebo panelizaci (USB-C a SW1 potřebují mezeru v horním okraji).

## Krabička a bezpečnost (zbývá)
- Krabička z 3D tiskárny: otvor pro páčku SW1 (≈ 1 mm za okrajem), otvor pro konektor JST u horního okraje, vstup vodičů do J3 na levém okraji, hmatníky pro SW2/SW4, popis patice ZIF na víku (tělo patice zakryje potisk pod ní).
- Varování u vysokonapěťové zóny a na víku: „J3 max 250 V, ZIF max 50 V“.
- Ochranný lak na vysokonapěťovou zónu, nylonové šrouby a distanční sloupky.
- Li-Pol článek s ochranným obvodem, pin 1 JST = + (na potisku „+“).
- Tepelně je TP4056 a Q_LOAD1 chlazený jen zemním polygonem / polygonem sítě.
