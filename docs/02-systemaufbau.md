<!--
SPDX-FileCopyrightText: 2026 PhantomTrailer contributors
SPDX-License-Identifier: CC-BY-SA-4.0
-->

# 2. Systemaufbau

## Blockschaltbild

```mermaid
flowchart LR
    AKKU["Akku 36 V<br/>(Sicherung intern)"] -- "V+ / GND" --> CTRL["Motorcontroller<br/>TKJC-9G"]
    ZS["Zündschalter"] -- "Vbat → Electric door lock" --> CTRL
    CTRL -- "Phasen A/B/C" --> MOT["Nabenmotor"]
    MOT -- "Hall (optional)" --> CTRL
    CTRL -- "+5 V / GND" --> NANO["Arduino Nano"]
    WZ["Wägezelle<br/>DYMH-106"] -- "E+/E-/S+/S-" --> HX["HX711"]
    HX -- "DT/SCK" --> NANO
    NANO -- "PWM D9 → RC-Tiefpass<br/>→ Gas (Handle signal)" --> CTRL
    BS["Bremsschalter<br/>Deichsel"] -- "GND bei Auflaufen" --> CTRL
    BS -- "D4" --> NANO
    NANO -. "USB (Diagnose)" .-> LAP["Laptop"]
```

## Signale

| Signal | Von | Nach | Pegel | Funktion |
|---|---|---|---|---|
| Vbat | Akku | Controller | 36 V nominal | Leistung |
| Electric door lock | Zündschalter | Controller | Vbat = Ein | Controller freigeben |
| +5 V | Controller | Nano (5V-Pin), HX711 | 5 V | Versorgung Steuerung |
| Gas | Nano D9 (PWM + Tiefpass) | Controller „Handle signal“ | 0–5 V (Firmware: 1,1–4,5 V; Datenblatt wirksam bis 4,2 V) | Motorleistung |
| DT, SCK | HX711 | Nano A0, A1 | 5 V Logik | Kraftmesswert |
| Bremse | Bremsschalter | Controller „Low brake“ **und** Nano D4 | GND = Bremse aktiv | Abschaltung beim Auflaufen |
| USB | Nano | Laptop | – | Telemetrie, Firmware-Upload |

## Regelprinzip

1. HX711 liefert Rohwerte (80 SPS), Nano rechnet mit Tara und Kalibrierfaktor in Newton um (Zug positiv).
2. Tiefpassfilter auf das Kraftsignal.
3. Regler: Abweichung = gemessene Zugkraft − Sollwert. Mehr Zug → mehr Gas.
4. Ausgang begrenzt (0–100 %) und in der Änderungsrate begrenzt (Rampe).
5. Bremsschalter aktiv → Gas sofort 0 (zusätzlich schaltet der Controller selbst über Low Brake ab).
