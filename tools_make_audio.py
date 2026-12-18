#!/usr/bin/env python3
"""Synthesize THE SILENT SWORD's audio (original composition, needs numpy).

Writes forgotten_pass_theme.wav (8 s seamless loop, A minor: Am - F - Dm - E),
sfx_sword.wav and sfx_hit.wav as 8 kHz mono 16-bit (theme is 16 kHz). The Makefile then
resamples the theme to 6 kHz and encodes everything to BRR with snesbrr.
"""
import wave
import numpy as np

SR = 16000
BPM = 120.0
BEAT = 60.0 / BPM
BARS = 4
N = int(SR * BEAT * 4 * BARS)          # 8.0 s -> exactly 128000 samples
TAIL = SR * 3
rng = np.random.default_rng(179)


def hz(m):
    return 440.0 * 2 ** ((m - 69) / 12.0)


def env(n, a, r, curve=1.0):
    e = np.ones(n)
    na, nr = max(1, int(a * SR)), max(1, int(r * SR))
    e[:na] = np.linspace(0, 1, na) ** curve
    e[-nr:] *= np.linspace(1, 0, nr)
    return e


def add(buf, start_s, sig, gain=1.0):
    i = int(start_s * SR)
    buf[i:i + len(sig)] += sig * gain


def lowpass(x, fc):
    """One-pole lowpass applied twice (cheap 12 dB/oct)."""
    a = np.exp(-2 * np.pi * fc / SR)
    for _ in range(2):
        y = np.empty_like(x)
        s = 0.0
        for k in range(len(x)):
            s = (1 - a) * x[k] + a * s
            y[k] = s
        x = y
    return x


def saw_stack(f, n, detunes=(-0.006, 0.0, 0.007)):
    t = np.arange(n) / SR
    out = np.zeros(n)
    for d in detunes:
        ph = (t * f * (1 + d)) % 1.0
        out += 2 * ph - 1
    return out / len(detunes)


def strings(buf, start, dur, midi, gain):
    n = int((dur + 0.6) * SR)
    sig = saw_stack(hz(midi), n)
    t = np.arange(n) / SR
    sig *= 1 + 0.02 * np.sin(2 * np.pi * 5.2 * t)
    sig = lowpass(sig, 1500) * env(n, 0.45, 0.6, 1.5)
    add(buf, start, sig, gain)


def solo(buf, start, dur, midi, gain):
    n = int((dur + 0.25) * SR)
    t = np.arange(n) / SR
    vib = np.sin(2 * np.pi * 5.6 * t) * np.minimum(1, t / 0.35) * 0.006
    ph = 2 * np.pi * np.cumsum(hz(midi) * (1 + vib)) / SR
    sig = np.sin(ph) + 0.45 * np.sin(2 * ph) + 0.28 * np.sin(3 * ph) + 0.12 * np.sin(4 * ph)
    add(buf, start, sig * env(n, 0.06, 0.25) , gain)


def pluck(buf, start, midi, gain):
    n = int(1.1 * SR)
    t = np.arange(n) / SR
    f = hz(midi)
    sig = (np.sin(2 * np.pi * f * t) + 0.35 * np.sin(4 * np.pi * f * t)) * np.exp(-t * 4.5)
    add(buf, start, sig * env(n, 0.003, 0.05), gain)


def timpani(buf, start, gain):
    n = int(1.2 * SR)
    t = np.arange(n) / SR
    f = 46 + 40 * np.exp(-t * 14)
    ph = 2 * np.pi * np.cumsum(f) / SR
    sig = np.sin(ph) * np.exp(-t * 3.2) + 0.25 * rng.standard_normal(n) * np.exp(-t * 40)
    add(buf, start, lowpass(sig, 900), gain)


def reverb(x):
    """Circular (loop-safe) reverb via FFT convolution with a decaying noise IR."""
    n = len(x)
    ir = np.zeros(n)
    m = int(1.6 * SR)
    t = np.arange(m) / SR
    ir[:m] = rng.standard_normal(m) * np.exp(-t * 3.0)
    ir[0] = 0
    wet = np.fft.irfft(np.fft.rfft(x) * np.fft.rfft(ir * 0.06), n)
    return x + wet


