#include "Config.h"

void Config::load() {
  uint16_t magic;
  EEPROM.get(EEPROM_OFFSET, magic);
  if (magic != MAGIC) {
    save();   // primera ejecucion o version nueva: guarda los valores por defecto
    return;
  }
  EEPROM.get(EEPROM_OFFSET + 2, *this);
}

void Config::save() {
  EEPROM.put(EEPROM_OFFSET, MAGIC);
  EEPROM.put(EEPROM_OFFSET + 2, *this);
}

float Config::correctedTemp(float raw) const {
  return raw + offset;
}

bool Config::isNight(uint8_t hour) const {
  if (nightStartH == nightEndH) return false;   // ventana anulada
  if (nightStartH < nightEndH) return hour >= nightStartH && hour < nightEndH;
  return hour >= nightStartH || hour < nightEndH;   // cruza la medianoche
}

float Config::effectiveTarget(uint8_t hour) const {
  return (nightEnabled && isNight(hour)) ? nightTarget : target;
}

float Config::getItem(MenuItem item) const {
  switch (item) {
    case MI_TARGET:       return target;
    case MI_HYST:         return hyst;
    case MI_OFFSET:       return offset;
    case MI_MODE:         return mode ? 1.0f : 0.0f;
    case MI_ALARM_HI:     return alarmHi;
    case MI_ALARM_LO:     return alarmLo;
    case MI_SAFETY_MAX:   return safetyMax;
    case MI_NIGHT:        return nightEnabled ? 1.0f : 0.0f;
    case MI_NIGHT_TARGET: return nightTarget;
    case MI_NIGHT_START:  return (float)nightStartH;
    case MI_NIGHT_END:    return (float)nightEndH;
    default:              return 0.0f;
  }
}

void Config::setItem(MenuItem item, float value) {
  value = constrain(value, MENU_TABLE[item].min, MENU_TABLE[item].max);
  switch (item) {
    case MI_TARGET:       target = value;            break;
    case MI_HYST:         hyst = value;              break;
    case MI_OFFSET:       offset = value;            break;
    case MI_MODE:         mode = (value >= 0.5f);    break;
    case MI_ALARM_HI:     alarmHi = value;           break;
    case MI_ALARM_LO:     alarmLo = value;           break;
    case MI_SAFETY_MAX:   safetyMax = value;         break;
    case MI_NIGHT:        nightEnabled = (value >= 0.5f); break;
    case MI_NIGHT_TARGET: nightTarget = value;       break;
    case MI_NIGHT_START:  nightStartH = (int)value;  break;
    case MI_NIGHT_END:    nightEndH = (int)value;    break;
    default:              break;
  }
}
