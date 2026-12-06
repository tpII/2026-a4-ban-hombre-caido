import { useCallback, useEffect, useRef, useState } from 'react';
import mqtt from 'mqtt';
import { leerAlerta } from './latenciaAlarma.js';
import { atenderCaida, CLAVE_HISTORIAL, dispositivoActivo, esTelemetria, guardarHistorial, leerHistorial, registrarCaida } from './monitor.js';

const BROKER_WS = import.meta.env.VITE_MQTT_URL || 'ws://192.168.1.41:9001';
const ALERTA = 'ban/dispositivo_01/alerta';
const TELEMETRIA = 'prueba/salida';

function almacenamiento() {
  try { return window.localStorage; } catch { return null; }
}

export default function useMonitor() {
  const [avisos, setAvisos] = useState(() => leerHistorial(almacenamiento()));
  const historial = useRef(avisos);
  const persistido = useRef(true);
  const [errorGuardado, setErrorGuardado] = useState(false);
  const [conectado, setConectado] = useState(false);
  const actualizar = useCallback(transformar => {
    const storage = almacenamiento();
    const anterior = persistido.current ? leerHistorial(storage, historial.current) : historial.current;
    const siguiente = transformar(anterior);
    historial.current = siguiente;
    setAvisos(siguiente);
    persistido.current = guardarHistorial(storage, siguiente);
    setErrorGuardado(!persistido.current);
  }, []);

  useEffect(() => {
    const sincronizar = evento => {
      const storage = almacenamiento();
      if (!persistido.current || !storage || evento.storageArea !== storage
          || (evento.key !== CLAVE_HISTORIAL && evento.key !== null)) return;
      const siguiente = leerHistorial(storage, historial.current);
      historial.current = siguiente;
      setAvisos(siguiente);
    };
    window.addEventListener('storage', sincronizar);
    return () => window.removeEventListener('storage', sincronizar);
  }, []);

  useEffect(() => {
    const client = mqtt.connect(BROKER_WS, { reconnectPeriod: 2000, resubscribe: false });
    let ultimaMuestra = null;
    let escuchaAlertas = false;
    let escuchaTelemetria = false;
    let ciclo = 0;
    const actualizarEstado = () => setConectado(dispositivoActivo(escuchaTelemetria && client.connected, ultimaMuestra, performance.now()));
    const desconectar = () => {
      ciclo++;
      escuchaAlertas = false;
      escuchaTelemetria = false;
      ultimaMuestra = null;
      actualizarEstado();
    };
    const recibir = (topic, message, packet) => {
      if (!client.connected || packet.retain) return;
      const texto = message.toString();
      if (escuchaTelemetria && topic === TELEMETRIA && esTelemetria(texto)) {
        ultimaMuestra = performance.now();
        actualizarEstado();
      } else if (escuchaAlertas && topic === ALERTA && leerAlerta(texto)) {
        const fecha = Date.now();
        const id = `${fecha}-${globalThis.crypto?.randomUUID?.() ?? Math.random().toString(36).slice(2)}`;
        actualizar(anteriores => registrarCaida(anteriores, fecha, id));
      }
    };
    const suscribir = () => {
      desconectar();
      const conectadoEn = ciclo;
      // Un rechazo de telemetría no debe impedir recibir alertas de caída.
      escuchaAlertas = true;
      client.subscribe(ALERTA, (error, grants) => {
        if (ciclo === conectadoEn && (error || grants?.some(grant => grant.qos >= 128))) escuchaAlertas = false;
      });
      client.subscribe(TELEMETRIA, (error, grants) => {
        if (ciclo !== conectadoEn) return;
        escuchaTelemetria = !error && grants?.some(grant => grant.qos < 128) === true;
        actualizarEstado();
      });
    };
    client.on('connect', suscribir);
    client.on('message', recibir);
    for (const evento of ['close', 'offline', 'error']) client.on(evento, desconectar);
    const intervalo = window.setInterval(actualizarEstado, 500);
    document.addEventListener('visibilitychange', actualizarEstado);
    return () => {
      ciclo++;
      window.clearInterval(intervalo);
      document.removeEventListener('visibilitychange', actualizarEstado);
      client.off('connect', suscribir);
      client.off('message', recibir);
      for (const evento of ['close', 'offline', 'error']) client.off(evento, desconectar);
      client.end(true);
    };
  }, [actualizar]);

  const atender = id => actualizar(anteriores => atenderCaida(anteriores, id, Date.now()));
  return { avisos, conectado, atender, errorGuardado };
}
