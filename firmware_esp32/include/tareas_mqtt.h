#ifndef TAREAS_MQTT_H
#define TAREAS_MQTT_H

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

void tareaPublicacion(void *pvParameters);
void tareaComunicacion(void *pvParameters);

#endif
