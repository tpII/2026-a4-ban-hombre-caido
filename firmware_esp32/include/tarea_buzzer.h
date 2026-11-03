#ifndef TAREA_BUZZER_H
#define TAREA_BUZZER_H

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

constexpr int PIN_BUZZER = 27;

void inicializarBuzzer();
void tareaBuzzer(void *pvParameters);

#endif
