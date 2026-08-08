# Termostato para Acuario (Arduino Pro Mini)

Controlador de temperatura para acuario construido sobre **Arduino Pro Mini**,
con sonda **DS18B20**, pantalla **OLED 128x64 (SSD1306, I2C)** y **4 botones
pulsantes** que gobiernan el calentador a traves de un modulo rele.

El firmware esta organizado en clases separadas y compila con **arduino-cli**
(verificado: flash 86%, RAM 54% en ATmega328P 5V/16MHz).

---

## Caracteristicas

- Control automatico con **PID proporcional al tiempo** (modo AUTO).
- Modo **manual** para forzar el calentador ON/OFF con los botones.
- **Seguridad**:
  - Limite duro de emergencia (`safetyMax`) que apaga el calentador.
  - Alarma sonora con buzzer (intermitente = aviso, continua = critico).
  - Apagado del calentador si el sensor falla.
  - Filtro de picos: lecturas espurias del sensor se descartan.
  - Watchdog: reinicio automatico si el programa se cuelga.
- **Anti-ciclos** del rele (tiempo minimo entre conmutaciones).
- **Perfil dia/noche** con objetivo nocturno configurable.
- Registro de **maximos/minimos** de las ultimas 24 h.
- Calibracion del sensor (offset).
- Parametros persistentes en **EEPROM**.

---

## Componentes necesarios

| Componente                | Cantidad |
|---------------------------|----------|
| Arduino Pro Mini (5V/16MHz) | 1      |
| Sonda DS18B20 impermeable  | 1        |
| Resistor 4.7 kOhm          | 1        |
| Pantalla OLED 128x64 I2C (SSD1306) | 1 |
| Modulo rele (5V, activo LOW)| 1       |
| Buzzer (activo o pasivo)   | 1 (opcional) |
| Botones pulsantes          | 4        |
| Fuente de alimentacion     | 1        |

---

## Conexiones

```
  Arduino Pro Mini
  +---------------+            +-----------------+
  |   D2  --------> DATA (amarillo)   DS18B20   |
  |   VCC -----------> VCC (rojo)   +------------+
  |   GND -----------> GND (negro)
  |             (pull-up 4.7k entre DATA y VCC)
  |
  |   A4 (SDA) ----> SDA      OLED 128x64 (I2C)
  |   A5 (SCL) ----> SCL
  |   VCC    ----> VCC
  |   GND    ----> GND
  |
  |   D7    ----> IN          Modulo rele
  |   VCC   ----> VCC         NO --+-- calentador --+-- red 110/220V
  |   GND   ----> GND         COM -----------------+
  |
  |   D9    ----> +           Buzzer (opcional)
  |   GND   ----> -
  |
  |   D3    ----> boton SET    (cada boton: pin -> boton -> GND)
  |   D4    ----> boton UP
  |   D5    ----> boton DOWN
  |   D6    ----> boton MODE
  +---------------+
```

### Tabla de pines

| Funcion                           | Pin Pro Mini |
|-----------------------------------|--------------|
| DS18B20 (DATA)                    | D2           |
| Rele (IN)                         | D7           |
| LED integrado (estado calentador) | D13          |
| Buzzer de alarma                  | D9           |
| Boton SET (menu/confirmar)        | D3           |
| Boton UP (subir/incrementar)      | D4           |
| Boton DOWN (bajar/decrementar)    | D5           |
| Boton MODE (auto/manual / volver) | D6           |
| OLED SDA (I2C)                    | A4           |
| OLED SCL (I2C)                    | A5           |

### Notas de cableado

- **DS18B20**: si usas un modulo listo, el pull-up de 4.7 kOhm ya viene
  incluido.
- **OLED**: la mayoria de paneles SSD1306 traen regulador y toleran 5V. Si el
  tuyo es estrictamente de 3.3V, alimenta el VCC con 3.3V y usa un Pro Mini
  3.3V/8MHz o un convertidor de niveles.
- **Rele**: la mayoria de modulos se activan en nivel **BAJO (LOW)**. Si el
  tuyo se activa en ALTO, cambia `RELAY_ACTIVE` a `HIGH` en el sketch.
  Conecta **NO y COM** en serie con el calentador. Trabaja siempre con la red
  **desconectada**.
- **Botones**: usan el pull-up interno; no necesitan resistencias externas.

---

## Estructura del proyecto

| Archivo                      | Contenido                                     |
|------------------------------|-----------------------------------------------|
| `TermostatoAcuario.ino`      | Pines, maquina de estados, PID, alarmas, WDT  |
| `Button.h` / `Button.cpp`    | Botones con anti-rebotes y auto-repeticion    |
| `Config.h` / `Config.cpp`    | Parametros de usuario en EEPROM               |
| `Menu.h`                     | Tabla de items del menu (label, paso, limites)|
| `PidController.h` / `.cpp`   | Control PID con anti-windup                   |
| `TemperatureSensor.h` / `.cpp` | DS18B20 con media movil y filtro de picos   |
| `Display.h` / `Display.cpp`  | Pantalla OLED (inicio, menu, edicion)         |

