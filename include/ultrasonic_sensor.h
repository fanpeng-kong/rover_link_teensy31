#pragma once

#include <Arduino.h>

class UltrasonicSensor {
 public:
  UltrasonicSensor(int trigPin, int echoPin);

  void begin();
  float readDistanceCm();

 private:
  int trigPin_;
  int echoPin_;
};
