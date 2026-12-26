"""Mantiene el comando anterior usando la distribución de 8 MiB de la Rev C."""
from pathlib import Path
from runpy import run_path

run_path(str(Path(__file__).with_name('preparar_sd_8mb.py')), run_name='__main__')
