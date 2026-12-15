# candidate bullet-impact sounds made from real clicks and shots. usage: sfx_impacts.py <clk dir> <kurt dir> <outdir>
import sys, os, subprocess, numpy as np
SR = 44100; clk, kurt, out = sys.argv[1:4]; os.makedirs(out, exist_ok=True)
def load(p, speed=1.0):
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', p, '-f', 'f32le', '-ac', '1', '-ar', str(int(SR / speed)), '-'], capture_output=True, check=True).stdout
    return np.frombuffer(raw, dtype=np.float32).astype(np.float64)
def lp(x, fc):
    a = 1 - np.exp(-2 * np.pi * fc / SR); y = np.empty_like(x); s = 0.0
    for i, v in enumerate(x): s += a * (v - s); y[i] = s
    return y
def shape(x, length, decay):
    n = int(length * SR); x = x[:n] if len(x) >= n else np.concatenate([x, np.zeros(n - len(x))])
    t = np.arange(n) / SR; x = x * np.exp(-t / decay); x[-200:] *= np.linspace(1, 0, 200)
    return x / (np.abs(x).max() + 1e-9) * 0.75
def onset(x):
    pk = np.abs(x).max(); return max(0, int(np.argmax(np.abs(x) > pk * 0.15)) - 40)
def save(name, x):
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', str(SR), '-ac', '1', '-i', '-', os.path.join(out, name + '.wav')], input=x.astype(np.float32).tobytes(), check=True)
def C(prefix): return [os.path.join(clk, f) for f in sorted(os.listdir(clk)) if f.startswith(prefix)][0]
def seg(path, at, speed):
    x = load(path, speed); i = int(at / speed * SR); w = x[max(0, i - 2000):i + 30000]; return w[onset(w):]
save('i_c325', shape(load(C('c3_25')), 0.12, 0.03))
save('i_c201_p55', shape(load(C('c2_01'), 0.55), 0.12, 0.03))
save('i_c304_p50', shape(load(C('c3_04'), 0.5), 0.14, 0.035))
save('i_sb_p60', shape(load(C('sb_00'), 0.6), 0.12, 0.03))
p22 = seg(os.path.join(kurt, '22_Pistol.wav'), 0.953, 0.7)
save('i_22_p70', shape(lp(p22, 3000), 0.10, 0.02))
save('i_22_p50', shape(lp(seg(os.path.join(kurt, '22_Pistol.wav'), 0.953, 0.5), 2200), 0.12, 0.025))
bp = seg(os.path.join(kurt, 'Black_Powder.wav'), 1.551, 0.6)
save('i_bp_p60', shape(lp(bp, 2500), 0.12, 0.025))
mix = shape(load(C('c3_25')), 0.13, 0.03) * 0.7; b = shape(lp(p22, 2600), 0.13, 0.02) * 0.6; save('i_mix', (mix + b) / np.abs(mix + b).max() * 0.75)
print('ok')
