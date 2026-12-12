/*
  turntable.ino  -  Agrofert DIY record player, one sketch for the whole machine.

  Motors
  - Platter stepper : NEMA 17 on A4988/DRV8825, belt to the platter.
                      Timer1 makes the STEP pulses in hardware on D10 (no jitter).
  - Pan stepper     : turns the lift mechanism, whose axis is the tonearm pivot.
  - Lift servo      : raises / lowers the cradle under the tonearm tube.
                      Driven by Timer2 (the Servo library cannot be used: it needs Timer1).
  Sensors
  - Hall sensor     : 1 pulse per platter turn -> speed readout (+ optional auto-correction).

  Buttons (to GND, internal pull-ups)
  - PLAY  (D2)  : idle -> start platter, put the needle on the record.
                  playing -> lift the arm, bring it home, stop the platter.
  - LIFT  (A0)  : raise / lower the cradle by hand (cueing).
  - LEFT  (A1)  : move the cradle 1 degree towards the rest position.
  - RIGHT (A2)  : move the cradle 1 degree towards the spindle.

  Angles are degrees from the rest position, positive = towards the spindle.
  Power the board up with the cradle in the REST position (there is no home switch).
*/

#include <util/atomic.h>

// ============================== SETTINGS ===================================
// Platter
const float PLATTER_RPM        = 33.3333;  // 33.3333 or 45.0
const float PULLEY_D_MM        = 40.0;     // belt centre-line diameter at the motor pulley
const float PLATTER_D_MM       = 295.0;    // belt centre-line diameter at the platter
const float SPEED_TRIM_PCT     = -0.16;    // from the hall-sensor test
const int   PLATTER_MICROSTEPS = 16;       // MS1/MS2/MS3 all to 5V: A4988 = 16, DRV8825 = 32 (!)
const float RAMP_UP_S          = 2.0;
const float RAMP_DOWN_S        = 2.0;
const bool  REVERSE_PLATTER    = false;
const bool  AUTO_CORRECT       = false;    // true = hall sensor trims the speed while playing

// Tonearm pan (lift mechanism)
const int   PAN_MICROSTEPS     = 16;       // must match the MS pins of the pan driver
const float PAN_DEG_PER_S      = 8.0;      // swing speed
const bool  REVERSE_PAN        = false;    // flip if the cradle moves the wrong way
const float ARM_LEADIN_DEG     = 4.5;      // needle just inside the record edge
const float ARM_CATCH_DEG      = 24.0;     // where the cradle lifts the arm at the end of a side
const float ARM_MAX_DEG        = 28.0;     // never go further than this
const float PAN_JOG_DEG        = 1.0;      // LEFT / RIGHT buttons

// Lift servo
const int   SERVO_UP_DEG       = 40;       // cradle up   (arm lifted)
const int   SERVO_DOWN_DEG     = 180;      // cradle down (needle on the record)
const float SERVO_UP_SPEED     = 60.0;     // deg/s
const float SERVO_DOWN_SPEED   = 20.0;     // deg/s, slow = gentle needle drop
// ===========================================================================

// --------------------------------- PINS ------------------------------------
const uint8_t PIN_BTN_PLAY   = 13;
const uint8_t PIN_HALL       = 9;    // INT1
const uint8_t PIN_PAN_EN     = 4;
const uint8_t PIN_PAN_STEP   = 5;
const uint8_t PIN_PAN_DIR    = 6;
const uint8_t PIN_PLAT_EN    = 7;
const uint8_t PIN_PLAT_DIR   = 8;
const uint8_t PIN_SERVO      = 9;    // PB1, driven from the Timer2 interrupt
const uint8_t PIN_PLAT_STEP  = 10;   // fixed: Timer1 OC1B
const uint8_t PIN_BTN_LIFT   = 12;
const uint8_t PIN_BTN_LEFT   = 11;
const uint8_t PIN_BTN_RIGHT  = A2;
const uint8_t PIN_LED        = 13;

// =========================== PLATTER (Timer1) ==============================
const float   F_MIN_HZ     = 300.0;
const uint8_t PULSE_TICKS  = 32;      // 2 us STEP high
volatile uint32_t g_periodQ16 = 0;

enum PlatState { P_STOPPED, P_RAMP_UP, P_RUNNING, P_RAMP_DOWN };
PlatState platState = P_STOPPED;
float fRun = 0, rampPos = 0;
unsigned long lastRampUs = 0, runningSince = 0;

