#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "colas.h"
#include "sensores.h"
#include "tarea_ia.h"
#include "tarea_buzzer.h" // NUEVO: Importar la librería del buzzer
#include "Detector_de_caidas_MPU_inferencing.h"

// Variables compartidas para medición de latencia
extern volatile unsigned long tImpactoMs;
extern volatile bool impactoDetectado;
volatile unsigned long tInicioEnvioMqttMs = 0;
volatile bool esperandoAckLatencia = false;

float buffer_ia[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE];
int ix_buffer = 0;

void tareaInferencia(void *pvParameters) {
    Mediciones datos;
    
    for (;;) {
        if (xQueueReceive(colaParaIA, &datos, portMAX_DELAY) == pdTRUE) {
            
            if (ix_buffer + 7 <= EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE) {
                buffer_ia[ix_buffer++] = datos.acelX; 
                buffer_ia[ix_buffer++] = datos.acelY;
                buffer_ia[ix_buffer++] = datos.acelZ;
                buffer_ia[ix_buffer++] = datos.giroX;
                buffer_ia[ix_buffer++] = datos.giroY;
                buffer_ia[ix_buffer++] = datos.giroZ;
                buffer_ia[ix_buffer++] = (float)datos.presion; 
            }

            if (ix_buffer >= EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE) {
                signal_t signal;
                int err = numpy::signal_from_buffer(buffer_ia, EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE, &signal);
                
                if (err == 0) {
                    ei_impulse_result_t result = { 0 };

                    unsigned long tInfInicioUs = micros();
                    err = run_classifier(&signal, &result, false);
                    unsigned long tInfUs = micros() - tInfInicioUs;
                    float tInfMs = tInfUs / 1000.0f;
                    
                    if (err == EI_IMPULSE_OK) {
                        float p_caida = 0.0;
                        float p_nocaida = 0.0;

                        // Extraer ambas probabilidades
                        for (uint16_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
                            if (strcmp(result.classification[i].label, "caída") == 0 || 
                                strcmp(result.classification[i].label, "caida") == 0) {
                                p_caida = result.classification[i].value;
                            } else {
                                p_nocaida = result.classification[i].value;
                            }
                        }

                        bool hayCaida = (p_caida > 0.8f); // Umbral del 80%
                        
                        // Activar o desactivar el buzzer físico según la IA
                        if (hayCaida) {
                            digitalWrite(PIN_BUZZER, HIGH);

                            unsigned long ahoraMs = millis();
                            unsigned long tAdqMs = impactoDetectado ? (ahoraMs - tImpactoMs) : 0;
                            impactoDetectado = false;

                            tInicioEnvioMqttMs = ahoraMs;
                            esperandoAckLatencia = true;

                             //Serial.printf("[LATENCIA ESP32] T_adq (ventana): %lu ms | T_inf (DSP+NN): %.2f ms (DSP: %d ms, NN: %d ms)\n",
                                          // tAdqMs, tInfMs, result.timing.dsp, result.timing.classification);
                        } else {
                            digitalWrite(PIN_BUZZER, LOW);

                            // Limpiar marca si hubo un golpe aislado sin caída hace más de 3 s
                            if (impactoDetectado && (millis() - tImpactoMs > 3000)) {
                                impactoDetectado = false;
                            }
                        }

                        Serial.printf("Inferencia IA -> Estado: %s | Prob. Caída: %.2f%% | Prob. Normal: %.2f%%\n", 
                                      hayCaida ? "¡CAIDA DETECTADA!" : "Normal", 
                                      p_caida * 100.0, 
                                      p_nocaida * 100.0);
                                      
                        ResultadoIA res;
                        res.caidaDetectada = hayCaida;
                        res.probCaida = p_caida;
                        res.probNoCaida = p_nocaida;
                        
                        xQueueSend(colaResultadosIA, &res, 0);
                    }
                }
                ix_buffer = 0; // Reiniciar ventana
            }
        }
    }
}