def theme():
    buf = np.zeros(N + TAIL)
    bar = BEAT * 4
    # chords (MIDI): Am, F, Dm, E(maj)
    bass = [33, 29, 38, 28]
    chords = [(57, 60, 64, 69), (53, 57, 60, 65), (50, 57, 62, 65), (52, 56, 59, 64)]
    for b in range(BARS):
        t0 = b * bar
        timpani(buf, t0, 0.9)
        if b == 3:
            timpani(buf, t0 + BEAT * 2, 0.5)
            timpani(buf, t0 + BEAT * 3, 0.55)
        strings(buf, t0, bar, bass[b], 0.9)
        strings(buf, t0, bar, bass[b] + 12, 0.45)
        for m in chords[b]:
            strings(buf, t0, bar, m + 12, 0.22)
        for k, m in enumerate((chords[b][0], chords[b][1], chords[b][2], chords[b][3],
                               chords[b][2], chords[b][1], chords[b][2], chords[b][3])):
            pluck(buf, t0 + k * BEAT / 2 * 1.0 + BEAT / 2, m + 12, 0.16)
    mel = [  # (bar, beat, beats, midi)
        (0, 0, 2.0, 76), (0, 2, 1.0, 74), (0, 3, 1.0, 72),
        (1, 0, 2.0, 72), (1, 2, 1.0, 69), (1, 3, 1.0, 72),
        (2, 0, 1.5, 74), (2, 1.5, 0.5, 76), (2, 2, 1.0, 77), (2, 3, 1.0, 76),
        (3, 0, 1.0, 68), (3, 1, 1.0, 71), (3, 2, 1.0, 68), (3, 3, 1.0, 71),
    ]
    for b, beat, ln, m in mel:
        solo(buf, b * bar + beat * BEAT, ln * BEAT * 0.97, m, 0.55)
    # fold the tail onto the start so the loop is seamless
    loop = buf[:N].copy()
    loop[:TAIL] += buf[N:N + TAIL]
    loop = reverb(loop)
    loop /= np.max(np.abs(loop))
    loop = np.tanh(loop * 1.3) / np.tanh(1.3)   # gentle glue compression
    loop = lowpass(loop, 2600)         # keep it band-limited for the 6 kHz BRR
    loop /= np.max(np.abs(loop))
    return loop * 0.8


def sfx_sword():
    n = int(0.18 * SR)
    t = np.arange(n) / SR
    noise = rng.standard_normal(n)
    sweep = np.sin(2 * np.pi * np.cumsum(900 + 2200 * (t / t[-1])) / SR)
    sig = (0.6 * noise + 0.5 * sweep) * np.sin(np.pi * t / t[-1]) ** 1.3
    sig = lowpass(sig, 3800)
    return sig / np.max(np.abs(sig)) * 0.8


def sfx_hit():
    n = int(0.15 * SR)
    t = np.arange(n) / SR
    thump = np.sin(2 * np.pi * np.cumsum(170 * np.exp(-t * 18) + 55) / SR) * np.exp(-t * 20)
    crack = rng.standard_normal(n) * np.exp(-t * 55)
    sig = lowpass(thump + 0.5 * crack, 4200)
    return sig / np.max(np.abs(sig)) * 0.9


def to_8k(x):
    """SFX are played at PITCH 4 = 8 kHz, so store them at 8 kHz."""
    return lowpass(x, 3400)[::2]


def save(name, x, sr=SR):
    pcm = np.clip(x * 32767, -32768, 32767).astype('<i2')
    with wave.open(name, 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(sr)
        w.writeframes(pcm.tobytes())
    print(name, len(x) / sr, 's @', sr, 'Hz')


if __name__ == '__main__':
    save('forgotten_pass_theme.wav', theme())
    save('sfx_sword.wav', to_8k(sfx_sword()), SR // 2)
    save('sfx_hit.wav', to_8k(sfx_hit()), SR // 2)
