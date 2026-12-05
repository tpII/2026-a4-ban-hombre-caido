#ifndef MEDICIONES_H
#define MEDICIONES_H

#include <Arduino.h>

// Muestra inercial a 50 Hz con la última altura relativa estimada (BMP180 a 10 Hz).
struct Mediciones {
    uint32_t tiempoMs;
    int64_t lecturaUs;

    float acelX;
    float acelY;
    float acelZ;

    float giroX;
    float giroY;
    float giroZ;

    float tempMPU;
    float tempBMP;
    float alturaRelativaM; // Metros respecto de la altura al iniciar.
};

// Mensaje pendiente de publicacion MQTT.
struct MensajeMQTT {
    char payload[200];
};

#endif
