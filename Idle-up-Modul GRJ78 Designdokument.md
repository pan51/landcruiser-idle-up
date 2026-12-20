# Idle-up-Modul GRJ78 – Designdokument

Dec 20, 2026 · @pan51

Das Modul hebt am Toyota Land Cruiser GRJ78 (1GR-FE, elektronisches Gaspedal) per Schalter die Leerlaufdrehzahl an, damit die Lichtmaschine beim Windenbetrieb mehr Strom liefert. Es sitzt als Zwischenstecker zwischen Gaspedal und Motorsteuergerät, ähnlich einem Throttle-Controller, und reicht die Pedalsignale ohne Anhebung unverändert durch.

Stand: Platine Rev. E (nach zwei Design-Reviews neu platziert und geroutet), Firmware 1.3.0. Entwurf, noch nicht auf Hardware getestet. Was Rev. E ändert, steht im Abschnitt „Rev. E im Überblick“ direkt hierunter und im Bericht „Design-Review 2“. Das Dokument beschreibt durchgehend Rev. E; frühere Stände sind als solche bezeichnet. Die Schaltplanzeichnungen zeigen noch Rev. D, für Rev. E gelten Änderungsblatt und Netzliste.

## Rev. E im Überblick

| Thema | Lösung in Rev. E |
| --- | --- |
| LED „Idle-up aktiv“ | Eigener Treiber Q3 (MMBT5401) mit R38 39 kΩ, R39 100 kΩ, R27 3,3 kΩ. LED zwischen J1-4 und Fahrzeugmasse. Die Relaisspule ist über den Stecker nicht mehr erreichbar; der Kabelwiderstand an J1-5 entfällt (er hätte ohnehin nicht geschützt, weil das Relais unter 9,6 V anziehen kann). |
| J1-5 | EPA-Messeingang: R40/R41 100 kΩ gegen +3V3, C28 10 nF, Klemmung D7, PA2 (ADC1\_IN3). Die Firmware rechnet alle Spannungen auf EPA um; Restrisiko R10 entfällt, wenn EPA angeschlossen ist. |
| S1 | R30 10 kΩ nach +12 V (1,2 mA Kontaktstrom), R29 100 kΩ, R42 39 kΩ, C26, Klemmung D6. PB4 ohne internen Pull-up. |
| D1 | SM4007PL (1 A, 1000 V, SOD-123FL) statt BAV21. |
| PA9/PA10 | an Masse (USB-C-Pull-down an PB4/PB6 auch ohne Firmware aus). |
| Debug | PB3 (USART2\_TX) an J2-6; J2 hat sechs Pins. |
| Mikrocontroller | STM32G431KBT6 (−40 bis 85 °C, bei LCSC lieferbar). |
| Layout | Relais direkt am Stecker, Pedalleitungen ca. 20 mm, Abblockkondensatoren 1–2,5 mm am Pin, Unterseite fast durchgehend Masse, Versorgung 0,5 mm. Designprüfung mit gesetzten Mindestwerten: 0 Verletzungen. |
| Firmware 1.3.0 | Masseausgleich über EPA, schnelle Abschaltung bei grobem Ausgangsfehler (10 ms), ADC-Takt asynchron, 19 PC-Tests. |

## Zweck und Anforderungen

Der GRJ78 hat anders als ältere Modelle keinen Idle-up-Eingang am Motorsteuergerät. Die Anhebung entsteht deshalb, indem das Modul dem Steuergerät ein leicht getretenes Gaspedal meldet.

| Nr. | Anforderung | Umsetzung |
| --- | --- | --- |
| A1 | Leerlaufanhebung per Schalter, Zielwert einlernbar | Untergrenze der Pedalsignale, Kalibrierung über S1 |
| A2 | Volle Pedalfunktion auch bei aktiver Anhebung | Ausgabe = max(Pedal, Untergrenze) pro Kanal |
| A3 | Nur im Stand mit angezogener Handbremse | Handbremseneingang J1-6; Sperre in Hardware (Q2) und Firmware (PB6); Lösen schaltet sofort ab |
| A4 | Bei jedem Fehler Originalzustand | Relais mit Ruhekontakt, dynamische Ansteuerung, Plausibilitätsprüfungen |
| A5 | Pedal-Hall-ICs nicht belasten | Opamp-Puffer mit 100 kΩ Vorwiderstand |
| A6 | Fahrzeugtauglich | Verpolschutz, TVS, Automotive-LDO; Einsatz im Innenraum, Umgebung −40 bis 85 °C (begrenzt durch Relais G6K und TLV75533) |
| A7 | Kompakt, bei JLC komplett bestückbar | 54 × 40 mm, SMD einseitig, Micro-Fit-Stecker |

Nicht Teil des Designs ist eine geregelte Drehzahl. Das Modul stellt eine feste Pedalstellung ein, unter Last sinkt die Drehzahl etwas.

## Fahrzeugschnittstelle

Das Gaspedal liefert zwei unabhängige Hall-Signale, VPA und VPA2, mit eigener 5-V-Versorgung (VCPA, VCP2) und eigener Masse (EPA, EPA2). Beide Kennlinien sind parallel, VPA2 liegt etwa 0,8 V höher. Das Steuergerät vergleicht beide und geht bei Abweichung in den Notlauf.

| Signal | Losgelassen | Vollgas | Quelle |
| --- | --- | --- | --- |
| VPA | 0,5–1,1 V | 2,6–4,5 V | Toyota-Reparaturhandbuch FJ Cruiser 2007, 1GR-FE |
| VPA2 | 1,2–2,0 V | 3,4–5,0 V | Toyota-Reparaturhandbuch FJ Cruiser 2007, 1GR-FE |
| VCPA, VCP2 | 5 V | 5 V | Versorgung vom Steuergerät |

Die Werte stammen aus dem Handbuch des FJ Cruiser mit gleichem Motor (1GR-FE), nicht aus einem GRJ78-Handbuch. Am GRJ78 müssen sie gemessen werden, bevor die Grenzwerte in der Firmware final sind.

Wichtige Fehlercodes des Steuergeräts (Toyota-Handbücher 1GR-FE/2GR-FE): P2122 (VPA ≤ 0,4 V), P2123 (VPA ≥ 4,8 V), P2127 (VPA2 ≤ 1,2 V bei losgelassenem Pedal), P2128 (VPA2 ≥ 4,8 V bei VPA 0,4–3,45 V), P2121 (Abstand VPA2 − VPA unter 0,4 V oder über 1,2 V für 0,5 s) und P2138 (beide Signale gleichzeitig zu niedrig). Die Erkennung braucht 0,5 s, bei einigen Codes 2 s. Fallen beide Kanäle aus, hält das Steuergerät die Drosselklappe geschlossen; fällt einer aus, fährt es im Notlauf mit dem verbleibenden.

### Anschluss über Y-Adapter

Das Modul wird über ein Y-Kabel mit Pedalstecker und Pedalbuchse eingeschleift, ohne den Kabelbaum zu schneiden. Zum Modul führt ein Molex-Micro-Fit-3.0-Stecker (43025-1200, 2 × 6), der in J1 auf der Platine passt. Wie das Kabel gebaut wird, steht im Abschnitt „Y-Kabel bauen“.

| J1-Pin | Signal | Richtung |
| --- | --- | --- |
| 1 | +12 V Klemme 15, Sicherung 1 A im Kabel | Versorgung |
| 2 | Masse (Fahrzeugmasse), auch für S1 | Versorgung |
| 3 | Schalter S1, schaltet gegen Masse | Eingang |
| 4 | LED „Idle-up aktiv“ + (3,3 kΩ auf der Platine), LED-Kathode an Fahrzeugmasse | Ausgang |
| 5 | EPA: Abgriff der Sensormasse, nur Messung (Rev. E) | Eingang |
| 6 | Handbremse: Kontakt gegen Masse = angezogen | Eingang |
| 7 | VPA vom Pedal | Eingang |
| 8 | VPA2 vom Pedal | Eingang |
| 9 | VCPA (Abgriff) | Eingang |
| 10 | VCP2 (Abgriff) | Eingang |
| 11 | VPA zum Steuergerät | Ausgang |
| 12 | VPA2 zum Steuergerät | Ausgang |

