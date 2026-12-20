# Idle-up-Modul GRJ78 – Design-Review Rev. D

20.12.2026 · geprüft: Schaltplan Rev. D, Platine Rev. D (idleup.kicad_pcb, Gerber, BOM, CPL), Firmware 1.1.0, Designdokument. Befunde wurden direkt korrigiert, soweit das ohne neues Layout ging. Ergebnis: Platine Rev. D1 (nur Stückliste und Bestückungsdruck geändert) und Firmware 1.2.0.

## 1. Kurzfazit

Rev. D war nicht bestellreif. Die Firmware ließ den USB-C-Pull-down an PB4/PB6 aktiv, wodurch Schalter und Handbremseneingang dauerhaft „low“ lesen können. Zudem waren D1 (40 V) und Q1 (30 V) für Bordnetzimpulse zu schwach ausgelegt, die ADC-Teiler schnitten VCPA = 5 V ab, und der DAC erreichte die angenommenen 5 V nicht. Mit Rev. D1 und Firmware 1.2.0 sind diese Punkte behoben; Kupfer, Lötstopp und Bohrdaten bleiben identisch mit Rev. D. Bestellreif ist Rev. D1 für Labor- und Fahrzeugtest (Stufen 1–3), wenn vorher die Bauteildrehungen in der JLC-Vorschau geprüft werden und 1,2 kΩ im Kabel an J1-5 sitzen. Für den Dauerbetrieb empfehle ich Rev. E mit Handlayout, EPA-Bezug und eigenem LED-Treiber.

## 2. Befunde

Status: **behoben** = in den Dateien korrigiert, **entschärft** = Maßnahme außerhalb der Platine, **offen** = braucht neues Layout oder Messung.

