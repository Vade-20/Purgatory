"""
Synthesises every sound in PURGATORY (no samples, no licences): writes 16-bit WAVs to <project>/Audio.
Then run setup_assets.py to import them into /Game/Purgatory/Audio.

    python Scripts/make_audio.py
"""
import os
import wave

import numpy as np

SR = 44100
OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Audio")
rng = np.random.default_rng(7)


def t_axis(seconds):
    return np.arange(int(SR * seconds)) / SR


def fft_filter(x, lo, hi, soft=1.0):
    """Band-pass by shaping the spectrum. Circular, so a loop stays seamless."""
    spec = np.fft.rfft(x)
    f = np.fft.rfftfreq(len(x), 1 / SR)
    gain = 1 / (1 + (lo / np.maximum(f, 1e-3)) ** (4 * soft)) / (1 + (f / hi) ** (4 * soft))
    return np.fft.irfft(spec * gain, len(x))


def reverb(x, seconds=2.5, mix=0.35, damp=3.0):
    """Convolution with decaying noise: a cheap, smooth hall. Works on mono or stereo."""
    n = int(SR * seconds)
    stereo = x.ndim == 2
    chans = x if stereo else x[None, :]
    out = []
    for c in range(chans.shape[0]):
        ir = rng.standard_normal(n) * np.exp(-np.linspace(0, damp * 2.3, n))
        ir = fft_filter(ir, 120, 6000)
        ir /= np.sqrt(np.sum(ir ** 2))
        m = len(chans[c]) + n
        wet = np.fft.irfft(np.fft.rfft(chans[c], m) * np.fft.rfft(ir, m), m)
        dry = np.concatenate([chans[c], np.zeros(n)])
        out.append((1 - mix) * dry + mix * wet)
    out = np.array(out)
    return out if stereo else out[0]


def env_adsr(n, a, d, s, r):
    a, d, r = int(a * SR), int(d * SR), int(r * SR)
    sus = max(0, n - a - d - r)
    e = np.concatenate([np.linspace(0, 1, a), np.linspace(1, s, d), np.full(sus, s), np.linspace(s, 0, r)])
    return np.pad(e, (0, max(0, n - len(e))))[:n]


def voice(freq, t, harmonics=(1, 0.5, 0.25, 0.12), vibrato=0.0, phase=0.0):
    """A soft, slightly breathy tone: decaying harmonics plus optional vibrato."""
    ph = 2 * np.pi * freq * t + vibrato * np.sin(2 * np.pi * 5.2 * t + phase)
    return sum(a * np.sin(k * ph + phase * k) for k, a in enumerate(harmonics, 1))


def write(name, x, peak_db=-3.0):
    x = np.asarray(x, dtype=np.float64)
    if x.ndim == 1:
        x = x[None, :]
    x = x / (np.max(np.abs(x)) + 1e-9) * (10 ** (peak_db / 20))
    pcm = (np.clip(x.T, -1, 1) * 32767).astype("<i2")
    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, name + ".wav")
    with wave.open(path, "wb") as w:
        w.setnchannels(x.shape[0])
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(pcm.tobytes())
    print(f"{name:12s} {x.shape[1] / SR:5.2f}s  {x.shape[0]}ch")


# -------------------------------------------------------------------------------------------------
# Ambience: a dark minor drone, wind and two distant bells. 32 s, loops seamlessly:
# every frequency and LFO completes a whole number of cycles in the loop, the wind is filtered
# circularly, and the bell tails wrap around the end.
L = 32.0
t = t_axis(L)
N = len(t)


def q(f):  # snap a frequency to a whole number of cycles per loop
    return round(f * L) / L


amb = np.zeros((2, N))
for f, a in [(55.0, 1.0), (82.41, 0.55), (110.0, 0.5), (130.81, 0.35), (164.81, 0.22), (220.0, 0.12)]:
    for c, det in enumerate((0.0, 1.0 / L)):  # L/R a hair apart for slow beating and width
        fq = q(f) + det
        lfo = 0.65 + 0.35 * np.sin(2 * np.pi * t * rng.integers(1, 4) / L + rng.uniform(0, 6.28))
        amb[c] += a * lfo * voice(fq, t, (1, 0.35, 0.15, 0.06))
amb *= 0.5

for c in range(2):
    wind = fft_filter(rng.standard_normal(N), 180, 900, soft=0.6)
    wind /= np.max(np.abs(wind))
    gust = 0.45 + 0.55 * (0.5 + 0.5 * np.sin(2 * np.pi * t * 3 / L + c * 1.7)) ** 2
    amb[c] += 0.35 * wind * gust

for start, f in [(6.0, 164.81), (22.0, 146.83)]:
    bt = t_axis(9.0)
    bell = sum(a * np.sin(2 * np.pi * f * r * bt) * np.exp(-bt * dk) for r, a, dk in [(1, 1, 0.6), (2.76, 0.4, 1.2), (5.4, 0.2, 2.0), (0.5, 0.3, 0.4)])
    bell = reverb(bell * 0.25, 4.0, 0.6)
    idx = (int(start * SR) + np.arange(len(bell))) % N
    for c, g in enumerate((0.8, 1.0)):
        np.add.at(amb[c], idx, bell * g)
