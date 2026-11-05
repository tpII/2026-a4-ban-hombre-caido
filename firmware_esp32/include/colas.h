#ifndef COLAS_H
#define COLAS_H

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "mediciones.h"

extern QueueHandle_t colaMediciones;
extern QueueHandle_t colaPublicaciones;
// Añadir en include/colas.h

struct ResultadoIA {
    bool caidaDetectada;
    float probCaida;
    float probNoCaida;
};

extern QueueHandle_t colaResultadosIA;
bool inicializarColas();

#endif
