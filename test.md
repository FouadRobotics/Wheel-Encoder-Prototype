# Building a DIY Wheel Encoder for RC Car Odometry (No Encoder IC Required)

*How I used two Hall effect sensors, 14 magnets, and a software hysteresis comparator to build a quadrature wheel encoder from scratch.*

---

When I started building autonomous behaviors into an RC car, the first thing I needed was reliable odometry — the ability to know how far the wheels had traveled. Commercial encoder modules exist, but I wanted to understand the problem from first principles and build something custom that fit my wheel geometry. The result is a magnetic wheel encoder using two **SS49E linear Hall effect sensors** and an **Arduino Uno**, with no dedicated encoder IC anywhere in the circuit.

This article walks through the full build: the hardware, the firmware, and — importantly — the underlying theory of how quadrature encoders work and why two sensors are better than one.

---

## What Is a Quadrature Encoder and How Does It Work?

Before diving into the hardware, it's worth understanding the technique this design is based on.

A **quadrature encoder** uses two sensors to read the same periodic signal, but with the sensors physically offset so their outputs are 90° out of phase. The two output channels are called **A** and **B**. When the wheel spins, both channels produce square waves — but B always lags (or leads) A by a quarter cycle depending on the direction of rotation.

### The A and B Signal Waveforms

Here's what the two channels look like over time as the wheel spins forward:

```
         Magnet:  1     2     3     4     5
                  ___   ___   ___   ___   ___
Channel A:   ____|   |_|   |_|   |_|   |_|   |__

                    ___   ___   ___   ___   ___
Channel B:   ______|   |_|   |_|   |_|   |_|   |__

             ←— B lags A by 90° (forward rotation) —→
```

When the wheel spins in **reverse**, the phase relationship flips — A now lags B:

```
         Magnet:  1     2     3     4     5
                    ___   ___   ___   ___   ___
Channel A:   ______|   |_|   |_|   |_|   |_|   |__

                  ___   ___   ___   ___   ___
Channel B:   ____|   |_|   |_|   |_|   |_|   |__

             ←— A lags B by 90° (reverse rotation) —→
```

This 90° phase offset is what makes quadrature encoding powerful: you get both **position** (from counting edges) and **direction** (from which channel leads).

---

### The Quadrature State Transition Table

At any instant, the two channels each hold a binary value (0 or 1), giving four possible states. As the wheel turns, it steps through these states in a predictable sequence — a **Gray code** pattern where only one bit changes at a time.

| Step | A | B | Transition (A→B) |
|------|---|---|-----------------|
|  0   | 0 | 0 |                 |
|  1   | 0 | 1 | B rises         |
|  2   | 1 | 1 | A rises         |
|  3   | 1 | 0 | B falls         |
|  4   | 0 | 0 | A falls → back to step 0 |

**Forward (CW) rotation** steps through the sequence: `00 → 01 → 11 → 10 → 00`

**Reverse (CCW) rotation** steps through it backwards: `00 → 10 → 11 → 01 → 00`

By storing the previous state and comparing it to the current state, your firmware can increment a counter on forward transitions and decrement it on reverse transitions — giving you a signed position tick count that survives direction changes.

| Previous | Current | Direction |
|----------|---------|-----------|
| 00       | 01      | Forward   |
| 01       | 11      | Forward   |
| 11       | 10      | Forward   |
| 10       | 00      | Forward   |
| 00       | 10      | Reverse   |
| 10       | 11      | Reverse   |
| 11       | 01      | Reverse   |
| 01       | 00      | Reverse   |

Any transition not in this table (e.g., `00 → 11`) means you've missed a pulse — the wheel moved too fast for your sample rate.

### Why Not Just Use One Sensor?

A single sensor gives you pulse count (distance), but you can't tell which direction the wheel is turning. The moment the car reverses, your odometry counter keeps incrementing instead of decrementing. Two sensors in quadrature solve this completely.

---

## The Hardware

### The Wheel and Magnets

The trigger targets for the encoder are **14 rectangular neodymium magnets** (2 × 3 × 6 mm) glued to the inner face of the RC wheel spokes, evenly distributed around the hub. The magnets are oriented so their largest face (3 × 6 mm) points radially inward toward the axle, where the sensors sit.

With 14 magnets and two sensors, this gives **28 detectable edges per revolution** — enough resolution for reliable short-distance dead reckoning on an RC car.

