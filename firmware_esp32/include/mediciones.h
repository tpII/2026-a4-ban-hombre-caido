#ifndef MEDICIONES_H
#define MEDICIONES_H

#include <Arduino.h>

// Muestra inercial a 50 Hz, asociada a la ultima presion valida del BMP180 (10 Hz).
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
    int32_t presion; // Pa; se conserva entre actualizaciones del BMP180.
};

// Mensaje pendiente de publicacion MQTT.
struct MensajeMQTT {
    char payload[200];
};

#endif
