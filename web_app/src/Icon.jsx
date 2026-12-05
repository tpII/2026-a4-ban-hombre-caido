const trazos = {
  marca: <><path d="M12 21c-4.6-2.1-7-5.2-7-9V6l7-3 7 3v6c0 3.8-2.4 6.9-7 9Z"/><path d="M8.6 12h2l1.3-2.6 1.6 5.2 1.1-2.6h1"/></>,
  pulso: <path d="M2 12h4.7l2.5-5.1 3.7 10.3 2.5-5.2H22"/>,
  reloj: <><circle cx="12" cy="12" r="8.5"/><path d="M12 7.5v5l3 1.6"/></>,
  archivo: <><rect x="4" y="5" width="16" height="15" rx="3"/><path d="M8 10h8m-8 5h5m-3-10V3h4v2"/></>,
  flecha: <path d="M4 12h15m-6-6 6 6-6 6"/>,
  bajar: <path d="m6 9 6 6 6-6"/>,
  check: <path d="m5 12 4 4L19 6"/>,
  alarma: <><path d="M10.3 4.6 2.9 17.2a1.9 1.9 0 0 0 1.6 2.9h15a1.9 1.9 0 0 0 1.6-2.9L13.7 4.6a2 2 0 0 0-3.4 0Z"/><path d="M12 9v4.5m0 3h.01"/></>,
  candado: <><rect x="5" y="10" width="14" height="11" rx="3"/><path d="M8 10V7a4 4 0 0 1 8 0v3m-4 4.5v2"/></>,
};

export default function Icon({ nombre, size = 22 }) {
  return <svg aria-hidden="true" width={size} height={size} viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="1.7" strokeLinecap="round" strokeLinejoin="round">{trazos[nombre]}</svg>;
}