VCPA, VCP2, EPA und EPA2 laufen im Adapter 1:1 vom Pedal zum Steuergerät. Das Modul greift VCPA und VCP2 nur ab. EPA und EPA2 werden nicht mit der Modulmasse verbunden, damit kein Versorgungsstrom über die Sensormasse fließt. Seit Rev. E greift J1-5 EPA über 100 kΩ nur zum Messen ab.

Folge: Das Modul misst gegen Karosseriemasse, das Steuergerät gegen EPA. Beim Durchreichen hebt sich ein Masseversatz auf. Die Anhebung selbst ändert sich aber um etwa den Versatz (bei 0,2 V Versatz rund 0,16 V), und der Versatz schwankt mit dem Windenstrom. Das galt bis Rev. D1 und gilt weiter, wenn J1-5 offen bleibt.

**Rev. E:** J1-5 ist der EPA-Messeingang. Die LED hängt über den Treiber Q3 an J1-4; ein Kurzschluss der LED-Leitung nach Masse oder 12 V kann das Relais nicht mehr schalten.

### Y-Kabel bauen

Ein fertiges Kabel gibt es nicht. Das Y-Kabel wird aus zwei Toyota-Pedalsteckern und einem Molex-Stecker gebaut. Es steckt zwischen Pedal und Fahrzeugkabelbaum; der Kabelbaum bleibt unverändert, und ohne Kabel ist das Fahrzeug im Originalzustand.

**Belegung des Pedalsteckers.** Laut Toyota-Reparaturhandbuch 2GR-FE, Seite ES-351 (Stecker A17, Kabelbaumseite; online bei manualslib.com); für den 1GR-FE mit derselben Pedalauswertung gleich erwartet:

| Pin | Signal | Bedeutung |
| --- | --- | --- |
| 1 | VCP2 | 5 V Versorgung Sensor 2 |
| 2 | EPA2 | Masse Sensor 2 |
| 3 | VPA2 | Signal Sensor 2 |
| 4 | VCPA | 5 V Versorgung Sensor 1 |
| 5 | EPA | Masse Sensor 1 |
| 6 | VPA | Signal Sensor 1 |

Für den GRJ78 ist diese Belegung nicht belegt. Vor dem Bau messen (Schritt 1 unten).

**Teile**

| Menge | Teil | Hinweis |
| --- | --- | --- |
| 1 Satz | 6-poliger Toyota-Pedalstecker, Stecker und Buchse (Sumitomo TS 025, für FJ Cruiser 1GR-FE unter 90980-12303 geführt), mit Kontakten und Dichtungen | Vorher am Fahrzeug mit dem Original vergleichen. Erhältlich als Satz bei eBay oder AliExpress, oder mit angecrimpten Leitungen („Pigtail“) bei Ballenger Motorsports |
| 1 | Molex 43025-1200, Micro-Fit-3.0-Buchsengehäuse 2 × 6 | Gegenstück zu J1 |
| 12 | Molex 43030-0007, Crimpkontakt für 0,2–0,5 mm² | einige Reserve |
| ca. 6 m | FLRY-B 0,5 mm² in mehreren Farben | |
| 1 | Sicherungshalter fliegend mit 1-A-Flachsicherung | in J1-1, nah an der Abgriffstelle |
| je 1 | Kippschalter (gegen Masse schaltend), LED ohne Vorwiderstand | Der Vorwiderstand sitzt auf der Platine (3,3 kΩ, ca. 3 mA) |
| | Schrumpfschlauch, Gewebeband | |

Werkzeug: Crimpzange für Micro-Fit und für TS-025-Kontakte (zur Not eine Crimpzange für offene Kontakte 0,25–1,5 mm²), Multimeter, Ausstechnadel für Steckkontakte.

**Verdrahtung**

| Von (Pedalseite, Stecker ins Pedal) | Nach (Fahrzeugseite, Buchse für den Kabelbaum) | Abzweig zum Modul |
| --- | --- | --- |
| Pin 6 VPA | – (aufgetrennt) | J1-7 |
| – | Pin 6 VPA | J1-11 |
| Pin 3 VPA2 | – (aufgetrennt) | J1-8 |
| – | Pin 3 VPA2 | J1-12 |
| Pin 4 VCPA | Pin 4 VCPA, durchgehend | J1-9 |
| Pin 1 VCP2 | Pin 1 VCP2, durchgehend | J1-10 |
| Pin 5 EPA | Pin 5 EPA, durchgehend | J1-5 |
| Pin 2 EPA2 | Pin 2 EPA2, durchgehend | kein Abzweig |

Weitere Leitungen an J1: J1-1 +12 V Zündung über 1-A-Sicherung, J1-2 Fahrzeugmasse, J1-3 Schalter (andere Seite an Masse), J1-4 LED-Anode (Kathode an Masse), J1-6 Handbremskontakt (schließt bei angezogener Handbremse gegen Masse).

Die Pinnummern stehen auf dem Molex-Gehäuse eingeprägt. Vor dem Crimpen mit der Beschriftung von J1 auf der Platine vergleichen.

Hinweise:

- Die durchgehenden Leitungen nicht auftrennen, sondern abisolieren und den Abzweig anlöten oder anspleißen, dann schrumpfen. So hängt die Funktion des Pedals nie an einer Verbindung zum Modul.
- Die Strecke Pedal–Steuergerät im Y-Kabel kurz halten (20–30 cm), die Abzweigleitung zum Modul nach Einbauort (typisch 0,5–1 m). VPA und VPA2 jeweils mit ihrer EPA-Leitung verdrillen.
- +12 V und Masse für das Modul nicht aus dem Pedalstecker nehmen, sondern von einer Zündungsplus-Quelle mit eigener Sicherung und von einem Massepunkt der Karosserie.

**Schritte**

1. **Belegung am Fahrzeug messen.** Stecker am Pedal lassen, Zündung ein, mit Rückseiten-Messspitzen gegen Karosseriemasse messen: VCPA und VCP2 ca. 5 V; VPA bei losgelassenem Pedal 0,5–1,1 V, getreten 2,6–4,5 V; VPA2 losgelassen 1,2–2,0 V, getreten 3,4–5,0 V; EPA und EPA2 nahe 0 V. Weicht die Belegung von der Tabelle ab, die Verdrahtung nach der Messung richten.
2. **Kabel bauen** nach der Tabelle oben.
3. **Durchgang prüfen** (Kabel nicht im Fahrzeug): jede durchgehende Leitung Pedalseite–Fahrzeugseite und zum Abzweig; VPA Pedalseite nur mit J1-7, VPA Fahrzeugseite nur mit J1-11, entsprechend VPA2 mit J1-8 und J1-12; kein Schluss zwischen Leitungen.
4. **Ohne Modul im Fahrzeug testen.** In einen zweiten Micro-Fit-Stecker zwei Brücken setzen: 7–11 und 8–12. Damit ist das Kabel elektrisch wie das Original. Y-Kabel einstecken, Prüfstecker in den Modulabzweig, Motor starten und fahren: Gas normal, keine Warnleuchte, keine Fehlercodes P2120–P2138.
5. **Erst dann das Modul anschließen** und mit dem Labortest (Abschnitt „Inbetriebnahme und Tests“) weitermachen.

## Systemarchitektur

Das Relais K1 entscheidet, welches Signal das Steuergerät sieht: im Ruhezustand das Pedal direkt, bei Idle-up den Ausgang des Moduls. Das Modul liest das Pedal dauernd mit und gibt immer mindestens das Pedalsignal aus.

*Diagram: Ohne Idle-up geht das Pedal direkt zum Steuergerät (Signalpfad je Kanal · Ruhekontakt direkt, Arbeitskontakt über das Modul)*

Die gestrichelte Linie ist die Ladungspumpe: Nur solange die Firmware läuft, hält sie das Relais. Zusätzlich misst der ADC VCPA und VCP2 als Bezug.

### Betriebsarten

| Betriebsart | Relais | Ausgang des Moduls | Steuergerät sieht |
| --- | --- | --- | --- |
| Aus (Normalfall) | offen | folgt dem Pedal | Pedal direkt |
| Einschalten | zieht an (20 ms) | folgt dem Pedal | Modul = Pedal |
| Aktiv | angezogen | max(Pedal, Untergrenze), Rampe 1 s | Modul |
| Ausschalten | nach Rampe 0 offen | folgt dem Pedal | wieder Pedal direkt |
| Kalibrierung | offen | folgt dem Pedal | Pedal direkt |
| Fehler | offen, gesperrt bis Zündung aus | folgt dem Pedal | Pedal direkt |

