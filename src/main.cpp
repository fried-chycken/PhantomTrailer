// SPDX-FileCopyrightText: 2026 PhantomTrailer contributors
// SPDX-License-Identifier: GPL-3.0-or-later
//
// PhantomTrailer - Zugkraftregelung fuer einen Fahrradanhaenger mit Nabenmotor
//
// Hardware: Arduino Nano (ATmega328P, 5 V, 16 MHz), HX711 + Waegezelle,
//           BLDC-Controller mit analogem Gaseingang (ca. 1,1-4,2 V),
//           Bremsschalter (Schliesser gegen GND), 1x WS2812 (NeoPixel).
//
// Status: UNGETESTET. Siehe docs/07-firmware.md.
//
// Vorzeichenkonvention: Zugkraft (Fahrrad zieht den Anhaenger) ist positiv.

#include <Arduino.h>
#include <EEPROM.h>
#include <avr/wdt.h>
#include <HX711.h>
#include <Adafruit_NeoPixel.h>

// ============================================================================
// Pins
// ============================================================================
static const uint8_t PIN_HX_DT    = A0;  // HX711 DOUT
static const uint8_t PIN_HX_SCK   = A1;  // HX711 PD_SCK
static const uint8_t PIN_THROTTLE = 9;   // OC1A, PWM -> RC-Tiefpass -> Gaseingang
static const uint8_t PIN_BRAKE    = 4;   // Bremsschalter, LOW = Bremse aktiv
static const uint8_t PIN_LED      = 6;   // WS2812 Daten
static const uint8_t PIN_LED_BOARD = LED_BUILTIN;  // D13, eingebaute LED des Nano

// ============================================================================
// Feste Konstanten
// ============================================================================
static const char     FW_VERSION[]        = "0.3.2";
static const uint32_t SERIAL_BAUD         = 250000; // exakt bei 8 und 16 MHz (Logger, Nano)

static const uint16_t CONTROL_PERIOD_MS   = 10;    // Regeltakt
static const uint16_t TELEMETRY_PERIOD_MS = 20;    // 50 Hz
static const uint16_t LED_PERIOD_MS       = 40;    // 25 Hz
static const uint8_t  LED_COUNT           = 10;    // NeoPixel-Streifen, 10 Stufen a 10 % Gas
static const uint8_t  LED_LEVEL           = 60;    // Helligkeit 0..255 (Stromaufnahme aus dem 5-V-Ausgang begrenzen)
static const uint16_t LED_RX_HOLDOFF_MS   = 50;    // nach Empfang seriell keine LED-Ausgabe (show() sperrt Interrupts)
static const uint16_t HX_TIMEOUT_MS       = 100;   // kein Messwert -> FAULT
static const uint16_t HX_STARTUP_TIMEOUT_MS = 1000;
static const uint8_t  AVG_SAMPLES         = 80;    // Tara/Kalibrierung: ca. 1 s bei 80 SPS
static const uint8_t  BRAKE_DEBOUNCE_MS   = 20;
static const float    SUPPLY_V            = 5.0f;  // Versorgung Nano (5 V vom Controller)
static const float    THROTTLE_V_MIN      = 1.1f;  // Beginn wirksamer Gasbereich
static const float    THROTTLE_V_MAX      = 4.5f;  // Datenblatt: 4,2 V; etwas darueber, damit Vollgas sicher erreicht wird

// Waegezelle laut Pruefschein (DYMH-106): Kennwert und Nennlast.
// Daraus wird der Standard-Kalibrierfaktor berechnet (HX711 ratiometrisch,
// Kanal A, Verstaerkung 128). Genauigkeit ca. +-15 %, fuer die Regelung ausreichend.
static const float    LC_SENS_MV_PER_V    = 1.1f;
static const float    LC_CAPACITY_KG      = 200.0f;

// ============================================================================
// Parameter (EEPROM)
// ============================================================================
static const uint16_t PARAM_MAGIC   = 0x5054;  // "PT"
static const uint8_t  PARAM_VERSION = 1;

enum StartMode : uint8_t { START_MEASURE = 0, START_CONTROL = 1 };

