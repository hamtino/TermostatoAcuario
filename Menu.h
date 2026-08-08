#ifndef MENU_H
#define MENU_H

#include <Arduino.h>

/*
 * Items del menu de usuario.
 * Cada item tiene etiqueta, paso de edicion, limites y formato de visualizacion.
 * Tanto la logica (.ino) como la pantalla (Display) usan esta tabla.
 */
enum MenuItem {
  MI_TARGET,
  MI_HYST,
  MI_OFFSET,
  MI_MODE,
  MI_ALARM_HI,
  MI_ALARM_LO,
  MI_SAFETY_MAX,
  MI_NIGHT,
  MI_NIGHT_TARGET,
  MI_NIGHT_START,
  MI_NIGHT_END,
  MI_COUNT
};

struct MenuInfo {
  const char* label;
  float step;
  float min;
  float max;
  bool isBool;   // se muestra como ON/OFF y se alterna con cualquier boton
  bool isHour;   // se muestra como entero de 2 digitos (0-23)
};

const MenuInfo MENU_TABLE[MI_COUNT] = {
  {"Temp objetivo",  0.1f,  15.0f, 35.0f, false, false},
  {"Histeresis",     0.1f,   0.1f,  2.0f, false, false},
  {"Calibracion",    0.1f,  -5.0f,  5.0f, false, false},
  {"Modo",           1.0f,   0.0f,  1.0f, true,  false},
  {"Alarma max",     0.1f,  18.0f, 40.0f, false, false},
  {"Alarma min",     0.1f,   5.0f, 35.0f, false, false},
  {"Lim. seguridad", 0.1f,  30.0f, 45.0f, false, false},
  {"Noche",          1.0f,   0.0f,  1.0f, true,  false},
  {"Temp noche",     0.1f,  10.0f, 35.0f, false, false},
  {"Inicio noche",   1.0f,   0.0f, 23.0f, false, true},
  {"Fin noche",      1.0f,   0.0f, 23.0f, false, true},
};

#endif // MENU_H
