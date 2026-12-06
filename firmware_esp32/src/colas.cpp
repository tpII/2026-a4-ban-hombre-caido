#include "colas.h"

QueueHandle_t colaTelemetria = nullptr;
QueueHandle_t colaPublicaciones = nullptr;
QueueHandle_t colaResultadosIA = NULL;
QueueHandle_t colaParaIA = nullptr;

bool inicializarColas() {
    // Buffer de 20 muestras (400 ms a 50 Hz) para desacoplar adquisicion y publicacion.
    colaTelemetria = xQueueCreate(20, sizeof(Mediciones));

    // Buffer corto para mensajes pendientes de envio MQTT. Cola para generar mensajes para los CSVs
    colaPublicaciones = xQueueCreate(3, sizeof(MensajeMQTT));
    
    // Buffer para resultados de inferencia de caídas. Cola salida para tarea de inferencia de la IA
    colaResultadosIA = xQueueCreate(5, sizeof(ResultadoIA));
    
    //Buffer para resultados de inferencia de caídas. Cola entrada para enviar datos a la tarea de inferencia de la IA
    colaParaIA = xQueueCreate(20, sizeof(Mediciones));

    if (colaResultadosIA == NULL) {
        return false;
    }
    
    return colaTelemetria != nullptr && colaPublicaciones != nullptr && colaParaIA != nullptr;
}