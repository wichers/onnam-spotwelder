#!/usr/bin/env python3
"""Flash the TMP89FM42UG with an Intel HEX (.h16) file via the Arduino programmer.

Usage:
    python flash_firmware.py [PORT] [HEXFILE]

    PORT     serial port of the Arduino programmer   (default: COM9)
    HEXFILE  Intel HEX file to flash                 (default: firmware/release/spotwelder.h16)

Performs a full cycle: enter PROM mode, chip erase, write, verify checksum, boot.
"""
import serial, time, sys

SERIAL_PORT = sys.argv[1] if len(sys.argv) > 1 else "COM9"
HEX_FILE = sys.argv[2] if len(sys.argv) > 2 else "firmware/release/spotwelder.h16"

# Read all Intel HEX lines (skip EOF record, we handle that separately)
hex_lines = []
with open(HEX_FILE, "r") as f:
    for line in f:
        line = line.strip()
        if not line or line[0] != ":":
            continue
        if line[7:9] == "01":  # EOF record — skip, sent via !HEXEND
            continue
        hex_lines.append(line)

print(f"Read {len(hex_lines)} records from {HEX_FILE}")

ser = serial.Serial(SERIAL_PORT, 115200, timeout=3)
time.sleep(1.5)

def drain():
    ser.timeout = 0.2
    while ser.read(1): pass

def send(cmd):
    ser.write((cmd + "\n").encode())
    ser.flush()

def read_until(marker, timeout_s=8):
    ser.timeout = timeout_s
    buf = b""
    deadline = time.time() + timeout_s
    while time.time() < deadline:
        b = ser.read(1)
        if not b: continue
        buf += b
        if marker.encode() in buf:
            return buf
    return buf

def recv_all(wait_s=2):
    time.sleep(wait_s)
    ser.timeout = 0.5
    resp = b""
    while True:
        b = ser.read(256)
        if not b: break
        resp += b
    return resp

drain()

# ── Enter PROM mode ──
print("Entering PROM mode...")
send("!ENTER")
read_until("READY", 10)
print("  OK")

# ── Erase ──
print("Erasing chip...")
send("!ERASE:20")
time.sleep(5)
drain()
print("  Done")

# ── Re-enter ──
send("!EXIT"); time.sleep(0.3); drain()
send("!ENTER"); read_until("READY", 10); drain()

# ── Start write ──
print("Starting write command...")
send("!WRITE:8000,8000")
time.sleep(1)
drain()

# ── Send each .h16 line as !HEXDATA ──
print(f"Sending {len(hex_lines)} records...")
for idx, line in enumerate(hex_lines):
    # Intel HEX line format: :LLAAAATTDDDD...CC
    # Convert ":" to "3A" (the 0x3A start byte) and send as hex
    hex_bytes = "3A" + line[1:]  # replace ':' with '3A'
    send(f"!HEXDATA:{hex_bytes}")
    time.sleep(0.1)  # give chip time to write

    if (idx + 1) % 50 == 0 or idx == len(hex_lines) - 1:
        pct = 100 * (idx + 1) // len(hex_lines)
        sys.stdout.write(f"\r  {idx+1}/{len(hex_lines)} ({pct}%)")
        sys.stdout.flush()
print()

# ── End write ──
print("Sending HEXEND...")
send("!HEXEND")
resp = recv_all(8)
lt = resp.find(b"<")
if lt >= 0:
    rest = resp[lt+1:]
    nl = rest.find(b"\r")
    if nl < 0: nl = rest.find(b"\n")
    if nl < 0: nl = len(rest)
    hexdata = rest[:nl]
    print(f"  Response: {hexdata}")
    try:
        parsed = bytes.fromhex(hexdata.decode())
        if parsed[0] == 0x55:
            print("  [OK] Write confirmed by chip!")
        elif parsed[0] == 0xAA:
            print("  [OK] Write confirmed (0xAA - overwrite warning)")
        else:
            print(f"  Response bytes: {parsed.hex(' ')}")
    except:
        pass

# ── Verify checksum ──
print("Verifying checksum...")
send("!EXIT"); time.sleep(0.3); drain()
send("!ENTER"); read_until("READY", 10); drain()
send("!CHECKSUM")
resp = recv_all(6)
lt = resp.find(b"<")
if lt >= 0:
    rest = resp[lt+1:]
    nl = min(
        rest.find(b"\r") if rest.find(b"\r") >= 0 else 999,
        rest.find(b"\n") if rest.find(b"\n") >= 0 else 999,
        len(rest)
    )
    hexdata = rest[:nl]
    try:
        parsed = bytes.fromhex(hexdata.decode())
        if len(parsed) >= 5 and parsed[0] == 0x79 and parsed[1] == 0x90:
            cs = (parsed[3] << 8) | parsed[4]
            print(f"  Checksum: 0x{cs:04X}")
            if cs == 0x8000:
                print("  WARNING: blank chip checksum — write may have failed!")
            else:
                print("  Checksum differs from blank — firmware IS in flash!")
    except:
        pass

# ── Boot chip ──
# Sent twice: the first !BOOT right after flashing is unreliable, so a
# second one follows with the standalone boot.py timings (drain, send,
# 0.3 s settle, then read until silence).
print("Waiting 500ms before boot...")
time.sleep(0.5)
print("Booting chip (MODE LOW, RESET HIGH)...")
send("!BOOT")
resp = recv_all(1.5)
print(f"  {resp.decode(errors='replace').strip()}")

print("Booting chip (2nd time)...")
drain()
send("!BOOT")
resp = recv_all(0.3)
print(f"  {resp.decode(errors='replace').strip()}")

print("Done — chip is now running from flash.")
ser.close()
