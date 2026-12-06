# Medición de latencia de la alarma

La latencia ya no se muestra en el panel de Cuidapp. Se conservan el cálculo en `src/latenciaAlarma.js` y las marcas del firmware para pruebas técnicas. El procedimiento de abajo corresponde a la versión instrumentada del panel.

1. **Ventana completa → publicación:** desde que la tarea de IA termina de cargar el buffer del modelo (antes de preparar la señal y ejecutar `run_classifier()`), hasta justo antes de publicar la alerta. Incluye la inferencia, el procesamiento posterior y la espera en la cola de resultados, pero no el llenado de la ventana. No es el tiempo de inferencia puro ni mide desde el impacto.
2. **Publicación → recepción:** diferencia entre la hora Unix incluida en la alerta y la hora de ingreso al callback en el navegador. Incluye Wi-Fi, broker y WebSocket; cualquier diferencia entre relojes afecta esta estimación.
3. **Recepción → DOM:** hasta que React incorpora el banner. No mide el instante exacto en que se encienden los píxeles del monitor.

## Prueba

- Cargá el firmware actualizado, iniciá el broker y abrí la web actualizada en una pestaña visible.
- En la computadora del navegador, activá la hora automática y sincronizala. El ESP32 intenta sincronizar su reloj por SNTP al conectar al Wi-Fi; la red debe permitirle acceder a los servidores de hora. Sin una marca válida se sigue mostrando la alarma, pero no se calcula el total. Una diferencia negativa entre relojes tampoco se registra como latencia.
- Usá un ensayo controlado con el dispositivo, sin que una persona tenga que caerse. El botón «Simular Caída» abre el banner localmente y no mide MQTT.
- Apagá la alarma antes del ensayo siguiente. Los mensajes recibidos mientras el banner ya está abierto no son una nueva aparición. Recargar la página reinicia el máximo observado.

El tópico MQTT no cambia. El firmware incluye `ventana_a_envio_us` en el JSON con `evento: "Caida"`. Los mensajes anteriores siguen abriendo la alarma, pero no se usan para calcular el nuevo total ni su máximo.
