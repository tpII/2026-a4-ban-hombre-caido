#ifndef SENSORES_H
#define SENSORES_H

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

bool inicializarSensores();

// Adquisicion inercial: MPU6050 a 50 Hz (cada 20 ms).
void tareaSensores(void *pvParameters);

// Adquisicion barometrica: BMP180 a 10 Hz (cada 100 ms).
void tareaBMP180(void *pvParameters);

#endif
