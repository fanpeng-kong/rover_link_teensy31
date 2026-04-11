#include <Arduino.h>

// Motor A = right wheel
int IN1 = 3;
int IN2 = 4;
int ENA = 5;

// Motor B = left wheel
int IN3 = 23;
int IN4 = 22;
int ENB = 21;

// Speed (0-255 for PWM)
int speedVal = 180;

// HC-SR04 wiring on Teensy pins.
// Assumption: TRIG is connected to pin 19 and ECHO is connected to pin 18.
int TRIG_PIN = 19;
int ECHO_PIN = 18;

// ===== Movement Functions =====
void forward() {
  // Right wheel forward
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, speedVal);

  // Left wheel forward uses the opposite polarity because the motor is mirrored
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  analogWrite(ENB, speedVal);
}

void backward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  analogWrite(ENA, speedVal);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  analogWrite(ENB, speedVal);
}

void turnLeft() {
  // Right wheel forward
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, speedVal);

  // Left wheel backward for an in-place left turn
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  analogWrite(ENB, speedVal);
}

void turnRight() {
  // Right wheel backward for an in-place right turn
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  analogWrite(ENA, speedVal);

  // Left wheel forward
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  analogWrite(ENB, speedVal);
}

void stopCar() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, 0);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENB, 0);
}

float readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) {
    return -1.0;
  }

  return duration * 0.0343f / 2.0f;
}

void setup() {
  Serial.begin(115200);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENA, OUTPUT);

  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  stopCar();
  digitalWrite(TRIG_PIN, LOW);

  delay(1000);
  Serial.println("HC-SR04 test starting...");
}

void loop() {
  stopCar();

  float distanceCm = readDistanceCm();
  if (distanceCm < 0) {
    Serial.println("No echo received. Check wiring and sensor power.");
  } else {
    Serial.print("Distance: ");
    Serial.print(distanceCm);
    Serial.println(" cm");
  }

  delay(500);
}
