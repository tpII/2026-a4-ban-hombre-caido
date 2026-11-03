#include "tareas_mqtt.h"

#include <Arduino.h>
#include <freertos/queue.h>

#include "colas.h"
#include "red_mqtt.h"

// Publica a 50 Hz para que el flujo MQTT tambien sirva para construir el dataset.
static constexpr TickType_t PERIODO_PUBLICACION = pdMS_TO_TICKS(20);

void tareaPublicacion(void *pvParameters) {
    (void) pvParameters;

    Mediciones datos;
    TickType_t ultimaPublicacion = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&ultimaPublicacion, PERIODO_PUBLICACION);

        if (xQueueReceive(colaMediciones, &datos, 0) == pdTRUE) {
            MensajeMQTT mensaje;

            // CSV: tiempo_ms,acc_x,acc_y,acc_z,gyro_x,gyro_y,gyro_z
            snprintf(
                mensaje.payload,
                sizeof(mensaje.payload),
                "%lu,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f",
                (unsigned long) datos.tiempoMs,
                datos.acelX,
                datos.acelY,
                datos.acelZ,
                datos.giroX,
                datos.giroY,
                datos.giroZ
            );

            if (xQueueSend(colaPublicaciones, &mensaje, 0) != pdTRUE) {
                Serial.println("Cola MQTT llena: mensaje descartado.");
            }
        }
    }
}

void tareaComunicacion(void *pvParameters) {
    (void) pvParameters;

    MensajeMQTT mensaje;

    setup_wifi();
    setup_mqtt();

    for (;;) {
        if (!client.connected()) {
            reconnect_mqtt();
        }

        client.loop();

        if (xQueueReceive(
                colaPublicaciones,
                &mensaje,
                pdMS_TO_TICKS(10)
            ) == pdTRUE) {

            if (client.connected()) {
                client.publish("prueba/salida", mensaje.payload);

                Serial.print("Enviando: ");
                Serial.println(mensaje.payload);
            }
        }
    }
}