| Nr. | Schwere | Bereich | Befund | Fundstelle | Beleg | Vorschlag / Status |
|---|---|---|---|---|---|---|
| 1 | kritisch | Firmware / MCU | PB4 (S1) und PB6 (Handbremse) sind beim G431 auch UCPD1_CC2/CC1. Ein 5,1-kΩ-Pull-down für „Dead Battery“ wird über PA9/PA10 aktiviert, die auf der Platine offen liegen. Die Firmware schaltete ihn nicht ab. Folge: S1 kann dauernd „an“ lesen (Idle-up nie freigegeben), PB6 dauernd „angezogen“ (Firmware-Sperre wirkungslos, nur Q2 bleibt). | main.c gpio_init; U5 Pin 27, 29 | DS12589 Tab. 12, Fußnote 6 (nachgeschlagen); Bit PWR_CR3.UCPD_DBDIS im CMSIS-Header | Pull-down per UCPD_DBDIS abschalten. **behoben** (FW 1.2.0) |
| 2 | hoch | Versorgung | D1 B5819W sperrt nur 40 V. Die TVS D2 sitzt hinter D1, C1 hält +12V_SW. Ein negativer Impuls (ISO 7637-2 Puls 1, bis −150 V) liegt voll an D1 an. | D1, Netze +12V_IN/+12V_SW | Netzliste kicad_pcb; Impulspegel aus dem Gedächtnis | D1 = BAV21WQ-7-F (200 V, AEC-Q101, SOD-123, LCSC C17673947). Rev. E: TVS vor die Diode. **behoben** (Stückliste) |
| 3 | hoch | Relaistreiber | Q1 AO3400A verträgt 30 V. Sein Drain liegt über die Spule an +12V_SW, das die SMAJ24A bei starken Impulsen erst bei ca. 39 V begrenzt. | Q1 | LCSC C20917 (30 V, nachgeschlagen); Klemmspannung SMAJ24A aus dem Gedächtnis | Q1 = BSS138 (50 V, V_GS(th) ≤ 1,5 V, R_DS(on) ≤ 10 Ω bei 2,75 V, LCSC C52895). **behoben** (Stückliste) |
| 4 | hoch | ADC | Teiler 10k/20k: 5,0 V ergeben 3,33 V, mehr als VDDA = 3,3 V. VCPA/VCP2 werden bei ca. 4,95 V abgeschnitten, die Überspannungsprüfung S5 (5,5 V) greift nie. VPA2 bis 5,0 V ist nicht messbar. | R3, R6, R9, R12, R21, R23; config.h DIV_IN | DS12589: V_AIN = 0…VREF+ (nachgeschlagen) | Teiler 15k/20k (Messbereich 5,77 V), DIV_IN = 1,75. **behoben** |
| 5 | hoch | Ausgangsstufe | Der DAC liefert mit Puffer nur 0,2 V bis VREF+ − 0,2 V. Mit Verstärkung 1,556 endet der Ausgang bei 4,82 V statt 4,95 V. Die Firmware begrenzte den DAC auf 0–3,3 V. | R16, R19; logic.c | DS12589, DAC-Kennwerte (nachgeschlagen) | R16/R19 = 15 kΩ (Verstärkung 1,667, 0,33–4,97 V), DAC-Sollwert auf 0,2–3,1 V begrenzt. **behoben** |
| 6 | hoch | Sicherheit / Kabel | J1-5 ist direkt der Drain von Q1. Ein Masseschluss der LED-Leitung zieht das Relais an, an Q1 und an der Handbremsensperre Q2 vorbei. Ungewolltes Gas entsteht nur, wenn zusätzlich die Firmware hebt, aber zwei Sicherheitsebenen fallen weg. | J1-5, Netz DRAIN | Netzliste; Omron: Anzug ≤ 80 % (9,6 V) | 1,2 kΩ im Kabel direkt am Stecker: Spule dann höchstens 7,5 V, LED ca. 3 mA. Rev. E: LED über eigenen Transistor. **entschärft** (Doku), Layout offen |
| 7 | hoch | Firmware / Sicherheit | LIFT_MAX = 30 % von VCPA erlaubte bis 1,5 V Anhebung, das sind rund 40 % Pedalweg. Ohne Kalibrierung wurden 0,30 V angehoben. | config.h | Rechnung mit Toyota-Kennlinie | LIFT_MAX 10 % (0,5 V), DEFAULT_LIFT 3 % (0,15 V). Das ist eine Festlegung von mir; bei Bedarf nach der Messung anpassen. **behoben** |
| 8 | mittel | Firmware | War das Pedal seit dem Start getreten, lernte die Firmware diese Stellung als Leerlauf. Die Untergrenze lag dann bei Pedal + Anhebung. Der gelernte Leerlauf wurde nicht geprüft. | logic.c (pmin) | Logikanalyse, neuer Test 11 | Einschalten nur bei plausiblem Leerlauf (VPA 0,45–1,2 V, VPA2 1,15–2,1 V). **behoben** |
| 9 | mittel | Firmware / ECU | Ungleiche Kalibrierwerte können den Abstand VPA2 − VPA am ECU aus dem Fenster 0,4–1,2 V schieben. Das ECU setzt dann P2121 und fährt im Notlauf. Geprüft wurden nur die Eingänge. | logic.c | Toyota-Handbuch FJ Cruiser 1GR-FE, P2121 (nachgeschlagen) | Neuer Fehler 7: Ausgangsabstand bei angezogenem Relais 0,45–1,15 V. **behoben** |
| 10 | mittel | Grenzwerte | VPA 0,25–4,95 V und VPA2 ab 0,9 V lagen außerhalb der ECU-Schwellen (P2122 ≤ 0,4 V, P2123 ≥ 4,8 V, P2127 ≤ 1,2 V). | config.h | Toyota-Handbücher 1GR-FE/2GR-FE (nachgeschlagen) | VPA 0,40–4,80 V, VPA2 1,15–5,15 V. Am GRJ78 nachmessen. **behoben** |
| 11 | mittel | Handbremse | Mit 100k/33k erkennt PB6 „gelöst“ garantiert (V_IH = 0,7 × VDD = 2,31 V) erst ab 10 V an +12V_SW. Beim Anlassen liest die Firmware „angezogen“. | R36 | DS12589, I/O-Kennwerte (nachgeschlagen) | R36 = 39 kΩ: ab 8,5 V; bei 39 V liegen 10,6 V am Gate von Q2 (zulässig ±12 V). Q2 sperrt weiterhin in Hardware. **behoben** |
| 12 | mittel | Firmware / Flash | Nach Löschen und Schreiben wurde ohne Cache-Reset zurückgelesen. Der Daten-Cache kann den alten Inhalt liefern, die Kalibrierung gilt dann fälschlich als ungültig. | main.c cal_save | RM0440, FLASH_ACR DCRST/ICRST (aus dem Gedächtnis) | Caches aus, zurücksetzen, wieder an. **behoben** |
| 13 | mittel | Masse | EPA ist nicht verbunden. Beim Durchreichen hebt sich der Masseversatz auf, die Anhebung ändert sich aber um etwa den Versatz Karosserie–EPA (0,2 V Versatz ≈ 0,16 V), und der schwankt mit dem Windenstrom. | Konzept, J1 | Rechnung | Versatz unter Windenlast messen; Rev. E: EPA abgreifen und als Bezug messen. **offen** |
| 14 | mittel | Layout | Abblockkondensatoren weit vom Pin (Luftlinie): C9/C11 → VDD Pin 1 5,5–7,1 mm, C10 → Pin 17 9,7 mm, C6/C7 → VDDA 10,5–12,3 mm, C8 → NRST 11,3 mm, C19 → U4 8,8 mm. Die Pedalleitung PED_VPA läuft 82 mm über die Platine, die obere Massefläche zerfällt in 11 Inseln. | idleup.kicad_pcb | Auswertung mit KiCad 7.0.11 | Für Labor- und Fahrzeugtest tragbar (16 MHz, 16-fach-Mittelung, RC-Filter); Rev. E von Hand routen. **offen** |
| 15 | mittel | Genauigkeit | Eingangs- und Rückleseteiler mit 1 % sind unabhängig. Das Durchreichen kann um bis zu ca. ±2,5 % abweichen, beim Anziehen des Relais springt das ECU-Signal um diesen Betrag. | R3–R7, R21–R24 | Rechnung | In Stufe 1 messen, bei Bedarf 0,1 % einsetzen. **offen** |
| 16 | mittel | Versorgung | Ein ungedämpfter Lastabwurf (ISO 7637-2 Puls 5a) übersteigt die 400 W der SMAJ24A. | D2 | aus dem Gedächtnis | Fahrzeug mit zentral begrenztem Generator voraussetzen; Rev. E SMBJ/SMCJ. **offen** |
| 17 | gering | Firmware | Nach einem Überlauf von g_ms (49,7 Tage) öffnete sich das Kalibrierfenster erneut. | logic.c | neuer Test 14 | Zeitfenster gelatcht. **behoben** |
| 18 | gering | Firmware | Der Watchdog startete erst nach ADC- und DAC-Init, deren Warteschleifen keine Zeitgrenze haben. | main.c | Code | IWDG zuerst. **behoben** |
| 19 | gering | Firmware | Der Fehlerhandler ließ den DAC laufen: Bei klebendem Relais lag 128 ms lang das angehobene Signal an. | startup.c | Code | DAC im Fehlerhandler aus, R32/R33 ziehen auf 0 V. **behoben** |
| 20 | gering | Firmware | PB8 blieb analog; ST empfiehlt einen anderen Modus. | main.c | DS12589, Fußnote 7 | PB8 als Eingang. **behoben** |
| 21 | gering | Dokumentation | Der Schaltplan nummeriert die Ladungspumpe als C10/C11/R10, die Platine als C24/C25/R26. Auf der Platine ist C11 4,7 µF an +3V3 und R10 ein 20-k-Teilerwiderstand. | Schaltplan, Designdokument | Netzliste kicad_pcb | Designdokument korrigiert, Änderungsblatt in den Schaltplan-PDFs. Schaltplanquelle neu zeichnen. **behoben** (Doku) |
| 22 | gering | Dokumentation | Lochabstand 46 × 32 statt 47 × 33 mm; Relais nur bis 85 °C, Kontakte Ag mit Goldauflage; „U1 nur für Opamps“ (versorgt auch U2); C27-Filter 2,7 ms statt 10 ms; Toyota-Werte als „1NZ-FE“ zitiert. | Designdokument, READMEs | Omron-Datenblatt, KiCad | korrigiert. **behoben** |
| 23 | gering | Platine | Die M3-Löcher sind durchkontaktiert und an GND. Auf Metall montiert entsteht eine zweite Masseverbindung parallel zu J1-2. | H1–H4 | KiCad | isoliert montieren. **offen** (Hinweis im README) |
| 24 | gering | Platine | D3 Pin 1 hat nur einen Wärmefallensteg; zwei Überlappungen im Bestückungsdruck (LED2, Q2). | DRC | KiCad-DRC | unkritisch. **offen** |
| 25 | gering | Eingänge | J1-3 und J1-6 haben keinen ESD-Schutz. Wird J1-3 versehentlich an 12 V gelegt, fließen ca. 11 mA über 1 kΩ in PB4. | R29, R37 | aus dem Gedächtnis | Rev. E: größere Serienwiderstände bzw. TVS-Array an J1. **offen** |
| 26 | gering | Bedienung | Bei angezogener Handbremse kann ein Gang eingelegt sein (Schaltgetriebe). | Konzept | — | nur im Leerlauf benutzen; Neutralschalter als Erweiterung. **offen** |
| 27 | gering | Platine | PA2 (Debug-TX) ist nicht herausgeführt; die Debug-Ausgabe geht nur auf dem Nucleo. | U5 Pin 7 | Netzliste | Rev. E: Testpad. **offen** |

