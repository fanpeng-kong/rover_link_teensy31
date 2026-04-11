#include <Arduino.h>

#include "motor_control.h"
#include "ultrasonic_sensor.h"

namespace {

constexpr int kMotorAIn1 = 3;
constexpr int kMotorAIn2 = 4;
constexpr int kMotorAEnable = 5;

constexpr int kMotorBIn3 = 23;
constexpr int kMotorBIn4 = 22;
constexpr int kMotorBEnable = 21;

constexpr int kTrigPin = 19;
constexpr int kEchoPin = 18;

enum TestMode {
  MOTOR_TEST,
  SENSOR_TEST,
  OBSTACLE_STOP_TEST,
};

constexpr TestMode kActiveMode = OBSTACLE_STOP_TEST;
constexpr float kStopDistanceCm = 20.0f;

MotorControl car(kMotorAIn1, kMotorAIn2, kMotorAEnable, kMotorBIn3, kMotorBIn4,
                 kMotorBEnable);
UltrasonicSensor sensor(kTrigPin, kEchoPin);

void runMotorTestLoop() {
  car.forward();
  delay(2000);

  car.backward();
  delay(2000);

  car.turnLeft();
  delay(1500);

  car.turnRight();
  delay(1500);

  car.stop();
  delay(3000);
}

void runSensorTestLoop() {
  car.stop();

  float distanceCm = sensor.readDistanceCm();
  if (distanceCm < 0) {
    Serial.println("No echo received. Check wiring and sensor power.");
  } else {
    Serial.print("Distance: ");
    Serial.print(distanceCm);
    Serial.println(" cm");
  }

  delay(500);
}

void runObstacleStopLoop() {
  float distanceCm = sensor.readDistanceCm();

  if (distanceCm < 0) {
    car.stop();
    Serial.println("No echo received. Car stopped for safety.");
  } else if (distanceCm <= kStopDistanceCm) {
    car.stop();
    Serial.print("STOP - obstacle at ");
    Serial.print(distanceCm);
    Serial.println(" cm");
  } else {
    car.forward();
    Serial.print("FORWARD - clear path at ");
    Serial.print(distanceCm);
    Serial.println(" cm");
  }

  delay(150);
}

}  // namespace

void setup() {
  Serial.begin(115200);
  car.begin();
  car.setSpeed(180);
  sensor.begin();

  delay(1000);

  if (kActiveMode == MOTOR_TEST) {
    Serial.println("Motor test starting...");
  } else if (kActiveMode == SENSOR_TEST) {
    Serial.println("HC-SR04 test starting...");
  } else {
    Serial.print("Obstacle-stop test starting. Stop distance: ");
    Serial.print(kStopDistanceCm);
    Serial.println(" cm");
  }
}

void loop() {
  if (kActiveMode == MOTOR_TEST) {
    runMotorTestLoop();
  } else if (kActiveMode == SENSOR_TEST) {
    runSensorTestLoop();
  } else {
    runObstacleStopLoop();
  }
}
