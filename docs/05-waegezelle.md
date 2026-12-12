<!--
SPDX-FileCopyrightText: 2026 PhantomTrailer contributors
SPDX-License-Identifier: CC-BY-SA-4.0
-->

# 5. Wägezelle und HX711

## Einbau (Hinweise)

- DYMH-106, 200 kg, Zug/Druck, direkt im Gewindeauge der Kupplung eingeschraubt.
- Die Zelle soll nur axial belastet werden. Biegung und Querkräfte verfälschen die Messung.
- Leitung mit Zugentlastung an der Deichsel führen; Bewegung der Deichsel beim Kurvenfahren berücksichtigen.

## Anschluss

| Wägezelle | HX711 |
|---|---|
| Speisung + | E+ |
| Speisung − | E− |
| Signal + | A+ |
| Signal − | A− |

Farbcode der Adern laut Datenblatt bzw. Etikett der Wägezelle prüfen; er ist nicht bei allen Herstellern gleich.

**Vorzeichen:** Konvention ist *Zug positiv*. Zeigt die Messung bei Zug negative Werte, A+ und A− tauschen oder das Vorzeichen des Kalibrierfaktors umkehren.

## HX711 auf 80 SPS umstellen

- Der HX711 hat zwei Datenraten: 10 SPS (Pin RATE = GND) und 80 SPS (RATE = DVDD).
- Für die Regelung sind 80 SPS nötig.
- Viele günstige Module haben RATE fest auf GND verdrahtet. Umbau je nach Modul:
  - Modul mit Lötbrücke/Jumper für RATE: Brücke auf 80 SPS umsetzen.
  - Modul ohne Jumper: Pin 15 (RATE) des HX711-Chips vom Pad lösen bzw. Leiterbahn trennen und mit DVDD verbinden.
- Kontrolle: Logging-Firmware zählt Messwerte pro Sekunde (Soll ca. 80).
- Kanal A, Verstärkung 128.

## Kalibrierung

1. Anhänger abkuppeln oder Deichsel so lagern, dass keine Längskraft wirkt. Tara-Wert aufnehmen (Mittelwert über ca. 1 s).
2. Bekannte Zugkraft in Längsrichtung aufbringen, z. B.:
   - Gewicht über eine Umlenkrolle, oder
   - Zug mit Kofferwaage/Federwaage in Deichselrichtung.
3. Mit der Firmware: In Betriebsart Messen zuerst `z` (Tara) ohne Last, dann Last anlegen und `k <Kraft in N>` senden, z. B. `k 98.1` für 10 kg. Der Faktor wird berechnet und im EEPROM gespeichert.
4. Kontrolle: Mit anderen Lasten (z. B. 50 N, 200 N) die angezeigte Kraft prüfen.

Die Genauigkeit ist unkritisch: Ein Fehler von 10 % verschiebt nur die Schwellen um 1–2 N. Wichtig sind Vorzeichen und Größenordnung. Der Kalibrierfaktor ändert sich im Betrieb praktisch nicht und muss nur einmal pro Aufbau bestimmt werden.

## Tara beim Einschalten

Die Firmware ermittelt beim Einschalten die Tara neu. **Beim Einschalten Deichsel nicht belasten** (nicht ziehen, nicht schieben, Fahrrad stillhalten).

## Störungen

Frühere Messfahrten (ESP32 mit NAU7802) zeigten in Fahrt Schwankungen von ±50–100 N; die Ursache ist nicht geklärt (Messrauschen, elektrische Einkopplung oder echte Kraftspitzen). Maßnahmen:

- geschirmte Leitung, Schirm einseitig auf GND,
- getrennte Leitungsführung von Motor- und Akkuleitungen,
- Tiefpass in der Firmware,
- Messfahrten mit Motor aus und Motor an vergleichen.
