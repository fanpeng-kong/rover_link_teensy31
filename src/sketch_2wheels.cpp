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
  OBSTACLE_AVOID_TEST,
  BLUETOOTH_REMOTE_TEST,
};

enum DriveState {
  DRIVE_STOPPED,
  DRIVE_FORWARD,
};

enum AvoidState {
  AVOID_DRIVING_FORWARD,
  AVOID_REVERSING,
  AVOID_TURNING,
  AVOID_PAUSING,
};

constexpr TestMode kActiveMode = BLUETOOTH_REMOTE_TEST;
constexpr float kStopDistanceCm = 20.0f;
constexpr float kResumeDistanceCm = 25.0f;
constexpr unsigned long kReverseDurationMs = 500;
constexpr unsigned long kTurnDurationMs = 700;
constexpr unsigned long kPauseDurationMs = 150;
constexpr unsigned long kBluetoothBaud = 9600;
constexpr unsigned long kUsbBaud = 9600;

MotorControl car(kMotorAIn1, kMotorAIn2, kMotorAEnable, kMotorBIn3, kMotorBIn4,
                 kMotorBEnable);
UltrasonicSensor sensor(kTrigPin, kEchoPin);
DriveState driveState = DRIVE_STOPPED;
AvoidState avoidState = AVOID_DRIVING_FORWARD;
unsigned long avoidStateStartedAt = 0;
bool turnRightNext = true;
char currentRemoteCommand = 'S';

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
    if (driveState != DRIVE_STOPPED) {
      car.stop();
      driveState = DRIVE_STOPPED;
      Serial.println("STOP - no echo received, staying safe.");
    }
  } else if (driveState == DRIVE_FORWARD && distanceCm <= kStopDistanceCm) {
    car.stop();
    driveState = DRIVE_STOPPED;
    Serial.print("STOP - obstacle at ");
    Serial.print(distanceCm);
    Serial.println(" cm");
  } else if (driveState == DRIVE_STOPPED && distanceCm >= kResumeDistanceCm) {
    car.forward();
    driveState = DRIVE_FORWARD;
    Serial.print("FORWARD - clear path at ");
    Serial.print(distanceCm);
    Serial.println(" cm");
  } else {
    Serial.print("HOLD - distance ");
    Serial.print(distanceCm);
    Serial.print(" cm, state ");
    if (driveState == DRIVE_FORWARD) {
      Serial.println("FORWARD");
    } else {
      Serial.println("STOPPED");
    }
  }

  delay(150);
}

void enterAvoidState(AvoidState newState) {
  avoidState = newState;
  avoidStateStartedAt = millis();

  if (avoidState == AVOID_DRIVING_FORWARD) {
    car.forward();
    Serial.println("AVOID - driving forward");
  } else if (avoidState == AVOID_REVERSING) {
    car.backward();
    Serial.println("AVOID - reversing");
  } else if (avoidState == AVOID_TURNING) {
    if (turnRightNext) {
      car.turnRight();
      Serial.println("AVOID - turning right");
    } else {
      car.turnLeft();
      Serial.println("AVOID - turning left");
    }
  } else {
    car.stop();
    Serial.println("AVOID - pause and recheck");
  }
}

void runObstacleAvoidLoop() {
  unsigned long now = millis();

  if (avoidState == AVOID_DRIVING_FORWARD) {
    float distanceCm = sensor.readDistanceCm();

    if (distanceCm < 0) {
      car.stop();
      Serial.println("AVOID - no echo received, staying stopped.");
      delay(150);
      return;
    }

    if (distanceCm <= kStopDistanceCm) {
      Serial.print("AVOID - obstacle at ");
      Serial.print(distanceCm);
      Serial.println(" cm");
      enterAvoidState(AVOID_REVERSING);
    } else {
      Serial.print("AVOID - forward, distance ");
      Serial.print(distanceCm);
      Serial.println(" cm");
    }
  } else if (avoidState == AVOID_REVERSING) {
    if (now - avoidStateStartedAt >= kReverseDurationMs) {
      enterAvoidState(AVOID_TURNING);
    }
  } else if (avoidState == AVOID_TURNING) {
    if (now - avoidStateStartedAt >= kTurnDurationMs) {
      turnRightNext = !turnRightNext;
      enterAvoidState(AVOID_PAUSING);
    }
  } else if (now - avoidStateStartedAt >= kPauseDurationMs) {
    enterAvoidState(AVOID_DRIVING_FORWARD);
  }

  delay(150);
}

void applyRemoteCommand(char command) {
  if (command == currentRemoteCommand) {
    return;
  }

  currentRemoteCommand = command;

  if (command == 'F') {
    car.forward();
    Serial.println("REMOTE - FORWARD");
  } else if (command == 'B') {
    car.backward();
    Serial.println("REMOTE - BACKWARD");
  } else if (command == 'L') {
    car.turnLeft();
    Serial.println("REMOTE - LEFT");
  } else if (command == 'R') {
    car.turnRight();
    Serial.println("REMOTE - RIGHT");
  } else {
    currentRemoteCommand = 'S';
    car.stop();
    Serial.println("REMOTE - STOP");
  }
}

void runBluetoothRemoteLoop() {
  while (Serial1.available() > 0) {
    char incoming = static_cast<char>(Serial1.read());
    applyRemoteCommand(incoming);
  }

  delay(10);
}

}  // namespace

void setup() {
  Serial.begin(kUsbBaud);
  Serial1.begin(kBluetoothBaud);
  car.begin();
  car.setSpeed(180);
  sensor.begin();

  delay(1000);

  if (kActiveMode == MOTOR_TEST) {
    Serial.println("Motor test starting...");
  } else if (kActiveMode == SENSOR_TEST) {
    Serial.println("HC-SR04 test starting...");
  } else if (kActiveMode == OBSTACLE_STOP_TEST) {
    Serial.print("Obstacle-stop test starting. Stop at ");
    Serial.print(kStopDistanceCm);
    Serial.print(" cm, resume at ");
    Serial.print(kResumeDistanceCm);
    Serial.println(" cm");
  } else if (kActiveMode == OBSTACLE_AVOID_TEST) {
    Serial.print("Obstacle-avoid test starting. Stop at ");
    Serial.print(kStopDistanceCm);
    Serial.print(" cm, reverse ");
    Serial.print(kReverseDurationMs);
    Serial.print(" ms, turn ");
    Serial.print(kTurnDurationMs);
    Serial.println(" ms");
    enterAvoidState(AVOID_DRIVING_FORWARD);
  } else {
    car.stop();
    Serial.println("Bluetooth remote test starting on Serial1 at 9600 baud.");
    Serial.println("Commands: F, B, L, R, S");
  }
}

void loop() {
  if (kActiveMode == MOTOR_TEST) {
    runMotorTestLoop();
  } else if (kActiveMode == SENSOR_TEST) {
    runSensorTestLoop();
  } else if (kActiveMode == OBSTACLE_STOP_TEST) {
    runObstacleStopLoop();
  } else if (kActiveMode == OBSTACLE_AVOID_TEST) {
    runObstacleAvoidLoop();
  } else {
    runBluetoothRemoteLoop();
  }
}
