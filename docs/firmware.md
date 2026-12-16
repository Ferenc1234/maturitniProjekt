# Pravidla pro firmware

Hardware je bezpečný jen tehdy, když firmware dodržuje tato pravidla. Názvy signálů a GPIO jsou v [hardware.md](hardware.md).

## 1. Bezpečnost (vždy, před každým měřením)

1. **Po startu** jsou všechna relé rozepnutá (pull-downy), 24 V je vypnuté a multiplexer zakázaný (MUX_EN = 0).
   - IO39 (BTN2) nastav bez vnitřního pull-upu: tlačítko má vnější pull-down 100 kΩ a je aktivní v H (pin JTAG může mít po resetu pull-up zapnutý).
   - Nezapojenému IO15 zapni vnitřní pull-down (nebo ho nastav jako výstup v L).
2. **Předtest svorek** (všechna K_ISO a K_BAT rozepnutá):
   - Opakovaně čti ADC_1/2/3 aspoň 40 ms (zachytí i střídavé napětí). Napětí na svorce = U_ADC × 168.
   - Záporné napětí se čte jako 0 V.
   - Každá svorka má proti zemi snímací dělič a vybíjení (≈ 270 kΩ). Plovoucí zdroj U mezi dvěma svorkami se proto rozdělí na **+U/2 a −U/2**: kladná svorka ukáže polovinu napětí, záporná 0 V. Plovoucí zdroj 5 V mezi T1 a T2 tedy v předtestu ukáže jen 2,5 V a 0 V, i když po uzemnění T2 bude na T1 celých 5 V.
3. **Vyhodnocení předtestu:**
   - **Všechny svorky ≤ 0,2 V** → pasivní součástka, pokračuj bodem 4.
   - **Kladné napětí jen na T1** (T2 a T3 ≤ 0,2 V) → zdroj nebo nabitý kondenzátor s plusem na T1. Připojit jen vstupní sekvencí pro baterie (kapitola 3, Baterie), jinak čekej na vybití.
   - **Kladné napětí na T2 nebo T3** → obrácená polarita nebo zdroj na T3 (po připojení by na vstupy jádra přišlo záporné napětí). Nepřipojuj nic, varuj a čekej na vybití nebo vyzvi k otočení součástky.
   - Práh 0,2 V odpovídá ≈ 1,2 mV na vstupu ADC ESP32. Při oživení ověř, že ho ADC po kalibraci a průměrování spolehlivě rozliší. Pokud ne, práh zvyš, ale přepočítej, jaké záporné napětí se pak může dostat na vstupy jádra (ADS1220 a TMUX1108 snesou nejvýš −0,3 V).
4. **Postupné připojení pasivní součástky:**
   1. Sepni jen **K_ISO2** (T2 → měřicí zem).
   2. Počkej ≈ 5 ms a znovu čti ADC_1 a ADC_3 (jejich snímání je pořád připojené). Teď ukazují skutečné napětí vůči měřicí zemi.
   3. Jen když jsou obě ≤ 0,2 V, sepni **K_ISO1** (a K_ISO3, pokud je potřeba). Jinak K_ISO2 hned rozepni a vrať se k bodu 2.
   - Nikdy nespínej K_ISO podle napětí z předtestu samotného (bez kroku 2) a nikdy při napětí nad 0,2 V. Starý limit „≤ 3 V“ neplatí: plovoucí zdroj by ho prošel s dvojnásobným skutečným napětím.
5. **K_BAT** (zátěž baterie) spínej jen s **plusem na T1 a napětím ≤ 15 V ověřeným po připojení**: po vstupní sekvenci pro baterie, nebo u kondenzátoru, který nabil sám tester při měření ESR. Nikdy nespínej K_ISO a K_BAT stejné svorky současně. Výjimkou je měření baterie a ESR (kapitola 3), kdy K_ISO1 snímá napětí a K_BAT1 nese zátěž.
6. **Nabitá součástka (> 0,2 V):** zobraz varování, rozsviť LED a počkej, až vybíjení (≈ 270 kΩ na svorce) sníží napětí pod 0,2 V. Ukazuj odpočet.
7. **K2** přepínej jen při rozepnutém K_ISO1: rozepnout K_ISO1 → počkat → zkontrolovat napětí → přepnout K2 → sepnout K_ISO1. K_ISO drž sepnuté jen po dobu převodu.
   - Ochrana do 400 V platí jen s rozepnutými relé. Při měření v několika krocích (série bodů hFE, delší nabíjení) mezi kroky K_ISO rozepni a znovu zkontroluj napětí svorek (body 2–4).
