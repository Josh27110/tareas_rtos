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

bool suspendida[TOTAL];   // todas inician en false

void reporte() {
  for (uint8_t i = 0; i < TOTAL; i++) {
    Baliza &b = balizas[i];
    Serial.print(i + 1);
    Serial.print(F(") "));
    Serial.print(b.nombre);
    if (b.handle == NULL) {
      Serial.println(F(" | eliminada"));
      continue;
    }
    Serial.print(F(" | prio "));
    Serial.print(uxTaskPriorityGet(b.handle));
    Serial.print(F(" | pila libre "));
    Serial.print(uxTaskGetStackHighWaterMark(b.handle));
    Serial.println(suspendida[i] ? F(" | suspendida") : F(" | activa"));
  }
  Serial.print(F("CONSOLA | pila libre "));
  Serial.println(uxTaskGetStackHighWaterMark(NULL));
}

// Unica tarea que usa Serial una vez arrancado el sistema (evita mensajes mezclados)
void tareaConsola(void *pvParameters) {
  (void) pvParameters;

  for (;;) {
    if (Serial.read() == 'r') reporte();
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

void setup() {
  Serial.begin(9600);
  for (uint8_t i = 0; i < TOTAL; i++) crearBaliza(balizas[i]);
  // Sin handle (NULL): nadie necesita administrar la consola
  if (xTaskCreate(tareaConsola, "CONSOLA", 256, NULL, 3, NULL) != pdPASS)
    Serial.println(F("CONSOLA: ERROR al crear"));
  Serial.println(F("Comando: r = reporte"));
}

void loop() {}   // se ejecuta dentro de la tarea Idle