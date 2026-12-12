<!--
SPDX-FileCopyrightText: 2026 PhantomTrailer contributors
SPDX-License-Identifier: CC-BY-SA-4.0
-->

# 8. Inbetriebnahme

Reihenfolge einhalten. Jede Stufe erst abschließen, wenn alle Prüfungen bestanden sind.

## Stufe 1: Leistungsteil ohne Nano

Siehe [06-controller.md](06-controller.md): Einlernen, Drehrichtung, Poti-Test, Low-brake-Test.

## Stufe 2: Steuerung am Tisch (ohne Motor)

Akku ab, Nano über USB versorgt, Controller nicht angeschlossen.

| Prüfung | Soll |
|---|---|
| LED nach Einschalten | blau blinkend, dann cyan (Messen; erzwungen, solange nichts im EEPROM gespeichert ist) |
| HX711 liefert Werte | Spalte `sps` ca. 80 |
| Tara nach Einschalten | `F_N` ≈ 0 ohne Last |
| Zug an der Deichsel | Kraft positiv (sonst `n`); danach `w` speichern |
| Druck auf die Deichsel | Kraft negativ |
| optional: Kalibrierung (`z`, dann `k <N>`) | bekannte Last ± wenige Prozent |
| Bremsschalter | Spalte `bremse` = 1, LED gelb |
| HX711-Stecker abziehen | LED rot blinkend, `# FAULT` |

## Stufe 3: Gas-Ausgang

Controller angeschlossen, **Motorphasen abgeklemmt**. Für diese Prüfung `s thrmax 1` setzen (danach wieder 0,5).

| Prüfung | Soll |
|---|---|
| Spannung Gaseingang nach Einschalten | 0 V |
| `r`, dann kräftig an der Deichsel ziehen, bis `gas` = 1 | ≥ 4,2 V; sonst R1/C1 anpassen ([04-signalverdrahtung.md](04-signalverdrahtung.md)) |
| Bremsschalter betätigen | Gasspannung sofort 0 V |
| Nano-Reset-Taste gedrückt halten | Gasspannung fällt auf 0 V |
| USB und 5 V vom Nano trennen | Gasspannung 0 V |

## Stufe 4: Regelung aufgebockt

Rad frei, Phasen angeschlossen.

| Prüfung | Soll |
|---|---|
| Kein Zug an der Deichsel | Motor steht |
| Deichsel von Hand ziehen | Motor läuft an, mehr Zug → mehr Leistung |
| Deichsel drücken | Motor aus |
| Bremsschalter betätigen | Motor sofort aus (auch bei Zug an der Deichsel) |

## Stufe 5: Fahrversuch

- Abgesperrtes Gelände, Schrittgeschwindigkeit, ohne Ladung.
- Laptop auf dem Anhänger, Logging an.
- Erst geradeaus, dann Kurven, Bremsen, Gefälle.
- Bei unerwartetem Verhalten: Not-Aus.

## Vor jeder Fahrt

1. Beim Einschalten Deichsel unbelastet lassen (Tara).
2. Bremsschalter betätigen und prüfen, dass der Motor nicht anläuft bzw. abschaltet.