struct Params {
  uint16_t magic;
  uint8_t  version;
  float    scale;      // N pro Rohwert-Zaehlschritt (Vorzeichen: Zug positiv)
  float    target;     // Sollwert Restzugkraft [N]
  float    kp;         // Gas-Anteil (0..1) pro N Abweichung
  float    ki;         // Gas-Anteil (0..1) pro N*s
  float    tau;        // Zeitkonstante Kraft-Tiefpass [ms]
  float    fon;        // Einschaltschwelle IDLE -> CONTROL [N]
  uint16_t ton;        // Mindestdauer ueber fon [ms]
  uint16_t toff;       // Gas 0 fuer diese Dauer -> IDLE [ms]
  float    thrmax;     // max. Gas (0..1)
  float    slew;       // max. Gasanstieg pro Sekunde (0..1/s); Absenken unbegrenzt
  uint8_t  start;      // StartMode
  uint8_t  checksum;
};

static Params P;

static void setDefaults(Params &p) {
  p.magic   = PARAM_MAGIC;
  p.version = PARAM_VERSION;
  // N pro Zaehlschritt = Nennlast [N] / (Kennwert * 128 * 2^24); Zug positiv bei weiss an A+
  p.scale   = (LC_CAPACITY_KG * 9.80665f) / (LC_SENS_MV_PER_V * 1.0e-3f * 128.0f * 16777216.0f);
  p.target  = 5.0f;
  p.kp      = 0.01f;     // 10 N ueber Soll -> 10 % Gas
  p.ki      = 0.005f;
  p.tau     = 100.0f;
  p.fon     = 15.0f;
  p.ton     = 200;
  p.toff    = 1000;
  p.thrmax  = 1.0f;      // Achtung: begrenzt bei spannungsgesteuerten Controllern die Drehzahl, nicht das Moment
  p.slew    = 0.5f;      // 0 -> 100 % in 2 s
  p.start   = START_CONTROL;  // ohne gueltige Kalibrierung wird trotzdem Messen erzwungen
  p.checksum = 0;
}

static uint8_t paramChecksum(const Params &p) {
  const uint8_t *b = (const uint8_t *)&p;
  uint8_t sum = 0xA5;
  for (size_t i = 0; i < sizeof(Params) - 1; i++) sum = (uint8_t)((sum << 1) | (sum >> 7)) ^ b[i];
  return sum;
}

static bool loadParams() {
  EEPROM.get(0, P);
  if (P.magic != PARAM_MAGIC || P.version != PARAM_VERSION || P.checksum != paramChecksum(P)) {
    setDefaults(P);
    return false;
  }
  return true;
}

static void saveParams() {
  P.checksum = paramChecksum(P);
  EEPROM.put(0, P);
}

// ============================================================================
// Zustaende
// ============================================================================
enum class Mode : uint8_t { MEASURE = 0, CONTROL = 1 };
enum class State : uint8_t { STARTUP = 0, MEASURE = 1, IDLE = 2, CONTROL = 3, FAULT = 9 };

static Mode  g_mode  = Mode::MEASURE;
static State g_state = State::STARTUP;

// Mittelwertbildung fuer Tara / Kalibrierung
enum class AvgJob : uint8_t { NONE, TARE, CALIB };
static AvgJob  g_avgJob = AvgJob::NONE;
static int32_t g_avgSum = 0;   // 80 x 24 Bit passt in 32 Bit
static uint8_t g_avgCount = 0;
static float   g_calibN = 0.0f;

// ============================================================================
// Signale
// ============================================================================
static HX711 g_hx;
static Adafruit_NeoPixel g_led(LED_COUNT, PIN_LED, NEO_GRB + NEO_KHZ800);

static int32_t  g_raw = 0;
static int32_t  g_tare = 0;
static bool     g_tareValid = false;
static float    g_force = 0.0f;
static float    g_forceFilt = 0.0f;
static uint32_t g_lastSampleMs = 0;
static uint16_t g_sampleCount = 0;
static uint16_t g_sps = 0;

