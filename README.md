# Wheel Encoder Prototype — RC Car Odometry

A magnetic wheel encoder prototype for an RC car, using two **SS49E linear Hall effect sensors** and an **Arduino Uno**. This is part of a larger RC car autonomy project where wheel odometry feeds into closed-loop navigation.

The encoder detects 14 small magnets embedded in the wheel spokes and converts the analog Hall effect readings into stable digital pulse signals via software hysteresis — no dedicated encoder IC required.

---

## Table of Contents

- [How It Works](#how-it-works)
- [Hardware](#hardware)
  - [The Wheel & Magnets](#the-wheel--magnets)
  - [SS49E Hall Effect Sensors](#ss49e-hall-effect-sensors)
  - [Wiring](#wiring)
  - [Physical Setup](#physical-setup)
  - [3D-Printed Sensor Mount](#3d-printed-sensor-mount)
- [Firmware](#firmware)
  - [Step 1 — Find Baseline Offsets](#step-1--find-baseline-offsets)
  - [Step 2 — Main Encoder Sketch](#step-2--main-encoder-sketch)
- [Video Demo](#video-demo)

---

## How It Works

14 rectangular neodymium magnets (2 × 3 × 6 mm) are glued to the inside of the RC wheel spokes, evenly distributed around the hub. As the wheel spins, each magnet sweeps past the two SS49E sensors, causing a measurable deflection in their analog output voltage.

The Arduino reads both sensors on analog pins **A0** and **A1**. Each raw reading is zero-centered using a pre-measured resting offset. A **software hysteresis comparator** then converts the noisy analog signal into a clean digital `0` or `1`:

- Output switches to `1` when the reading rises above **+50** counts from zero
- Output switches to `0` when the reading falls below **−50** counts from zero
- In the dead zone between thresholds, the previous state is held — this prevents chatter

This gives **14 pulses per revolution per sensor**, which can be used to calculate wheel speed and distance traveled.

---

## Hardware

### The Wheel & Magnets

14 rectangular neodymium magnets (2 × 3 × 6 mm) are glued to the inner face of the wheel spokes, spaced evenly around the hub. The magnets are oriented so their face (the largest 3 × 6 mm face) points radially inward toward the axle, where the sensors sit.

![Wheel with magnets](https://raw.githubusercontent.com/FouadRobotics/Wheel-Encoder-Prototype/media/wheel_odom.jpeg)

---

### SS49E Hall Effect Sensors

The SS49E is a **linear ratiometric** Hall effect sensor. With no magnetic field present, its output rests near the supply midpoint (~2.5 V on a 5 V supply). A north pole drives the output higher; a south pole drives it lower. This makes it ideal for detecting magnet polarity and proximity without a threshold comparator IC.

Two sensors are mounted side-by-side in a 3D-printed holder attached to the wheel axle, with their flat sensing faces pointing inward toward the passing magnets.

---

### Wiring

Each SS49E has three pins: **VCC**, **GND**, and **OUT**.

| SS49E Pin | Arduino Uno |
|-----------|-------------|
| VCC | 5V |
| GND | GND |
| OUT — Sensor 1 | A0 |
| OUT — Sensor 2 | A1 |

Both sensors share the same 5V and GND rails. No pull-up or pull-down resistors are needed — the SS49E is a ratiometric output sensor (not open-drain).

---

### Physical Setup

![Holder 3D preview](https://raw.githubusercontent.com/FouadRobotics/Wheel-Encoder-Prototype/media/3d_shape.png)

The holder is a short arc-shaped spacer that wraps around the axle and provides a pocket for both SS49E sensors at the correct radial distance from the magnets.

In this prototype the holder is attached to the axle hub using **double-sided tape** (this is a prototype). The final version will be fixed permanently with **epoxy glue**, the same method used to secure the magnets to the wheel spokes.

The two sensors sit flush against the inside face of the wheel — close enough for each passing magnet to produce a clear analog deflection.

![Sensor mount — front view](https://raw.githubusercontent.com/FouadRobotics/Wheel-Encoder-Prototype/media/setup_view1.jpeg)

![Sensor mount — close-up](https://raw.githubusercontent.com/FouadRobotics/Wheel-Encoder-Prototype/media/setup_view2.jpeg)

![Sensor mount — side view](https://raw.githubusercontent.com/FouadRobotics/Wheel-Encoder-Prototype/media/setup_view3.jpeg)

---

### 3D-Printed Sensor Mount

Design files are in [`Hall Sensor Holder/`](Hall%20Sensor%20Holder/):

| File | Description |
|------|-------------|
| [`SpacerV1.scad`](Hall%20Sensor%20Holder/SpacerV1.scad) | OpenSCAD parametric source |
| [`SpacerV1.stl`](Hall%20Sensor%20Holder/SpacerV1.stl) | Print-ready STL |

**Key dimensions:**

| Parameter | Value |
|-----------|-------|
| Axle diameter | 19.61 mm |
| Arc height | 9.4 mm |
| Radial extension (sensor pocket) | 6 mm |
| Arc span | ~85.3° |

---

## Firmware

### Step 1 — Find Baseline Offsets

Before running the main sketch, flash [`find-baseline/find-baseline.ino`](find-baseline/find-baseline.ino) to measure each sensor's resting output with no magnet nearby.

```cpp
void loop() {
  int sensor1Value = analogRead(sensor1Pin);
  int sensor2Value = analogRead(sensor2Pin);

  Serial.print(sensor1Value - 505);
  Serial.print(",");
  Serial.println(sensor2Value - 528);

  delay(100);
}
```

Open the **Serial Monitor at 9600 baud** with the wheel stationary. The values should hover near `0`. Note the raw resting readings for each sensor and update `offset1` and `offset2` in the main sketch accordingly.

---

### Step 2 — Main Encoder Sketch

[`Wheel-Enc-Proto.ino`](Wheel-Enc-Proto.ino) reads both sensors, zero-centers them using the measured offsets, and applies a hysteresis comparator to output stable digital states.

```cpp
const int offset1 = 505;   // resting ADC value for sensor 1 — calibrate with find-baseline
const int offset2 = 528;   // resting ADC value for sensor 2

const int HIGH_TH = 50;    // switch state → 1 above this
const int LOW_TH  = -50;   // switch state → 0 below this
```

The hysteresis window prevents rapid toggling (chatter) when a magnet is right at the detection boundary:

```cpp
if (val1 > HIGH_TH)       state1 = 1;
else if (val1 < LOW_TH)   state1 = 0;
// else: hold previous state
```

**Serial output (9600 baud):**

```
S1: 0 | S2: 0
S1: 1 | S2: 0
S1: 1 | S2: 1
S1: 0 | S2: 1
```

Each rising edge on S1 or S2 represents one magnet passing the corresponding sensor — **14 pulses per wheel revolution**.

---

## Video Demo

<video src="https://raw.githubusercontent.com/FouadRobotics/Wheel-Encoder-Prototype/media/demo.mp4" controls width="100%"></video>
