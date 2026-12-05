#include "tareas_mqtt.h"

#include <Arduino.h>
#include <freertos/queue.h>
#include <esp_sntp.h>
#include <esp_timer.h>
#include <inttypes.h>
#include <sys/time.h>

#include "colas.h"
#include "red_mqtt.h"

namespace {
portMUX_TYPE muxReloj = portMUX_INITIALIZER_UNLOCKED;
int64_t ultimaSyncUs = 0;
constexpr int64_t VIGENCIA_SYNC_US = 2LL * 60 * 60 * 1000 * 1000;

void relojSincronizado(struct timeval*) {
    const int64_t ahoraUs = esp_timer_get_time();
    portENTER_CRITICAL(&muxReloj);
    ultimaSyncUs = ahoraUs;
    portEXIT_CRITICAL(&muxReloj);
}

void publicarAlerta(const ResultadoIA& resultado) {
    portENTER_CRITICAL(&muxReloj);
    const int64_t syncUs = ultimaSyncUs;
    portEXIT_CRITICAL(&muxReloj);
    timeval ahora{};
    const bool horaLeida = gettimeofday(&ahora, nullptr) == 0;
    const int64_t envioUs = esp_timer_get_time();
    const bool horaValida = horaLeida && syncUs > 0 && envioUs - syncUs <= VIGENCIA_SYNC_US;
    char hora[24] = "null";
    if (horaValida) {
        const int64_t unixMs = static_cast<int64_t>(ahora.tv_sec) * 1000 + ahora.tv_usec / 1000;
        snprintf(hora, sizeof(hora), "%" PRId64, unixMs);
    }

    char mensaje[128];
    const int largo = snprintf(mensaje, sizeof(mensaje),
        "{\"evento\":\"Caida\",\"sensor_a_envio_us\":%" PRId64 ",\"envio_unix_ms\":%s}",
        envioUs - resultado.primeraLecturaUs, hora);
    // Un fallo de formato no debe impedir el aviso.
    const char* payload = largo > 0 && static_cast<size_t>(largo) < sizeof(mensaje) ? mensaje : "Caida";
    if (client.publish("ban/dispositivo_01/alerta", payload)) {
        Serial.println("¡Alerta MQTT enviada!");
    } else {
        Serial.println("No se pudo publicar la alerta MQTT.");
    }
}
}  // namespace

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
    bool ntpIniciado = false;

    for (;;) {
        const bool wifiConectado = atender_wifi_serial();
        if (wifiConectado && !ntpIniciado) {
            esp_sntp_set_time_sync_notification_cb(relojSincronizado);
            configTime(0, 0, "pool.ntp.org", "time.windows.com");
            ntpIniciado = true;
        }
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
                publicarAlerta(resultadoModelo);
            }
        }
    }
}