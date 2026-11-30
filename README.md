# D1 Mini Biped Robot

Arduino software for a Wemos D1 mini (ESP8266) robot with biped and wheel modes. The robot receives commands from RoboLink over Wi-Fi and uses them to control its movement.

## Features
- Biped and wheel movement
- Mode transformation
- Servo and wheel control
- Dance sequence and LED blinking
- UDP command reception

## Requirements
- Arduino IDE
- ESP8266 Arduino Core
- ServoEasing library

## Installation
1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. Install the [ESP8266 Arduino Core](https://github.com/esp8266/Arduino).
3. Install [ServoEasing](https://github.com/ArminJo/ServoEasing) through the Arduino IDE Library Manager.
4. Download or clone this repository.
5. Open `D1miniBipedRobotv2.ino` in Arduino IDE.
6. Select the Wemos D1 mini board and the correct port, then upload the sketch.

## Libraries & Boards Manager
See [`Requirements.txt`](Requirements.txt) for library links and installation resources.