## Hardware

Die Schaltung besteht aus acht Teilen: Versorgung, Eingangspuffer, Referenzmessung, EPA-Messung, Mikrocontroller, Ausgangsstufe mit Rücklesen, Relais mit dynamischer Ansteuerung und Handbremseneingang.

### Versorgung und Schutz

| Bauteil | Funktion | Auslegung |
| --- | --- | --- |
| F1, 1 A im Kabel | Leitungsschutz | Flachsicherung an Klemme 15 |
| D1 SM4007PL | Verpolschutz | 1 A, 1000 V, Stoßstrom 25 A, ca. 0,8 V Abfall bei ca. 40 mA (Rev. D1 hatte eine BAV21 mit 200 mA, zu schwach für Einschalt- und Sicherungsstrom). Rev. D: B5819W (40 V) hätte negative Impulse nach ISO 7637-2 (Puls 1) nicht überstanden, weil die TVS hinter der Diode sitzt |
| D2 SMAJ24A | Spannungsspitzen, Lastabwurf | TVS 400 W, 24 V Sperrspannung |
| C1 10 µF/50 V, C2 100 nF | Eingangspuffer | C1 X5R (1206), C2 X7R |
| U1 TPS7B6950-Q1 | +5V\_A für die Opamps und für U2 | 40 V Eingang (45 V für 200 ms), 150 mA, automotive, Last ca. 15 mA |
| U2 TLV75533 | +3V3 für den Mikrocontroller | aus +5V\_A, 500 mA |
| FB1 + 1 µF + 100 nF | VDDA (ADC/DAC-Referenz) | Ferrit 600 Ω |

Die Opamps hängen an der 5-V-Schiene von U1, die auch U2 und damit den Controller versorgt. Dadurch kann kein Ausgang Richtung Steuergerät über ca. 5,1 V steigen, auch bei einem Fehler im Controller nicht. Die TVS begrenzt starke Impulse auf ca. 39 V; ein ungedämpfter Lastabwurf (ISO 7637-2 Puls 5a) übersteigt die 400 W der SMAJ24A. Das Fahrzeug sollte einen zentral begrenzten Generator haben (Puls 5b), sonst in einer späteren Revision eine größere TVS vorsehen.

### Eingangspuffer (VPA, VPA2)

Jeder Pedalkanal läuft über 100 kΩ und 1 nF auf einen Spannungsfolger (U3, MCP6002 an 5 V, rail-to-rail). Danach teilt 15 kΩ/20 kΩ (Rev. D1, vorher 10 kΩ/20 kΩ) auf 2,86 V bei 5 V, 1 kΩ und 100 nF puffern den ADC-Eingang. Messbereich 0–5,77 V.

- Der Hall-IC sieht nur 100 kΩ plus einen CMOS-Eingang, praktisch keine Last.
- Ist das Modul stromlos, begrenzt der 100-kΩ-Widerstand den Strom über die Schutzdioden des Opamps auf unter 50 µA. Das Pedalsignal zum Steuergerät bleibt dabei unverfälscht.
- Der 1-nF-Kondensator filtert Hochfrequenz (Zeitkonstante 0,1 ms).

### Referenzmessung (VCPA, VCP2)

Die beiden 5-V-Versorgungen des Steuergeräts gehen ungepuffert über 15 kΩ/20 kΩ an den ADC (Belastung 0,14 mA). Mit dem Teiler 10 kΩ/20 kΩ aus Rev. D lagen 5,0 V am ADC bei 3,33 V, also über VDDA = 3,3 V: Der Wert war abgeschnitten und die Prüfung auf Überspannung wirkungslos. Die Firmware rechnet alle Pedalwerte als Anteil dieser Spannungen. Schwankungen der 5 V heben sich so auf.

### EPA-Messung (seit Rev. E)

J1-5 greift die Sensormasse EPA des Steuergeräts ab. R40 (100 kΩ) führt sie an PA2, R41 (100 kΩ) zieht PA2 auf +3V3, C28 (10 nF) filtert mit 0,5 ms, D7 (BAT54S) klemmt. Am Pin liegt damit (EPA + 3,3 V) / 2; die Firmware rechnet zurück. Messbar sind −3,3 bis +3,3 V, ausgewertet werden ±0,3 V. Über die Leitung fließen höchstens 17 µA in die Sensormasse. Bleibt J1-5 offen, liest die Firmware 3,3 V, verwirft den Wert und arbeitet ohne Ausgleich.

### Ausgangsstufe und Rücklesen

Der DAC des Mikrocontrollers liefert mit eingeschaltetem Puffer nur 0,2 V bis VDDA − 0,2 V = 3,1 V (Datenblatt DS12589). U4 (MCP6002) verstärkt seit Rev. D1 mit 1 + 10 kΩ/15 kΩ = 1,667 auf 0,33 bis ca. 4,97 V (Grenze: Opamp an 5 V). Mit 1,56 (Rev. D) war bei 4,82 V Schluss. Danach folgen 100 Ω und 10 nF gegen Störungen. Ein Teiler 15 kΩ/20 kΩ führt jeden Ausgang zurück an den ADC. So prüft und korrigiert die Firmware, was tatsächlich am Ausgang anliegt. Seit Rev. C hält je ein 100-kΩ-Widerstand (R32, R33) den Opamp-Eingang auf 0 V, wenn der DAC hochohmig ist, etwa im Reset oder bei einem Ausfall des Controllers.

### Relais und Ladungspumpe

K1 (Omron G6K-2F-Y DC12, 2 Wechsler, Kontakte Ag mit Goldauflage, Spule 1315 Ω/9,1 mA, Anzug max. 9,6 V, Abfall min. 1,2 V, Umgebung −40 bis 85 °C) schaltet beide Signale. Belegung laut Omron-Datenblatt (Draufsicht): Spule 1 (+) / 8 (−), COM 3/6, Ruhekontakt 2/7, Arbeitskontakt 4/5. Die Spule ist gepolt; die Platine legt Pin 1 an +12V\_SW. Im Ruhezustand ist das Pedal direkt mit dem Steuergerät verbunden.

Die Spule wird nicht über einen statischen Pin geschaltet, sondern über eine Ladungspumpe:

1. PA8 gibt ein Rechteck aus, das die Firmware in jedem Schleifendurchlauf umschaltet (500 Hz).
2. R25 (470 Ω) und C24 (1 µF) koppeln es auf die Doppeldiode D3 (BAT54S), die den Gate-Kondensator C25 (100 nF) auf ca. 2,7 V lädt.
3. Q1 (seit Rev. D1 BSS138, 50 V; vorher AO3400A mit nur 30 V, obwohl +12V\_SW bei Impulsen bis ca. 39 V erreicht) schaltet die Spule gegen Masse, D4 ist die Freilaufdiode.
4. Bleibt das Rechteck aus, entlädt R26 (100 kΩ) den Gate-Kondensator in ca. 10–15 ms und das Relais fällt ab.

Hinweis: Der Übersichtsschaltplan nummeriert diese Teile noch als C10, C11, R10. Gültig sind die Bezeichnungen der Platine und der Stückliste (C24, C25, R26); R10 ist auf der Platine ein 20-kΩ-Teilerwiderstand, C11 der 4,7-µF-Kondensator an +3V3.

Ein statisch hoher oder tiefer Pin kann das Relais also nicht halten. Die externe LED „Idle-up aktiv“ hängt seit Rev. E am Treiber Q3 (PNP), der den Drain von Q1 über 39 kΩ abtastet. Sie zeigt weiter den tatsächlichen Zustand der Spulenansteuerung, die Spule selbst liegt aber nicht mehr am Stecker.

### Bedienung und Anzeige

- S1 (Kippschalter gegen Masse): Rev. E zieht J1-3 über 10 kΩ auf +12 V (1,2 mA Kontaktstrom), danach Teiler 100 kΩ/39 kΩ, 100 nF und Klemmdioden D6 an PB4. Offene Leitung oder 12 V an der Leitung gelten als „aus“.
- Status-LED2 auf der Platine an PB5 für Blinkcodes.
- BOOT0 (PB8) über 10 kΩ an Masse.
- SWD-Leiste J2 im 1,27-mm-Raster zum Flashen, seit Rev. E mit Pin 6 für die Debug-Ausgabe (PB3).

