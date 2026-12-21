# Idle-up-Modul GRJ78 – Unterlage für das Vorgespräch zur Abnahme

Leerlaufanhebung per Schalter für den Seilwindenbetrieb. Diese Unterlage fasst Funktion, Einbau und Sicherheitskonzept zusammen und listet die Fragen an den Sachverständigen. Ausführlich: „Idle-up-Modul GRJ78 Designdokument“.

| | |
| --- | --- |
| Fahrzeug | Toyota Land Cruiser GRJ78, 4,0-l-V6-Benziner 1GR-FE, elektronisches Gaspedal |
| FIN / Kennzeichen | |
| Halter | |
| Stand des Moduls | Platine Rev. E, Firmware 1.3.0. Entwurf: noch nicht gebaut, noch nicht im Fahrzeug erprobt, keine EMV-Messung |
| Unterlagen | Designdokument mit Fehlerbetrachtung, Schaltplan, Quellcode (öffentlich: github.com/pan51/landcruiser-idle-up) |

## Zweck

Beim Betrieb der elektrischen Seilwinde reicht der Ladestrom der Lichtmaschine im Leerlauf nicht aus. Ältere Land-Cruiser-Modelle haben dafür einen Idle-up-Eingang am Motorsteuergerät, der GRJ78 nicht. Das Modul hebt die Leerlaufdrehzahl deshalb an, indem es dem Motorsteuergerät ein leicht getretenes Gaspedal meldet.

## Funktion

- **Bedienung:** Kippschalter im Cockpit, Kontrollleuchte „Idle-up aktiv“ im Sichtfeld.
- **Freigabe nur im Stand:** Idle-up ist nur bei angezogener Handbremse möglich. Die Sperre wirkt in Hardware (Transistor sperrt das Relais) und zusätzlich in der Firmware. Lösen der Handbremse schaltet sofort ab.
- **Anhebung:** fester Wert, beim Einbau eingelernt (Zieldrehzahl ________ /min). Technisch begrenzt auf höchstens 10 % des Pedalsignalbereichs. Ein- und Ausschalten mit 1 s Rampe.
- **Pedal hat Vorrang:** Das Modul gibt immer mindestens das Pedalsignal aus. Es kann nie weniger Gas erzwingen, mehr Gas nur bis zur eingelernten Untergrenze.
- **Startsperren:** In den ersten 5 s nach Zündung aus Idle-up gesperrt. Steht der Schalter beim Start schon auf „an“, muss er erst aus- und wieder eingeschaltet werden. War das Pedal seit dem Start nie losgelassen, bleibt Idle-up gesperrt.
- **Ohne Idle-up** ist das Pedal über die Ruhekontakte eines Relais direkt mit dem Steuergerät verbunden, ohne aktive Elektronik dazwischen.

## Einbau

- Y-Kabel zwischen Gaspedal und Fahrzeugkabelbaum mit Original-Steckverbindern. Der Kabelbaum wird nicht aufgeschnitten; ohne Kabel ist das Fahrzeug im Originalzustand.
- Das Motorsteuergerät und seine Software bleiben unverändert.
- Versorgung über Zündungsplus, eigene Sicherung 1 A; Masse an Karosserie.
- Modul in einem Kunststoffgehäuse (59 × 45 × 17 mm) im Innenraum.

## Sicherheitskonzept

Der sichere Zustand ist der Originalzustand: Relais offen, Pedal direkt am Steuergerät. Jede Absicherung führt dorthin, und keine braucht dafür einen funktionierenden Mikrocontroller.

