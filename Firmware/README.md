# Idle-up-Modul GRJ78 – Firmware 1.3.0

Firmware für den STM32G431KB auf der Idle-up-Platine **Rev. E**. Auf Rev. D/D1 läuft sie nicht richtig (andere Pins für Debug-Ausgabe und EPA-Messung, anderer S1-Eingang). Direkt auf Registerebene geschrieben (CMSIS, ohne HAL), Makefile-Projekt, ca. 5 KB.

Neu in 1.3.0 (zweiter Design-Review, Platine Rev. E):
- Masseausgleich: EPA (Sensormasse des Steuergeräts) wird an PA2 gemessen, alle Werte werden auf EPA umgerechnet. Die Anhebung bleibt damit gleich, wenn sich die Masse unter Windenlast verschiebt. Ist J1-5 offen, arbeitet die Firmware ohne Ausgleich.
- Debug-Ausgabe auf PB3 (J2-6) statt PA2.
- S1 an PB4 ohne internen Pull-up (die Platine zieht die Leitung auf 12 V).
- Ausgang mehr als 0,5 V zu hoch: Abschaltung nach 10 ms statt 50 ms.
- ADC-Takt asynchron vom Systemtakt, DAC-Start mit begrenzter Wartezeit, Anhebung in jedem Schritt auf den Höchstwert begrenzt.
- `BOARD_NUCLEO` in `config.h` für den Labortest auf dem NUCLEO-G431KB.

Neu in 1.2.0 (Design-Review 20.12.2026):
- USB-C-„Dead-Battery“-Pull-down an PB4/PB6 abgeschaltet (sonst lesen Schalter und Handbremse u. U. dauernd „low“).
- Skalierung für Rev. D1: `DIV_IN` 1,75, `OUT_GAIN` 1,667, DAC-Sollwert auf 0,2–3,1 V begrenzt.
- Grenzwerte nach Toyota-Handbuch 1GR-FE (FJ Cruiser), Anhebung höchstens 10 % (vorher 30 %), Standard ohne Kalibrierung 0,15 V (vorher 0,30 V).
- Einschalten nur mit plausiblem Leerlauf (Pedal seit dem Start einmal losgelassen).
- Neuer Fehler 7: Was das ECU bei angezogenem Relais sieht, verlässt das Korrelationsfenster VPA2 − VPA 0,45–1,15 V.
- Cache nach dem Flash-Schreiben verworfen, Watchdog vor der übrigen Initialisierung, Zeitfenster gegen Überlauf von `g_ms` gesichert, Fehlerhandler schaltet den DAC ab, PB8 als Eingang.

Neu in 1.1.0: Idle-up nur bei angezogener Handbremse (PB6). Die Platine sperrt das Relais zusätzlich in Hardware über Q2.

Stand 20.12.2026: Die Firmware kompiliert mit arm-none-eabi-gcc 13.2 ohne Warnungen (5,8 KB). Die Steuerlogik besteht den PC-Test in 19 Szenarien. Auf echter Hardware ist sie noch nicht getestet.

## Funktion

- Jede Millisekunde: Pedal (VPA, VPA2), Referenzen (VCPA, VCP2) und die eigenen Ausgänge messen, 16-fach gemittelt.
- Ausgabe pro Kanal: **max(Pedal, Untergrenze)**. Die Untergrenze ist die gelernte Leerlaufstellung plus die Anhebung. Alles wird als Anteil von VCPA bzw. VCP2 gerechnet, Schwankungen der 5-V-Versorgung des Steuergeräts heben sich also auf.
- Die Ausgänge werden zurückgelesen und langsam nachgeregelt. Das gleicht Bauteiltoleranzen von DAC und Verstärker aus.
- Bei ausgeschaltetem Idle-up gibt der Ausgang trotzdem das Pedalsignal aus. Das Umschalten des Relais ist dadurch stoßfrei.
- Relais K1 zieht nur an, solange PA8 in der Hauptschleife umgeschaltet wird (Ladungspumpe). Bei Absturz, Reset, Fehler oder fehlendem Strom fällt das Relais ab und das Pedal geht direkt zum Steuergerät.
- Unabhängiger Watchdog (128 ms). Das Relais fällt unabhängig davon schon nach ca. 15 ms ab, weil die Pumpe stoppt.

## Bedienung