static bool     g_brake = false;          // entprellt, true = Bremse aktiv
static bool     g_brakeRaw = false;
static uint32_t g_brakeChangeMs = 0;

static float    g_throttle = 0.0f;        // ausgegebenes Gas 0..1 (nach Rampe)
static float    g_integral = 0.0f;
static uint32_t g_aboveOnSinceMs = 0;
static uint32_t g_zeroThrottleSinceMs = 0;

static const char *g_faultReason = "";
static uint32_t g_lastRxMs = 0;   // letzter Empfang auf der seriellen Schnittstelle

static void printParams();

// ============================================================================
// Gasausgang: Timer1, phasenkorrekte 8-Bit-PWM, ca. 31,4 kHz an D9 (OC1A)
// ============================================================================
static void throttleInit() {
  digitalWrite(PIN_THROTTLE, LOW);
  TCCR1A = _BV(COM1A1) | _BV(WGM10);  // nicht invertierend, PWM phasenkorrekt 8 Bit
  TCCR1B = _BV(CS10);                 // kein Vorteiler: 16 MHz / 510 = 31,4 kHz
  OCR1A = 0;
  pinMode(PIN_THROTTLE, OUTPUT);
}

static void throttleWrite(float t) {
  uint8_t duty = 0;
  if (t > 0.0f) {
    if (t > 1.0f) t = 1.0f;
    float v = THROTTLE_V_MIN + (THROTTLE_V_MAX - THROTTLE_V_MIN) * t;
    float d = v / SUPPLY_V * 255.0f + 0.5f;
    duty = (d > 255.0f) ? 255 : (uint8_t)d;
  }
  OCR1A = duty;
}

// ============================================================================
// Hilfsfunktionen
// ============================================================================
static void resetController() {
  g_integral = 0.0f;
  g_aboveOnSinceMs = 0;
  g_zeroThrottleSinceMs = 0;
}

static void enterFault(const char *reason) {
  g_state = State::FAULT;
  g_throttle = 0.0f;
  throttleWrite(0.0f);
  resetController();
  g_faultReason = reason;
  Serial.print(F("# FAULT: "));
  Serial.println(reason);
}

static void enterModeState() {
  resetController();
  g_state = (g_mode == Mode::CONTROL) ? State::IDLE : State::MEASURE;
}

static void startAverage(AvgJob job, float calibN) {
  g_avgJob = job;
  g_avgSum = 0;
  g_avgCount = 0;
  g_calibN = calibN;
}

static void finishAverage() {
  int32_t avg = g_avgSum / (int32_t)g_avgCount;
  if (g_avgJob == AvgJob::TARE) {
    g_tare = avg;
    g_tareValid = true;
    g_forceFilt = 0.0f;
    Serial.print(F("# Tara: "));
    Serial.println(g_tare);
  } else if (g_avgJob == AvgJob::CALIB) {
    int32_t net = avg - g_tare;
    if (net == 0) {
      Serial.println(F("# Kalibrierung fehlgeschlagen: kein Ausschlag"));
    } else {
      P.scale = g_calibN / (float)net;
      saveParams();
      Serial.println(F("# Kalibrierfaktor gespeichert"));
      printParams();
    }
  }
  g_avgJob = AvgJob::NONE;
}

// ============================================================================
// Kraftmessung
// ============================================================================
static void pollScale(uint32_t nowMs) {
  if (!g_hx.is_ready()) return;

  g_raw = g_hx.read();
  uint32_t dtMs = nowMs - g_lastSampleMs;
  g_lastSampleMs = nowMs;
  g_sampleCount++;

  if (g_avgJob != AvgJob::NONE) {
    g_avgSum += g_raw;
    if (++g_avgCount >= AVG_SAMPLES) finishAverage();
  }

  if (!g_tareValid) return;

  g_force = (float)(g_raw - g_tare) * P.scale;
  float dt = (dtMs > 200 ? 200 : dtMs) / 1000.0f;
  float alpha = dt / (P.tau / 1000.0f + dt);
  g_forceFilt += alpha * (g_force - g_forceFilt);
}

