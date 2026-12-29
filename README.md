# ESP32 Three-Phase VFD / SPWM Inverter

Firmware en C++ para ESP32 (núcleo Arduino ESP32 v3.x.x) que genera modulación SPWM trifásica con desfase de 120° y 240° mediante temporizador por hardware (`hw_timer_t`) y canales `LEDC`, con control de marcha/paro y ajuste de frecuencia de `1` a `60 Hz` por potenciómetro[cite: 5].

> **Advertencia de seguridad:** Este repositorio contiene únicamente la lógica de control de señales SPWM[cite: 5]. Un variador de frecuencia trabaja con etapas de potencia y tensiones peligrosas: usa aislamiento galvánico (optocopladores y drivers de compuerta dedicados), verifica tiempos muertos reales en hardware y realiza pruebas iniciales con fuente limitada o carga segura antes de conectar un motor trifásico.

## Hardware y pinout (GPIO)

| Señal | GPIO | Función |
| :--- | :---: | :--- |
| `PT_1` | `25` | Fase U — lado alto (PWM complementario `sineTable`) |
| `PT_2` | `26` | Fase U — lado bajo (PWM complementario `255 - sineTable`) |
| `PT_3` | `27` | Fase V — lado alto (desfasada ~120°) |
| `PT_4` | `14` | Fase V — lado bajo (complementaria a Fase V) |
| `PT_5` | `32` | Fase W — lado alto (desfasada ~240°) |
| `PT_6` | `33` | Fase W — lado bajo (complementaria a Fase W) |
| `PB_start` | `0` | Botón de marcha/paro (`INPUT_PULLUP`, activo en `LOW`) |
| `P_pot` | `34` | Entrada analógica ADC1 para potenciómetro (`0–4095` → `1–60 Hz`) |
| `LED_ON` | `2` | LED indicador de estado en placa |[cite: 5]

## Funcionamiento

* **Tabla senoidal:** usa 100 muestras de 8 bits (`0–255`) con índices iniciales `0`, `33` y `66` para aproximar el desfase trifásico[cite: 5].
* **Interrupción por hardware:** `onTimer()` corre en `IRAM_ATTR` con un reloj base de `1 MHz` (`1 tick/µs`), actualizando los 6 canales `LEDC` cuando `esta_trabajando` está activo[cite: 5].
* **Control en `loop()`:** lee `PB_start` con antirrebote básico de `50 ms`, llama a `detenerTodo()` al pausar y calcula `stepDelay = 10000 / hz` a partir del potenciómetro (`115200` baudios en monitor serie)[cite: 5].

## Compilación y carga

1. Abre el sketch en **Arduino IDE** (con soporte ESP32 v3.x.x) o **PlatformIO**.
2. Selecciona tu placa ESP32 y el puerto serie correspondiente.
3. Compila y sube el código; verifica en el monitor serie (`115200` baudios) el mensaje `Inversor SPWM Trifásico Inicializado.`[cite: 5]

## Notas técnicas y pendientes de banco

* **Frecuencia portadora vs. comentario:** `pwmFreq` está definido en `800` Hz (aunque el comentario indica `20 kHz`); ajústalo según el ancho de banda de tu driver y filtros[cite: 5].
* **Tiempo muerto (dead-time):** `ledcWrite(pin, 255 - val)` invierte el ciclo útil por software, pero no reemplaza el *dead-time* por hardware para evitar disparos cruzados (*shoot-through*) en el puente[cite: 5].
* **GPIO 0 y LED integrado:** `PB_start` usa `GPIO 0` (pin de *strapping* en boot; evita mantenerlo presionado al encender/flashear) y `LED_ON` opera con lógica invertida (`LOW` cuando está trabajando)[cite: 5].
* **Resolución de fase:** `100 / 3` da `33.33`, por lo que `33` y `66` son una aproximación entera; al cambiar `hz` en `loop()`, la frecuencia de salida real depende de `stepDelay` y del tiempo de ejecución de la ISR[cite: 5].
