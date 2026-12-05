export function leerAlerta(texto) {
  if (texto.trim() === 'Caida') return {};
  try {
    const datos = JSON.parse(texto);
    return datos?.evento === 'Caida' ? datos : null;
  } catch {
    return null;
  }
}

export function medirLatencia(alerta, recepcionUnixMs, recepcionMonoMs, montajeMonoMs) {
  const sensorUs = alerta.sensor_a_envio_us;
  const envioUnixMs = alerta.envio_unix_ms;
  const sensorAPublicacionMs = Number.isSafeInteger(sensorUs) && sensorUs >= 0
    ? sensorUs / 1000 : null;
  const mqttMs = Number.isSafeInteger(envioUnixMs) && envioUnixMs > 0
    && Number.isSafeInteger(recepcionUnixMs) && recepcionUnixMs >= envioUnixMs
    ? recepcionUnixMs - envioUnixMs : null;
  const webHastaDOMMs = montajeMonoMs - recepcionMonoMs;
  const totalEstimadoMs = sensorAPublicacionMs !== null && mqttMs !== null
    ? sensorAPublicacionMs + mqttMs + webHastaDOMMs : null;
  return { sensorAPublicacionMs, mqttMs, webHastaDOMMs, totalEstimadoMs };
}
