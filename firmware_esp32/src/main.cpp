#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "colas.h"
#include "sensores.h"
#include "tareas_mqtt.h"
#include "tarea_buzzer.h"
#include "tarea_ia.h"

static void crearTareas() {
    // Prioridad mas alta: adquisicion inercial a 50 Hz.
    BaseType_t resultadoMPU = xTaskCreate(
        tareaSensores, "MPU6050_50Hz", 4096, nullptr, 3, nullptr
    );

    // Prioridad menor: adquisicion barometrica a 10 Hz.
    BaseType_t resultadoBMP = xTaskCreate(
        tareaBMP180, "BMP180_10Hz", 4096, nullptr, 1, nullptr
    );

    BaseType_t resultadoPublicacion = xTaskCreate(
        tareaPublicacion, "PublicacionUSB_MQTT", 4096, nullptr, 1, nullptr
    );

    BaseType_t resultadoComunicacion = xTaskCreate(
        tareaComunicacion, "Comunicacion", 6144, nullptr, 2, nullptr
    );


    // TAREA: Inferencia IA (Edge Impulse consume bastante RAM de pila)
    BaseType_t resultadoIA = xTaskCreate(
        tareaInferencia, "Edge_AI", 8192, nullptr, 2, nullptr
    );
    if (resultadoMPU != pdPASS ||
        resultadoBMP != pdPASS ||
        resultadoPublicacion != pdPASS ||
        resultadoComunicacion != pdPASS ||
        resultadoIA != pdPASS) {
        Serial.println("Error creando alguna tarea FreeRTOS.");
    }
}

void setup() {
    Serial.begin(115200);

    inicializarBuzzer();

    if (!inicializarSensores()) {
        Serial.println("Error: sensores no inicializados correctamente.");
        Serial.println("Se detiene el firmware para evitar capturas incompletas.");
        while (true) {
            delay(1000);
        }
    }

    if (!inicializarColas()) {
        Serial.println("Error creando las colas FreeRTOS.");
        while (true) {
            delay(1000);
        }
    }

    Serial.println("Frecuencias configuradas: MPU6050 50 Hz / BMP180 10 Hz.");
    Serial.println("Formato de captura USB: DATA_ALTURA,millis,acc_x,acc_y,acc_z,gyro_x,gyro_y,gyro_z,altura_relativa_m");

    crearTareas();
}

void loop() {
    vTaskDelay(pdMS_TO_TICKS(1000));
}
