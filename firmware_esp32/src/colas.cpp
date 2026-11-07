#include "colas.h"

QueueHandle_t colaTelemetria = nullptr;
QueueHandle_t colaPublicaciones = nullptr;
QueueHandle_t colaResultadosIA = NULL;
QueueHandle_t colaParaIA = nullptr;

bool inicializarColas() {
    // Buffer de 20 muestras (400 ms a 50 Hz) para desacoplar adquisicion y publicacion.
    colaTelemetria = xQueueCreate(20, sizeof(Mediciones));

    // Buffer corto para mensajes pendientes de envio MQTT.
    colaPublicaciones = xQueueCreate(3, sizeof(MensajeMQTT));
    
    // Buffer para resultados de inferencia de caídas.
    colaResultadosIA = xQueueCreate(5, sizeof(ResultadoIA));
    
    //Buffer para resultados de inferencia de caídas.
    colaParaIA = xQueueCreate(20, sizeof(Mediciones));

    if (colaResultadosIA == NULL) {
        return false;
    }
    
    return colaTelemetria != nullptr && colaPublicaciones != nullptr && colaParaIA != nullptr;
}