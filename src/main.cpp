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

constexpr int kModeButtonPin = 14;
constexpr int kLedPin = 13;

enum CarMode {
  MODE_CONTROLLER,
  MODE_OBSTACLE_AVOID,
  MODE_STRAIGHT_STOP,
};

enum DriveState {
  DRIVE_STOPPED,
  DRIVE_FORWARD,
  DRIVE_BACKWARD,
};

enum AvoidState {
  AVOID_DRIVING_FORWARD,
  AVOID_REVERSING,
  AVOID_TURNING,
  AVOID_PAUSING,
};

constexpr float kStopDistanceCm = 20.0f;
constexpr float kResumeDistanceCm = 25.0f;
constexpr float kFollowMinDistanceCm = 18.0f;
constexpr float kFollowMaxDistanceCm = 22.0f;
constexpr unsigned long kReverseDurationMs = 500;
constexpr unsigned long kTurnDurationMs = 700;
constexpr unsigned long kPauseDurationMs = 150;
constexpr unsigned long kBluetoothBaud = 9600;
constexpr unsigned long kUsbBaud = 9600;
constexpr unsigned long kSensorPollMs = 150;
constexpr unsigned long kButtonDebounceMs = 30;

constexpr unsigned long kLedPulseWidthMs = 120;
constexpr unsigned long kLedPulseGapMs = 180;
constexpr unsigned long kLedPatternPeriodMs = 2000;

MotorControl car(kMotorAIn1, kMotorAIn2, kMotorAEnable, kMotorBIn3, kMotorBIn4,
                 kMotorBEnable);
UltrasonicSensor sensor(kTrigPin, kEchoPin);

CarMode currentMode = MODE_CONTROLLER;
DriveState driveState = DRIVE_STOPPED;
AvoidState avoidState = AVOID_DRIVING_FORWARD;
unsigned long avoidStateStartedAt = 0;
unsigned long lastSensorPollAt = 0;
bool turnRightNext = true;
char currentRemoteCommand = 'S';

bool modeButtonStablePressed = false;
bool modeButtonLastRawPressed = false;
unsigned long modeButtonLastChangedAt = 0;

const char* modeName(CarMode mode) {
  if (mode == MODE_CONTROLLER) {
    return "Controller";
  }
  if (mode == MODE_OBSTACLE_AVOID) {
    return "Obstacle Avoid";
  }
  return "Straight Stop";
}

int modeBlinkCount(CarMode mode) {
  if (mode == MODE_CONTROLLER) {
    return 1;
  }
  if (mode == MODE_OBSTACLE_AVOID) {
    return 2;
  }
  return 3;
}

void updateModeLed(unsigned long now) {
  unsigned long patternTime = now % kLedPatternPeriodMs;
  bool ledOn = false;

  for (int i = 0; i < modeBlinkCount(currentMode); ++i) {
    unsigned long pulseStart = i * (kLedPulseWidthMs + kLedPulseGapMs);
    if (patternTime >= pulseStart &&
        patternTime < (pulseStart + kLedPulseWidthMs)) {
      ledOn = true;
      break;
    }
  }

  digitalWrite(kLedPin, ledOn ? HIGH : LOW);
}

void enterAvoidState(AvoidState newState) {
  avoidState = newState;
  avoidStateStartedAt = millis();

  if (avoidState == AVOID_DRIVING_FORWARD) {
    car.forward();
    driveState = DRIVE_FORWARD;
    Serial.println("AVOID - driving forward");
  } else if (avoidState == AVOID_REVERSING) {
    car.backward();
    driveState = DRIVE_STOPPED;
    Serial.println("AVOID - reversing");
  } else if (avoidState == AVOID_TURNING) {
    driveState = DRIVE_STOPPED;
    if (turnRightNext) {
      car.turnRight();
      Serial.println("AVOID - turning right");
    } else {
      car.turnLeft();
      Serial.println("AVOID - turning left");
    }
  } else {
    car.stop();
    driveState = DRIVE_STOPPED;
    Serial.println("AVOID - pause and recheck");
  }
}

void enterMode(CarMode newMode) {
  currentMode = newMode;
  car.stop();
  driveState = DRIVE_STOPPED;
  currentRemoteCommand = 'S';
  lastSensorPollAt = 0;

  Serial.print("Mode changed to: ");
  Serial.println(modeName(currentMode));

  if (currentMode == MODE_CONTROLLER) {
    Serial.println("Bluetooth controller active.");
  } else if (currentMode == MODE_OBSTACLE_AVOID) {
    enterAvoidState(AVOID_DRIVING_FORWARD);
  } else {
    Serial.print("Straight-follow active. Hold distance between ");
    Serial.print(kFollowMinDistanceCm);
    Serial.print(" cm and ");
    Serial.print(kFollowMaxDistanceCm);
    Serial.println(" cm");
  }
}

