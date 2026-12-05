import assert from 'node:assert/strict';
import test from 'node:test';
import { leerAlerta, medirLatencia } from '../src/latenciaAlarma.js';

const envio = 1_790_000_000_000;
const alerta = { evento: 'Caida', sensor_a_envio_us: 2_015_000, envio_unix_ms: envio };

test('mide desde la primera muestra y suma los tres tramos una sola vez', () => {
  assert.deepEqual(medirLatencia(leerAlerta(JSON.stringify(alerta)), envio + 19, 200, 204.5), {
    sensorAPublicacionMs: 2015,
    mqttMs: 19,
    webHastaDOMMs: 4.5,
    totalEstimadoMs: 2038.5,
  });
});

test('sin reloj válido no inventa cero ni una latencia total', () => {
  for (const reloj of [null, envio + 20, 0]) {
    assert.deepEqual(medirLatencia({ ...alerta, envio_unix_ms: reloj }, envio + 19, 200, 201), {
      sensorAPublicacionMs: 2015, mqttMs: null, webHastaDOMMs: 1, totalEstimadoMs: null,
    });
  }
});

test('acepta las alarmas anteriores y mantiene el aviso si faltan marcas', () => {
  const anterior = leerAlerta('Caida');
  assert.ok(anterior);
  assert.ok(leerAlerta('{"evento":"Caida"}'));
  assert.equal(medirLatencia(anterior, envio, 0, 1).totalEstimadoMs, null);
  assert.equal(leerAlerta('No Caida'), null);
  assert.equal(leerAlerta('{"evento":"Normal"}'), null);
});

test('un retardo MQTT de cero es válido si ambas marcas coinciden', () => {
  assert.equal(medirLatencia(alerta, envio, 10, 11).totalEstimadoMs, 2016);
});