ISR(TIMER1_OVF_vect) {
  static uint16_t acc = 0;
  uint32_t p = g_periodQ16;
  uint16_t whole = (uint16_t)(p >> 16), frac = (uint16_t)p, before = acc;
  acc += frac;
  if (acc < before) whole++;
  OCR1A = whole - 1;
}
void setStepRate(float hz) {
  uint32_t p = (uint32_t)((F_CPU / hz) * 65536.0);
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { g_periodQ16 = p; }
}
void startStepTimer() {
  digitalWrite(PIN_PLAT_STEP, LOW);
  TCCR1A = 0; TCCR1B = 0; TCNT1 = 0;
  OCR1A = (uint16_t)(g_periodQ16 >> 16) - 1;
  OCR1B = PULSE_TICKS - 1;
  TIFR1 = _BV(TOV1);
  TIMSK1 = _BV(TOIE1);
  TCCR1A = _BV(COM1B1) | _BV(WGM11) | _BV(WGM10);   // OC1B only; D9 stays a normal pin
  TCCR1B = _BV(WGM13) | _BV(WGM12) | _BV(CS10);
}
void stopStepTimer() {
  TCCR1B = 0; TIMSK1 = 0; TCCR1A = 0;
  digitalWrite(PIN_PLAT_STEP, LOW);
}
void platterStart() {
  if (platState == P_STOPPED) {
    digitalWrite(PIN_PLAT_EN, LOW);
    delay(100);
    rampPos = 0;
    setStepRate(F_MIN_HZ);
    startStepTimer();
    lastRampUs = micros();
  }
  platState = P_RAMP_UP;
  Serial.println(F("Platter: ramp up"));
}
void platterStop() {
  if (platState != P_STOPPED) { platState = P_RAMP_DOWN; Serial.println(F("Platter: ramp down")); }
}
void platterUpdate() {
  if (platState != P_RAMP_UP && platState != P_RAMP_DOWN) return;
  unsigned long now = micros();
  if (now - lastRampUs < 2000) return;
  float dt = (now - lastRampUs) * 1e-6;
  lastRampUs = now;
  if (platState == P_RAMP_UP) {
    rampPos += dt / RAMP_UP_S;
    if (rampPos >= 1.0) {
      rampPos = 1.0; setStepRate(fRun); platState = P_RUNNING; runningSince = millis();
      Serial.println(F("Platter: running"));
      return;
    }
  } else {
    rampPos -= dt / RAMP_DOWN_S;
    if (rampPos <= 0.0) {
      stopStepTimer(); delay(2); digitalWrite(PIN_PLAT_EN, HIGH);
      platState = P_STOPPED; Serial.println(F("Platter: stopped"));
      return;
    }
  }
  float s = rampPos * rampPos * (3.0 - 2.0 * rampPos);
  setStepRate(F_MIN_HZ + (fRun - F_MIN_HZ) * s);
}

// ============================ HALL SENSOR ==================================
volatile unsigned long hallLast = 0, hallPeriod = 0;
volatile bool hallNew = false;
unsigned long hallMinUs = 0;
void hallISR() {
  unsigned long now = micros();
  if (now - hallLast > hallMinUs) { hallPeriod = now - hallLast; hallLast = now; hallNew = true; }
}
void hallUpdate() {
  if (!hallNew) return;
  unsigned long p;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { p = hallPeriod; hallNew = false; }
  if (platState != P_RUNNING) return;
  float rpm = 60e6 / p;
  float err = (rpm - PLATTER_RPM) / PLATTER_RPM * 100.0;
  Serial.print(F("Platter rpm: ")); Serial.print(rpm, 3);
  Serial.print(F("   error %: ")); Serial.println(err, 2);
  if (AUTO_CORRECT && millis() - runningSince > 5000 && fabs(err) < 10) {
    fRun *= 1.0 - 0.5 * err / 100.0;
    setStepRate(fRun);
  }
}

