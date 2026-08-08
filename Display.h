#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>
#include <Adafruit_SSD1306.h>
#include "Config.h"
#include "Menu.h"

// Datos que necesita la pantalla principal (los calcula el .ino)
struct HomeInfo {
  float temp;        // temperatura corregida y suavizada
  bool sensorOK;
  bool heaterOn;
  bool alarm;        // hay alguna alarma activa
  bool critical;     // alarma grave (seguridad / fallo de sensor)
  bool blink;        // fase de parpadeo (0/1)
  bool night;        // perfil nocturno activo
  float dayMax;
  float dayMin;
};

/*
 * Pantalla OLED 128x64 (SSD1306) por I2C.
 * Solo dibuja: la logica de estados vive en el sketch principal.
 */
class Display {
  public:
    explicit Display(uint8_t i2cAddr);

    void begin();

    void drawHome(const Config& cfg, const HomeInfo& info);
    void drawMenu(MenuItem cursor);
    void drawEdit(MenuItem item, const Config& cfg);

  private:
    static constexpr int WIDTH = 128;
    static constexpr int HEIGHT = 64;
    static constexpr int MENU_VISIBLE = 5;

    Adafruit_SSD1306 _oled;
    uint8_t _addr;

    const char* modeText(const Config& cfg) const;
};

#endif // DISPLAY_H
