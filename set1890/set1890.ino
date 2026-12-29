#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pca1 = Adafruit_PWMServoDriver(0x40);  // PCA9685 #1
Adafruit_PWMServoDriver pca2 = Adafruit_PWMServoDriver(0x41);  // PCA9685 #2

// Servo pulse parameters (calibrate if needed)
#define SERVOMIN 150   // PWM value for 0°
#define SERVOMAX 600   // PWM value for 180°

#define NUM_LEGS        6
#define SERVOS_PER_LEG  3

// Safe angle range for your request
#define ANGLE_MIN_SAFE  40
#define ANGLE_MAX_SAFE  150

// Joint indices inside each leg
#define HIP_JOINT       0   // swings leg forward/back
#define MID_JOINT       1   // lifts leg (like shoulder/femur)
#define KNEE_JOINT      2   // you can use later if needed

// ---------------------------------------------------------
// STARTING ANGLES (your flat / 90°-to-floor stance)
//
// servo  0–8  -> PCA1, channels 0–8
// servo  9–17 -> PCA2, channels 0–8
// ---------------------------------------------------------
int servoAngles[18] = {
  // PCA1 (0x40)
  90,  // servo 0  -> pca1, channel 0  (Leg 0 - HIP)
  90,  // servo 1  -> pca1, channel 1  (Leg 0 - MID)
  90,  // servo 2  -> pca1, channel 2  (Leg 0 - KNEE)

  90,  // servo 3  -> pca1, channel 3  (Leg 1 - HIP)
  70,  // servo 4  -> pca1, channel 4  (Leg 1 - MID)
  50,  // servo 5  -> pca1, channel 5  (Leg 1 - KNEE)

  90,  // servo 6  -> pca1, channel 6  (Leg 2 - HIP)
  70,  // servo 7  -> pca1, channel 7  (Leg 2 - MID)
  90,  // servo 8  -> pca1, channel 8  (Leg 2 - KNEE)

  // PCA2 (0x41)
  90,  // servo 9  -> pca2, channel 0  (Leg 3 - HIP)
  90,  // servo 10 -> pca2, channel 1  (Leg 3 - MID)
  110, // servo 11 -> pca2, channel 2  (Leg 3 - KNEE)

  90,  // servo 12 -> pca2, channel 3  (Leg 4 - HIP)
  90,  // servo 13 -> pca2, channel 4  (Leg 4 - MID)
  113, // servo 14 -> pca2, channel 5  (Leg 4 - KNEE)

  90,  // servo 15 -> pca2, channel 6  (Leg 5 - HIP)
  90,  // servo 16 -> pca2, channel 7  (Leg 5 - MID)
  110  // servo 17 -> pca2, channel 8  (Leg 5 - KNEE)
};

// Neutral angles per joint (filled from servoAngles in setup)
int neutralHip[NUM_LEGS];
int neutralMid[NUM_LEGS];
int neutralKnee[NUM_LEGS];

// Gait parameters
int hipSwing   = 20;  // +/- from neutral for forward/back swing
int midLift    = 15;  // how much to lift leg when stepping
int stepDelay  = 12;  // ms between small angle steps (controls speed)

// Tripod leg sets: indices 0–5 correspond to 6 legs
int tripodA[3] = {0, 2, 4};
int tripodB[3] = {1, 3, 5};

// ---------------------------------------------------------
// Angle helpers
// ---------------------------------------------------------
int angleToPulse(int angle) {
  angle = constrain(angle, 0, 180);
  return map(angle, 0, 180, SERVOMIN, SERVOMAX);
}

// Helper: global servo index 0–17
void setServo(int servoIndex, int angle) {
  angle = constrain(angle, ANGLE_MIN_SAFE, ANGLE_MAX_SAFE);
  int pulse = angleToPulse(angle);

  if (servoIndex >= 0 && servoIndex < 9) {
    int channel = servoIndex;       // PCA1
    pca1.setPWM(channel, 0, pulse);
  } else if (servoIndex >= 9 && servoIndex < 18) {
    int channel = servoIndex - 9;   // PCA2
    pca2.setPWM(channel, 0, pulse);
  }

  servoAngles[servoIndex] = angle;
}

