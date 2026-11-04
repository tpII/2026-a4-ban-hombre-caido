# Firmware ESP32: MPU6050 a 50 Hz + BMP180 a 10 Hz

## Cambios realizados

- `tareaSensores()` adquiere exclusivamente el MPU6050 cada 20 ms (50 Hz).
- `tareaBMP180()` adquiere la presión del BMP180 cada 100 ms (10 Hz).
- La presión se comparte entre tareas mediante una sección crítica breve.
- Cada muestra del MPU6050 incorpora la última presión válida del BMP180.
- Una lectura de presión no válida no reemplaza la última presión válida.
- El firmware obtiene una primera presión válida durante la inicialización. Si no puede obtenerla, detiene el arranque para evitar CSV con presión cero.
- La salida USB mantiene el protocolo:
  `DATA,millis,acc_x,acc_y,acc_z,gyro_x,gyro_y,gyro_z,presion_pa`
- Se conservan las calibraciones, pines I2C, buzzer y tareas de comunicación MQTT.

## Temporización esperada

| Tarea | Período | Frecuencia |
|---|---:|---:|
| MPU6050 | 20 ms | 50 Hz |
| BMP180 | 100 ms | 10 Hz |
| Salida USB | 20 ms | 50 líneas/s |

La presión se repite en aproximadamente cinco muestras consecutivas del MPU6050. Es el comportamiento esperado de sample-and-hold, no una lectura nueva del BMP180 en cada fila.

## Prueba recomendada

1. Abrir el proyecto en PlatformIO y compilarlo.
2. Cargarlo en el ESP32.
3. Cerrar el Monitor Serie antes de ejecutar el capturador Python.
4. Realizar una captura de 10 segundos.
5. Comprobar aproximadamente 500 filas, intervalo medio cercano a 20 ms y presión siempre válida.
6. Revisar también que la presión cambie aproximadamente cada 100 ms (puede repetirse por más tiempo si el valor redondeado no cambia).

## Nota de compilación

El entorno de edición no dispone de PlatformIO, por lo que el proyecto debe compilarse localmente desde PlatformIO antes de utilizarlo en el dispositivo.