| Situation | Verhalten |
|---|---|
| Handbremse gelöst | Idle-up gesperrt (Firmware und Hardware) |
| Zündung an, S1 aus | normal, Idle-up bereit |
| Pedal seit Zündung nie losgelassen | Idle-up gesperrt (Doppelblitz), bis das Pedal losgelassen war |
| Zündung an, S1 schon an | Idle-up bleibt aus, bis S1 einmal aus und wieder an war |
| S1 an, Handbremse angezogen (frühestens 5 s nach Zündung an) | Relais zieht an, Anhebung steigt in 1 s an |
| Handbremse gelöst, während Idle-up aktiv ist | sofort aus, ohne Rampe; danach S1 erst aus und wieder an |
| S1 aus | Anhebung geht in 1 s zurück, dann fällt das Relais ab |
| Pedal weiter durchgetreten als die Anhebung | Originalsignal, volle Funktion bis Vollgas |

## Status-LED (LED2 auf der Platine)

| Muster | Bedeutung |
|---|---|
| aus | bereit, kalibriert |
| kurzer Blitz alle 3 s | bereit, aber noch nicht kalibriert (Anhebung 0,15 V) |
| Doppelblitz alle 1,5 s | S1 an, wartet auf angezogene Handbremse oder losgelassenes Pedal |
| blinkt 2× pro Sekunde | Anhebung läuft hoch/runter |
| an | Idle-up aktiv |
| blinkt schnell | Kalibriermodus |
| 2 s an | Kalibrierung gespeichert |
| 2 s schnell flackern | Kalibrierwert ungültig |
| n Impulse, Pause | Fehler n (siehe unten), Idle-up gesperrt bis Zündung aus |

## Fehlercodes

| n | Fehler |
|---|---|
| 1 | VCPA oder VCP2 außerhalb 4,5–5,5 V |
| 2 | VPA außerhalb 0,40–4,80 V |
| 3 | VPA2 außerhalb 1,15–5,15 V |
| 4 | Abstand VPA2 − VPA weicht mehr als 0,4 V vom gelernten Wert ab |
| 5 | Ausgang weicht mehr als 0,15 V vom Sollwert ab (Ausgangsstufe) |
| 6 | ADC antwortet nicht |
| 7 | Relais an und Ausgang VPA2 − VPA außerhalb 0,45–1,15 V (sonst P2121 im ECU) |

Ein Fehler muss 50 ms lang anstehen, bevor er auslöst. Die Grenzwerte stehen in `src/config.h` und sind Beispielwerte. Passe sie an die Werte an, die du an deinem Pedal misst.

## Kalibrieren (gewünschte Drehzahl einlernen)

1. Zündung an, Motor starten und warm laufen lassen, Pedal nicht berühren.
2. Innerhalb der ersten 5 s nach Zündung an: S1 **5× ein und aus** schalten (Handbremse dafür nicht nötig). Die LED blinkt schnell.
3. Mindestens 3 s nach Beginn des Kalibriermodus warten. Dann das Pedal so weit treten, bis die gewünschte Drehzahl anliegt, und halten.
4. S1 einmal umschalten. Die Anhebung wird gespeichert (LED 2 s an). Das Relais bleibt in der Kalibrierung offen.
5. S1 auf aus, danach wie gewohnt einschalten.

Die Anhebung wird im letzten Flash-Sektor gespeichert (0x0801F800) und bleibt nach einem Neuflashen erhalten, solange dieser Sektor nicht gelöscht wird. Gültiger Bereich: 1–10 % von VCPA (höchstens 0,5 V). Beide Kanäle müssen ähnlich weit angehoben sein.

Hinweis: Die Pedalstellung entspricht einer festen Drosselklappenöffnung, keiner geregelten Drehzahl. Unter Windenlast sinkt die Drehzahl etwas. Am besten mit eingeschalteten Verbrauchern kalibrieren.

## Bauen

Die Bauanleitung für make liegt als `Makefile.txt` bei, weil die Ablage eine Datei namens „Makefile“ nicht direkt schreiben darf. Vor dem ersten Bauen in `Makefile` umbenennen.

macOS: `brew install --cask gcc-arm-embedded` (oder Arm GNU Toolchain von arm.com), dann im Ordner:

```
make
```

Ergebnis: `build/idleup.hex` und `build/idleup.bin`. Fertig gebaute Dateien liegen bei.

In STM32CubeIDE: File → New → Makefile Project with Existing Code, Ordner wählen, Toolchain „MCU ARM GCC“.