// ============================ SERVO (Timer2) ===============================
// Timer2, prescaler 64 -> 4 us per tick. 20 ms frame = 5000 ticks.
volatile uint16_t servoTicks = 375;   // pulse length in ticks (1500 us)
volatile uint16_t s2Remain = 0;
volatile bool s2High = false;
ISR(TIMER2_COMPA_vect) {
  if (s2Remain == 0) {
    if (!s2High) { PORTB |= _BV(PB1);  s2High = true;  s2Remain = servoTicks; }
    else         { PORTB &= ~_BV(PB1); s2High = false; s2Remain = 5000 - servoTicks; }
  }
  uint16_t n = s2Remain;
  if (n > 250) n = (n >= 275) ? 250 : n - 25;  // keep every chunk >= 25 ticks
  s2Remain -= n;
  OCR2A = n - 1;
}
float servoPos = SERVO_UP_DEG, servoTarget = SERVO_UP_DEG;
unsigned long servoLastMs = 0;
void servoWrite(float deg) {
  uint16_t us = 544 + (uint16_t)(deg * (2400.0 - 544.0) / 180.0);
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { servoTicks = us / 4; }
}
void servoInit() {
  pinMode(PIN_SERVO, OUTPUT);
  servoWrite(servoPos);
  TCCR2A = _BV(WGM21);              // CTC
  TCCR2B = _BV(CS22);               // /64
  OCR2A = 249;
  TIMSK2 = _BV(OCIE2A);
}
void servoMoveTo(float deg) { servoTarget = constrain(deg, 0, 180); }
bool servoBusy() { return servoPos != servoTarget; }
bool cradleUp() { return servoTarget == SERVO_UP_DEG; }
void servoUpdate() {
  unsigned long now = millis();
  if (now - servoLastMs < 15) return;
  float dt = (now - servoLastMs) / 1000.0;
  servoLastMs = now;
  if (!servoBusy()) return;
  float speed = (servoTarget == SERVO_DOWN_DEG) ? SERVO_DOWN_SPEED : SERVO_UP_SPEED;
  float step = speed * dt;
  if (fabs(servoTarget - servoPos) <= step) servoPos = servoTarget;
  else servoPos += (servoTarget > servoPos) ? step : -step;
  servoWrite(servoPos);
}

// =========================== PAN STEPPER ===================================
const float PAN_STEPS_PER_DEG = 200.0 * PAN_MICROSTEPS / 360.0;
long panPos = 0, panTarget = 0;
unsigned long panLastUs = 0;
const unsigned long PAN_STEP_US = (unsigned long)(1e6 / (PAN_DEG_PER_S * PAN_STEPS_PER_DEG));
void panEnable(bool on) { digitalWrite(PIN_PAN_EN, on ? LOW : HIGH); }
void panMoveTo(float deg) {
  deg = constrain(deg, -2.0, ARM_MAX_DEG);
  panTarget = lround(deg * PAN_STEPS_PER_DEG);
  panEnable(true);
}
float panDeg() { return panPos / PAN_STEPS_PER_DEG; }
bool panBusy() { return panPos != panTarget; }
void panUpdate() {
  if (!panBusy()) return;
  unsigned long now = micros();
  if (now - panLastUs < PAN_STEP_US) return;
  panLastUs = now;
  bool fwd = panTarget > panPos;
  digitalWrite(PIN_PAN_DIR, (fwd != REVERSE_PAN) ? HIGH : LOW);
  digitalWrite(PIN_PAN_STEP, HIGH);
  delayMicroseconds(3);
  digitalWrite(PIN_PAN_STEP, LOW);
  panPos += fwd ? 1 : -1;
}

// ============================== BUTTONS ====================================
struct Button {
  uint8_t pin; bool stable, raw; unsigned long changedAt;
  void init(uint8_t p) { pin = p; pinMode(p, INPUT_PULLUP); stable = raw = HIGH; changedAt = 0; }
  bool pressed() {
    bool r = digitalRead(pin);
    if (r != raw) { raw = r; changedAt = millis(); }
    if (r != stable && millis() - changedAt >= 30) { stable = r; return stable == LOW; }
    return false;
  }
};
Button btnPlay, btnLift, btnLeft, btnRight;

// ============================ PLAYER LOGIC =================================
enum Mode {
  IDLE,          // platter off, arm resting on the raised cradle
  SPIN_UP,       // platter ramping up
  TO_RECORD,     // cradle up, swinging the arm to the lead-in
  LOWERING,      // cradle going down, needle lands
  PLAYING,       // needle in the groove, cradle down and parked
  TO_CATCH,      // cradle down, swinging under the arm at the run-out
  LIFTING,       // cradle up, lifting the arm
  TO_REST,       // cradle up, carrying the arm home
};
Mode mode = IDLE;
unsigned long modeSince = 0;
void setMode(Mode m) {
  mode = m; modeSince = millis();
  static const char* const names[] = {"IDLE","SPIN_UP","TO_RECORD","LOWERING","PLAYING","TO_CATCH","LIFTING","TO_REST"};
  Serial.print(F("Mode: ")); Serial.println(names[m]);
}

