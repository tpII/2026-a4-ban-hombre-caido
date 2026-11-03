import React, { useState, useEffect } from 'react';
import mqtt from 'mqtt';
import './App.css';

const BROKER_WS = 'ws://broker.emqx.io:8083/mqtt';
const TOPICO = 'prueba/salida';

function App() {
  const [alertaActiva, setAlertaActiva] = useState(false);
  const [estadoConexion, setEstadoConexion] = useState('Desconectado');
  const [ultimosAvisos, setUltimosAvisos] = useState([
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
      const payload = message.toString();
      console.log(`[ESP32 -> MQTT]:`, payload);

      if (payload.includes('Caida') || payload.includes('ALERTA')) {
        setAlertaActiva(true);
      }

      const matchZ = payload.match(/Z:\s*([-\d.]+)/);
      if (matchZ && matchZ[1]) {
        const acelZ = parseFloat(matchZ[1]);
        if (Math.abs(acelZ) > 20 || Math.abs(acelZ) < 2) {
          setAlertaActiva(true);
        }
      }
    });

    client.on('error', (err) => {
      console.error('Error MQTT:', err);
      setEstadoConexion('Error');
    });

    return () => {
      client.removeAllListeners();
      if (client.connected) client.end();
    };
  }, []);

  return (
    <div className="dashboard-container">
      <header className="header">
        <div className="logo">🛡️ Monitoreo de caídas</div>
        <span style={{ fontSize: '0.85rem', fontWeight: 600, color: estadoConexion === 'Conectado' ? '#2f855a' : '#c53030' }}>
          ● {estadoConexion}
        </span>
        <nav className="nav-links">
          <button className="btn-nav" onClick={() => setAlertaActiva(true)}>Simular Caída</button>
        </nav>
      </header>

      <main className="main-content">
        <div className="page-header">
          <h1>Seguimiento de Elena</h1>
          <p>Avisos y estado del dispositivo</p>
        </div>

        {/* Banner de alerta en su formato original */}
        {alertaActiva && (
          <div className="alert-banner">
            <h2>⚠️ Caída detectada</h2>
            <p>Alerta enviada a Ana</p>
            <p>Pendiente de atención</p>
            <div className="alert-actions">
              <button className="btn-danger" onClick={() => setAlertaActiva(false)}>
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