8. **Je připojené USB (VBUS_DET)?** Měření blokuj, protože nabíječka spojuje zem testeru s ochranným vodičem.
9. Wi-Fi/BT jsou při měření vypnuté a zapínají se až po něm.
10. Konzole přes **USB-CDC**, ne UART0 (jeho piny budí displej).
11. **Multiplexer:** adresa 000 připojuje R30 10 MΩ. Když nemá být připojeno nic, drž MUX_EN = 0, nebo použij otevřený kanál S6 (101) / S8 (111).
12. **Cívky relé** jsou na VBAT. Plný článek (4,2 V) je 140 % jmenovitého napětí cívky 3 V, takže relé drž sepnutá jen nezbytně dlouho a dlouhé měření rozděl (zahřívání cívky).

## 2. Kalibrace

| Co | Jak | Kdy |
|---|---|---|
| Rozsahy R (1k–1M) | přesný známý rezistor R_cal na T1–T2 (po nulování se zkratem): R_ref,ef = (R_cal + R_k) · (U_t − U) / U. R_ref,ef už obsahuje R_on multiplexeru. | jednou (NVS) |
| Rozsah 10 MΩ (R30, 1 %) | libovolný rezistor 1–10 MΩ změř na rozsahu 1 MΩ (R5, 0,1 %) i na rozsahu 10 MΩ a dopočítej R30 → ≈ 0,2–0,3 % | jednou (NVS) |
| Nulování R | zkratované svorky → R_k (odpor kontaktů relé/patice ≈ 0,3–0,8 Ω); otevřené svorky → svod | před měřením |
| Nulování 10 MΩ | otevřené svorky → vodivost svodu G₀ (vstup ADC, multiplexer, deska) | před měřením na rozsahu 10 MΩ |
| LC | f₀ bez součástky a f₁ s připnutým C21 (1 nF) → C₀ a L₂ | před měřením C/L |
| Rozptylová C | otevřené svorky → odečíst | před měřením C |
| Zdroj proudu 24 V | přesný rezistor (např. 1 kΩ) v režimu 24 V → I_zdroj ≈ 5,7 mA | jednou |
| U_DRV (buzení báze) | K_ISO3 rozepnuto → AIN3 změří BASE_DRV pro několik střid PWM | jednou / při startu, u hFE před a po každém bodu |
| Napěťový zisk (AIN0, AIN2 přes dělič) | přesný zdroj napětí (např. 2,000 V a 10,00 V) na T1–T2 → korekce zisku obou cest | jednou (NVS); bez ní je napětí jen ±0,1–0,2 % |
| Kontakty zátěže (ESR, R_i) | zkratované svorky, puls přes K_BAT1 → odpor zpětné cesty | před měřením ESR / R_i |

## 3. Měřicí postupy

### Rychlost měření
- Identifikace součástky (diodové testy, odhad rozsahu) běží při vysoké rychlosti ADS1220 (330–2000 SPS, turbo).
- Jen zobrazená hodnota se převádí přesně na 20 SPS s potlačením 50/60 Hz.
- Zbytečně nepřepínej relé (každé přepnutí ≈ 5 ms ustálení).
- Cíl: < 1 s pro R/C/diodu, 1–2 s pro tranzistory.

