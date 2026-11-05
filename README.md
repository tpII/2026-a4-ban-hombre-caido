# Sistema de Monitoreo y Detección de Caídas (BAN)

Un sistema tipo *wearable* diseñado para monitorear y detectar caídas en adultos mayores. El proyecto integra un dispositivo físico basado en ESP32 y un Dashboard interactivo desarrollado en React, comunicados a través del protocolo MQTT.

Proyecto desarrollado para la cátedra **Taller de Proyecto II**

---

## Características Principales

- **Detección Automática:** Monitoreo continuo de aceleración, giroscopio y presión atmosférica para identificar caídas bruscas.
- **Dashboard Web:** Interfaz web responsiva que recibe los datos y actualiza el estado del paciente de forma dinámica sin necesidad de recargar la página.
- **Alertas Bidireccionales:** 
  - Alarma local en el dispositivo (Buzzer y LED).
  - Alerta visual de emergencia en el Dashboard Web.
- **Control Remoto:** Capacidad de apagar la alarma directamente desde la interfaz web (publicación de tramas de control vía MQTT).
- **Monitor de Conectividad:** La aplicación web detecta si el hardware pierde conexión o sufre fallas en el bus de los sensores I2C.

---

## 🛠️ Arquitectura y Tecnologías

El sistema sigue una arquitectura de Red de Área Corporal (BAN) comunicada con la nube:

1. **Hardware / Nodo Sensor (C++ / PlatformIO):**
   - **Microcontrolador:**  ESP32.
   - **Sensores:** MPU6050 (Acelerómetro de 3 ejes y Giroscopio) y BMP180 (Barómetro/Altímetro).
   - **Actuadores:** Buzzer pasivo/activo y LED indicador.
   - **Conectividad:** Wi-Fi y Cliente MQTT (`PubSubClient`).

2. **Nube / Middleware (MQTT):**
   - **Broker:** EMQX (`broker.emqx.io`).

3. **Frontend / Interfaz Web (React / Vite):**
   - **Framework:** React.js.
   - **Librería de Conexión:** `mqtt` (por WebSockets en el puerto 8084).
   - Parseo de datos mediante expresiones regulares y renderizado condicional del estado del paciente.

---

## 📸 Interfaz de Usuario

<img width="1272" height="602" alt="WhatsApp Image 2026-11-05 at 00 31 41" src="https://github.com/user-attachments/assets/ba7cfa46-087f-4779-8f93-0336cc7750df" />
