#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

// ---------- PCA9685 ----------
Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

const float SERVO_FREQ   = 50.0;
const int   SERVO_MIN_US = 600;      // µs for ~0°
const int   SERVO_MAX_US = 2400;     // µs for ~180°

// ---------- Servo Channels ----------
const uint8_t S0 = 0;
const uint8_t S1 = 1;   // GROUP B: 90 ↔ 160 (slow)
const uint8_t S2 = 2;   // GROUP A: 90 ↔ 30  (fast)
const uint8_t S3 = 3;
const uint8_t S4 = 4;   // GROUP B
const uint8_t S5 = 5;   // GROUP A
const uint8_t S6 = 6;
const uint8_t S7 = 7;   // GROUP B
const uint8_t S8 = 8;   // GROUP A

// ---------- Timing (speed control) ----------
const unsigned long INTERVAL_A = 15;  // ms between steps for Group A (faster)
const unsigned long INTERVAL_B = 30;  // ms between steps for Group B (slower)

unsigned long lastUpdateA = 0;
unsigned long lastUpdateB = 0;

// ---------- Angle state ----------
int angleA = 90;   // current angle for Group A (2,5,8)
int dirA   = -1;   // direction: -1 going toward 30, +1 toward 90
const int A_MIN = 30;
const int A_MAX = 90;

int angleB = 90;   // current angle for Group B (1,4,7)
int dirB   = +1;   // direction: +1 going toward 160, -1 toward 90
const int B_MIN = 90;
const int B_MAX = 160;

// ---------- Helpers ----------
uint16_t usToTicks(int us) {
  float ticks = (us * 4096.0f * SERVO_FREQ) / 1000000.0f;
  if (ticks < 0)    ticks = 0;
  if (ticks > 4095) ticks = 4095;
  return (uint16_t)ticks;
}

void setAngle(uint8_t ch, int angle) {
  if (angle < 0)   angle = 0;
  if (angle > 180) angle = 180;
  int us = SERVO_MIN_US + (long)(SERVO_MAX_US - SERVO_MIN_US) * angle / 180;
  pwm.setPWM(ch, 0, usToTicks(us));
}

void setStaticServos90() {
  setAngle(S0, 90);
  setAngle(S3, 90);
  setAngle(S6, 90);
}

void setup() {
  Wire.begin();
  pwm.begin();
  pwm.setOscillatorFrequency(27000000);
  pwm.setPWMFreq(SERVO_FREQ);
  delay(10);

  // Static servos
  setStaticServos90();

  // Initial positions for moving groups
  angleA = 90;
  angleB = 90;

  setAngle(S1, angleB);
  setAngle(S4, angleB);
  setAngle(S7, angleB);

  setAngle(S2, angleA);
  setAngle(S5, angleA);
  setAngle(S8, angleA);

  lastUpdateA = millis();
  lastUpdateB = millis();
}

void loop() {
  unsigned long now = millis();

  // ---------- Group A (2,5,8) – faster, 90 ↔ 30 ----------
  if (now - lastUpdateA >= INTERVAL_A) {
    lastUpdateA = now;

    angleA += dirA;
    if (angleA <= A_MIN) {
      angleA = A_MIN;
      dirA = +1;        // reverse direction (go back up to 90)
    } else if (angleA >= A_MAX) {
      angleA = A_MAX;
      dirA = -1;        // reverse direction (go down to 30)
    }

    setAngle(S2, angleA);
    setAngle(S5, angleA);
    setAngle(S8, angleA);
  }

  // ---------- Group B (1,4,7) – slower, 90 ↔ 160 ----------
  if (now - lastUpdateB >= INTERVAL_B) {
    lastUpdateB = now;

    angleB += dirB;
    if (angleB >= B_MAX) {
      angleB = B_MAX;
      dirB = -1;        // reverse direction (go back down to 90)
    } else if (angleB <= B_MIN) {
      angleB = B_MIN;
      dirB = +1;        // reverse direction (go up to 160)
    }

    setAngle(S1, angleB);
    setAngle(S4, angleB);
    setAngle(S7, angleB);
  }

  // no delay(); both groups update "in parallel"
}