static void pollBrake(uint32_t nowMs) {
  bool raw = (digitalRead(PIN_BRAKE) == LOW);
  if (raw != g_brakeRaw) {
    g_brakeRaw = raw;
    g_brakeChangeMs = nowMs;
  }
  if (raw != g_brake && (nowMs - g_brakeChangeMs) >= BRAKE_DEBOUNCE_MS) {
    g_brake = raw;
  }
}

// ============================================================================
// Regelung (alle CONTROL_PERIOD_MS)
// ============================================================================
static void controlStep(uint32_t nowMs) {
  const float dt = CONTROL_PERIOD_MS / 1000.0f;
  float target = 0.0f;  // gewuenschtes Gas vor Rampe

  // HX711-Ueberwachung (nach dem Start)
  if (g_state != State::STARTUP && g_state != State::FAULT &&
      (nowMs - g_lastSampleMs) > HX_TIMEOUT_MS) {
    enterFault("HX711 liefert keine Messwerte (Verbindung? RATE auf 80 SPS?)");
  }

  switch (g_state) {
    case State::STARTUP:
      if (!g_tareValid && (nowMs - g_lastSampleMs) > HX_STARTUP_TIMEOUT_MS) {
        enterFault("HX711 beim Start nicht bereit");
        break;
      }
      if (g_tareValid) {
        Serial.println(F("# Start abgeschlossen"));
        enterModeState();
      }
      break;

    case State::MEASURE:
      break;

    case State::IDLE:
      if (!g_brake && g_forceFilt > P.fon) {
        if (g_aboveOnSinceMs == 0) g_aboveOnSinceMs = nowMs;
        if ((nowMs - g_aboveOnSinceMs) >= P.ton) {
          resetController();
          g_state = State::CONTROL;
        }
      } else {
        g_aboveOnSinceMs = 0;
      }
      break;

    case State::CONTROL: {
      if (g_brake) {
        g_throttle = 0.0f;
        enterModeState();
        break;
      }
      float error = g_forceFilt - P.target;  // mehr Zug -> mehr Gas
      float u = P.kp * error + P.ki * g_integral;
      float uSat = u;
      if (uSat < 0.0f) uSat = 0.0f;
      if (uSat > P.thrmax) uSat = P.thrmax;
      bool atLow = (u <= 0.0f);
      bool atHigh = (u >= P.thrmax);
      if ((!atLow && !atHigh) || (atLow && error > 0.0f) || (atHigh && error < 0.0f)) {
        g_integral += error * dt;
      }
      target = uSat;

      // Laenger kein Gas gewuenscht -> zurueck nach IDLE
      if (uSat <= 0.0f) {
        if (g_zeroThrottleSinceMs == 0) g_zeroThrottleSinceMs = nowMs;
        if ((nowMs - g_zeroThrottleSinceMs) >= P.toff) {
          enterModeState();
          target = 0.0f;
        }
      } else {
        g_zeroThrottleSinceMs = 0;
      }
      break;
    }

    case State::FAULT:
      break;
  }

  // Rampe: Anstieg begrenzt, Absenken sofort
  if (g_state != State::CONTROL || g_brake) target = 0.0f;
  float maxUp = P.slew * dt;
  if (target > g_throttle + maxUp) g_throttle += maxUp;
  else g_throttle = target;
  throttleWrite(g_throttle);
}

