#include <Arduino.h>

namespace {

constexpr int kForwardButtonPin = 14;
constexpr int kBackwardButtonPin = 17;
constexpr int kLeftButtonPin = 15;
constexpr int kRightButtonPin = 16;

constexpr unsigned long kDebounceMs = 30;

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

bool isPressed(const Button& button) {
  return digitalRead(button.pin) == LOW;
}

void beginButtons() {
  for (Button& button : buttons) {
    pinMode(button.pin, INPUT_PULLUP);
    button.stablePressed = isPressed(button);
    button.lastRawPressed = button.stablePressed;
    button.lastChangedAt = millis();
  }
}

void pollButtons() {
  unsigned long now = millis();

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

    Serial.print(button.name);
    Serial.println(button.stablePressed ? " pressed" : " released");
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  beginButtons();

  delay(500);
  Serial.println("Controller button test starting...");
}

void loop() {
  pollButtons();
  delay(5);
}
