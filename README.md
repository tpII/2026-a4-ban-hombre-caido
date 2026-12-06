# Cuidapp · Sistema BAN de detección de caídas

Cuidapp es un prototipo de monitoreo para adultos mayores desarrollado por el **Grupo A4 de Taller de Proyecto II · Facultad de Ingeniería, UNLP**. Un dispositivo portátil basado en ESP32 analiza el movimiento en la propia placa. Si el modelo detecta una posible caída, el dispositivo activa un aviso sonoro y, cuando está conectado al broker, envía una alerta al panel web de la red local.

[Arquitectura de software](#arquitectura-de-software) · [Hardware](#hardware) · [Modelo de detección](#modelo-de-detección) · [Puesta en marcha](#puesta-en-marcha) · [Estado del proyecto](#estado-del-proyecto)

![Panel web de Cuidapp con estado Conectado, una alerta pendiente y su registro en el historial](docs/img/cuidapp-panel.png)

*Panel de Cuidapp con una alerta de demostración enviada mediante MQTT en un entorno de prueba.*

## Arquitectura de software

La **Figura 1 del informe final** resume el recorrido desde los sensores hasta el aviso local y el panel web. Las colas de FreeRTOS separan el camino de inferencia del de telemetría.

<p align="center">
  <a href="docs/img/arquitectura-software.png"><img src="docs/img/arquitectura-software.png" width="420" alt="Arquitectura de software: los sensores alimentan las colas de inferencia y telemetría del ESP32. La inferencia controla el buzzer; la tarea de comunicación publica en Mosquitto y Cuidapp recibe los mensajes por WebSocket."></a>
</p>

1. **Adquisición:** el MPU6050 mide aceleración y velocidad angular. El BMP180 mide la presión, que el firmware convierte en una estimación de altura relativa.
2. **Inferencia local:** el ESP32 clasifica ventanas de datos con el modelo exportado por Edge Impulse. Si la puntuación de caída supera el 80 %, activa el buzzer. La detección y el aviso sonoro no dependen del broker.
3. **Comunicación y visualización:** el ESP32 publica por MQTT sobre TCP. Cuidapp, desarrollado con React y MQTT.js, se suscribe al mismo broker Mosquitto por WebSocket.

| Tópico MQTT | Uso en Cuidapp |
| --- | --- |
| `prueba/salida` | Indica actividad del ESP32 a partir de la telemetría válida. Tras 6 segundos sin muestras válidas, el panel muestra **Desconectado**. |
| `ban/dispositivo_01/alerta` | Muestra una alerta visual y la registra en el historial del navegador, donde se puede marcar como atendida. |

Marcar una alerta como atendida **no apaga el buzzer**. El historial es local: solo registra mensajes recibidos mientras el panel está abierto y no se sincroniza entre dispositivos.

## Hardware

El prototipo usa un ESP32, un MPU6050, un BMP180 y un buzzer. Los sensores están conectados a dos buses I²C; el buzzer se controla por GPIO 27.

![Esquemático del informe final: MPU6050 en GPIO 21 y 22, BMP180 en GPIO 25 y 26, y buzzer en GPIO 27](docs/img/conexiones-hardware.png)

*Figura 2 del informe final: conexiones del hardware.*

## Modelo de detección

El equipo registró caídas simuladas y actividades cotidianas, preparó las muestras y entrenó un clasificador de **caída** y **no caída** en Edge Impulse. El modelo usa siete señales: tres ejes de aceleración, tres de velocidad angular y la altura relativa. El firmware ejecuta la inferencia en ventanas consecutivas de 2 segundos, sin solapamiento. El paso de 250 ms de la figura corresponde al **entrenamiento**, no a la ejecución en la placa.

![Flujo de preparación y entrenamiento: captura CSV, revisión y recorte, ventanas en Edge Impulse, entrenamiento y exportación del modelo al ESP32](docs/img/flujo-entrenamiento.png)

*Figura 5 del informe final: preparación de muestras, entrenamiento y exportación del modelo.*

## Puesta en marcha

### 1. Broker MQTT

En una computadora de la red local, iniciá [Mosquitto](https://mosquitto.org/man/mosquitto-conf-5.html) con un puerto MQTT/TCP para el ESP32 y otro MQTT/WebSocket para el navegador. El siguiente ejemplo usa los puertos `1883` y `9001`. Reemplazá `192.168.1.100` por la IPv4 de esa computadora en la red de pruebas y guardá el archivo como `mosquitto.conf`:

```conf
allow_anonymous true

listener 1883 192.168.1.100
protocol mqtt

listener 9001 192.168.1.100
protocol websockets
```

```bash
mosquitto -c mosquitto.conf -v
```

> Este montaje no usa autenticación MQTT ni TLS. Usalo solo en una red privada de pruebas y no expongas los puertos a Internet.

### 2. Firmware del ESP32

Abrí [`firmware_esp32/`](firmware_esp32/) con PlatformIO y cargá el firmware en el ESP32. Configurá por USB el Wi-Fi de 2,4 GHz y el broker con la IPv4 de la computadora y el puerto TCP `1883`. La [guía de configuración por USB](firmware_esp32/WIFI_USB.md) explica cómo hacerlo sin recompilar para cambiar la red o el broker.

### 3. Panel web

Con Node.js 22 (22.13 o posterior), creá `web_app/.env.local` con la dirección WebSocket. Usá la IP real del broker, no `localhost` si el panel se abre desde un celular:

```dotenv
VITE_MQTT_URL=ws://192.168.1.100:9001
```

Desde la raíz del repositorio:

```bash
cd web_app
npm ci
npm run dev -- --host
```

Abrí la URL que muestra Vite. Desde un celular conectado a la misma red, usá la URL de red de la computadora que ejecuta Vite. El panel mostrará **Conectado** cuando reciba telemetría válida del ESP32.

## Estructura del repositorio

| Ruta | Contenido |
| --- | --- |
| [`firmware_esp32/`](firmware_esp32/) | Firmware en C++ con Arduino y FreeRTOS, adquisición, inferencia y publicación MQTT. |
| [`web_app/`](web_app/) | Panel Cuidapp en React y Vite, cliente MQTT.js y pruebas del monitor. |
| [`entrenamiento/`](entrenamiento/) | Captura y preparación de muestras. Ver la [guía de preparación del dataset](entrenamiento/LEEME_preparacion_dataset.txt). |
| [`docs/img/`](docs/img/) | Diagramas originales del informe final y captura del panel. |

## Estado del proyecto

`main` contiene la versión estable del prototipo académico. El modelo de `segundo-entrenamiento` sigue en evaluación antes de integrarse. Los falsos positivos aún requieren ajustes y más ensayos. El prototipo no sustituye un sistema certificado de asistencia o emergencias.