### Odpor
1. Vyber rozsah (S2–S5) tak, aby R_x ≈ R_ref.
2. Spusť převod AIN0 (20 SPS, 50/60Hz filtr).
3. Vypočti R_x = R_ref,ef · U / (U_t − U) − R_k.
   - U_t = TEST_2V5 (≈ 2,5 V, stejná reference jako ADC).
   - R_ref,ef je kalibrovaný součet R_ref + R_on. R_on multiplexeru je v horním rameni děliče (nad bodem, kde se měří napětí), proto se od výsledku **znovu neodečítá**. Příklad: R_ref = 1 kΩ, R_on = 2,5 Ω, skutečných 100 Ω → s R_ref,ef = 1002,5 Ω vyjde 100 Ω; kdyby se R_on odečetl ještě jednou, vyšlo by 97,5 Ω.
   - R_k (kontakty relé a patice) je pod bodem měření, v sérii s R_x, a odečítá se z nulování se zkratem.
4. Klasifikace E12 pracuje s intervalem ±3σ. Při překryvu se dvěma hodnotami vypiš obě.

### Odpor 10–50 MΩ (kanál S1, R30)
1. Nulování: otevřené svorky, změř U₀ → G₀ = (U_t − U₀) / (R30 · U₀), kde U_t = TEST_2V5 (≈ 2,5 V, ratiometricky).
2. Měření: změř U_m → R_x = 1 / ((U_t − U_m) / (R30 · U_m) − G₀).
3. Průměruj víc převodů na 20 SPS. Očekávaná přesnost ±2–3 %.
4. Upozorni uživatele, že na výsledek má vliv čistota patice a desky (zbytky tavidla = svod).

### Kondenzátor
- **Malé (pF – 100 nF):** LC metoda. Sepni S7 a změř kmitočet přes PCNT. C_x = C₀ · ((f₀/f_x)² − 1).
- **Velké (10 nF – 10 mF):** nabíjení přes R_ref z 2,5 V. ADS1220 v režimu turbo (až 2000 SPS), proložení τ = RC. Elektrolyt plusem na T1.
- **Vybití před dalším měřením:** pomalu přes K2 (dělič 110 kΩ), nebo řízeně přes K_BAT + zátěž (napětí ≤ 15 V).

### ESR a kapacita velkých elektrolytů (≥ ~100 µF, do 100 mF)
Plus na T1, minus na T2 (stejně jako u baterie).
1. **Nabití na ≈ 0,5–2 V:**
   - Přes cestu 2,5 V / 1 kΩ (S2). Nikdy nepřesáhne 2,5 V, je bezpečná pro každý kondenzátor.
   - 24V zdroj proudu (≈ 5,7 mA, rychlejší) jen když je kondenzátor už rozpoznaný jako > 100 µF, a s hlídáním napětí: při 2 V cestu ihned rozpoj.
   - U 100 mF trvá nabití ≈ 10–30 s.
2. **Puls:** K_BAT1 sepnuto, proud nastavený PWM na hradle AO3400A, proud čti z AIN1 (1 mV/mA).
3. **Vzorkuj napětí na 2000 SPS:** AIN0, pokud je napětí ≤ 2,4 V, jinak AIN2 přes dělič.
4. **ESR** = skok napětí na hraně pulzu / I. Skok urči zpětnou extrapolací lineárního poklesu k okamžiku sepnutí. Odečti odpor zpětné cesty z nulování se zkratem.
5. **Kapacita** = I · Δt / ΔU ze sklonu poklesu.
6. Na konci vybij přes Q_LOAD a ověř < 0,2 V.
- Očekávaná přesnost: ESR ±(2 % + 30 mΩ), kapacita 10–100 mF ±5 %.
- Pod ~100 µF se ESR neměří (potřebovalo by AC měření na ~100 kHz).

### Vloss
1. Nabij kondenzátor na 2,5 V přes 1 kΩ (S2).
2. Přepni multiplexer na otevřený kanál S6 nebo S8 (K_ISO je přepínací, takže dělič a vybíjení jsou odpojené).
3. Sleduj pokles napětí na AIN0 několik milisekund. Vloss = pokles v % (stejná definice jako u LCR-T7).