### Handbremseneingang (seit Rev. D)

Idle-up ist nur bei angezogener Handbremse möglich. Die Sperre wirkt in Hardware, unabhängig von der Firmware.

- J1-6 erwartet einen Kontakt gegen Masse: geschlossen = angezogen. R34 (10 kΩ an +12V\_SW) zieht die Leitung bei gelöster Handbremse oder offener Leitung auf 12 V.
- R35/R36 (100 kΩ/39 kΩ, Rev. D1; vorher 33 kΩ) teilen auf ca. 3,1 V bei 12 V, C27 (100 nF) filtert mit ca. 2,7 ms.
- Q2 (AO3400A) schaltet bei gelöster Handbremse durch und zieht das Gate von Q1 (Speicher der Ladungspumpe) auf 0 V. Das Relais kann dann nicht anziehen, egal was die Firmware tut.
- Derselbe Knoten geht über R37 (10 kΩ) und die Klemmdioden D5 an PB6. Die Firmware liest so denselben Zustand.
- Angezogen gilt die Leitung unter ca. 1 V. PB6 erkennt „high“ garantiert ab 0,7 × VDD = 2,31 V (DS12589), das braucht mindestens 8,5 V an +12V\_SW (mit 33 kΩ waren es 10 V). Beim Anlassen kann die Spannung darunter fallen; dann liest die Firmware kurz „angezogen“, Q2 sperrt das Relais aber weiter. Bei 39 V (TVS-Klemmung) liegen 10,6 V am Gate von Q2 (zulässig ±12 V).
- PB4 und PB6 sind beim STM32G4 zugleich die USB-C-Leitungen CC2/CC1 mit einem 5,1-kΩ-Pull-down für „Dead Battery“, den PA9/PA10 einschalten können. In Rev. E liegen PA9/PA10 an Masse; zusätzlich schaltet die Firmware den Pull-down seit 1.2.0 ab (PWR\_CR3.UCPD\_DBDIS).

Am zuverlässigsten ist ein eigener Mikroschalter am Handbremshebel. Der Originalschalter der Warnleuchte geht auch, wenn er nur gegen Masse schaltet. Liegt dort der Bremsflüssigkeitsschalter parallel, gilt ein niedriger Füllstand als angezogene Handbremse.

### Pinbelegung STM32G431KB

| Pin | Funktion | Signal |
| --- | --- | --- |
| PA0 | ADC1\_IN1 | VPA (gepuffert) |
| PA1 | ADC1\_IN2 | VPA2 (gepuffert) |
| PA6 | ADC2\_IN3 | VCPA |
| PA7 | ADC2\_IN4 | VCP2 |
| PB0 | ADC1\_IN15 | Rücklesen VPA-Ausgang |
| PA3 | ADC1\_IN4 | Rücklesen VPA2-Ausgang |
| PA4 | DAC1\_OUT1 | Sollwert VPA (R32 100 kΩ gegen Masse) |
| PA5 | DAC1\_OUT2 | Sollwert VPA2 (R33 100 kΩ gegen Masse) |
| PA8 | GPIO | Ladungspumpe Relais |
| PB8 | BOOT0 | 10 kΩ gegen Masse, Firmware schaltet den Pin auf Eingang |
| PB4 | GPIO | Schalter S1 |
| PB5 | GPIO | Status-LED |
| PB6 | GPIO | Handbremse, low = angezogen |
| PA2 | ADC1\_IN3 | EPA-Messung (Rev. E) |
| PB3 | USART2\_TX | Debug-Ausgabe an J2-6 (Rev. E) |
| PA9, PA10 | – | an Masse (Rev. E) |
| PA13, PA14 | SWD | Programmierung |

Die Zuordnung ist gegen das Datenblatt DS12589 (Tabelle 12, LQFP32) geprüft: PA0 Pin 5 ADC12\_IN1, PA1 Pin 6 ADC12\_IN2, PA2 Pin 7 ADC1\_IN3, PA3 Pin 8 ADC1\_IN4, PA4 Pin 9 DAC1\_OUT1, PA5 Pin 10 DAC1\_OUT2, PA6 Pin 11 ADC2\_IN3, PA7 Pin 12 ADC2\_IN4, PB0 Pin 13 ADC1\_IN15, PB3 Pin 26 USART2\_TX, PB4 Pin 27, PB5 Pin 28, PB6 Pin 29, PB8 Pin 31.

## Firmware

Die Firmware (Version 1.3.0, ca. 5,8 KB) läuft ohne Betriebssystem in einer festen 1-ms-Schleife auf dem STM32G431KB mit internem 16-MHz-Takt. Sie ist auf Registerebene geschrieben (CMSIS, ohne HAL) und in Hardwarezugriff und Steuerlogik getrennt.

| Datei | Inhalt |
| --- | --- |
| src/main.c | Takt, ADC, DAC, GPIO, Watchdog, Flash, UART, Hauptschleife |
| src/logic.c | Steuerlogik, hardwareunabhängig, auf dem PC testbar |
| src/config.h | alle Parameter und Grenzwerte |
| src/startup.c, stm32g431kb.ld | Startcode, Vektortabelle, Speicheraufteilung |
| test/test\_logic.c | PC-Test der Logik in 19 Szenarien |

### Ablauf einer Millisekunde

1. SysTick setzt den 1-ms-Takt.
2. ADC1 misst VPA, VPA2 und beide Rücklesewerte, ADC2 misst VCPA und VCP2. Jeder Wert ist 16-fach hardwaregemittelt, seit Rev. E kommt die EPA-Messung dazu; alle sieben Messungen dauern ca. 0,42 ms.
3. Die Steuerlogik berechnet Sollwerte, prüft Plausibilität und führt den Zustandsautomaten.
4. Beide DAC-Kanäle werden geschrieben.
5. PA8 wird umgeschaltet, wenn das Relais angezogen sein soll und kein Fehler vorliegt.
6. LED und Debug-Ausgabe werden bedient, der Watchdog wird nachgetriggert.

### Berechnung der Ausgabe

Seit 1.3.0 zieht die Firmware zuerst die gemessene EPA-Spannung von VPA, VPA2, VCPA und VCP2 ab. Gerechnet wird also gegen die Sensormasse, so wie das Steuergerät misst. Alle Pedalwerte werden dann als Anteil der zugehörigen Referenz gerechnet: p1 = VPA / VCPA, p2 = VPA2 / VCP2.

```latex
\text{Ausgabe}_i = \max\left(p_i,\; p_{i,\min} + \text{Lift}_i \cdot r\right) \cdot V_{\text{ref},i}
```

- p\_min ist die gelernte Stellung bei losgelassenem Pedal, das Minimum des gefilterten Werts seit Zündung an.
- Lift ist die Anhebung aus der Kalibrierung (Standard ohne Kalibrierung: 0,03 × VCPA = 0,15 V; bis 1.1.0: 0,30 V).
- r ist die Rampe von 0 bis 1 in 1 s.
- Lift ist auf höchstens 10 % begrenzt, auch wenn gespeicherte Daten mehr enthalten.

Zum Ergebnis wird die EPA-Spannung wieder addiert, weil DAC und Ausgangsverstärker gegen Modulmasse arbeiten. Beim Durchreichen hebt sich der Versatz damit genau auf, die Anhebung bleibt gegen EPA konstant. Die EPA-Messung wird mit 2 ms gefiltert und gilt nur zwischen −0,3 und +0,3 V; sonst rechnet die Firmware ohne Ausgleich. Solange sich EPA gerade ändert, lernt sie keinen neuen Leerlauf.

Oberhalb der Untergrenze wird das Pedal also unverändert durchgereicht. Einschalten ist nur möglich, wenn der gelernte Leerlauf plausibel ist (VPA 0,45–1,2 V, VPA2 1,15–2,1 V, Abstand mindestens 200 ms gelernt). War das Pedal seit dem Start nie losgelassen, bleibt Idle-up gesperrt; sonst läge die Untergrenze bei Pedalstellung plus Anhebung. Bei ausgeschaltetem Idle-up ist r = 0 und der Ausgang folgt genau dem Pedal, auch während das Relais offen ist. Das Umschalten ist dadurch stoßfrei.