## Flashen

- STM32CubeProgrammer: ST-LINK anschließen, Connect, `idleup.hex` öffnen, Download.
- Oder per Kommandozeile: `make flash` (braucht `STM32_Programmer_CLI` im Pfad).
- SWD-Anschluss J2 (1,27 mm): 1 = 3V3, 2 = SWDIO, 3 = SWCLK, 4 = NRST, 5 = GND, 6 = Debug-TX. Die Platine muss dabei mit 12 V versorgt sein. Pin 1 nur als Spannungsreferenz für den ST-LINK verwenden.

Empfohlene Option-Bytes (einmalig im CubeProgrammer, Reiter „OB“): `nSWBOOT0 = 0`, `nBOOT0 = 1` (Start immer aus dem Flash, egal welcher Pegel an PB8 liegt), `BOR_LEV = 4` (Reset unter ca. 2,8 V) und `IWDG_SW = 0` (Watchdog läuft ab dem Reset in Hardware).

## Debug-Ausgabe

PB3 (USART2 TX) an J2-6, 115200 Baud, alle 100 ms eine CSV-Zeile:

`ms, Zustand, Handbremse (1 = angezogen), Fehler, Rampe %, VPA, VPA2, VCPA, VCP2, OUT1, OUT2, FB1, FB2, Delta, EPA (alles mV), Lift1, Lift2 (×10⁻⁴)`

Zustand: 0 aus, 1 Relais zieht an, 2 aktiv, 3 Relais fällt ab, 4 Kalibrierung. Auf dem NUCLEO-G431KB (`BOARD_NUCLEO 1`) kommt die Ausgabe über PA2 und USB am virtuellen COM-Port an.

## Labortest auf dem NUCLEO-G431KB

- In `src/config.h` `BOARD_NUCLEO` auf 1 setzen: Debug-TX auf PA2, kein Rücklesen (PA3 ist dort der COM-Port), keine EPA-Messung, PB4 mit internem Pull-up. Für die Platine wieder auf 0.
- Handbremse: PB6 über 10 kΩ auf Masse = angezogen, offen bzw. 3,3 V = gelöst. Auf dem Nucleo fehlt der Teiler, also direkt schalten.
- Pedal mit zwei Potis an 5 V nachbilden. VPA etwa 0,8–4 V, VPA2 jeweils 0,8 V höher. Über Teiler 15k/20k an PA0, PA1 anlegen, Referenzen 5 V über Teiler 15k/20k an PA6, PA7.
- Relais und Ladungspumpe an PA8 aufbauen oder PA8 mit dem Oszilloskop ansehen: 500-Hz-Rechteck, solange Idle-up aktiv ist.
- Debugger anhalten: PA8 bleibt stehen, das Relais muss abfallen.

## Vor dem ersten Einsatz prüfen

- ADC-Kanalzuordnung ist gegen das Datenblatt DS12589 geprüft (PA0 = ADC12_IN1, PA1 = ADC12_IN2, PA3 = ADC1_IN4, PB0 = ADC1_IN15, PA6 = ADC2_IN3, PA7 = ADC2_IN4).
- Schleifenzeit messen: PA8 muss im aktiven Zustand ein sauberes 500-Hz-Rechteck zeigen (Rechnung: 7 Wandlungen × 16 × 60 Takte bei 16 MHz = 0,42 ms).
- Werte über die Debug-Ausgabe mit einem Multimeter vergleichen.
- Im Fahrzeug zuerst ohne Relais (K1 nicht angesteuert, z. B. PA8 abgeklemmt) nur mitlesen. Dann Durchreichen testen. Erst danach die Anhebung, dabei per OBD auf Fehlercodes achten.

## Dateien

- `src/main.c` – Hardware: Takt, ADC, DAC, GPIO, Watchdog, Flash, UART, Hauptschleife
- `src/logic.c`, `src/logic.h` – Steuerlogik (hardwareunabhängig)
- `src/config.h` – alle Parameter
- `src/startup.c`, `stm32g431kb.ld` – Startcode und Speicheraufteilung
- `cmsis/` – Registerdefinitionen von ST und Arm (Apache-2.0)
- `test/test_logic.c` – Test der Logik auf dem PC (19 Szenarien): `gcc -Isrc test/test_logic.c src/logic.c -lm && ./a.out`
- `build/idleup.hex`, `build/idleup.bin` – fertige Firmware
