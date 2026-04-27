const int sensor1Pin = A0;
const int sensor2Pin = A1;

void setup() {
  Serial.begin(9600);
}

void loop() {
  int sensor1Value = analogRead(sensor1Pin);
  int sensor2Value = analogRead(sensor2Pin);

  Serial.print(sensor1Value - 505);
  Serial.print(",");
  Serial.println(sensor2Value - 528);

  delay(100); // adjust for faster/slower updates
}
