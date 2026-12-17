# A burning wreck: low roar, hiss, and crackle pops. Synthesized, so it ships with no license strings attached.
# usage: fire_loop.py <game res dir>   -> res/loops/fire.wav (32 kHz mono)
import sys, os, wave, numpy as np
SR = 32000
RES = sys.argv[1]

def rms_db(x): return 20 * np.log10(np.sqrt(np.mean(x ** 2)) + 1e-12)

def band(x, lo, hi):
    f = np.fft.rfftfreq(len(x), 1 / SR)
    g = 1 / (1 + (lo / np.maximum(f, 1)) ** 4) / (1 + (f / hi) ** 4)
    return np.fft.irfft(np.fft.rfft(x) * g, len(x))

n = 3 * SR
rng = np.random.default_rng(7)
t = np.arange(n) / SR
roar = band(rng.standard_normal(n), 40, 260) * (0.75 + 0.25 * np.sin(2 * np.pi * 0.7 * t) * np.sin(2 * np.pi * 0.23 * t + 1))
hiss = band(rng.standard_normal(n), 1800, 7000) * (0.6 + 0.4 * np.abs(np.sin(2 * np.pi * 0.31 * t)))
crack = np.zeros(n)
for _ in range(95):
    i0 = rng.integers(0, n - 2000)
    L = int(rng.uniform(0.002, 0.012) * SR)
    pop = rng.standard_normal(L) * np.exp(-np.arange(L) / (rng.uniform(0.0006, 0.003) * SR)) * rng.uniform(0.3, 1.0)
    crack[i0:i0 + L] += pop
crack = band(crack, 700, 9000)
x = 0.55 * roar / np.abs(roar).max() + 0.18 * hiss / np.abs(hiss).max() + 0.6 * crack / np.abs(crack).max()
# circular crossfade so the loop has no seam
X = SR // 4
y = x[X:].copy()
r = np.sin(np.linspace(0, np.pi / 2, X)) ** 2
y[-X:] = x[-X:] * (1 - r) + x[:X] * r
y = y * 10 ** ((-24 - rms_db(y)) / 20)
a = np.abs(y); over = a > 0.7
y[over] = np.sign(y[over]) * (0.7 + 0.25 * np.tanh((a[over] - 0.7) / 0.25))
p = os.path.join(RES, 'loops', 'fire.wav')
with wave.open(p, 'wb') as w:
    w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
    w.writeframes((np.clip(y, -1, 1) * 32767).astype('<i2').tobytes())
print(f'loop fire {len(y) / SR:.2f}s rms {rms_db(y):.1f} dB {os.path.getsize(p)} B')
