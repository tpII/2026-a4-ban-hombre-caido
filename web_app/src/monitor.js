// Mantener la clave original para conservar el historial tras el cambio de marca.
export const CLAVE_HISTORIAL = 'amparo.historial.v1';
const SILENCIO_MS = 6000;
const LIMITE_ATENDIDAS = 100;

function conservar(avisos) {
  let atendidas = 0;
  return avisos.filter(aviso => aviso.atendidaEn === null || ++atendidas <= LIMITE_ATENDIDAS);
}

export function registrarCaida(avisos, fecha, id) {
  const ultimo = avisos[0];
  if (ultimo?.atendidaEn === null && fecha >= ultimo.ultimaDeteccion && fecha - ultimo.ultimaDeteccion < SILENCIO_MS) {
    return [{ ...ultimo, ultimaDeteccion: fecha }, ...avisos.slice(1)];
  }
  return [{ id, fecha, ultimaDeteccion: fecha, atendidaEn: null }, ...avisos];
}

export function atenderCaida(avisos, id, fecha) {
  return conservar(avisos.map(aviso => aviso.id === id && aviso.atendidaEn === null
    ? { ...aviso, atendidaEn: fecha } : aviso));
}

function fechaValida(fecha) {
  return Number.isSafeInteger(fecha) && fecha >= 0 && fecha <= 8.64e15;
}

export function leerHistorial(storage, respaldo = []) {
  if (!storage) return respaldo;
  try {
    const avisos = JSON.parse(storage.getItem(CLAVE_HISTORIAL) ?? '[]');
    if (!Array.isArray(avisos)) return [];
    return conservar(avisos.filter(aviso => aviso && typeof aviso.id === 'string'
      && fechaValida(aviso.fecha) && fechaValida(aviso.ultimaDeteccion)
      && (aviso.atendidaEn === null || fechaValida(aviso.atendidaEn))));
  } catch {
    return respaldo;
  }
}

export function guardarHistorial(storage, avisos) {
  try {
    if (!storage) return false;
    storage.setItem(CLAVE_HISTORIAL, JSON.stringify(avisos));
    return true;
  } catch {
    return false;
  }
}

export function esTelemetria(payload) {
  const campos = payload.trim().split(',');
  return campos.length === 7 && /^\d{1,10}$/.test(campos[0]) && Number(campos[0]) <= 0xffffffff
    && campos.slice(1).every(campo => campo.trim() !== '' && Number.isFinite(Number(campo)));
}

export function dispositivoActivo(broker, ultimaMuestra, ahora) {
  return broker && ultimaMuestra !== null && ahora >= ultimaMuestra && ahora - ultimaMuestra < SILENCIO_MS;
}
