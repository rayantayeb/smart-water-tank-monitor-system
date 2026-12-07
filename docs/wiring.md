# Wiring and circuit notes

## Connections

```text
Arduino Uno
  A4 (SDA) --------------------- OLED SDA
  A5 (SCL) --------------------- OLED SCL
  GND -------------------------- OLED GND
  3.3V ------------------------- OLED VCC (only for compatible modules)

  D9 --------------------------- HC-SR04 TRIG
  D10 -------------------------- HC-SR04 ECHO
  5V --------------------------- HC-SR04 VCC
  GND -------------------------- HC-SR04 GND

  D2 --- resistor 220-330R --- (+) green LED #1 (-) --- GND
  D3 --- resistor 220-330R --- (+) green LED #2 (-) --- GND
  D4 --- resistor 220-330R --- (+) red LED      (-) --- GND
```

## Mini breadboard

On a typical 170-point mini breadboard, **each group of five holes** is connected internally. Different groups are separate, as are the two sides of the central gap. This board has no automatic long power rails.

Each LED needs its **own** resistor and signal pin. Its negative leg (cathode) goes to GND. The three cathodes may share a GND connection using jumpers.

## Water level calculation

- **Empty distance:** distance from ultrasonic sensor to bottom/empty reference.
- **Full distance:** distance to water surface at the selected full reference.

```text
percent = 100 * (empty_distance - measured_distance)
              / (empty_distance - full_distance)
```

The program clamps the result to 0–100%. Its 500 mL figure is only an estimate from the height percentage; cup taper and curved bottoms affect volume accuracy.

## Limitations and safety

HC-SR04 is **not waterproof** and may report wall echoes in a narrow cup. Align it straight down and keep it away from water, foam, splashes and steam. Do not test it over a hot drink.

OLED modules differ: check supply voltage and I2C logic ratings. The prototype powered its OLED from 3.3 V, but a 3.3 V-only OLED connected to 5 V SDA/SCL can require a level shifter. Remove USB power before rewiring.
