# Cuidapp · Monitoreo de caídas

Desde `web_app`: `npm install` y `npm run dev`. Para abrirlo en un teléfono de la misma red, usá `npm run dev -- --host` y la dirección de tu computadora. El teléfono también debe poder alcanzar el broker MQTT por WebSocket. Podés cambiar su dirección mediante `VITE_MQTT_URL` en `.env.local` y reiniciar Vite.

- **Conectado** requiere telemetría válida y reciente del ESP32 (`prueba/salida`); si no llegan muestras durante 6 segundos o se corta el broker, pasa a **Desconectado**. Este montaje usa un dispositivo por tópico de telemetría.
- El historial guarda en este navegador las alertas MQTT que recibe el panel abierto. Conserva las pendientes y las últimas 100 atendidas. Alertas consecutivas sin atender y separadas por menos de 6 segundos se agrupan. No hay sincronización entre dispositivos ni recuperación de mensajes enviados mientras el panel estaba cerrado.
- El tiempo de respuesta no se muestra en la interfaz.

Verificación: `node --test`, `npm run lint` y `npm run build`.

## Base del proyecto: React + Vite

This template provides a minimal setup to get React working in Vite with HMR and some ESLint rules.

Currently, two official plugins are available:

- [@vitejs/plugin-react](https://github.com/vitejs/vite-plugin-react/blob/main/packages/plugin-react) uses [Oxc](https://oxc.rs)
- [@vitejs/plugin-react-swc](https://github.com/vitejs/vite-plugin-react/blob/main/packages/plugin-react-swc) uses [SWC](https://swc.rs/)

## React Compiler

The React Compiler is not enabled on this template because of its impact on dev & build performances. To add it, see [this documentation](https://react.dev/learn/react-compiler/installation).

## Expanding the ESLint configuration

If you are developing a production application, we recommend using TypeScript with type-aware lint rules enabled. Check out the [TS template](https://github.com/vitejs/vite/tree/main/packages/create-vite/template-react-ts) for information on how to integrate TypeScript and [`typescript-eslint`](https://typescript-eslint.io) in your project.
