# Cambiar el Wi-Fi y el broker MQTT por USB

1. Cargá el firmware actualizado una sola vez con **Upload** de PlatformIO.
2. Conectá la placa con un cable USB de datos. Cerrá el Monitor Serie y cualquier script de captura que use el mismo COM.
3. En la terminal de Windows, desde `firmware_esp32`, ejecutá:

   ```powershell
   py -m pip install pyserial
   py -m serial.tools.list_ports
   py configurar_wifi.py --port COM5
   ```

   La instalación es por única vez. Cambiá `COM5` por el puerto de la placa. Escribí el SSID exacto e ingresá la clave en el prompt (no se muestra). Para una red abierta, dejala vacía. Usá una red compatible de 2,4 GHz.

El ESP32 prueba la red antes de guardar el SSID y la clave en su memoria flash (NVS). Si no se conecta, conserva la configuración previa y vuelve a intentar esa red. La configuración guardada se usa al reiniciar; para cambiarla solo tenés que volver a ejecutar el script.

## Configurar Mosquitto

En la notebook que ejecuta Mosquitto, corré `ipconfig` y buscá la **IPv4 del adaptador conectado a la red del ESP32**. No uses la puerta de enlace ni `127.0.0.1`. Pasale esa IP al configurador (la del ejemplo es ilustrativa):

```powershell
py configurar_wifi.py --port COM5 --broker-ip 192.168.43.10 --broker-port 1883
```

`--broker-port` se puede omitir si usás `1883`. El ESP32 guarda el broker en la flash por separado del Wi-Fi y aplica el cambio sin reiniciar el firmware. Si solo cambió la IP de la notebook, no hace falta volver a ingresar el Wi-Fi. Si cambiaron ambas cosas, ejecutá los dos comandos. Después de cargar este firmware por primera vez, configurá el broker por USB: ya no hay una IP fija en el código.

«Broker guardado» confirma el guardado, no que Mosquitto haya aceptado la conexión. Para verificar eso, cerrá el script y mirá si aparece `MQTT conectado.` en el Monitor Serie. Mosquitto debe escuchar en la interfaz de red, no solo en localhost, y el firewall tiene que permitir el acceso desde esa red. Este firmware se conecta sin autenticación MQTT ni TLS: usalo solo en una red privada de pruebas y no abras el puerto a Internet.

No hace falta escribir las claves del Wi-Fi en el repositorio. Se guardan en la placa sin cifrado adicional del firmware: usá un equipo y una placa de confianza.
