# Vehicle sound loops and one-shots for Drygulch.
# usage: veh_sounds.py <downloads dir (dl/veh)> <out dir> [names...]
# Loops are built on a circular timeline (events wrap round, filtering is done in the frequency domain),
# so the end runs straight into the start with no seam.
import sys, os, subprocess, wave, numpy as np
SR = 32000
SRC, OUT = sys.argv[1], sys.argv[2]
ONLY = set(sys.argv[3:])
os.makedirs(OUT, exist_ok=True)

def load(path, sr=SR):
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', path, '-ac', '1', '-ar', str(sr), '-f', 'f32le', '-'], capture_output=True, check=True).stdout
    return np.frombuffer(raw, dtype=np.float32).astype(np.float64)

def band(x, lo, hi, soft=0.25):
    """circular band-pass with gentle (raised-cosine, in octaves) skirts"""
    X = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / SR)
    lf = np.log2(np.maximum(f, 1.0))
    g = np.ones_like(f)
    if lo > 0:
        a = np.clip((lf - np.log2(lo)) / soft + 0.5, 0, 1); g *= np.sin(a * np.pi / 2) ** 2
    if hi < SR / 2:
        b = np.clip((np.log2(hi) - lf) / soft + 0.5, 0, 1); g *= np.sin(b * np.pi / 2) ** 2
    return np.fft.irfft(X * g, len(x))

def cnoise(n, rng): return rng.standard_normal(n)

def smooth_env(n, rate_hz, depth, rng):
    """circular slow random wobble around 1"""
    k = max(2, int(n / SR * rate_hz))
    pts = rng.standard_normal(k)
    t = np.arange(n) / n * k
    i0 = np.floor(t).astype(int) % k; i1 = (i0 + 1) % k; fr = t - np.floor(t)
    s = pts[i0] + (pts[i1] - pts[i0]) * (0.5 - 0.5 * np.cos(np.pi * fr))
    return 1 + depth * s / (np.abs(s).max() + 1e-9)

def place(dst, src, at, circ=True):
    i = int(round(at * SR)); n = len(dst)
    if circ:
        idx = (np.arange(len(src)) + i) % n
        np.add.at(dst, idx, src)
    else:
        m = min(len(src), n - i)
        if m > 0: dst[i:i + m] += src[:m]

def damped(f, tau, dur, phase=0.0):
    t = np.arange(int(dur * SR)) / SR
    return np.sin(2 * np.pi * f * t + phase) * np.exp(-t / tau)

def burst(dur, tau, lo, hi, rng, attack=0.002):
    n = int(dur * SR); t = np.arange(n) / SR
    z = band(rng.standard_normal(n), lo, hi)
    env = np.minimum(1, t / attack) * np.exp(-t / tau)
    return z / (np.abs(z).max() + 1e-9) * env

def norm(x, peak): return x / (np.abs(x).max() + 1e-12) * peak

