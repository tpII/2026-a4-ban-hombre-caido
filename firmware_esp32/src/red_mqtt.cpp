#include "red_mqtt.h"
#include <Preferences.h>
#include <WiFi.h>
#include <cstring>

// Instanciación de los objetos de red
WiFiClient espClient;
PubSubClient client(espClient);

namespace {
struct Credenciales {
  char ssid[33];
  char clave[64];
};

constexpr char ESPACIO_NVS[] = "wifi-usb";
constexpr char LLAVE_NVS[] = "red";
constexpr char LLAVE_BROKER[] = "broker";
constexpr unsigned long TIEMPO_PRUEBA = 18000;
constexpr unsigned long REINTENTO_WIFI = 20000;

Credenciales ultimaRed{};
Credenciales candidata{};
// Cuatro octetos de IPv4 y dos bytes de puerto.
uint8_t broker[6]{};
bool brokerConfigurado = false;
bool mqttYaIntento = false;
unsigned long ultimoIntentoMqtt = 0;
bool probando = false;
unsigned long inicioConexion = 0;

bool campoValido(const char* campo, size_t capacidad, size_t minimo) {
  const auto* fin = static_cast<const char*>(memchr(campo, '\0', capacidad));
  if (fin == nullptr || static_cast<size_t>(fin - campo) < minimo) {
    return false;
  }
  for (; campo < fin; ++campo) {
    const auto c = static_cast<unsigned char>(*campo);
    if (c < 32 || c == 127) return false;
  }
  return true;
}

bool credencialesValidas(const Credenciales& red) {
  return campoValido(red.ssid, sizeof(red.ssid), 1) &&
         campoValido(red.clave, sizeof(red.clave), red.clave[0] ? 8 : 0);
}

bool guardar(const Credenciales& red) {
  Preferences prefs;
  if (!prefs.begin(ESPACIO_NVS)) return false;
  return prefs.putBytes(LLAVE_NVS, &red, sizeof(red)) == sizeof(red);
}

uint16_t puertoBroker(const uint8_t* datos) {
  return (static_cast<uint16_t>(datos[4]) << 8) | datos[5];
}

bool brokerValido(const uint8_t* datos) {
  return datos[0] > 0 && datos[0] < 224 && datos[0] != 127 && puertoBroker(datos) != 0;
}

void aplicarBroker() {
  client.disconnect();
  espClient.stop();
  client.setServer(IPAddress(broker[0], broker[1], broker[2], broker[3]), puertoBroker(broker));
  mqttYaIntento = false;
  brokerConfigurado = true;
}

void configurarBroker(char* direccion) {
  char* puerto = strchr(direccion, '\t');
  if (!puerto) {
    Serial.print("\nMQTT_INVALID\n");
    return;
  }
  *puerto++ = '\0';
  IPAddress ip;
  uint32_t numeroPuerto = 0;
  for (; *puerto >= '0' && *puerto <= '9'; ++puerto) {
    numeroPuerto = numeroPuerto * 10 + (*puerto - '0');
    if (numeroPuerto > 65535) break;
  }
  if (*puerto || !numeroPuerto || numeroPuerto > 65535 ||
      strspn(direccion, "0123456789.") != strlen(direccion) || !ip.fromString(direccion)) {
    Serial.print("\nMQTT_INVALID\n");
    return;
  }
  const uint8_t nuevo[] = {ip[0], ip[1], ip[2], ip[3],
                           static_cast<uint8_t>(numeroPuerto >> 8), static_cast<uint8_t>(numeroPuerto)};
  if (!brokerValido(nuevo)) {
    Serial.print("\nMQTT_INVALID\n");
    return;
  }
  Preferences prefs;
  if (!prefs.begin(ESPACIO_NVS) || prefs.putBytes(LLAVE_BROKER, nuevo, sizeof(nuevo)) != sizeof(nuevo)) {
    Serial.print("\nMQTT_STORAGE_ERROR\n");
    return;
  }
  memcpy(broker, nuevo, sizeof(broker));
  aplicarBroker();
  Serial.print("\nMQTT_SAVED\n");
}

void conectar(const Credenciales& red) {
  client.disconnect();
  espClient.stop();
  // WiFi.persistent(false) mantiene este cambio fuera de la flash hasta validarlo.
  WiFi.disconnect(false, true);
  if (red.ssid[0]) {
    WiFi.setMinSecurity(red.clave[0] ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN);
    WiFi.begin(red.ssid, red.clave[0] ? red.clave : nullptr);
  }
  inicioConexion = millis();
}

void procesarLinea(char* linea) {
  if (strcmp(linea, "MQTT?") == 0) {
    Serial.print("\nMQTT_READY\n");
    return;
  }
  if (strncmp(linea, "MQTT\t", 5) == 0) {
    configurarBroker(linea + 5);
    return;
  }
  if (strcmp(linea, "WIFI?") == 0) {
    Serial.println(probando ? "WIFI_BUSY" : "WIFI_READY");
    return;
  }
  if (strncmp(linea, "WIFI\t", 5) != 0) return;
  if (probando) {
    Serial.println("WIFI_BUSY");
    return;
  }

  char* ssid = linea + 5;
  char* clave = strchr(ssid, '\t');
  if (clave == nullptr) {
    Serial.println("WIFI_INVALID");
    return;
  }
  *clave++ = '\0';
  if (strlen(ssid) >= sizeof(candidata.ssid) || strlen(clave) >= sizeof(candidata.clave)) {
    Serial.println("WIFI_INVALID");
    return;
  }
  candidata = {};
  strcpy(candidata.ssid, ssid);
  strcpy(candidata.clave, clave);
  if (!credencialesValidas(candidata)) {
    candidata = {};
    Serial.println("WIFI_INVALID");
    return;
  }
  probando = true;
  conectar(candidata);
}

void leerSerial() {
  static char linea[104];
  static size_t largo = 0;
  static bool descartar = false;
  // Limitar el trabajo por vuelta aunque el puerto reciba datos continuamente.
  for (size_t i = 0; i < sizeof(linea) * 2 && Serial.available() > 0; ++i) {
    const int c = Serial.read();
    if (c < 0) break;
    if (c == '\n') {
      if (descartar) {
        Serial.println("WIFI_INVALID");
      } else {
        if (largo && linea[largo - 1] == 13) --largo;
        linea[largo] = '\0';
        procesarLinea(linea);
      }
      memset(linea, 0, sizeof(linea));
      largo = 0;
      descartar = false;
    } else if (c == 0 || largo == sizeof(linea) - 1) {
      descartar = true;
    } else if (!descartar) {
      linea[largo++] = static_cast<char>(c);
    }
  }
}
}  // namespace

