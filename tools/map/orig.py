#!/usr/bin/env python3
"""The original's memory as its loader leaves it, read from the tape.

MEM is 64K with RAM bank 0 at 0xC000. BANK[n] is 16K for the banks 0, 1, 3, 4, 6
and 7. at(address, bank) gives the offset in the tape file of a byte, or -1 for a
byte that the tape does not have.
"""
import os
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
with open(os.path.join(ROOT, 'original', 'K_TYME12.TAP'), 'rb') as _f:
    TAPE = _f.read()

START = 0x6800
SCREEN = (541, 6912)
MAIN = (80051, 39296, 0x6680)
PLACES = {3: (7478, 16384), 7: (23887, 6912), 6: (30824, 16384), 4: (47233, 16384), 1: (63642, 16384)}

MEM = bytearray(65536)
MEM[MAIN[2]:] = TAPE[MAIN[0]:MAIN[0] + MAIN[1]]
BANK = {n: bytes(TAPE[o:o + size]).ljust(16384, b'\0') for n, (o, size) in PLACES.items()}
BANK[0] = bytes(MEM[0xC000:])


def view(bank):
    """64K with this bank at 0xC000."""
    return bytes(MEM[:0xC000]) + BANK[bank]


def at(address, bank=0):
    if address >= 0xC000 and bank:
        offset, size = PLACES[bank]
        return offset + address - 0xC000 if address - 0xC000 < size else -1
    return MAIN[0] + address - MAIN[2] if address >= MAIN[2] else -1


def png(path, rows, scale=1):
    """Writes rows of (r, g, b) pixels."""
    raw = b''.join((b'\0' + b''.join(bytes(p) * scale for p in row)) * scale for row in rows)

    def chunk(kind, body):
        return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body))
    head = struct.pack('>IIBBBBB', len(rows[0]) * scale, len(rows) * scale, 8, 2, 0, 0, 0)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', head) + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))