def save_wav(name, x):
    if ONLY and name not in ONLY: return
    p = os.path.join(OUT, name + '.wav')
    y = np.clip(x, -1, 1)
    with wave.open(p, 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes((y * 32767).astype('<i2').tobytes())
    rms = np.sqrt(np.mean(y ** 2))
    print(f'{name:16s} {len(y) / SR:5.2f}s peak {np.abs(y).max():.2f} rms {20 * np.log10(rms + 1e-9):6.1f} dB  seam {abs(y[0] - y[-1]):.3f}  {os.path.getsize(p)} B')

def save_ogg(name, x, sr=SR):
    if ONLY and name not in ONLY: return
    p = os.path.join(OUT, name + '.ogg')
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', str(sr), '-ac', '1', '-i', '-', '-c:a', 'libvorbis', '-q:a', '5', p], input=x.astype(np.float32).tobytes(), check=True)
    rms = np.sqrt(np.mean(x ** 2))
    print(f'{name:16s} {len(x) / sr:5.2f}s peak {np.abs(x).max():.2f} rms {20 * np.log10(rms + 1e-9):6.1f} dB  {os.path.getsize(p)} B')

# ---------------------------------------------------------------- petrol: a single cylinder, one firing every other turn
def gas_pulse(rng, res, body, puff, grit):
    n = int(0.16 * SR)
    p = np.zeros(n)
    for f, tau, w in res: p[:] += w * damped(f * rng.uniform(0.97, 1.03), tau, 0.16, rng.uniform(0, 0.4))
    p += 0.9 * damped(body, 0.05, 0.16, 0.3)
    b = burst(0.16, 0.018, puff[0], puff[1], rng, 0.0008)
    p += grit * b
    t = np.arange(n) / SR
    p *= np.minimum(1, t / 0.0012)
    return p

def gas(name, period, pulses, res, body, puff, grit, tick, bed, sat, seed):
    rng = np.random.default_rng(seed)
    n = int(round(period * pulses * SR)); x = np.zeros(n)
    for k in range(pulses):
        a = 1 + rng.normal(0, 0.10)
        place(x, gas_pulse(rng, res, body, puff, grit) * a, k * period + rng.normal(0, 0.0025))
        if tick: place(x, burst(0.02, 0.0018, 2500, 7000, rng, 0.0003) * tick * rng.uniform(0.7, 1.1), k * period + period * 0.55)
    x = norm(x, 1.0)
    x += bed * norm(band(cnoise(n, rng), 700, 2600), 1) * (0.6 + 0.4 * np.abs(np.sin(np.pi * np.arange(n) / (period * SR) * 2)))
    x += 0.10 * norm(band(cnoise(n, rng), 25, 110), 1) * smooth_env(n, 3, 0.3, rng)
    x = np.tanh(x * sat) / np.tanh(sat)
    x = band(x, 35, 9000, 0.5)
    save_wav(name, norm(x, 0.80))

# ---------------------------------------------------------------- steam: four chuffs a turn, strong-weak, a rod knock once a turn
def steam(name, period, chuffs, tau, lo, hi, accent, knock, hissbed, seed):
    rng = np.random.default_rng(seed)
    n = int(round(period * chuffs * SR)); x = np.zeros(n)
    for k in range(chuffs):
        a = accent[k % len(accent)] * (1 + rng.normal(0, 0.06))
        c = burst(0.5, tau, lo, hi, rng, 0.006) + 0.35 * burst(0.5, tau * 2.6, lo * 1.5, hi, rng, 0.02)
        c += 0.35 * damped(140, 0.03, 0.5, 0.2)
        place(x, c * a, k * period + rng.normal(0, 0.002))
        if knock and k % 4 == 2:
            m = sum(w * damped(f, 0.022, 0.12, rng.uniform(0, 3)) for f, w in ((760, 1), (1270, 0.7), (2080, 0.45)))
            place(x, m * knock, k * period + period * 0.4)
    x = norm(x, 1.0)
    x += hissbed * norm(band(cnoise(n, rng), 2500, 9000), 1) * smooth_env(n, 5, 0.15, rng)
    save_wav(name, norm(x, 0.80))

# ---------------------------------------------------------------- a boiler simmering at rest
def simmer(name, dur, seed):
    rng = np.random.default_rng(seed)
    n = int(dur * SR)
    h = norm(band(cnoise(n, rng), 1800, 8500, 0.6), 1) * smooth_env(n, 6, 0.18, rng)
    bub = np.zeros(n)
    for k in range(int(dur * 9)):
        place(bub, damped(rng.uniform(180, 420), 0.012, 0.06, 0) * rng.uniform(0.2, 1.0), rng.uniform(0, dur))
    x = h + 0.35 * norm(bub, 1)
    save_wav(name, norm(x, 0.55))

# ---------------------------------------------------------------- wooden wheels on a dirt track
def wheels(name, dur, rev, knocks, seed):
    rng = np.random.default_rng(seed)
    n = int(dur * SR); x = np.zeros(n)
    rum = norm(band(cnoise(n, rng), 30, 230, 0.6), 1) * smooth_env(n, 7, 0.45, rng)
    x += 0.55 * rum
    clat = np.zeros(n)
    for k in range(int(dur * knocks)):
        f = rng.uniform(360, 980)
        kn = damped(f, rng.uniform(0.006, 0.016), 0.08, rng.uniform(0, 3)) + 0.5 * damped(f * rng.uniform(1.6, 2.4), 0.006, 0.08, 0)
        kn += 0.25 * burst(0.08, 0.004, 800, 4000, rng, 0.0005)
        place(clat, kn * rng.exponential(0.5), rng.uniform(0, dur))
    for k in range(int(round(dur / rev))):
        place(clat, (0.9 * damped(95, 0.035, 0.2, 0.2) + 0.6 * damped(520, 0.012, 0.2, 1)) * rng.uniform(0.8, 1.1), k * rev + rng.normal(0, 0.004))
    x += 0.5 * norm(clat, 1)
    t = np.arange(int(0.22 * SR)) / SR
    sq = np.sin(2 * np.pi * np.cumsum(1050 + 90 * np.sin(2 * np.pi * 26 * t)) / SR) * np.sin(np.pi * t / t[-1]) ** 2
    place(x, 0.05 * sq, dur * 0.37)
    x = band(x, 28, 9000, 0.5)
    save_wav(name, norm(x, 0.80))


def wheels_grit(name, dur, rev, seed, creaks=1):
    """iron tyres on gravel: a dense crunch, wood knocking in the frame, a creak or two"""
    rng = np.random.default_rng(seed)
    n = int(dur * SR); x = np.zeros(n)
    grain = np.zeros(n)
    for k in range(int(dur * 260)):
        place(grain, burst(0.01, rng.uniform(0.0006, 0.002), 1200, 7000, rng, 0.0002) * rng.exponential(0.4), rng.uniform(0, dur))
    x += 0.7 * norm(grain, 1) * smooth_env(n, 9, 0.5, rng)
    x += 0.30 * norm(band(cnoise(n, rng), 40, 260, 0.6), 1) * smooth_env(n, 6, 0.4, rng)
    clat = np.zeros(n)
    for k in range(int(dur * 9)):
        f = rng.uniform(300, 800)
        place(clat, damped(f, rng.uniform(0.008, 0.02), 0.1, rng.uniform(0, 3)) * rng.exponential(0.5), rng.uniform(0, dur))
    for k in range(int(round(dur / rev))):
        place(clat, 0.7 * damped(430, 0.014, 0.1, 1) * rng.uniform(0.7, 1.0), k * rev + rng.normal(0, 0.004))
    x += 0.45 * norm(clat, 1)
    for c in range(creaks):
        L = rng.uniform(0.15, 0.3); t = np.arange(int(L * SR)) / SR
        f0 = rng.uniform(700, 1300)
        sq = np.sign(np.sin(2 * np.pi * np.cumsum(f0 + 120 * np.sin(2 * np.pi * rng.uniform(15, 35) * t)) / SR)) * np.sin(np.pi * t / t[-1]) ** 2
        place(x, 0.06 * band(np.concatenate([sq, np.zeros(SR // 10)]), 500, 4000)[:len(sq)], rng.uniform(0, dur))
    save_wav(name, norm(band(x, 30, 10000, 0.5), 0.80))


def steam_real(name, hiss_paths, period, chuffs, accent, seed, tau=0.09, lo=250, hi=6000, whump=0.5):
    """chuffs cut from real steam hisses: each a slice of hiss given a hard front and a quick fall"""
    rng = np.random.default_rng(seed)
    H = [load(h) for h in hiss_paths]
    n = int(round(period * chuffs * SR)); x = np.zeros(n)
    for k in range(chuffs):
        h = H[rng.integers(len(H))]; o = rng.integers(int(0.15 * SR), len(h) - int(0.5 * SR))
        seg = h[o:o + int(0.45 * SR)].copy(); t = np.arange(len(seg)) / SR
        seg = band(seg, lo, hi, 0.4) * np.minimum(1, t / 0.007) * (np.exp(-t / tau) + 0.15 * np.exp(-t / (tau * 3)))
        seg = norm(seg, 1) + whump * damped(120, 0.035, 0.45, 0.2)
        place(x, seg * accent[k % len(accent)] * (1 + rng.normal(0, 0.06)), k * period + rng.normal(0, 0.002))
    save_wav(name, norm(x, 0.80))

def wheels_crunch(name, dur, seed, density=700, knocks=5):
    rng = np.random.default_rng(seed)
    n = int(dur * SR); x = np.zeros(n)
    grain = np.zeros(n)
    for k in range(int(dur * density)):
        place(grain, burst(0.008, rng.uniform(0.0004, 0.0016), 900, 6000, rng, 0.0002) * rng.exponential(0.35), rng.uniform(0, dur))
    x += norm(grain, 1) * smooth_env(n, 4, 0.35, rng)
    x += 0.45 * norm(band(cnoise(n, rng), 35, 300, 0.6), 1) * smooth_env(n, 5, 0.35, rng)
    clat = np.zeros(n)
    for k in range(int(dur * knocks)):
        f = rng.uniform(250, 600)
        place(clat, damped(f, rng.uniform(0.01, 0.025), 0.12, rng.uniform(0, 3)) * rng.exponential(0.5), rng.uniform(0, dur))
    x += 0.25 * norm(clat, 1)
    save_wav(name, norm(band(x, 30, 10000, 0.5), 0.80))

# ---------------------------------------------------------------- hooves: cut whole strides out of a recording and splice them round
def stride_loop(name, path, period_guess, strides, search=(0.5, None), xf=0.03, hp=60):
    x = load(path)
    x = band(np.concatenate([x, np.zeros(1)])[:-1], hp, 12000, 0.5)
    env = np.convolve(np.abs(x), np.ones(64) / 64, 'same')
    # refine the stride from the envelope's autocorrelation near the guess
    e = env - env.mean(); ac = np.correlate(e[: min(len(e), 8 * SR)], e[: min(len(e), 8 * SR)], 'full')[min(len(e), 8 * SR) - 1:]
    g = int(period_guess * SR); w = int(0.06 * SR)
    per = g - w + int(np.argmax(ac[g - w:g + w]))
    L = per * strides
    a0 = int(search[0] * SR); a1 = len(x) - L - int(xf * SR) - 1 if search[1] is None else int(search[1] * SR)
    best = None
    for s in range(a0, a1, int(0.005 * SR)):
        # splice where it is quiet at both ends and the two ends look alike
        q = env[s] + env[s + L]
        d = np.mean(np.abs(env[s - int(xf * SR):s] - env[s + L - int(xf * SR):s + L]))
        sc = q + 2 * d
        if best is None or sc < best[0]: best = (sc, s)
    s = best[1]; X = int(xf * SR)
    seg = x[s:s + L].copy()
    # the tail fades into what came just before the start, so the end hands over to the beginning
    pre = x[s - X:s]; ramp = np.sin(np.linspace(0, np.pi / 2, X)) ** 2
    seg[-X:] = seg[-X:] * (1 - ramp) + pre * ramp
    print(f'  {name}: stride {per / SR:.3f}s x{strides} from {s / SR:.2f}s')
    save_wav(name, norm(seg, 0.80))

def whole_loop(name, path, hp=60):
    x = load(path); x = band(x, hp, 12000, 0.5)
    save_wav(name, norm(x, 0.80))

# ---------------------------------------------------------------- one-shots
def engine_start(name, seed):
    rng = np.random.default_rng(seed)
    dur = 1.25; n = int(dur * SR); x = np.zeros(n)
    res = ((82, 0.040, 1.0), (164, 0.028, 0.6), (251, 0.020, 0.35))
    times = [0.06, 0.40, 0.66, 0.84, 0.97, 1.08, 1.18]
    amps = [0.45, 0.6, 0.9, 1.0, 0.9, 0.85, 0.8]
    for t0, a in zip(times, amps): place(x, gas_pulse(rng, res, 58, (250, 1500), 0.8) * a, t0, circ=False)
    clank = sum(w * damped(f, 0.03, 0.2, 0) for f, w in ((620, 1), (1430, 0.6), (2210, 0.4)))
    place(x, 0.5 * clank, 0.0, circ=False)
    for t0 in (0.02, 0.34): place(x, 0.25 * burst(0.2, 0.05, 300, 2500, rng, 0.01), t0, circ=False)
    x = np.tanh(norm(x, 1) * 1.6) / np.tanh(1.6)
    t = np.arange(n) / SR; x *= np.minimum(1, (dur - t) / 0.12)
    save_ogg(name, norm(band(x, 35, 9000, 0.5), 0.80))

def steam_start(name, path, seed):
    rng = np.random.default_rng(seed)
    h = load(path)
    env = np.convolve(np.abs(h), np.ones(256) / 256, 'same')
    s = int(np.argmax(env > env.max() * 0.3))
    seg = h[s:s + int(0.75 * SR)].copy(); t = np.arange(len(seg)) / SR
    seg *= np.minimum(1, t / 0.015) * np.minimum(1, (t[-1] - t) / 0.35)
    seg = band(seg, 400, 12000, 0.5)
    seg[:int(0.3 * SR)] += 0.4 * damped(130, 0.05, 0.3, 0.3)[:int(0.3 * SR)] * norm(seg, 1).std() * 3
    save_ogg(name, norm(seg, 0.62))

if __name__ == '__main__':
    V = os.path.join
    for v, (res, body, puff, grit, tick, bed, sat) in {
        'gas_a': (((82, 0.040, 1.0), (164, 0.028, 0.6), (251, 0.020, 0.35)), 58, (250, 1500), 0.8, 0.10, 0.05, 1.6),
        'gas_b': (((70, 0.050, 1.0), (140, 0.030, 0.5), (215, 0.022, 0.3)), 52, (180, 1100), 1.2, 0.12, 0.06, 2.2),
        'gas_c': (((95, 0.032, 1.0), (190, 0.022, 0.7), (300, 0.016, 0.45)), 64, (300, 2200), 0.6, 0.08, 0.04, 1.3),
    }.items():
        gas(v, 0.125, 16, res, body, puff, grit, tick, bed, sat, seed=hash(v) % 1000)
    steam('steam_a', 1 / 6, 16, 0.07, 450, 4200, (1.0, 0.55, 0.8, 0.5), 0.10, 0.05, 3)
    steam('steam_b', 1 / 6, 16, 0.10, 300, 3000, (1.0, 0.7, 0.9, 0.65), 0.14, 0.08, 4)
    simmer('simmer', 2.0, 5)
    wheels('wheels_a', 2.4, 0.6, 14, 6)
    wheels('wheels_b', 2.4, 0.6, 22, 7)
    stride_loop('trot', V(SRC, 'trot', 'Trot_0.ogg'), 0.424, 4, search=(1.0, None))
    stride_loop('gallop2', V(SRC, 'gallop', 'gallop_02.ogg'), 0.563, 4, search=(0.4, None))
    whole_loop('gallop_whole', V(SRC, 'gallop', 'gallop_02.ogg'))
    stride_loop('steamboat', V(SRC, 'steamboat', 'steamboat_engine.wav'), 1.0796, 2, search=(0.4, None), xf=0.05, hp=40)

    # second round: less sub-thump, more putt and clatter
    for v, (per, res, body, puff, grit, tick, bed, sat) in {
        'gas_d': (1 / 11, ((120, 0.022, 1.0), (240, 0.016, 0.7), (380, 0.012, 0.5)), 75, (400, 2600), 1.2, 0.18, 0.10, 2.0),
        'gas_e': (1 / 10, ((105, 0.026, 1.0), (210, 0.018, 0.8), (330, 0.012, 0.6), (520, 0.008, 0.4)), 70, (500, 3200), 1.6, 0.22, 0.14, 2.6),
        'gas_f': (1 / 13, ((140, 0.018, 1.0), (280, 0.012, 0.6)), 85, (600, 3500), 1.4, 0.25, 0.16, 2.4),
    }.items():
        gas(v, per, int(round(2.0 / per)), res, body, puff, grit, tick, bed, sat, seed=len(v) * 31 + ord(v[-1]))
    steam('steam_c', 1 / 4.5, 12, 0.12, 280, 2200, (1.0, 0.6, 0.85, 0.55), 0.10, 0.02, 11)
    steam('steam_d', 1 / 5, 12, 0.09, 350, 3000, (1.0, 0.5, 0.8, 0.45), 0.16, 0.0, 12)
    wheels_grit('wheels_c', 2.4, 0.8, 13)
    wheels_grit('wheels_d', 2.4, 0.6, 14, creaks=3)
    stride_loop('gallop_hp', V(SRC, 'gallop', 'gallop_02.ogg'), 0.563, 4, search=(0.4, None), hp=170)
    stride_loop('trot_hp', V(SRC, 'trot', 'Trot_0.ogg'), 0.424, 4, search=(1.0, None), hp=170)

    HS = [V(SRC, 'hisses', f'steam hisses - Marker #{i}.wav') for i in range(1, 6)]
    steam_real('steam_e', HS, 1 / 5, 12, (1.0, 0.55, 0.85, 0.5), 21)
    steam_real('steam_f', HS, 1 / 4, 8, (1.0, 0.7, 0.9, 0.6), 22, tau=0.13, lo=200, hi=4500, whump=0.8)
    wheels_crunch('wheels_e', 2.4, 23)
    wheels_crunch('wheels_f', 2.4, 24, density=1200, knocks=3)
    stride_loop('gallop1', V(SRC, 'gallop', 'gallop_01.ogg'), 0.65, 3, search=(0.3, None), hp=120)
    engine_start('engine_start', 9)
    steam_start('steam_start', V(SRC, 'hisses', 'steam hisses - Marker #2.wav'), 10)