void onPlay() {
  switch (mode) {
    case IDLE:
      platterStart(); setMode(SPIN_UP); break;
    case PLAYING:
      if (cradleUp()) { panMoveTo(0); setMode(TO_REST); }            // already lifted by hand
      else            { panMoveTo(ARM_CATCH_DEG); setMode(TO_CATCH); }
      break;
    default:                                                          // abort a running sequence
      servoMoveTo(SERVO_UP_DEG); setMode(LIFTING); break;
  }
}

void playerUpdate() {
  switch (mode) {
    case SPIN_UP:
      if (platState == P_RUNNING && millis() - runningSince > 1000) {
        servoMoveTo(SERVO_UP_DEG); panMoveTo(ARM_LEADIN_DEG); setMode(TO_RECORD);
      }
      break;
    case TO_RECORD:
      if (!panBusy() && !servoBusy()) { servoMoveTo(SERVO_DOWN_DEG); setMode(LOWERING); }
      break;
    case LOWERING:
      if (!servoBusy()) { panEnable(false); setMode(PLAYING); }      // driver off: quiet
      break;
    case TO_CATCH:
      if (!panBusy()) { servoMoveTo(SERVO_UP_DEG); setMode(LIFTING); }
      break;
    case LIFTING:
      if (!servoBusy()) { panMoveTo(0); setMode(TO_REST); }
      break;
    case TO_REST:
      if (!panBusy()) { panEnable(false); platterStop(); setMode(IDLE); }
      break;
    default: break;
  }
}

// ================================ SETUP ====================================
void setup() {
  digitalWrite(PIN_PLAT_EN, HIGH); pinMode(PIN_PLAT_EN, OUTPUT);
  digitalWrite(PIN_PAN_EN, HIGH);  pinMode(PIN_PAN_EN, OUTPUT);
  pinMode(PIN_PLAT_STEP, OUTPUT);  digitalWrite(PIN_PLAT_STEP, LOW);
  pinMode(PIN_PLAT_DIR, OUTPUT);   digitalWrite(PIN_PLAT_DIR, REVERSE_PLATTER ? HIGH : LOW);
  pinMode(PIN_PAN_STEP, OUTPUT);   pinMode(PIN_PAN_DIR, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  btnPlay.init(PIN_BTN_PLAY); btnLift.init(PIN_BTN_LIFT);
  btnLeft.init(PIN_BTN_LEFT); btnRight.init(PIN_BTN_RIGHT);
  Serial.begin(115200);

  float motorRpm = PLATTER_RPM * (PLATTER_D_MM / PULLEY_D_MM) * (1.0 + SPEED_TRIM_PCT / 100.0);
  fRun = motorRpm / 60.0 * 200 * PLATTER_MICROSTEPS;
  hallMinUs = (unsigned long)(60e6 / PLATTER_RPM * 0.5);
  pinMode(PIN_HALL, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_HALL), hallISR, FALLING);

  servoInit();                      // cradle up: the arm rests on it
  Serial.println(F("Turntable ready. Cradle must be at REST."));
  Serial.print(F("Platter step rate Hz: ")); Serial.println(fRun, 1);
}

// ================================= LOOP ====================================
void loop() {
  if (btnPlay.pressed()) onPlay();
  if (btnLift.pressed()) {
    servoMoveTo(cradleUp() ? SERVO_DOWN_DEG : SERVO_UP_DEG);
    Serial.println(cradleUp() ? F("Lift: up") : F("Lift: down"));
  }
  if (btnLeft.pressed())  { panMoveTo(panDeg() - PAN_JOG_DEG); Serial.print(F("Pan deg: ")); Serial.println(panDeg() - PAN_JOG_DEG, 1); }
  if (btnRight.pressed()) { panMoveTo(panDeg() + PAN_JOG_DEG); Serial.print(F("Pan deg: ")); Serial.println(panDeg() + PAN_JOG_DEG, 1); }

  platterUpdate();
  hallUpdate();
  servoUpdate();
  panUpdate();
  playerUpdate();
  if (!panBusy() && (mode == PLAYING || mode == IDLE)) panEnable(false);   // no hum while playing
  digitalWrite(PIN_LED, platState != P_STOPPED);
}
