#include <Arduino.h>

namespace {

constexpr unsigned long kUsbBaud = 115200;
constexpr unsigned long kBluetoothAtBaud = 38400;

void forwardUsbToBluetooth() {
  while (Serial.available() > 0) {
    char c = static_cast<char>(Serial.read());
    Serial1.write(c);
  }
}

void forwardBluetoothToUsb() {
  while (Serial1.available() > 0) {
    char c = static_cast<char>(Serial1.read());
    Serial.write(c);
  }
}

}  // namespace

void setup() {
  Serial.begin(kUsbBaud);
  Serial1.begin(kBluetoothAtBaud);

  delay(500);
  Serial.println("HC-05 AT bridge ready.");
  Serial.println("USB Serial: 115200");
  Serial.println("HC-05 AT baud on Serial1: 38400");
  Serial.println("Type AT commands and use CR+LF line ending.");
}

void loop() {
  forwardUsbToBluetooth();
  forwardBluetoothToUsb();
}
