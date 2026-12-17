# A plow blade shoving snow: a crunching hiss of packed snow giving way, chunks thumping off the moldboard, the steel
# edge scraping along underneath. Synthesized. usage: plow_loop.py <game res dir> -> res/loops/plow.wav (32 kHz mono)
import sys, os, wave, numpy as np
SR = 32000
RES = sys.argv[1]
rng = np.random.default_rng(1902)

def rms_db(x): return 20 * np.log10(np.sqrt(np.mean(x ** 2)) + 1e-12)

def band(x, lo, hi):
    f = np.fft.rfftfreq(len(x), 1 / SR)
    g = 1 / (1 + (lo / np.maximum(f, 1)) ** 4) / (1 + (f / hi) ** 4)
    return np.fft.irfft(np.fft.rfft(x) * g, len(x))

n = 3 * SR
t = np.arange(n) / SR
# the crunch: thousands of tiny grain fractures, denser in surges as the blade bites
crunch = np.zeros(n)
surge = 0.6 + 0.4 * np.sin(2 * np.pi * t / 3 * 4) ** 2
for _ in range(9000):
    i0 = rng.integers(0, n - 200)
    if rng.random() > surge[i0]: continue
    L = int(rng.uniform(0.0006, 0.003) * SR)
    crunch[i0:i0 + L] += rng.standard_normal(L) * np.exp(-np.arange(L) / (rng.uniform(0.0002, 0.0009) * SR)) * rng.uniform(0.2, 1.0)
crunch = band(crunch, 700, 7000)
# the hiss of loose snow pouring off the end of the blade
hiss = band(rng.standard_normal(n), 1800, 9000) * (0.7 + 0.3 * np.sin(2 * np.pi * t / 3 * 2 + 0.7))
# a low shove: the whole mass of snow sliding, a soft rumble
shove = band(rng.standard_normal(n), 50, 320) * surge
# chunks: dull thumps as clods break off
thump = np.zeros(n)
for _ in range(22):
    i0 = rng.integers(0, n - 3000)
    L = int(0.06 * SR)
    f0 = rng.uniform(70, 140)
    k = np.arange(L)
    thump[i0:i0 + L] += np.sin(2 * np.pi * f0 * k / SR) * np.exp(-k / (0.018 * SR)) * rng.uniform(0.4, 1.0)
# the steel edge grinding over packed snow and grit: a rough, slightly pitched rasp
ph = np.cumsum(2 * np.pi * (180 + 25 * np.sin(2 * np.pi * t / 3 * 3)) / SR)
rasp = band(np.sign(np.sin(ph)) * band(np.abs(rng.standard_normal(n)), 1, 60), 300, 2600)
x = 0.55 * crunch / np.abs(crunch).max() + 0.22 * hiss / np.abs(hiss).max() + 0.45 * shove / np.abs(shove).max() + 0.3 * thump / np.abs(thump).max() + 0.1 * rasp / np.abs(rasp).max()

X = SR // 4
y = x[X:].copy()
r = np.sin(np.linspace(0, np.pi / 2, X)) ** 2
y[-X:] = x[-X:] * (1 - r) + x[:X] * r
y = y * 10 ** ((-20 - rms_db(y)) / 20)
a = np.abs(y); over = a > 0.7
y[over] = np.sign(y[over]) * (0.7 + 0.25 * np.tanh((a[over] - 0.7) / 0.25))
path = os.path.join(RES, 'loops', 'plow.wav')
with wave.open(path, 'wb') as w:
    w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
    w.writeframes((np.clip(y, -1, 1) * 32767).astype('<i2').tobytes())
print(f'{os.path.basename(path)} {len(y) / SR:.2f}s rms {rms_db(y):.1f} dB {os.path.getsize(path)} B')
