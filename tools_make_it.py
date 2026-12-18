#!/usr/bin/env python3
"""Wrap a mono 16-bit WAV into a minimal Impulse Tracker module for smconv.

usage: tools_make_it.py INPUT.wav OUTPUT.it

The module has 1 instrument, 1 looping sample and one 64-row pattern whose
length equals the sample length (speed 6 / tempo 120 -> 0.125 s per row), so
the song loops seamlessly. Uncompressed signed 16-bit PCM, instrument mode,
single channel: everything SNESMod/smconv require.
"""
import struct
import sys
import wave


def build(pcm, rate):
    n = len(pcm) // 2
    assert n % 16 == 0, 'sample length must be a multiple of 16 (BRR block size)'
    rows = 64
    secs = n / float(rate)
    # row duration = speed*2.5/tempo ; choose tempo so 64 rows == sample length
    speed = 6
    tempo = round(rows * speed * 2.5 / secs)
    assert 32 <= tempo <= 255, tempo

    ordnum, insnum, smpnum, patnum = 2, 1, 1, 1
    hdr_len = 192 + ordnum + 4 * (insnum + smpnum + patnum)
    ins_off = hdr_len
    smp_off = ins_off + 554
    pat_off = smp_off + 80
    pat_data = bytes([0x81, 0x03, 60, 1, 0]) + bytes(rows - 1)      # C-5 inst 1 on row 0
    pat_blob = struct.pack('<HH4x', len(pat_data), rows) + pat_data
    data_off = pat_off + len(pat_blob)

    h = bytearray()
    h += b'IMPM' + b'THE SILENT SWORD'.ljust(26, b'\0')
    h += struct.pack('<BB', 4, 16)
    h += struct.pack('<HHHH', ordnum, insnum, smpnum, patnum)
    h += struct.pack('<HHHH', 0x0214, 0x0214, 0x0001 | 0x0004 | 0x0008, 0)   # stereo|instruments|linear
    h += struct.pack('<BBBBBB', 128, 80, speed, tempo, 128, 0)              # GV MV IS IT Sep PWD
    h += struct.pack('<HII', 0, 0, 0)                                      # msg len, msg off, reserved
    h += bytes([32] * 8 + [32 | 128] * 56)                                  # channel pan (8 used)
    h += bytes([64] * 64)                                                   # channel volume
    assert len(h) == 192
    h += bytes([0, 255])                                                    # orders
    h += struct.pack('<I', ins_off) + struct.pack('<I', smp_off) + struct.pack('<I', pat_off)

    ins = bytearray()
    ins += b'IMPI' + b'theme'.ljust(12, b'\0') + b'\0'
    ins += struct.pack('<BBBHbBBBBBHBB', 0, 0, 0, 256, 0, 60, 128, 32 | 128, 0, 0, 0x0214, 0, 0)
    ins += b'Theme'.ljust(26, b'\0')
    ins += struct.pack('<BBBBH', 0, 0, 0, 0, 0)
    for note in range(120):
        ins += bytes([note, 1])
    ins += bytes(82 * 3)                                                    # no envelopes
    ins += bytes(4)
    assert len(ins) == 554, len(ins)

    smp = bytearray()
    smp += b'IMPS' + b'theme.wav'.ljust(12, b'\0') + b'\0'
    smp += struct.pack('<BBB', 64, 1 | 2 | 16, 64)                          # GvL, flags(16bit,loop), Vol
    smp += b'Theme'.ljust(26, b'\0')
    smp += struct.pack('<BB', 1, 32)                                        # Cvt signed, DfP
    smp += struct.pack('<IIIIIII', n, 0, n, rate, 0, 0, data_off)
    smp += bytes(4)
    assert len(smp) == 80, len(smp)

    return bytes(h) + bytes(ins) + bytes(smp) + pat_blob + pcm, (tempo, secs)


def main(src, dst):
    with wave.open(src, 'rb') as w:
        assert w.getnchannels() == 1 and w.getsampwidth() == 2
        rate = w.getframerate()
        pcm = w.readframes(w.getnframes())
    blob, (tempo, secs) = build(pcm, rate)
    open(dst, 'wb').write(blob)
    print('%s: %d bytes, %.2fs @ %d Hz, tempo %d' % (dst, len(blob), secs, rate, tempo))


if __name__ == '__main__':
    if len(sys.argv) != 3:
        raise SystemExit('usage: tools_make_it.py INPUT.wav OUTPUT.it')
    main(sys.argv[1], sys.argv[2])
