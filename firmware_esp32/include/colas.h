#ifndef COLAS_H
#define COLAS_H

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "mediciones.h"

extern QueueHandle_t colaMediciones;
extern QueueHandle_t colaPublicaciones;

bool inicializarColas();

#endif
