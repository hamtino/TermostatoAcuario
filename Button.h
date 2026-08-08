#ifndef BUTTON_H
#define BUTTON_H

#include <Arduino.h>

/*
 * Boton pulsante con anti-rebotes (debounce) y auto-repeticion.
 * Se conecta entre el pin y GND usando el pull-up interno.
 */
class Button {
  public:
    explicit Button(uint8_t pin);

    void begin();
    // Llamar una vez por cada vuelta del loop
    void update();

    // Pulsacion individual detectada (con debounce)
    bool pressed();
    // Repeticion mientras se mantiene pulsado (para ajustes rapidos)
    bool repeated();
    bool isPressed() const;

  private:
    uint8_t _pin;
    bool _lastRaw;
    bool _isPressed;
    bool _wasPressed;
    bool _justPressed;
    bool _justRepeated;
    unsigned long _lastChange;
    unsigned long _lastRepeat;

    static constexpr unsigned long DEBOUNCE_MS = 30;
    static constexpr unsigned long REPEAT_MS = 350;
};

#endif // BUTTON_H
