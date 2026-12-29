#!/usr/bin/python3
"""CGI event receiver for hosts without PHP-FPM."""
import datetime
import fcntl
import hashlib
import hmac
import json
import os
import sys
from pathlib import Path

CONFIG = Path("/etc/thermostat-event-log/config.json")
EVENTS = {
    "power", "screen_key", "weekly_run", "timer_run", "early_start",
    "outputs", "mode", "setpoint_tenths", "fan_request",
}


def receive():
    if os.environ.get("REQUEST_METHOD") != "POST":
        return "405 Method Not Allowed", "Allow: POST\r\n"
    try:
        config = json.loads(CONFIG.read_text())
        authorization = os.environ.get("HTTP_AUTHORIZATION", "")
        incoming = hashlib.sha256(authorization[7:].encode()).hexdigest()
        if not authorization.startswith("Bearer ") or not hmac.compare_digest(config["token_hash"], incoming):
            return "401 Unauthorized", ""
        if int(os.environ.get("CONTENT_LENGTH", "0")) > 256:
            return "413 Content Too Large", ""
        try:
            event = json.loads(sys.stdin.buffer.read(257))
            if not isinstance(event, dict) or not isinstance(event.get("event"), str) or event["event"] not in EVENTS:
                return "400 Bad Request", ""
            if any(type(event.get(field)) is not int for field in ("ts", "value", "dropped")):
                return "400 Bad Request", ""
            if event["ts"] < 0 or event["dropped"] < 0:
                return "400 Bad Request", ""
        except (ValueError, UnicodeError):
            return "400 Bad Request", ""
        row = {
            "received_utc": datetime.datetime.now(datetime.timezone.utc).isoformat(),
            "device_epoch": event["ts"], "event": event["event"], "value": event["value"],
            "dropped": event["dropped"],
        }
        line = (json.dumps(row, separators=(",", ":")) + "\n").encode()
        with open(config["log_path"], "ab") as log:
            fcntl.flock(log, fcntl.LOCK_EX)
            if os.fstat(log.fileno()).st_size + len(line) > 5 * 1024 * 1024:
                return "503 Service Unavailable", ""
            log.write(line)
        return "204 No Content", ""
    except (OSError, KeyError, ValueError):
        return "503 Service Unavailable", ""


if __name__ == "__main__":
    status, headers = receive()
    sys.stdout.write(f"Status: {status}\r\nCache-Control: no-store\r\n{headers}\r\n")
