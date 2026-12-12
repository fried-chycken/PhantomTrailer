<!--
SPDX-FileCopyrightText: 2026 PhantomTrailer contributors
SPDX-License-Identifier: CC-BY-SA-4.0
-->

# 9. Fehlersuche

| Symptom | Mögliche Ursache | Prüfung / Abhilfe |
|---|---|---|
| Controller ohne Funktion | Zündung („Electric door lock“) nicht an Vbat | Spannung am Zündungseingang messen |
| Controller ohne Funktion | Unterspannung (< 31 V) | Akku laden |
| Motor ruckelt, läuft nicht an | Belegung nicht eingelernt | Self-Learning wiederholen |
| Motor dreht falsch herum | Drehrichtung beim Einlernen | Self-Learning-Pins erneut verbinden/trennen |
| Nano ohne Funktion | Keine 5 V vom Controller | Zündung prüfen, Spannung am 5V-Pin messen |
| Nano startet ständig neu | Alter Bootloader + Watchdog | Optiboot aufspielen |
| Kraft bleibt konstant | HX711 nicht verbunden, DT/SCK vertauscht | Verdrahtung A0/A1 prüfen |
| Kraft bei Zug negativ | A+/A− vertauscht | A+/A− tauschen oder Vorzeichen des Kalibrierfaktors ändern |
| Kraft driftet nach dem Einschalten | Deichsel beim Einschalten belastet, Temperatur | Neu einschalten ohne Last |
| Nur ca. 10 Messwerte/s | HX711 auf 10 SPS | RATE auf DVDD ([05-waegezelle.md](05-waegezelle.md)) |
| Starkes Rauschen im Kraftsignal | Einkopplung von Motor-/Akkuleitungen | Schirmung, Leitungsführung, Vergleich Motor aus/an |
| Motor erreicht keine volle Leistung | Gasspannung < 4,2 V (Spannungsteiler mit Eingangswiderstand) | R1/C1 anpassen |
| Motor läuft ohne Zug an | Tara falsch, Vorzeichenfehler im Regler | Log prüfen; Firmware-Vorzeichen ([07-firmware.md](07-firmware.md)) |
| Motor schaltet beim Auflaufen nicht ab | Bremsschalter defekt, Kabelbruch, Schalter nicht an Low brake | Schalter und Verdrahtung prüfen |
| Regelung schwingt | Verstärkung zu hoch, Filter zu langsam | `PID_KP` senken, `FILTER_TAU_MS` prüfen |
