# Hexapod Walking Robot

A six-legged robot with three servos per leg and a 3D-printed chassis. It walks with a tripod gait: three legs lift and swing while the other three support it.

![Hexapod](images/hexapod.jpg)

![Hexapod parts](images/hex1.jpg)

![Hexapod parts, second view](images/hex3.jpg)

## Code
- `set1890/`: main walking code, with a starting angle for each of the 18 servos
- `tests/testgait/`: earlier gait test
- `tests/leg1Updown/`, `tests/leg/`: leg movement and servo centering tests

## Hardware
ESP32-S3, 18x MG996 servos, 2x PCA9685 servo drivers, 18650 batteries, XL4016E1 buck converter

| Driver | I2C address | Legs |
|---|---|---|
| PCA9685 #1 | 0x40 | 0, 1, 2 |
| PCA9685 #2 | 0x41 | 3, 4, 5 |

On each driver, channels go hip, middle, knee for each leg in order.

## Setup
1. Install the Adafruit PWM Servo Driver library.
2. Adjust the starting angles in `servoAngles` so the robot stands level.
3. Prop the robot up for the first run. It starts walking right after it powers on.

Part of [my portfolio](https://marshyb01.github.io/).
