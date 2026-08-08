/***************************************************************
 * TERMOSTATO PARA ACUARIO - Arduino Pro Mini
 *
 * Estructura por clases:
 *   Button.cpp/h            - botones con debounce y auto-repeticion
 *   Config.cpp/h            - parametros en EEPROM (alarmas, noche, PID)
 *   Menu.h                  - tabla de items del menu
 *   PidController.cpp/h     - control PID con anti-windup
 *   TemperatureSensor.cpp/h - sonda DS18B20 con media movil y filtro
 *   Display.cpp/h           - pantalla OLED 128x64 (SSD1306 I2C)
 *
 * Funciones:
 *   - Control PID proporcional al tiempo (modo AUTO)
 *   - Lado seguro: limite de emergencia, alarma sonora y filtro de picos
 *   - Anti-ciclos del rele (protege el rele y el calentador)
 *   - Perfil dia/noche y registro de maximos/minimos del dia
 *   - Watchdog: reinicio automatico si el programa se cuelga
 ***************************************************************/

#include "Button.h"
#include "Config.h"
#include "Display.h"
#include "Menu.h"
#include "PidController.h"
#include "TemperatureSensor.h"
#include <avr/wdt.h>

// ==================== PINES ====================
#define PIN_TEMP        2    // DS18B20 (DATA). Requiere pull-up de 4.7 kOhm a VCC
#define PIN_RELAY       7    // Entrada IN del modulo rele
#define PIN_LED         13   // LED integrado: indica calentador activo
#define PIN_BUZZER      9    // Buzzer de alarma (activo o pasivo)

#define PIN_BTN_SET     3    // Entrar al menu / confirmar
#define PIN_BTN_UP      4    // Subir / incrementar
#define PIN_BTN_DOWN    5    // Bajar / decrementar
#define PIN_BTN_MODE    6    // Cambiar modo Auto/Manual / volver

// La mayoria de modulos de rele se activan con nivel BAJO (LOW).
// Si el tuyo se activa con ALTO (HIGH), cambia este valor.
#define RELAY_ACTIVE  LOW
#define RELAY_INACTIVE !RELAY_ACTIVE

// ==================== AJUSTES ====================
// Control PID (salida = ciclo de trabajo 0..1)
#define PID_CYCLE_MS   60000UL
#define PID_KP         0.10f
#define PID_KI         0.002f
#define PID_KD         0.05f

// Tiempo minimo entre conmutaciones del rele
#define MIN_ON_MS      10000UL
#define MIN_OFF_MS     10000UL

// Reloj basado en millis: se asume que el arranque ocurre a esta hora
#define BOOT_HOUR      6

// Watchdog (tiempo sin wdt_reset() antes de reiniciar)
#define WDT_TIMEOUT    WDTO_8S

// ==================== OBJETOS ====================
TemperatureSensor tempSensor(PIN_TEMP);
Button setBtn(PIN_BTN_SET);
Button upBtn(PIN_BTN_UP);
Button downBtn(PIN_BTN_DOWN);
Button modeBtn(PIN_BTN_MODE);
Config config;
Display display(0x3C);
PidController pid(PID_KP, PID_KI, PID_KD);

// ==================== MAQUINA DE ESTADOS ====================
enum State { STATE_HOME, STATE_MENU, STATE_EDIT };
State state = STATE_HOME;
MenuItem menuIndex = MI_TARGET;

// ==================== ESTADO DEL CALENTADOR ====================
bool heaterOn = false;
bool autoActive = false;          // el PID esta tomando el control
unsigned long lastHeaterChange = 0;
unsigned long lastPid = 0;
float pidDuty = 0.0f;

// ==================== ALARMAS ====================
enum AlarmKind { ALARM_NONE, ALARM_WARN, ALARM_CRIT };
AlarmKind alarm = ALARM_NONE;
bool buzzerOn = false;

