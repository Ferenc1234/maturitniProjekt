# Pravidla pro firmware

Hardware je bezpečný jen tehdy, když firmware dodržuje tato pravidla. Názvy signálů a GPIO jsou v [hardware.md](hardware.md).

## 1. Bezpečnost (vždy, před každým měřením)

1. **Po startu** jsou všechna relé rozepnutá (pull-downy), 24 V je vypnuté a multiplexer zakázaný.
2. **Předtest svorek:**
   - Opakovaně čti ADC_1/2/3 aspoň 40 ms (zachytí i střídavé napětí). Napětí na svorce = U_ADC × 168.
   - Záporné napětí se čte jako 0 V. Zdroj mezi dvěma svorkami se ale přes vybíjecí rezistory rozdělí zhruba na ±U/2, takže **aspoň jedna svorka vždy ukáže kladné napětí**.
   - Pokud je kterákoli svorka > 0,2 V, jde o aktivní zdroj (nabitý kondenzátor, baterie, síť).
3. **K_ISO** (připojení měřicího jádra) spínej jen když jsou **všechny svorky ≤ 3 V**.
4. **K_BAT** (zátěž baterie) spínej jen když je **plus na T1 a napětí ≤ 15 V**. Nikdy nespínej K_ISO a K_BAT stejné svorky současně. Výjimkou je měření baterie (kapitola 3, Baterie), kdy K_ISO1 snímá napětí a K_BAT1 nese zátěž.
5. Při napětí > 3 V: zobraz varování, rozsviť LED a počkej, až vybíjení (600 kΩ) sníží napětí. Ukazuj odpočet.
6. **K2** přepínej jen při rozepnutém K_ISO1: rozepnout K_ISO → počkat → zkontrolovat ≤ 3 V → přepnout K2 → sepnout K_ISO. K_ISO drž sepnuté jen po dobu převodu.
7. **Je připojené USB (VBUS_DET)?** Měření blokuj, protože nabíječka spojuje zem testeru s ochranným vodičem.
8. Wi-Fi/BT jsou při měření vypnuté a zapínají se až po něm.
9. Konzole přes **USB-CDC**, ne UART0 (jeho piny budí displej).

## 2. Kalibrace

| Co | Jak | Kdy |
|---|---|---|
| Rozsahy R (1k–1M) | přesný známý rezistor na T1–T2; uloží se R_ref + R_on multiplexeru | jednou (NVS) |
| Nulování R | zkratované svorky (odpor kontaktů relé/patice ≈ 0,3–0,8 Ω) a otevřené svorky (svod) | před měřením |
| LC | f₀ bez součástky a f₁ s připnutým C21 (1 nF) → C₀ a L₂ | před měřením C/L |
| Rozptylová C | otevřené svorky → odečíst | před měřením C |
| Zdroj proudu 24 V | přesný rezistor (např. 1 kΩ) v režimu 24 V → I_zdroj ≈ 5,7 mA | jednou |
| U_DRV (buzení báze) | K_ISO3 rozepnuto → AIN3 změří BASE_DRV pro několik střid PWM | jednou / při startu |

## 3. Měřicí postupy

### Odpor
1. Vyber rozsah (S2–S5) tak, aby R_x ≈ R_ref.
2. Spusť převod AIN0 (20 SPS, 50/60Hz filtr).
3. Vypočti R_x = R_ref · U / (2,5 − U) a odečti R_on a kontakty.
4. Klasifikace E12 pracuje s intervalem ±3σ. Při překryvu se dvěma hodnotami vypiš obě.

### Kondenzátor
- **Malé (pF – 100 nF):** LC metoda. Sepni S7 a změř kmitočet přes PCNT. C_x = C₀ · ((f₀/f_x)² − 1).
- **Velké (10 nF – 10 mF):** nabíjení přes R_ref z 2,5 V. ADS1220 v režimu turbo (až 2000 SPS), proložení τ = RC. Elektrolyt plusem na T1.
- **Vybití před dalším měřením:** pomalu přes K2 (dělič 110 kΩ), nebo řízeně přes K_BAT + zátěž (napětí ≤ 15 V).

### Cívka
LC metoda: L_x je paralelně k L₂ (22 µH), L_x = L₂ · L_p / (L₂ − L_p). Přesnost klesá s poměrem L_x / L₂, proto nuluj těsně před měřením.

### Dioda, LED, Zenerova dioda
- **Do 2,4 V:** rozsah 1k nebo 10k, AIN0 = Vf. Anoda na T1.
- **Zener, modrá/bílá LED, 24 V:**
  1. Sepni K2.
  2. Zapni 24 V.
  3. Odečti AIN2 × 11 (dělič).
  4. Proud I_DUT = I_zdroj − U / 110 kΩ.

### Bipolární tranzistor
- NPN: C-B-E = T1-T3-T2.
- PNP: E-B-C = T1-T3-T2 (báze se budí pod emitor).
- I_B = (U_DRV − U_AIN3) / 1 kΩ, I_C = (2,5 − U_AIN0) / R_ref, hFE = I_C / I_B.
- Typ a orientaci pozná firmware z diodových testů B-E a B-C. Když je součástka otočená, vyzve k otočení.

### MOSFET
- **Logic-level:** D-G-S = T1-T3-T2, rampa U_GS z PWM, prah při zvoleném I_D.
- **U_GS(th) do ~20 V:** piny 5-6-7 = T1-T1-T2 (hradlo + drain na T1), režim 24 V, U_GS = AIN2 × 11 při ≈ 5,7 mA.
  - Tento režim spouštěj jen po výslovném výběru uživatelem a s obrázkem orientace.
  - Při špatném zasunutí by hradlo logic-level MOSFETu dostalo až 20 V.

### Tyristor / triak (citlivé typy)
Anoda (MT2) na T1, katoda (MT1) na T2, hradlo na T3, režim 24 V:
1. Bez hradla musí blokovat (T1 ≈ 20 V).
2. Puls na hradlo (BASE_DRV) → T1 klesne na ~1 V.
3. Hradlo vypnout: pokud zůstane sepnutý, přidržení je v pořádku.
4. Vypnout přes K2.

### Baterie
1. **Napětí naprázdno (OCV):**
   - Článek ≤ 2,4 V: přímo na AIN0 (K2 v klidu, multiplexer vypnutý).
   - Vyšší napětí: K2 sepnuté, **24 V vypnuté** (jinak zdroj proudu nabíjí měřený článek), AIN2 × 11.
2. **Vnitřní odpor:** K_BAT1 + PWM na Q_LOAD1, proud z AIN1 (1 mV/mA). R_i = ΔU / ΔI. Odpor zpětné cesty (kontakty) se odečte nulováním se zkratem.
3. **Proud a výkon:**
   - Výkon v MOSFETu I × (U_bat − I × 1 Ω) drž do ~1 W po dobu několika sekund.
   - Orientačně: AA 500 mA, Li-ion ~250 mA, 9 V ~100 mA, CR2032 ~10 mA.
   - Krátké pulzy 50 ms každou 1 s.
4. **Orientační kapacita:**
   - Test 2–5 s (OCV → zátěž → zotavení).
   - Stav nabití (SoC) podle tabulky OCV pro danou chemii, zdraví článku podle R_i.
   - Odhad: typická kapacita × SoC × zdraví (±20–30 %).
