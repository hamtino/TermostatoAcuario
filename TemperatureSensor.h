#ifndef TEMPERATURE_SENSOR_H
#define TEMPERATURE_SENSOR_H

#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>

/*
 * Sonda DS18B20 con lectura NO bloqueante, media movil y filtro de picos.
 * - update() lanza la conversion y lee el resultado cuando esta lista,
 *   sin detener el resto del programa.
 * - Una lectura que "salte" mas de SPIKE_LIMIT_C respecto a la anterior
 *   se descarta (protege contra interferencias/fallos).
 * - getTemp() devuelve la media de las ultimas SMOOTHING lecturas validas.
 */
class TemperatureSensor {
  public:
    explicit TemperatureSensor(uint8_t oneWirePin);

    void begin();
    void update();

    float getTemp() const { return _avg; }
    bool isConnected() const { return _connected; }

  private:
    static constexpr uint8_t SMOOTHING = 5;
    static constexpr float SPIKE_LIMIT_C = 2.0f;
    static constexpr unsigned long CONVERSION_MS = 800;   // conversion de 12 bits
    static constexpr unsigned long READ_INTERVAL_MS = 300;

    OneWire _oneWire;
    DallasTemperature _sensors;

    float _temp;          // ultima lectura cruda valida
    float _avg;           // media movil
    float _samples[SMOOTHING];
    uint8_t _sampleIdx;
    uint8_t _samplesFilled;
    float _lastValidRaw;
    bool _connected;
    bool _requesting;
    unsigned long _lastAction;
    unsigned long _interval;
};

#endif // TEMPERATURE_SENSOR_H
