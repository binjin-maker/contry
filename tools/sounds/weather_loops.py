# Weather: steady rain, a blizzard's wind, and a thunderclap. Synthesized, so they ship with no license strings attached.
# usage: weather_loops.py <game res dir>   -> res/loops/rain.wav, res/loops/wind.wav (32 kHz mono), res/sfx/thunder.wav
import sys, os, wave, numpy as np
SR = 32000
RES = sys.argv[1]
rng = np.random.default_rng(1899)

def rms_db(x): return 20 * np.log10(np.sqrt(np.mean(x ** 2)) + 1e-12)

def band(x, lo, hi):
    f = np.fft.rfftfreq(len(x), 1 / SR)
    g = 1 / (1 + (lo / np.maximum(f, 1)) ** 4) / (1 + (f / hi) ** 4)
    return np.fft.irfft(np.fft.rfft(x) * g, len(x))

def seamless(x, db):
    X = SR // 4
    y = x[X:].copy()
    r = np.sin(np.linspace(0, np.pi / 2, X)) ** 2
    y[-X:] = x[-X:] * (1 - r) + x[:X] * r
    y = y * 10 ** ((db - rms_db(y)) / 20)
    a = np.abs(y); over = a > 0.7
    y[over] = np.sign(y[over]) * (0.7 + 0.25 * np.tanh((a[over] - 0.7) / 0.25))
    return y

def write(path, y):
    with wave.open(path, 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes((np.clip(y, -1, 1) * 32767).astype('<i2').tobytes())
    print(f'{os.path.basename(path)} {len(y) / SR:.2f}s rms {rms_db(y):.1f} dB {os.path.getsize(path)} B')

# rain: a wash of hiss, thousands of small drops ticking, a few fat ones on a roof
n = 4 * SR
t = np.arange(n) / SR
wash = band(rng.standard_normal(n), 900, 9000) * (0.85 + 0.15 * np.sin(2 * np.pi * 0.21 * t))
ticks = np.zeros(n)
for _ in range(5200):
    i0 = rng.integers(0, n - 400)
    L = int(rng.uniform(0.0008, 0.004) * SR)
    ticks[i0:i0 + L] += rng.standard_normal(L) * np.exp(-np.arange(L) / (rng.uniform(0.0002, 0.0012) * SR)) * rng.uniform(0.1, 1.0)
ticks = band(ticks, 1500, 11000)
fat = np.zeros(n)
for _ in range(160):
    i0 = rng.integers(0, n - 2000)
    L = int(0.03 * SR)
    f0 = rng.uniform(600, 1400)
    fat[i0:i0 + L] += np.sin(2 * np.pi * f0 * np.arange(L) / SR * (1 - np.arange(L) / L * 0.4)) * np.exp(-np.arange(L) / (0.006 * SR)) * rng.uniform(0.2, 0.7)
x = 0.5 * wash / np.abs(wash).max() + 0.45 * ticks / np.abs(ticks).max() + 0.25 * fat / np.abs(fat).max()
write(os.path.join(RES, 'loops', 'rain.wav'), seamless(x, -22))

# wind: a low roar that swells and dies, and a thin whistle riding on top of it
n = 6 * SR
t = np.arange(n) / SR
swell = 0.55 + 0.45 * np.sin(2 * np.pi * t / 6 * 2) * np.sin(2 * np.pi * t / 6 * 3 + 1.2)
roar = band(rng.standard_normal(n), 60, 520) * swell
gust = band(rng.standard_normal(n), 400, 2400) * np.clip(swell - 0.3, 0, 1) ** 2
ph = np.cumsum(2 * np.pi * (620 + 180 * np.sin(2 * np.pi * t / 6 * 2 + 0.5)) / SR)
whistle = np.sin(ph) * band(np.abs(rng.standard_normal(n)), 1, 3) * np.clip(swell - 0.5, 0, 1)
x = 0.7 * roar / np.abs(roar).max() + 0.35 * gust / np.abs(gust).max() + 0.12 * whistle / (np.abs(whistle).max() + 1e-9)
write(os.path.join(RES, 'loops', 'wind.wav'), seamless(x, -21))

# thunder: a sharp crack, then the long rolling rumble
n = int(3.2 * SR)
t = np.arange(n) / SR
crack = band(rng.standard_normal(n), 300, 6000) * np.exp(-t / 0.05)
rumble = band(rng.standard_normal(n), 25, 220) * (1 - np.exp(-t / 0.08)) * np.exp(-t / 0.9) * (0.7 + 0.3 * np.sin(2 * np.pi * 3.1 * t) * np.sin(2 * np.pi * 1.3 * t))
roll = band(rng.standard_normal(n), 40, 400) * np.exp(-((t - 0.9) / 0.5) ** 2) * 0.6
x = 0.6 * crack / np.abs(crack).max() + 1.0 * rumble / np.abs(rumble).max() + 0.5 * roll / np.abs(roll).max()
x = x / np.abs(x).max() * 0.85
fade = np.ones(n); fade[-SR // 5:] = np.linspace(1, 0, SR // 5)
write(os.path.join(RES, 'sfx', 'thunder.wav'), x * fade)
