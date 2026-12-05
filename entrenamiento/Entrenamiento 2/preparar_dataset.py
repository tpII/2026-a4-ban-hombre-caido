#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Auditoria visual e recorte supervisionado de ensayos del proyecto Hombre Caído.

Primera ejecución:
    python preparar_dataset.py --input dataset.zip

Genera:
    salida_procesamiento/graficos_caida/*.png
    salida_procesamiento/revision_eventos.csv

También exporta automáticamente los recortes en:
    salida_procesamiento/eventos_caida/

La planilla permite ajustar los intervalos para las próximas ejecuciones.

Dependencias:
    pip install pandas numpy matplotlib
"""

from __future__ import annotations

import argparse
import io
import re
import zipfile
from pathlib import Path

import numpy as np
import pandas as pd
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt


REQUIRED_COLUMNS = {
    "etiqueta", "tiempo_relativo_s",
    "acc_x", "acc_y", "acc_z",
    "gyro_x", "gyro_y", "gyro_z",
}
EDGE_IMPULSE_COLUMNS = ["timestamp", "acc_x", "acc_y", "acc_z",
                        "gyro_x", "gyro_y", "gyro_z", "altura_m"]



def load_csv_files(input_path: Path):
    """Lee CSV desde un ZIP o desde una carpeta."""
    if input_path.is_file() and input_path.suffix.lower() == ".zip":
        with zipfile.ZipFile(input_path, "r") as zf:
            names = [n for n in zf.namelist()
                     if n.lower().endswith(".csv") and not n.startswith("__MACOSX/")]
            for name in sorted(names):
                with zf.open(name) as f:
                    df = pd.read_csv(f)
                yield Path(name).name, df
    elif input_path.is_dir():
        for path in sorted(input_path.rglob("*.csv")):
            df = pd.read_csv(path)
            yield path.name, df
    else:
        raise ValueError("La entrada debe ser un archivo .zip o una carpeta con CSV.")


def safe_filename(name: str) -> str:
    return re.sub(r"[^A-Za-z0-9_.-]+", "_", Path(name).stem)


def prepare_frame(df: pd.DataFrame, filename: str) -> pd.DataFrame:
    missing = REQUIRED_COLUMNS - set(df.columns)
    if missing:
        raise ValueError(f"{filename}: faltan columnas: {', '.join(sorted(missing))}")

    data = df.copy()
    numeric = ["tiempo_relativo_s", "acc_x", "acc_y", "acc_z",
               "gyro_x", "gyro_y", "gyro_z"]
    for col in numeric:
        data[col] = pd.to_numeric(data[col], errors="coerce")
    data = data.dropna(subset=numeric).sort_values("tiempo_relativo_s").reset_index(drop=True)

    data["acc_magnitud"] = np.sqrt(
        data["acc_x"]**2 + data["acc_y"]**2 + data["acc_z"]**2
    )
    data["gyro_magnitud"] = np.sqrt(
        data["gyro_x"]**2 + data["gyro_y"]**2 + data["gyro_z"]**2
    )
    return data


def suggested_peak_time(data: pd.DataFrame) -> float:
    """
    Sugiere un instante para revisar, NO determina automáticamente una caída.
    Busca el mayor valor de magnitud de aceleración.
    """
    idx = int(data["acc_magnitud"].to_numpy().argmax())
    return float(data.loc[idx, "tiempo_relativo_s"])


def format_edge_impulse(event: pd.DataFrame) -> pd.DataFrame:
    altura = next((col for col in ("altura_m", "altura_relativa_m") if col in event), None)
    if altura is None:
        raise ValueError("falta altura_m o altura_relativa_m; no se convierte presión automáticamente")
    if "tiempo_esp_ms" not in event:
        raise ValueError("falta tiempo_esp_ms")
    columns = ["tiempo_esp_ms", *EDGE_IMPULSE_COLUMNS[1:-1], altura]
    result = event.loc[:, columns].apply(pd.to_numeric, errors="coerce")
    result.columns = EDGE_IMPULSE_COLUMNS
    if not np.isfinite(result.to_numpy(dtype=float)).all():
        raise ValueError("el recorte contiene datos vacíos o no numéricos")
    if (result["timestamp"] % 1 != 0).any():
        raise ValueError("tiempo_esp_ms debe contener milisegundos enteros")
    result["timestamp"] = result["timestamp"].astype("int64")
    return result


def make_plot(data: pd.DataFrame, filename: str, output_dir: Path,
              peak_s: float, start_s: float, end_s: float):
    t = data["tiempo_relativo_s"]
    fig, axes = plt.subplots(3, 1, figsize=(13, 9), sharex=True)
    fig.suptitle(f"{filename} | Etiqueta: {data['etiqueta'].iloc[0]}", fontsize=13)

    axes[0].plot(t, data["acc_x"], label="Acc X", linewidth=0.8)
    axes[0].plot(t, data["acc_y"], label="Acc Y", linewidth=0.8)
    axes[0].plot(t, data["acc_z"], label="Acc Z", linewidth=0.8)
    axes[0].set_ylabel("Aceleración")
    axes[0].legend(loc="upper right", ncol=3)
    axes[0].grid(True, alpha=0.25)

    axes[1].plot(t, data["acc_magnitud"], color="black",
                 label="|A| = sqrt(ax² + ay² + az²)", linewidth=0.9)
    axes[1].axvline(peak_s, color="tab:red", linestyle="--",
                    label=f"Pico sugerido: {peak_s:.2f} s")
    axes[1].set_ylabel("Magnitud acc.")
    axes[1].legend(loc="upper right")
    axes[1].grid(True, alpha=0.25)

    axes[2].plot(t, data["gyro_x"], label="Gyro X", linewidth=0.8)
    axes[2].plot(t, data["gyro_y"], label="Gyro Y", linewidth=0.8)
    axes[2].plot(t, data["gyro_z"], label="Gyro Z", linewidth=0.8)
    axes[2].plot(t, data["gyro_magnitud"], color="black",
                 alpha=0.8, label="|G|", linewidth=0.9)
    axes[2].set_ylabel("Giroscopio")
    axes[2].set_xlabel("Tiempo relativo (s)")
    axes[2].legend(loc="upper right", ncol=4)
    axes[2].grid(True, alpha=0.25)

    for ax in axes:
        ax.axvspan(start_s, end_s, color="tab:green", alpha=0.12)
        ax.axvline(peak_s, color="tab:red", linestyle="--", alpha=0.8)

    fig.tight_layout(rect=[0, 0, 1, 0.96])
    output_dir.mkdir(parents=True, exist_ok=True)
    fig.savefig(output_dir / f"{safe_filename(filename)}.png", dpi=140)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description="Auditar y recortar eventos de caída.")
    parser.add_argument("--input", required=True,
                        help="Ruta al dataset.zip o carpeta que contiene los CSV.")
    parser.add_argument("--output", default="salida_procesamiento",
                        help="Carpeta de salida (default: salida_procesamiento).")
    parser.add_argument("--margin-before", type=float, default=1.0,
                        help="Margen inicial sugerido antes del pico (segundos).")
    parser.add_argument("--margin-after", type=float, default=1.0,
                        help="Margen final sugerido después del pico (segundos).")
    parser.add_argument("--include-no-caida", action="store_true",
                        help="También genera gráficos para ensayos NO_CAIDA.")
    # Se sigue aceptando para no romper los comandos anteriores.
    parser.add_argument("--export-events", action="store_true", help=argparse.SUPPRESS)
    args = parser.parse_args()

    input_path = Path(args.input).expanduser().resolve()
    output_dir = Path(args.output).expanduser().resolve()
    plots_dir = output_dir / "graficos_caida"
    review_path = output_dir / "revision_eventos.csv"

    frames = {}
    review_rows = []

    for filename, raw in load_csv_files(input_path):
        try:
            data = prepare_frame(raw, filename)
        except Exception as exc:
            print(f"[OMITIDO] {filename}: {exc}")
            continue

        label = str(data["etiqueta"].iloc[0]).strip().upper()
        if label not in {"CAIDA", "NO_CAIDA"}:
            print(f"[OMITIDO] {filename}: etiqueta no reconocida ({label})")
            continue

        if label == "NO_CAIDA" and not args.include_no_caida:
            continue

        frames[filename] = data

        if label == "CAIDA":
            peak = suggested_peak_time(data)
            t_min = float(data["tiempo_relativo_s"].min())
            t_max = float(data["tiempo_relativo_s"].max())
            suggested_start = max(t_min, peak - args.margin_before)
            suggested_end = min(t_max, peak + args.margin_after)

            review_rows.append({
                "archivo": filename,
                "ensayo": int(data["ensayo"].iloc[0]) if "ensayo" in data else "",
                "pico_sugerido_s": round(peak, 3),
                "inicio_evento_s": round(suggested_start, 3),
                "fin_evento_s": round(suggested_end, 3),
                "duracion_evento_s": round(suggested_end - suggested_start, 3),
                "revisado": "NO",
                "observaciones": ""
            })
            make_plot(data, filename, plots_dir, peak, suggested_start, suggested_end)

    if not review_rows:
        raise SystemExit("No se encontraron ensayos CAIDA válidos.")

    # Mantener las correcciones manuales si ya existe el archivo de revisión.
    new_review = pd.DataFrame(review_rows)
    if review_path.exists():
        try:
            old = pd.read_csv(review_path)
            keep = ["archivo", "inicio_evento_s", "fin_evento_s", "revisado", "observaciones"]
            if set(keep).issubset(old.columns):
                old = old[keep].drop_duplicates("archivo", keep="last")
                new_review = new_review.merge(old, on="archivo", how="left", suffixes=("", "_previo"))
                for col in keep[1:]:
                    new_review[col] = new_review.pop(f"{col}_previo").combine_first(new_review[col])
        except Exception as exc:
            print(f"[AVISO] No pude recuperar revisiones anteriores: {exc}")

    new_review.to_csv(review_path, index=False, encoding="utf-8-sig")
    print(f"\nGráficos guardados en: {plots_dir}")
    print(f"Planilla de revisión: {review_path}")

    events_dir = output_dir / "eventos_caida"
    events_dir.mkdir(parents=True, exist_ok=True)
    exported = 0

    for _, row in new_review.iterrows():
        filename = str(row["archivo"])
        if filename not in frames:
            # En modo exportación se vuelven a cargar todos los archivos más abajo.
            continue
        try:
            start = float(row["inicio_evento_s"])
            end = float(row["fin_evento_s"])
        except (TypeError, ValueError):
            print(f"[PENDIENTE] {filename}: inicio/fin no válidos.")
            continue

        if not np.isfinite(start) or not np.isfinite(end) or end <= start:
            print(f"[PENDIENTE] {filename}: intervalo inválido.")
            continue

        data = frames[filename]
        event = data[(data["tiempo_relativo_s"] >= start) &
                     (data["tiempo_relativo_s"] <= end)].copy()
        if event.empty:
            print(f"[PENDIENTE] {filename}: el intervalo no contiene muestras.")
            continue

        try:
            formatted = format_edge_impulse(event)
        except ValueError as exc:
            print(f"[OMITIDO] {filename}: {exc}.")
            continue
        formatted.to_csv(events_dir / f"{safe_filename(filename)}_evento.csv",
                         index=False, encoding="utf-8")
        exported += 1

    print(f"\nEventos exportados: {exported}/{len(new_review)}")
    print(f"Carpeta de eventos: {events_dir}")


if __name__ == "__main__":
    main()