| Fall | Reaktion | Zeit |
| --- | --- | --- |
| Modul ohne Strom, Stecker ab, Sicherung defekt | Relais-Ruhekontakt: Pedal direkt | sofort |
| Mikrocontroller hängt oder startet neu | Relais wird nur von einem laufend erzeugten Taktsignal gehalten (Ladungspumpe) und fällt ab; zusätzlich Watchdog | ca. 15 ms |
| Handbremse gelöst | Hardwaresperre hält das Relais offen, Firmware schaltet ab | ca. 10 ms |
| Pedalsignal außerhalb des Bereichs oder beide Kanäle passen nicht zusammen | Fehler, Relais ab | 50 ms |
| Ausgangssignal weicht vom Sollwert ab (Rücklesen) | Fehler, Relais ab | 50 ms, bei mehr als 0,5 V zu hoch 10 ms |
| Versorgung des Pedalsensors außerhalb 4,5–5,5 V | Fehler, Relais ab | 50 ms |
| Jeder erkannte Fehler | gesperrt bis zum nächsten Zündungszyklus, Blinkcode | — |
| Verpolung, Spannungsspitzen | Verpolschutzdiode, Schutzdiode (TVS), Automotive-Spannungsregler | sofort |

Alle Reaktionszeiten liegen deutlich unter der Fehlererkennung des Motorsteuergeräts (0,5 s); dessen eigene Pedalüberwachung bleibt voll wirksam.

## Bekannte Grenzen

- **Keine Hardware-Begrenzung der Anhebung:** Ein Defekt im Ausgangsverstärker kann bei aktivem Idle-up für 10–50 ms ein zu hohes Signal ausgeben, bevor das Relais abfällt. Nutzung nur im Stand ohne eingelegten Gang.
- **Handbremse als Stand-Kriterium:** Ein Kurzschluss der Handbremsleitung gegen Masse würde als „angezogen“ gelten. Der Schalter bleibt trotzdem nötig, die Kontrollleuchte zeigt den Zustand.
- **Keine Gang- oder Geschwindigkeitsabfrage.**
- **Noch nicht erprobt:** Hardware, Fahrzeugtest und EMV-Messung stehen aus.

## Fragen an den Sachverständigen

1. Erlischt durch den Einbau die Betriebserlaubnis (§ 19 Abs. 2 StVZO)? Ist damit eine Begutachtung nach § 21 StVZO nötig, oder reicht eine Änderungsabnahme?
2. **EMV:** Ist ein Prüfbericht nach UN-Regelung Nr. 10 für das Modul (als elektrische/elektronische Unterbaugruppe) aus einem akkreditierten Labor erforderlich? Welche Prüfungen genau (Störaussendung, Störfestigkeit, Transienten)? Gibt es eine Alternative, etwa eine Prüfung am Fahrzeug?
3. **EMV-Nachweis ohne E-Zeichen:** Eine Typgenehmigung beim KBA (E-Prüfzeichen) ist für ein Einzelstück nicht verhältnismäßig. Wird ein R10-Prüfbericht eines akkreditierten Labors ohne KBA-Genehmigung als EMV-Nachweis für die Einzelabnahme anerkannt? Muss das Labor zugleich Technischer Dienst sein?
4. **Funktionssicherheit:** Reicht die Fehlerbetrachtung im Designdokument? In welcher Form wird sie erwartet? Ist ein Funktionsnachweis am Fahrzeug nötig (z. B. Fehlercodes auslesen, Abschalten beim Lösen der Handbremse vorführen)?
5. **Freigabebedingungen:** Genügt die Handbremse, oder wird zusätzlich eine Abfrage von Leerlaufstellung des Getriebes, Kupplung oder Geschwindigkeit verlangt?
6. Wird eine Begrenzung der Anhebung in Hardware gefordert (unabhängig vom Mikrocontroller)?
7. Sind Nachweise zu Abgas oder Geräusch nötig, obwohl sich nur der Leerlauf im Stand ändert?
8. Gibt es Anforderungen an Einbauort, Befestigung, Kabelführung, Absicherung oder Kennzeichnung des Moduls?
9. Wie würde der Eintrag lauten, was kostet die Abnahme, und was soll zum Termin mitgebracht werden?

## Notizen

&nbsp;

&nbsp;

&nbsp;

&nbsp;
