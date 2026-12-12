<!--
SPDX-FileCopyrightText: 2026 PhantomTrailer contributors
SPDX-License-Identifier: CC-BY-SA-4.0
-->

# 3. Leistungsverdrahtung

> Arbeiten nur bei abgezogenem Akku. Erst einschalten, wenn alles verdrahtet und geprüft ist.

## Übersicht

```
Akku +  ──────────────────────────────► Controller V+ (rot)
Akku −  ──────────────────────────────► Controller GND (schwarz)
Akku +  ──► Zündschalter ─────────────► Controller „Electric door lock“
Controller A / B / C ─────────────────► Motorphasen (Reihenfolge beliebig)
Controller Hall-Stecker ◄─────────────► Motor-Hallsensoren (falls vorhanden)
```

Pinbelegung der Controller-Stecker: siehe Anschlussbild im Datenblatt (Pollin, Best.-Nr. 811702).

## Akku

- Die Sicherung im Akku (typ. 20 A) schützt die Zuleitung. Eine zusätzliche Sicherung ist nicht vorgesehen.
- Akkustecker: je nach Akku. Adapterkabel mit passendem Gegenstecker anfertigen.
- Polarität vor dem ersten Einschalten mit dem Multimeter prüfen.

## Zündung / Hauptschalter

- Der Controller arbeitet nur, wenn „Electric door lock“ mit Vbat verbunden ist.
- Ein Schalter in dieser Leitung dient als Hauptschalter. Er schaltet nur einen Steuerstrom, nicht den Motorstrom.
- **Not-Aus:** Ein Not-Aus-Taster mit Öffner in derselben Leitung schaltet den Controller hart ab. Ein Kabelbruch wirkt wie ein Druck auf den Not-Aus. Für Tests ohne Bremsschalter dringend empfohlen.
- Hängt der Nano am USB (Laptop), bleibt er nach einem Not-Aus eingeschaltet. Vor dem Wiedereinschalten der Zündung mit `m` auf „Messen“ schalten.
- Ohne Zündung ist auch die 5-V-Versorgung der Steuerung aus (Nano und HX711 hängen am 5-V-Ausgang des Controllers).

## Motor

- Phasen A/B/C: Reihenfolge beliebig, der Controller lernt sie ein (siehe [06-controller.md](06-controller.md)).
- Hallsensoren: Versorgung (rot = H+, schwarz = GND) und SA/SB/SC laut Datenblatt. Motoren ohne Hallsensoren werden ebenfalls unterstützt.
- Die Drehrichtung wird beim Einlernen festgelegt.

## Leitungen und Klemmen

- Querschnitt Akku ↔ Controller und Phasen: 2,5 mm² bei kurzen Leitungen (Controller max. 23 A).
- WAGO 221: Nennstrom und zulässigen Querschnitt laut Hersteller prüfen. Klemmen gegen Vibration fixieren, Leitungen zugentlasten.
- Leistungs- und Phasenleitungen getrennt von der Wägezellenleitung führen, nicht parallel bündeln.

## Einbauort Controller

- Laut Hersteller nur für trockene Umgebung. Geschützter Einbau oder Gehäuse am Anhänger.
- Kühlung: Controller nicht vollständig einkapseln, Wärmeabfuhr über das Gehäuse ermöglichen.
