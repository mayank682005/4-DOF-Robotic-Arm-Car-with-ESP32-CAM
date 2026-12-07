# 4-DOF Robotic Arm Car with ESP32-CAM

An IoT-enabled robotic vehicle with a 4-degree-of-freedom arm, browser-based wireless control and live video streaming from an ESP32-CAM.

![Category](https://img.shields.io/badge/category-Robotics%20%7C%20Embedded%20%7C%20IoT-0d6b5e)
![MCU](https://img.shields.io/badge/MCU-Arduino%20Nano%20%2B%20ESP32--CAM-blue)
![Language](https://img.shields.io/badge/language-Arduino%20C%2B%2B-informational)

## Project Status and Documentation Note

This project was originally built during the first semester of my B.Tech program.

- The **original source code and project photographs are lost** (phone factory reset).
- The **original ESP32-CAM to Arduino Nano communication protocol is undocumented** and has not been recovered.
- The hardware description, architecture and working principle below are written **from my recollection** of the original build.
- The firmware in [`nano_arm_car/`](nano_arm_car/) and [`esp32cam_web/`](esp32cam_web/) is **new reconstructed code** written later. It is **not** the original firmware, and it has a protocol designed from scratch. No test results are presented here, because none were recorded.

## Features

- Wireless robotic vehicle operation
- Live video streaming with ESP32-CAM
- Browser-based control interface (drive pad, speed slider, arm sliders)
- 4-DOF robotic arm plus gripper (5 servo motors)
- Four-wheel drive using an L298N motor driver
- Powered by a rechargeable 4S 18650 Li-ion pack

## Hardware

| Component | Qty | Purpose |
|---|---|---|
| Arduino Nano | 1 | Motor and servo controller |
| ESP32-CAM | 1 | Camera streaming and web interface |
| L298N motor driver | 1 | DC motor control |
| DC gear motors | 4 | Vehicle movement |
| Servo motors | 5 | 4 arm joints + gripper |
| 18650 Li-ion cells | 4 | Battery pack (4S) |
| Buck-boost converter | 1 | Power regulation |
| Robotic arm structure | 1 | Mechanical arm assembly |

## System Architecture

```
 Browser  --Wi-Fi-->  ESP32-CAM  --UART 9600-->  Arduino Nano --> L298N --> 4 DC motors
   ^                      |                           |
   |<---- MJPEG video ----+                           +--> 5 servos (arm + gripper)
```

1. **Camera and web module (ESP32-CAM):** captures video, serves the control page and the video stream, and forwards commands to the Nano.
2. **Motor and arm module (Arduino Nano):** parses commands, drives the L298N and generates servo PWM.

### Motor driver configuration

Two motors are wired in parallel on each L298N output channel:

- `OUT1` / `OUT2`: two motors on the left side
- `OUT3` / `OUT4`: two motors on the right side

Forward, backward and turning (spin in place) are produced by changing each side's direction.

### Robotic arm

Five servos: four for the arm's degrees of freedom and one for the gripper. All are controlled by the Arduino Nano.

### Power supply

- 4 x 18650 Li-ion cells in series (4S): 14.8 V nominal, 16.8 V fully charged
- A buck-boost converter regulates the required voltage

> Power the servos from the regulated converter output, not from the Nano's 5V pin, and tie all grounds together.

## Working Principle

1. The user opens the vehicle's web page.
2. The ESP32-CAM streams live video into the page.
3. The user drives the car and moves the arm with the page controls.
4. The ESP32-CAM sends commands to the Arduino Nano over the serial link.
5. The Nano generates servo control signals for the arm.
6. The Nano drives the L298N for vehicle movement.
7. The vehicle and arm perform the requested motion.

## Reconstructed Firmware

### Serial protocol (reconstruction)

Text lines at 9600 baud, newline-terminated:

| Command | Meaning |
|---|---|
| `F` `B` `L` `R` `S` | Forward, backward, left, right, stop |
| `V<0-255>` | Set drive speed (PWM) |
| `A<joint>,<angle>` | Set a servo: joint 0-3 = arm, 4 = gripper; angle 0-180 |

The Nano stops the motors if no drive command arrives for 600 ms, so the page re-sends the command while a button is held.

### Wiring

| Signal | Connection |
|---|---|
| L298N `ENA`, `IN1`, `IN2` (left pair) | Nano D5, D4, D7 |
| L298N `ENB`, `IN3`, `IN4` (right pair) | Nano D6, D8, D12 |
| Servos (joint 0-3, gripper) | Nano D3, D9, D10, D11, A0 |
| ESP32-CAM GPIO14 (TX) | Nano D2 (RX) |
| Grounds | Common GND across all modules |

The Nano's TX is not connected, so no level shifter is needed on the serial link.

### Build and flash

1. Install the Arduino IDE with the ESP32 board package (Arduino-ESP32 core).
2. **Nano:** open `nano_arm_car/nano_arm_car.ino`, select *Arduino Nano*, upload. Libraries used: `Servo`, `SoftwareSerial` (both bundled).
3. **ESP32-CAM:** open `esp32cam_web/esp32cam_web.ino`, set `WIFI_SSID` and `WIFI_PASS`, select *AI Thinker ESP32-CAM*, upload (GPIO0 to GND while flashing).
4. Open the Serial Monitor on the ESP32-CAM at 115200 baud to read its IP address.
5. Browse to `http://<ip>/`. The video stream is served at `http://<ip>:81/stream`.

### Before first power-up

- Tune `SERVO_MIN`, `SERVO_MAX` and the rest angles in the Nano sketch to your arm so no joint is driven into its mechanical stops.
- Test with the wheels off the ground.

## Learning Outcomes

- Arduino embedded programming
- ESP32-CAM integration
- Wireless communication and web interfaces
- DC motor interfacing and motor-driver operation
- Servo control and robotic arm mechanisms
- Li-ion battery power systems
- Integrating multiple embedded hardware modules

## Future Improvements

- [ ] Hardware-verify and document the reconstructed firmware
- [ ] Improve the web control interface
- [ ] Add obstacle detection and avoidance
- [ ] Add battery voltage monitoring
- [ ] Improve wireless communication reliability
- [ ] Add a detailed circuit schematic and PCB documentation

## Repository Layout

```
arm_car/
├── README.md
├── nano_arm_car/nano_arm_car.ino      # Arduino Nano firmware (reconstructed)
└── esp32cam_web/esp32cam_web.ino      # ESP32-CAM web UI + stream (reconstructed)
```

---

**Category:** Robotics | Embedded Systems | IoT
**Microcontrollers:** Arduino Nano, ESP32-CAM
**Language:** Embedded C/C++
**Motor driver:** L298N