## 3. Bestätigte Punkte

| Prüfpunkt | Ergebnis | Quelle |
|---|---|---|
| G6K-2F-Y Belegung und Polung | Spule 1 (+) / 8 (−), COM 3/6, Ruhekontakt 2/7, Arbeitskontakt 4/5. Die Spule ist gepolt; die Platine legt Pin 1 an +12V_SW. Padraster 3,2/2,2/2,2 mm, Reihen 7 mm, Pads 1,8 × 0,8 mm wie im Footprint. | Omron G6K-Datenblatt, S. 5 (nachgeschlagen) |
| G6K Kennwerte | 12 V: 1315 Ω, 9,1 mA, Anzug ≤ 80 %, Abfall ≥ 10 %, Anzug- und Abfallzeit je ≤ 3 ms, Umgebung −40 bis 85 °C | Omron-Datenblatt (nachgeschlagen) |
| TPS7B6950-Q1 SOT-23-5 | 1 IN, 2 NC, 3 und 4 GND, 5 OUT – Footprint und Netzliste stimmen. IN bis 40 V (45 V für 200 ms), Ausgangskondensator 2,2–100 µF effektiv, R_θJA 210 °C/W | TI SLVSCJ8B (nachgeschlagen) |
| TLV75533 SOT-23-5 | 1 IN, 2 GND, 3 EN, 4 NC, 5 OUT; EN liegt an +5V – stimmt | TI SBVS320D (nachgeschlagen) |
| STM32G431KB LQFP32 | PA0 Pin 5 ADC12_IN1, PA1 Pin 6 ADC12_IN2, PA3 Pin 8 ADC1_IN4, PA4 Pin 9 DAC1_OUT1, PA5 Pin 10 DAC1_OUT2, PA6 Pin 11 ADC2_IN3, PA7 Pin 12 ADC2_IN4, PB0 Pin 13 ADC1_IN15, VSSA 14, VDDA/VREF+ 15, PB4 27, PB5 28, PB6 29, PB8-BOOT0 31; alle Analogpins TT_a. Firmware-Kanäle stimmen. | DS12589 Tab. 12 (nachgeschlagen) |
| Netzliste gegen Schaltplan | J1 1–12, U5, K1, Q1, Q2, D3 (1 GND, 2 Gate, 3 Pumpknoten), D5 (1 GND, 2 +3V3, 3 PB6), U3/U4 (MCP6002-Belegung), Verstärkungs- und Teilernetze stimmen; Abweichungen nur bei den Bezeichnern (Befund 21) | idleup.kicad_pcb; MCP6002- und BAT54S-Belegung aus dem Gedächtnis |
| Ladungspumpe | Gate ca. 2,7–2,8 V, Abfall über R26 × C25 = 10 ms; Q2 entlädt C25 sofort | Rechnung |
| Gerber | Mit KiCad 7.0.11 aus idleup.kicad_pcb neu erzeugt: Kupfer, Lötstopp, Paste, Kontur und Bohrdatei sind bitgleich mit der gelieferten Rev.-D-ZIP, Bestückungsdruck mit „Silkscreen ohne Lötstoppflächen“ ebenfalls. Die Gerber passen also zur Platine. | eigener Vergleich |
| DRC | 0 offene Verbindungen; Leiterbahnen 0,3 mm, Vias 0,6/0,3 mm, Randabstand 0,5 mm, PTH und NPTH (J1-Haltestifte) in der Bohrdatei | KiCad 7.0.11 |
| LCSC-Nummern | alle 17 eingetragenen Nummern passen zu Wert, Gehäuse und Toleranz; neu eingetragen C22809 (15k), C23153 (39k), C17673947 (BAV21WQ-7-F), C52895 (BSS138) | lcsc.com (nachgeschlagen) |
| Firmware-Build | arm-none-eabi-gcc 13.2.1, `-Wall -Wextra`: 0 Warnungen, 5500 Byte Flash | eigener Build |
| PC-Tests | 16 von 16 Szenarien bestanden, auch mit `-fsanitize=address,undefined` | eigener Lauf |
| Startcode, Linker | FPU vor `main` freigeschaltet (CPACR), Vektortabelle 16 + 102 Einträge, Flash 126 KB + Kalibrierseite 0x0801F800 (Page 63 bei 2-KB-Pages), Stack 2 KB | Code, Disassembly |
| Zeitverhalten | 6 Wandlungen × 16 × (47,5 + 12,5) Takte bei 16 MHz = 0,36 ms pro Schleife | Rechnung; Takte aus RM0440 (aus dem Gedächtnis) |
| Watchdog beim Flash-Löschen | Page Erase max. 24,47 ms; IWDG-Zeit mindestens 120 ms (LSI 29,5–34 kHz) | DS12589 (nachgeschlagen) |
| Relais-Umschaltlücke | höchstens ca. 3 ms gegen 0,5 s Erkennungszeit des ECU (P2120–P2128, P2121) | Omron-Datenblatt; Toyota-Handbuch 1GR-FE (nachgeschlagen) |
| Pedalkennlinie 1GR-FE | VPA 0,5–1,1 V / 2,6–4,5 V, VPA2 1,2–2,0 V / 3,4–5,0 V; fallen beide Kanäle aus, bleibt die Drosselklappe geschlossen | Toyota-Handbuch FJ Cruiser 2007, 1GR-FE (nachgeschlagen) |
| Registerzugriffe | ADC: DEEPPWD aus, ADVREGEN, > 20 µs warten, ADCAL, ADEN/ADRDY, SMPR 47,5 Takte, Oversampling 16× mit Shift 4, SQR1; DAC: MCR = 0 (Puffer an), DACxRDY; IWDG: Prescaler /16, Reload 256; USART2 BRR 138 (0,6 % Abweichung), PA2 AF7 – plausibel | RM0440 (aus dem Gedächtnis), Bitnamen im CMSIS-Header bestätigt |

