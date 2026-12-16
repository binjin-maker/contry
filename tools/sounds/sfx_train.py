# Synthesise a steam locomotive chime whistle: steam turbulence driving three tuned chambers.
# usage: sfx_train.py <outdir> [variant]
import sys, os, subprocess, numpy as np
SR = 44100
out = sys.argv[1]; os.makedirs(out, exist_ok=True)

def smooth(x, ms):
    n = max(1, int(ms * SR / 1000)); k = np.hanning(n * 2 + 1); k /= k.sum()
    return np.convolve(x, k, mode='same')

def reson(x, f, q):
    # two-pole resonator whose pitch can move sample by sample
    n = len(x); y = np.zeros(n); y1 = y2 = 0.0
    w = 2 * np.pi * f / SR
    r = np.exp(-w / (2 * q))
    a1 = 2 * r * np.cos(w); a2 = -r * r; g = (1 - r * r)
    for i in range(n):
        v = g[i] * x[i] + a1[i] * y1 + a2[i] * y2
        y[i] = v; y2 = y1; y1 = v
    return y

def chime(freqs, seed, dur=1.8, q=90, drive=2.2, scoop=0.10, room=0.35, partials=((1, 1.0), (2, 0.35), (3, 0.5)), roar=0.0, lp=0.0):
    rng = np.random.default_rng(seed)
    n = int(dur * SR); t = np.arange(n) / SR
    env = np.minimum(1, t / 0.07) * np.minimum(1, (dur - t) / 0.35)
    press = 1 - scoop * np.exp(-t / 0.13) - 0.035 * np.clip((t - (dur - 0.35)) / 0.35, 0, 1)
    press = press * (1 + 0.004 * smooth(rng.standard_normal(n), 25) * 4)
    steam = rng.standard_normal(n) * (1 + 0.5 * smooth(rng.standard_normal(n), 2) * 4)
    y = np.zeros(n)
    for j, f in enumerate(freqs):
        for h, a in partials:
            y += a * reson(steam, f * h * press, q * (1 if h == 1 else 0.7)) * (1 if j == 0 else 0.85)
    y /= np.abs(y).max() + 1e-9
    y = np.tanh(drive * y) / np.tanh(drive)
    y *= env
    hiss = smooth(rng.standard_normal(n), 0.04) * (0.3 * np.exp(-t / 0.1) + 0.06) * env
    y += hiss
    if roar: y += roar * smooth(rng.standard_normal(n), 0.15) * env / 0.4
    if lp: y = smooth(y, 1000.0 / lp / 2)
    L = int(1.2 * SR)
    ir = rng.standard_normal(L) * np.exp(-np.arange(L) / (0.3 * SR)); ir[:int(0.035 * SR)] = 0; ir = smooth(ir, 0.25)
    wet = np.convolve(y, ir)[:n + L]; wet = np.pad(wet, (0, n + L - len(wet))); wet /= np.abs(wet).max() + 1e-9
    if room <= 0: return y / (np.abs(y).max() + 1e-9) * 0.71
    z = np.concatenate([y, np.zeros(L)]); z /= np.abs(z).max() + 1e-9
    z = z + room * wet
    return z / np.abs(z).max() * 0.71

def blasts(freqs, seed, pattern, **kw):
    parts = []
    for i, (d, gap) in enumerate(pattern):
        b = chime(freqs, seed + i, dur=d, room=0, **kw)
        parts.append(b); parts.append(np.zeros(int(gap * SR)))
    y = np.concatenate(parts)
    rng = np.random.default_rng(seed)
    L = int(1.2 * SR)
    ir = rng.standard_normal(L) * np.exp(-np.arange(L) / (0.3 * SR)); ir[:int(0.035 * SR)] = 0; ir = smooth(ir, 0.25)
    wet = np.convolve(y, ir)[:len(y) + L]; wet = np.pad(wet, (0, len(y) + L - len(wet))); wet /= np.abs(wet).max() + 1e-9
    z = np.concatenate([y, np.zeros(L)]); z /= np.abs(z).max() + 1e-9
    z = z + 0.35 * wet
    return z / np.abs(z).max() * 0.71

V = {
    'b_ls': ([293.7, 349.2, 440.0], dict(blasts=[(1.2, 0.2), (0.45, 0.0)], q=60, drive=2.6, scoop=0.2, roar=0.15)),
    'c_ls_lp35': ([293.7, 349.2, 440.0], dict(blasts=[(1.2, 0.2), (0.45, 0.0)], q=60, drive=2.6, scoop=0.22, roar=0.15, lp=3500)),
    'c_ls_lp28': ([293.7, 349.2, 440.0], dict(blasts=[(1.2, 0.2), (0.45, 0.0)], q=50, drive=2.8, scoop=0.22, roar=0.15, lp=2800)),
    'c_ls_sc30': ([293.7, 349.2, 440.0], dict(blasts=[(1.1, 0.2), (0.5, 0.0)], q=45, drive=3.0, scoop=0.3, roar=0.15, lp=3500)),
    'c_ll_lp35': ([293.7, 349.2, 440.0], dict(blasts=[(0.9, 0.22), (1.2, 0.0)], q=60, drive=2.6, scoop=0.22, roar=0.15, lp=3500)),
    'c_e_ls_lp': ([329.6, 392.0, 493.9], dict(blasts=[(1.2, 0.2), (0.45, 0.0)], q=60, drive=2.6, scoop=0.22, roar=0.15, lp=3500)),
    'c_e_lgs_lp': ([329.6, 392.0, 493.9], dict(blasts=[(1.2, 0.9), (0.5, 0.0)], q=60, drive=2.6, scoop=0.22, roar=0.15, lp=3500)),
}
want = sys.argv[2] if len(sys.argv) > 2 else None
for name, (fr, kw) in V.items():
    if want and name != want: continue
    kw = dict(kw)
    bl = kw.pop('blasts', None)
    y = blasts(fr, 7, bl, **kw) if bl else chime(fr, seed=sum(map(ord, name)) % 1000, **kw)
    p = os.path.join(out, f'{name}.ogg' if not want else 'train_whistle.ogg')
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', str(SR), '-ac', '1', '-i', '-', '-c:a', 'libvorbis', '-q:a', '5', p], input=y.astype(np.float32).tobytes(), check=True)
    print('wrote', p)
