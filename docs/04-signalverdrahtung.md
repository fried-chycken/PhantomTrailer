<!--
SPDX-FileCopyrightText: 2026 PhantomTrailer contributors
SPDX-License-Identifier: CC-BY-SA-4.0
-->

# 4. Signalverdrahtung

## Pinbelegung Arduino Nano

| Nano-Pin | Funktion | Gegenstelle |
|---|---|---|
| 5V | Versorgung | Controller +5 V |
| GND | Masse | Controller GND (gemeinsame Masse) |
| D9 | Gas-PWM (Timer1) | über RC-Tiefpass an Controller „Handle signal“ |
| D4 | Bremsschalter (INPUT_PULLUP) | Bremsschalter, parallel zu Controller „Low brake“ |
| D6 | Statusanzeige | WS2812-Streifen (10 LEDs), Daten-Eingang |
| D5 | frei (vorgesehen für Taster) | – |
| D13 | eingebaute LED des Nano | Statusanzeige ohne Streifen |
| A0 | HX711 DT | HX711 |
| A1 | HX711 SCK | HX711 |
| D0/D1 | belegt durch USB-Seriell | Diagnose; D1 (TX) zusätzlich an optionalen SD-Logger |

## Versorgung

- Controller +5 V → Nano **5V-Pin** (nicht VIN; VIN erwartet > 7 V).
- HX711 VCC und VDD → 5 V.
- Alle GND verbinden (Controller, Nano, HX711, Bremsschalter).
- Stromaufnahme Nano + HX711 ca. 20–30 mA. Die Belastbarkeit des 5-V-Ausgangs ist im Datenblatt des Controllers nicht angegeben.
- USB am Laptop gleichzeitig mit 5-V-Versorgung vom Controller ist möglich (der Nano hat eine Diode in der USB-Versorgung).

## Gas: PWM mit RC-Tiefpass

```
Nano D9 ──┬──[ R1 10 kΩ ]──┬──────────► Controller „Handle signal“
          │                │
       [ R2 100 kΩ ]    [ C1 1 µF ]
          │                │
GND ──────┴────────────────┴──────────► Controller „Handle GND“
```

- PWM-Frequenz ca. 31 kHz (Timer1). Zeitkonstante R1·C1 = 10 ms, Restwelligkeit < 5 mV.
- R2 zieht den Pin auf 0 V, solange der Nano im Reset oder unversorgt ist (Pins hochohmig). Gas 0 V liegt unter der Ansprechschwelle (1,1 V) → Motor aus.
- Wirksamer Bereich laut Datenblatt: 1,1–4,2 V. Die Firmware bildet 0–100 % Gas auf 1,1–4,5 V ab, damit Vollgas auch bei etwas niedrigerer 5-V-Versorgung oder Spannungsverlust an R1 sicher erreicht wird; Ruhewert ist 0 V. Spannungen über 4,2 V ändern nichts mehr (ein Gasgriff am Versuchsträger liefert ca. 4,3 V; ein Poti, das laut Datenblatt zulässig ist, liefert bis zur vollen Gasgriff-Versorgung).
- Controller-Anschluss „Handle power supply“ (5 V für Gasgriff) bleibt frei.

**Eingangswiderstand des Gaseingangs prüfen:** Der Eingangswiderstand ist im Datenblatt nicht angegeben. R1 bildet mit ihm einen Spannungsteiler. Prüfung: Nano mit 100 % PWM ausgeben lassen (Motor aufgebockt oder Phasen abgeklemmt), Spannung am Gaseingang messen. Liegt sie unter 4,2 V, R1 auf 1 kΩ und C1 auf 10 µF ändern (gleiche Zeitkonstante).

## Bremsschalter

```
                 ┌──────────────► Controller „Low brake“
Knoten K ────────┤
                 └──────────────► Nano D4 (INPUT_PULLUP)
                 │
          [ Bremsschalter, Schließer ]
                 │
GND ─────────────┘
```

- Schalter schließt beim Auflaufen (Deichsel gestaucht) und zieht beide Eingänge auf GND.
- Controller schaltet den Motor ohne Zutun der Software ab. Der Nano setzt zusätzlich das Gas auf 0 und den Regler zurück.
- Beide Eingänge haben Pull-ups auf 5 V (Controller intern, Nano intern). Direkte Parallelschaltung ist möglich, da beide an derselben 5-V-Versorgung und Masse hängen.
- Einschränkung: Ein Kabelbruch zum Schalter wird nicht erkannt. Funktionstest vor jeder Fahrt.

## Statusanzeige (NeoPixel)

```
Nano D6 ──[ 330 Ω ]──► Streifen DIN (erste LED)
5 V ─────────────────► Streifen 5V ──┬──
GND ─────────────────► Streifen GND ─┴── 100–470 µF am Streifenanfang
```

- 10 LEDs; die erste LED (am Dateneingang) zeigt den Zustand, alle zehn zusammen die Unterstützung in 10-%-Stufen.
- Die Firmware begrenzt die Helligkeit; Stromaufnahme höchstens ca. 80 mA (alle LEDs gelb bei Bremse). Die Belastbarkeit des 5-V-Ausgangs am Controller ist nicht angegeben: Spannung am Nano bei leuchtendem Streifen prüfen (≥ 4,7 V).
- Streifen so montieren, dass die erste LED dort sitzt, wo „wenig Unterstützung“ angezeigt werden soll.

Bedeutung der Farben: siehe [07-firmware.md](07-firmware.md#statusanzeige-neopixel).

## HX711

| HX711 | Nano / Wägezelle |
|---|---|
| VCC, VDD | 5 V |
| GND | GND |
| DT | A0 |
| SCK | A1 |
| E+, E−, A+, A− | Wägezelle, siehe [05-waegezelle.md](05-waegezelle.md) |

## Optional: SD-Logger

Ein serieller microSD-Logger (OpenLog oder Nachbau, z. B. CJMCU-717) schreibt die Telemetrie ohne Laptop auf eine SD-Karte. Er liest nur mit; die Firmware braucht dafür keine Änderung.

```
Nano 5V  ─────────────────────► Logger VCC
Nano GND ─────────────────────► Logger GND
Nano TX (D1) ──[ 1 kΩ ]──┬────► Logger RXI
                         │
                      [ 2 kΩ ]
                         │
GND ─────────────────────┘
```

- **Spannungsteiler:** Viele Logger arbeiten intern mit 3,3 V (SD-Karte). Der Teiler setzt den 5-V-Pegel des Nano auf ca. 3,3 V herab. Prüfung: Logger mit 5 V versorgen und die Spannung an TXO gegen GND messen. Liegen dort ca. 5 V an, ist der Teiler entbehrlich; er schadet aber auch nicht.
- TXO, DTR und BLK des Loggers bleiben frei.
- USB und Logger können gleichzeitig angeschlossen sein.
- Einstellungen der SD-Karte: siehe [07-firmware.md](07-firmware.md#sd-logger).

## Leitungsführung

- Wägezellenleitung geschirmt, Schirm einseitig am HX711 auf GND.
- HX711 nah am Nano, kurze DT/SCK-Leitungen.
- Signalleitungen nicht parallel zu Phasen- oder Akkuleitungen führen.
