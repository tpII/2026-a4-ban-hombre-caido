#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "colas.h"
#include "sensores.h"
#include "tareas_mqtt.h"
#include "tarea_buzzer.h"

static void crearTareas() {
    BaseType_t resultadoSensores = xTaskCreate(
        tareaSensores, "Sensores", 4096, nullptr, 3, nullptr
    );

    BaseType_t resultadoPublicacion = xTaskCreate(
        tareaPublicacion, "Publicacion", 4096, nullptr, 1, nullptr
    );

    BaseType_t resultadoComunicacion = xTaskCreate(
        tareaComunicacion, "Comunicacion", 6144, nullptr, 2, nullptr
    );

    BaseType_t resultadoBuzzer = xTaskCreate(
        tareaBuzzer, "Buzzer", 2048, nullptr, 1, nullptr
    );

    if (resultadoSensores != pdPASS ||
        resultadoPublicacion != pdPASS ||
        resultadoComunicacion != pdPASS ||
        resultadoBuzzer != pdPASS) {
        Serial.println("Error creando alguna tarea FreeRTOS.");
    }
}

void setup() {
    Serial.begin(115200);

    inicializarBuzzer();
    inicializarSensores();

    if (!inicializarColas()) {
        Serial.println("Error creando las colas FreeRTOS.");
        while (true) {
            delay(1000);
        }
    }

    crearTareas();
}

void loop() {
    vTaskDelay(pdMS_TO_TICKS(1000));
}