### Cívka
- **Malé (0,5 µH – 10 mH):** LC metoda. L_x je paralelně k L₂ (22 µH), L_x = L₂ · L_p / (L₂ − L_p). Přesnost klesá s poměrem L_x / L₂, proto nuluj těsně před měřením.
- **Velké (≳ 1–2 H):** skok 2,5 V přes 1 kΩ (S2), AIN0 na 2000 SPS.
  - Prolož průběh časovou konstantou τ = L / (R_ref,ef + R_k + R_L) (R_ref,ef rozsahu 1 kΩ). R_L plyne z ustálené hodnoty.
  - Přesnost ~±10 %. Rozsah 10 mH – 1 H je jen orientační.
  - Před rozpojením nejdřív přepni multiplexer z S2 na S7: proud cívky doběhne přes L2 (22 µH) do země. K_ISO rozepni až potom, jinak indukční špička na kontaktech a na vstupech jádra.

### Dioda, LED, Zenerova dioda
- **Do 2,4 V:** rozsah 1k nebo 10k, AIN0 = Vf. Anoda na T1 (K).
- **Zener, modrá/bílá LED, 24 V:**
  1. Sepni K2.
  2. Zapni 24 V.
  3. Odečti AIN2 × 11 (dělič).
  4. Proud I_DUT = I_zdroj − U / 110 kΩ.

### Bipolární tranzistor
- **NPN:** C-B-E = T1-T3-T2. Proud báze teče do báze, přes R_ref teče proud kolektoru:
  - I_B = (U_DRV − U_AIN3) / R_B3
  - I_C = (U_t − U_AIN0) / R_ref,ef
  - hFE = I_C / I_B
- **PNP:** E-B-C = T1-T3-T2 (báze se budí pod emitor). Proud báze teče **z báze** do BASE_DRV a přes R_ref teče proud **emitoru**:
  - I_B = (U_AIN3 − U_DRV) / R_B3
  - I_E = (U_t − U_AIN0) / R_ref,ef
  - I_C = I_E − I_B, hFE = I_C / I_B
- Znaménko I_B zároveň kontroluje typ: když vyjde záporné, je tranzistor jiného typu nebo otočený.
- U_DRV změř přes AIN3 (K_ISO3 rozepnuté) před a po každém bodu hFE. Chyba 0,1 mV v U_DRV je při R_B3 = 1 kΩ chyba 0,1 µA v I_B, tj. 1 % při I_B = 10 µA; proto ±2–5 % platí jen pro I_B ≳ 10 µA.
- Typ a orientaci pozná firmware z diodových testů B-E a B-C. Když je součástka otočená, vyzve k otočení.

### MOSFET
- **Logic-level:** N-kanál D-G-S = T1-T3-T2, rampa U_GS z PWM, prah při zvoleném I_D. P-kanál S-G-D = T1-T3-T2, hradlo se budí pod source (|U_GS| nejvýš ≈ 2,5 V).
- **U_GS(th) do ~18 V:** v patici hradlo + drain na K, source na A, režim 24 V, U_GS = AIN2 × 11 při ≈ 5,7 mA.
  - Platí pro **N-kanál**. P-kanál se zasouvá obráceně: **source na K, hradlo + drain na A**; pak je napětí na K rovno |U_GS(th)|. Zasunutý jako N-kanál by vedl substrátovou diodou a firmware by změřil jen její úbytek (≈ 0,6 V) → takový výsledek označ jako „dioda / zkontroluj orientaci“.
  - Tento režim spouštěj jen po výslovném výběru uživatelem a s obrázkem orientace.
  - Při špatném zasunutí by hradlo logic-level MOSFETu dostalo až ≈ 20–22 V (napětí naprázdno zdroje proudu).

### IGBT
- U_GE(th): hradlo + kolektor na K, emitor na A, režim 24 V, stejně jako U_GS(th) MOSFETu.
- Diodu v pouzdře (anoda na emitoru) změř diodovým testem.
- IGBT od MOSFETu firmware spolehlivě nerozliší (T3 neumí budit 10–15 V). Typ vybírá uživatel, jinak vypiš „MOSFET/IGBT“.