// ==================== EXTREMOS DEL DIA ====================
float dayMax = -127.0f;
float dayMin = 999.0f;
unsigned long dayStart = 0;

// ==================== APOYO ====================
uint8_t currentHour() {
  return (uint8_t)(((millis() / 3600000UL) + BOOT_HOUR) % 24);
}

void setHeater(bool on) {
  heaterOn = on;
  digitalWrite(PIN_RELAY, on ? RELAY_ACTIVE : RELAY_INACTIVE);
  digitalWrite(PIN_LED, on ? HIGH : LOW);
}

// Solicita un estado al calentador respetando los anti-ciclos del rele
void requestHeater(bool on) {
  unsigned long now = millis();
  if (on && !heaterOn && (now - lastHeaterChange) < MIN_OFF_MS) return;
  if (!on && heaterOn && (now - lastHeaterChange) < MIN_ON_MS) return;
  if (on != heaterOn) {
    lastHeaterChange = now;
    setHeater(on);
  }
}

// Estado de alarma: fallo de sensor, limite de seguridad o rango de aviso
void updateAlarm() {
  bool ok = tempSensor.isConnected();
  float t = ok ? config.correctedTemp(tempSensor.getTemp()) : -127.0f;

  if (!ok || t >= config.safetyMax)       alarm = ALARM_CRIT;
  else if (t >= config.alarmHi || t <= config.alarmLo) alarm = ALARM_WARN;
  else                                    alarm = ALARM_NONE;
}

void setBuzzer(bool on) {
  if (on == buzzerOn) return;
  buzzerOn = on;
  if (on) tone(PIN_BUZZER, 4000);
  else    noTone(PIN_BUZZER);
}

// Alarma grave: tono continuo. Alarma de aviso: pitidos intermitentes.
void updateBuzzer() {
  if (alarm == ALARM_NONE) {
    setBuzzer(false);
  } else if (alarm == ALARM_CRIT) {
    setBuzzer(true);
  } else {
    setBuzzer((millis() % 1000) < 100);
  }
}

void updateDailyExtremes(float t) {
  if (t > dayMax) dayMax = t;
  if (t < dayMin) dayMin = t;
  if (millis() - dayStart >= 86400000UL) {   // nueva ventana de 24 h
    dayStart = millis();
    dayMax = t;
    dayMin = t;
  }
}

// Control PID proporcional al tiempo: cada ciclo, calcula el duty y lo
// aplica a lo largo del ciclo (onTime = duty * ciclo).
void runAutoControl() {
  unsigned long now = millis();
  if (now - lastPid >= PID_CYCLE_MS) {
    float dt = (now - lastPid) / 1000.0f;
    if (dt > 120.0f) dt = PID_CYCLE_MS / 1000.0f;
    if (dt <= 0.0f) dt = 0.5f;

    pidDuty = pid.update(config.effectiveTarget(currentHour()),
                         tempSensor.getTemp(), dt);
    lastPid = now;
  }
  unsigned long onMs = (unsigned long)(pidDuty * (float)PID_CYCLE_MS);
  requestHeater((now - lastPid) < onMs);
}

// Gobierna el calentador segun modo, seguridad y PID
void updateHeater() {
  bool ok = tempSensor.isConnected();
  float t = ok ? config.correctedTemp(tempSensor.getTemp()) : -127.0f;

  if (!ok || t >= config.safetyMax) {        // apagado forzado por seguridad
    setHeater(false);
    autoActive = false;
    return;
  }

  if (config.mode) {                         // modo MANUAL (botones)
    autoActive = false;
    return;
  }

  if (!autoActive) {                         // entrar en AUTO: reiniciar PID
    pid.reset();
    lastPid = millis() - PID_CYCLE_MS;
    autoActive = true;
  }
  runAutoControl();
}

