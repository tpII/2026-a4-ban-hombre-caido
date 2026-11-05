#include "colas.h"

QueueHandle_t colaMediciones = nullptr;
QueueHandle_t colaPublicaciones = nullptr;
QueueHandle_t colaResultadosIA = NULL;

bool inicializarColas() {
    // Buffer de 20 muestras (400 ms a 50 Hz) para desacoplar adquisicion y publicacion.
    colaMediciones = xQueueCreate(20, sizeof(Mediciones));

    // Buffer corto para mensajes pendientes de envio MQTT.
    colaPublicaciones = xQueueCreate(3, sizeof(MensajeMQTT));
    
    // Buffer para resultados de inferencia de caídas.
    colaResultadosIA = xQueueCreate(5, sizeof(ResultadoIA));
    
    if (colaResultadosIA == NULL) {
        return false;
    }
    
    return colaMediciones != nullptr && colaPublicaciones != nullptr;
}