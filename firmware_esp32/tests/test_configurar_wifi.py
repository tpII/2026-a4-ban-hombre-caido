import importlib.util
from pathlib import Path
import unittest

script = Path(__file__).resolve().parents[1] / 'configurar_wifi.py'

class WifiSerialTests(unittest.TestCase):
    def setUp(self):
        self.assertTrue(script.is_file(), 'Falta el configurador Wi-Fi por USB')
        spec = importlib.util.spec_from_file_location('configurar_wifi', script)
        assert spec is not None and spec.loader is not None
        self.wifi = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(self.wifi)

    def test_comando_con_espacios_y_acentos(self):
        self.assertEqual(self.wifi.comando('Red de José', 'clave con espacios '),
                         'WIFI\tRed de José\tclave con espacios \n'.encode())

    def test_red_abierta(self):
        self.assertEqual(self.wifi.comando('Red', ''), b'WIFI\tRed\t\n')

    def test_rechaza_campos_invalidos(self):
        for ssid, clave in [('', ''), ('é'*17, ''), ('Red', 'corta'),
                            ('Red\nOtra', ''), ('Red', '12345678\t'), ('Red', '0'*64)]:
            with self.subTest(ssid=ssid):
                with self.assertRaises(ValueError):
                    self.wifi.comando(ssid, clave)

    def test_espera_confirmacion_ignorando_logs(self):
        class Puerto:
            def __init__(self):
                self.lineas = iter([b'logs de arranque\r\n', b'WIFI_READY\r\n', b'WIFI_SAVED\r\n', b'WIFI_CONNECTED\r\n'])
                self.escrito = []
            def readline(self):
                return next(self.lineas)
            def write(self, datos):
                self.escrito.append(datos)
        puerto = Puerto()
        self.assertTrue(self.wifi.configurar(puerto, b'WIFI\tRed\t\n'))
        self.assertEqual(puerto.escrito, [b'WIFI?\n', b'\nWIFI\tRed\t\n'])

    def test_comando_mqtt_independiente(self):
        self.assertEqual(self.wifi.comando_mqtt('192.168.43.10', 1883),
                         b'MQTT\t192.168.43.10\t1883\n')

    def test_rechaza_broker_invalido(self):
        for ip, puerto in [('192.168.1.999', 1883), ('0.0.0.0', 1883),
                           ('127.0.0.1', 1883), ('255.255.255.255', 1883),
                           ('192.168.43.10', 0), ('192.168.43.10', 65536)]:
            with self.subTest(ip=ip, puerto=puerto):
                with self.assertRaises(ValueError):
                    self.wifi.comando_mqtt(ip, puerto)

    def test_configuracion_mqtt_confirma_guardado_sin_esperar_conexion(self):
        class Puerto:
            def __init__(self):
                self.lineas = iter([b'WIFI_READY\n', b'MQTT_READY\n', b'MQTT_SAVED\n'])
                self.escrito = []
            def readline(self):
                return next(self.lineas)
            def write(self, datos):
                self.escrito.append(datos)
        puerto = Puerto()
        datos = b'MQTT\t192.168.43.10\t1883\n'
        self.assertTrue(self.wifi.configurar_mqtt(puerto, datos))
        self.assertEqual(puerto.escrito, [b'\nMQTT?\n', b'\n' + datos])
