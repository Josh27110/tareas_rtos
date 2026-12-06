#include <Arduino_FreeRTOS.h>

// Cada LED se describe con una estructura que la tarea recibe por pvParameters
struct Baliza {
  const char *nombre;      // pcName
  uint8_t pin;
  uint8_t destellos;       // destellos por rafaga
  uint16_t pulsoMs;        // duracion de encendido y apagado
  uint16_t pausaMs;        // descanso entre rafagas
  uint16_t pila;           // usStackDepth (en AVR son bytes)
  UBaseType_t prioridad;   // uxPriority inicial
  TaskHandle_t handle;     // pxCreatedTask
};

Baliza balizas[] = {
  { "ROJA",     6, 1, 150, 700, 128, 1, NULL },
  { "AMARILLA", 7, 2, 120, 900, 150, 1, NULL },
  { "AZUL",     8, 3,  90, 1200, 180, 2, NULL },
};
const uint8_t TOTAL = sizeof(balizas) / sizeof(balizas[0]);

// Una sola funcion, varias tareas: cada una usa su propia configuracion
void tareaBaliza(void *pvParameters) {
  Baliza *b = (Baliza *) pvParameters;
  pinMode(b->pin, OUTPUT);

  for (;;) {
    for (uint8_t i = 0; i < b->destellos; i++) {
      digitalWrite(b->pin, HIGH);
      vTaskDelay(pdMS_TO_TICKS(b->pulsoMs));
      digitalWrite(b->pin, LOW);
      vTaskDelay(pdMS_TO_TICKS(b->pulsoMs));
    }
    vTaskDelay(pdMS_TO_TICKS(b->pausaMs));
  }
}

void crearBaliza(Baliza &b) {
  BaseType_t r = xTaskCreate(tareaBaliza, b.nombre, b.pila, &b, b.prioridad, &b.handle);
  Serial.print(b.nombre);
  Serial.println(r == pdPASS ? F(": creada") : F(": ERROR al crear"));
}

void setup() {
  Serial.begin(9600);
  for (uint8_t i = 0; i < TOTAL; i++) crearBaliza(balizas[i]);
}

void loop() {}   // se ejecuta dentro de la tarea Idle