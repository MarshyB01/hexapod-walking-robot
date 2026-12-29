#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

// I2C addresses
#define PCA9685_ADDRESS_01 0x40
#define PCA9685_ADDRESS_02 0x41
#define PWM_FREQUENCY 50

// Servo pulse limits
#define SERVOMIN 150  
#define SERVOMAX 600  
#define ANGLE_MIN 20
#define ANGLE_MAX 160
#define ANGLE_CENTER 90

// Gait angles
#define HIP_FORWARD_DEG 130
#define HIP_BACKWARD_DEG 50
#define KNEE_UP_DEG 140
#define KNEE_DOWN_DEG 90

// Motion speed (bigger = slower)
#define STEP_DELAY 25  // 25 ms per step = very slow
#define STEP_SIZE   1  // move in 1-degree increments

Adafruit_PWMServoDriver pwm1 = Adafruit_PWMServoDriver(PCA9685_ADDRESS_01);
Adafruit_PWMServoDriver pwm2 = Adafruit_PWMServoDriver(PCA9685_ADDRESS_02);

// Track current servo angles (18 servos)
int currentAngle[18];

void setup() {
  Serial.begin(9600);

  pwm1.begin();
  pwm1.setPWMFreq(PWM_FREQUENCY);

  pwm2.begin();
  pwm2.setPWMFreq(PWM_FREQUENCY);

  standbyPosition();
  delay(1000);
}

void loop() {
  unsigned long startTime = millis();
  while (millis() - startTime < 10000) {
    walkForwardGait();
  }
  standbyPosition();
  while (true);
}

// Convert angle to pulse
void setServoAngle(Adafruit_PWMServoDriver& pwm, uint8_t channel, int angle) {
  angle = constrain(angle, ANGLE_MIN, ANGLE_MAX);
  int pulse = map(angle, 0, 180, SERVOMIN, SERVOMAX);
  pwm.setPWM(channel, 0, pulse);
}

// Smooth stepping function
void slowMoveServo(Adafruit_PWMServoDriver& pwm, uint8_t index, uint8_t channel, int targetAngle) {
  int startAngle = currentAngle[index];
  int step = (targetAngle > startAngle) ? STEP_SIZE : -STEP_SIZE;

  for (int pos = startAngle; pos != targetAngle; pos += step) {
    setServoAngle(pwm, channel, pos);
    currentAngle[index] = pos;
    delay(STEP_DELAY);
  }
}

// Set all servos to 90 degrees slowly
void standbyPosition() {
  for (uint8_t i = 0; i < 9; i++) {
    slowMoveServo(pwm1, i, i, ANGLE_CENTER);
    slowMoveServo(pwm2, i + 9, i, ANGLE_CENTER);
  }
  delay(300);
}

// Move Group 1 legs
void moveGroup1(int hipAngle, int kneeAngle) {
  slowMoveServo(pwm1, 0, 0, hipAngle);
  slowMoveServo(pwm1, 1, 1, kneeAngle);

  slowMoveServo(pwm1, 6, 6, hipAngle);
  slowMoveServo(pwm1, 7, 7, kneeAngle);

  slowMoveServo(pwm2, 12, 3, hipAngle);
  slowMoveServo(pwm2, 13, 4, kneeAngle);
}

// Move Group 2 legs
void moveGroup2(int hipAngle, int kneeAngle) {
  slowMoveServo(pwm1, 3, 3, hipAngle);
  slowMoveServo(pwm1, 4, 4, kneeAngle);

  slowMoveServo(pwm2, 9, 0, hipAngle);
  slowMoveServo(pwm2, 10, 1, kneeAngle);

  slowMoveServo(pwm2, 15, 6, hipAngle);
  slowMoveServo(pwm2, 16, 7, kneeAngle);
}

// Gait handler
void walkForwardGait() {
  moveGroup1(HIP_BACKWARD_DEG, KNEE_DOWN_DEG);
  moveGroup2(HIP_FORWARD_DEG, KNEE_UP_DEG);

  delay(150); // still slow because servos move slowly

  moveGroup1(HIP_FORWARD_DEG, KNEE_UP_DEG);
  moveGroup2(HIP_BACKWARD_DEG, KNEE_DOWN_DEG);

  delay(150);
}
