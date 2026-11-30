#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Auditoria visual y recorte supervisado de ensayos del proyecto Hombre Caído.

Primera ejecución:
    python preparar_dataset.py --input dataset

Genera:
    salida_procesamiento/graficos_caida/*.png
    salida_procesamiento/revision_eventos.csv

Luego:
1) Abrir revision_eventos.csv.
2) Para cada ensayo CAIDA, completar/ajustar:
       inicio_evento_s
       fin_evento_s
   usando los gráficos como referencia. El pico sugerido es solo una ayuda.
3) Ejecutar:
    python preparar_dataset.py --input dataset --export-events

Esto exporta un CSV por evento revisado en:
    salida_procesamiento/eventos_caida/

Dependencias:
    pip install pandas numpy matplotlib
"""

from __future__ import annotations

import argparse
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
OPTIONAL_COLUMNS = ["altura_relativa_m", "presion_pa", "presion_hpa"]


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

    for opt_col in OPTIONAL_COLUMNS:
        if opt_col in data.columns:
            data[opt_col] = pd.to_numeric(data[opt_col], errors="coerce")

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


def make_plot(data: pd.DataFrame, filename: str, output_dir: Path,
              peak_s: float, start_s: float, end_s: float):
    t = data["tiempo_relativo_s"]
    has_height = "altura_relativa_m" in data.columns
    nrows = 4 if has_height else 3
    fig, axes = plt.subplots(nrows, 1, figsize=(13, 11 if has_height else 9), sharex=True)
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
    axes[2].legend(loc="upper right", ncol=4)
    axes[2].grid(True, alpha=0.25)

    if has_height:
        axes[3].plot(t, data["altura_relativa_m"], color="tab:purple",
                     label="Altura relativa (m)", linewidth=1.0)
        axes[3].set_ylabel("Altura (m)")
        axes[3].legend(loc="upper right")
        axes[3].grid(True, alpha=0.25)

    axes[-1].set_xlabel("Tiempo relativo (s)")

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
    parser.add_argument("--export-events", action="store_true",
                        help="Exporta eventos según inicio/fin editados en revision_eventos.csv.")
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
                new_review = new_review.drop(columns=["inicio_evento_s", "fin_evento_s",
                                                       "revisado", "observaciones"])
                new_review = new_review.merge(old, on="archivo", how="left")
                new_review["revisado"] = new_review["revisado"].fillna("NO")
                new_review["observaciones"] = new_review["observaciones"].fillna("")
        except Exception as exc:
            print(f"[AVISO] No pude recuperar revisiones anteriores: {exc}")

    new_review.to_csv(review_path, index=False, encoding="utf-8-sig")
    print(f"\nGráficos guardados en: {plots_dir}")
    print(f"Planilla de revisión: {review_path}")

    if args.export_events:
        events_dir = output_dir / "eventos_caida"
        events_dir.mkdir(parents=True, exist_ok=True)
        exported = 0

        for _, row in new_review.iterrows():
            filename = str(row["archivo"])
            if filename not in frames:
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

            event["etiqueta"] = "CAIDA"
            event.to_csv(events_dir / f"{safe_filename(filename)}_evento.csv",
                         index=False, encoding="utf-8-sig")
            exported += 1

        print(f"\nEventos exportados: {exported}/{len(new_review)}")
        print(f"Carpeta de eventos: {events_dir}")
        print("Nota: solo se exportan los intervalos revisados en la planilla.")


if __name__ == "__main__":
    main()