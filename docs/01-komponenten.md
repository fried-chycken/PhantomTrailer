<!--
SPDX-FileCopyrightText: 2026 PhantomTrailer contributors
SPDX-License-Identifier: CC-BY-SA-4.0
-->

# 1. Komponenten

Angaben mit *(Vorschlag)* sind nicht am Versuchsträger erprobt.

## Antrieb und Leistung

| Komponente         | Spezifikation                                       | Menge       | Hinweis                                                                                                      |
| ------------------ | --------------------------------------------------- | ----------- | ------------------------------------------------------------------------------------------------------------ |
| Akku               | E-Bike-Akku 36 V, integrierte Sicherung (typ. 20 A) | 1           | Stecker je nach Akku, ggf. Adapterkabel                                                                      |
| Motorcontroller    | siehe [Anforderungen](#anforderungen-an-den-motorcontroller) | 1 | Referenzgerät (Versuchsträger): Pollin TKJC-9G-36/48V, Best.-Nr. 811702 |
| Nabenmotor         | 36 V, 20"                                           | 1           | Direktläufer oder Getriebemotor mit Freilauf; mit oder ohne Hallsensoren                                     |
| Zündschalter       | Kippschalter oder Schlüsselschalter, ≥ 50 V DC      | 1           | *(Vorschlag)* schaltet nur den Steuereingang „Electric door lock“, geringer Strom                            |
| Verbindungsklemmen | WAGO 221                                            | nach Bedarf | Nennstrom laut Hersteller beachten; gegen Vibration fixieren                                                 |
| Leitung Leistung   | 2,5 mm² Litze, rot/schwarz                          | –           | Akku ↔ Controller                                                                                            |

## Steuerung

| Komponente | Spezifikation | Menge | Hinweis |
|---|---|---|---|
| Mikrocontroller | Arduino Nano kompatibel, ATmega328P, 5 V, 16 MHz | 1 | Optiboot-Bootloader („new bootloader“) empfohlen, siehe [07-firmware.md](07-firmware.md) |
| Wägezellenverstärker | HX711-Modul | 1 | Datenrate auf 80 SPS umstellbar, siehe [05-waegezelle.md](05-waegezelle.md) |
| Wägezelle | DYMH-106, 200 kg, Zug/Druck | 1 | Im Gewindeauge der Kupplung |
| Bremsschalter | Mikroschalter, Schließer | 1 | Betätigt durch Auflaufweg der Deichsel |
| Widerstand | 10 kΩ, 1/4 W | 1 | Gas-Tiefpass |
| Widerstand | 100 kΩ, 1/4 W | 1 | Pull-down am PWM-Pin |
| Kondensator | 1 µF, Keramik oder Folie, ≥ 10 V | 1 | Gas-Tiefpass |
| Leitung Wägezelle | 4-adrig, geschirmt | – | Wägezelle ↔ HX711 |
| Leitung Signal | Litze 0,14–0,25 mm² | – | Gas, Bremse, 5 V |
| Statusanzeige | WS2812-Streifen (NeoPixel), 10 LEDs | 1 | mit 330 Ω und 100–470 µF |
| Not-Aus-Taster | Öffner, ≥ 50 V DC | 1 | in der Zündleitung, siehe [03-leistungsverdrahtung.md](03-leistungsverdrahtung.md) |
| Gehäuse | spritzwassergeschützt | 1 | Für Nano und HX711 |

## Diagnose

| Komponente | Hinweis |
|---|---|
| Laptop mit USB-Kabel (passend zum Nano) | Parameter, Live-Ansicht, Logging über USB; Weboberfläche siehe [07-firmware.md](07-firmware.md#weboberfläche) |
| *optional:* serieller microSD-Logger („OpenLog“, z. B. CJMCU-717) | Aufzeichnung ohne Laptop, z. B. für Dauerversuche; siehe [04-signalverdrahtung.md](04-signalverdrahtung.md#optional-sd-logger) |
| *optional:* microSD-Karte bis 32 GB, FAT32 | für den Logger |
| *optional:* Widerstände 1 kΩ und 2 kΩ | Spannungsteiler am Logger-Eingang |

## Anforderungen an den Motorcontroller

Der Controller ist austauschbar. Geeignet sind gängige BLDC-Controller für E-Bikes, E-Scooter und Elektro-Dreiräder, die folgende Anforderungen erfüllen:

| Anforderung | Wert / Funktion | Zweck |
|---|---|---|
| Betriebsspannung | 36 V (Akku) | |
| Leistung / Strom | passend zum Motor, Strom ≤ Akkusicherung (typ. 20 A) | |
| Gaseingang | analog, ca. 1–4,2 V (Hall-Gasgriff-kompatibel) | Ansteuerung durch Nano über PWM und Tiefpass |
| Low Brake | Motor aus bei Verbindung mit GND | Abschaltung durch Bremsschalter ohne Software |
| Self-Learning | automatische Erkennung der Phasen- und Hall-Belegung | Motoren beliebiger Herkunft ohne Kabelzuordnung |
| Motorbetrieb | mit und ohne Hallsensoren (Dual Mode) | Direktläufer und Getriebemotoren verschiedener Hersteller |
| 5-V-Ausgang | für Gasgriff/Display | Versorgung von Nano und HX711 |
| Zündungseingang (Electric door lock) | Freigabe über Vbat | Hauptschalter mit kleinem Schaltstrom |

Nicht erforderlich: Display, Tretsensor-Eingang (PAS), Rekuperation.

Vor dem Kauf prüfen:

- Spannungsbereich des Gaseingangs (wirksamer Bereich, ggf. Fehlererkennung bei zu hoher Spannung beim Einschalten).
- Polarität des Bremseingangs (Low Brake = gegen GND). Controller mit nur High Brake (gegen Vbat) erfordern eine andere Beschaltung.
- Zugänglichkeit des 5-V-Ausgangs (oft am Gasgriff-Stecker).

### Referenzgerät (Versuchsträger)

| Parameter | Pollin TKJC-9G-36/48V (Best.-Nr. 811702) |
|---|---|
| Betriebsspannung | 36 V / 48 V DC |
| Strom | max. 23 A |
| Leistung | max. 1000 W |
| Unterspannungsabschaltung | 31 V (36 V) / 41 V (48 V) |
| Gaseingang | 1,1–4,2 V |
| Bremse | Low Brake und High Brake |
| Hallsensoren | mit und ohne (Self-Learning) |

Herkunft: generischer chinesischer Controller, Hersteller nicht bekannt. Gleichartige Geräte werden unter wechselnden Händlernamen als „dual mode brushless controller with self-learning“ angeboten.

## Hinweis Controller

Der Controller ist laut Hersteller nur für trockene Räume vorgesehen. Am Anhänger einen geschützten Einbauort oder ein Gehäuse vorsehen.
