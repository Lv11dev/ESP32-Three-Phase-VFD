#include <Arduino.h>
// --- Pines (Mapeados a GPIOs típicos del ESP32) ---
const int PT_1 = 25; // Fase U Alto
const int PT_2 = 26; // Fase U Bajo
const int PT_3 = 27; // Fase V Alto
const int PT_4 = 14; // Fase V Bajo
const int PT_5 = 32; // Fase W Alto
const int PT_6 = 33; // Fase W Bajo

const int PB_start = 0;  // Botón Arranque/Paro
const int P_pot    = 34; // Pin analógico para potenciómetro (ADC1)
const int LED_ON   = 2;  // LED integrado en ESP32
// --- Variables de Control ---
bool esta_trabajando = false;
int ultimo_estado = HIGH;
// --- Configuración SPWM (LEDC) ---
const int pwmFreq = 800;   // Frecuencia portadora de 20 kHz
const int pwmResolution = 8; // Resolución de 8 bits (Valores de 0 a 255)
// --- Tabla de Seno (Exactamente 100 muestras para 1 ciclo) ---
const int sineTable[100] = {
    128, 136, 144, 152, 160, 168, 175, 182, 189, 196,
    202, 208, 214, 219, 224, 229, 233, 237, 241, 244,
    247, 249, 251, 253, 254, 255, 254, 253, 251, 249,
    247, 244, 241, 237, 233, 229, 224, 219, 214, 208,
    202, 196, 189, 182, 175, 168, 160, 152, 144, 136,
    128, 119, 111, 103,  95,  87,  80,  73,  66,  59,
     53,  47,  41,  36,  31,  26,  22,  18,  14,  11,
      8,   6,   4,   2,   1,   0,   1,   2,   4,   6,
      8,  11,  14,  18,  22,  26,  31,  36,  41,  47,
     53,  59,  66,  73,  80,  87,  95, 103, 111, 119
};
// Variables del Temporizador
hw_timer_t * timer = NULL;
volatile int phaseU_idx = 0;
volatile int phaseV_idx = 33; // Desfasado 120° (100 muestras / 3)
volatile int phaseW_idx = 66; // Desfasado 240° (200 muestras / 3)
volatile uint32_t stepDelay = 166; // Microsegundos entre actualizaciones
// --- Rutina de Interrupción (ISR): Ejecuta el SPWM en 2do plano ---
void IRAM_ATTR onTimer() {
    if (!esta_trabajando) return;

    // Actualizar Fase 1 (U)
    ledcWrite(PT_1, sineTable[phaseU_idx]);           
    ledcWrite(PT_2, 255 - sineTable[phaseU_idx]);     

    // Actualizar Fase 2 (V)
    ledcWrite(PT_3, sineTable[phaseV_idx]);       
    ledcWrite(PT_4, 255 - sineTable[phaseV_idx]); 
    
    // Actualizar Fase 3 (W)
    ledcWrite(PT_5, sineTable[phaseW_idx]);       
    ledcWrite(PT_6, 255 - sineTable[phaseW_idx]); 

    // Avanzar al siguiente punto
    phaseU_idx = (phaseU_idx + 1) % 100;
    phaseV_idx = (phaseV_idx + 1) % 100;
    phaseW_idx = (phaseW_idx + 1) % 100;
}

// --- Función para seguridad ---
void detenerTodo() {
    int pines[] = {PT_1, PT_2, PT_3, PT_4, PT_5, PT_6};
    for(int i = 0; i < 6; i++) {
        ledcWrite(pines[i], 0);
    }
}

void setup() {
    Serial.begin(115200);
    
    pinMode(PB_start, INPUT_PULLUP);
    pinMode(LED_ON, OUTPUT);

    // Configurar los 6 canales PWM (Sintaxis ESP32 v3.x.x)
    int pines[] = {PT_1, PT_2, PT_3, PT_4, PT_5, PT_6};
    for(int i = 0; i < 6; i++){
        ledcAttach(pines[i], pwmFreq, pwmResolution); 
        ledcWrite(pines[i], 0); // Iniciar apagados
    }

    // Configurar Temporizador por Hardware (Sintaxis ESP32 v3.x.x)
    timer = timerBegin(1000000); // 1 MHz = 1 tick por microsegundo
    timerAttachInterrupt(timer, &onTimer);
    // timerAlarm(timer, valor_alarma, autoreload, reload_count)
    timerAlarm(timer, stepDelay, true, 0); 
    
    Serial.println("Inversor SPWM Trifásico Inicializado.");
}

void loop() {
    // 1. Control de Botón de Marcha/Paro (con Anti-rebote básico)
    int estado_actual = digitalRead(PB_start);
    if (ultimo_estado == HIGH && estado_actual == LOW) {
        esta_trabajando = !esta_trabajando;
        Serial.printf("Trabajando: %d\n", esta_trabajando);
        if(!esta_trabajando) detenerTodo();
        delay(50); 
    }
    ultimo_estado = estado_actual;

    // 2. Control del LED
    digitalWrite(LED_ON, esta_trabajando ? LOW : HIGH);

    // 3. Leer Potenciómetro y calcular la frecuencia (1 a 60 Hz)
    int potValue = analogRead(P_pot); 
    int hz = map(potValue, 0, 4095, 1, 60);
    
    if (hz > 0) {
        stepDelay = 10000 / hz; 
        // Actualizar la alarma del temporizador en tiempo real (Sintaxis v3)
        timerAlarm(timer, stepDelay, true, 0);
    }

    delay(20); 
}