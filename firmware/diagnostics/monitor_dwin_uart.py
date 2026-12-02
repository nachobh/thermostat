"""Muestra los bytes UART recibidos por un adaptador USB de pantalla DWIN.

Uso: python monitor_dwin_uart.py /dev/ttyUSB0 [segundos]
Requiere pyserial. No envia comandos a la pantalla.
"""

import sys
import time

import serial


port = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyUSB0"
seconds = int(sys.argv[2]) if len(sys.argv) > 2 else 45
deadline = time.monotonic() + seconds
total = 0

with serial.Serial(port, 115200, timeout=0.25, rtscts=False, dsrdtr=False) as uart:
    print(f"Listening on {port} at 115200 8N1 for {seconds}s", flush=True)
    while time.monotonic() < deadline:
        data = uart.read(64)
        if data:
            total += len(data)
            print(f"+{time.monotonic():.3f} {data.hex(' ')}", flush=True)
    print(f"TOTAL {total} bytes", flush=True)