## 4. Nicht prüfbar

| Punkt | Warum | Wie klären |
|---|---|---|
| Pedalwerte und ECU-Schwellen am GRJ78 | Kein GRJ78-Handbuch verfügbar; Werte stammen vom FJ Cruiser mit gleichem Motor | Stufe 2: über die Debug-Ausgabe und Techstream mitlesen, config.h anpassen |
| ECU-Verhalten in der Umschaltlücke und Lernen des Leerlaufwerts | Eingangsbeschaltung des ECU und Lernlogik („learned value“ bei P2121) unbekannt | Stufe 3: Relais mehrfach umschalten, OBD auf DTCs und Pedalwerte; prüfen, ob die Anhebung nach Minuten nachlässt |
| Drehung in JLC_CPL.csv | JLC dreht manche Gehäuse anders als KiCad; ohne JLC-Upload nicht feststellbar | In der JLC-Bestückungsvorschau Pin 1 bzw. Kathode bei Q1, Q2, D1–D5, U1–U5 und K1 kontrollieren |
| Registerdetails aus dem Gedächtnis | RM0440 konnte ich nicht öffnen | Labortest Stufe 1 auf dem NUCLEO-G431KB: Messwerte gegen Multimeter, Kalibrierung speichern und neu starten, Debugger anhalten |
| ISO-7637- und EMV-Verhalten | braucht Labor | Mindestens Anlassen, Lastwechsel und Winde im Fahrzeug mit Oszilloskop an +12V_SW und VPA beobachten |
| Lieferbarkeit der Erweiterungsteile | Bestand ändert sich | Beim Upload im JLC-BOM-Tool |
| Schaltplan-Quelle | Die Schaltplan-PDFs liegen ohne Quelldatei vor | Änderungsblatt beachten; Schaltplan in KiCad neu anlegen (Rev. E) |
