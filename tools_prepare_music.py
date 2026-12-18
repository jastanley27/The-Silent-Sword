#!/usr/bin/env python3
"""Resample the mono theme to 6 kHz for compact SNES BRR playback."""

import struct
import sys
import wave


OUTPUT_RATE = 6000


def main(source, destination):
    with wave.open(source, "rb") as wav:
        if wav.getnchannels() != 1 or wav.getsampwidth() != 2:
            raise ValueError("Theme must be mono 16-bit PCM")

        sample_rate = wav.getframerate()
        samples = wav.getnframes()
        pcm = wav.readframes(samples)

    values = struct.unpack("<{}h".format(samples), pcm)
    output_count = samples * OUTPUT_RATE // sample_rate
    reduced = []
    for output_index in range(output_count):
        start = output_index * sample_rate
        end = (output_index + 1) * sample_rate
        cursor = start
        total = 0
        while cursor < end:
            source_index = cursor // OUTPUT_RATE
            next_boundary = min(end, (source_index + 1) * OUTPUT_RATE)
            total += values[source_index] * (next_boundary - cursor)
            cursor = next_boundary
        reduced.append(round(total / sample_rate))

    with wave.open(destination, "wb") as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(OUTPUT_RATE)
        wav.writeframes(struct.pack("<{}h".format(len(reduced)), *reduced))


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("usage: tools_prepare_music.py INPUT.wav OUTPUT.wav")
    main(sys.argv[1], sys.argv[2])
