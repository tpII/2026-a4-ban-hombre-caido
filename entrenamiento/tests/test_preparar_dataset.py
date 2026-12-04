import csv
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


SCRIPT = Path(__file__).resolve().parents[1] / 'preparar_dataset.py'
AXES = ['acc_x', 'acc_y', 'acc_z', 'gyro_x', 'gyro_y', 'gyro_z']


class RecortesTests(unittest.TestCase):
    def test_exporta_sin_flag_y_con_el_formato_del_38(self):
        with tempfile.TemporaryDirectory(dir=os.environ.get('TMPDIR')) as temp:
            base = Path(temp)
            datos = base / 'dataset'
            datos.mkdir()
            salida = base / 'salida_procesamiento'
            for columna in ('altura_m', 'altura_relativa_m', 'presion_pa'):
                with (datos / f'{columna}.csv').open('w', newline='', encoding='utf-8') as f:
                    writer = csv.writer(f)
                    writer.writerow(['etiqueta', 'tiempo_relativo_s', 'tiempo_esp_ms', *AXES, columna])
                    for i in range(5):
                        writer.writerow(['CAIDA', i, 12500 + 1000*i, 10 if i == 2 else 1,
                                         0, 0, 0, 0, 0, 101000 if columna == 'presion_pa' else -0.25*i])
            result = subprocess.run([sys.executable, '-B', str(SCRIPT), '--input', str(datos),
                                     '--output', str(salida)], check=True, capture_output=True, text=True)
            eventos = salida / 'eventos_caida'
            self.assertEqual(sorted(p.name for p in eventos.glob('*.csv')),
                             ['altura_m_evento.csv', 'altura_relativa_m_evento.csv'], result.stdout)
            for p in eventos.glob('*.csv'):
                with p.open(encoding='utf-8', newline='') as f:
                    rows = list(csv.reader(f))
                self.assertEqual(rows[0], ['timestamp', *AXES, 'altura_m'])
                self.assertEqual([row[0] for row in rows[1:]], ['13500', '14500', '15500'])
                self.assertEqual([float(row[-1]) for row in rows[1:]], [-0.25, -0.5, -0.75])
            self.assertTrue((salida / 'revision_eventos.csv').exists())
            self.assertTrue((salida / 'graficos_caida/altura_m.png').exists())

            # Una revisión previa no debe impedir el recorte de un ensayo nuevo.
            planilla = salida / 'revision_eventos.csv'
            with planilla.open('w', encoding='utf-8', newline='') as f:
                writer = csv.writer(f)
                writer.writerow(['archivo', 'inicio_evento_s', 'fin_evento_s', 'revisado', 'observaciones'])
                writer.writerow(['altura_m.csv', 2, 3, 'NO', ''])
            (eventos / 'altura_relativa_m_evento.csv').unlink()
            subprocess.run(result.args, check=True, capture_output=True, text=True)
            self.assertTrue((eventos / 'altura_relativa_m_evento.csv').exists())
            with (eventos / 'altura_m_evento.csv').open(encoding='utf-8', newline='') as f:
                self.assertEqual([row['timestamp'] for row in csv.DictReader(f)], ['14500', '15500'])