### Tyristor / triak (citlivé typy)
Anoda (MT2) na T1, katoda (MT1) na T2, hradlo na T3, režim 24 V:
1. Bez hradla musí blokovat (T1 ≈ 20–22 V, napětí naprázdno).
2. Puls na hradlo (BASE_DRV, max ≈ 2,4 mA) → T1 klesne na ~1 V.
3. Hradlo vypnout: pokud zůstane sepnutý, přidržení je v pořádku.
4. Vypnout přes K2.
- Triak: stejně, hradlo kladné (jen kvadrant I).
- Běžné a výkonové typy (BT136/137/139, BTA16, BT151) potřebují 15–50 mA a nepodporují se.

### Baterie
Plus na T1, minus na T2, T3 volná. Baterie je zdroj, proto má vlastní vstupní sekvenci místo bodu 4 z kapitoly 1.

**Vstupní sekvence (do 15 V):**
1. **Předtest** (kapitola 1, bod 2): musí platit U1 > 0,2 V, U2 ≤ 0,2 V a U3 ≤ 0,2 V. Zdroj mezi T1 a T2 se rozdělí napůl, takže odhad napětí je U ≈ 2 × U1.
   - Jiná kombinace → nepřipojuj (obrácená polarita nebo zdroj na T3) a vyzvi k otočení.
   - Odhad > 15 V → jen zobraz napětí, svorky zůstanou odpojené.
2. **24 V vypni** (EN_BOOST = 0), jinak by zdroj proudu nabíjel měřený článek. Multiplexer zakázaný (MUX_EN = 0), K2 v klidu, K_ISO1 rozepnuté.
3. **Sepni K_ISO2** (T2 → měřicí zem). Počkej ≈ 5 ms a znovu čti ADC_1: teď ukazuje celé napětí U vůči měřicí zemi.
   - U musí být ≈ 2 × hodnota z předtestu (±10 %) a ≤ 15 V. Jinak K_ISO2 hned rozepni a skonči: zdroj není mezi T1 a T2.
4. **Zvol cestu** (K_ISO1 je pořád rozepnuté, takže K2 se smí přepnout):
   - U ≤ 2,2 V: K2 zůstane v klidu, T1 půjde přímo na AIN0 (MEASURE_HIGH).
   - U > 2,2 V: přepni K2 na 24V větev. T1 pak jde přes dělič 100k/10k na AIN2 a AIN0 vyšší napětí nikdy neuvidí.
5. **Sepni K_ISO1** a změř napětí naprázdno (OCV): AIN0 přímo, nebo AIN2 × 11.

**Měření:**
1. **Napětí naprázdno (OCV)** podle kroku 5.
2. **Vnitřní odpor:** K_BAT1 + PWM na Q_LOAD1, proud z AIN1 (1 mV/mA). R_i = ΔU / ΔI. Odpor zpětné cesty (kontakty) se odečte nulováním se zkratem.
3. **Proud a výkon:**
   - Výkon v MOSFETu I × (U_bat − I × 1 Ω) drž do ~1 W po dobu několika sekund.
   - Orientačně: AA 500 mA, Li-ion ~250 mA, 9 V ~100 mA, CR2032 ~10 mA.
   - Krátké pulzy 50 ms každou 1 s.
4. **Orientační kapacita:**
   - Test 2–5 s (OCV → zátěž → zotavení).
   - Stav nabití (SoC) podle tabulky OCV pro danou chemii, zdraví článku podle R_i.
   - Odhad: typická kapacita × SoC × zdraví (±20–30 %).
5. **Konec:** rozepni K_BAT1, pak K_ISO1, pak K_ISO2 a vrať K2 do klidu.

## 4. Ovládání

| Prvek | Chování |
|---|---|
| SW1 | vypínač (EN LDO). Nabíjení funguje i vypnuté, klidový odběr ≈ 20–50 µA (děliče). |
| SW2 = BTN1 (IO0) | uživatelské tlačítko, aktivní v L, umí probudit z RTC spánku. S RESET = režim nahrávání. |
| SW4 = BTN2 (IO39) | uživatelské tlačítko, aktivní v H (pull-down 100 kΩ). |
| SW3 | RESET (EN), firmware ho nečte. |
| LED1 (IO3) | stav, varování při napětí na svorkách. |