write("A_Ambience", amb, -6.0)

# -------------------------------------------------------------------------------------------------
# Heaven: a choir swell on a major chord with bright chimes above.
t = t_axis(4.0)
choir = np.zeros((2, len(t)))
for i, f in enumerate([261.63, 329.63, 392.0, 523.25, 659.25, 783.99]):
    for c in range(2):
        choir[c] += voice(f * (1 + 0.002 * (c - 0.5)), t, (1, 0.4, 0.2, 0.1, 0.05), vibrato=0.25, phase=i + c)
choir *= env_adsr(len(t), 0.7, 0.8, 0.7, 2.0)
for k, f in enumerate([1046.5, 1318.5, 1568.0, 2093.0]):
    s = int((0.25 + 0.18 * k) * SR)
    bt = t[: len(t) - s]
    chime = np.sin(2 * np.pi * f * bt) * np.exp(-bt * 2.5) + 0.3 * np.sin(2 * np.pi * f * 2.01 * bt) * np.exp(-bt * 4)
    choir[k % 2, s:] += 0.9 * chime
    choir[(k + 1) % 2, s:] += 0.5 * chime
write("A_Heaven", reverb(choir, 3.0, 0.45))

# -------------------------------------------------------------------------------------------------
# Hell: a deep falling boom, a grinding dissonant cluster and a rumble of fire.
t = t_axis(4.5)
n = len(t)
freq = 30 + 40 * np.exp(-t * 2.2)
boom = np.sin(2 * np.pi * np.cumsum(freq) / SR) * np.exp(-t * 1.1)
cluster = sum(np.sin(2 * np.pi * f * t + p) for f, p in [(55, 0), (58.27, 1), (61.74, 2), (82.41, 3), (87.31, 4)])
cluster = np.tanh(1.8 * cluster) * env_adsr(n, 0.05, 0.6, 0.5, 2.5) * 0.45
hell = np.zeros((2, n))
for c in range(2):
    rumble = fft_filter(rng.standard_normal(n), 30, 260)
    rumble = np.tanh(3 * rumble / np.max(np.abs(rumble))) * env_adsr(n, 0.02, 1.0, 0.4, 2.8) * 0.5
    crackle = fft_filter(rng.standard_normal(n) * (rng.random(n) > 0.997), 900, 5000) * 6 * np.exp(-t * 0.8)
    hell[c] = 1.1 * boom + cluster + rumble + crackle
write("A_Hell", reverb(hell, 2.5, 0.3))

# -------------------------------------------------------------------------------------------------
# Gate: a heavy stone door grinding open, ending in a low thud.
t = t_axis(2.8)
n = len(t)
grind = fft_filter(rng.standard_normal(n), 70, 420)
grind /= np.max(np.abs(grind))
judder = 0.6 + 0.4 * np.abs(np.sin(2 * np.pi * 7.3 * t + 2 * np.sin(2 * np.pi * 1.1 * t)))
grind *= judder * env_adsr(n, 0.25, 0.3, 0.8, 0.9)
groan = np.sin(2 * np.pi * (48 + 6 * t) * t) * env_adsr(n, 0.4, 0.5, 0.6, 1.0) * 0.5
thud_t = t[: int(0.9 * SR)]
thud = np.sin(2 * np.pi * 52 * thud_t) * np.exp(-thud_t * 7)
gate = grind + groan
gate[int(1.9 * SR):int(1.9 * SR) + len(thud_t)] += 1.4 * thud[: n - int(1.9 * SR)]
write("A_Gate", reverb(np.array([gate, np.roll(gate, 300)]), 2.2, 0.35))

# -------------------------------------------------------------------------------------------------
# Soul: an airy, glassy swell when a soul arrives before you.
t = t_axis(3.0)
n = len(t)
air = fft_filter(rng.standard_normal(n), 1500, 6000) * env_adsr(n, 1.0, 0.5, 0.5, 1.4)
air /= np.max(np.abs(air))
tone = sum(a * np.sin(2 * np.pi * f * t + 3 * np.sin(2 * np.pi * 0.7 * t)) for f, a in [(587.33, 1), (880.0, 0.6), (1174.66, 0.3)])
tone *= env_adsr(n, 1.2, 0.4, 0.6, 1.3)
write("A_Soul", reverb(np.array([0.5 * air + tone, 0.5 * np.roll(air, 900) + tone]), 2.5, 0.5), -6.0)

# -------------------------------------------------------------------------------------------------
# UI: a soft glass click for a choice and a whisper of a tick for hover.
t = t_axis(0.12)
click = (np.sin(2 * np.pi * 1318.5 * t) + 0.5 * np.sin(2 * np.pi * 1975.5 * t)) * np.exp(-t * 45)
click[: int(0.002 * SR)] *= np.linspace(0, 1, int(0.002 * SR))
write("A_Click", reverb(click, 0.6, 0.25), -4.0)

t = t_axis(0.05)
hover = np.sin(2 * np.pi * 2637 * t) * np.exp(-t * 120)
hover[: int(0.001 * SR)] *= np.linspace(0, 1, int(0.001 * SR))
write("A_Hover", hover, -10.0)