// ==================== BOTONES ====================
void handleButtons() {
  switch (state) {

    // ---------------- PANTALLA PRINCIPAL ----------------
    case STATE_HOME:
      if (setBtn.pressed()) {
        state = STATE_MENU;
        menuIndex = MI_TARGET;
      }
      else if (modeBtn.pressed()) {
        config.mode = !config.mode;              // alternar AUTO/MANUAL
        config.save();
        if (!config.mode) {
          setHeater(false);
          pid.reset();
          autoActive = false;
        }
      }
      else if (config.mode) {
        // En modo MANUAL, UP enciende y DOWN apaga el calentador
        if (upBtn.pressed()) setHeater(true);
        if (downBtn.pressed()) setHeater(false);
      }
      break;

    // ---------------- MENU ----------------
    case STATE_MENU:
      if (setBtn.pressed()) {
        state = STATE_EDIT;                      // entrar a editar el item
      }
      else if (modeBtn.pressed()) {
        state = STATE_HOME;
      }
      else if (upBtn.pressed() || upBtn.repeated()) {
        menuIndex = (MenuItem)((menuIndex + 1) % MI_COUNT);
      }
      else if (downBtn.pressed() || downBtn.repeated()) {
        menuIndex = (MenuItem)((menuIndex + MI_COUNT - 1) % MI_COUNT);
      }
      break;

    // ---------------- EDICION ----------------
    case STATE_EDIT:
      if (setBtn.pressed()) {
        config.save();
        state = STATE_MENU;
      }
      else if (modeBtn.pressed()) {
        state = STATE_MENU;                      // cancelar sin guardar
      }
      else {
        bool up   = upBtn.pressed()   || upBtn.repeated();
        bool down = downBtn.pressed() || downBtn.repeated();
        editValue(up, down);
      }
      break;
  }
}

// Ajusta el valor del item en edicion (paso y limites de MENU_TABLE)
void editValue(bool up, bool down) {
  const MenuInfo& info = MENU_TABLE[menuIndex];
  float v = config.getItem(menuIndex);

  if (info.isBool) {
    if (up || down) v = (v >= 0.5f) ? 0.0f : 1.0f;
  } else {
    if (up) v += info.step;
    if (down) v -= info.step;
  }
  config.setItem(menuIndex, v);
}

// ==================== PANTALLA ====================
void render() {
  switch (state) {
    case STATE_HOME: {
      HomeInfo info;
      info.sensorOK = tempSensor.isConnected();
      info.temp = info.sensorOK ? config.correctedTemp(tempSensor.getTemp()) : -127.0f;
      info.heaterOn = heaterOn;
      info.alarm = (alarm != ALARM_NONE);
      info.critical = (alarm == ALARM_CRIT);
      info.blink = ((millis() / 500) & 1) == 1;
      info.night = config.nightEnabled && config.isNight(currentHour());
      info.dayMax = dayMax;
      info.dayMin = dayMin;
      display.drawHome(config, info);
      break;
    }
    case STATE_MENU: display.drawMenu(menuIndex); break;
    case STATE_EDIT: display.drawEdit(menuIndex, config); break;
  }
}

// ==================== SETUP / LOOP ====================
void setup() {
  pinMode(PIN_RELAY, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  setHeater(false);

  setBtn.begin();
  upBtn.begin();
  downBtn.begin();
  modeBtn.begin();

  config.load();
  tempSensor.begin();
  display.begin();

  lastPid = millis() - PID_CYCLE_MS;   // primer calculo del PID inmediato
  dayStart = millis();

  wdt_enable(WDT_TIMEOUT);             // reinicio automatico ante cuelgues
}

void loop() {
  wdt_reset();

  tempSensor.update();
  setBtn.update();
  upBtn.update();
  downBtn.update();
  modeBtn.update();

  handleButtons();
  updateAlarm();
  updateHeater();
  updateBuzzer();
  if (tempSensor.isConnected()) {
    updateDailyExtremes(config.correctedTemp(tempSensor.getTemp()));
  }
  render();
}
