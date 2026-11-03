#ifndef MEDICIONES_H
#define MEDICIONES_H

#include <Arduino.h>

// Datos adquiridos en una iteracion de la tarea de sensores.
struct Mediciones {
    uint32_t tiempoMs;

    float acelX;
    float acelY;
    float acelZ;

    float giroX;
    float giroY;
    float giroZ;

    float tempMPU;
    float tempBMP;
    int32_t presion;
};

// Mensaje pendiente de publicacion MQTT.
struct MensajeMQTT {
    char payload[200];
};

#endif
