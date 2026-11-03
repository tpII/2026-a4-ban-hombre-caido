#ifndef SENSORES_H
#define SENSORES_H

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

bool inicializarSensores();
void tareaSensores(void *pvParameters);

#endif
