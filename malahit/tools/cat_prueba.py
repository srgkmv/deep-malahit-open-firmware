#!/usr/bin/env python3
"""Raw Kenwood CAT exchange with the radio's USB serial port (step 83 bench)."""
import sys
import time
import serial

port = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyACM0"
cmds = sys.argv[2:] or ["ID;", "PS;", "AI;", "FA;", "MD;", "IF;", "SM0;", "AG0;", "FW;", "TX;"]

with serial.Serial(port, 115200, timeout=0.5) as s:
    s.reset_input_buffer()
    for c in cmds:
        t0 = time.monotonic()
        s.write(c.encode())
        resp = b""
        while True:
            b = s.read(1)
            if not b:
                break
            resp += b
            if b == b";":
                break
        dt = (time.monotonic() - t0) * 1000.0
        shown = resp.decode(errors="replace") if resp else "(no answer)"
        print(f"{c:18s} -> {shown:42s} {dt:6.1f} ms")
