# Smart Air Quality Monitor

A low-cost indoor air quality monitor built with an **Arduino UNO**, an **MQ-135 gas sensor** and a **DHT11 temperature/humidity sensor**. It shows air quality as a simple traffic light: 🟢 green, 🟡 yellow, 🔴 red.

> Built as the Formative Assessment 02 project for *Applied Chemistry in Smart Materials (25CHI12A)* at SJB Institute of Technology, Bengaluru.

<!-- Add a photo of the working prototype here, e.g. ![Prototype](docs/prototype.jpg) -->

---

## 1. Why

People spend most of their time indoors, yet nobody measures the air there. Cooking fumes, cleaning liquids, alcohol-based hand sanitizers, incense smoke and exhaled CO₂ build up quietly when ventilation is poor.

- Your nose adapts to smells within minutes, and some harmful gases have no smell at all.
- Commercial air quality instruments are accurate but expensive.
- A monitor is only useful if anyone can understand it, including children and elderly people. A traffic light needs no training.

This project is a cheap, self-calibrating device that tells you **when to open a window**.

---

## 2. What

The Arduino reads the gas sensor and the temperature/humidity sensor every 2 seconds, then:

1. Converts the MQ-135 output into the sensor resistance `Rs`.
2. Corrects `Rs` for temperature and humidity.
3. Divides it by `R0`, the sensor's own resistance in clean air, which the device measures by itself after warm-up.
4. Lights one LED based on the resulting ratio `Rs/R0`.

| LED | Corrected ratio `Rs/R0` | Meaning |
|-----|-------------------------|---------|
| 🟢 Green | ≥ 0.85 | Good: air is close to the clean-air reference |
| 🟡 Yellow | 0.60 to 0.85 | Moderate: gases are rising, ventilate |
| 🔴 Red | < 0.60 | Poor: high level of gases or smoke, act now |

All raw values are also printed to the Serial Monitor/Plotter for logging.

### Test results

The prototype was tested inside a transparent plastic container, with two runs for each sample (peak values from the first run):

| Test | Result | Highest LED |
|------|--------|-------------|
| Clean air | Ratio stayed at 1.005 to 1.031, no false alerts | 🟢 Green |
| Hand sanitizer vapour | ADC rose from about 60 to 387, ratio fell to 0.105 | 🔴 Red (about 69 s) |
| Incense smoke | Minimum ratio 0.196 | 🔴 Red (about 46 s) |
| Vinegar + baking soda | Minimum ratio about 0.70, mild response | 🟡 Yellow |
| Humid air (RH up to 68 %) | Ratio dipped to about 0.86 to 0.89, no alert | 🟢 Green |

### Known limitations

Being upfront about these is part of the project:

- **Relative indication only.** The MQ-135 is not selective. It cannot tell which gas is present.
- **The `ppm_est` value is not a real CO₂ reading.** It is an empirical index for comparing events and can reach impossible values with alcohol vapour. A true CO₂ reading needs an NDIR sensor.
- **No particulate (PM2.5/PM10) measurement**, and **not a safety alarm** for toxic gases such as carbon monoxide.
- **Baseline drift.** `R0` drifted downward across recalibrations, partly because recalibrating while vapour was still present gives a "dirty" reference.
- **Humidity matters.** It shifted the ratio by 13 to 15 %. The DHT11 (±2 °C, ±5 % RH) limits how well this can be corrected.
- **Slow recovery.** In a closed container, returning to green took from about 30 s to over 3 minutes.

---

## 3. Instructions

### Hardware

| Component | Qty |
|-----------|-----|
| Arduino UNO R3 | 1 |
| MQ-135 gas sensor module | 1 |
| DHT11 temperature/humidity module | 1 |
| LEDs: green, yellow, red | 3 |
| 220 Ω resistors | 3 |
| Breadboard, jumper wires, USB A-B cable | as needed |

### Wiring

| Device | Device pin | Arduino pin |
|--------|-----------|-------------|
| MQ-135 | VCC / GND | 5V / GND |
| MQ-135 | AO | A0 |
| DHT11 | VCC / GND | 5V / GND |
| DHT11 | DATA | D2 |
| Green LED (+ resistor) | Anode / cathode | D8 / GND |
| Yellow LED (+ resistor) | Anode / cathode | D9 / GND |
| Red LED (+ resistor) | Anode / cathode | D10 / GND |

### Software setup

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. Install the **DHT sensor library** (Sketch → Include Library → Manage Libraries).
3. Open the sketch from this repository and upload it to the Arduino UNO.
4. Open the Serial Monitor at **9600 baud**.

### Using the monitor

1. **Power on in clean air.** On every start the device runs an LED test (green, yellow, red).
2. **Warm-up (3 minutes):** the green LED blinks while the MQ-135 heater stabilises.
3. **Calibration (about 30 s):** the yellow LED blinks while the device measures `R0`. Keep the sensor in fresh air during this step.
4. **Monitoring:** one LED stays on according to the table above.
5. **Recalibrate any time** by typing `c` in the Serial Monitor and pressing Enter. Only do this once the ratio is back near 1.0, ideally near an open window.

### Tuning

Thresholds and sensor constants are at the top of the sketch:

```cpp
const float RL_KOHM    = 10.0;  // load resistor on your MQ-135 module
const float GREEN_MIN  = 0.85;  // ratio >= 0.85 -> green
const float YELLOW_MIN = 0.60;  // 0.60 to 0.85 -> yellow, below -> red
const unsigned long WARMUP_SEC = 180;
```

Different modules have different load resistors, so check `RL_KOHM` against yours. The thresholds were chosen from our own test data and may need adjusting for your sensor and room.

### Serial output

Each reading prints `ADC`, `Ratio`, `Temperature`, `Humidity` and `PPM_est`, so you can watch the response live in the Arduino Serial Plotter.

---

## Project info

- **Authors:** Monika K T, Bindushree
- **Institution:** SJB Institute of Technology, Department of Artificial Intelligence and Machine Learning, Bengaluru
- **Course:** Applied Chemistry in Smart Materials (25CHI12A), 1st Sem

## License

MIT
