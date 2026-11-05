#include "tarea_buzzer.h"

#include <Arduino.h>
void inicializarBuzzer() {
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);
}
