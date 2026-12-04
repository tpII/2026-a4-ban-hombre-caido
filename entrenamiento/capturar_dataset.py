#!/usr/bin/env python3
"""Captura ensayos del MPU6050 desde el puerto serie USB del ESP32.

Protocolo esperado por USB (una muestra por linea):
    DATA_ALTURA,tiempo_ms,acc_x,acc_y,acc_z,gyro_x,gyro_y,gyro_z,altura_m

Las tramas DATA de firmwares anteriores no se interpretan como altura.

La ventana de captura se mide usando el timestamp del ESP32, no el tiempo
que tarda Python en recibir/procesar cada linea.

Instalacion:
    py -m pip install -r requirements_captura.txt

Uso:
    py capturar_dataset.py
    py capturar_dataset.py --port COM5
    py capturar_dataset.py --port COM5 --duration 10 --output dataset
"""

from __future__ import annotations

import argparse
import csv
import math
import sys
import time
from datetime import datetime
from pathlib import Path
from typing import Optional

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    print("Falta la dependencia pyserial. Instalá con:")
    print("  py -m pip install -r requirements_captura.txt")
    sys.exit(1)

DEFAULT_BAUD = 115200
DEFAULT_DURATION = 10.0
EXPECTED_HZ = 50
SERIAL_PREFIX = "DATA_ALTURA,"
MAX_SILENCE_SECONDS = 3.0

CSV_FIELDS = [
    "ensayo",
    "etiqueta",
    "muestra",
    "tiempo_esp_ms",
    "tiempo_relativo_s",
    "tiempo_recepcion_host_s",
    "acc_x",
    "acc_y",
    "acc_z",
    "gyro_x",
    "gyro_y",
    "gyro_z",
    "altura_m",
]


def parse_serial_line(raw_line: bytes) -> Optional[dict]:
    """Devuelve una muestra válida; ignora mensajes de depuración del ESP32."""
    try:
        line = raw_line.decode("utf-8", errors="ignore").strip()
        if not line.startswith(SERIAL_PREFIX):
            return None

        parts = line[len(SERIAL_PREFIX):].split(",")
        if len(parts) != 8:
            return None

        esp_ms = int(parts[0])
        values = [float(value) for value in parts[1:]]
        if not all(math.isfinite(value) for value in values):
            return None

        return {
            "tiempo_esp_ms": esp_ms,
            "acc_x": values[0],
            "acc_y": values[1],
            "acc_z": values[2],
            "gyro_x": values[3],
            "gyro_y": values[4],
            "gyro_z": values[5],
            "altura_m": values[6],
        }
    except (ValueError, OverflowError):
        return None


def choose_serial_port(requested_port: Optional[str]) -> str:
    if requested_port:
        return requested_port

    available = list(list_ports.comports())
    print("Puertos serie detectados:")
    if available:
        for index, port in enumerate(available, start=1):
            description = port.description or "Dispositivo serie"
            print(f"  {index}. {port.device}  ({description})")
    else:
        print("  No se detectaron puertos automáticamente.")

    while True:
        value = input("Puerto del ESP32 (por ejemplo COM5): ").strip()
        if value:
            return value
        print("Ingresá el puerto serie que aparece en el Administrador de dispositivos.")


def ask_label() -> str:
    while True:
        value = input("Etiqueta del ensayo [CAIDA/NO_CAIDA]: ").strip().upper()
        value = value.replace("Í", "I")
        if value in {"CAIDA", "NO_CAIDA"}:
            return value
        print("Ingresá CAIDA o NO_CAIDA.")


def ask_trial_number() -> int:
    while True:
        value = input("Número de ensayo (por ejemplo 1 a 30): ").strip()
        if value.isdigit() and int(value) > 0:
            return int(value)
        print("Ingresá un número entero positivo.")


def countdown() -> None:
    print("La captura comienza en 3...")
    for number in (2, 1):
        time.sleep(1)
        print(f"{number}...")
    time.sleep(1)


def capture_trial(port: serial.Serial, duration: float) -> list[dict]:
    """Captura duration segundos según millis() del ESP32.

    La primera línea DATA_ALTURA válida define t=0. Los timestamps de millis() son
    unsigned de 32 bits, por eso se contempla su eventual desbordamiento.
    """
    duration_ms = int(round(duration * 1000))
    samples: list[dict] = []
    first_esp_ms: Optional[int] = None
    first_host_time: Optional[float] = None
    last_valid_host_time = time.monotonic()

    print("Esperando la primera muestra DATA_ALTURA del ESP32 por USB...")
    print(f"Captura: {duration:g} s | Objetivo: {EXPECTED_HZ} Hz")
    print("Realizá el ensayo cuando comience la captura.\n")

    while True:
        raw_line = port.readline()
        now = time.monotonic()

        data = parse_serial_line(raw_line) if raw_line else None
        if data is None:
            if now - last_valid_host_time > MAX_SILENCE_SECONDS:
                raise TimeoutError(
                    "No llegan muestras DATA_ALTURA durante 3 segundos. "
                    "Revisá el puerto serie y que el firmware actualizado emita DATA_ALTURA."
                )
            continue

        last_valid_host_time = now
        esp_ms = data["tiempo_esp_ms"]

        if first_esp_ms is None:
            first_esp_ms = esp_ms
            first_host_time = now
            print("¡Captura iniciada!")

        # Diferencia unsigned de 32 bits: contempla millis() al desbordarse.
        elapsed_ms = (esp_ms - first_esp_ms) & 0xFFFFFFFF

        # Un salto enorme suele indicar que el ESP32 se reinició durante el ensayo.
        if elapsed_ms > 0x7FFFFFFF:
            raise RuntimeError("El timestamp del ESP32 retrocedió; ¿se reinició durante la captura?")

        # Se guardan muestras desde t=0 hasta antes de completar la ventana.
        if elapsed_ms < duration_ms:
            row = dict(data)
            row["muestra"] = len(samples)
            row["tiempo_relativo_s"] = round(elapsed_ms / 1000.0, 4)
            row["tiempo_recepcion_host_s"] = round(now - first_host_time, 4)
            samples.append(row)
        else:
            break

    return samples


