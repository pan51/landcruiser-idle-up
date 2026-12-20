# Idle-up-Modul GRJ78 – Designdokument

Dec 20, 2026 · @pan51

Das Modul hebt am Toyota Land Cruiser GRJ78 (1GR-FE, elektronisches Gaspedal) per Schalter die Leerlaufdrehzahl an, damit die Lichtmaschine beim Windenbetrieb mehr Strom liefert. Es sitzt als Zwischenstecker zwischen Gaspedal und Motorsteuergerät, ähnlich einem Throttle-Controller, und reicht die Pedalsignale ohne Anhebung unverändert durch.

Stand: Schaltplan Rev. D, Platine Rev. D (54 × 40 mm), Firmware 1.1.0. Entwurf, noch nicht auf Hardware getestet.

## Zweck und Anforderungen

Der GRJ78 hat anders als ältere Modelle keinen Idle-up-Eingang am Motorsteuergerät. Die Anhebung entsteht deshalb, indem das Modul dem Steuergerät ein leicht getretenes Gaspedal meldet.

| Nr. | Anforderung | Umsetzung |
| --- | --- | --- |
| A1 | Leerlaufanhebung per Schalter, Zielwert einlernbar | Untergrenze der Pedalsignale, Kalibrierung über S1 |
| A2 | Volle Pedalfunktion auch bei aktiver Anhebung | Ausgabe = max(Pedal, Untergrenze) pro Kanal |
| A3 | Nur im Stand mit angezogener Handbremse | Handbremseneingang J1-6; Sperre in Hardware (Q2) und Firmware (PB6); Lösen schaltet sofort ab |
| A4 | Bei jedem Fehler Originalzustand | Relais mit Ruhekontakt, dynamische Ansteuerung, Plausibilitätsprüfungen |
| A5 | Pedal-Hall-ICs nicht belasten | Opamp-Puffer mit 100 kΩ Vorwiderstand |
| A6 | Fahrzeugtauglich | Verpolschutz, TVS, Automotive-LDO, Bauteile für −40 bis 125 °C |
| A7 | Kompakt, bei JLC komplett bestückbar | 54 × 40 mm, SMD einseitig, Micro-Fit-Stecker |

Nicht Teil des Designs ist eine geregelte Drehzahl. Das Modul stellt eine feste Pedalstellung ein, unter Last sinkt die Drehzahl etwas.

## Fahrzeugschnittstelle

Das Gaspedal liefert zwei unabhängige Hall-Signale, VPA und VPA2, mit eigener 5-V-Versorgung (VCPA, VCP2) und eigener Masse (EPA, EPA2). Beide Kennlinien sind parallel, VPA2 liegt etwa 0,8 V höher. Das Steuergerät vergleicht beide und geht bei Abweichung in den Notlauf.

| Signal | Losgelassen | Vollgas | Quelle |
| --- | --- | --- | --- |
| VPA | 0,5–1,1 V | 2,6–4,5 V | Toyota-Handbuch 1NZ-FE, zur Orientierung |
| VPA2 | 1,2–2,0 V | 3,4–5,0 V | Toyota-Handbuch 1NZ-FE, zur Orientierung |
| VCPA, VCP2 | 5 V | 5 V | Versorgung vom Steuergerät |

Die Werte stammen aus Handbüchern anderer Toyota-Motoren. Am GRJ78 müssen sie gemessen werden, bevor die Grenzwerte in der Firmware final sind.

Wichtige Fehlercodes des Steuergeräts in diesem Zusammenhang: P2120–P2128 (Bereich der Einzelsignale) und P2138 (Korrelation VPA/VPA2). Die Erkennung braucht laut Handbuch mindestens 0,5 s.

### Anschluss über Y-Adapter

Das Modul wird über ein Adapterkabel mit Original-Pedalstecker und -buchse eingeschleift, ohne den Kabelbaum zu schneiden. Der Deutsch-DTM-Stecker sitzt im Kabel, auf der Platine sitzt ein Molex Micro-Fit 3.0 (2 × 6).