![Wheel with embedded magnets](https://raw.githubusercontent.com/FouadRobotics/Wheel-Encoder-Prototype/media/wheel_odom.jpeg)

---

### The SS49E Hall Effect Sensor

The **SS49E** is a linear ratiometric Hall effect sensor. Unlike a digital Hall sensor (which snaps to a high or low rail), the SS49E outputs a voltage proportional to the magnetic field passing through it:

- **No field present:** output rests at ~2.5 V (mid-supply on a 5 V rail)
- **North pole:** output rises above 2.5 V
- **South pole:** output falls below 2.5 V

This linear output is what allows the software hysteresis comparator to work cleanly — more on that in the firmware section.

Two sensors are mounted side-by-side in a 3D-printed holder on the axle, their flat sensing faces pointing inward toward the passing magnets. The physical offset between the two sensors is what creates the 90° phase shift between channel A and channel B.

---

### Wiring

Each SS49E has three pins: **VCC**, **GND**, and **OUT**. Both sensors share the same 5V and GND rails. No pull-up or pull-down resistors are needed — the SS49E is a ratiometric output sensor, not open-drain.

| SS49E Pin | Arduino Uno |
|-----------|-------------|
| VCC | 5V |
| GND | GND |
| OUT — Sensor 1 (A) | A0 |
| OUT — Sensor 2 (B) | A1 |

---

### Physical Setup and 3D-Printed Sensor Mount

The sensor holder is a short arc-shaped bracket that wraps around the axle and positions both SS49E sensors at the correct radial distance from the passing magnets. It was designed in OpenSCAD and printed in PLA.

![3D sensor mount preview](https://raw.githubusercontent.com/FouadRobotics/Wheel-Encoder-Prototype/media/3d_shape.png)

**Key dimensions:**

| Parameter | Value |
|-----------|-------|
| Axle diameter | 19.61 mm |
| Arc height | 9.4 mm |
| Radial extension (sensor pocket) | 6 mm |
| Arc span | ~85.3° |

In this prototype the holder is attached to the axle hub with **double-sided tape**. The final version will be fixed permanently with epoxy — the same method used to secure the magnets to the wheel spokes.

![Sensor mount — front view](https://raw.githubusercontent.com/FouadRobotics/Wheel-Encoder-Prototype/media/setup_view1.jpeg)

![Sensor mount — close-up](https://raw.githubusercontent.com/FouadRobotics/Wheel-Encoder-Prototype/media/setup_view2.jpeg)

![Sensor mount — side view](https://raw.githubusercontent.com/FouadRobotics/Wheel-Encoder-Prototype/media/setup_view3.jpeg)

---

## Firmware

The firmware has two stages: a one-time calibration to find each sensor's resting baseline, then the main encoder loop.

### Step 1 — Find Baseline Offsets

The SS49E's midpoint voltage isn't exactly 2.5 V — it varies slightly per unit. Before running the encoder, flash [`find-baseline.ino`](https://github.com/FouadRobotics/Wheel-Encoder-Prototype) to measure the resting ADC value for each sensor with no magnet nearby.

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

Open the **Serial Monitor at 9600 baud** with the wheel stationary. The values should hover near `0`. Note the raw resting ADC reading for each sensor and plug those into `offset1` and `offset2` in the main sketch.

---

### Step 2 — Main Encoder Sketch with Hysteresis

The main sketch reads both sensors, zero-centers them using the measured offsets, and applies a **software hysteresis comparator** to produce a clean digital `0` or `1` for each channel.

```cpp
const int offset1 = 505;   // resting ADC value for sensor 1 — calibrate with find-baseline
const int offset2 = 528;   // resting ADC value for sensor 2

const int HIGH_TH = 50;    // switch state → 1 above this
const int LOW_TH  = -50;   // switch state → 0 below this
```

The hysteresis window is the key to noise-free output. Without it, when a magnet is right at the edge of the detection zone the output chatters rapidly between 0 and 1, generating dozens of false pulses. The comparator holds its previous state while the reading is inside the dead zone:

```cpp
if (val1 > HIGH_TH)       state1 = 1;
else if (val1 < LOW_TH)   state1 = 0;
// else: hold previous state — no chatter
```

**Serial output (9600 baud)** shows the two-channel quadrature pattern stepping through the transition table as the wheel turns:

```
S1: 0 | S2: 0
S1: 0 | S2: 1
S1: 1 | S2: 1
S1: 1 | S2: 0
S1: 0 | S2: 0   ← one full cycle = one magnet passed both sensors
```

Each rising edge on S1 or S2 represents one magnet passing the corresponding sensor — **14 pulses per wheel revolution per channel**, or 28 edges total if you count both edges of both channels.

---

## Video Demo

See the encoder in action here: [https://youtu.be/UBkFUwfwLDY](https://youtu.be/UBkFUwfwLDY)

---

## What's Next

This encoder feeds into a larger RC car autonomy project where wheel odometry is fused with IMU data for dead-reckoning navigation. The next steps are:

- Permanently mount the sensor bracket with epoxy
- Wire the encoder into the main autonomy stack
- Fuse odometry with IMU for a full pose estimate

The design files (OpenSCAD source, STL, and all sketches) are on GitHub: [FouadRobotics/Wheel-Encoder-Prototype](https://github.com/FouadRobotics/Wheel-Encoder-Prototype)

---

*Tags: Arduino, Robotics, Embedded Systems, Hall Effect Sensors, Odometry*
