#include "sensores.h"

#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP085.h>

#include <freertos/queue.h>
#include "colas.h"

// Sensores
static Adafruit_MPU6050 mpu;
static Adafruit_BMP085 bmp;
static bool mpuOK = false;
static bool bmpOK = false;

// Pines I2C
static constexpr int PIN_SDA_MPU = 21;
static constexpr int PIN_SCL_MPU = 22;
static constexpr int PIN_SDA_BMP = 25;
static constexpr int PIN_SCL_BMP = 26;

// Calibracion existente. Se conservan los valores del firmware original.
static constexpr float offsetGiroX = -0.110f;
static constexpr float offsetGiroY = -0.019f;
static constexpr float offsetGiroZ =  0.022f;

static constexpr float referenciaAcelX =  0.4051f;
static constexpr float referenciaAcelY = -0.0946f;
static constexpr float referenciaAcelZ =  0.6597f;

// 50 Hz = una adquisicion cada 20 ms.
static constexpr TickType_t PERIODO_SENSORES = pdMS_TO_TICKS(20);

bool inicializarSensores() {
    Wire.begin(PIN_SDA_MPU, PIN_SCL_MPU);
    Wire1.begin(PIN_SDA_BMP, PIN_SCL_BMP);

    mpuOK = mpu.begin();

    if (mpuOK) {
        mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
        mpu.setGyroRange(MPU6050_RANGE_500_DEG);
        mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
        Serial.println("MPU6050 encontrado.");
    } else {
        Serial.println("Error MPU6050.");
    }

    // STANDARD reduce el tiempo de conversion y permite el ciclo de 20 ms.
    bmpOK = bmp.begin(BMP085_STANDARD, &Wire1);

    if (bmpOK) {
        Serial.println("BMP180 encontrado (modo STANDARD).");
    } else {
        Serial.println("Error BMP180.");
    }

    return mpuOK && bmpOK;
}

void tareaSensores(void *pvParameters) {
    (void) pvParameters;

    Mediciones datos = {};
    TickType_t ultimaEjecucion = xTaskGetTickCount();

    for (;;) {
        // Marca temporal de la adquisicion.
        datos.tiempoMs = millis();

        if (mpuOK) {
            sensors_event_t a, g, temp;
            mpu.getEvent(&a, &g, &temp);

            datos.acelX = a.acceleration.x - referenciaAcelX;
            datos.acelY = a.acceleration.y - referenciaAcelY;
            datos.acelZ = a.acceleration.z - referenciaAcelZ;

            datos.giroX = g.gyro.x - offsetGiroX;
            datos.giroY = g.gyro.y - offsetGiroY;
            datos.giroZ = g.gyro.z - offsetGiroZ;

            datos.tempMPU = temp.temperature;
        }

        if (bmpOK) {
            datos.tempBMP = bmp.readTemperature();
            datos.presion = bmp.readPressure();
        }

        // Encolar cada muestra sin bloquear la tarea de adquisicion.
        // Si el buffer esta lleno, descartar la mas antigua para conservar las recientes.
        if (colaMediciones != nullptr) {
            if (xQueueSend(colaMediciones, &datos, 0) != pdTRUE) {
                Mediciones muestraDescartada;
                xQueueReceive(colaMediciones, &muestraDescartada, 0);
                xQueueSend(colaMediciones, &datos, 0);
            }
        }

        // Mantiene una periodicidad de 20 ms, compensando el tiempo de ejecucion.
        vTaskDelayUntil(&ultimaEjecucion, PERIODO_SENSORES);
    }
}
