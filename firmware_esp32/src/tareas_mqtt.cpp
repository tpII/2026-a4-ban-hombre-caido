#include "tareas_mqtt.h"

#include <Arduino.h>
#include <freertos/queue.h>

#include "colas.h"
#include "red_mqtt.h"

// Variables compartidas desde tarea_ia.cpp para medir T_com
extern volatile unsigned long tInicioEnvioMqttMs;
extern volatile bool esperandoAckLatencia;

// Consume una muestra cada 20 ms. La salida USB es independiente de MQTT.
static constexpr TickType_t PERIODO_PUBLICACION = pdMS_TO_TICKS(20);

void tareaPublicacion(void *pvParameters) {
    (void) pvParameters;
    Mediciones datos;

    for (;;) {
        // Bloqueo infinito hasta que el productor (tareaSensores) envíe un dato
        if (xQueueReceive(colaTelemetria, &datos, portMAX_DELAY) == pdTRUE) {
            MensajeMQTT mensaje;

            snprintf(mensaje.payload, sizeof(mensaje.payload), "%lu,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f",
                (unsigned long) datos.tiempoMs, datos.acelX, datos.acelY, datos.acelZ,
                datos.giroX, datos.giroY, datos.giroZ);

            char lineaSerie[240];
            snprintf(lineaSerie, sizeof(lineaSerie), "DATA,%s,%.3f", mensaje.payload, (double) datos.presion);
            Serial.println(lineaSerie);

            // Enviar a cola MQTT (sin bloquear si está llena)
            xQueueSend(colaPublicaciones, &mensaje, 0);
        }
    }
}

void tareaComunicacion(void *pvParameters) {
    (void) pvParameters;

    MensajeMQTT mensaje;
    ResultadoIA resultadoModelo; // Estructura para leer de la IA

    setup_wifi();
    setup_mqtt();

    for (;;) {
        if (!client.connected()) {
            reconnect_mqtt();
        }

        client.loop();

        // 1. Envío de telemetría de sensores
        if (xQueueReceive(
                colaPublicaciones,
                &mensaje,
                pdMS_TO_TICKS(10)
            ) == pdTRUE) {

            if (client.connected()) {
                client.publish("prueba/salida", mensaje.payload);
            }
        }

        // 2. Envío de alertas de Inteligencia Artificial
        if (xQueueReceive(
                colaResultadosIA, 
                &resultadoModelo, 
                pdMS_TO_TICKS(10)
            ) == pdTRUE) {
            
            if (client.connected() && resultadoModelo.caidaDetectada == true) {
                unsigned long tEsperaColaMs = millis() - tInicioEnvioMqttMs;
                unsigned long tPubInicioUs = micros();

                // Publicamos
                client.publish("ban/dispositivo_01/alerta", "Caida");

                float tPubMs = (micros() - tPubInicioUs) / 1000.0f;
               // Serial.printf("¡Alerta MQTT enviada! | Espera cola: %lu ms | Tiempo publish(): %.2f ms\n",
                //              tEsperaColaMs, tPubMs);
            }
        }
    }
}