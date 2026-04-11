#pragma once

#include <Arduino.h>

class MotorControl {
 public:
  MotorControl(int in1, int in2, int ena, int in3, int in4, int enb);

  void begin();
  void setSpeed(int pwm);
  void forward();
  void backward();
  void turnLeft();
  void turnRight();
  void stop();

 private:
  int in1_;
  int in2_;
  int ena_;
  int in3_;
  int in4_;
  int enb_;
  int speedVal_;
};
