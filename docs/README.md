<!--
SPDX-FileCopyrightText: 2026 PhantomTrailer contributors
SPDX-License-Identifier: CC-BY-SA-4.0
-->

# PhantomTrailer – Nachrüstanleitung

Elektrischer Hilfsantrieb mit Zugkraftregelung für Dreirad-Lastenanhänger (z. B. Carla Cargo, AleXargo).

**[Weboberfläche](https://fried-chycken.github.io/PhantomTrailer/app/)** (Parameter, Live-Ansicht, Logdateien, Firmware aufspielen – Chrome/Edge) · **[Repository auf GitHub](https://github.com/fried-chycken/PhantomTrailer)**

> **Status: Entwurf.** Hardware und Firmware sind noch nicht am Fahrzeug erprobt. Die Firmware für den hier beschriebenen Aufbau (Arduino Nano + HX711) ist übersetzt, aber noch nicht auf Hardware getestet, siehe [07-firmware.md](07-firmware.md).

## Sicherheits- und Haftungshinweis

- PhantomTrailer ist ein privates Versuchsprojekt. Hardware und Firmware sind nicht erprobt, nicht zertifiziert und nicht zugelassen.
- Der Nachbau betrifft ein Fahrzeug im Straßenverkehr, einen Lithium-Akku und einen Motor, der unerwartet anlaufen kann. Fehler können zu Unfällen, Bränden und Verletzungen führen.
- Nachbau und Betrieb erfolgen auf eigene Verantwortung. Wer nachbaut, muss Aufbau, Funktion und Sicherheitsfunktionen selbst prüfen.
- Es wird keine Gewähr für Richtigkeit, Vollständigkeit oder Funktion übernommen. Es gelten die Haftungsausschlüsse der Lizenzen (siehe [Lizenz](#lizenz)).
- Ob Betrieb und Umbau am Einsatzort rechtlich zulässig sind (z. B. Straßenverkehrsrecht, Versicherung), ist selbst zu prüfen.

## Funktionsprinzip

- Nabenmotor im Vorderrad des Anhängers.
- Wägezelle im Gewindeauge der Kupplung misst die Zugkraft zwischen Fahrrad und Anhänger.
- Ein Arduino Nano regelt die Gasspannung des Motorcontrollers so, dass eine kleine Restzugkraft (Sollwert ca. 5 N) bleibt. Der Großteil der Zugkraft für den Anhänger entfällt, die Deichsel bleibt gestreckt.
- Kein Tretsensor (PAS), kein Radsensor.
- Läuft der Anhänger auf (Deichsel gestaucht), schaltet ein Bremsschalter an der Deichsel den Motor ab – direkt am Motorcontroller, unabhängig von der Software.

## Sicherheitskonzept

| Fehlerfall | Wirkung | Abgefangen durch |
|---|---|---|
| Wägezelle/HX711 liefert festen Wert ≤ 0 (kein Zug) | Gas 0 | Regelung |
| Wägezelle/HX711 liefert festen hohen Zug (Hänger, Kabelbruch, Vollausschlag) | Anhänger läuft auf | Bremsschalter → Low Brake am Controller |
| Nano hängt | PWM-Ausgang bleibt stehen | Watchdog-Reset → Pin hochohmig → Pull-down → Gas 0; zusätzlich Bremsschalter |
| Nano ohne Versorgung | Pin hochohmig | Pull-down → Gas 0 |
| Bremsschalter defekt / Kabelbruch | Abschaltung beim Auflaufen fehlt | **nicht erkannt** → Funktionstest vor jeder Fahrt ([08-inbetriebnahme.md](08-inbetriebnahme.md)) |

Voraussetzung: Die Regelung arbeitet mit korrektem Vorzeichen (Zug positiv, mehr Zug → mehr Gas). Siehe bekannte Fehler in [07-firmware.md](07-firmware.md).

## Voraussetzungen

- **Mechanik** (wird vorausgesetzt, nicht Teil dieser Anleitung): Umbau des Vorderrads auf Nabenmotor, Einbau der Wägezelle in die Kupplung, Anbau des Bremsschalters am Auflaufweg der Deichsel.
- **Elektrik:** Löten, Umgang mit Multimeter, Crimpen.
- **Software:** PlatformIO (VS Code) oder Arduino IDE.

## Inhalt

1. [Komponenten](01-komponenten.md)
2. [Systemaufbau](02-systemaufbau.md)
3. [Leistungsverdrahtung](03-leistungsverdrahtung.md)
4. [Signalverdrahtung](04-signalverdrahtung.md)
5. [Wägezelle und HX711](05-waegezelle.md)
6. [Motorcontroller](06-controller.md)
7. [Firmware](07-firmware.md)
8. [Inbetriebnahme](08-inbetriebnahme.md)
9. [Fehlersuche](09-fehlersuche.md)

## Nicht Gegenstand dieser Anleitung

- Mechanische Umbauten (siehe oben).
- Rechtliche Einordnung (Zulassung, Versicherung, Leistungs- und Geschwindigkeitsgrenzen). Nachbau und Betrieb auf eigene Verantwortung.

## Lizenz

| Teil | Lizenz | Text |
|---|---|---|
| Firmware (`src/`) | GPL-3.0-or-later | [LICENSES/GPL-3.0-or-later.txt](../LICENSES/GPL-3.0-or-later.txt) |
| Dokumentation (`docs/`, `README.md`) | CC BY-SA 4.0 | [LICENSES/CC-BY-SA-4.0.txt](../LICENSES/CC-BY-SA-4.0.txt) |
| Hardware (Schaltpläne, ggf. Platine) | CERN-OHL-S-2.0 | [LICENSES/CERN-OHL-S-2.0.txt](../LICENSES/CERN-OHL-S-2.0.txt) |

Ausgenommen: Bibliotheken von Drittanbietern (eigene Lizenzen) und das Datenblatt des Motorcontrollers (Rechte bei Pollin Electronic, nicht zur Weitergabe).
