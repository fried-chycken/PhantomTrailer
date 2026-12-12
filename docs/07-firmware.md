<!--
SPDX-FileCopyrightText: 2026 PhantomTrailer contributors
SPDX-License-Identifier: CC-BY-SA-4.0
-->

# 7. Firmware

## Stand

- `src/main.cpp`: Firmware für Arduino Nano + HX711 + NeoPixel. **Übersetzt, aber noch nicht auf Hardware getestet.**

## Übersetzen und Aufspielen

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
| Gasausgang | Timer1-PWM ca. 31,4 kHz an D9, 8 Bit; 0–100 % → 1,1–4,2 V; Ruhe 0 V |
| Rampe | Anstieg begrenzt (`slew`), Absenken sofort |
| Gasbegrenzung | `thrmax` (Standard 50 % für erste Tests) |
| Bremsschalter | D4, entprellt (20 ms); aktiv → Gas sofort 0 |
| HX711-Überwachung | kein Messwert > 100 ms → FAULT |
| Watchdog | 250 ms |
| Statusanzeige | 1× WS2812 an D6 |
| Telemetrie | USB-Seriell, 115200 Baud, CSV mit 50 Hz |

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
| blau blinkend | Start / Tara oder Kalibrierung läuft |
| cyan | Betriebsart Messen |
| grün gedimmt | Regelung bereit (IDLE) |
| grün, Helligkeit nach Gas | Regelung aktiv (CONTROL) |
| gelb | Bremse aktiv |
| rot blinkend | FAULT |

## Serielle Befehle

Serieller Monitor mit 115200 Baud, Zeilenende LF oder CR+LF.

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
| `thrmax` | 0,5 | maximales Gas (0–1) |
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

Mitschreiben: z. B. `pio device monitor` mit Ausgabe in Datei, oder ein beliebiges Terminalprogramm mit Log-Funktion.

## Offene Punkte

- Test auf Hardware.
- Reglerparameter im Fahrversuch einstellen.
- LOCKOUT-Zustand (Auflaufen mit hoher Kraft) und dessen Verlassen.
- Anfahrhilfe aus dem Stand: Erkennbarkeit anhand geloggter Anfahrvorgänge prüfen.
- Gasgriff für langsamen Rangierbetrieb.
- Kalibrierung per Taster (D5 vorgesehen), Aufspielen per Browser.