| J1-Pin | Signal | Richtung |
| --- | --- | --- |
| 1 | +12 V Klemme 15, Sicherung 1 A im Kabel | Versorgung |
| 2 | Masse (Fahrzeugmasse), auch für S1 | Versorgung |
| 3 | Schalter S1, schaltet gegen Masse | Eingang |
| 4 | LED „Idle-up aktiv“ + (2,2 kΩ auf der Platine) | Ausgang |
| 5 | LED „Idle-up aktiv“ − | Ausgang |
| 6 | Handbremse: Kontakt gegen Masse = angezogen | Eingang |
| 7 | VPA vom Pedal | Eingang |
| 8 | VPA2 vom Pedal | Eingang |
| 9 | VCPA (Abgriff) | Eingang |
| 10 | VCP2 (Abgriff) | Eingang |
| 11 | VPA zum Steuergerät | Ausgang |
| 12 | VPA2 zum Steuergerät | Ausgang |

VCPA, VCP2, EPA und EPA2 laufen im Adapter 1:1 vom Pedal zum Steuergerät. Das Modul greift VCPA und VCP2 nur ab. EPA und EPA2 werden nicht mit der Modulmasse verbunden, damit kein Versorgungsstrom über die Sensormasse fließt.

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

Die Schaltung besteht aus sieben Teilen: Versorgung, Eingangspuffer, Referenzmessung, Mikrocontroller, Ausgangsstufe mit Rücklesen, Relais mit dynamischer Ansteuerung und Handbremseneingang.

### Versorgung und Schutz

| Bauteil | Funktion | Auslegung |
| --- | --- | --- |
| F1, 1 A im Kabel | Leitungsschutz | Flachsicherung an Klemme 15 |
| D1 B5819W | Verpolschutz | Schottky, 1 A, ca. 0,3 V Abfall bei ca. 40 mA |
| D2 SMAJ24A | Spannungsspitzen, Lastabwurf | TVS 400 W, 24 V Sperrspannung |
| C1 10 µF/50 V, C2 100 nF | Eingangspuffer | X7R |
| U1 TPS7B6950-Q1 | +5V\_A nur für die Opamps | 40 V Eingang, 150 mA, automotive |
| U2 TLV75533 | +3V3 für den Mikrocontroller | aus +5V\_A, 500 mA |
| FB1 + 1 µF + 100 nF | VDDA (ADC/DAC-Referenz) | Ferrit 600 Ω |

Die Opamps hängen an einer eigenen 5-V-Schiene. Dadurch kann kein Ausgang Richtung Steuergerät über 5 V steigen, auch bei einem Fehler im Controller nicht.

### Eingangspuffer (VPA, VPA2)

Jeder Pedalkanal läuft über 100 kΩ und 1 nF auf einen Spannungsfolger (U3, MCP6002 an 5 V, rail-to-rail). Danach teilt 10 kΩ/20 kΩ auf 3,33 V, 1 kΩ und 100 nF puffern den ADC-Eingang.

- Der Hall-IC sieht nur 100 kΩ plus einen CMOS-Eingang, praktisch keine Last.
- Ist das Modul stromlos, begrenzt der 100-kΩ-Widerstand den Strom über die Schutzdioden des Opamps auf unter 50 µA. Das Pedalsignal zum Steuergerät bleibt dabei unverfälscht.
- Der 1-nF-Kondensator filtert Hochfrequenz (Zeitkonstante 0,1 ms).

### Referenzmessung (VCPA, VCP2)

Die beiden 5-V-Versorgungen des Steuergeräts gehen ungepuffert über 10 kΩ/20 kΩ an den ADC (Belastung 0,17 mA). Die Firmware rechnet alle Pedalwerte als Anteil dieser Spannungen. Schwankungen der 5 V heben sich so auf.

