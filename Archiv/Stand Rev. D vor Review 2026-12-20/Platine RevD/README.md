# Idle-up-Modul GRJ78 – Platine Rev. D

Leerlaufanhebung per Schalter für den Windenbetrieb, Toyota Land Cruiser GRJ78 (1GR-FE).
Das Modul sitzt zwischen dem elektronischen Gaspedal und dem Motorsteuergerät. Es reicht die Signale VPA/VPA2 durch und gibt bei eingeschaltetem Idle-up pro Kanal max(Pedal, Sollwert) aus. Ohne Strom, bei einem Reset oder Absturz verbindet das Relais das Pedal direkt mit dem Steuergerät.

Stand: 20.12.2026 – Entwurf. Vor der Bestellung prüfen (siehe unten).

## Eckdaten

- 54 × 40 mm, 2 Lagen, 1,6 mm FR4, Masseflächen auf beiden Seiten
- 4 × M3-Befestigungsloch in den Ecken (Abstand 47 × 33 mm)
- **Neu in Rev. D:** Handbremseneingang an J1-6 (Kontakt gegen Masse = angezogen). Q2 zieht das Gate des Relaistreibers auf 0 V, solange die Handbremse gelöst oder die Leitung offen ist. Die Firmware liest den Zustand zusätzlich über PB6.
- **Seit Rev. C:** R32/R33 (100 kΩ) gegen Masse an PA4/PA5. Ist der DAC hochohmig (Reset, Ausfall), liegt der Ausgang auf 0 V statt undefiniert. Das Steuergerät erkennt das als Fehler, auch wenn das Relais klebt.
- Seit Rev. B kleinere Gehäuse: Opamps MSOP-8 (MCP6002T-E/MS), Verpolschutz B5819W (SOD-123), TVS SMAJ24A (SMA), C1 in 1206, SWD-Leiste im Raster 1,27 mm
- Leiterbahnen ≥ 0,3 mm, Abstand ≥ 0,2 mm, Vias 0,6/0,3 mm (JLC-Standard)
- 81 Bauteile, alles SMD auf der Oberseite, außer J1 (Micro-Fit, THT, von JLC mitbestückbar) und J2 (SWD, 1,27 mm, nicht bestücken)
- DRC: 0 Fehler, 0 offene Verbindungen (nur Hinweise zum Bestückungsdruck)

## Anschluss J1 (Molex Micro-Fit 3.0, 2×6, 43045-1212)

| Pin | Signal | Pin | Signal |
|---|---|---|---|
| 1 | +12 V Klemme 15 (Sicherung 1 A im Kabel) | 7 | VPA vom Pedal |
| 2 | Masse | 8 | VPA2 vom Pedal |
| 3 | Schalter S1 (schaltet gegen Masse) | 9 | VCPA (5 V vom ECU, Abgriff) |
| 4 | LED „Idle-up aktiv“ + (Vorwiderstand 2,2 k auf der Platine) | 10 | VCP2 (5 V vom ECU, Abgriff) |
| 5 | LED „Idle-up aktiv“ − | 11 | VPA zum ECU |
| 6 | Handbremse: Kontakt gegen Masse = angezogen | 12 | VPA2 zum ECU |

Der Deutsch-DTM-Stecker sitzt im Kabel (z. B. DTM04-12PA / DTM06-12SA). Im Y-Adapter am Gaspedal laufen VCPA, VCP2, EPA und EPA2 direkt vom Pedal zum Steuergerät durch. Von VPA und VPA2 gehen Pedal- und ECU-Seite getrennt zum Modul. EPA/EPA2 nicht mit der Modulmasse verbinden.

## Dateien

- `idleup.kicad_pcb` – KiCad-Platine (KiCad 7, öffnet auch in 8/9)
- `JLC_Gerber_idleup_RevD.zip` – Gerber- und Bohrdaten zum Hochladen bei JLC
- `JLC_BOM.csv`, `JLC_CPL.csv` – Stückliste und Bestückungspositionen für die JLC-Bestückung
- `Bestueckungsplan.pdf` – Bauteilbezeichnungen und Lage
- `Platine RevD Oberseite Unterseite.png` – Ansicht beider Lagen
- `Idle-up-Modul GRJ78 Gesamtschaltplan.pdf` – Schaltplan (Bauteilwerte gelten unverändert; Gehäuse siehe Stückliste)

## Handbremsenkontakt

Am besten ein eigener Mikroschalter am Handbremshebel, der gegen Masse schaltet. Der Originalschalter der Warnleuchte geht auch, wenn er nur gegen Masse schaltet und die Leitung im gelösten Zustand über die Lampe auf 12 V liegt. Am Fahrzeug messen: gelöst mindestens 10 V, angezogen unter 1 V. Liegt dort zusätzlich der Bremsflüssigkeitsschalter parallel, würde ein niedriger Füllstand als angezogene Handbremse gelten – dann den eigenen Schalter nehmen.

## Vor der Bestellung prüfen

1. **Relais K1 (Omron G6K-2F-Y DC12):** Belegung laut KiCad-Bibliothek: Spule 1/8, COM 3/6, Ruhekontakt (NC) 2/7, Arbeitskontakt (NO) 4/5. Pin 1 als Spulen-Plus ist mit dem Omron-Datenblatt abzugleichen. Bei falscher Polung zieht das Relais nicht an – das Auto bleibt dann im Originalzustand.
2. **JLC-Teilenummern:** Für Standardwiderstände und -kondensatoren sind LCSC-Nummern eingetragen. Diese Teile ordnet das JLC-BOM-Tool über die Herstellernummer zu: STM32G431, TPS7B6950-Q1, TLV75533, MCP6002, G6K, BAT54S, B5819W, SMAJ24A, Micro-Fit, Ferrit, 10 µF/50 V. Wenn der STM32G431KBT3 (bis 125 °C) nicht lieferbar ist, geht auch der STM32G431KBT6 (bis 85 °C).
3. **Drehung in der Bestückungsvorschau:** Bei SOT-23, SOIC, LQFP und dem Relais die Lage von Pin 1 in der JLC-Vorschau kontrollieren und die Drehung bei Bedarf korrigieren.

## Erste Inbetriebnahme

1. Ohne Fahrzeug: 12 V über Labornetzteil mit Strombegrenzung (100 mA). +5V_A und +3V3 messen.
2. Firmware über J2 (SWD) flashen, z. B. mit dem ST-LINK eines NUCLEO-G431KB.
3. Pedal mit zwei Potis an 5 V simulieren (VCPA/VCP2 auf 5 V). Durchreichen, Anheben und Bypass prüfen. Wird der Debugger angehalten, muss das Relais abfallen.
4. Im Fahrzeug: zuerst nur Eingänge mitlesen, dann Durchreichen, dann die Anhebung. Dabei per OBD auf Fehlercodes achten.
