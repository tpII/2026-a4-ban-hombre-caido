import importlib.util
from pathlib import Path
import unittest
from unittest.mock import Mock, patch


script = Path(__file__).resolve().parents[1] / 'capturar_dataset.py'
spec = importlib.util.spec_from_file_location('capturar_dataset', script)
assert spec is not None and spec.loader is not None
captura = importlib.util.module_from_spec(spec)
spec.loader.exec_module(captura)


class CapturaAlturaTests(unittest.TestCase):
    def test_conserva_altura_relativa_fraccionaria_y_negativa(self):
        muestra = captura.parse_serial_line(b'DATA_ALTURA,100,1,2,3,4,5,6,-0.4375\n')
        self.assertIsNotNone(muestra)
        assert muestra is not None
        self.assertEqual(muestra.get('altura_m'), -0.4375)
        self.assertIn('altura_m', captura.CSV_FIELDS)
        self.assertNotIn('altura_relativa_m', captura.CSV_FIELDS)
        self.assertNotIn('presion_pa', captura.CSV_FIELDS)

    def test_no_confunde_la_presion_del_protocolo_anterior_con_altura(self):
        self.assertIsNone(captura.parse_serial_line(b'DATA,100,1,2,3,4,5,6,100930\n'))

    def test_ignora_altura_no_finita(self):
        self.assertIsNone(captura.parse_serial_line(b'DATA_ALTURA,100,1,2,3,4,5,6,nan\n'))

    def test_expira_aunque_sigan_llegando_tramas_antiguas(self):
        puerto = Mock()
        puerto.readline.side_effect = [b'DATA,100,1,2,3,4,5,6,100930\n'] * 2 + [
            AssertionError('La captura siguió esperando después del límite')
        ]
        with patch.object(captura.time, 'monotonic', side_effect=[0.0, 1.0, 3.1]):
            with self.assertRaisesRegex(TimeoutError, 'DATA_ALTURA'):
                captura.capture_trial(puerto, 10.0)