### Ausgangsstufe und Rücklesen

Der DAC des Mikrocontrollers (0 bis 3,3 V) wird von U4 (MCP6002) mit 1 + 10 kΩ/18 kΩ = 1,56 auf 0 bis ca. 4,95 V verstärkt. Danach folgen 100 Ω und 10 nF gegen Störungen. Ein Teiler 10 kΩ/20 kΩ führt jeden Ausgang zurück an den ADC. So prüft und korrigiert die Firmware, was tatsächlich am Ausgang anliegt. Seit Rev. C hält je ein 100-kΩ-Widerstand (R32, R33) den Opamp-Eingang auf 0 V, wenn der DAC hochohmig ist, etwa im Reset oder bei einem Ausfall des Controllers.

### Relais und Ladungspumpe

K1 (Omron G6K-2F-Y DC12, 2 Wechsler, Gold-Legierungskontakte, 9 mA Spule) schaltet beide Signale. Im Ruhezustand ist das Pedal direkt mit dem Steuergerät verbunden.

Die Spule wird nicht über einen statischen Pin geschaltet, sondern über eine Ladungspumpe:

1. PA8 gibt ein Rechteck aus, das die Firmware in jedem Schleifendurchlauf umschaltet (500 Hz).
2. 470 Ω und 1 µF koppeln es auf die Doppeldiode BAT54S, die den Gate-Kondensator (100 nF) auf ca. 2,7 V lädt.
3. Q1 (AO3400A, Logic-Level) schaltet die Spule gegen Masse, D4 ist die Freilaufdiode.
4. Bleibt das Rechteck aus, entlädt 100 kΩ den Gate-Kondensator in ca. 10–15 ms und das Relais fällt ab.

Ein statisch hoher oder tiefer Pin kann das Relais also nicht halten. Die externe LED „Idle-up aktiv“ hängt parallel zur Spule und zeigt den tatsächlichen Relaiszustand.

### Bedienung und Anzeige

- S1 (Kippschalter gegen Masse) über 1 kΩ und 100 nF an PB4, Pull-up 10 kΩ.
- Status-LED2 auf der Platine an PB5 für Blinkcodes.
- BOOT0 (PB8) über 10 kΩ an Masse.
- SWD-Leiste J2 im 1,27-mm-Raster zum Flashen.

### Handbremseneingang (seit Rev. D)

Idle-up ist nur bei angezogener Handbremse möglich. Die Sperre wirkt in Hardware, unabhängig von der Firmware.

- J1-6 erwartet einen Kontakt gegen Masse: geschlossen = angezogen. R34 (10 kΩ an +12V\_SW) zieht die Leitung bei gelöster Handbremse oder offener Leitung auf 12 V.
- R35/R36 (100 kΩ/33 kΩ) teilen auf ca. 3 V, C27 (100 nF) filtert mit ca. 10 ms.
- Q2 (AO3400A) schaltet bei gelöster Handbremse durch und zieht das Gate von Q1 (Speicher der Ladungspumpe) auf 0 V. Das Relais kann dann nicht anziehen, egal was die Firmware tut.
- Derselbe Knoten geht über R37 (10 kΩ) und die Klemmdioden D5 an PB6. Die Firmware liest so denselben Zustand.
- Angezogen gilt die Leitung unter ca. 1 V. Gelöst sollte sie mindestens 10 V haben, damit PB6 sicher „high“ erkennt. Q2 sperrt schon ab ca. 6 V.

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
| PB4 | GPIO | Schalter S1 |
| PB5 | GPIO | Status-LED |
| PB6 | GPIO | Handbremse, low = angezogen |
| PA2 | USART2\_TX | Debug-Ausgabe (nicht herausgeführt) |
| PA13, PA14 | SWD | Programmierung |

Die Zuordnung der ADC-Kanäle ist vor der Bestellung in STM32CubeMX gegenzuprüfen.

