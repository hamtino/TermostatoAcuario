#include "TemperatureSensor.h"

TemperatureSensor::TemperatureSensor(uint8_t oneWirePin)
  : _oneWire(oneWirePin),
    _sensors(&_oneWire),
    _temp(-127.0f),
    _avg(-127.0f),
    _samples{0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    _sampleIdx(0),
    _samplesFilled(0),
    _lastValidRaw(-127.0f),
    _connected(false),
    _requesting(false),
    _lastAction(0),
    _interval(READ_INTERVAL_MS) {}

void TemperatureSensor::begin() {
  _sensors.begin();
  _sensors.setResolution(12);
}

void TemperatureSensor::update() {
  if (millis() - _lastAction < _interval) return;
  _lastAction = millis();

  if (!_requesting) {
    _sensors.requestTemperatures();
    _interval = CONVERSION_MS;   // esperar a que termine la conversion
    _requesting = true;
    return;
  }

  _requesting = false;
  _interval = READ_INTERVAL_MS;

  float t = _sensors.getTempCByIndex(0);
  if (t == DEVICE_DISCONNECTED_C) {
    _connected = false;
    _temp = -127.0f;
    return;
  }

  _connected = true;
  _temp = t;

  // Filtro de picos: ignora saltos bruscos (interferencia o sensor defectuoso)
  if (_lastValidRaw != -127.0f && fabsf(t - _lastValidRaw) > SPIKE_LIMIT_C) {
    return;
  }
  _lastValidRaw = t;

  // Media movil de las ultimas SMOOTHING lecturas validas
  _samples[_sampleIdx] = t;
  _sampleIdx = (_sampleIdx + 1) % SMOOTHING;
  if (_samplesFilled < SMOOTHING) _samplesFilled++;

  float sum = 0.0f;
  for (uint8_t i = 0; i < SMOOTHING; i++) sum += _samples[i];
  _avg = sum / (float)_samplesFilled;
}
