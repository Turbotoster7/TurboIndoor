#!/usr/bin/env python3
"""Send a console command to the board over MQTT and print its reply.

Usage:
    python tools/mqtt.py update
    python tools/mqtt.py sysinfo
    python tools/mqtt.py ping 8.8.8.8

The "/" is added here, because Git Bash turns "/update" into a Windows path.
The broker and the login come from main/network/broker.hpp. Needs mosquitto_rr (part of Mosquitto).
"""
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

CONFIG = Path(__file__).parent.parent / "main/network/broker.hpp"
IDF = Path(os.environ.get("IDF_PATH", "C:/Espressif/frameworks/esp-idf-v5.4"))
CA_FILE = IDF / "components/mbedtls/esp_crt_bundle/cacrt_all.pem"   # the same certificates as in the firmware
TIMEOUT_S = 15


def main(args, config=CONFIG):
    if not args:
        sys.exit(__doc__)
    text = config.read_text(encoding="utf-8")
    values = dict(re.findall(r'^constexpr const char\* (\w+)\s*=\s*"(.*?)";', text, re.M))
    scheme, host, port = re.match(r"(mqtts?)://([^:/]+)(?::(\d+))?", values["brokerURL"]).groups()
    port = port or re.search(r"port\s*=\s*(\d+)", text)[1]
    rr = shutil.which("mosquitto_rr") or "C:/Program Files/Mosquitto/mosquitto_rr.exe"

    command = "/" + " ".join(args).lstrip("/")
    call = [rr, "-h", host, "-p", port, "-u", values["brokerUser"], "-P", values["brokerPass"],
            "-t", "turboindoor/cmd", "-e", values["pubtopic"], "-m", command, "-q", "1"]
    if scheme == "mqtts":
        call += ["--cafile", str(CA_FILE)]
    try:        # not mosquitto_rr -W: it does nothing on Windows
        result = subprocess.run(call, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=TIMEOUT_S)
    except subprocess.TimeoutExpired:
        sys.exit(f"No answer to {command} in {TIMEOUT_S} s. Is the board on and connected to the broker?")
    if result.returncode != 0:
        sys.exit(f"MQTT error {result.returncode}: {result.stderr.strip()}")
    print(result.stdout.strip())


if __name__ == "__main__":
    main(sys.argv[1:])