## Firmware

Die Firmware (Version 1.1.0, ca. 5 KB) läuft ohne Betriebssystem in einer festen 1-ms-Schleife auf dem STM32G431KB mit internem 16-MHz-Takt. Sie ist auf Registerebene geschrieben (CMSIS, ohne HAL) und in Hardwarezugriff und Steuerlogik getrennt.

| Datei | Inhalt |
| --- | --- |
| src/main.c | Takt, ADC, DAC, GPIO, Watchdog, Flash, UART, Hauptschleife |
| src/logic.c | Steuerlogik, hardwareunabhängig, auf dem PC testbar |
| src/config.h | alle Parameter und Grenzwerte |
| src/startup.c, stm32g431kb.ld | Startcode, Vektortabelle, Speicheraufteilung |
| test/test\_logic.c | PC-Test der Logik in 10 Szenarien |

### Ablauf einer Millisekunde

1. SysTick setzt den 1-ms-Takt.
2. ADC1 misst VPA, VPA2 und beide Rücklesewerte, ADC2 misst VCPA und VCP2. Jeder Wert ist 16-fach hardwaregemittelt, alle sechs Messungen dauern ca. 0,36 ms.
3. Die Steuerlogik berechnet Sollwerte, prüft Plausibilität und führt den Zustandsautomaten.
4. Beide DAC-Kanäle werden geschrieben.
5. PA8 wird umgeschaltet, wenn das Relais angezogen sein soll und kein Fehler vorliegt.
6. LED und Debug-Ausgabe werden bedient, der Watchdog wird nachgetriggert.

### Berechnung der Ausgabe

Alle Pedalwerte werden als Anteil der zugehörigen Referenz gerechnet: p1 = VPA / VCPA, p2 = VPA2 / VCP2.

```latex
\text{Ausgabe}_i = \max\left(p_i,\; p_{i,\min} + \text{Lift}_i \cdot r\right) \cdot V_{\text{ref},i}
```

- p\_min ist die gelernte Stellung bei losgelassenem Pedal, das Minimum des gefilterten Werts seit Zündung an.
- Lift ist die Anhebung aus der Kalibrierung (Standard ohne Kalibrierung: 0,06 × VCPA = 0,30 V).
- r ist die Rampe von 0 bis 1 in 1 s.

Oberhalb der Untergrenze wird das Pedal also unverändert durchgereicht. Bei ausgeschaltetem Idle-up ist r = 0 und der Ausgang folgt genau dem Pedal, auch während das Relais offen ist. Das Umschalten ist dadurch stoßfrei.

### Rücklese-Regelung

Der gemessene Ausgang wird mit dem Sollwert verglichen. Ein langsamer Integrator (Zeitkonstante ca. 0,5 s, begrenzt auf ±0,2 V) korrigiert den DAC-Wert. Das gleicht Toleranzen von DAC, Widerständen und Opamp-Offset aus. Oberhalb von 4,7 V wird nicht nachgeregelt, weil der Opamp dort an seine Grenze kommt.

### Gelernte Werte

- **p\_min:** Minimum des 20-ms-gefilterten Pedalwerts seit Zündung an, nur aus plausiblen Messungen.
- **Delta:** Abstand VPA2 − VPA bei losgelassenem Pedal, aus den ersten 200 Messungen gemittelt, danach langsam nachgeführt. Er dient der Korrelationsprüfung.

### Kalibrierung

1. Innerhalb der ersten 5 s nach Zündung an S1 fünfmal ein- und ausschalten. Die LED blinkt schnell.
2. Nach mindestens 3 s das Pedal auf die gewünschte Drehzahl halten und S1 einmal umschalten.
3. Die Firmware übernimmt Lift = p − p\_min pro Kanal, wenn beide Werte zwischen 1 % und 30 % liegen und sich ähnlich sind.
4. Gespeichert wird im letzten Flash-Sektor (0x0801F800) mit Kennung und Prüfsumme, danach wird zurückgelesen und verglichen.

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
| Doppelblitz alle 1,5 s | S1 an, wartet auf angezogene Handbremse |
| blinkt 2× pro Sekunde | Rampe läuft |
| an | Idle-up aktiv |
| schnelles Blinken | Kalibriermodus |
| 2 s an / 2 s Flackern | Kalibrierung gespeichert / ungültig |
| n Impulse, Pause | Fehler n, gesperrt bis Zündung aus |

