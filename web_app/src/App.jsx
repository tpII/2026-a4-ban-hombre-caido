import { useEffect, useLayoutEffect, useRef, useState } from 'react';
import mqtt from 'mqtt';
import './App.css';
import { leerAlerta, medirLatencia } from './latenciaAlarma.js';

const BROKER_WS = 'ws://192.168.1.41:9001';
const TOPICO = 'ban/dispositivo_01/alerta';

function App() {
  const [alarma, setAlarma] = useState(null);
  const salidaLatencia = useRef(null);
  const maximoMs = useRef(null);
  const [estadoConexion, setEstadoConexion] = useState('Desconectado');
  const [ultimosAvisos] = useState([
    { hora: 'Hoy, 10:42', evento: 'Caída detectada', estado: 'Pendiente', tipo: 'badge-red' },
    { hora: 'Ayer, 18:15', evento: 'Auxilio por botón', estado: 'Atendido', tipo: 'badge-green' }
  ]);

  useEffect(() => {
    const client = mqtt.connect(BROKER_WS, {
      clientId: `web_react_${Math.random().toString(16).substring(2, 8)}`,
      clean: true,
      reconnectPeriod: 2000,
    });

    client.on('connect', () => {
      setEstadoConexion('Conectado');
      client.subscribe(TOPICO, (err) => {
        if (err) console.error('Error al suscribirse:', err);
      });
    });

    client.on('message', (topic, message) => {
      const recepcionMonoMs = performance.now();
      const recepcionUnixMs = Date.now();
      if (topic !== TOPICO) return;
      const datos = leerAlerta(message.toString());
      if (!datos) return;

      // Medir solo el mensaje que abre el banner, no los que llegan abierto.
      const nueva = { datos, recepcionUnixMs, recepcionMonoMs, visibleAlRecibir: document.visibilityState === 'visible' };
      setAlarma((actual) => actual ?? nueva);
    });

    client.on('error', (err) => {
      console.error('Error MQTT:', err);
      setEstadoConexion('Error');
    });

    return () => {
      client.removeAllListeners();
      client.end(true);
    };
  }, []);

  useLayoutEffect(() => {
    const montajeMonoMs = performance.now();
    if (!alarma?.datos || !salidaLatencia.current) return;
    if (!alarma.visibleAlRecibir || document.visibilityState !== 'visible') {
      salidaLatencia.current.textContent = 'Latencia no registrada: la pestaña no estaba visible.';
      return;
    }
    const m = medirLatencia(alarma.datos, alarma.recepcionUnixMs, alarma.recepcionMonoMs, montajeMonoMs);
    const ms = (valor) => valor === null ? 'no disponible' : `${valor.toFixed(1)} ms`;
    if (m.totalEstimadoMs !== null) {
      maximoMs.current = Math.max(maximoMs.current ?? 0, m.totalEstimadoMs);
    }
    const aviso = m.mqttMs === null ? ' No hay una marca MQTT válida; comprobá la sincronización de los relojes.' : '';
    salidaLatencia.current.textContent = `Latencia estimada de ventana completa a banner: ${ms(m.totalEstimadoMs)} · `
      + `Máxima observada en esta página: ${ms(maximoMs.current)}. `
      + `Ventana completa → publicación: ${ms(m.ventanaAPublicacionMs)} · MQTT: ${ms(m.mqttMs)} · `
      + `Recepción → DOM: ${ms(m.webHastaDOMMs)}.${aviso}`;
    console.info('[Latencia de alarma, ms]', { ...m, maximoObservadoMs: maximoMs.current });
  }, [alarma]);

  return (
    <div className="dashboard-container">
      <header className="header">
        <div className="logo">🛡️ Monitoreo de caídas</div>
        <span style={{ fontSize: '0.85rem', fontWeight: 600, color: estadoConexion === 'Conectado' ? '#2f855a' : '#c53030' }}>
          ● {estadoConexion}
        </span>
        <nav className="nav-links">
          <button className="btn-nav" onClick={() => setAlarma((actual) => actual ?? {})}>Simular Caída</button>
        </nav>
      </header>

      <main className="main-content">
        <div className="page-header">
          <h1>Seguimiento de Elena</h1>
          <p>Avisos y estado del dispositivo</p>
        </div>

        {alarma && (
          <div className="alert-banner">
            <h2>⚠️ Caída detectada</h2>
            <p>Alerta enviada a Ana</p>
            <p>Pendiente de atención</p>
            {alarma.datos && <p ref={salidaLatencia} />}
            <div className="alert-actions">
              <button className="btn-danger" onClick={() => setAlarma(null)}>
                Apagar alarma
              </button>
              <span>Apagar solo después de comprobar que Elena está a salvo.</span>
            </div>
          </div>
        )}

        <div className="info-grid">
          <div className="card">
            <h3>Dispositivo</h3>
            <div className="device-status">
              <p><span style={{ color: '#48bb78' }}>●</span> Encendido</p>
            </div>
          </div>

          <div className="card contact-card">
            <h3>Contacto de aviso</h3>
            <div className="card-content">
              <div className="avatar">AM</div>
              <div className="contact-details">
                <p><strong>Ana</strong> · Familiar</p>
                <p className="subtext">Notificaciones activas</p>
              </div>
            </div>
          </div>
        </div>

        <div className="history-section">
          <h3>Últimos avisos</h3>
          <ul className="history-list">
            {ultimosAvisos.map((aviso, index) => (
              <li key={index} className="history-item">
                <span className="time">{aviso.hora}</span>
                <span className="event">{aviso.evento}</span>
                <span className={`badge ${aviso.tipo}`}>{aviso.estado}</span>
              </li>
            ))}
          </ul>
        </div>
      </main>
    </div>
  );
}

export default App;