# Idle-up-Modul GRJ78 – Platine Rev. D1

Leerlaufanhebung per Schalter für den Windenbetrieb, Toyota Land Cruiser GRJ78 (1GR-FE).
Das Modul sitzt zwischen dem elektronischen Gaspedal und dem Motorsteuergerät. Es reicht die Signale VPA/VPA2 durch und gibt bei eingeschaltetem Idle-up pro Kanal max(Pedal, Sollwert) aus. Ohne Strom, bei einem Reset oder Absturz verbindet das Relais das Pedal direkt mit dem Steuergerät.

Stand: 20.12.2026 – Entwurf, nach Design-Review als Rev. D1. Vor der Bestellung prüfen (siehe unten).

**Rev. D1:** Kupfer, Lötstopp und Bohrdaten sind identisch mit Rev. D. Geändert sind nur Bauteilwerte und der Bestückungsdruck („Rev.D1“):

| Bauteil | Rev. D | Rev. D1 | Grund |
|---|---|---|---|
| D1 | B5819W (40 V) | BAV21WQ-7-F (200 V), LCSC C17673947 | negative Impulse nach ISO 7637-2 (Puls 1) liegen voll an D1, weil die TVS dahinter sitzt |
| Q1 | AO3400A (30 V) | BSS138 (50 V), LCSC C52895 | +12V\_SW erreicht bei Impulsen bis ca. 39 V (Klemmspannung SMAJ24A) |
| R3, R6, R9, R12, R21, R23 | 10 kΩ | 15 kΩ, LCSC C22809 | mit 10k/20k lag VCPA = 5 V am ADC bei 3,33 V > VDDA, Messung abgeschnitten |
| R16, R19 | 18 kΩ | 15 kΩ, LCSC C22809 | DAC liefert gepuffert nur 0,2–3,1 V; Verstärkung 1,667 statt 1,556 erreicht wieder 5 V |
| R36 | 33 kΩ | 39 kΩ, LCSC C23153 | PB6 erkennt „gelöst“ ab 8,5 V statt 10 V an +12V\_SW |

Firmware ab 1.2.0 verwenden; 1.1.0 rechnet mit den alten Werten.

## Eckdaten

- 54 × 40 mm, 2 Lagen, 1,6 mm FR4, Masseflächen auf beiden Seiten
- 4 × M3-Befestigungsloch in den Ecken (Abstand 46 × 32 mm), durchkontaktiert und mit GND verbunden – bei Montage auf Metall entsteht eine zweite Masseverbindung, ggf. isoliert montieren
- **Neu in Rev. D:** Handbremseneingang an J1-6 (Kontakt gegen Masse = angezogen). Q2 zieht das Gate des Relaistreibers auf 0 V, solange die Handbremse gelöst oder die Leitung offen ist. Die Firmware liest den Zustand zusätzlich über PB6.
- **Seit Rev. C:** R32/R33 (100 kΩ) gegen Masse an PA4/PA5. Ist der DAC hochohmig (Reset, Ausfall), liegt der Ausgang auf 0 V statt undefiniert. Das Steuergerät erkennt das als Fehler, auch wenn das Relais klebt.
- Seit Rev. B kleinere Gehäuse: Opamps MSOP-8 (MCP6002T-E/MS), Verpolschutz SOD-123 (seit Rev. D1 BAV21WQ-7-F), TVS SMAJ24A (SMA), C1 in 1206, SWD-Leiste im Raster 1,27 mm
- Leiterbahnen ≥ 0,3 mm, Abstand ≥ 0,2 mm, Vias 0,6/0,3 mm (JLC-Standard)
- 81 Bauteile, alles SMD auf der Oberseite, außer J1 (Micro-Fit, THT, von JLC mitbestückbar) und J2 (SWD, 1,27 mm, nicht bestücken)
- DRC (KiCad 7.0.11): 0 offene Verbindungen; zwei Überlappungen im Bestückungsdruck, eine Wärmefalle mit nur einem Steg (D3 Pin 1)

## Anschluss J1 (Molex Micro-Fit 3.0, 2×6, 43045-1212)

| Pin | Signal | Pin | Signal |
|---|---|---|---|
| 1 | +12 V Klemme 15 (Sicherung 1 A im Kabel) | 7 | VPA vom Pedal |
| 2 | Masse | 8 | VPA2 vom Pedal |
| 3 | Schalter S1 (schaltet gegen Masse) | 9 | VCPA (5 V vom ECU, Abgriff) |
| 4 | LED „Idle-up aktiv“ + (Vorwiderstand 2,2 k auf der Platine) | 10 | VCP2 (5 V vom ECU, Abgriff) |
| 5 | LED „Idle-up aktiv“ − (= Drain Q1, 1,2 kΩ im Kabel direkt am Stecker!) | 11 | VPA zum ECU |
| 6 | Handbremse: Kontakt gegen Masse = angezogen | 12 | VPA2 zum ECU |