### Rücklese-Regelung

Der gemessene Ausgang wird mit dem Sollwert verglichen. Ein langsamer Integrator (Zeitkonstante ca. 0,5 s, begrenzt auf ±0,2 V) korrigiert den DAC-Wert. Das gleicht Toleranzen von DAC, Widerständen und Opamp-Offset aus. Oberhalb von 4,7 V wird nicht nachgeregelt, weil der Opamp dort an seine Grenze kommt.

### Gelernte Werte

- **p\_min:** Minimum des 20-ms-gefilterten Pedalwerts seit Zündung an, nur aus plausiblen Messungen.
- **Delta:** Abstand VPA2 − VPA bei losgelassenem Pedal, aus den ersten 200 Messungen gemittelt, danach langsam nachgeführt. Er dient der Korrelationsprüfung.

### Kalibrierung

1. Innerhalb der ersten 5 s nach Zündung an S1 fünfmal ein- und ausschalten. Die LED blinkt schnell.
2. Nach mindestens 3 s das Pedal auf die gewünschte Drehzahl halten und S1 einmal umschalten.
3. Die Firmware übernimmt Lift = p − p\_min pro Kanal, wenn beide Werte zwischen 1 % und 10 % liegen (bis 1.1.0: 30 %, das wären bis 1,5 V oder rund 40 % Pedalweg), sich ähnlich sind und der Leerlauf plausibel ist.
4. Gespeichert wird im letzten Flash-Sektor (0x0801F800) mit Kennung und Prüfsumme. Danach verwirft die Firmware Daten- und Befehlscache und liest zurück; ohne das Verwerfen konnte der Vergleich den alten Inhalt aus dem Cache lesen.

Während der Kalibrierung bleibt das Relais offen.

### Zustandsautomat

*Diagram: Nur der Zustand Aktiv hebt das Gas an (Zustandsautomat · 6 Zustände)*

Wird S1 schon während des Einschaltens wieder ausgeschaltet, geht es direkt zu Ausschalten. Ein Fehler führt aus jedem Zustand sofort zu Aus mit offenem Relais und sperrt weitere Versuche bis zur nächsten Zündung.

Einschalten setzt zusätzlich die angezogene Handbremse voraus, mindestens 100 ms stabil. Wird sie im Zustand Einschalten oder Aktiv gelöst, geht es sofort ohne Rampe zu Ausschalten. Danach muss S1 erst aus und wieder an, bevor Idle-up erneut startet. So kommt es beim späteren Parken nicht unerwartet wieder.

### Status-LED

| Muster | Bedeutung |
| --- | --- |
| aus | bereit, kalibriert |
| kurzer Blitz alle 3 s | bereit, nicht kalibriert |
| Doppelblitz alle 1,5 s | S1 an, wartet auf angezogene Handbremse oder auf losgelassenes Pedal |
| blinkt 2× pro Sekunde | Rampe läuft |
| an | Idle-up aktiv |
| schnelles Blinken | Kalibriermodus |
| 2 s an / 2 s Flackern | Kalibrierung gespeichert / ungültig |
| n Impulse, Pause | Fehler n, gesperrt bis Zündung aus |

### Debug-Ausgabe

PB3 (USART2\_TX) sendet alle 100 ms eine CSV-Zeile mit 115200 Baud: Zeit, Zustand, Handbremse, Fehler, Rampe, alle Spannungen in mV, Delta, EPA und beide Lift-Werte. Auf der Platine Rev. E liegt PB3 an J2-6. Für das NUCLEO-G431KB wird die Firmware mit BOARD\_NUCLEO=1 gebaut: Dann sendet PA2 über den virtuellen COM-Port, EPA-Messung und Rücklesen sind abgeschaltet.

## Sicherheitskonzept

Der sichere Zustand ist der Originalzustand: Relais offen, Pedal direkt am Steuergerät. Jede Absicherung führt dorthin, und keiner dieser Wege braucht einen funktionierenden Mikrocontroller.

### Grundprinzipien

- **Ruhekontakt:** Ohne Spulenstrom verbindet K1 das Pedal direkt mit dem Steuergerät. Stromausfall, abgezogener Stecker oder defekte Versorgung führen automatisch zum Originalzustand.
- **Dynamische Ansteuerung:** Nur ein laufend umgeschalteter Pin hält das Relais. Ein hängender Controller, ein Reset oder der Bootloader lassen es abfallen.
- **Stoßfreies Umschalten:** Vor dem Anziehen und nach dem Abfallen gibt der Ausgang genau das Pedalsignal aus. Das Steuergerät sieht beim Umschalten nur eine Unterbrechung von wenigen Millisekunden.
- **Spannungsbegrenzung durch Hardware:** Die Ausgangs-Opamps hängen an einer eigenen 5-V-Schiene und können nicht über 5 V treiben. Seit Rev. C ziehen R32/R33 den Ausgang auf 0 V, wenn der DAC keinen Wert liefert.
- **Pedal behält Vorrang:** Die Ausgabe ist immer mindestens das Pedalsignal. Das Modul kann weniger Gas nie erzwingen und mehr Gas nur bis zur kalibrierten Untergrenze.

### Absicherungen im Einzelnen

| Nr. | Absicherung | Erkennung | Reaktion | Reaktionszeit |
| --- | --- | --- | --- | --- |
| S1 | Relais mit Ruhekontakt | — | Originalzustand ohne Strom | sofort (Abfallzeit ≤ 3 ms) |
| S2 | Ladungspumpe an PA8 | Rechteck fehlt | Relais fällt ab | ca. 10–15 ms |
| S3 | Unabhängiger Watchdog (eigener Oszillator) | Schleife hängt | Neustart, PA8 low | 128 ms (Relais schon über S2 ab) |
| S4 | Fehlerhandler (HardFault u. a.) | CPU-Ausnahme | PA8 low, DAC aus, Warten auf Watchdog | sofort |
| S5 | Referenzen VCPA/VCP2 prüfen | außerhalb 4,5–5,5 V (ab Rev. D1 messbar) | Fehler 1, Relais ab, gesperrt | 50 ms |
| S6 | VPA-Bereich prüfen | außerhalb 0,40–4,80 V | Fehler 2 | 50 ms |
| S7 | VPA2-Bereich prüfen | außerhalb 1,15–5,15 V | Fehler 3 | 50 ms |
| S8 | Korrelation VPA2 − VPA | Abweichung > 0,4 V vom gelernten Abstand | Fehler 4 | 50 ms |
| S9 | Rücklesen der Ausgänge | Abweichung > 0,15 V vom Sollwert; Ausgang mehr als 0,5 V zu hoch | Fehler 5 | 50 ms; bei grober Abweichung 10 ms |
| S9a | Ausgangskorrelation (Firmware 1.2.0) | Relais an und Ausgang VPA2 − VPA außerhalb 0,45–1,15 V | Fehler 7, Relais ab | 50 ms |
| S9b | Leerlauf-Plausibilität (Firmware 1.2.0) | gelernter Leerlauf außerhalb des Toyota-Bereichs | kein Einschalten | — |
| S10 | ADC-Zeitüberwachung | keine Wandlung fertig | Fehler 6 | 1 ms |
| S11 | Fehler gespeichert | jeder Fehler 1–7 | gesperrt bis Zündung aus, Blinkcode | — |
| S12 | Sperre beim Start | S1 bei Zündung schon an | Idle-up erst nach Aus/An | — |
| S13 | Startverzögerung | erste 5 s nach Zündung | kein Einschalten möglich | — |
| S14 | Rampe | jeder Ein- und Ausschaltvorgang | Anhebung in 1 s auf und ab | — |
| S15 | Grenzen der Kalibrierung | Lift außerhalb 1–10 % oder Kanäle ungleich | Wert verworfen | — |
| S16 | Prüfsumme der Kalibrierdaten | Kennung oder Summe falsch | Standardwert 0,15 V | beim Start |
| S17 | Option-Bytes nSWBOOT0/nBOOT0 | — | Start immer aus dem Flash | — |
| S18 | Verpolschutz D1 (1000 V, 1 A) | Verpolung, negative Impulse | kein Strom, Relais offen | sofort |
| S19 | TVS D2, Automotive-LDO | Spannungsspitzen, Lastabwurf | Begrenzung auf ca. 39 V | sofort |
| S20 | 100-kΩ-Vorwiderstand am Puffer | — | Pedal auch bei stromlosem Modul unbelastet | — |
| S21 | R32/R33 an den DAC-Pins (Rev. C) | DAC hochohmig | Ausgang 0 V, Steuergerät erkennt Fehler | sofort |
| S22 | Handbremsensperre in Hardware, Q2 (Rev. D) | Handbremse gelöst oder Leitung offen | Gate von Q1 auf 0 V, Relais fällt ab | ca. 10 ms (Filter C27) |
| S23 | Handbremse in Firmware, PB6 (Rev. D) | Handbremse gelöst | sofort Ausschalten ohne Rampe, S1 muss neu geschaltet werden | 1 ms |

