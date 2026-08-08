#include "Button.h"

Button::Button(uint8_t pin)
  : _pin(pin),
    _lastRaw(HIGH),
    _isPressed(false),
    _wasPressed(false),
    _justPressed(false),
    _justRepeated(false),
    _lastChange(0),
    _lastRepeat(0) {}

void Button::begin() {
  pinMode(_pin, INPUT_PULLUP);
}

void Button::update() {
  bool raw = (digitalRead(_pin) == LOW);   // pulsado = LOW
  unsigned long now = millis();

  if (raw != _lastRaw) {
    _lastRaw = raw;
    _lastChange = now;
  }

  bool stable = (now - _lastChange >= DEBOUNCE_MS);
  _isPressed = stable && raw;

  if (_isPressed && !_wasPressed) {        // flanco de bajada
    _justPressed = true;
    _lastRepeat = now;
  }
  _wasPressed = _isPressed;

  if (_isPressed && now - _lastRepeat >= REPEAT_MS) {  // auto-repeticion
    _justRepeated = true;
    _lastRepeat = now;
  }
}

bool Button::pressed() {
  bool p = _justPressed;
  _justPressed = false;
  return p;
}

bool Button::repeated() {
  bool r = _justRepeated;
  _justRepeated = false;
  return r;
}

bool Button::isPressed() const {
  return _isPressed;
}
