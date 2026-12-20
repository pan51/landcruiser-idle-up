# Idle-up-Modul GRJ78 – Design-Review 2 und Platine Rev. E

20.12.2026 · zweiter Durchgang (Claude Fable 5.2). Geprüft: Stand Rev. D1 mit Firmware 1.2.0 einschließlich der Korrekturen des ersten Reviews. Ergebnis: Platine Rev. E (neu platziert und geroutet) und Firmware 1.3.0. Der erste Bericht bleibt als Verlauf im Ordner; wo er diesem widerspricht, gilt dieser.

## 1. Kurzfazit

Rev. D1 war nicht bestellreif: Zwei Korrekturen des ersten Reviews hielten der Nachprüfung nicht stand, und die als „offen“ notierten Punkte brauchten ein neues Layout. Rev. E behebt sie in der Platine statt im Kabel. Die KiCad-Designprüfung meldet 0 Verletzungen und 0 offene Verbindungen, die Netzliste stimmt Pin für Pin mit dem Soll überein, die Firmware baut ohne Warnungen und besteht 19 von 19 PC-Tests. Rev. E ist damit bestellfertig für Labor- und Fahrzeugtest. Vor dem Absenden bleiben zwei Handgriffe bei JLC: zwei Bauteile ohne LCSC-Nummer wählen und die Bauteillage in der Vorschau prüfen. Auf Hardware getestet ist weiterhin nichts.

## 2. Befunde

