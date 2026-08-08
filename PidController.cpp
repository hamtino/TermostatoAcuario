#include "PidController.h"

PidController::PidController(float kp, float ki, float kd)
  : _kp(kp), _ki(ki), _kd(kd),
    _integral(0.0f), _prevError(0.0f),
    _outMin(0.0f), _outMax(1.0f) {}

void PidController::reset() {
  _integral = 0.0f;
  _prevError = 0.0f;
}

void PidController::setOutputLimits(float minOut, float maxOut) {
  _outMin = minOut;
  _outMax = maxOut;
}

float PidController::update(float target, float measured, float dt) {
  if (dt <= 0.0f) dt = 1.0f;

  float error = target - measured;

  _integral += error * dt;
  _integral = constrain(_integral, _outMin, _outMax);   // anti-windup

  float derivative = (error - _prevError) / dt;
  _prevError = error;

  float output = _kp * error + _ki * _integral + _kd * derivative;
  return constrain(output, _outMin, _outMax);
}