// ============================================================================
// Statusanzeige
// ============================================================================
// Streifen mit LED_COUNT LEDs, LED 0 = erste LED am Dateneingang.
//   Start / Tara / Kalibrierung : LED 0 blau blinkend
//   Messen                      : LED 0 cyan
//   Bereit (IDLE)               : LED 0 gruen pulsierend
//   Regelung (CONTROL)          : Balken, 1 LED je angefangene 10 % Gas (mind. 1)
//   Bremse                      : alle gelb
//   Fehler (FAULT)              : alle rot blinkend
static void updateLed(uint32_t nowMs) {
  // show() sperrt die Interrupts fuer ca. 0,3 ms. Waehrend Befehle eintreffen,
  // wuerden dabei Zeichen verloren gehen -> Ausgabe kurz aussetzen.
  if ((nowMs - g_lastRxMs) < LED_RX_HOLDOFF_MS) return;

  const uint8_t L = LED_LEVEL;
  bool blink = ((nowMs / 250) % 2) == 0;
  g_led.clear();

  if (g_state == State::FAULT) {
    if (blink) g_led.fill(g_led.Color(L, 0, 0));
  } else if (g_state == State::STARTUP || g_avgJob != AvgJob::NONE) {
    if (blink) g_led.setPixelColor(0, g_led.Color(0, 0, L));
  } else if (g_brake) {
    g_led.fill(g_led.Color(L, (uint8_t)(L * 3 / 4), 0));
  } else if (g_state == State::MEASURE) {
    g_led.setPixelColor(0, g_led.Color(0, L, L));
  } else if (g_state == State::IDLE) {
    // Pulsieren mit 2 s Periode, Dreieck zwischen 5 % und 100 % von L
    uint16_t ph = nowMs % 2000;
    uint16_t tri = (ph < 1000) ? ph : (2000 - ph);          // 0..1000
    uint8_t g = (uint8_t)(L / 20 + (uint32_t)(L - L / 20) * tri / 1000);
    g_led.setPixelColor(0, g_led.Color(0, g, 0));
  } else if (g_state == State::CONTROL) {
    uint8_t n = (uint8_t)ceilf(g_throttle * LED_COUNT - 0.001f);
    if (n < 1) n = 1;
    if (n > LED_COUNT) n = LED_COUNT;
    g_led.fill(g_led.Color(0, L, 0), 0, n);
  }
  g_led.show();
}

// Eingebaute LED (D13), damit der Zustand auch ohne Streifen erkennbar ist:
//   Fehler          : schnell blinkend (4 Hz)
//   Start / Tara    : blinkend (2 Hz)
//   Messen          : langsam blinkend (1 Hz)
//   Bereit (IDLE)   : kurzes Aufblitzen jede Sekunde
//   Regelung aktiv  : dauerhaft an
static void updateBoardLed(uint32_t nowMs) {
  bool on;
  if (g_state == State::FAULT)                                       on = (nowMs / 125) % 2;
  else if (g_state == State::STARTUP || g_avgJob != AvgJob::NONE)    on = (nowMs / 250) % 2;
  else if (g_state == State::MEASURE)                                on = (nowMs / 500) % 2;
  else if (g_state == State::IDLE)                                   on = (nowMs % 1000) < 80;
  else                                                               on = true;  // CONTROL
  digitalWrite(PIN_LED_BOARD, on ? HIGH : LOW);
}

// ============================================================================
// Telemetrie (CSV)
// ============================================================================
static void printHeader() {
  Serial.println(F("t_ms,raw,F_N,F_filt_N,gas,bremse,zustand,sps"));
}

static void printTelemetry(uint32_t nowMs) {
  Serial.print(nowMs);           Serial.print(',');
  Serial.print(g_raw);           Serial.print(',');
  Serial.print(g_force, 2);      Serial.print(',');
  Serial.print(g_forceFilt, 2);  Serial.print(',');
  Serial.print(g_throttle, 3);   Serial.print(',');
  Serial.print(g_brake ? 1 : 0); Serial.print(',');
  Serial.print((uint8_t)g_state); Serial.print(',');
  Serial.println(g_sps);
}

// ============================================================================
// Serielle Befehle
// ============================================================================
// Parameter in einer Zeile, maschinenlesbar (Weboberflaeche):
// #P scale=... target=... kp=... ki=... tau=... fon=... ton=... toff=... thrmax=... slew=... start=...
static void printParams() {
  Serial.print(F("#P scale="));  Serial.print(P.scale * 1.0e6f, 4);  Serial.print(F("e-6"));
  Serial.print(F(" target="));   Serial.print(P.target, 2);
  Serial.print(F(" kp="));       Serial.print(P.kp, 5);
  Serial.print(F(" ki="));       Serial.print(P.ki, 5);
  Serial.print(F(" tau="));      Serial.print(P.tau, 1);
  Serial.print(F(" fon="));      Serial.print(P.fon, 2);
  Serial.print(F(" ton="));      Serial.print(P.ton);
  Serial.print(F(" toff="));     Serial.print(P.toff);
  Serial.print(F(" thrmax="));   Serial.print(P.thrmax, 3);
  Serial.print(F(" slew="));     Serial.print(P.slew, 3);
  Serial.print(F(" start="));    Serial.println(P.start);
}

