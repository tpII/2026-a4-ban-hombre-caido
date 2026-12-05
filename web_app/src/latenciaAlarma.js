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
  const ventanaUs = alerta.ventana_a_envio_us;
  const envioUnixMs = alerta.envio_unix_ms;
  const ventanaAPublicacionMs = Number.isSafeInteger(ventanaUs) && ventanaUs >= 0
    ? ventanaUs / 1000 : null;
  const mqttMs = Number.isSafeInteger(envioUnixMs) && envioUnixMs > 0
    && Number.isSafeInteger(recepcionUnixMs) && recepcionUnixMs >= envioUnixMs
    ? recepcionUnixMs - envioUnixMs : null;
  const webHastaDOMMs = montajeMonoMs - recepcionMonoMs;
  const totalEstimadoMs = ventanaAPublicacionMs !== null && mqttMs !== null
    ? ventanaAPublicacionMs + mqttMs + webHastaDOMMs : null;
  return { ventanaAPublicacionMs, mqttMs, webHastaDOMMs, totalEstimadoMs };
}
