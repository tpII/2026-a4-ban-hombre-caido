"""Configura el Wi-Fi o el broker MQTT del ESP32 por USB."""
import argparse
from getpass import getpass
from ipaddress import IPv4Address
from time import monotonic


def comando(ssid, clave):
    campos = (ssid.encode('utf-8'), clave.encode('utf-8'))
    if any(c < 32 or c == 127 for campo in campos for c in campo):
        raise ValueError('El nombre y la contraseña no deben tener caracteres de control.')
    if not 1 <= len(campos[0]) <= 32:
        raise ValueError('El nombre de red debe tener de 1 a 32 bytes.')
    if campos[1] and not 8 <= len(campos[1]) <= 63:
        raise ValueError('La contraseña debe tener de 8 a 63 bytes, o estar vacía si la red es abierta.')
    return b'WIFI\t' + b'\t'.join(campos) + b'\n'


def comando_mqtt(ip, puerto):
    try:
        direccion = IPv4Address(ip)
    except ValueError:
        raise ValueError('Ingresá la IPv4 de la notebook que ejecuta Mosquitto.') from None
    if not 1 <= direccion.packed[0] <= 223 or direccion.is_loopback:
        raise ValueError('Usá la IPv4 de la notebook en la red, no localhost ni una dirección reservada.')
    if not 1 <= puerto <= 65535:
        raise ValueError('El puerto MQTT debe estar entre 1 y 65535.')
    return f'MQTT\t{direccion}\t{puerto}\n'.encode('ascii')


def esperar_listo(puerto, consulta, listo):
    # Abrir el COM puede reiniciar la placa. Esperar a que responda antes de enviar la clave.
    limite = monotonic() + 15
    reintento = 0
    while monotonic() < limite:
        if monotonic() >= reintento:
            puerto.write(consulta)
            reintento = monotonic() + 1
        if puerto.readline().strip() == listo:
            return
    raise TimeoutError('El ESP32 no respondió. Revisá el COM y que tenga el firmware nuevo.')


def configurar(puerto, datos):
    esperar_listo(puerto, b'WIFI?\n', b'WIFI_READY')

    puerto.write(b'\n' + datos)
    limite = monotonic() + 30
    guardado = False
    errores = {
        b'WIFI_INVALID': 'El ESP32 rechazó el formato de la configuración.',
        b'WIFI_FAILED': 'No pudo conectarse a esa red. Se mantuvo la configuración anterior.',
        b'WIFI_STORAGE_ERROR': 'No pudo guardar la nueva configuración. Se volvió a intentar la red anterior.',
        b'WIFI_BUSY': 'Ya hay una prueba Wi-Fi en curso. Esperá unos segundos y volvé a intentar.',
    }
    while monotonic() < limite:
        linea = puerto.readline().strip()
        if linea == b'WIFI_SAVED':
            guardado = True
        elif linea == b'WIFI_CONNECTED' and guardado:
            return True
        elif linea in errores:
            raise RuntimeError(errores[linea])
    raise TimeoutError('No llegó la confirmación de la placa; no se pudo verificar el cambio.')


def configurar_mqtt(puerto, datos):
    esperar_listo(puerto, b'\nMQTT?\n', b'MQTT_READY')
    puerto.write(b'\n' + datos)
    limite = monotonic() + 15
    while monotonic() < limite:
        linea = puerto.readline().strip()
        if linea == b'MQTT_SAVED':
            return True
        if linea == b'MQTT_INVALID':
            raise RuntimeError('El ESP32 rechazó la IP o el puerto del broker.')
        if linea == b'MQTT_STORAGE_ERROR':
            raise RuntimeError('No se pudo guardar el broker; se mantuvo el anterior.')
    raise TimeoutError('No llegó la confirmación de guardado del broker.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port', required=True, help='Puerto USB serie, por ejemplo COM5')
    parser.add_argument('--broker-ip', help='Cambia solo el broker MQTT a esta IPv4')
    parser.add_argument('--broker-port', type=int, help='Puerto MQTT (por defecto 1883)')
    args = parser.parse_args()
    if args.broker_port is not None and args.broker_ip is None:
        parser.error('--broker-port requiere --broker-ip')
    try:
        import serial
    except ImportError:
        parser.exit(1, 'Instalá pyserial con: py -m pip install pyserial\n')
    try:
        if args.broker_ip is not None:
            datos = comando_mqtt(args.broker_ip, 1883 if args.broker_port is None else args.broker_port)
            aplicar = configurar_mqtt
            mensaje = 'Broker guardado. El ESP32 intentará conectarse; el guardado no confirma la conexión a MQTT.'
        else:
            datos = comando(input('Nombre de red (SSID): '), getpass('Contraseña (Enter si es abierta): '))
            aplicar = configurar
            mensaje = 'Wi-Fi conectado y guardado en el ESP32. Esto no verifica la conexión al broker MQTT.'
        print('Esperando respuesta del ESP32…', flush=True)
        with serial.Serial(args.port, 115200, timeout=0.25, write_timeout=2) as puerto:
            aplicar(puerto, datos)
    except (ValueError, RuntimeError, OSError, EOFError) as error:
        parser.exit(1, f'Error: {error}\n')
    print(mensaje)


if __name__ == '__main__':
    main()
