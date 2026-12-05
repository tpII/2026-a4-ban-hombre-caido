#ifndef COLAS_H
#define COLAS_H

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "mediciones.h"

extern QueueHandle_t colaTelemetria; // Cola para telemetría de sensores
extern QueueHandle_t colaParaIA; // Cola para resultados de inferencia de caídas
extern QueueHandle_t colaPublicaciones;
// Añadir en include/colas.h

struct ResultadoIA {
    bool caidaDetectada;
    float probCaida;
    float probNoCaida;
    int64_t primeraLecturaUs;
};

extern QueueHandle_t colaResultadosIA;
bool inicializarColas();

#endif
