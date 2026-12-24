// ENEE502 - SCR firing controller v5
// v4 + measures the real half-cycle length from the ZCD, so the angle stays exact
// even if the AC source is not exactly 50.00 Hz; warns about angles the 7.2 V supply cannot reach.
// Zero-crossing detector (PC817, pull-up) -> D2
// Gate drivers: D8 -> T1, D9 -> T4, D10 -> T3, D11 -> T2 (one MOC3021 each)
// Built-in LED (D13): ON while the zero-crossing signal is present
//
// Change the firing angle live from the Serial Monitor (9600 baud):
//   type 30, 60, 90 ... and press Enter   -> new angle from the next half-cycle
//   type ?                               -> show the current status

// ---------- settings ----------
const float DEFAULT_ALPHA = 30.0;   // angle used at start-up (degrees)
const float MIN_ALPHA     = 0.0;
const float MAX_ALPHA     = 150.0;  // keeps the gate pulse inside the half-cycle

// Timer1 runs at 2 MHz (16 MHz / 8) -> 1 tick = 0.5 us
const uint16_t HALF_CYCLE_TICKS = 20000;   // 10 ms = one half-cycle at 50 Hz (used until measured)
const uint16_t GATE_PULSE_TICKS = 1000;    // 500 us minimum gate pulse
// BT151 datasheet: IGT up to 15 mA, IL (latching) up to 40 mA, IH (holding) up to 20 mA.
// The MOC gate drive is fed from the SCR's own anode, so the gate current stops by
// itself the moment the SCR turns on. Keeping the MOC LED on longer is therefore
// harmless, and it lets the gate retry as the supply rises if the first attempt
// did not latch. The pulse always ends at 140 deg, well before the next zero, so
// the other pair can never be fired early.
const uint16_t GATE_END_DEG     = 140;     // gate OFF at 140 deg
const uint16_t MIN_GAP_TICKS    = 16000;   // ignore ZCD pulses closer than 8 ms (noise)
const unsigned long SIGNAL_LOSS_MS = 25;   // no ZCD for 25 ms -> stop firing

// D8..D11 are bits 0..3 of PORTB, so one write switches all four gates together
const byte GATE_MASK = 0b00001111;
const byte ZCD_PIN   = 2;
const byte LED_PIN   = 13;

// ---------- shared with the interrupts ----------
volatile uint16_t fireDelayTicks;          // true zero -> firing instant
volatile uint16_t pulseTicks = GATE_PULSE_TICKS;  // gate pulse length for this angle
volatile uint16_t halfWidthTicks = 1200;   // half the ZCD pulse width (0.6 ms until measured)
volatile uint16_t riseTime;                // timer value at the last accepted rising edge
volatile bool     riseValid = false;
volatile bool     widthKnown = false;      // don't fire until one ZCD pulse has been measured
volatile unsigned long lastZcdMs = 0;
volatile uint16_t halfPeriodTicks = HALF_CYCLE_TICKS;   // measured rise-to-rise time of the ZCD (one half-cycle)
volatile bool     periodChanged = false;

float alphaDeg = DEFAULT_ALPHA;
char  inputLine[12];
byte  inputLen = 0;

// ---------- zero-crossing interrupt (both edges) ----------
// The ZCD pulse goes HIGH just BEFORE the true zero and LOW just AFTER it,
// so the true zero is halfway through the pulse.
void zcdISR() {
  uint16_t now = TCNT1;
  bool high = PIND & (1 << 2);              // fast read of D2

  if (high) {                               // pulse starts
    bool lostSync = (millis() - lastZcdMs) > SIGNAL_LOSS_MS;
    uint16_t gap = now - riseTime;
    if (!lostSync && gap < MIN_GAP_TICKS) return;   // too soon: noise, ignore
    if (!lostSync && gap > 18000 && gap < 22000) {   // 45..55.6 Hz: believable half-cycle
      halfPeriodTicks = (uint16_t)(((uint32_t)halfPeriodTicks * 7 + gap) >> 3);  // smooth over ~8 half-cycles
      periodChanged = true;
    }
    riseTime  = now;
    riseValid = true;
    lastZcdMs = millis();
    if (!widthKnown) return;
    // fire at: start of pulse + half its width (= true zero) + delay for alpha
    OCR1A  = now + halfWidthTicks + fireDelayTicks;
    TIFR1  = (1 << OCF1A);                  // clear any old match
    TIMSK1 |= (1 << OCIE1A);
  } else if (riseValid) {                   // pulse ends: measure its width
    uint16_t width = now - riseTime;
    if (width > 200 && width < 8000) { halfWidthTicks = width / 2; widthKnown = true; }   // 0.1 .. 4 ms is believable
    riseValid = false;
  }
}

// ---------- firing instant: all four gates ON ----------
// Only the forward-biased pair (T1+T3 or T2+T4) can turn on.
ISR(TIMER1_COMPA_vect) {
  PORTB |= GATE_MASK;
  OCR1B  = OCR1A + pulseTicks;
  TIFR1  = (1 << OCF1B);
  TIMSK1 = (TIMSK1 & ~(1 << OCIE1A)) | (1 << OCIE1B);
}

