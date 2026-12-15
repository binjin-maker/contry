# cut every separate hit of a recording into its own file. usage: sfx_cuts.py <src> <outdir> <prefix> [speed] [maxlen]
import sys, os, subprocess, numpy as np
SR = 44100
src, out, pre = sys.argv[1:4]; speed = float(sys.argv[4]) if len(sys.argv) > 4 else 1.0; maxlen = float(sys.argv[5]) if len(sys.argv) > 5 else 0.4
os.makedirs(out, exist_ok=True)
raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', src, '-f', 'f32le', '-ac', '1', '-ar', str(int(SR / speed)), '-'], capture_output=True, check=True).stdout
x = np.frombuffer(raw, dtype=np.float32).astype(np.float64)
hop = 220; n = len(x) // hop
env = np.abs(x[:n * hop]).reshape(n, hop).max(axis=1); pk = env.max(); floor = np.percentile(env, 20); thr = max(pk * 0.2, floor * 6)
i = 0; k = 0
while i < n:
    if env[i] >= thr and (i == 0 or env[max(0, i - 3):i].max() < thr):
        j = i; q = 0; hp = env[i:i + 20].max()
        while j < n and q < 14 and (j - i) * hop / SR < maxlen:
            q = q + 1 if env[j] < max(hp * 0.03, floor * 1.5) else 0; j += 1
        s = max(0, i * hop - 60); seg = x[s:j * hop].copy(); seg /= np.abs(seg).max()
        t = len(seg) // 3; seg[-t:] *= np.linspace(1, 0, t) ** 2
        p = os.path.join(out, f'{pre}_{k:02d}_{i * hop / SR * speed:.2f}.wav')
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', str(SR), '-ac', '1', '-i', '-', p], input=(seg * 0.8).astype(np.float32).tobytes(), check=True)
        k += 1; i = j
    else: i += 1
print(pre, k, 'cuts')