| Nr. | Schwere | Bereich | Befund | Fundstelle | Beleg | Lösung in Rev. E / FW 1.3.0 |
|---|---|---|---|---|---|---|
| 1 | kritisch | Sicherheit | Der Kabel-Workaround des ersten Reviews (1,2 kΩ an J1-5) schützt nicht. Omron nennt für den Anzug nur einen Höchstwert (≤ 80 % = 9,6 V); ein Relais kann deutlich darunter anziehen. 7,5 V an der Spule sind kein sicherer Aus-Zustand. Ein Masseschluss der LED-Leitung konnte das Relais also weiter an Q1 und Q2 vorbei einschalten. | J1-5, Netz DRAIN; Review 1 Nr. 6 | Omron G6K-Datenblatt (nachgeschlagen) | LED-Treiber Q3 (MMBT5401, R38 39k, R39 100k, R27 3k3). J1-5 hat keine Verbindung mehr zur Spule. |
| 2 | hoch | Versorgung | Die im ersten Review eingesetzte BAV21 ist eine 200-mA-Kleinsignaldiode. Der Ladestrom von C1 beim Einschalten und der Strom bis zum Auslösen der 1-A-Sicherung überlasten sie. | D1 | LCSC C64898 (nachgeschlagen); Stoßstrom BAV21 aus dem Gedächtnis | SM4007PL, 1 A, 1000 V, Stoßstrom 25 A, SOD-123FL mit passendem Footprint. |
| 3 | hoch | Funktion | Massebezug: Das Modul misst gegen Karosserie, das Steuergerät gegen EPA. Liefert der Generator unter Windenlast mehr Strom, steigt die Motormasse gegen die Karosserie, und die Anhebung sinkt um diesen Betrag – genau dann, wenn sie gebraucht wird. | Konzept; Review 1 Nr. 13 „offen“ | Rechnung | EPA-Messeingang an J1-5 (R40/R41, C28, D7, PA2). Die Firmware rechnet alle Werte auf EPA um; im Durchreichbetrieb hebt sich der Versatz exakt auf. Test 17. Am Fahrzeug bestätigen. |
| 4 | hoch | MCU | PA9/PA10 (UCPD1_DBCC1/2) lagen offen und können den 5,1-kΩ-Pull-down an PB6/PB4 einschalten. Bisher half nur die Firmware. | U5 Pin 19, 20 | DS12589 Tab. 12, Fußnote 6 (nachgeschlagen) | Beide Pins an Masse, zusätzlich weiter UCPD_DBDIS in der Firmware. |
| 5 | mittel | Eingang S1 | 0,3 mA Kontaktstrom bei 3,3 V sind für einen Kippschalter zu wenig. 12 V an J1-3 hätten PB4 zerstört (höchstens 5,5 V). | R29, R30 | DS12589 Tab. 14 (nachgeschlagen) | 10 kΩ nach +12 V (1,2 mA), Teiler 100k/39k, Klemmung D6. |
| 6 | mittel | Layout | Rev. D: Abblockkondensatoren 5–12 mm vom Pin, Pedalleitung 82 mm über die Platine, Massefläche in Inseln. | idleup.kicad_pcb | Auswertung | Neu platziert und geroutet: Abblockkondensatoren 1–2,5 mm am Pin, PED_VPA 19,8 mm, Unterseite fast durchgehend Masse. |
| 7 | mittel | Designregeln | Die Projektregeln standen auf Mindestabstand 0 und Mindestbreite 0. „0 Fehler“ bei Rev. D prüfte nur die Netzklasse. | idleup.kicad_pro | Datei | Regeln gesetzt: Abstand 0,2, Breite 0,25, Via 0,6/0,3, Loch zu Loch 0,5 mm. Gegenprobe mit absichtlichem Kurzschluss schlägt an. |
| 8 | mittel | Fertigung | STM32G431KBT3 bei LCSC nicht gefunden; Ferrit ohne Herstellernummer; C1 ohne LCSC-Nummer. | JLC_BOM.csv | lcsc.com (nachgeschlagen) | STM32G431KBT6 C529357 (−40 bis 85 °C, wie das Relais), BLM18AG601SN1D C19330, CL31A106KBHNNNE C13585 (X5R). |
| 9 | mittel | Fertigung | Die Drehwinkel der CPL kamen unverändert aus KiCad. JLC zählt bei ICs anders. | JLC_CPL.csv | Tabelle cpl_rotations_db.csv des Projekts JLCKicadTools (nachgeschlagen) | +270° für SOT-23, SOT-23-5, MSOP-8, LQFP-32 und G6K. In der JLC-Vorschau prüfen. |
| 10 | mittel | Firmware | Ausgang weit zu hoch (U4 oder DAC defekt) wurde erst nach 50 ms erkannt. | logic.c | Code | Mehr als 0,5 V zu hoch: Abschaltung nach 10 ms. Test 19. |
| 11 | mittel | Firmware | ADC-Takt synchron HCLK/1 verlangt einen Takt mit 50 % Tastgrad. | main.c | aus dem Gedächtnis (RM0440) | Asynchroner Systemtakt (RCC_CCIPR.ADC12SEL = 10). |
| 12 | gering | Firmware | DAC-Init wartete unbegrenzt auf DACxRDY. Der ST-Treiber wartet nur eine feste Zeit. | main.c | stm32g4xx_hal_dac.c (nachgeschlagen) | Begrenzte Wartezeit. |
| 13 | gering | Firmware | Die Anhebung wurde beim Verwenden nicht begrenzt, nur beim Speichern. | logic.c | Code | Begrenzung auf LIFT_MAX in jedem Schritt. |
| 14 | gering | Inbetriebnahme | Die Debug-Ausgabe (PA2) war nicht herausgeführt; Stufe 2 „mitlesen“ ging mit der Platine nicht. | U5 | Netzliste | PB3 (USART2_TX, AF7) an J2-6. |

Aus dem ersten Review nachgeprüft und bestätigt: ADC-Teiler 15k/20k, Verstärkung 1,667 mit DAC-Bereich 0,2–3,1 V, Q1 BSS138, R36 39 kΩ, Abschalten des USB-C-Pull-downs, Leerlauf- und Ausgangsprüfung in der Firmware.

## 3. Bestätigte Punkte