def save_csv(rows: list[dict], label: str, trial: int, output_dir: Path) -> Path:
    output_dir.mkdir(parents=True, exist_ok=True)
    timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
    filename = f"ensayo_{trial:03d}_{label}_{timestamp}.csv"
    path = output_dir / filename

    with path.open("w", newline="", encoding="utf-8-sig") as file:
        writer = csv.DictWriter(file, fieldnames=CSV_FIELDS)
        writer.writeheader()
        for row in rows:
            writer.writerow({"ensayo": trial, "etiqueta": label, **row})
    return path


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Captura seis variables del MPU6050 y la altura relativa estimada con el BMP180 por USB."
    )
    parser.add_argument("--port", help="Puerto serie del ESP32, por ejemplo COM5")
    parser.add_argument("--baud", type=int, default=DEFAULT_BAUD,
                        help=f"Velocidad serie (default: {DEFAULT_BAUD})")
    parser.add_argument("--duration", type=float, default=DEFAULT_DURATION,
                        help=f"Duración de cada captura en segundos (default: {DEFAULT_DURATION:g})")
    parser.add_argument("--output", type=Path, default=Path("dataset"),
                        help="Carpeta donde guardar los CSV")
    args = parser.parse_args()

    if args.duration <= 0:
        parser.error("--duration debe ser mayor que cero")
    if args.baud <= 0:
        parser.error("--baud debe ser mayor que cero")

    print("=" * 62)
    print(" CAPTURA DE DATASET - MPU6050 POR USB")
    print("=" * 62)
    print(f"Baudrate: {args.baud}")
    print(f"Ventana:  {args.duration:g} s ({args.duration * EXPECTED_HZ:.0f} muestras esperadas)")
    print("Protocolo: DATA_ALTURA,millis,acc_x,acc_y,acc_z,gyro_x,gyro_y,gyro_z,altura_m")
    print()

    label = ask_label()
    trial = ask_trial_number()
    port_name = choose_serial_port(args.port)

    print(f"\nAbriendo {port_name} a {args.baud} baudios...")
    print("Cerrá el Monitor Serie de PlatformIO/Arduino antes de continuar.")

    try:
        with serial.Serial(port_name, args.baud, timeout=1) as ser:
            # Abrir el puerto puede reiniciar algunas placas ESP32.
            time.sleep(2.0)
            ser.reset_input_buffer()

            print("\nPrepará el ensayo y ubicá el dispositivo en la posición inicial.")
            input("Presioná ENTER cuando estés listo...")
            countdown()

            # Descarta el flujo acumulado durante la cuenta regresiva.
            ser.reset_input_buffer()
            rows = capture_trial(ser, args.duration)
            path = save_csv(rows, label, trial, args.output)

    except KeyboardInterrupt:
        print("\nCaptura interrumpida por el usuario. No se guardó un ensayo incompleto.")
        return 1
    except (OSError, serial.SerialException, TimeoutError, RuntimeError) as error:
        print(f"\nNo se pudo completar la captura: {error}")
        return 1

    expected = round(args.duration * EXPECTED_HZ)
    received = len(rows)
    print("\n" + "=" * 62)
    print("CAPTURA FINALIZADA")
    print(f"Archivo: {path.resolve()}")
    print(f"Etiqueta: {label} | Ensayo: {trial}")
    print(f"Muestras recibidas: {received} | Esperadas aproximadamente: {expected}")
    print(f"Diferencia: {received - expected:+d}")

    if received < expected * 0.9:
        print("ADVERTENCIA: faltan muchas muestras respecto de las 50 Hz esperadas.")
        print("Revisá la temporización del firmware y que la salida DATA_ALTURA sea continua.")
    elif received > expected * 1.1:
        print("ADVERTENCIA: llegaron más muestras de las esperadas; revisá el firmware.")
    else:
        print("Cantidad de muestras dentro de un margen del 10%.")

    if len(rows) >= 2:
        intervals = [
            rows[i]["tiempo_esp_ms"] - rows[i - 1]["tiempo_esp_ms"]
            if rows[i]["tiempo_esp_ms"] >= rows[i - 1]["tiempo_esp_ms"]
            else (rows[i]["tiempo_esp_ms"] - rows[i - 1]["tiempo_esp_ms"]) & 0xFFFFFFFF
            for i in range(1, len(rows))
        ]
        average_interval = sum(intervals) / len(intervals)
        print(f"Intervalo medio según ESP32: {average_interval:.2f} ms (objetivo: 20 ms)")

    print("Nota: tiempo_recepcion_host_s sirve para diagnóstico; la referencia temporal")
    print("principal del dataset es tiempo_esp_ms / tiempo_relativo_s.")
    print("=" * 62)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
