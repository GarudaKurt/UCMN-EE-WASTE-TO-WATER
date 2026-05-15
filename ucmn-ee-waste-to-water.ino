#include <Servo.h>
#include "oledDisplay.h"
#include "HX711.h"

// ── Pins ──────────────────────────────────────────
const int wastePresent = 8;
const int servoPin     = 3;
const int relayPin     = 11;
const int buttonPin    = 2;

// HX711 Pins
#define DT  6
#define SCK 7

// ── Objects ───────────────────────────────────────
Servo servo;
OLEDDISPLAY oled;
HX711 scale;

// ── Load Cell Calibration ────────────────────────
float calibration_factor = -266.329925;
long offset_value = 88441;

// ── Timing ────────────────────────────────────────
const unsigned long SERVO_OPEN_MS = 5000UL;
const unsigned long DISPENSE_MS   = 4000UL;

// ── State ─────────────────────────────────────────
unsigned long servoStartTime    = 0;
unsigned long dispenseStartTime = 0;

bool isIRActivate      = false;
bool servoOpened       = false;
bool relayOn           = false;
bool dispenseDone      = false;
bool readyForDispense  = false;

// ── Button debounce ───────────────────────────────
bool lastRawButton    = HIGH;
bool stableButton     = HIGH;
bool lastStableButton = HIGH;

unsigned long lastDebounceTime = 0;
const unsigned long DEBOUNCE_MS = 50UL;

// ── Weight Variables ──────────────────────────────
float weight = 0;

// ============================================================
// SETUP
// ============================================================

void setup() {

  Serial.begin(9600);

  pinMode(wastePresent, INPUT);
  pinMode(relayPin, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP);

  servo.attach(servoPin);
  servo.write(90);

  digitalWrite(relayPin, LOW);

  oled.oledBegin();

  // ── HX711 Setup ────────────────────────────────

  scale.begin(DT, SCK);

  scale.set_offset(offset_value);
  scale.set_scale(calibration_factor);

  Serial.println("System Ready");
}

// ============================================================
// LOOP
// ============================================================

void loop() {

  unsigned long now = millis();

  int objVal = digitalRead(wastePresent);

  // ── READ LOAD CELL ─────────────────────────────

  weight = scale.get_units(5);

  if (weight < 0) {
    weight = 0;
  }

  // Serial Monitor Debug
  Serial.print("Weight: ");
  Serial.print(weight, 2);
  Serial.println(" g");

  // ── BUTTON DEBOUNCE ─────────────────────────────

  bool rawButton = digitalRead(buttonPin);

  if (rawButton != lastRawButton) {
    lastDebounceTime = now;
  }

  lastRawButton = rawButton;

  if ((now - lastDebounceTime) >= DEBOUNCE_MS) {
    lastStableButton = stableButton;
    stableButton = rawButton;
  }

  bool buttonPressed =
    (stableButton == LOW && lastStableButton == HIGH);

  // ── CUP DETECT → SERVO OPEN ─────────────────────

  if (!isIRActivate && !relayOn && !dispenseDone) {

    if (objVal == LOW && weight > 30 && weight < 45) {

      isIRActivate = true;

      servo.write(180);

      servoOpened = true;
      servoStartTime = millis();

      readyForDispense = false;

      Serial.println("Cup Detected");
    }
  }

  // ── SERVO CLOSE AFTER 5 SECONDS ─────────────────

  if (servoOpened &&
      (millis() - servoStartTime >= SERVO_OPEN_MS)) {

    servo.write(90);

    servoOpened = false;

    readyForDispense = true;

    Serial.println("Servo Closed");
  }

  // ── BUTTON PRESS → RELAY ON ─────────────────────

  if (readyForDispense &&
      !relayOn &&
      buttonPressed) {

    Serial.println("Relay ON");

    relayOn = true;

    dispenseStartTime = millis();

    digitalWrite(relayPin, HIGH);
  }

  // ── RELAY OFF AFTER EXACTLY 4 SECONDS ───────────

  if (relayOn &&
      (millis() - dispenseStartTime >= DISPENSE_MS)) {

    digitalWrite(relayPin, LOW);

    relayOn = false;

    dispenseDone = true;

    isIRActivate = false;
    readyForDispense = false;

    Serial.println("Relay OFF");
  }

  // ── RESET SYSTEM ────────────────────────────────

  if (dispenseDone && objVal == HIGH) {
    dispenseDone = false;
  }

  // ── OLED UPDATE ─────────────────────────────────

  static unsigned long lastOLED = 0;

  if (millis() - lastOLED >= 100) {

    lastOLED = millis();

    OledState state;

    if (readyForDispense)
      state = OLED_READY;
    else
      state = OLED_IDLE;

    oled.oledUpdate(state);
  }

  delay(100);
}