// Map leg + joint -> global servo index
int legServoIndex(int leg, int joint) {
  return leg * SERVOS_PER_LEG + joint;  // 0..17
}

void setJointAngle(int leg, int joint, int angle) {
  int idx = legServoIndex(leg, joint);
  setServo(idx, angle);
}

// Smoothly move a joint to target (somewhat slow)
void moveJointSmooth(int leg, int joint, int targetAngle, int stepDelayMs) {
  int idx = legServoIndex(leg, joint);
  targetAngle = constrain(targetAngle, ANGLE_MIN_SAFE, ANGLE_MAX_SAFE);

  int current = servoAngles[idx];
  if (current == targetAngle) return;

  int stepDir  = (targetAngle > current) ? 1 : -1;
  int steps    = abs(targetAngle - current);

  for (int i = 0; i < steps; i++) {
    current += stepDir;
    setServo(idx, current);
    delay(stepDelayMs);
  }
}

// ---------------------------------------------------------
// Gait phases
// ---------------------------------------------------------

void liftTripod(int tripod[3]) {
  for (int i = 0; i < 3; i++) {
    int leg = tripod[i];
    int targetMid = neutralMid[leg] - midLift; // adjust sign if it moves wrong way
    moveJointSmooth(leg, MID_JOINT, targetMid, stepDelay);
  }
}

void lowerTripod(int tripod[3]) {
  for (int i = 0; i < 3; i++) {
    int leg = tripod[i];
    moveJointSmooth(leg, MID_JOINT, neutralMid[leg], stepDelay);
  }
}

void swingHipsForward(int tripod[3]) {
  for (int i = 0; i < 3; i++) {
    int leg = tripod[i];
    int targetHip = neutralHip[leg] + hipSwing; // forward
    moveJointSmooth(leg, HIP_JOINT, targetHip, stepDelay);
  }
}

void swingHipsBackward(int tripod[3]) {
  for (int i = 0; i < 3; i++) {
    int leg = tripod[i];
    int targetHip = neutralHip[leg] - hipSwing; // backward
    moveJointSmooth(leg, HIP_JOINT, targetHip, stepDelay);
  }
}

// One full forward step using tripod gait
void gaitStepForward() {
  // Phase 1: lift tripod A
  liftTripod(tripodA);
  delay(80);

  // Phase 2: swing tripod A forward, tripod B backward
  swingHipsForward(tripodA);
  swingHipsBackward(tripodB);
  delay(80);

  // Phase 3: lower tripod A
  lowerTripod(tripodA);
  delay(120);

  // Phase 4: lift tripod B
  liftTripod(tripodB);
  delay(80);

  // Phase 5: swing tripod B forward, tripod A backward
  swingHipsForward(tripodB);
  swingHipsBackward(tripodA);
  delay(80);

  // Phase 6: lower tripod B
  lowerTripod(tripodB);
  delay(120);
}

// ---------------------------------------------------------
// SETUP / LOOP
// ---------------------------------------------------------
void setup() {
  Serial.begin(9600);
  Serial.println("Initializing both PCA9685 boards...");

  pca1.begin();
  pca2.begin();

  pca1.setPWMFreq(50);  // 50 Hz for standard servos
  pca2.setPWMFreq(50);

  delay(10);

  // Move to your starting "flat" pose
  for (int i = 0; i < 18; i++) {
    setServo(i, servoAngles[i]);
    delay(50);
  }

  // Store neutral joint angles per leg from the starting pose
  for (int leg = 0; leg < NUM_LEGS; leg++) {
    int base = leg * SERVOS_PER_LEG;
    neutralHip[leg]  = servoAngles[base + HIP_JOINT];
    neutralMid[leg]  = servoAngles[base + MID_JOINT];
    neutralKnee[leg] = servoAngles[base + KNEE_JOINT];
  }

  Serial.println("Hexapod in neutral stance. Starting gait in loop...");
}

void loop() {
  gaitStepForward();   // simple slow walking gait
}
