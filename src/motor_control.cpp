#include "motor_control.h"

MotorControl::MotorControl(int in1, int in2, int ena, int in3, int in4, int enb)
    : in1_(in1),
      in2_(in2),
      ena_(ena),
      in3_(in3),
      in4_(in4),
      enb_(enb),
      speedVal_(180) {}

void MotorControl::begin() {
  pinMode(in1_, OUTPUT);
  pinMode(in2_, OUTPUT);
  pinMode(ena_, OUTPUT);

  pinMode(in3_, OUTPUT);
  pinMode(in4_, OUTPUT);
  pinMode(enb_, OUTPUT);

  stop();
}

void MotorControl::setSpeed(int pwm) {
  speedVal_ = constrain(pwm, 0, 255);
}

void MotorControl::forward() {
  digitalWrite(in1_, HIGH);
  digitalWrite(in2_, LOW);
  analogWrite(ena_, speedVal_);

  digitalWrite(in3_, LOW);
  digitalWrite(in4_, HIGH);
  analogWrite(enb_, speedVal_);
}

void MotorControl::backward() {
  digitalWrite(in1_, LOW);
  digitalWrite(in2_, HIGH);
  analogWrite(ena_, speedVal_);

  digitalWrite(in3_, HIGH);
  digitalWrite(in4_, LOW);
  analogWrite(enb_, speedVal_);
}

void MotorControl::turnLeft() {
  digitalWrite(in1_, HIGH);
  digitalWrite(in2_, LOW);
  analogWrite(ena_, speedVal_);

  digitalWrite(in3_, HIGH);
  digitalWrite(in4_, LOW);
  analogWrite(enb_, speedVal_);
}

void MotorControl::turnRight() {
  digitalWrite(in1_, LOW);
  digitalWrite(in2_, HIGH);
  analogWrite(ena_, speedVal_);

  digitalWrite(in3_, LOW);
  digitalWrite(in4_, HIGH);
  analogWrite(enb_, speedVal_);
}

void MotorControl::stop() {
  digitalWrite(in1_, LOW);
  digitalWrite(in2_, LOW);
  analogWrite(ena_, 0);

  digitalWrite(in3_, LOW);
  digitalWrite(in4_, LOW);
  analogWrite(enb_, 0);
}