static void printHelp() {
  Serial.println(F("# Befehle:"));
  Serial.println(F("#  m          Betriebsart Messen (Gas 0)"));
  Serial.println(F("#  r          Betriebsart Regelung"));
  Serial.println(F("#  z          Tara neu (nur Messen)"));
  Serial.println(F("#  k <N>      Kalibrieren mit anliegender Zugkraft N (nur Messen)"));
  Serial.println(F("#  n          Vorzeichen der Kraftmessung umkehren (nur Messen)"));
  Serial.println(F("#  p          Parameter anzeigen (Zeile #P)"));
  Serial.println(F("#  s <n> <v>  Parameter setzen (RAM): target kp ki tau fon ton toff thrmax slew start"));
  Serial.println(F("#  w          Parameter im EEPROM speichern"));
  Serial.println(F("#  d          Standardwerte laden (RAM)"));
  Serial.println(F("#  h          Hilfe"));
}

static bool setParam(const char *name, float v) {
  if      (!strcmp(name, "target")) P.target = v;
  else if (!strcmp(name, "kp"))     P.kp = v;
  else if (!strcmp(name, "ki"))     P.ki = v;
  else if (!strcmp(name, "tau"))    P.tau = (v < 1.0f) ? 1.0f : v;
  else if (!strcmp(name, "fon"))    P.fon = v;
  else if (!strcmp(name, "ton"))    P.ton = (uint16_t)v;
  else if (!strcmp(name, "toff"))   P.toff = (uint16_t)v;
  else if (!strcmp(name, "thrmax")) P.thrmax = constrain(v, 0.0f, 1.0f);
  else if (!strcmp(name, "slew"))   P.slew = (v < 0.01f) ? 0.01f : v;
  else if (!strcmp(name, "start"))  P.start = (v >= 0.5f) ? START_CONTROL : START_MEASURE;
  else return false;
  return true;
}

static void setMode(Mode m) {
  g_mode = m;
  g_throttle = 0.0f;
  throttleWrite(0.0f);
  if (g_state != State::STARTUP && g_state != State::FAULT) enterModeState();
  Serial.println(m == Mode::CONTROL ? F("# Betriebsart: Regelung") : F("# Betriebsart: Messen"));
}

static void handleCommand(char *line) {
  char *cmd = strtok(line, " ");
  if (!cmd) return;
  char *a1 = strtok(NULL, " ");
  char *a2 = strtok(NULL, " ");
  bool measuring = (g_state == State::MEASURE);

  switch (cmd[0]) {
    case 'm': setMode(Mode::MEASURE); break;
    case 'r': setMode(Mode::CONTROL); break;
    case 'z':
      if (!measuring) { Serial.println(F("# nur in Betriebsart Messen")); break; }
      Serial.println(F("# Tara laeuft, Deichsel nicht belasten ..."));
      startAverage(AvgJob::TARE, 0.0f);
      break;
    case 'k':
      if (!measuring) { Serial.println(F("# nur in Betriebsart Messen")); break; }
      if (!a1 || atof(a1) == 0.0f) { Serial.println(F("# Aufruf: k <Zugkraft in N>")); break; }
      Serial.println(F("# Kalibrierung laeuft, Last ruhig halten ..."));
      startAverage(AvgJob::CALIB, (float)atof(a1));
      break;
    case 'n':
      if (!measuring) { Serial.println(F("# nur in Betriebsart Messen")); break; }
      P.scale = -P.scale;
      g_forceFilt = -g_forceFilt;
      Serial.println(F("# Vorzeichen umgekehrt (mit w speichern)"));
      printParams();
      break;
    case 'p': printParams(); break;
    case 's':
      if (!a1 || !a2 || !setParam(a1, (float)atof(a2))) Serial.println(F("# unbekannter Parameter"));
      else printParams();
      break;
    case 'w':
      if (!measuring) { Serial.println(F("# nur in Betriebsart Messen")); break; }
      saveParams(); Serial.println(F("# gespeichert"));
      break;
    case 'd': { float s = P.scale; setDefaults(P); P.scale = s; Serial.println(F("# Standardwerte geladen (Kalibrierfaktor behalten)")); printParams(); break; }
    case 'h': printHelp(); break;
    default: Serial.println(F("# unbekannter Befehl, h fuer Hilfe")); break;
  }
}

