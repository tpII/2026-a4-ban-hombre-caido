#include "sensores.h"
#include <esp_timer.h>

#include <Wire.h>
#include <math.h> // Añadido para la función pow()
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP085.h>

#include <freertos/queue.h>
#include <freertos/portmacro.h>
#include "colas.h"

// Sensores
static Adafruit_MPU6050 mpu;
static Adafruit_BMP085 bmp;
static bool mpuOK = false;
static bool bmpOK = false;

// Pines I2C independientes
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

// Periodicidades independientes.
static constexpr TickType_t PERIODO_MPU = pdMS_TO_TICKS(20);   // 50 Hz
static constexpr TickType_t PERIODO_BMP = pdMS_TO_TICKS(100);  // 10 Hz

// La presión inicial en pascales fija el nivel de referencia (0 m).
static portMUX_TYPE muxAltura = portMUX_INITIALIZER_UNLOCKED;
static float ultimaAlturaRelativaM = 0.0f;
static int32_t presionReferenciaPa = 0;
static bool alturaValida = false;

static float obtenerUltimaAlturaRelativaM() {
    portENTER_CRITICAL(&muxAltura);
    const float alturaRelativaM = alturaValida ? ultimaAlturaRelativaM : 0.0f;
    portEXIT_CRITICAL(&muxAltura);
    return alturaRelativaM;
}

static void actualizarAlturaDesdePresion(int32_t presionPa) {
    if (presionPa <= 0) {
        return;
    }

    // 1. Guardar la primera lectura como nuestra presión basal (Nivel 0)
    if (presionReferenciaPa == 0) {
        presionReferenciaPa = presionPa;
    }

    // 2. Convertir Pascales a Metros relativos usando la fórmula barométrica
    const float alturaRelativaM = 44330.0f * (1.0f - pow((float)presionPa / (float)presionReferenciaPa, 1.0f / 5.255f));

    portENTER_CRITICAL(&muxAltura);
    ultimaAlturaRelativaM = alturaRelativaM;
    alturaValida = true;
    portEXIT_CRITICAL(&muxAltura);
}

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

    // OSS STANDARD: la conversion del BMP180 queda desacoplada
    // de la adquisicion inercial de 50 Hz.
    bmpOK = bmp.begin(BMP085_STANDARD, &Wire1);

    if (bmpOK) {
        Serial.println("BMP180 encontrado (modo STANDARD).");

        // Fijar el nivel de referencia antes de iniciar la captura.
        actualizarAlturaDesdePresion(bmp.readPressure());

        if (presionReferenciaPa > 0) {
            Serial.println("Primera lectura de presion BMP180 valida.");
        } else {
            Serial.println("Advertencia: aun no se obtuvo una presion BMP180 valida.");
        }
    } else {
        Serial.println("Error BMP180.");
    }

    return mpuOK && bmpOK && presionReferenciaPa > 0;
}

void tareaSensores(void *pvParameters) {
    (void) pvParameters;

    Mediciones datos = {};
    TickType_t ultimaEjecucion = xTaskGetTickCount();

    for (;;) {
        // Timestamp de referencia de esta adquisicion.
        datos.tiempoMs = millis();

        if (mpuOK) {
            sensors_event_t a, g, temp;
            mpu.getEvent(&a, &g, &temp);
            datos.lecturaUs = esp_timer_get_time();

            datos.acelX = a.acceleration.x - referenciaAcelX;
            datos.acelY = a.acceleration.y - referenciaAcelY;
            datos.acelZ = a.acceleration.z - referenciaAcelZ;

            datos.giroX = g.gyro.x - offsetGiroX;
            datos.giroY = g.gyro.y - offsetGiroY;
            datos.giroZ = g.gyro.z - offsetGiroZ;

            datos.tempMPU = temp.temperature;
        }

        // La tarea MPU no realiza ninguna conversion del BMP180.
        // Solo copia la ultima altura relativa calculada (en metros).
        datos.alturaRelativaM = obtenerUltimaAlturaRelativaM();

        // 1. Encolar para Telemetría (Serial/MQTT)
        if (colaTelemetria != nullptr) {
            if (xQueueSend(colaTelemetria, &datos, 0) != pdTRUE) {
                Mediciones muestraDescartada;
                xQueueReceive(colaTelemetria, &muestraDescartada, 0);
                xQueueSend(colaTelemetria, &datos, 0);
            }
        }

        // 2. Encolar para Inteligencia Artificial
        if (colaParaIA != nullptr) {
            if (xQueueSend(colaParaIA, &datos, 0) != pdTRUE) {
                Mediciones muestraDescartada;
                xQueueReceive(colaParaIA, &muestraDescartada, 0);
                xQueueSend(colaParaIA, &datos, 0);
            }
        }

        // Mantiene una periodicidad de 20 ms.
        vTaskDelayUntil(&ultimaEjecucion, PERIODO_MPU);
    }
}

void tareaBMP180(void *pvParameters) {
    (void) pvParameters;

    TickType_t ultimaEjecucion = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&ultimaEjecucion, PERIODO_BMP);

        if (!bmpOK) {
            continue;
        }

        // Esta conversion puede tardar varios milisegundos, pero ocurre
        // en esta tarea independiente y no bloquea la lectura del MPU6050.
        const int32_t presionPa = bmp.readPressure();
        actualizarAlturaDesdePresion(presionPa);
    }
}