void setup_wifi() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);

  Preferences prefs;
  if (prefs.begin(ESPACIO_NVS, true) &&
      prefs.getBytesLength(LLAVE_NVS) == sizeof(ultimaRed) &&
      prefs.getBytes(LLAVE_NVS, &ultimaRed, sizeof(ultimaRed)) == sizeof(ultimaRed) &&
      credencialesValidas(ultimaRed)) {
    conectar(ultimaRed);
  } else {
    ultimaRed = {};
    Serial.println("Wi-Fi sin configurar. Usá configurar_wifi.py por USB.");
  }
}

bool atender_wifi_serial() {
  leerSerial();
  if (probando) {
    if (WiFi.status() == WL_CONNECTED && WiFi.SSID() == candidata.ssid) {
      probando = false;
      const bool guardada = guardar(candidata);
      if (guardada) {
        ultimaRed = candidata;
      } else {
        conectar(ultimaRed);
      }
      candidata = {};
      // Una sola escritura evita que los logs de otras tareas corten el ACK.
      Serial.print(guardada ? "\nWIFI_SAVED\nWIFI_CONNECTED\n" : "\nWIFI_STORAGE_ERROR\n");
      return guardada;
    }
    if (millis() - inicioConexion >= TIEMPO_PRUEBA) {
      probando = false;
      candidata = {};
      conectar(ultimaRed);
      Serial.print("\nWIFI_FAILED\n");
    }
    return false;
  }

  if (ultimaRed.ssid[0] && WiFi.status() == WL_CONNECTED) return true;
  if (ultimaRed.ssid[0] && millis() - inicioConexion >= REINTENTO_WIFI) {
    conectar(ultimaRed);
  }
  return false;
}

void mqtt_callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Mensaje recibido en [");
  Serial.print(topic);
  Serial.print("]: ");
  for (unsigned int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
  }
  Serial.println();
}

void setup_mqtt() {
  client.setCallback(mqtt_callback);
  client.setSocketTimeout(2);
  espClient.setConnectionTimeout(2000);
  Preferences prefs;
  if (prefs.begin(ESPACIO_NVS, true) &&
      prefs.getBytesLength(LLAVE_BROKER) == sizeof(broker) &&
      prefs.getBytes(LLAVE_BROKER, broker, sizeof(broker)) == sizeof(broker) &&
      brokerValido(broker)) {
    aplicarBroker();
  } else {
    Serial.println("MQTT sin configurar. Usá configurar_wifi.py --broker-ip por USB.");
  }
}

void reconnect_mqtt() {
  if (!brokerConfigurado || (mqttYaIntento && millis() - ultimoIntentoMqtt < 5000)) return;
  mqttYaIntento = true;
  if (client.connect("ESP32_Prueba")) {
    Serial.println("MQTT conectado.");
    client.subscribe("prueba/entrada");
  } else {
    Serial.printf("MQTT no conectado (rc=%d).\n", client.state());
  }
  ultimoIntentoMqtt = millis();
}