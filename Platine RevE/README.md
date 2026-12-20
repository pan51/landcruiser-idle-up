# Idle-up-Modul GRJ78 – Platine Rev. E

Leerlaufanhebung per Schalter für den Windenbetrieb, Toyota Land Cruiser GRJ78 (1GR-FE). Das Modul sitzt zwischen Gaspedal und Motorsteuergerät. Ohne Strom, bei Reset oder Fehler verbindet das Relais das Pedal direkt mit dem Steuergerät.

Stand: 20.12.2026. Rev. E ersetzt Rev. D/D1 und ist neu platziert und neu geroutet. Nicht auf Hardware getestet. Firmware ab 1.3.0 verwenden.

## Eckdaten

- 54 × 40 mm, 2 Lagen, 1,6 mm FR4, 4 × M3 in den Ecken (Lochabstand 46 × 32 mm, an GND)
- 94 Bauteile, SMD einseitig oben; J1 (Micro-Fit, THT) wird mitbestückt, J2 (SWD, 1,27 mm) bleibt unbestückt
- Leiterbahnen 0,3 mm, Versorgung 0,5 mm, wo Platz ist; Abstand ≥ 0,2 mm; Vias 0,6/0,3 mm; Kupfer ≥ 0,8 mm vom Rand
- Unterseite fast durchgehend Massefläche, Oberseite Signale mit Massefläche
- KiCad-Designprüfung (7.0.11, mit Bibliotheksvergleich): 0 Verletzungen, 0 offene Verbindungen, 0 Footprint-Fehler

## Was Rev. E gegenüber Rev. D1 ändert

| Thema | Rev. D1 | Rev. E |
|---|---|---|
| LED „Idle-up aktiv“ | J1-5 war direkt der Drain von Q1: Masseschluss der LED-Leitung zog das Relais an, vorbei an Q1 und Q2 | eigener LED-Treiber Q3 (MMBT5401) mit R38/R39; J1-4 = LED +, LED − an Fahrzeugmasse. Die Relaisspule ist von außen nicht mehr erreichbar |
| J1-5 | LED − | EPA-Messeingang (Sensormasse des Steuergeräts), R40/R41 100 kΩ, C28, Klemmung D7, an PA2 |
| S1-Eingang | 10 kΩ nach 3,3 V, 1 kΩ direkt an PB4 | 10 kΩ nach +12 V (1,2 mA Kontaktstrom), Teiler 100k/39k, Klemmung D6 – verträgt 12 V an der Leitung |
| Verpolschutz D1 | BAV21 (200 mA) | SM4007PL (1 A, 1000 V, SOD-123FL) |
| PA9/PA10 | offen (können den USB-C-Pull-down an PB4/PB6 einschalten) | an Masse |
| Debug-Ausgabe | nicht herausgeführt | PB3 (USART2_TX) an J2-6 |
| Mikrocontroller | STM32G431KBT3 (bei LCSC nicht gefunden) | STM32G431KBT6 (LCSC C529357) |
| Platzierung | Raster, Abblockkondensatoren 5–12 mm vom Pin, Pedalleitung 82 mm | funktional gruppiert: Abblockkondensatoren 1–2,5 mm am Pin, Relais direkt am Stecker, Pedalleitungen ca. 20 mm |
| C28, R27, R29, R30 | – / 2k2 / 1k / 10k | 10 nF / 3k3 / 100k / 10k |

## Anschluss J1 (Molex Micro-Fit 3.0, 2×6, 43045-1212)

| Pin | Signal | Pin | Signal |
|---|---|---|---|
| 1 | +12 V Klemme 15 (Sicherung 1 A im Kabel) | 7 | VPA vom Pedal |
| 2 | Masse (Karosserie) | 8 | VPA2 vom Pedal |
| 3 | Schalter S1 (schaltet gegen Masse) | 9 | VCPA (Abgriff) |
| 4 | LED „Idle-up aktiv“ + (3,3 kΩ auf der Platine, ca. 3 mA) | 10 | VCP2 (Abgriff) |
| 5 | **EPA (Abgriff der Sensormasse, nur Messung)** | 11 | VPA zum Steuergerät |
| 6 | Handbremse: Kontakt gegen Masse = angezogen | 12 | VPA2 zum Steuergerät |

Die LED kommt zwischen J1-4 und Fahrzeugmasse (Kathode an Masse). EPA wird im Y-Adapter nur abgegriffen und läuft wie VCPA, VCP2 und EPA2 1:1 vom Pedal zum Steuergerät. Bleibt J1-5 offen, arbeitet das Modul ohne Masseausgleich wie Rev. D.

## SWD/Debug J2 (1×6, 1,27 mm, nicht bestückt)

1 = 3V3, 2 = SWDIO, 3 = SWCLK, 4 = NRST, 5 = GND, 6 = TX (115200 Baud, CSV alle 100 ms).

## Dateien

- `idleup.kicad_pcb`, `idleup.kicad_pro` – KiCad 7 (öffnet auch in 8/9)
- `JLC_Gerber_idleup_RevE.zip` – Gerber- und Bohrdaten
- `JLC_BOM.csv`, `JLC_CPL.csv` – Stückliste und Bestückungspositionen
- `Netzliste_RevE.csv` – Bauteil, Pin, Netz; maßgeblich für die Schaltung
- `Bestueckungsplan.pdf`, `Platine RevE Oberseite Unterseite.png`
- `werkzeuge/` – Skripte, mit denen Platzierung, Routing und Fertigungsdaten erzeugt wurden (pcbnew-Python, eigener Rasterrouter in C)

## Bestellung bei JLCPCB

1. Gerber-ZIP hochladen: 2 Lagen, 1,6 mm, 1 oz, Bestückung oben.
2. `JLC_BOM.csv` und `JLC_CPL.csv` hochladen. 29 von 31 Zeilen haben eine geprüfte LCSC-Nummer. Von Hand wählen: **D2 SMAJ24A** (SMA, unidirektional) und **J1 Molex 43045-1212**. Lagerbestand prüft das BOM-Tool.
3. **Lage in der Bestückungsvorschau prüfen.** Die Drehwinkel für SOT-23, SOT-23-5, MSOP-8, LQFP-32 und das Relais sind um 270° gegenüber KiCad korrigiert (Tabelle des Projekts JLCKicadTools). Ob das zu JLCs aktueller Bauteilbibliothek passt, zeigt nur die Vorschau: Pin 1 von U1–U5, Q1–Q3, D3, D5–D7 und K1, Kathode von D1, D2, D4 und LED2 kontrollieren.
4. J2 nicht bestücken.

## Erste Inbetriebnahme

1. 12 V über Labornetzteil mit 100 mA Strombegrenzung; +5 V und +3,3 V messen.
2. Firmware 1.3.0 über J2 flashen. Option-Bytes: nSWBOOT0 = 0, nBOOT0 = 1, BOR_LEV = 4, IWDG_SW = 0.
3. Pedal mit zwei Potis nachbilden, VCPA/VCP2 an 5 V, J1-5 an Masse. Debug-Werte an J2-6 mit dem Multimeter vergleichen.
4. Durchreichen, Anheben und alle Fehlercodes prüfen. Debugger anhalten: Das Relais muss abfallen.
5. LED-Leitung J1-4 und danach J1-5 gegen Masse und gegen 12 V kurzschließen: Das Relais darf nicht anziehen.
6. Im Fahrzeug: erst mitlesen, dann Durchreichen, dann Anhebung; per OBD auf Fehlercodes achten.
