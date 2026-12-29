#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

// Adjust if your servos buzz at ends
const int SERVO_MIN_US = 600;   // ~0°
const int SERVO_MAX_US = 2400;  // ~180°
const float SERVO_FREQ = 50.0;  // 50 Hz for analog servos

const int SERVO1 = 0;
const int SERVO2 = 1;
const int SERVO3 = 2;

void setAngle(int ch, int angle) {
  if (angle < 0) angle = 0;
  if (angle > 180) angle = 180;
  int us = SERVO_MIN_US + (long)(angle) * (SERVO_MAX_US - SERVO_MIN_US) / 180;
  pwm.writeMicroseconds(ch, us);
}

void setup() {
  Wire.begin();
  pwm.begin();
  // Many breakout boards use a 25–27 MHz osc; 27 MHz helps hit true 50 Hz
  pwm.setOscillatorFrequency(27000000);
  pwm.setPWMFreq(SERVO_FREQ);
  delay(10);

  // Center on boot
  setAngle(SERVO1, 90);
  setAngle(SERVO2, 90);
  setAngle(SERVO3, 90);
  delay(500);
}

void loop() {
  
  
}
