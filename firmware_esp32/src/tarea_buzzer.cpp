#include "tarea_buzzer.h"

static constexpr TickType_t PERIODO_BUZZER = pdMS_TO_TICKS(10000);
static constexpr TickType_t DURACION_PITIDO = pdMS_TO_TICKS(200);

void inicializarBuzzer() {
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);
}

void tareaBuzzer(void *pvParameters) {
    (void) pvParameters;

    TickType_t ultimaEjecucion = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&ultimaEjecucion, PERIODO_BUZZER);

        digitalWrite(PIN_BUZZER, HIGH);
        vTaskDelay(DURACION_PITIDO);
        digitalWrite(PIN_BUZZER, LOW);
    }
}
