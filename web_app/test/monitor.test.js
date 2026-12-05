import assert from 'node:assert/strict';
import test from 'node:test';
import { registrarCaida, atenderCaida, leerHistorial, guardarHistorial, esTelemetria, dispositivoActivo } from '../src/monitor.js';

const inicio = 1790000000000;

test('agrupa detecciones seguidas y deja registradas nuevas alertas después de atender', () => {
  const a = registrarCaida([], inicio, 'a');
  const b = registrarCaida(a, inicio + 2000, 'b');
  assert.deepEqual(b, [{ id: 'a', fecha: inicio, ultimaDeteccion: inicio + 2000, atendidaEn: null }]);
  const atendido = atenderCaida(b, 'a', inicio + 3000);
  const nuevo = registrarCaida(atendido, inicio + 4000, 'b');
  assert.equal(nuevo[0].id, 'b');
  assert.equal(nuevo[1].atendidaEn, inicio + 3000);
});

test('una detección posterior a seis segundos crea un registro independiente', () => {
  const a = registrarCaida([], inicio, 'a');
  const b = registrarCaida(a, inicio + 6500, 'b');
  assert.deepEqual(b.map(x => x.id), ['b', 'a']);
  assert.equal(atenderCaida(b, 'a', inicio + 8000)[0].atendidaEn, null);
});

test('reconstruye el historial guardado y tolera datos dañados', () => {
  const datos = new Map();
  const storage = { setItem: (k, v) => datos.set(k, v), getItem: k => datos.get(k) ?? null };
  const historial = atenderCaida(registrarCaida([], inicio, 'a'), 'a', inicio + 1);
  assert.equal(guardarHistorial(storage, historial), true);
  assert.deepEqual(leerHistorial(storage), historial);
  storage.getItem = () => '{mal';
  assert.deepEqual(leerHistorial(storage), []);
  assert.equal(guardarHistorial(null, historial), false);
});

test('el broker solo no prueba actividad del ESP32; la telemetría vence', () => {
  assert.equal(dispositivoActivo(true, null, 1000), false);
  assert.equal(dispositivoActivo(false, 900, 1000), false);
  assert.equal(dispositivoActivo(true, 900, 6899), true);
  assert.equal(dispositivoActivo(true, 900, 6900), false);
  assert.equal(esTelemetria('510,0.0000,-9.8123,1,0,0,0'), true);
  for (const payload of ['', 'Caida', '510,0,0,,0,0,0', '510,NaN,0,1,0,0,0', '-1,0,0,0,0,0,0']) {
    assert.equal(esTelemetria(payload), false, payload);
  }
});