### Debug-Ausgabe

PA2 sendet alle 100 ms eine CSV-Zeile mit 115200 Baud: Zeit, Zustand, Fehler, Rampe, alle Spannungen in mV, Delta und beide Lift-Werte. Auf der Platine ist PA2 nicht herausgeführt. Auf dem NUCLEO-G431KB kommt sie über USB am virtuellen COM-Port an.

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
| S4 | Fehlerhandler (HardFault u. a.) | CPU-Ausnahme | PA8 low, Warten auf Watchdog | sofort |
| S5 | Referenzen VCPA/VCP2 prüfen | außerhalb 4,5–5,5 V | Fehler 1, Relais ab, gesperrt | 50 ms |
| S6 | VPA-Bereich prüfen | außerhalb 0,25–4,95 V | Fehler 2 | 50 ms |
| S7 | VPA2-Bereich prüfen | außerhalb 0,9–5,15 V | Fehler 3 | 50 ms |
| S8 | Korrelation VPA2 − VPA | Abweichung > 0,4 V vom gelernten Abstand | Fehler 4 | 50 ms |
| S9 | Rücklesen der Ausgänge | Abweichung > 0,15 V vom Sollwert | Fehler 5 | 50 ms |
| S10 | ADC-Zeitüberwachung | keine Wandlung fertig | Fehler 6 | 1 ms |
| S11 | Fehler gespeichert | jeder Fehler 1–6 | gesperrt bis Zündung aus, Blinkcode | — |
| S12 | Sperre beim Start | S1 bei Zündung schon an | Idle-up erst nach Aus/An | — |
| S13 | Startverzögerung | erste 5 s nach Zündung | kein Einschalten möglich | — |
| S14 | Rampe | jeder Ein- und Ausschaltvorgang | Anhebung in 1 s auf und ab | — |
| S15 | Grenzen der Kalibrierung | Lift außerhalb 1–30 % oder Kanäle ungleich | Wert verworfen | — |
| S16 | Prüfsumme der Kalibrierdaten | Kennung oder Summe falsch | Standardwert 0,30 V | beim Start |
| S17 | Option-Bytes nSWBOOT0/nBOOT0 | — | Start immer aus dem Flash | — |
| S18 | Verpolschutz D1 | Verpolung | kein Strom, Relais offen | sofort |
| S19 | TVS D2, Automotive-LDO | Spannungsspitzen, Lastabwurf | Begrenzung auf ca. 39 V | sofort |
| S20 | 100-kΩ-Vorwiderstand am Puffer | — | Pedal auch bei stromlosem Modul unbelastet | — |
| S21 | R32/R33 an den DAC-Pins (Rev. C) | DAC hochohmig | Ausgang 0 V, Steuergerät erkennt Fehler | sofort |
| S22 | Handbremsensperre in Hardware, Q2 (Rev. D) | Handbremse gelöst oder Leitung offen | Gate von Q1 auf 0 V, Relais fällt ab | ca. 10 ms (Filter C27) |
| S23 | Handbremse in Firmware, PB6 (Rev. D) | Handbremse gelöst | sofort Ausschalten ohne Rampe, S1 muss neu geschaltet werden | 1 ms |

