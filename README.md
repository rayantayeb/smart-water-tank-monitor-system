# Smart Water Tank Level Monitoring System 💧

An Arduino Uno mini-project that monitors water level using an **HC-SR04 ultrasonic sensor**, displays the reading and an animated tank on an **SSD1306 0.96-inch OLED**, and indicates status with **two green LEDs and one red LED**.

> **Status:** The breadboard prototype was tested with an OLED, ultrasonic sensor and LEDs. The newly prepared 500 mL mug calibration firmware still requires testing and calibration on the actual container.

## Features

- Water level percentage and distance reading
- Animated water tank, moving waves and bubbles on a 128×64 OLED
- Approximate remaining milliliters for a 500 mL container
- Smoothed readings and hysteresis to reduce LED switching
- **High (>60%)**: first green LED stays on (D2)
- **Medium (31–60%)**: second green LED blinks slowly (D3)
- **Low (0–30%)**: red LED blinks quickly (D4)
- Sensor error display and all LEDs blinking on a persistent lost echo
- Serial Monitor empty/full calibration, saved to Arduino EEPROM

## Components

| Component | Quantity |
|---|---:|
| Arduino Uno | 1 |
| HC-SR04 ultrasonic distance sensor | 1 |
| 0.96" SSD1306 I2C OLED (128×64) | 1 |
| Green LEDs | 2 |
| Red LED | 1 |
| 220–330 Ω current-limiting resistors | 3 |
| Mini breadboard | 1 |
| Jumper wires and USB data cable | As needed |
| Water container or 500 mL mug | 1 |

A buzzer is not used. An LCD1602 was tested previously but replaced with the brighter OLED.

## Wiring

| Component | Arduino Uno |
|---|---|
| OLED SDA | A4 |
| OLED SCL | A5 |
| OLED GND | GND |
| OLED VCC | 3.3V in the prototype (verify module ratings!) |
| HC-SR04 TRIG | D9 |
| HC-SR04 ECHO | D10 |
| HC-SR04 VCC / GND | 5V / GND |
| Green LED #1 (with resistor) | D2 → LED anode (+) |
| Green LED #2 (with resistor) | D3 → LED anode (+) |
| Red LED (with resistor) | D4 → LED anode (+) |
| All LED cathodes (−) | Common GND |

**OLED safety:** Some OLED modules are 3.3 V-only, including their I2C signals. Supplying 3.3 V does not make 5 V I2C signals safe; confirm the module specification and use an I2C level shifter where needed.

See [docs/wiring.md](docs/wiring.md) for details.

## Software and upload

Install **Adafruit SSD1306** and **Adafruit GFX Library** from Arduino IDE Library Manager; `Wire.h` and `EEPROM.h` ship with the Arduino core.

1. Disconnect USB before changing wiring, then check every connection and LED series resistor.
2. Open [firmware/SmartWaterMonitor/SmartWaterMonitor.ino](firmware/SmartWaterMonitor/SmartWaterMonitor.ino) in Arduino IDE.
3. Select **Arduino Uno** and its correct USB port.
4. Upload, then open **Serial Monitor at 9600 baud**.

## Calibrate for the 500 mL Storm mug

This ultrasonic sensor measures **distance, not volume**. Keep the sensor fixed above the cup, facing downward, clear of the water and away from steam.

1. With the cup **empty**, wait for a stable reading and send `E` in Serial Monitor. Expected: `EMPTY captured`.
2. Fill with **cool water** to the chosen full reference, keeping at least a few centimeters of clearance. Wait for a stable reading and send `F`. Expected: `CALIBRATION SAVED to EEPROM`.
3. Empty/refill and compare the displayed percentage; the calibration persists after restart.

The meter's `mL` value is only an **estimate** using `500 × percentage / 100`. Nonuniform cup shape and ultrasonic reflections can cause large errors. The narrow Storm mug may be too small for reliable HC-SR04 readings; verify experimentally. Do not place electronics over hot drinks.

## Repository layout

```text
.
├── README.md
├── firmware/SmartWaterMonitor/SmartWaterMonitor.ino
├── docs/wiring.md
├── examples/LEDTest/LEDTest.ino
└── examples/I2CScanner/I2CScanner.ino
```

## Safety

Disconnect power when wiring, use one current-limiting resistor per LED, keep Arduino/USB away from water, and secure the non-waterproof HC-SR04 against falling into the mug.
