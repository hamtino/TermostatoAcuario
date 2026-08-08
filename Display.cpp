#include "Display.h"
#include <Wire.h>

Display::Display(uint8_t i2cAddr)
  : _oled(WIDTH, HEIGHT, &Wire, -1),
    _addr(i2cAddr) {}

void Display::begin() {
  if (!_oled.begin(SSD1306_SWITCHCAPVCC, _addr)) {
    _addr = 0x3D;   // algunos paneles usan la direccion alternativa
    _oled.begin(SSD1306_SWITCHCAPVCC, _addr);
  }
  _oled.clearDisplay();
  _oled.display();
}

const char* Display::modeText(const Config& cfg) const {
  return cfg.mode ? "MANUAL" : "AUTO";
}

void Display::drawHome(const Config& cfg, const HomeInfo& info) {
  _oled.clearDisplay();
  _oled.setTextColor(SSD1306_WHITE);
  _oled.setTextSize(1);

  // Fila superior: modo (izquierda) y estado (derecha)
  _oled.setCursor(0, 0);
  _oled.print(modeText(cfg));
  _oled.setCursor(88, 0);
  if (!info.sensorOK) {
    _oled.print("SENSOR!");
  } else if (info.alarm) {
    _oled.print(info.blink ? "ALARMA" : "      ");
  } else {
    _oled.print("OK");
  }

  // Temperatura en grande
  char buf[10];
  dtostrf(info.sensorOK ? info.temp : 0.0f, 5, 1, buf);
  _oled.setTextSize(3);
  _oled.setCursor(15, 14);
  _oled.print(buf);
  _oled.setTextSize(1);
  _oled.setCursor(108, 22);
  _oled.print("C");

  // Objetivo efectivo (con indicador de noche)
  _oled.setCursor(0, 40);
  _oled.print("OBJ:");
  dtostrf(info.night ? cfg.nightTarget : cfg.target, 5, 1, buf);
  _oled.print(buf);
  if (info.night) _oled.print(" N");

  // Maximos / minimos del dia
  _oled.setCursor(0, 49);
  _oled.print("MAX ");
  dtostrf(info.dayMax, 5, 1, buf);
  _oled.print(buf);
  _oled.print(" MIN ");
  dtostrf(info.dayMin, 5, 1, buf);
  _oled.print(buf);

  // Estado / alarma
  _oled.setCursor(0, 58);
  if (!info.sensorOK) {
    _oled.print("ERROR DE SENSOR");
  } else if (info.critical) {
    _oled.print(info.blink ? "SOBRECALENTADO" : "              ");
  } else if (info.alarm) {
    _oled.print(info.blink ? "!! ALARMA !!" : "             ");
  } else if (cfg.mode) {
    _oled.print(info.heaterOn ? "MANUAL: CAL. ON " : "MANUAL: CAL. OFF");
  } else {
    _oled.print(info.heaterOn ? "CALENTANDO" : "ESPERANDO");
  }

  _oled.display();
}

void Display::drawMenu(MenuItem cursor) {
  _oled.clearDisplay();
  _oled.setTextColor(SSD1306_WHITE);
  _oled.setTextSize(1);

  _oled.setCursor(0, 0);
  _oled.print("MENU");

  // Ventana con scroll para que el cursor siempre sea visible
  int start = cursor >= MENU_VISIBLE ? cursor - (MENU_VISIBLE - 1) : 0;
  for (int i = 0; i < MENU_VISIBLE; i++) {
    int item = start + i;
    if (item >= MI_COUNT) break;
    int y = 12 + i * 10;
    _oled.setCursor(0, y);
    _oled.print(cursor == item ? '>' : ' ');
    _oled.print(' ');
    _oled.print(MENU_TABLE[item].label);
  }

  _oled.setCursor(0, 56);
  _oled.print("SET=editar MODE=salir");
  _oled.display();
}

void Display::drawEdit(MenuItem item, const Config& cfg) {
  const MenuInfo& info = MENU_TABLE[item];

  _oled.clearDisplay();
  _oled.setTextColor(SSD1306_WHITE);
  _oled.setTextSize(1);

  // Nombre del item
  _oled.setCursor(20, 8);
  _oled.print(info.label);

  // Valor en grande
  _oled.setTextSize(2);
  _oled.setCursor(20, 22);
  if (info.isBool) {
    _oled.print(cfg.getItem(item) >= 0.5f ? "ON" : "OFF");
  } else {
    char buf[8];
    if (info.isHour) {
      sprintf(buf, "%02d", (int)cfg.getItem(item));
    } else {
      dtostrf(cfg.getItem(item), 5, 1, buf);
    }
    _oled.print(buf);
  }

  _oled.setTextSize(1);
  _oled.setCursor(0, 56);
  _oled.print("SET=guardar MODE=cancel");
  _oled.display();
}
