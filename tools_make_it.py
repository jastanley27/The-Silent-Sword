import struct
import sys
import wave


def write_it_from_wav(wav_path: str, it_path: str) -> None:
    with wave.open(wav_path, "rb") as wf:
        sr = wf.getframerate()
        nch = wf.getnchannels()
        sw = wf.getsampwidth()
        raw = wf.readframes(wf.getnframes())

    if sw == 2:
        samples = list(struct.unpack("<" + "h" * (len(raw) // 2), raw))
    else:
        samples = [((b - 128) << 8) for b in raw]

    if nch == 2:
        samples = [(samples[i] + samples[i + 1]) // 2 for i in range(0, len(samples), 2)]

    # Trim/pad to 16-byte-aligned sample length for BRR loop compatibility
    aligned_len = max(16, (len(samples) // 16) * 16)
    samples = samples[:aligned_len]
    pcm8 = bytes(max(0, min(255, ((s >> 8) + 128))) for s in samples)

    # Minimal IT header (192 bytes) + 1 order + 1 sample + 1 pattern
    title = b"KUROGANE THEME\x00".ljust(26, b"\x00")
    ord_num, ins_num, smp_num, pat_num = 1, 0, 1, 1
    flags = 0x0009      # Instrument/linear slides + sample mode
    special = 0x0000
    header = bytearray(192)
    header[0:4] = b"IMPM"
    header[4:30] = title
    struct.pack_into("<HHHHHH", header, 32, ord_num, ins_num, smp_num, pat_num, 0x0214, 0x0200)
    struct.pack_into("<HHBBBBBB", header, 46, flags, special, 128, 128, 6, 125, 128, 0)
    header[64:128] = bytes([64] * 64)
    header[128:192] = bytes([32] * 64)

    orders = bytes([0, 255])
    smp_offset = 192 + len(orders) + 4  # 4-byte para pointers
    pat_offset = smp_offset + 80

    # Sample header (80 bytes) with loop enabled
    smp = bytearray(80)
    smp[0:4] = b"IMPS"
    smp[4:16] = b"BELL_PAD\x00\x00\x00\x00"
    struct.pack_into("<BBBB", smp, 18, 64, 0x11, 64, 0)  # vol=64, loop=1
    struct.pack_into("<IIII", smp, 20, aligned_len, 0, aligned_len, sr)
    smp[36] = 128
    data_offset = pat_offset + 8 + 16
    struct.pack_into("<I", smp, 72, data_offset)

    # Compact 1-row/16-row note pattern (row 0 plays C-5 on ch 1)
    pat_data = bytes([1, 60, 1, 64, 0])
    pat_hdr = struct.pack("<HHHH", len(pat_data), 16, 0, 0)

    para_ptrs = struct.pack("<I", pat_offset)
    with open(it_path, "wb") as out:
        out.write(header)
        out.write(orders)
        out.write(para_ptrs)
        out.write(smp)
        out.write(pat_hdr)
        out.write(pat_data)
        out.write(pcm8)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("Usage: tools_make_it.py <in.wav> <out.it>")
    write_it_from_wav(sys.argv[1], sys.argv[2])