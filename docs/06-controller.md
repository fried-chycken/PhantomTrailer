<!--
SPDX-FileCopyrightText: 2026 PhantomTrailer contributors
SPDX-License-Identifier: CC-BY-SA-4.0
-->

# 6. Motorcontroller

Beschrieben am Beispiel des Pollin TKJC-9G-36/48V (Best.-Nr. 811702); Datenblatt und Anschlussbild bei Pollin. Andere Controller: siehe [Anforderungen an den Motorcontroller](01-komponenten.md#anforderungen-an-den-motorcontroller). Anschlussbezeichnungen und Einlernvorgang sind bei gleichartigen Geräten meist identisch; im Zweifel gilt deren Anleitung.

## Technische Eckdaten (laut Datenblatt)

| Parameter | Wert |
|---|---|
| Betriebsspannung | 36 V / 48 V DC |
| Strom | max. 23 A |
| Unterspannungsabschaltung | 31 V (36-V-Betrieb) |
| Gaseingang | 1,1–4,2 V |
| Low brake | Motor aus bei Verbindung mit GND |
| +5 V-Ausgang | Versorgung für Zusatzgeräte |

## Erstinbetriebnahme mit Potentiometer

Den Controller zuerst **ohne Nano** in Betrieb nehmen. Ein Potentiometer (z. B. 10 kΩ) ersetzt das Gas.

1. Anhänger aufbocken, Vorderrad frei drehbar.
2. Poti: Enden an „Handle power supply“ und „Handle GND“, Schleifer an „Handle signal“. Poti auf Minimum.
3. Akku anschließen, Zündung einschalten.
4. **Einlernen (Self-Learning):** Die beiden Self-Learning-Pins kurz verbinden. Der Motor läuft an, der Controller erkennt die Belegung von Phasen und Hallsensoren. Verbindung trennen, der Motor stoppt.
5. Drehrichtung prüfen. Falsch: Self-Learning-Pins erneut verbinden und trennen; die Drehrichtung wechselt.
6. Gas mit dem Poti langsam erhöhen. Motor soll gleichmäßig anlaufen.
7. Low brake testen: Bremsschalter betätigen, Motor muss sofort abschalten.
8. Poti entfernen.

> Beim Einlernen dreht der Motor ohne Gas. Rad muss frei sein.

## Nicht verwendete Anschlüsse

| Anschluss | Verwendung |
|---|---|
| Handle power supply | frei (nach Poti-Test) |
| High brake | frei |
| Reverse | **nicht anschließen** (Rückwärtslauf) |
| Cruise | frei |
| Low speed / High speed | frei (optional zur Begrenzung der Drehzahl) |
| Alarm | frei |
| Wheel signal / Phase meter | frei; Pegel bis Vbat, nicht direkt an den Nano |