Der Deutsch-DTM-Stecker sitzt im Kabel (z. B. DTM04-12PA / DTM06-12SA). Im Y-Adapter am Gaspedal laufen VCPA, VCP2, EPA und EPA2 direkt vom Pedal zum Steuergerät durch. Von VPA und VPA2 gehen Pedal- und ECU-Seite getrennt zum Modul. EPA/EPA2 nicht mit der Modulmasse verbinden.

**J1-5 im Kabel absichern:** J1-5 ist direkt der Drain von Q1. Ohne Widerstand zieht ein Masseschluss der LED-Leitung das Relais an, vorbei an Q1 und der Handbremsensperre Q2. 1,2 kΩ (0,25 W) unmittelbar am Stecker in die J1-5-Leitung setzen und einschrumpfen. Die LED bekommt dann ca. 3 mA, bei einem Masseschluss dahinter liegen höchstens 7,5 V an der Spule (Anzug erst ab 9,6 V).

## Dateien

- `idleup.kicad_pcb` – KiCad-Platine (KiCad 7, öffnet auch in 8/9)
- `JLC_Gerber_idleup_RevD1.zip` – Gerber- und Bohrdaten zum Hochladen bei JLC (neu erzeugt mit KiCad 7.0.11, Silkscreen ohne Lötstoppflächen)
- `JLC_BOM.csv`, `JLC_CPL.csv` – Stückliste und Bestückungspositionen für die JLC-Bestückung
- `Bestueckungsplan.pdf` – Bauteilbezeichnungen und Lage
- `Platine RevD Oberseite Unterseite.png` – Ansicht beider Lagen
- `Idle-up-Modul GRJ78 Gesamtschaltplan.pdf` – Schaltplan Rev. D mit Änderungsblatt Rev. D1 auf Seite 1; Werte und Bezeichnungen gelten laut Stückliste und Platine

## Handbremsenkontakt

Am besten ein eigener Mikroschalter am Handbremshebel, der gegen Masse schaltet. Der Originalschalter der Warnleuchte geht auch, wenn er nur gegen Masse schaltet und die Leitung im gelösten Zustand über die Lampe auf 12 V liegt. Am Fahrzeug messen: gelöst mindestens 8,5 V (Rev. D1), angezogen unter 1 V. Liegt dort zusätzlich der Bremsflüssigkeitsschalter parallel, würde ein niedriger Füllstand als angezogene Handbremse gelten – dann den eigenen Schalter nehmen.

## Vor der Bestellung prüfen

1. **Relais K1 (Omron G6K-2F-Y DC12):** geprüft gegen das Omron-Datenblatt (Draufsicht): Spule 1 (+) / 8 (−), COM 3/6, Ruhekontakt 2/7, Arbeitskontakt 4/5, Padraster 3,2/2,2/2,2 mm, Reihenabstand 7 mm. Platine stimmt (Pin 1 an +12V\_SW). Relais nur bis 85 °C Umgebung.
2. **JLC-Teilenummern:** Alle eingetragenen LCSC-Nummern sind am 20.12.2026 gegen lcsc.com geprüft und passen zu Wert und Gehäuse. Hinweis: C3/C5 (C15850) sind 25 V X5R, C11 (C1779) 25 V X5R. Diese Teile ordnet das JLC-BOM-Tool über die Herstellernummer zu: STM32G431, TPS7B6950-Q1, TLV75533, MCP6002, G6K, BAT54S, B5819W, SMAJ24A, Micro-Fit, Ferrit, 10 µF/50 V. Wenn der STM32G431KBT3 (bis 125 °C) nicht lieferbar ist, geht auch der STM32G431KBT6 (bis 85 °C).
3. **Drehung in der Bestückungsvorschau:** Bei SOT-23 (Q1, Q2, D3, D5), SOT-23-5 (U1, U2), SOD-123 (D1, D4), SMA (D2), MSOP-8 (U3, U4), LQFP-32 (U5) und dem Relais die Lage von Pin 1 bzw. der Kathode in der JLC-Vorschau kontrollieren und die Drehung bei Bedarf korrigieren. Die CPL-Werte stammen aus KiCad; JLC dreht manche Gehäuse anders.

## Erste Inbetriebnahme

1. Ohne Fahrzeug: 12 V über Labornetzteil mit Strombegrenzung (100 mA). +5V_A und +3V3 messen.
2. Firmware 1.2.0 über J2 (SWD) flashen, z. B. mit dem ST-LINK eines NUCLEO-G431KB. Option-Bytes: nSWBOOT0 = 0, nBOOT0 = 1, BOR\_LEV = 4, IWDG\_SW = 0.
3. Pedal mit zwei Potis an 5 V simulieren (VCPA/VCP2 auf 5 V). Durchreichen, Anheben und Bypass prüfen. Wird der Debugger angehalten, muss das Relais abfallen.
4. Im Fahrzeug: zuerst nur Eingänge mitlesen, dann Durchreichen, dann die Anhebung. Dabei per OBD auf Fehlercodes achten.