Fehler müssen 50 ms anstehen, bevor sie auslösen; nur ein Ausgang, der mehr als 0,5 V zu hoch liegt, löst schon nach 10 ms aus. Das filtert Störspitzen und liegt deutlich unter der Erkennungszeit des Steuergeräts von mindestens 0,5 s. Die Grenzwerte sind Beispielwerte und werden am Fahrzeug angepasst.

### Bewusst nicht umgesetzt

- **Geschwindigkeitssignal:** Die angezogene Handbremse gilt als Stand. Wer mit angezogener Handbremse fährt, wird nicht zusätzlich gebremst.
- **Freigabe über das Bremspedal:** nicht nötig, weil die Handbremse die Freigabe gibt.
- **Drehzahlregelung:** Das Modul hält eine feste Pedalstellung, keine Drehzahl.

## Fehlerbetrachtung

Jeder betrachtete Einzelfehler endet im Originalzustand oder in einem Zustand, den das Steuergerät selbst erkennt. Ein Einzelfehler mit plausiblem Fehlbild bleibt als Restrisiko (nächster Abschnitt).

| Fehler | Folge ohne Absicherung | Absicherung | Ergebnis |
| --- | --- | --- | --- |
| Controller hängt oder stürzt ab | Ausgang eingefroren | S2 Ladungspumpe, S3 Watchdog, S4 Fehlerhandler | Relais ab nach ca. 15 ms, Originalzustand |
| Reset, Unterspannung, Bootloader | Ausgang undefiniert | Pumpe steht still, Brown-out-Reset, Option-Bytes | Relais ab, Originalzustand |
| Modul ohne Versorgung, Stecker ab | — | S1 Ruhekontakt | Originalzustand |
| Verpolung, Spannungsspitze | Bauteilschaden | S18, S19 | Modul aus, Originalzustand |
| DAC liefert falschen Wert | falsches Gassignal | S9 Rücklesen | Fehler 5, Relais ab |
| Ausgangs-Opamp U4 defekt | falsches Gassignal | S9 Rücklesen | Fehler 5, Relais ab |
| Rücklese-Teiler defekt | — | S9 meldet Abweichung | Fehler 5, Idle-up gesperrt (sichere Seite) |
| Eingangs-Opamp U3, ein Kanal defekt | Modul liest falschen Pedalwert | S6/S7 Bereich, S8 Korrelation | Fehler 2–4, Relais ab |
| Leitung Pedal → Modul unterbrochen | Puffereingang offen | S6/S7, S8; Steuergerät über Ruhekontakt nicht betroffen | Fehler, Relais ab |
| VCPA- oder VCP2-Abgriff unterbrochen | falsche Skalierung | S5 | Fehler 1, gesperrt |
| Pedal selbst defekt | — | S6–S8; Steuergerät prüft ebenfalls | Fehler, Relais ab, Steuergerät meldet DTC |
| Ruhekontakt von K1 unterbrochen | Steuergerät ohne Pedalsignal im Aus-Zustand | Steuergerät erkennt offenen Eingang | Notlauf, DTC |
| Q1 durchlegiert oder K1-Arbeitskontakt klebt | Relais dauerhaft an | Ausgang folgt dem Pedal, solange der Controller läuft | funktional unauffällig; fällt zusätzlich der Controller aus, liefert der Ausgang 0 V (R32/R33) und das Steuergerät geht in den Notlauf |
| Schalterleitung gegen Masse | Idle-up dauerhaft an | S12: nach Zündung erst Aus/An nötig | nach Zündung aus/an wieder aus |
| Kalibrierdaten beschädigt | falsche Anhebung | S16 Prüfsumme, S15 Grenzen | Standardwert 0,15 V |
| Störspitzen (EMV) | Fehlauslösung | Filter 1 nF/100 nF, 16-fach Mittelung, 50 ms Entprellung | keine Reaktion auf kurze Spitzen |
| Fehler in der Steuerlogik | falsche Ausgabe | PC-Test 19 Szenarien, Hardware-Absicherungen unabhängig von der Logik | Restrisiko bis zum Hardwaretest |
| Kanäle unterschiedlich kalibriert | Steuergerät meldet P2121, Notlauf | S9a Ausgangskorrelation | Fehler 7, Relais ab |
| Pedal seit dem Start getreten | Untergrenze = Pedalstellung + Anhebung | S9b Leerlauf-Plausibilität | Idle-up gesperrt, bis das Pedal losgelassen war |
| LED-Leitung gegen Masse oder 12 V | in Rev. D: Relais zieht an, vorbei an Q1 und Q2 | Rev. E: LED-Treiber Q3, Spule nicht am Stecker | kein Einfluss auf das Relais |
| USB-C-Pull-down an PB4/PB6 aktiv (STM32G4) | S1 liest dauernd „an“, PB6 dauernd „angezogen“ | Rev. E: PA9/PA10 an Masse, zusätzlich schaltet die Firmware ihn ab | kein Einfluss |
| Masseversatz Karosserie/EPA (Windenstrom) | Anhebung schwankt um den Versatz | Rev. E: EPA-Messung an J1-5, Firmware rechnet auf EPA um | ausgeglichen; ohne EPA-Leitung wie bisher (R10) |
| Ausgang weit zu hoch (U4 oder DAC defekt) | hohes Pedalsignal bei aktivem Idle-up | Rücklesen, grobe Abweichung > 0,5 V | Fehler 5 nach 10 ms, Relais ab; Restrisiko R14 |
| EPA-Leitung offen oder an 12 V | falscher Masseausgleich | Wert außerhalb ±0,3 V gilt als ungültig | Betrieb ohne Ausgleich, kein Fehler |
| S1-Leitung an 12 V | in Rev. D Schaden an PB4 | Rev. E: Teiler und Klemmung | gilt als „aus“ |

Fehler am Handbremseneingang (seit Rev. D):

| Fehler | Folge | Absicherung | Ergebnis |
| --- | --- | --- | --- |
| Leitung zum Handbremsenkontakt unterbrochen | — | R34 zieht auf 12 V, gilt als gelöst | Idle-up gesperrt (sichere Seite) |
| Leitung gegen Masse kurzgeschlossen | gilt als angezogen | S1 bleibt nötig, LED zeigt aktiv | Idle-up auch während der Fahrt möglich, siehe Restrisiko R6 |
| Q2 sperrt nicht (defekt offen) | Hardwaresperre fehlt | Firmware prüft PB6 | Idle-up nur mit Handbremse |
| Q2 leitet dauerhaft | Relais kann nie anziehen | — | Idle-up geht nicht (sichere Seite) |
| PB6 liest falsch „angezogen“ | Firmware würde einschalten | Q2 sperrt das Relais in Hardware | Relais bleibt offen |

## Grenzen und Restrisiken

Der Doppelfehler aus klebendem Relais und Controller-Ausfall ist seit Rev. C abgesichert. Die übrigen Risiken klärt vor allem der Hardwaretest.

