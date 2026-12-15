# Synthesise candidate horse-call whistles. usage: sfx_whistle.py <outdir>
import sys, os, subprocess, numpy as np
SR = 44100; out = sys.argv[1]; os.makedirs(out, exist_ok=True)
rng = np.random.default_rng(11)
def smooth(x, ms):
    n = max(1, int(ms * SR / 1000)); k = np.hanning(n * 2 + 1); k /= k.sum()
    return np.convolve(x, k, mode='same')
def note_curve(points):
    """points: (time s, Hz) breakpoints -> per-sample pitch, eased"""
    T = points[-1][0]; n = int(T * SR); t = np.arange(n) / SR
    f = np.interp(t, [p[0] for p in points], [p[1] for p in points])
    return smooth(f, 18)
def whistle(notes, breath=0.10, vib=0.008, room=0.22):
    segs = []
    for pts, amp in notes:
        if pts is None: segs.append((np.zeros(int(amp * SR)), np.zeros(int(amp * SR)))); continue
        f = note_curve(pts); n = len(f); t = np.arange(n) / SR
        f = f * (1 + vib * np.sin(2 * np.pi * 5.6 * t + rng.uniform(0, 6)) + 0.003 * smooth(rng.standard_normal(n), 30) * 8)
        ph = 2 * np.pi * np.cumsum(f) / SR
        tone = np.sin(ph) + 0.035 * np.sin(2 * ph + 0.4) + 0.012 * np.sin(3 * ph)
        # air: noise riding on the same pitch (ring-modulated), plus a little wide hiss
        nz = smooth(rng.standard_normal(n), 0.35)
        air = nz / (np.abs(nz).max() + 1e-9) * np.sin(ph) * 2.2 + 0.25 * smooth(rng.standard_normal(n), 0.08)
        env = np.minimum(1, t / 0.035) * np.minimum(1, (t[-1] - t) / 0.07)
        env = env * (1 + 0.06 * smooth(rng.standard_normal(n), 25) * 6)
        segs.append(((tone + breath * air) * env * amp, env))
    x = np.concatenate([s[0] for s in segs])
    # room: dense decaying noise tail instead of separate echoes
    L = int(0.5 * SR); ir = rng.standard_normal(L) * np.exp(-np.arange(L) / (0.11 * SR)); ir[:int(0.012 * SR)] = 0
    ir = smooth(ir, 0.12)
    wet = np.convolve(x, ir); wet = np.concatenate([wet, np.zeros(max(0, len(x) + L - len(wet)))])[:len(x) + L]; wet /= (np.abs(wet).max() + 1e-9)
    y = np.concatenate([x, np.zeros(L)]) + room * wet
    return y / np.abs(y).max() * 0.7
V = {
 'w_rise': [([(0, 1700), (0.10, 1850), (0.42, 2650), (0.55, 2750)], 1.0)],
 'w_two': [([(0, 2000), (0.22, 2350)], 0.9), (None, 0.05), ([(0, 2300), (0.16, 2750), (0.36, 2700), (0.52, 1900)], 1.0)],
 'w_call': [([(0, 1500), (0.14, 2300), (0.30, 2350)], 0.9), (None, 0.04), ([(0, 2350), (0.10, 2900), (0.42, 2950), (0.56, 2500)], 1.0)],
 'w_wolf': [([(0, 1200), (0.30, 2400), (0.36, 2400)], 1.0), (None, 0.07), ([(0, 2000), (0.12, 2500), (0.50, 1100)], 1.0)],
 'w_long': [([(0, 2100), (0.08, 2500), (0.55, 2550), (0.70, 3000), (0.78, 3000)], 1.0)],
 'w_low': [([(0, 1100), (0.15, 1500), (0.50, 1550), (0.62, 1900)], 1.0)],
}
for name, notes in V.items():
    for br in (0.10, 0.25):
        y = whistle(notes, breath=br)
        p = os.path.join(out, f'{name}_b{int(br * 100)}.ogg')
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', str(SR), '-ac', '1', '-i', '-', '-c:a', 'libvorbis', '-q:a', '5', p], input=y.astype(np.float32).tobytes(), check=True)
print('ok', len(V) * 2)
