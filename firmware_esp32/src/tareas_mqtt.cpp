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

    for (;;) {
        // Bloqueo infinito hasta que el productor (tareaSensores) envíe un dato
        if (xQueueReceive(colaTelemetria, &datos, portMAX_DELAY) == pdTRUE) {
            MensajeMQTT mensaje;

            snprintf(mensaje.payload, sizeof(mensaje.payload), "%lu,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f",
                (unsigned long) datos.tiempoMs, datos.acelX, datos.acelY, datos.acelZ,
                datos.giroX, datos.giroY, datos.giroZ);

            char lineaSerie[240];
            snprintf(lineaSerie, sizeof(lineaSerie), "DATA_ALTURA,%s,%.4f", mensaje.payload, datos.alturaRelativaM);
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
        const bool wifiConectado = atender_wifi_serial();
        if (wifiConectado && !client.connected()) {
            reconnect_mqtt();
        }

        if (wifiConectado) {
            client.loop();
        }

        // 1. Envío de telemetría de sensores
        if (xQueueReceive(
                colaPublicaciones,
                &mensaje,
                pdMS_TO_TICKS(10)
            ) == pdTRUE) {

            if (wifiConectado && client.connected()) {
                client.publish("prueba/salida", mensaje.payload);
            }
        }

        //2. Envío de alertas de Inteligencia Artificial
        if (xQueueReceive(
                colaResultadosIA, 
                &resultadoModelo, 
                pdMS_TO_TICKS(10)
            ) == pdTRUE) {
            
            if (wifiConectado && client.connected() && resultadoModelo.caidaDetectada) {
                // Publicamos
                client.publish("ban/dispositivo_01/alerta", "Caida");
                Serial.println("¡Alerta MQTT enviada!");
            }
        }
    }
}