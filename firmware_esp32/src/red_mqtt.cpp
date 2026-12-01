#include "red_mqtt.h"
#include "config.h"
#include <WiFi.h>

// Variables compartidas desde tarea_ia.cpp para medir T_com
extern volatile unsigned long tInicioEnvioMqttMs;
extern volatile bool esperandoAckLatencia;

// Instanciación de los objetos de red
WiFiClient espClient;
PubSubClient client(espClient);

void setup_wifi() {
  delay(10);
  Serial.println("\nConectando a WiFi...");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi conectado.");
}

void mqtt_callback(char* topic, byte* payload, unsigned int length) {
  if (esperandoAckLatencia && strcmp(topic, "ban/dispositivo_01/ack") == 0) {
    unsigned long rttMs = millis() - tInicioEnvioMqttMs;
    float tRedMs = rttMs / 2.0f;
    esperandoAckLatencia = false;
    //Serial.printf("[LATENCIA RED] RTT: %lu ms | T_red (1 sentido hacia React): %.2f ms\n",
      //            rttMs, tRedMs);
    return;
  }

  Serial.print("Mensaje recibido en [");
  Serial.print(topic);
  Serial.print("]: ");
  for (unsigned int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
  }
  Serial.println();
}

void setup_mqtt() {
  client.setServer(MQTT_HOST, MQTT_PORT);
  client.setCallback(mqtt_callback);
}

void reconnect_mqtt() {
  while (!client.connected()) {
    Serial.print("Intentando conexión MQTT...");
    if (client.connect("ESP32_Prueba")) {
      Serial.println("conectado");
      client.subscribe("prueba/entrada");
      client.subscribe("ban/dispositivo_01/ack");
    } else {
      Serial.print("falló, rc=");
      Serial.print(client.state());
      Serial.println(" reintentando en 5s");
      delay(5000);
    }
  }
}