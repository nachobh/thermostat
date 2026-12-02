"""Inicia y captura la prueba dwin_all_pins_scan por USB (requiere pyserial)."""

import sys
import time

import serial


port = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyUSB0"
with serial.Serial(port, 115200, timeout=0.5, rtscts=False, dsrdtr=False) as uart:
    time.sleep(2)
    uart.write(b"g")
    uart.flush()
    print("TRIGGER_SENT", flush=True)

    started = None
    prompted = False
    deadline = time.monotonic() + 125
    while time.monotonic() < deadline:
        line = uart.readline().decode("ascii", errors="replace").strip()
        if line:
            print(line, flush=True)
            if line.startswith("SCAN_START"):
                started = time.monotonic()
            if line == "SCAN_DONE":
                break
        if started is not None and not prompted and time.monotonic() - started >= 10:
            prompted = True
            print("TOUCH_NOW_FOR_90_SECONDS", flush=True)