Fehler müssen 50 ms anstehen, bevor sie auslösen. Das filtert Störspitzen und liegt deutlich unter der Erkennungszeit des Steuergeräts von mindestens 0,5 s. Die Grenzwerte sind Beispielwerte und werden am Fahrzeug angepasst.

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
| Kalibrierdaten beschädigt | falsche Anhebung | S16 Prüfsumme, S15 Grenzen | Standardwert 0,30 V |
| Störspitzen (EMV) | Fehlauslösung | Filter 1 nF/100 nF, 16-fach Mittelung, 50 ms Entprellung | keine Reaktion auf kurze Spitzen |
| Fehler in der Steuerlogik | falsche Ausgabe | PC-Test 9 Szenarien, Hardware-Absicherungen unabhängig von der Logik | Restrisiko bis zum Hardwaretest |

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

## Platine Rev. D

Die Platine misst 54 × 40 mm, ist zweilagig und bis auf zwei Stecker einseitig mit SMD bestückt. Die KiCad-Designprüfung meldet 0 Fehler und 0 offene Verbindungen.

| Merkmal | Wert |
| --- | --- |
| Größe | 54 × 40 mm, 1,6 mm FR4, 2 Lagen |
| Befestigung | 4 × M3 in den Ecken, Lochabstand 47 × 33 mm |
| Kupfer | Masseflächen auf beiden Lagen, Leiterbahnen ≥ 0,3 mm, Abstand ≥ 0,2 mm, Vias 0,6/0,3 mm |
| Randabstand Kupfer | 0,5 mm (Sperrflächen am Rand) |
| Bauteile | 81, davon J1 bedrahtet (von JLC bestückbar), J2 nicht bestückt |
| Passive Bauteile | 0603, C1 in 1206, C3/C5/C11 in 0805 |
| Opamps | MCP6002T-E/MS (MSOP-8) |
| Relais | Omron G6K-2F-Y DC12 |
| Mikrocontroller | STM32G431KBT3 (LQFP-32, bis 125 °C), Alternative KBT6 (bis 85 °C) |

### Fertigung bei JLC

- Gerber-Daten: JLC\_Gerber\_idleup\_RevD.zip
- Stückliste: JLC\_BOM.csv, LCSC-Nummern für Standardteile eingetragen (nicht nachgeprüft), übrige Teile über die Herstellernummer
- Bestückungspositionen: JLC\_CPL.csv; Lage von Pin 1 bei SOT-23, MSOP, LQFP und Relais in der JLC-Vorschau prüfen

### Änderungen gegenüber früheren Ständen

Rev. D ergänzt den Handbremseneingang (R34–R37, C27, Q2, D5) an J1-6, der bisher Masse war. Rev. C hat R32/R33 (100 kΩ gegen Masse an PA4/PA5) ergänzt. Rev. B hat die Platine von 80 × 56 mm (Rev. A) auf 54 × 40 mm verkleinert, mit MSOP-8-Opamps, B5819W, SMAJ24A, C1 in 1206 und einer 1,27-mm-SWD-Leiste.

## Inbetriebnahme und Tests

Die Steuerlogik hat den PC-Test in allen 10 Szenarien bestanden. Alles Weitere wird in vier Stufen geprüft, jede erst nach Erfolg der vorherigen.

### Bereits erledigt: PC-Test der Logik

| Szenario | Geprüft |
| --- | --- |
| 1 Start, Schalter aus | kein Relais, Ausgang = Pedal, Rücklese-Regelung eingeschwungen |
| 2 Einschalten | nicht in den ersten 5 s, danach Rampe 1 s auf genau +0,30 V, Kanalabstand unverändert |
| 3 Pedal über der Anhebung | Originalsignal bis Vollgas, kein Fehler |
| 4 Ausschalten | Rampe zurück, dann Relais ab, Ausgang = Pedal |
| 5 Korrelationsfehler | Fehler 4, Relais ab nach ≤ 51 ms |
| 6 Ausgangsstufe defekt | Fehler 5 |
| 7 Kalibrierung | Moduswechsel nach 5× Aus/An, Wert übernommen und gespeichert |
| 8 Referenz fehlt | Fehler, kein Relais |
| 9 Schalter bei Zündung an | erst nach Aus/An aktiv |
| 10 Handbremse | ohne Handbremse kein Idle-up; Lösen schaltet sofort ab; nach erneutem Anziehen erst mit S1 Aus/An wieder aktiv |

