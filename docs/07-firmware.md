<!--
SPDX-FileCopyrightText: 2026 PhantomTrailer contributors
SPDX-License-Identifier: CC-BY-SA-4.0
-->

# 7. Firmware

## Stand

- `src/main.cpp`: Firmware für Arduino Nano + HX711 + NeoPixel. **Übersetzt, aber noch nicht auf Hardware getestet.**

## Übersetzen und Aufspielen

**Fertige Firmware:** GitHub übersetzt die Firmware bei jedem Push automatisch (`.github/workflows/firmware.yml`). Zu jeder Version gibt es unter „Releases“ eine Datei `phantomtrailer-<version>.hex`, die sich über die [Weboberfläche](#weboberfläche) aufspielen lässt – ohne PlatformIO. Die Weboberfläche kann die neueste Version auch direkt laden. Zwischenstände ohne Release: Reiter „Actions“ → Lauf auswählen → „Artifacts“.

**Selbst übersetzen:**

- PlatformIO, Umgebung `nano_new` (Nano mit Optiboot) oder `nano_old` (Klone mit altem Bootloader).
- Bibliotheken: `bogde/HX711`, `adafruit/Adafruit NeoPixel` (werden von PlatformIO automatisch geladen).
- **Bootloader:** Ältere Nano-Klone mit altem Bootloader können nach einem Watchdog-Reset in einer Reset-Schleife hängen. Der Motor bleibt dann aus (sicher), die Steuerung arbeitet aber nicht. Optiboot verwenden oder aufspielen.

## Funktion

| Funktion | Umsetzung |
|---|---|
| Regeltakt | 10 ms |
| Kraftmessung | HX711 an A0/A1, Kanal A, Verstärkung 128, Abfrage ohne Warten (80 SPS) |
| Tara | bei jedem Start, Mittelwert über 80 Messwerte (ca. 1 s) |
| Kalibrierfaktor | Standard aus Datenblatt der Wägezelle; genauer mit Befehl `k`; im EEPROM |
| Filter | Tiefpass erster Ordnung, Zeitkonstante `tau` |
| Regler | PI, Abweichung = Zugkraft − Sollwert (mehr Zug → mehr Gas), Anti-Windup |
| Gasausgang | Timer1-PWM ca. 31,4 kHz an D9, 8 Bit; 0–100 % → 1,1–4,5 V; Ruhe 0 V |
| Rampe | Anstieg begrenzt (`slew`), Absenken sofort |
| Gasbegrenzung | `thrmax` (Standard 100 %). Bei spannungsgesteuerten Controllern begrenzt das die Drehzahl, nicht das Moment. |
| Bremsschalter | D4, entprellt (20 ms); aktiv → Gas sofort 0 |
| HX711-Überwachung | kein Messwert > 100 ms → FAULT |
| Watchdog | 250 ms |
| Statusanzeige | WS2812-Streifen mit 10 LEDs an D6 |
| Telemetrie | USB-Seriell, 250000 Baud, CSV mit 50 Hz |

## Betriebsarten und Zustände

```
Einschalten → STARTUP (Tara, LED blau blinkend)
                │ Tara fertig
                ▼
        Betriebsart laut Parameter `start` (Standard: Regelung)
        ohne gespeicherte Parameter im EEPROM (frisch geflasht): immer Messen

  Messen (`m`)       MEASURE: Gas immer 0
  Regelung (`r`)     IDLE ──(Bremse offen UND F > fon für ton)──► CONTROL
                     IDLE ◄──(Bremse aktiv: sofort | Gas 0 für toff)── CONTROL

  aus jedem Zustand: kein HX711-Messwert > 100 ms → FAULT (Gas 0, nur Neustart)
```

| Regel | Wirkung |
|---|---|
| Bremse aktiv | Gas sofort 0; in CONTROL Wechsel nach IDLE, Integrator 0 |
| Wechsel der Betriebsart | Gas sofort 0; Regelung beginnt in IDLE |
| FAULT | Verlassen nur durch Neustart |

Nicht umgesetzt: LOCKOUT, Anfahrhilfe, Geschwindigkeitsbegrenzung, Gasgriff für Rangierbetrieb.

## Statusanzeige (NeoPixel)

| Anzeige | Bedeutung |
|---|---|
| erste LED blau blinkend | Start / Tara oder Kalibrierung läuft |
| erste LED cyan | Betriebsart Messen |
| erste LED grün pulsierend | Regelung bereit (IDLE), keine Unterstützung |
| grüner Balken, 1–10 LEDs | Regelung aktiv (CONTROL): eine LED je angefangene 10 % Gas, mindestens eine |
| 10. LED an | Gas über 90 % (über ca. 4,2 V): Motor am Limit, mehr Unterstützung ist nicht möglich (z. B. Fahrrad schneller als die Höchstdrehzahl des Motors) |
| alle gelb | Bremse aktiv |
| alle rot blinkend | FAULT |

Die eingebaute LED des Nano (D13) zeigt den Zustand zusätzlich, auch ohne Streifen:

| Eingebaute LED | Bedeutung |
|---|---|
| schnell blinkend (4×/s) | FAULT |
| blinkend (2×/s) | Start / Tara oder Kalibrierung läuft |
| langsam blinkend (1×/s) | Betriebsart Messen |
| kurzes Aufblitzen jede Sekunde | Regelung bereit (IDLE) |
| dauerhaft an | Regelung aktiv (CONTROL) |

Während Befehle über die serielle Schnittstelle eintreffen, setzt die Anzeige für ca. 50 ms aus (die LED-Ausgabe sperrt kurz die Interrupts und würde sonst Zeichen verschlucken).

## Serielle Befehle

Serieller Monitor mit 250000 Baud, Zeilenende LF oder CR+LF. Bequemer: die [Weboberfläche](#weboberfläche).

| Befehl | Funktion | Einschränkung |
|---|---|---|
| `m` | Betriebsart Messen | – |
| `r` | Betriebsart Regelung | – |
| `z` | Tara neu aufnehmen | nur in Messen |
| `k <N>` | Kalibrieren: aktuell anliegende Zugkraft in N; Faktor wird im EEPROM gespeichert | nur in Messen |
| `n` | Vorzeichen der Kraftmessung umkehren (mit `w` speichern) | nur in Messen |
| `p` | Parameter anzeigen | – |
| `s <name> <wert>` | Parameter setzen (nur RAM) | – |
| `w` | Parameter im EEPROM speichern | nur in Messen |
| `d` | Standardwerte laden (Kalibrierfaktor bleibt) | – |
| `h` | Hilfe | – |

## Parameter

| Name | Standard | Bedeutung |
|---|---|---|
| `scale` | 8,3 · 10⁻⁴ (aus Datenblatt DYMH-106) | Kalibrierfaktor N pro Zählschritt; über `k` oder `n` |
| `target` | 5 N | Sollwert Restzugkraft |
| `kp` | 0,01 /N | 10 N über Soll → 10 % Gas |
| `ki` | 0,005 /(N·s) | Integralanteil |
| `tau` | 100 ms | Zeitkonstante Kraft-Tiefpass |
| `fon` | 15 N | Einschaltschwelle IDLE → CONTROL |
| `ton` | 200 ms | Mindestdauer über `fon` |
| `toff` | 1000 ms | Gas 0 für diese Dauer → IDLE |
| `thrmax` | 1,0 | maximales Gas (0–1); wirkt als Drehzahlgrenze |
| `slew` | 0,5 /s | maximaler Gasanstieg (0 → 100 % in 2 s) |
| `start` | 1 | Betriebsart nach dem Start: 0 = Messen, 1 = Regelung |

Nach dem Start ist die Regelung aktiv; ein Laptop ist für den Fahrbetrieb nicht nötig. Ausnahme: Solange keine Parameter im EEPROM stehen (frisch geflashter Nano), startet die Firmware immer in Messen, weil das Vorzeichen der Kraftmessung noch nicht bestätigt ist. Erstinbetriebnahme: an der Deichsel ziehen, `F_N` muss positiv sein (sonst `n`), dann `w`. Eine Kalibrierung mit `k` ist optional. Für Arbeiten am Tisch dauerhaft Messen: `m`, `s start 0`, `w`.

Hinweis: Beim Öffnen der seriellen Verbindung startet der Nano neu (Reset über DTR). Dabei wird die Tara neu aufgenommen; Deichsel beim Verbinden nicht belasten.

## Telemetrie

CSV-Zeilen mit 50 Hz; Meldungen beginnen mit `#`.

| Spalte | Inhalt |
|---|---|
| `t_ms` | Zeit seit Start |
| `raw` | HX711-Rohwert |
| `F_N` | Kraft (Zug positiv) |
| `F_filt_N` | gefilterte Kraft |
| `gas` | ausgegebenes Gas (0–1) |
| `bremse` | 1 = aktiv |
| `zustand` | 0 STARTUP, 1 MEASURE, 2 IDLE, 3 CONTROL, 9 FAULT |
| `sps` | HX711-Messwerte pro Sekunde (Soll ca. 80) |

Weitere Meldungen: `#V` Firmware-Version, `#P` alle Parameter in einer Zeile (nach Start, `p`, `s`, `n`, `k`, `d`).

Mitschreiben: über die Weboberfläche, mit dem optionalen SD-Logger, oder mit einem Terminalprogramm mit Log-Funktion.

## SD-Logger

Optional, Verdrahtung siehe [04-signalverdrahtung.md](04-signalverdrahtung.md#optional-sd-logger).

- Karte FAT32 formatieren, in den Logger stecken, einmal einschalten. Der Logger legt `config.txt` an.
- Erste Zahl in `config.txt` auf `250000` ändern, z. B. `250000,26,3,0,1,1,0` (Baudrate, Escape-Zeichen, Anzahl, Modus „neue Datei je Einschalten“, …).
- Je Einschalten entsteht eine neue Datei `LOGnnnnn.TXT`. Die Zeitspalte zählt ab dem Einschalten; Datum und Strecke getrennt notieren.
- Datenmenge ca. 9 MB pro Fahrstunde.
- Auswerten: Datei in der Weboberfläche unter „Logdatei“ öffnen.
- Warum 250000 Baud: Die Rate ist mit 16 MHz (Nano) und 8 MHz (manche Logger) exakt erzeugbar. Bei 115200 Baud weichen beide Seiten unterschiedlich ab; mit einem 8-MHz-Logger ist die Aufzeichnung dann fehlerhaft.

## Weboberfläche

`docs/app/index.html`, im Browser über GitHub Pages: `https://<benutzer>.github.io/PhantomTrailer/app/`

- Browser: Chrome oder Edge (Web Serial). Firefox ab Version 151.
- Offline: Die Seite ist eine einzelne Datei ohne externe Abhängigkeiten. `index.html` herunterladen bzw. aus dem Repo nehmen und lokal im Browser öffnen; Internet ist dafür nicht nötig.
- Funktionen: Verbinden, Live-Diagramm, Betriebsart, Tara, Vorzeichen, Kalibrieren, Parameter lesen/setzen/speichern, Konsole, Aufzeichnung als CSV, Logdatei (USB-Aufzeichnung oder SD-Karte) öffnen und anzeigen.
- Firmware aufspielen (Reiter „Firmware“): „Neueste Version von GitHub laden“ (Internet nötig) oder eigene `.hex`-Datei wählen (PlatformIO: `.pio/build/nano_new/firmware.hex`), Bootloader „automatisch“, „neu“ (Optiboot, 115200 Baud) oder „alt“ (57600 Baud). Die Seite setzt den Nano über DTR zurück, schreibt und prüft die Firmware. Zündung vorher aus. Parameter im EEPROM bleiben erhalten. Reagiert der Bootloader nicht: während „Aufspielen“ kurz die Reset-Taste des Nano drücken.
- Beim Verbinden startet der Nano neu: Deichsel unbelastet lassen.
- Einrichtung GitHub Pages (einmalig): Settings → Pages → Source „GitHub Actions“. Der Workflow `.github/workflows/firmware.yml` baut die Seite aus `docs/` und legt die Firmware des neuesten Releases unter `app/firmware/latest.hex` ab (Release-Dateien selbst kann ein Browser wegen fehlender CORS-Freigabe nicht direkt laden).

## Offene Punkte

- Test auf Hardware.
- Reglerparameter im Fahrversuch einstellen.
- LOCKOUT-Zustand (Auflaufen mit hoher Kraft) und dessen Verlassen.
- Anfahrhilfe aus dem Stand: Erkennbarkeit anhand geloggter Anfahrvorgänge prüfen.
- Gasgriff für langsamen Rangierbetrieb.
- Kalibrierung per Taster (D5 vorgesehen).
