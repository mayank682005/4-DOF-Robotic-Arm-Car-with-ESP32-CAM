# 4-DOF Robotic Arm Car with Live Camera

A Wi-Fi controlled robot car with a 4-DOF robotic arm and gripper. An **ESP32-CAM** streams live video and serves a mobile-friendly control page. An **Arduino Nano** receives commands over UART and drives four DC motors (through an L298N) and five servos.

Built during my first semester of B.Tech as a hands-on embedded systems project.

> **Project status:** The original source code and photos were lost, so the firmware in this repository is a reconstruction of the original design. Pin assignments and the command protocol below match the code in this repo. Please see [Known limitations](#known-limitations) and [Future improvements](#future-improvements).

## Features

- Live MJPEG video stream from the ESP32-CAM
- Browser-based control UI (works on a phone, no app needed)
- Drive control: forward, backward, spin left/right, stop, adjustable speed
- Five-servo arm control: base rotation, shoulder, elbow, wrist, gripper
- Per-joint angle limits to protect the arm mechanically
- Drive failsafe: the car stops automatically if commands stop arriving
- Simple line-based UART protocol between the two boards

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
   ^                    |                            |
   |<---- MJPEG video --+                            +--> 5 servos (arm + gripper)
```

The ESP32-CAM serves the control page on port 80 and the video stream on port 81. Button presses and slider moves in the browser become HTTP requests; the ESP32-CAM converts them into short text commands and forwards them to the Nano.

## Wiring

### Motors

Two motors are wired in parallel on each L298N output channel:

- `OUT1` / `OUT2`: two motors on the left side
- `OUT3` / `OUT4`: two motors on the right side

Forward, backward and turning (spin in place) are produced by changing each side's direction.

### Arduino Nano pin map

| Function | Nano pin |
|---|---|
| L298N `ENA` (left speed, PWM) | D5 |
| L298N `IN1` / `IN2` | D4 / D7 |
| L298N `ENB` (right speed, PWM) | D6 |
| L298N `IN3` / `IN4` | D8 / D12 |
| Servo 0: base rotation | D3 |
| Servo 1: shoulder | D9 |
| Servo 2: elbow | D10 |
| Servo 3: wrist | D11 |
| Servo 4: gripper | A0 |
| SoftwareSerial RX (from ESP32-CAM) | D2 |
| SoftwareSerial TX (to ESP32-CAM) | D13 |

### ESP32-CAM to Nano link

| ESP32-CAM | Arduino Nano |
|---|---|
| GPIO14 (TX) | D2 (RX) |
| GPIO15 (RX) | D13 (TX), through a voltage divider |
| GND | GND |

The ESP32 is a 3.3 V device and the Nano is 5 V. Use a divider (or level shifter) on the Nano-TX to ESP32-RX line. The current firmware only sends data from ESP32 to Nano, so that line is optional. A common ground is required.

### Power

- 4 x 18650 Li-ion cells in series (4S): 14.8 V nominal, 16.8 V fully charged
- A buck-boost converter regulates the required voltage

Notes:

- Power the servos from the regulated supply, **not** from the Nano's 5 V pin. Servo stall current will brown out the Nano.
- With a 4S pack, check the L298N 5 V regulator jumper settings for your input voltage.
- Add a protection circuit/BMS for the pack and never charge it unattended.

## Software

### Requirements

- Arduino IDE with the **ESP32 board package** (board: *AI Thinker ESP32-CAM*, PSRAM enabled)
- Libraries: `Servo`, `SoftwareSerial` (bundled with the Arduino IDE)

### Repository layout (suggested)

```
.
├── esp32cam/
│   └── esp32cam.ino      # Wi-Fi, camera stream, web UI, UART forwarding
├── nano/
│   └── nano.ino          # Motor + servo controller
└── README.md
```

### Setup

1. Open the ESP32-CAM sketch and set your Wi-Fi credentials:
   ```cpp
   const char *WIFI_SSID = "YOUR_WIFI_NAME";
   const char *WIFI_PASS = "YOUR_WIFI_PASSWORD";
   ```
2. Flash the ESP32-CAM (using an FTDI adapter or an ESP32-CAM programmer board; tie `IO0` to `GND` while uploading, then release and reset).
3. Flash the Arduino Nano sketch.
4. Wire the boards as described above and power the car.
5. Open the Serial Monitor on the ESP32-CAM at 115200 baud to read its IP address.
6. Browse to `http://<esp32-ip>/` from a phone or laptop on the same network.

## Usage

- **Drive pad:** hold an arrow to move; release to stop. The page re-sends the command every 200 ms while held.
- **Speed slider:** sets motor PWM (80 to 255).
- **Arm sliders:** move each joint; angles are limited per joint (see below).

| Joint | Index | Range (deg) |
|---|---|---|
| Base rotation | 0 | 0 to 180 |
| Shoulder | 1 | 15 to 165 |
| Elbow | 2 | 0 to 180 |
| Wrist | 3 | 0 to 180 |
| Gripper | 4 | 30 to 150 |

## Communication Protocol

The ESP32-CAM sends newline-terminated ASCII commands to the Nano at 9600 baud, 8N1:

| Command | Meaning |
|---|---|
| `F` | Forward |
| `B` | Backward |
| `L` | Spin left |
| `R` | Spin right |
| `S` | Stop |
| `V<0-255>` | Set drive speed, e.g. `V200` |
| `A<joint>,<angle>` | Set servo angle, e.g. `A2,120` |

### HTTP endpoints (ESP32-CAM)

| Endpoint | Description |
|---|---|
| `GET /` | Control web page |
| `GET /cmd?c=F\|B\|L\|R\|S` | Drive command |
| `GET /speed?v=80..255` | Drive speed |
| `GET /arm?j=0..4&a=0..180` | Set a servo angle |
| `GET :81/stream` | MJPEG video stream |

### Safety behavior

If the Nano receives no drive command for 600 ms, it stops the motors. This protects against lost Wi-Fi or a closed browser tab. Arm joint angles are clamped to the limits above on the Nano.

## Known limitations

- The firmware is reconstructed; original code, photos and test results were lost.
- No authentication on the web interface: anyone on the same network can control the car.
- Drive is open-loop (no encoders), so straight-line driving depends on motor matching.
- No battery voltage monitoring.
- Video resolution is kept at QVGA to keep the stream responsive.

## Future improvements

- Re-validate and document the reconstructed firmware on the hardware
- Improved web UI
- Obstacle avoidance
- Battery voltage monitoring
- More reliable wireless communication
- Schematic and PCB documentation

## Photos

_Add photos of the build here._

## License

Add a license of your choice (for example MIT) before publishing.