| Nr. | Restrisiko | Bewertung | Maßnahme |
| --- | --- | --- | --- |
| R1 | K1-Arbeitskontakt klebt oder Q1 durchlegiert, dazu Controller-Ausfall: DAC-Pins hochohmig, Opamp-Eingang offen, Ausgang undefiniert | Doppelfehler, Kontakte schalten nur µA, Verschweißen unwahrscheinlich | umgesetzt in Rev. C: R32/R33 (100 kΩ) an PA4/PA5, der Ausgang liegt dann auf 0 V, das Steuergerät erkennt den Fehler (P2120-Bereich) und geht in den Notlauf |
| R2 | Eingangs-Opamp liefert auf beiden Kanälen einen falschen, aber plausiblen Wert mit passendem Abstand | sehr unwahrscheinlich, beide Kanäle müssten gleich falsch sein | Hardwaretest, optional getrennte Opamps je Kanal |
| R3 | Beim Umschalten ist der Steuergeräteeingang 1–3 ms offen | deutlich unter der Erkennungszeit von 0,5 s | im Fahrzeug mit OBD auf DTCs prüfen |
| R4 | Ausgang endet bei ca. 4,95 V, VPA2 kann original bis 5,0 V gehen | nur bei Vollgas mit aktivem Idle-up, Abstand VPA2 − VPA verringert sich minimal | im Fahrzeug prüfen, ggf. Relais bei Vollgas abfallen lassen |
| R5 | Keine Drehzahlregelung | Drehzahl sinkt unter Windenlast | mit Last kalibrieren; Erweiterung über OBD-Drehzahl möglich |
| R6 | Handbremsenleitung gegen Masse kurzgeschlossen oder Bremsflüssigkeitsschalter parallel | Idle-up wäre dann auch bei gelöster Handbremse möglich | eigener Mikroschalter am Handbremshebel; S1 bleibt nötig; LED „Idle-up aktiv“ im Sichtfeld |
| R7 | Grenzwerte stammen aus Handbüchern anderer Motoren | Fehlauslösung oder zu späte Erkennung möglich | Werte am GRJ78 messen und config.h anpassen |
| R8 | Firmware nur auf dem PC getestet | Fehler in Registerzugriffen möglich | Labortest auf NUCLEO-G431KB vor dem Fahrzeug |
| R9 | Eingriff in die Motorsteuerung | zulassungsrechtliche Grauzone | Relais im Fahrbetrieb normalerweise offen; nicht Teil der technischen Bewertung |
| R10 | Modul misst gegen Karosseriemasse, Steuergerät gegen EPA | in Rev. E über die EPA-Messung ausgeglichen; ohne angeschlossene EPA-Leitung wie bisher | EPA an J1-5 anschließen, Wert unter Windenlast in der Debug-Ausgabe prüfen |
| R11 | Layout | in Rev. E neu platziert und geroutet | erledigt |
| R12 | 1-%-Teiler in Eingang und Rücklesen | Durchreichen bis ca. ±2,5 % ungenau (Sprung beim Anziehen des Relais, an der Grenze 0,4 V Abstand) | in Stufe 1 messen; bei Bedarf 0,1-%-Widerstände für R3, R4, R6, R7, R21–R24 |
| R13 | Mit angezogener Handbremse eingelegter Gang (Schaltgetriebe) | höhere Drehzahl beim Einkuppeln | nur im Leerlauf benutzen; Erweiterung über Neutral-/Kupplungsschalter möglich |
| R14 | Kein Grenzwert in Hardware für die Anhebung | Einzelfehler in U4, DAC oder Firmware kann bei aktivem Idle-up kurz ein zu hohes Signal ausgeben; Abschaltung nach 10–50 ms plus Relaiszeit | nur im Leerlauf ohne Gang benutzen; Begrenzer am Ausgang für eine spätere Revision |

## Platine

Aktuell ist Rev. E im Ordner „Platine RevE“. Sie ist gegenüber Rev. D1 neu platziert und neu geroutet. Die KiCad-Designprüfung (7.0.11, mit gesetzten Mindestwerten und Bibliotheksvergleich) meldet 0 Verletzungen, 0 offene Verbindungen und 0 Footprint-Fehler. Die Netzliste stimmt Pin für Pin mit dem Soll überein (259 Anschlüsse).

| Merkmal | Wert |
| --- | --- |
| Größe | 54 × 40 mm, 1,6 mm FR4, 2 Lagen |
| Befestigung | 4 × M3 in den Ecken, Lochabstand 46 × 32 mm, Löcher durchkontaktiert und mit GND verbunden |
| Kupfer | Unterseite fast durchgehend Massefläche, Oberseite Signale mit Massefläche; Leiterbahnen 0,3 mm, Versorgung 0,5 mm, Abstand ≥ 0,2 mm, Vias 0,6/0,3 mm |
| Randabstand Kupfer | ≥ 0,8 mm |
| Bauteile | 94 Footprints, davon 89 bestückt; J1 bedrahtet (von JLC bestückbar), J2 nicht bestückt |
| Passive Bauteile | 0603, C1 in 1206, C3/C5/C11 in 0805 |
| Opamps | MCP6002T-E/MS (MSOP-8) |
| Relais | Omron G6K-2F-Y DC12 |
| Mikrocontroller | STM32G431KBT6 (LQFP-32, −40 bis 85 °C); der KBT3 (bis 125 °C) war bei LCSC nicht zu finden |
| Halbleiter | D1 SM4007PL (1000 V, 1 A), Q1 BSS138 (50 V), Q2 AO3400A, Q3 MMBT5401, D3/D5/D6/D7 BAT54S |
| Signallängen | Pedal → Relais ca. 20 mm, Relais → Steuergerät 14–22 mm, Modulausgang → Relais 15–36 mm |

Platzierung und Routing stammen aus Skripten (Ordner „werkzeuge“: pcbnew-Python und ein eigener Rasterrouter in C). Von Hand nachoptimiert ist das Layout nicht.

### Fertigung bei JLC

- Gerber-Daten: JLC\_Gerber\_idleup\_RevE.zip (2 Lagen, 1,6 mm, Bestückung oben)
- Stückliste: JLC\_BOM.csv. 29 von 31 Zeilen haben eine am 20.12.2026 gegen lcsc.com geprüfte LCSC-Nummer. Von Hand wählen: D2 SMAJ24A und J1 Molex 43045-1212.
- Bestückungspositionen: JLC\_CPL.csv. Die Drehwinkel für SOT-23, SOT-23-5, MSOP-8, LQFP-32 und das Relais sind nach der Tabelle des Projekts JLCKicadTools um 270° korrigiert. Ob das zu JLCs Bibliothek passt, zeigt nur die Bestückungsvorschau; dort Pin 1 und die Kathoden prüfen.
- Maßgeblich für die Schaltung von Rev. E sind Netzliste\_RevE.csv und das Änderungsblatt vor dem Schaltplan. Die Schaltplanzeichnungen selbst zeigen noch Rev. D.

### Änderungen gegenüber früheren Ständen

Rev. E (zweiter Review 20.12.2026): LED-Treiber Q3 mit R38/R39, R27 3,3 kΩ; J1-5 als EPA-Messeingang (R40, R41, C28, D7, PA2); S1-Eingang mit R30 nach +12 V, R29 100 kΩ, R42 39 kΩ, D6; D1 SM4007PL; PA9/PA10 an Masse; PB3 an J2-6, J2 mit sechs Pins; U5 KBT6; Platzierung und Routing neu. Rev. D1 (Review 20.12.2026) ändert nur Stückliste und Bestückungsdruck: D1 BAV21WQ-7-F statt B5819W, Q1 BSS138 statt AO3400A, R3/R6/R9/R12/R21/R23 15 kΩ statt 10 kΩ, R16/R19 15 kΩ statt 18 kΩ, R36 39 kΩ statt 33 kΩ. Rev. D ergänzt den Handbremseneingang (R34–R37, C27, Q2, D5) an J1-6, der bisher Masse war. Rev. C hat R32/R33 (100 kΩ gegen Masse an PA4/PA5) ergänzt. Rev. B hat die Platine von 80 × 56 mm (Rev. A) auf 54 × 40 mm verkleinert, mit MSOP-8-Opamps, B5819W, SMAJ24A, C1 in 1206 und einer 1,27-mm-SWD-Leiste.

## Gehäuse

Zum 3D-Druck gibt es ein zweiteiliges Gehäuse (Ordner „Gehäuse“): Wanne mit oder ohne Befestigungslaschen und Deckel. Außenmaß 59 × 45 × 17 mm, mit Laschen 81 mm lang. Die Platine liegt auf vier Eckblöcken, vier Niederhalter im Deckel klemmen sie. Verschraubt wird mit 4 × M3 × 16 Senkkopf und Muttern in Taschen an der Unterseite.

