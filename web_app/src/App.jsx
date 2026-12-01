import React, { useState, useEffect } from 'react';
import mqtt from 'mqtt';
import './App.css';

const BROKER_WS = 'ws://localhost:9001';
const TOPICO = 'ban/dispositivo_01/alerta';
const TOPICO_ACK = 'ban/dispositivo_01/ack';
const DEBUG_LATENCY = false;

function App() {
  const [alertaActiva, setAlertaActiva] = useState(false);
  const [estadoConexion, setEstadoConexion] = useState('Desconectado');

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
      const tRecepcion = performance.now();
      const payload = message.toString();
      if (DEBUG_LATENCY) {
        console.log(`[ESP32 -> MQTT]:`, payload);
      }

      // solo activa la alerta si el ESP32 envía 'Caida'
      if (payload.includes('Caida')) {
        // Devolver ACK inmediato al broker para que el ESP32 calcule T_red
        client.publish(TOPICO_ACK, 'OK');

        setAlertaActiva(true);

        // Medir cuánto tarda React en renderizar la alerta en pantalla
        if (DEBUG_LATENCY) {
          requestAnimationFrame(() => {
            const tRenderMs = performance.now() - tRecepcion;
            console.log(`[LATENCIA REACT] Tiempo de renderizado alerta: ${tRenderMs.toFixed(2)} ms`);
          });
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
        
      </header>

      <main className="main-content">
        <div className="page-header">
          <h1>Seguimiento de Elena</h1>
          <p>Avisos y estado del dispositivo</p>
        </div>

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
      </main>
    </div>
  );
}

export default App;