#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_timer.h>
#include "colas.h"
#include "sensores.h"
#include "tarea_ia.h"
#include "tarea_buzzer.h" // NUEVO: Importar la librería del buzzer
#include "Detector_de_caidas_MPU_inferencing.h"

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
                buffer_ia[ix_buffer++] = datos.alturaRelativaM;
            }

            if (ix_buffer >= EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE) {
                // La ventana ya está completa: no contar el tiempo de llenado.
                const int64_t ventanaListaUs = esp_timer_get_time();
                signal_t signal;
                int err = numpy::signal_from_buffer(buffer_ia, EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE, &signal);
                
                if (err == 0) {
                    ei_impulse_result_t result = { 0 };
                    err = run_classifier(&signal, &result, false);
                    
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
                        } else {
                            digitalWrite(PIN_BUZZER, LOW);
                        }

                        Serial.printf("Inferencia IA -> Estado: %s | Prob. Caída: %.2f%% | Prob. Normal: %.2f%%\n", 
                                      hayCaida ? "¡CAIDA DETECTADA!" : "Normal", 
                                      p_caida * 100.0, 
                                      p_nocaida * 100.0);
                                      
                        ResultadoIA res;
                        res.caidaDetectada = hayCaida;
                        res.probCaida = p_caida;
                        res.probNoCaida = p_nocaida;
                        res.ventanaListaUs = ventanaListaUs;
                        
                        xQueueSend(colaResultadosIA, &res, 0);
                    }
                }
                ix_buffer = 0; // Reiniciar ventana
            }
        }
    }
}