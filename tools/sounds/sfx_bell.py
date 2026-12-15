# A struck bell for the duel signal: inharmonic partials, each ringing down at its own rate. usage: sfx_bell.py <out.ogg> [base Hz]
import sys, subprocess, numpy as np
SR = 44100
f0 = float(sys.argv[2]) if len(sys.argv) > 2 else 392.0
dur = 2.2; n = int(dur * SR); t = np.arange(n) / SR
# hum, prime, tierce, quint, nominal and upper partials of a church bell
P = [(0.5, 0.35, 2.4), (1.0, 1.0, 1.6), (1.2, 0.55, 1.2), (1.5, 0.30, 0.9), (2.0, 0.60, 0.8), (2.5, 0.22, 0.5), (3.0, 0.25, 0.4), (4.2, 0.14, 0.25), (5.43, 0.08, 0.16), (6.8, 0.05, 0.1)]
rng = np.random.default_rng(5)
x = np.zeros(n)
for ratio, amp, tau in P:
    f = f0 * ratio * (1 + 0.0015 * rng.standard_normal())
    beat = 1 + 0.12 * np.sin(2 * np.pi * (0.9 + 2.3 * rng.random()) * t + rng.uniform(0, 6))   # the slow warble of a real casting
    x += amp * np.sin(2 * np.pi * f * t + rng.uniform(0, 6)) * np.exp(-t / tau) * beat
# the clapper: a few milliseconds of bright knock
k = int(0.012 * SR); knock = rng.standard_normal(k) * np.exp(-np.arange(k) / (0.002 * SR))
x[:k] += 0.8 * knock
x[:60] *= np.linspace(0, 1, 60)
x[-2000:] *= np.linspace(1, 0, 2000)
x = np.tanh(x * 0.9); x = x / np.abs(x).max() * 0.8
subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', str(SR), '-ac', '1', '-i', '-', '-c:a', 'libvorbis', '-q:a', '5', sys.argv[1]], input=x.astype(np.float32).tobytes(), check=True)
print('bell', dur, 's')
