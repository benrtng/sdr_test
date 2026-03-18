#!/usr/bin/env python3
"""
UBX Golden Configuration Extractor for u-blox NEO-M8N

Polls 7 CFG registers via the proprietary UBX binary protocol and prints
the complete raw hex response for each, ready to replay into another module.

Usage:  python3 ubx_dump_config.py [/dev/ttyPS1] [9600]
"""

import sys
import struct
import time
import serial

# ── UBX framing helpers ──────────────────────────────────────────────────────

SYNC = b"\xb5\x62"

def ubx_checksum(data: bytes) -> bytes:
    """Fletcher-8 over class + id + length + payload."""
    ck_a = ck_b = 0
    for b in data:
        ck_a = (ck_a + b) & 0xFF
        ck_b = (ck_b + ck_a) & 0xFF
    return bytes([ck_a, ck_b])


def ubx_frame(cls: int, msg_id: int, payload: bytes = b"") -> bytes:
    """Build a complete UBX frame: sync + class + id + len + payload + ck."""
    length = struct.pack("<H", len(payload))
    body = bytes([cls, msg_id]) + length + payload
    return SYNC + body + ubx_checksum(body)


def read_ubx_response(ser: serial.Serial, expected_cls: int,
                      expected_id: int, timeout: float = 2.0) -> bytes | None:
    """
    Read from the serial port, skip NMEA ASCII noise, and return the first
    complete UBX frame matching (expected_cls, expected_id).

    Returns the full frame (sync through checksum) or None on timeout.
    """
    buf = bytearray()
    deadline = time.monotonic() + timeout

    while time.monotonic() < deadline:
        # Read whatever is available (or wait up to 100 ms)
        waiting = ser.in_waiting
        chunk = ser.read(max(1, waiting))
        if not chunk:
            continue
        buf.extend(chunk)

        # Scan for a UBX sync header
        while True:
            idx = buf.find(SYNC)
            if idx == -1:
                # Keep only the last byte (could be half of a sync)
                buf = buf[-1:] if buf else buf
                break

            # Discard everything before the sync
            if idx > 0:
                buf = buf[idx:]

            # Need at least 6 bytes for header (sync+cls+id+len)
            if len(buf) < 6:
                break

            cls = buf[2]
            mid = buf[3]
            payload_len = struct.unpack_from("<H", buf, 4)[0]
            frame_len = 6 + payload_len + 2  # header + payload + checksum

            if len(buf) < frame_len:
                break  # wait for more data

            frame = bytes(buf[:frame_len])

            # Verify checksum
            body = frame[2:6 + payload_len]  # cls+id+len+payload
            ck = ubx_checksum(body)
            if ck != frame[-2:]:
                # Bad checksum — skip this sync and keep searching
                buf = buf[2:]
                continue

            # Consume this frame from the buffer
            buf = buf[frame_len:]

            if cls == expected_cls and mid == expected_id:
                return frame

            # Otherwise it's a valid UBX frame but not the one we want
            # (e.g. periodic NAV-PVT). Keep scanning.

    return None


# ── Register definitions ─────────────────────────────────────────────────────

# Each entry: (name, class, id, poll_payload)
# CFG-PRT needs 1-byte payload = port ID (0x01 = UART1)
# CFG-TP5 needs 1-byte payload = timepulse index (0x00 = TP1)
# All others use an empty payload to poll.

REGISTERS = [
    ("CFG-PRT   (Port Settings)",        0x06, 0x00, b"\x01"),
    ("CFG-RATE  (Measurement Rate)",      0x06, 0x08, b""),
    ("CFG-ANT   (Antenna / Pin 10)",      0x06, 0x13, b""),
    ("CFG-NAV5  (Navigation Engine)",     0x06, 0x24, b""),
    ("CFG-TP5   (Timepulse / 1PPS)",      0x06, 0x31, b"\x00"),
    ("CFG-ITFM  (Jamming Mitigation)",    0x06, 0x39, b""),
    ("CFG-GNSS  (GNSS Configuration)",    0x06, 0x3E, b""),
]

# ── Main ─────────────────────────────────────────────────────────────────────

def main():
    port = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyPS1"
    baud = int(sys.argv[2]) if len(sys.argv) > 2 else 9600

    print(f"Opening {port} @ {baud} baud …")
    ser = serial.Serial(port, baudrate=baud, timeout=0.1)

    # Flush any buffered NMEA garbage
    time.sleep(0.5)
    ser.reset_input_buffer()

    print("=" * 72)
    print("  u-blox NEO-M8N  —  Golden Configuration Dump")
    print("=" * 72)

    ok = 0
    fail = 0

    for name, cls, mid, poll_payload in REGISTERS:
        # Build and send the poll request
        poll = ubx_frame(cls, mid, poll_payload)
        print(f"\n>>> Polling {name}")
        print(f"    TX: {poll.hex(' ').upper()}")

        ser.reset_input_buffer()
        ser.write(poll)
        ser.flush()

        # Wait for the response
        resp = read_ubx_response(ser, cls, mid, timeout=3.0)

        if resp is None:
            print(f"    ** NO RESPONSE (timeout) **")
            fail += 1
            continue

        payload_len = struct.unpack_from("<H", resp, 4)[0]
        print(f"    RX ({len(resp)} bytes, payload {payload_len}):")
        print(f"    {resp.hex(' ').upper()}")
        ok += 1

    print("\n" + "=" * 72)
    print(f"  Done.  {ok}/{ok + fail} registers read successfully.")
    if fail:
        print(f"  {fail} register(s) timed out — verify wiring and baud rate.")
    print("=" * 72)

    # Print a compact summary block for easy copy-paste
    print("\n── Copy-paste block (inject with UBX write to restore config) ──\n")
    ser.reset_input_buffer()
    for name, cls, mid, poll_payload in REGISTERS:
        poll = ubx_frame(cls, mid, poll_payload)
        ser.write(poll)
        ser.flush()
        resp = read_ubx_response(ser, cls, mid, timeout=3.0)
        if resp:
            print(f"# {name}")
            print(resp.hex().upper())
            print()

    ser.close()
    print("Port closed.")


if __name__ == "__main__":
    main()