### Stufe 1: Platine ohne Fahrzeug

1. 12 V über Labornetzteil mit 100 mA Strombegrenzung, +5V\_A und +3V3 messen.
2. Firmware über J2 flashen, Option-Bytes setzen.
3. Pedal mit zwei Potis nachbilden (VPA 0,8–4 V, VPA2 jeweils 0,8 V höher), VCPA/VCP2 an 5 V.
4. Durchreichen, Anheben und alle Fehlercodes auslösen; Debug-Werte mit dem Multimeter vergleichen.
5. Debugger anhalten: Relais muss innerhalb von ca. 15 ms abfallen.

### Stufe 2: Fahrzeug, nur mitlesen

Modul über den Y-Adapter einschleifen, PA8 bzw. Relais nicht angesteuert. Pedalwerte über die Debug-Ausgabe aufzeichnen und mit den Grenzwerten in config.h abgleichen.

### Stufe 3: Fahrzeug, Durchreichen

Relais anziehen lassen, ohne Anhebung (Lift sehr klein). Per OBD Pedalwerte und Fehlercodes beobachten, Umschalten mehrfach wiederholen.

### Stufe 4: Fahrzeug, Anhebung

Kalibrieren, Idle-up im Stand unter Last (Licht, Gebläse, Winde) prüfen, Drehzahl und Ladespannung messen. Erst danach im normalen Betrieb nutzen.

## Offene Punkte

- [ ] Polung der Relaisspule (Pin 1 = Plus?) im Omron-Datenblatt G6K prüfen
- [ ] ADC-Kanalzuordnung in STM32CubeMX gegenprüfen
- [ ] LCSC-Nummern und Lage von Pin 1 im JLC-Upload prüfen
- [ ] Platine Rev. D bei JLC bestellen; Handbremsenkontakt am Fahrzeug festlegen (eigener Mikroschalter empfohlen) und Spannungen messen
- [ ] Pedalspannungen am GRJ78 messen, Grenzwerte in config.h anpassen
- [ ] Labortest Stufe 1 bis Fahrzeugtest Stufe 4

## Dateien

Alle Dateien liegen im Ordner IDLEUP\_GRJ78.

| Ordner | Inhalt |
| --- | --- |
| Schaltplan | Gesamtschaltplan (PDF, PNG), ausführlicher Schaltplan 8 Seiten (PDF) |
| Platine RevD | KiCad-Platine, Gerber, BOM, CPL, Bestückungsplan, Ansicht, README |
| Firmware | Quelltext 1.1.0, Makefile.txt (in Makefile umbenennen), idleup.hex/.bin/.elf, README |
| Archiv | Platine Rev. A (ZIP), Platine RevB, Platine RevC |

## Revisionen

| Datum | Stand | Änderung |
| --- | --- | --- |
| 20.12.2026 | Schaltplan und Platine Rev. D, Firmware 1.1.0 | Idle-up nur bei angezogener Handbremse, Sperre in Hardware und Firmware |
| 20.12.2026 | Schaltplan und Platine Rev. C | R32/R33 100 kΩ an PA4/PA5, Restrisiko R1 abgesichert |
| 20.12.2026 | Designdokument 1.0 | erste Fassung |
| 20.12.2026 | Firmware 1.0.0 | erste Fassung, PC-Test bestanden |
| 20.12.2026 | Platine Rev. B | 54 × 40 mm, kleinere Gehäuse |
| 20.12.2026 | Platine Rev. A | 80 × 56 mm, erste Fassung |
| 20.12.2026 | Schaltplan Rev. A | erste Fassung |