| Prüfpunkt | Ergebnis | Quelle |
|---|---|---|
| STM32G431KB LQFP32 | 1 VDD, 16 VSS, 17 VDD, 18 PA8, 19 PA9 (UCPD1_DBCC1), 20 PA10 (UCPD1_DBCC2), 7 PA2 = ADC1_IN3, 26 PB3 mit USART2_TX auf AF7; Eingangsspannung höchstens 4,0 V (TT), 5,5 V (FT_c); Einspeisestrom −5/0 mA | DS12589 (nachgeschlagen) |
| G6K-2F-Y, TPS7B6950, TLV75533 | Belegung wie im ersten Bericht; Datenblattseiten erneut gelesen | Omron, TI (nachgeschlagen) |
| Footprints | Alle Pads stimmen mit der KiCad-7-Bibliothek überein; die Designprüfung mit Bibliotheksvergleich meldet 0 Abweichungen | KiCad 7.0.11 |
| Netzliste Rev. E | 259 Pins gegen das Soll (Rev. D1 plus Änderungsliste) verglichen: keine Abweichung | Skript, `Netzliste_RevE.csv` |
| Designprüfung | 0 Verletzungen, 0 offene Verbindungen; 160 Bohrungen (104 Vias) | KiCad 7.0.11 |
| Gerber | direkt aus `idleup.kicad_pcb` erzeugt, gleiche Einstellungen wie Rev. D | kicad-cli |
| Firmware | arm-none-eabi-gcc 13.2, `-Wall -Wextra`: 0 Warnungen, 5836 Byte; Variante für das Nucleo-Board übersetzt | eigener Build |
| PC-Tests | 19 von 19, auch mit Address- und UB-Sanitizer | eigener Lauf |
| LCSC-Nummern | 29 von 31 Stücklistenzeilen geprüft | lcsc.com (nachgeschlagen) |

## 4. Offen und nicht prüfbar

| Punkt | Bewertung | Wie klären |
|---|---|---|
| Kein Grenzwert in Hardware für die Anhebung | Ein Einzelfehler in U4, im DAC oder in der Firmware kann bei aktivem Idle-up (S1 an, Handbremse angezogen) kurz ein zu hohes Pedalsignal ausgeben. Das Rücklesen schaltet nach 10–50 ms ab, das Relais fällt 10–20 ms später ab. | Idle-up nur im Leerlauf ohne eingelegten Gang benutzen. Für mehr Sicherheit: Begrenzerschaltung am Ausgang in einer späteren Revision. |
| Bauteillage bei JLC | Die Korrekturwinkel stammen aus einer Community-Tabelle, nicht von JLC. | Vorschau prüfen (README der Platine, Schritt 3). |
| D2 SMAJ24A, J1 43045-1212 | keine LCSC-Nummer ermittelt | im JLC-BOM-Tool wählen |
| Pedalwerte und ECU-Schwellen am GRJ78 | Werte vom FJ Cruiser mit gleichem Motor | Stufe 2: über J2-6 mitlesen, `config.h` anpassen |
| Masseversatz und EPA-Messung | nur gerechnet und simuliert | Unter Windenlast EPA-Wert in der Debug-Ausgabe beobachten |
| Registerzugriffe | RM0440 nicht geöffnet; Bitnamen gegen den CMSIS-Header, Abläufe teils gegen ST-Treiberquellen geprüft | Labortest auf NUCLEO-G431KB (`BOARD_NUCLEO 1`) und auf der Platine |
| Lastabwurf ohne zentrale Begrenzung | überlastet die SMAJ24A; Folge wäre eine ausgelöste Sicherung, also der Originalzustand | hinnehmbar; sonst größere TVS |
| 1-%-Teiler | Durchreichen bis ca. ±1,7 % ungenau, kleiner Sprung beim Umschalten | in Stufe 1 messen |
| Schaltplan | Die Zeichnungen zeigen Rev. D; für Rev. E gelten Änderungsblatt und Netzliste | Schaltplan in KiCad neu anlegen |
| Routing | Der zuerst vorgesehene Autorouter (Freerouting) durfte hier nicht ausgeführt werden. Geroutet hat ein eigener Rasterrouter (`werkzeuge/`); geprüft hat ihn die KiCad-Designprüfung. Von Hand nachoptimiert ist das Layout nicht. | bei Bedarf in KiCad nacharbeiten |