## 5. Nahrání firmwaru a první oživení

**Napájení:** ESP32 je napájený jen z článku (VBAT → AP2112K, zapíná ho SW1). Při nahrávání musí být připojený článek a SW1 zapnutý. Samotné USB bez článku nestačí, výstup TP4056 bez článku není stabilní.

**Před prvním připojením USB:** změřit +3V3 ≈ 3,3 V (SW1 zapnutý, článek připojený).

**První nahrání přes USB-C:**
1. Kabel USB-C s datovými vodiči (ne jen nabíjecí).
2. Držet SW2 (BTN1, IO0), stisknout a pustit SW3 (RESET), pustit SW2.
3. V PC se objeví COM port „USB JTAG/serial debug unit“ (VID 303A). Ovladač není potřeba.
4. Arduino IDE: deska „ESP32S3 Dev Module“, Flash Size 8 MB, PSRAM **Disabled** (FN8 nemá PSRAM), USB CDC On Boot: Enabled, Partition Scheme „8M with spiffs (3MB APP/1.5MB SPIFFS)“. Jde i esptool nebo ESP-IDF.
5. Po nahrání stisknout RESET. Další nahrávání obvykle resetuje čip samo přes USB.

**Záložní cesta přes UART0 (konektor J_DISP):**
- Pin 5 = IO43 (U0TXD), pin 8 = IO44 (U0RXD), pin 1 = GND. Na těchto pinech není nic jiného než konektor.
- Displej odpojit. Převodník USB-UART 3,3 V (CP2102, CH340): TX převodníku → pin 8, RX převodníku → pin 5, GND → pin 1. Napájení 5 V z převodníku nepřipojovat.
- Režim nahrávání stejně: SW2 + RESET.

**Proč se čip nedá „zabít“ firmwarem:**
- Zavaděč je v ROM čipu a nejde přepsat. SW2 + RESET ho spustí vždy, i s rozbitým firmwarem.
- Trvale ho vyřadí jen vypálení eFuse (secure boot, šifrování flash, vypnutí USB/JTAG nebo režimu nahrávání). Arduino, esptool ani ESP-IDF to samy nedělají; tyto volby nezapínat.
- Firmware nemá přenastavovat IO19/IO20 (USB). Jinak přestane fungovat automatický reset přes USB; SW2 + RESET funguje dál.

**Startovací piny (ověřeno v netlistu 10. 12. 2026):**
- IO0 (pin 5): pull-up R31 10 kΩ, SW2 na GND.
- EN (pin 4): R9 10 kΩ + C8 1 µF, SW3 na GND.
- IO45 (pin 51): pull-down R_BAT_PD1 10 kΩ → VDD_SPI 3,3 V pro flash v pouzdře.
- IO46 (pin 52): nezapojený, vnitřní pull-down ho drží v L. To je pro režim nahrávání nutné (IO0 = 0 a IO46 = 0).
- IO3: jen LED, s výchozími eFuse nemá vliv.
- USB: D+ (A6/B6) → R32 → pin 26 (IO20), D− (A7/B7) → R33 → pin 25 (IO19).

## 6. Paměť

- **Flash 8 MB stačí.** Aplikace s Wi-Fi, webovým serverem, displejem a měřením má typicky 1–1,5 MB (s Bluetooth ≈ 2 MB). Rozložení „8M with spiffs“ dává dva sloty po ≈ 3 MB (aktualizace přes Wi-Fi) a ≈ 1,5 MB pro soubory (web, fonty, uložená měření).
- **Omezením je RAM:** 512 kB SRAM, bez PSRAM, a část z ní spotřebuje Wi-Fi.
  - Displej: žádný celý snímek v paměti pro větší displej (320 × 240 × 2 B = 150 kB). Kreslit přímo, nebo LVGL s částečným bufferem (≈ 1/10 obrazovky).
  - Webový server přes HTTP, ne HTTPS (TLS spotřebuje hodně RAM).
  - Wi-Fi je při měření vypnutá, s měřením o paměť nesoupeří.
