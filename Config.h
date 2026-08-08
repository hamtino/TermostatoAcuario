#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <EEPROM.h>
#include "Menu.h"

/*
 * Parametros de usuario del termostato.
 * Se guardan en la EEPROM y sobreviven al reinicio.
 */
class Config {
  public:
    float target = 26.0;  // temperatura objetivo diurna en grados C
    float hyst   = 0.5;   // histeresis (se mantiene por compatibilidad/fallback)
    float offset = 0.0;   // calibracion del sensor (suma/resta grados)
    bool  mode   = false; // false = AUTO, true = MANUAL

    float alarmHi   = 29.0;  // alarma sonora por exceso
    float alarmLo   = 20.0;  // alarma sonora por defecto
    float safetyMax = 32.0;  // limite duro: apaga el calentador y avisa

    bool  nightEnabled = false; // perfil dia/noche
    float nightTarget  = 24.0;  // objetivo nocturno
    int   nightStartH  = 22;    // hora de inicio de la noche (0-23)
    int   nightEndH    = 6;     // hora de fin de la noche (0-23)

    // Carga desde EEPROM; en la primera ejecucion guarda los valores por defecto
    void load();
    void save();

    float correctedTemp(float raw) const;
    bool isNight(uint8_t hour) const;
    float effectiveTarget(uint8_t hour) const;

    // Lectura/escritura de items del menu (con limites de MENU_TABLE)
    float getItem(MenuItem item) const;
    void setItem(MenuItem item, float value);

  private:
    static constexpr uint16_t MAGIC = 0xACA7;
    static constexpr int EEPROM_OFFSET = 0;
};

#endif // CONFIG_H
