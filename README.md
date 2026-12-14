# Radar-senspr-using-esp32
ESP32 180° ultrasonic security radar with servo scanning and real-time LCD, LED, and buzzer alerts.
# Ultrasonic Radar (ESP32 + HC-SR04)

A mini radar built on an ESP32 DevKit V1. An HC-SR04 ultrasonic sensor, turned by a servo, measures the distance to objects. A 16x2 LCD shows the angle and distance. A red LED and a buzzer warn when something is closer than 100 cm, and a green LED shows the area is clear. A push button starts and stops the radar.

## What it does

| Situation | Result |
| --- | --- |
| Power-up | The radar starts OFF. The LCD shows "Radar OFF / Press to start". |
| Button pressed | The radar toggles ON or OFF. |
| ON | The servo sweeps from 15° to 165° and back in 5° steps. At each step the sensor measures distance. |
| Nothing detected, or object 100 cm or farther | Green LED on, buzzer silent. |
| Object closer than 100 cm | Red LED on and a short beep per reading. |
| Object closer than 30 cm | The LCD adds a `!` after the distance. |
| Closer than 10 cm or farther than 200 cm | Treated as "no object". |

## Hardware

- ESP32 DevKit V1 (30-pin)
- HC-SR04 ultrasonic sensor
- 16x2 character LCD (parallel, no I2C backpack)
- 10 kΩ potentiometer (LCD contrast)
- Servo motor (SG90 or similar)
- 1 green LED, 1 red LED
- Passive buzzer
- Push button
- Resistors: 2 × 1 kΩ and 2 kΩ (echo voltage divider), 3 × 220 Ω (two LEDs and the LCD backlight)
- Breadboard and jumper wires
- Transistor (2n2222/BC547)

## Pinout

| ESP32 pin | Connected to |
| --- | --- |
| D5 | HC-SR04 TRIG |
| D18 | HC-SR04 ECHO, through the divider below |
| D23 | LCD RS (pin 4) |
| D22 | LCD E (pin 6) |
| D21 | LCD D4 (pin 11) |
| D19 | LCD D5 (pin 12) |
| D4 | LCD D6 (pin 13) |
| D27 | LCD D7 (pin 14) |
| D26 | Servo signal |
| D25 | Green LED, through 220 Ω |
| D33 | Red LED, through 220 Ω |
| D32 | Buzzer + |
| D14 | Button (other leg to GND) |
| VIN (5V) | HC-SR04 VCC, LCD pin 2, potentiometer, servo VCC, LCD pin 15 (through 220 Ω) |
| GND | Every ground |

**Echo divider.** The sensor's ECHO pin outputs 5 V but ESP32 pins tolerate 3.3 V. Wire it as `ECHO → 1 kΩ → junction → 2 kΩ → GND` and connect the junction to D18.

**LCD.** Pin 1 → GND, pin 2 → 5 V, pin 3 (V0) → potentiometer middle pin, pin 5 (RW) → GND, pin 16 → GND, pins 7 to 10 not connected. The potentiometer's outer pins go to 5 V and GND.

**Servo power.** If the ESP32 restarts when the servo moves, power the servo from a separate 5 V supply and join its GND to the ESP32 GND.

Pin positions on other ESP32 boards may differ. Go by the labels printed on your board.

## Software setup

1. Install the Arduino IDE and the **ESP32 board package**. Select the board **DOIT ESP32 DEVKIT V1**.
2. Install the **ESP32Servo** library from the Library Manager. The `LiquidCrystal` library is built in.
3. Open one of the sketches in `firmware/` and upload it.

## Sketches

| Folder | Use it when |
| --- | --- |
| `firmware/ultrasonic_radar_final` | You want to run the complete radar system. It prints `angle,distance` to the Serial Monitor (115200 baud). |
| `firmware/lcd_test` | You only want to test the LCD wiring and contrast. |

Settings at the top of the radar sketch: `LED_SWITCH_CM` (100), `ALERT_CM` (30), `MAX_RANGE_CM` (200), `MIN_RANGE_CM` (10), `BEEP_MS` (60), `USE_SERVO` (1), and `radarEnabled` (start OFF).

