#include "tareas_mqtt.h"

#include <Arduino.h>
#include <freertos/queue.h>

#include "colas.h"
#include "red_mqtt.h"

// Consume una muestra cada 20 ms. La salida USB es independiente de MQTT.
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

            // Flujo de adquisicion por USB para registrar el dataset sin depender
            // de Wi-Fi, broker MQTT ni latencia de red. Formato:
            // DATA,tiempo_ms,acc_x,acc_y,acc_z,gyro_x,gyro_y,gyro_z,presion_pa
            // La presion del BMP180 se transmite en Pa (Pascales).
            char lineaSerie[240];
            snprintf(
                lineaSerie,
                sizeof(lineaSerie),
                "DATA,%s,%ld",
                mensaje.payload,
                (long) datos.presion
            );
            Serial.println(lineaSerie);

            // MQTT se conserva como canal paralelo de telemetria.
            if (xQueueSend(colaPublicaciones, &mensaje, 0) != pdTRUE) {
                // La captura USB ya fue emitida; el descarte solo afecta MQTT.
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

            }
        }
    }
}