---

## Instalacion

### Librerias (via gestor de librerias del IDE o arduino-cli)

1. Adafruit GFX Library
2. Adafruit SSD1306
3. OneWire
4. DallasTemperature

```bash
arduino-cli lib install "Adafruit GFX Library" "Adafruit SSD1306" OneWire DallasTemperature
```

### Compilar y subir

```bash
arduino-cli core install arduino:avr
arduino-cli compile --fqbn arduino:avr:pro:cpu=16MHzatmega328 TermostatoAcuario
arduino-cli upload -p /dev/ttyUSB0 --fqbn arduino:avr:pro:cpu=16MHzatmega328 TermostatoAcuario
```

> En el IDE: placa **Arduino Pro or Pro Mini** -> **ATmega328P (5V, 16 MHz)**.

---

## Uso

### Pantalla principal

```
AUTO     OK          <- modo y estado (ALARMA si hay aviso, SENSOR! si falla)
       26.5 C        <- temperatura (grande)
OBJ:  26.0 N         <- objetivo efectivo (N = perfil nocturno activo)
MAX 27.0  MIN 24.0   <- extremos de las ultimas 24 h
CALENTANDO           <- estado del calentador / alarma / error de sensor
```

- **MODE**: alterna AUTO / MANUAL (guardado en EEPROM).
- **Modo MANUAL**: UP enciende, DOWN apaga.
- **SET**: abre el menu.

### Menu

UP/DOWN navegan (con scroll), SET entra a editar, MODE vuelve/cancela.
En edicion, mantener pulsado acelera el ajuste. SET guarda.

| Item             | Descripcion                          | Rango    | Defecto |
|------------------|--------------------------------------|----------|---------|
| Temp objetivo    | Temperatura diurna                   | 15-35 C  | 26.0    |
| Histeresis       | (reservada)                          | 0.1-2.0  | 0.5     |
| Calibracion      | Offset del sensor                    | -5..5    | 0.0     |
| Modo             | AUTO / MANUAL                        | -        | AUTO    |
| Alarma max       | Aviso sonoro por exceso              | 18-40 C  | 29.0    |
| Alarma min       | Aviso sonoro por defecto             | 5-35 C   | 20.0    |
| Lim. seguridad   | Apaga el calentador y avisa          | 30-45 C  | 32.0    |
| Noche            | Activa perfil dia/noche              | ON/OFF   | OFF     |
| Temp noche       | Objetivo nocturno                    | 10-35 C  | 24.0    |
| Inicio noche     | Hora de inicio de la noche           | 0-23     | 22      |
| Fin noche        | Hora de fin de la noche              | 0-23     | 6       |

### Alarmas

- **Pitido intermitente**: la temperatura salio de `Alarma min/max`.
- **Tono continuo**: `Lim. seguridad` superado (el calentador se apaga) o
  fallo del sensor. La pantalla muestra `SOBRECALENTADO` / `ERROR DE SENSOR`.

---

## Notas de diseno

- **Reloj dia/noche**: no hay RTC. Se toma `BOOT_HOUR` (defecto 6 = arranque
  a las 06:00) y se calcula la hora con `millis()`. Cambia `BOOT_HOUR` en el
  sketch si tu arranque es a otra hora. La ventana nocturna cruza la
  medianoche (p. ej. 22:00 -> 06:00).
- **PID**: constantes de sintonizacion al inicio del sketch (`PID_KP`,
  `PID_KI`, `PID_KD`, ciclo de 60 s). Si oscila, baja `PID_KP`; si es lento,
  sube `PID_KI`. La salida es un ciclo de trabajo aplicado a lo largo del
  ciclo; el anti-ciclo del rele (10 s) protege la conmutacion.
- **EEPROM**: los cambios se guardan solo al confirmar con SET. El magic
  number de version fuerza valores por defecto si el esquema cambia.
- **Watchdog**: reinicia la placa si el programa no responde en 8 s.

---

## Solucion de problemas

| Sintoma                              | Causa probable / solucion                          |
|--------------------------------------|----------------------------------------------------|
| `SENSOR!` en pantalla                | Cableado o pull-up del DS18B20. Verifica 4.7 kOhm. |
| Pantalla en blanco                   | Direccion I2C no es 0x3C; el codigo intenta 0x3D. Verifica SDA/SCL. |
| El rele siempre activo               | `RELAY_ACTIVE` en `LOW`; invierte si tu modulo es activo en HIGH. |
| Parpadea la placa (reinicios)        | Picos de corriente del rele: alimenta el modulo desde otra fuente. |
| Alarma sonando sin motivo            | Revisa `Alarma min/max` y `Lim. seguridad`.        |
| No alcanza el objetivo               | Sube `PID_KI` o baja `PID_KP` si oscila demasiado. |

---

## Especificaciones de firmware

Compilado con `arduino:avr:pro` (5V, 16 MHz):

- Flash: 26606 bytes (86%) de 30720.
- RAM: 1124 bytes (54%) de 2048.
