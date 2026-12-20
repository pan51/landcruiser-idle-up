# Idle-up-Modul GRJ78 – Gehäuse für Platine Rev. E

Zweiteiliges Gehäuse zum 3D-Druck für die Platine Rev. E (54 × 40 mm). Der Stecker J1 wird von oben durch den Deckel gesteckt. Stand: 20.12.2026, konstruiert aus den Platinendaten, noch nicht gedruckt.

![Ansichten](Gehäuse%20Ansicht.png)

## Dateien

| Datei | Inhalt |
|---|---|
| `Gehäuse Unterteil mit Laschen.stl` | Wanne mit zwei Befestigungslaschen (Loch 4,5 mm) |
| `Gehäuse Unterteil ohne Laschen.stl` | dieselbe Wanne ohne Laschen, z. B. für Klettband oder Kabelbinder |
| `Gehäuse Deckel.stl` | Deckel, liegt schon in Drucklage (Außenseite unten) |
| `Gehäuse Ansicht.png` | Ansichten mit Platine und Stecker |
| `gehaeuse.py` | Skript, das die STL-Dateien erzeugt; alle Maße stehen oben als Parameter |

## Eckdaten

- Außenmaß 59 × 45 × 17 mm, mit Laschen 81 mm lang; Wand, Boden und Deckel 2 mm
- Platine liegt auf vier Eckblöcken, 3,5 mm über dem Boden (Platz für die Lötstifte von J1); 0,5 mm Luft zur Wand
- Innen 7,9 mm über der Platine; das höchste Bauteil außer J1 ist das Relais mit 5,2 mm
- Der Deckel schließt bündig mit der Oberkante von J1 ab (9,9 mm über der Platine)
- Vier Niederhalter im Deckel drücken die Platine auf die Eckblöcke; ein umlaufender Rand zentriert den Deckel

## Öffnungen im Deckel

| Öffnung | Maß | Zweck |
|---|---|---|
| J1 | 8,4 × 23,2 mm, rundum 0,5 mm Luft zum Stiftleistengehäuse | Stecker Molex 43025-1200 |
| Riegelfreiraum an J1 | 3,3 × 9 mm zur Platinenmitte hin | Rastriegel des Steckers kann einrasten und gedrückt werden |
| J2 | Schlitz 3 × 8,7 mm | SWD und Debug-Ausgabe (1×6, 1,27 mm) |
| LED2 | Loch 3 mm | Status-LED sichtbar |

Der gesteckte Stecker steht rund 7,7 mm über dem Deckel, das Kabel geht nach oben ab.

## Verschraubung

- 4 × Senkkopfschraube M3 × 16 (DIN 965 oder ISO 10642)
- 4 × Sechskantmutter M3 (DIN 934), von unten in die Taschen drücken

Die Länge muss 16 mm sein: 14 mm greift nicht in die Mutter, 18 mm steht unten über. Die Schrauben gehen durch Deckel, Niederhalter, Platine und Eckblock.

## Druck

- Unterteil mit dem Boden aufs Druckbett, Deckel so wie in der Datei (Außenseite unten). Beide Teile brauchen keine Stützen.
- Schichthöhe 0,2 mm, 3 Wandlinien, 20–30 % Füllung
- Material PETG oder ASA. PLA wird im Fahrzeuginnenraum in der Sonne weich.

## Zusammenbau

1. Muttern von unten in die vier Taschen drücken.
2. Platine einlegen, J1 zeigt zur Seite mit der großen Deckelöffnung.
3. Deckel aufsetzen, vier Schrauben anziehen, bis der Deckel aufliegt.
4. Stecker von oben stecken, bis der Riegel einrastet.

## Geprüft und nicht geprüft

Geprüft am Modell:

- Alle drei Netze sind geschlossen (wasserdicht) und bestehen aus je einem Teil.
- Keine Überschneidung mit Platine, J1, gestecktem Stecker, Lötstiften und den 88 SMD-Bauteilen. Kleinster Abstand eines Bauteils zum Deckel: 1,3 mm.
- Lage von J1, J2, LED2 und den vier Bohrungen stammt direkt aus `idleup.kicad_pcb`.

Nicht geprüft:

- Das Gehäuse ist nicht gedruckt. Passungen (Platine in der Wanne, Deckelrand, Muttertaschen) zeigt erst der erste Druck.
- Die Höhe von J1 (9,91 mm) und die gesteckte Höhe (17,64 mm) stammen aus Molex-Unterlagen, Länge und Breite aus dem KiCad-Footprint. Das Maß des Rastriegels habe ich nicht gefunden; der Freiraum ist deshalb großzügig geschätzt.
- Das Gehäuse ist nicht dicht gegen Wasser oder Staub. Es ist für den trockenen Innenraum gedacht.

Passt etwas nicht, die Parameter am Anfang von `gehaeuse.py` ändern (z. B. `GAP`, `J1_CLR`, `LATCH`, `NUT_AF`) und das Skript neu laufen lassen: `pip install manifold3d numpy`, dann `python3 gehaeuse.py`.