// ---------- end of gate pulse: all four gates OFF ----------
ISR(TIMER1_COMPB_vect) {
  PORTB &= ~GATE_MASK;
  TIMSK1 &= ~(1 << OCIE1B);
}

void applyAlpha(float deg) {              // takes effect from the next zero crossing
  alphaDeg = deg;
  noInterrupts();
  uint16_t half = halfPeriodTicks;
  interrupts();
  uint16_t ticks   = (uint16_t)(deg / 180.0 * half + 0.5);
  uint16_t endTick = (uint16_t)(GATE_END_DEG / 180.0 * half + 0.5);
  // Gate ON from alpha until 140 deg (at least 0.5 ms for angles above ~131 deg).
  uint16_t pulse = (ticks + GATE_PULSE_TICKS < endTick) ? (endTick - ticks) : GATE_PULSE_TICKS;
  noInterrupts();
  fireDelayTicks = ticks;
  pulseTicks = pulse;
  interrupts();
}

void printAlpha() {
  Serial.print(F("alpha = "));
  Serial.print(alphaDeg, 1);
  Serial.print(F(" deg  (fires "));
  noInterrupts(); uint16_t hp = halfPeriodTicks; interrupts();
  Serial.print(alphaDeg / 180.0 * hp * 0.0005, 3);
  Serial.println(F(" ms after each zero crossing)"));
  if (alphaDeg < 35)  Serial.println(F("  note: at 7.2 V the SCRs fire at ~33-50 deg minimum"));
  if (alphaDeg > 120) Serial.println(F("  note: at 7.2 V firing above ~120 deg is unreliable"));
}

void setAlpha(float deg) { applyAlpha(deg); printAlpha(); }

void printStatus() {
  noInterrupts();
  uint16_t hw = halfWidthTicks;
  unsigned long last = lastZcdMs;
  interrupts();
  bool synced = (millis() - last) <= SIGNAL_LOSS_MS;
  Serial.print(F("alpha = ")); Serial.print(alphaDeg, 1);
  Serial.print(F(" deg | ZCD ")); Serial.print(synced ? F("OK") : F("NOT DETECTED"));
  Serial.print(F(" | ZCD pulse width = ")); Serial.print(hw * 2 * 0.0005, 2);
  noInterrupts(); uint16_t hp = halfPeriodTicks; interrupts();
  Serial.print(F(" ms | AC frequency = ")); Serial.print(1.0 / (hp * 2 * 0.0000005), 2); Serial.println(F(" Hz"));
}

void handleLine() {
  inputLine[inputLen] = '\0';
  inputLen = 0;
  if (inputLine[0] == '\0') return;
  if (inputLine[0] == '?') { printStatus(); return; }
  char *end;
  float deg = strtod(inputLine, &end);
  if (end == inputLine || *end != '\0') {
    Serial.println(F("Type an angle in degrees (e.g. 30, 60, 90) or ? for status"));
  } else if (deg < MIN_ALPHA || deg > MAX_ALPHA) {
    Serial.print(F("Angle must be between ")); Serial.print(MIN_ALPHA, 0);
    Serial.print(F(" and ")); Serial.print(MAX_ALPHA, 0); Serial.println(F(" deg"));
  } else {
    setAlpha(deg);
  }
}

void setup() {
  DDRB  |= GATE_MASK;                       // D8..D11 outputs
  PORTB &= ~GATE_MASK;                      // gates off
  pinMode(LED_PIN, OUTPUT);
  pinMode(ZCD_PIN, INPUT);                  // 10 k pull-up is on the board

  TCCR1A = 0;                               // Timer1: normal mode (undo Arduino PWM setup)
  TCCR1B = (1 << CS11);                     // prescaler 8 -> 0.5 us per tick
  TIMSK1 = 0;

  // start firing FIRST, so the SCRs run from the first cycles
  applyAlpha(DEFAULT_ALPHA);
  attachInterrupt(digitalPinToInterrupt(ZCD_PIN), zcdISR, CHANGE);

  // then talk to the Serial Monitor (printing takes ~100 ms at 9600 baud,
  // but the interrupts keep firing the SCRs meanwhile)
  Serial.begin(9600);
  Serial.println(F("ENEE502 SCR firing controller v5"));
  printAlpha();
  Serial.println(F("Type a new angle and press Enter (0-150 deg), ? for status"));
}

void loop() {
  if (periodChanged) { periodChanged = false; applyAlpha(alphaDeg); }   // keep the angle exact if the frequency drifts

  // read the Serial Monitor one character at a time (never blocks)
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') handleLine();
    else if (inputLen < sizeof(inputLine) - 1) inputLine[inputLen++] = c;
  }

  // safety: no zero-crossing signal -> no firing
  noInterrupts();
  unsigned long last = lastZcdMs;
  interrupts();
  if (millis() - last > SIGNAL_LOSS_MS) {
    noInterrupts();
    TIMSK1 &= ~((1 << OCIE1A) | (1 << OCIE1B));
    PORTB  &= ~GATE_MASK;
    riseValid = false;
    widthKnown = false;                     // re-measure when the signal returns
    interrupts();
    digitalWrite(LED_PIN, LOW);
  } else {
    digitalWrite(LED_PIN, HIGH);
  }
}
