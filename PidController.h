#ifndef PID_CONTROLLER_H
#define PID_CONTROLLER_H

#include <Arduino.h>

/*
 * Controlador PID discreto con anti-windup.
 * La salida se acota entre los limites (por defecto 0..1) y se interpreta
 * como ciclo de trabajo (duty) para un calentador gobernado por rele.
 */
class PidController {
  public:
    PidController(float kp, float ki, float kd);

    void reset();
    void setOutputLimits(float minOut, float maxOut);

    // target/measured en grados C, dt en segundos. Devuelve duty entre 0..1.
    float update(float target, float measured, float dt);

  private:
    float _kp, _ki, _kd;
    float _integral;
    float _prevError;
    float _outMin, _outMax;
};

#endif // PID_CONTROLLER_H
