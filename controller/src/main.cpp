#include <Arduino.h>

namespace {

constexpr int kForwardButtonPin = 14;
constexpr int kBackwardButtonPin = 17;
constexpr int kLeftButtonPin = 15;
constexpr int kRightButtonPin = 16;

constexpr unsigned long kDebounceMs = 30;
constexpr unsigned long kBluetoothBaud = 9600;
constexpr unsigned long kUsbBaud = 9600;

struct Button {
  const char* name;
  int pin;
  bool stablePressed;
  bool lastRawPressed;
  unsigned long lastChangedAt;
};

Button buttons[] = {
    {"FORWARD", kForwardButtonPin, false, false, 0},
    {"BACKWARD", kBackwardButtonPin, false, false, 0},
    {"LEFT", kLeftButtonPin, false, false, 0},
    {"RIGHT", kRightButtonPin, false, false, 0},
};

char currentCommand = 'S';

bool isPressed(const Button& button) {
  return digitalRead(button.pin) == LOW;
}

char determineCommand() {
  if (buttons[0].stablePressed) {
    return 'F';
  }
  if (buttons[1].stablePressed) {
    return 'B';
  }
  if (buttons[2].stablePressed) {
    return 'L';
  }
  if (buttons[3].stablePressed) {
    return 'R';
  }
  return 'S';
}

void sendCommandIfChanged() {
  char nextCommand = determineCommand();
  if (nextCommand == currentCommand) {
    return;
  }

  currentCommand = nextCommand;
  Serial1.write(currentCommand);

  Serial.print("Bluetooth command: ");
  Serial.println(currentCommand);
}

void beginButtons() {
  for (Button& button : buttons) {
    pinMode(button.pin, INPUT_PULLUP);
    button.stablePressed = isPressed(button);
    button.lastRawPressed = button.stablePressed;
    button.lastChangedAt = millis();
  }

  currentCommand = determineCommand();
}

void pollButtons() {
  unsigned long now = millis();
  bool buttonStateChanged = false;

  for (Button& button : buttons) {
    bool rawPressed = isPressed(button);

    if (rawPressed != button.lastRawPressed) {
      button.lastRawPressed = rawPressed;
      button.lastChangedAt = now;
    }

    if ((now - button.lastChangedAt) < kDebounceMs) {
      continue;
    }

    if (rawPressed == button.stablePressed) {
      continue;
    }

    button.stablePressed = rawPressed;
    buttonStateChanged = true;

    Serial.print(button.name);
    Serial.println(button.stablePressed ? " pressed" : " released");
  }

  if (buttonStateChanged) {
    sendCommandIfChanged();
  }
}

}  // namespace

void setup() {
  Serial.begin(kUsbBaud);
  Serial1.begin(kBluetoothBaud);
  beginButtons();

  delay(500);
  Serial.println("Controller button + Bluetooth test starting...");
  Serial.println("HC-05 uses Serial1 at 9600 baud.");
  Serial.println("Commands: F, B, L, R, S");
}

void loop() {
  pollButtons();
  delay(5);
}
