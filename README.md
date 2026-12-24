# Pipe Inspection Robot

Robot that detects when it is inside a pipe, drives through it and backs away from obstacles.

**Board:** ESP32 Dev Module

## Photos

![Pipe Inspection Robot photo](images/photo.png)

## Circuit diagram

![Pipe Inspection Robot circuit diagram](images/circuit.png)

## How it works

- The top ultrasonic sensor detects the pipe roof, using a diameter set on the web page.
- After 5 seconds inside the pipe it moves forward. Outside the pipe it stops.
- If the front sensor sees something closer than 10 cm, it reverses.
- Manual driving is also available.

## Wiring

| Part | Part pin | GPIO |
|---|---|---|
| L293D | IN1 | 21 |
| L293D | IN2 | 19 |
| L293D | IN3 | 23 |
| L293D | IN4 | 22 |
| Front ultrasonic sensor | TRIG | 26 |
| Front ultrasonic sensor | ECHO | 13 |
| Top ultrasonic sensor | TRIG | 14 |
| Top ultrasonic sensor | ECHO | 27 |

Also connect power and ground for every part.

## Libraries

Use the esp32 board package by Espressif, version 3.x.

Install these from the Arduino Library Manager:

- ESP Async WebServer (ESP32Async)
- Async TCP (ESP32Async)

## Setup

1. Open [`pipe-inspection-robot.ino`](pipe-inspection-robot.ino) in the Arduino IDE and choose the board.
2. Replace these values in the code with your own:
   - `CHANGE_ME_1234` (the password for the network this device makes, at least 8 characters)
3. Upload the sketch and open the Serial Monitor to check that it starts.