void cycleMode() {
  if (currentMode == MODE_CONTROLLER) {
    enterMode(MODE_OBSTACLE_AVOID);
  } else if (currentMode == MODE_OBSTACLE_AVOID) {
    enterMode(MODE_STRAIGHT_STOP);
  } else {
    enterMode(MODE_CONTROLLER);
  }
}

void updateModeButton(unsigned long now) {
  bool rawPressed = digitalRead(kModeButtonPin) == LOW;

  if (rawPressed != modeButtonLastRawPressed) {
    modeButtonLastRawPressed = rawPressed;
    modeButtonLastChangedAt = now;
  }

  if ((now - modeButtonLastChangedAt) < kButtonDebounceMs) {
    return;
  }

  if (rawPressed == modeButtonStablePressed) {
    return;
  }

  modeButtonStablePressed = rawPressed;
  if (modeButtonStablePressed) {
    cycleMode();
  }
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

void runControllerLoop() {
  while (Serial1.available() > 0) {
    char incoming = static_cast<char>(Serial1.read());
    applyRemoteCommand(incoming);
  }
}

void runStraightStopLoop(unsigned long now) {
  if ((now - lastSensorPollAt) < kSensorPollMs) {
    return;
  }
  lastSensorPollAt = now;

  float distanceCm = sensor.readDistanceCm();

  if (distanceCm < 0) {
    if (driveState != DRIVE_STOPPED) {
      car.stop();
      driveState = DRIVE_STOPPED;
      Serial.println("STOP - no echo received, staying safe.");
    }
  } else if (distanceCm < kFollowMinDistanceCm) {
    car.backward();
    driveState = DRIVE_BACKWARD;
    Serial.print("BACKWARD - target too close at ");
    Serial.print(distanceCm);
    Serial.println(" cm");
  } else if (distanceCm > kFollowMaxDistanceCm) {
    car.forward();
    driveState = DRIVE_FORWARD;
    Serial.print("FORWARD - target too far at ");
    Serial.print(distanceCm);
    Serial.println(" cm");
  } else if (driveState != DRIVE_STOPPED) {
    car.stop();
    driveState = DRIVE_STOPPED;
    Serial.print("HOLD - target distance at ");
    Serial.print(distanceCm);
    Serial.println(" cm");
  }
}

void runObstacleAvoidLoop(unsigned long now) {
  if (avoidState == AVOID_DRIVING_FORWARD) {
    if ((now - lastSensorPollAt) < kSensorPollMs) {
      return;
    }
    lastSensorPollAt = now;

    float distanceCm = sensor.readDistanceCm();

    if (distanceCm < 0) {
      car.stop();
      driveState = DRIVE_STOPPED;
      Serial.println("AVOID - no echo received, staying stopped.");
      return;
    }

    if (distanceCm <= kStopDistanceCm) {
      Serial.print("AVOID - obstacle at ");
      Serial.print(distanceCm);
      Serial.println(" cm");
      enterAvoidState(AVOID_REVERSING);
    }
    return;
  }

  if (avoidState == AVOID_REVERSING &&
      (now - avoidStateStartedAt) >= kReverseDurationMs) {
    enterAvoidState(AVOID_TURNING);
    return;
  }

  if (avoidState == AVOID_TURNING &&
      (now - avoidStateStartedAt) >= kTurnDurationMs) {
    turnRightNext = !turnRightNext;
    enterAvoidState(AVOID_PAUSING);
    return;
  }

  if (avoidState == AVOID_PAUSING &&
      (now - avoidStateStartedAt) >= kPauseDurationMs) {
    enterAvoidState(AVOID_DRIVING_FORWARD);
  }
}

}  // namespace

void setup() {
  Serial.begin(kUsbBaud);
  Serial1.begin(kBluetoothBaud);

  pinMode(kModeButtonPin, INPUT_PULLUP);
  pinMode(kLedPin, OUTPUT);

  car.begin();
  car.setSpeed(180);
  sensor.begin();

  modeButtonStablePressed = digitalRead(kModeButtonPin) == LOW;
  modeButtonLastRawPressed = modeButtonStablePressed;
  modeButtonLastChangedAt = millis();

  delay(1000);

  Serial.println("Rover Link starting...");
  Serial.println("Default mode: Controller");
  Serial.println("Mode button: pin 14");
  Serial.println("LED patterns: 1 blink controller, 2 blinks avoid, 3 blinks straight-stop");

  enterMode(MODE_CONTROLLER);
}

void loop() {
  unsigned long now = millis();

  updateModeButton(now);
  updateModeLed(now);

  if (currentMode == MODE_CONTROLLER) {
    runControllerLoop();
  } else if (currentMode == MODE_OBSTACLE_AVOID) {
    runObstacleAvoidLoop(now);
  } else {
    runStraightStopLoop(now);
  }
}
