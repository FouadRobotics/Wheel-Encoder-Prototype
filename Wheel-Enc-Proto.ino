const int sensor1Pin = A0;
const int sensor2Pin = A1;

// Your measured offsets
const int offset1 = 505;
const int offset2 = 528;

// Hysteresis thresholds (tune these!)
const int HIGH_TH = 50;   // switch to 1 above this
const int LOW_TH  = -50;  // switch to 0 below this

// Persistent states
int state1 = 0;
int state2 = 0;

void setup() {
  Serial.begin(9600);
}

void loop() {
  // Read and zero-center
  int val1 = analogRead(sensor1Pin) - offset1;
  int val2 = analogRead(sensor2Pin) - offset2;

  // Apply hysteresis for sensor 1
  if (val1 > HIGH_TH) {
    state1 = 1;
  } else if (val1 < LOW_TH) {
    state1 = 0;
  }
  // else: keep previous state

  // Apply hysteresis for sensor 2
  if (val2 > HIGH_TH) {
    state2 = 1;
  } else if (val2 < LOW_TH) {
    state2 = 0;
  }
  // else: keep previous state

  // Output stable digital states
  Serial.print("S1: ");
  Serial.print(state1);
  Serial.print(" | S2: ");
  Serial.println(state2);

  delay(10); // faster updates help see transitions
}