Der Deckel schließt bündig mit der Oberkante von J1 ab und hat Öffnungen für J1 samt Freiraum für den Rastriegel des Steckers, für J2 (SWD und Debug) und ein Loch über der Status-LED. Material PETG oder ASA. Das Gehäuse ist am Modell auf Überschneidungen mit Platine, Bauteilen und gestecktem Stecker geprüft, aber noch nicht gedruckt; es ist nicht dicht gegen Wasser.

## Inbetriebnahme und Tests

Die Steuerlogik hat den PC-Test in allen 19 Szenarien bestanden. Alles Weitere wird in vier Stufen geprüft, jede erst nach Erfolg der vorherigen.

### Bereits erledigt: PC-Test der Logik

| Szenario | Geprüft |
| --- | --- |
| 1 Start, Schalter aus | kein Relais, Ausgang = Pedal, Rücklese-Regelung eingeschwungen |
| 2 Einschalten | nicht in den ersten 5 s, danach Rampe 1 s auf genau +0,15 V, Kanalabstand unverändert |
| 3 Pedal über der Anhebung | Originalsignal bis Vollgas, kein Fehler |
| 4 Ausschalten | Rampe zurück, dann Relais ab, Ausgang = Pedal |
| 5 Korrelationsfehler | Fehler 4, Relais ab nach ≤ 51 ms |
| 6 Ausgangsstufe defekt | Fehler 5 |
| 7 Kalibrierung | Moduswechsel nach 5× Aus/An, Wert übernommen und gespeichert |
| 8 Referenz fehlt | Fehler, kein Relais |
| 9 Schalter bei Zündung an | erst nach Aus/An aktiv |
| 10 Handbremse | ohne Handbremse kein Idle-up; Lösen schaltet sofort ab; nach erneutem Anziehen erst mit S1 Aus/An wieder aktiv |
| 11 Pedal beim Start getreten | kein Idle-up, bis das Pedal losgelassen war; danach Untergrenze am echten Leerlauf |
| 12 Kanäle ungleich kalibriert | Fehler 7, Relais ab |
| 13 Kalibrierung zu weit getreten | Wert verworfen, Kalibriermodus bleibt |
| 14 Zeitüberlauf nach 49,7 Tagen | Kalibrierfenster öffnet sich nicht erneut |
| 15 Handbremse prellt | Relais zieht nie an |
| 16 DAC-Sollwert | bleibt im Bereich 0,2–3,1 V |
| 17 Massesprung | Anhebung gegen EPA bleibt gleich, kein Fehler |
| 18 EPA-Leitung offen | kein Ausgleich, kein Fehler |
| 19 Ausgang springt nach oben | Abschaltung nach höchstens 10 ms |

### Stufe 1: Platine ohne Fahrzeug

1. 12 V über Labornetzteil mit 100 mA Strombegrenzung, +5V\_A und +3V3 messen.
2. Firmware über J2 flashen, Option-Bytes setzen: nSWBOOT0 = 0, nBOOT0 = 1, BOR\_LEV = 4 (2,8 V), IWDG\_SW = 0 (Watchdog startet in Hardware).
3. Pedal mit zwei Potis nachbilden (VPA 0,8–4 V, VPA2 jeweils 0,8 V höher), VCPA/VCP2 an 5 V, J1-5 (EPA) an die Masse der Nachbildung. Zum Prüfen des Masseausgleichs diese Masse um 0,1–0,2 V gegen J1-2 anheben.
4. Durchreichen, Anheben und alle Fehlercodes auslösen; Debug-Werte mit dem Multimeter vergleichen.
5. Debugger anhalten: Relais muss innerhalb von ca. 15 ms abfallen.

### Stufe 2: Fahrzeug, nur mitlesen

Modul über den Y-Adapter einschleifen, PA8 bzw. Relais nicht angesteuert. Pedalwerte über die Debug-Ausgabe aufzeichnen und mit den Grenzwerten in config.h abgleichen.

### Stufe 3: Fahrzeug, Durchreichen

Relais anziehen lassen, ohne Anhebung (Lift sehr klein). Per OBD Pedalwerte und Fehlercodes beobachten, Umschalten mehrfach wiederholen.

### Stufe 4: Fahrzeug, Anhebung

Kalibrieren, Idle-up im Stand unter Last (Licht, Gebläse, Winde) prüfen, Drehzahl und Ladespannung messen. Erst danach im normalen Betrieb nutzen.

## Offene Punkte

- [x] Polung der Relaisspule geprüft: Pin 1 = +, Pin 8 = − (Omron-Datenblatt G6K), Platine stimmt
- [x] ADC-Kanalzuordnung gegen Datenblatt DS12589 geprüft
- [x] LCSC-Nummern gegen lcsc.com geprüft
- [ ] Lage von Pin 1 in der JLC-Bestückungsvorschau prüfen (SOT-23, SOT-23-5, SOD-123, SMA, MSOP-8, LQFP-32, Relais)
- [x] LED-Treiber und EPA-Messung in der Platine (Rev. E)
- [ ] D2 und J1 im JLC-BOM-Tool wählen, Platine Rev. E bestellen
- [ ] EPA-Wert unter Windenlast in der Debug-Ausgabe prüfen
- [ ] Belegung des Pedalsteckers am GRJ78 messen, Y-Kabel bauen und mit Prüfstecker testen
- [ ] Handbremsenkontakt am Fahrzeug festlegen (eigener Mikroschalter empfohlen) und Spannungen messen
- [ ] Pedalspannungen am GRJ78 messen, Grenzwerte in config.h anpassen
- [ ] Gehäuse drucken und Passung prüfen
- [ ] Labortest Stufe 1 bis Fahrzeugtest Stufe 4

## Dateien

Alle Dateien liegen im Ordner IDLEUP\_GRJ78.

| Ordner | Inhalt |
| --- | --- |
| Schaltplan | Gesamtschaltplan (PDF, PNG) und ausführlicher Schaltplan (PDF), Zeichnungen Stand Rev. D mit vorangestelltem Änderungsblatt Rev. E |
| Platine RevE | KiCad-Platine, Gerber, BOM, CPL, Netzliste, Bestückungsplan, Ansicht, README, Werkzeuge |
| Gehäuse | STL für Unterteil (mit und ohne Laschen) und Deckel, Ansicht, README, Skript |
| Firmware | Quelltext 1.3.0, Makefile.txt (in Makefile umbenennen), idleup.hex/.bin/.elf, README |
| Archiv | Platine Rev. A (ZIP), RevB, RevC, RevD (Original), RevD1, Firmware 1.1.0 und 1.2.0 |
| Hauptordner | Designdokument, Design-Review 1 Rev D und Design-Review 2 Rev E (MD, PDF) |

## Revisionen

| Datum | Stand | Änderung |
| --- | --- | --- |
| 20.12.2026 | Gehäuse | Zweiteiliges Druckgehäuse für Rev. E |
| 20.12.2026 | Platine Rev. E, Firmware 1.3.0 | Zweiter Review: LED-Treiber, EPA-Messung, S1-Eingang, D1, PA9/PA10, Debug-Pin, neues Layout, Masseausgleich in der Firmware |
| 20.12.2026 | Platine Rev. D1, Firmware 1.2.0 | Design-Review: Spannungsfestigkeit D1/Q1, ADC-Teiler, DAC-Bereich, Handbremsenteiler, USB-C-Pull-down, Leerlauf- und Ausgangsprüfung, Grenzwerte nach Toyota-Handbuch 1GR-FE |
| 20.12.2026 | Schaltplan und Platine Rev. D, Firmware 1.1.0 | Idle-up nur bei angezogener Handbremse, Sperre in Hardware und Firmware |
| 20.12.2026 | Schaltplan und Platine Rev. C | R32/R33 100 kΩ an PA4/PA5, Restrisiko R1 abgesichert |
| 20.12.2026 | Designdokument 1.0 | erste Fassung |
| 20.12.2026 | Firmware 1.0.0 | erste Fassung, PC-Test bestanden |
| 20.12.2026 | Platine Rev. B | 54 × 40 mm, kleinere Gehäuse |
| 20.12.2026 | Platine Rev. A | 80 × 56 mm, erste Fassung |
| 20.12.2026 | Schaltplan Rev. A | erste Fassung |
