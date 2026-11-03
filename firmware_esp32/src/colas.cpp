#include "colas.h"

QueueHandle_t colaMediciones = nullptr;
QueueHandle_t colaPublicaciones = nullptr;

bool inicializarColas() {
    // Buffer de 20 muestras (400 ms a 50 Hz) para desacoplar adquisicion y publicacion.
    colaMediciones = xQueueCreate(20, sizeof(Mediciones));

    // Buffer corto para mensajes pendientes de envio MQTT.
    colaPublicaciones = xQueueCreate(3, sizeof(MensajeMQTT));

    return colaMediciones != nullptr && colaPublicaciones != nullptr;
}
