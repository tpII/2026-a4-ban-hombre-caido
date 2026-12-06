import { useState } from 'react';
import Icon from './Icon.jsx';
import useMonitor from './useMonitor.js';
import './App.css';

const dia = new Intl.DateTimeFormat('es-AR', { dateStyle: 'long' });
const hora = new Intl.DateTimeFormat('es-AR', { timeStyle: 'short' });
const filtros = [['todos', 'Todos'], ['pendientes', 'Pendientes'], ['atendidos', 'Atendidos']];

function FechaAviso({ fecha }) {
  return <time dateTime={new Date(fecha).toISOString()}>{dia.format(fecha)} · {hora.format(fecha)}</time>;
}

function EstadoAviso({ aviso }) {
  const pendiente = aviso.atendidaEn === null;
  return <span className={`aviso-tag ${pendiente ? 'pendiente' : ''}`}>
    <Icon nombre={pendiente ? 'reloj' : 'check'} size={16} />{pendiente ? 'Pendiente' : 'Atendida'}
  </span>;
}

export default function App() {
  const { avisos, conectado, atender, errorGuardado } = useMonitor();
  const [filtro, setFiltro] = useState('todos');
  const alerta = avisos.find(aviso => aviso.atendidaEn === null);
  const ultima = avisos[0];
  const visibles = avisos.filter(aviso => filtro === 'todos' || (filtro === 'pendientes') === (aviso.atendidaEn === null));

  return (
    <div id="inicio" className="cuidapp">
      <a className="skip" href="#contenido">Ir al contenido</a>
      <header className="topbar glass shell">
        <a className="wordmark" href="#inicio" aria-label="Cuidapp, inicio"><span className="marca"><Icon nombre="marca" size={25} /></span>Cuidapp<span className="punto">.</span></a>
        <nav aria-label="Navegación principal"><a className="navlink" href="#historial"><Icon nombre="archivo" size={17} /> Historial</a></nav>
        <div className={`estado ${conectado ? 'online' : ''}`} role="status" aria-label="Conexión del dispositivo">
          <span className="estado-dot" />{conectado ? 'Conectado' : 'Desconectado'}
        </div>
      </header>
      <main id="contenido" className="shell" tabIndex={-1}>
        <div className="intro">
          <p className="eyebrow"><span /> MONITOREO DE CAÍDAS</p>
          <h1>Seguimiento del usuario<span className="punto">.</span></h1>
          <p>Alertas del dispositivo y registro de lo que pasó.</p>
        </div>
        <div className="panorama">
          <section className={`monitor glass ${alerta ? 'alerta-activa' : ''}`} aria-labelledby="monitor-titulo">
            <div className="monitor-arte" aria-hidden="true">
              <i /><i /><i />
              <div className="orb"><Icon nombre={alerta ? 'alarma' : 'marca'} size={68} /></div>
            </div>
            <div className="monitor-cuerpo">
              <p className="panel-kicker"><Icon nombre="pulso" size={18} /> ESTADO DE LAS ALERTAS</p>
              <div aria-live="assertive" aria-atomic="true">
                <h2 id="monitor-titulo">{alerta ? 'Caída detectada' : 'Sin alertas activas'}</h2>
                <p className="monitor-detalle">{alerta
                  ? 'Comprobá que el usuario esté a salvo antes de marcar la alerta como atendida.'
                  : conectado ? 'Las nuevas alertas del dispositivo aparecerán acá.'
                    : 'No se están recibiendo datos. Revisá que el dispositivo esté encendido y tenga conexión.'}</p>
              </div>
              {alerta && <button type="button" className="accion principal" onClick={() => atender(alerta.id)}><Icon nombre="check" size={19} /> Marcar como atendida</button>}
            </div>
          </section>
          <aside className="ultimo glass" aria-labelledby="ultimo-titulo">
            <div className="ultimo-head"><span className="icon-tile"><Icon nombre="reloj" size={23} /></span><p className="panel-kicker">ACTIVIDAD RECIENTE</p></div>
            <div className="ultimo-detail">
              <h2 id="ultimo-titulo">Última alerta</h2>
              {ultima ? <><FechaAviso fecha={ultima.fecha} /><EstadoAviso aviso={ultima} /></> : <p>Todavía no hay caídas registradas.</p>}
            </div>
            <a className="text-link" href="#historial">Ver historial <Icon nombre="flecha" size={17} /></a>
          </aside>
        </div>
        <section id="historial" className="historial glass" aria-labelledby="historial-titulo">
          <div className="historial-head">
            <div><h2 id="historial-titulo">Historial de alertas</h2><p>Caídas registradas desde este panel.</p></div>
            <div className="filtros" role="group" aria-label="Filtrar historial">
              {filtros.map(([id, label]) => <button key={id} type="button" aria-pressed={filtro === id} onClick={() => setFiltro(id)}>{label}</button>)}
            </div>
          </div>
          {visibles.length ? <ul className="lista">
            {visibles.map(aviso => <li key={aviso.id} className="fila">
              <span className="event-icon"><Icon nombre={aviso.atendidaEn === null ? 'alarma' : 'check'} size={20} /></span>
              <div className="event-info"><strong>Caída detectada</strong><FechaAviso fecha={aviso.fecha} /></div>
              <EstadoAviso aviso={aviso} />
            </li>)}
          </ul> : <div className="vacio">
            <span className="event-icon"><Icon nombre="archivo" size={21} /></span>
            <div><strong>{filtro === 'todos' ? 'Aún no hay alertas registradas' : filtro === 'pendientes' ? 'No hay alertas pendientes' : 'No hay alertas atendidas'}</strong>
              <p>{filtro === 'todos' ? 'Cuando llegue una alerta del dispositivo, quedará registrada acá.' : 'Podés elegir «Todos» para consultar el historial completo.'}</p></div>
          </div>}
          {errorGuardado && <p className="aviso-guardado" role="status">El navegador no pudo guardar el historial. Los cambios de esta sesión podrían perderse al cerrar la página.</p>}
        </section>
      </main>
      <footer className="shell pie"><span><Icon nombre="candado" size={16} /> El historial se guarda en este navegador.</span><span>El panel registra alertas mientras está abierto.</span></footer>
    </div>
  );
}