static void pollSerial() {
  static char buf[40];
  static uint8_t len = 0;
  while (Serial.available()) {
    g_lastRxMs = millis();
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      buf[len] = '\0';
      if (len > 0) handleCommand(buf);
      len = 0;
    } else if (len < sizeof(buf) - 1) {
      buf[len++] = c;
    }
  }
}

// ============================================================================
// setup / loop
// ============================================================================
void setup() {
  MCUSR = 0;
  wdt_disable();

  throttleInit();  // zuerst: Gas sicher auf 0 V
  pinMode(PIN_BRAKE, INPUT_PULLUP);
  pinMode(PIN_LED_BOARD, OUTPUT);

  g_led.begin();
  g_led.setBrightness(255);
  g_led.show();

  Serial.begin(SERIAL_BAUD);
  Serial.print(F("#V PhantomTrailer "));
  Serial.println(FW_VERSION);
  // Gueltige Parameter gibt es erst nach k oder w. Bis dahin ist das Vorzeichen
  // der Kraftmessung nicht bestaetigt -> Betriebsart Messen erzwingen.
  bool calibrated = loadParams();
  if (!calibrated) {
    Serial.println(F("# EEPROM leer: Standardwerte (Datenblatt). Vorzeichen pruefen (Zug positiv?),"));
    Serial.println(F("# ggf. n, dann w. Bis dahin Betriebsart Messen erzwungen."));
  }
  printParams();
  printHelp();
  printHeader();

  g_mode = (calibrated && P.start == START_CONTROL) ? Mode::CONTROL : Mode::MEASURE;

  g_hx.begin(PIN_HX_DT, PIN_HX_SCK, 128);
  // Pull-up an DOUT selbst setzen: bogde/HX711 0.7.5 (aktuelle Version in PlatformIO) schaltet ihn
  // wegen "#ifdef ARCH_ESPRESSIF" auf AVR nicht ein. Ohne Pull-up liest ein Nano ohne HX711 lauter
  // Nullen statt "nicht bereit" zu melden, und die Ueberwachung (FAULT) greift nicht.
  pinMode(PIN_HX_DT, INPUT_PULLUP);
  g_lastSampleMs = millis();
  startAverage(AvgJob::TARE, 0.0f);  // Tara beim Start

  wdt_enable(WDTO_250MS);
}

void loop() {
  wdt_reset();
  uint32_t nowMs = millis();

  pollScale(nowMs);
  pollBrake(nowMs);
  pollSerial();

  static uint32_t lastControlMs = 0;
  if (nowMs - lastControlMs >= CONTROL_PERIOD_MS) {
    lastControlMs += CONTROL_PERIOD_MS;
    if (nowMs - lastControlMs > 5 * CONTROL_PERIOD_MS) lastControlMs = nowMs;
    controlStep(nowMs);
  }

  static uint32_t lastSpsMs = 0;
  if (nowMs - lastSpsMs >= 1000) {
    lastSpsMs = nowMs;
    g_sps = g_sampleCount;
    g_sampleCount = 0;
  }

  static uint32_t lastTelemetryMs = 0;
  if (nowMs - lastTelemetryMs >= TELEMETRY_PERIOD_MS) {
    lastTelemetryMs = nowMs;
    printTelemetry(nowMs);
  }

  static uint32_t lastLedMs = 0;
  if (nowMs - lastLedMs >= LED_PERIOD_MS) {
    lastLedMs = nowMs;
    updateBoardLed(nowMs);
    updateLed(nowMs);
  }
}
