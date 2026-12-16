# The vehicle sounds that ship with the game.
# usage: veh_final.py <dl/veh dir> <vehsnd dir (synth parts)> <game res dir>
#   loops  -> res/loops/<name>.wav  (32 kHz mono, played as streams with pitch following speed)
#   shots  -> res/sfx/<name>.ogg
import sys, os, wave, subprocess, numpy as np
SR = 32000
SRC, VS, RES = sys.argv[1:4]
os.makedirs(os.path.join(RES, 'loops'), exist_ok=True)

def load(p):
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', p, '-ac', '1', '-ar', str(SR), '-f', 'f32le', '-'], capture_output=True, check=True).stdout
    return np.frombuffer(raw, dtype=np.float32).astype(np.float64)

def norm(x, peak): return x / (np.abs(x).max() + 1e-12) * peak

def xloop(x, X):
    """circular crossfade: the tail fades into the head, which is then dropped"""
    y = x[X:].copy(); r = np.sin(np.linspace(0, np.pi / 2, X)) ** 2
    y[-X:] = x[-X:] * (1 - r) + x[:X] * r
    return y

def tile_to(a, n): return np.tile(a, n // len(a) + 1)[:n]

def rms_db(x): return 20 * np.log10(np.sqrt(np.mean(x ** 2)) + 1e-12)

def save_loop(name, x, target_db):
    """every loop is levelled to a set loudness, so the game's volumes mean the same thing for each"""
    x = x * 10 ** ((target_db - rms_db(x)) / 20)
    a = np.abs(x); over = a > 0.7
    x[over] = np.sign(x[over]) * (0.7 + 0.25 * np.tanh((a[over] - 0.7) / 0.25))   # soft knee: only the peaks are touched
    p = os.path.join(RES, 'loops', name + '.wav')
    with wave.open(p, 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes((np.clip(x, -1, 1) * 32767).astype('<i2').tobytes())
    print(f'loop {name:12s} {len(x) / SR:5.2f}s  rms {rms_db(x):6.1f} dB  peak {np.abs(x).max():.2f}  {os.path.getsize(p)} B')

def save_sfx(name, x, peak):
    x = norm(x, peak)
    p = os.path.join(RES, 'sfx', name + '.ogg')
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', str(SR), '-ac', '1', '-i', '-', '-c:a', 'libvorbis', '-q:a', '5', p], input=x.astype(np.float32).tobytes(), check=True)
    print(f'sfx  {name:12s} {len(x) / SR:5.2f}s  rms {rms_db(x):6.1f} dB  {os.path.getsize(p)} B')

def varispeed(x, rate):
    """play a loop with a rate that changes over time (rate given per output sample)"""
    ph = np.cumsum(rate) % len(x); i0 = np.floor(ph).astype(int); fr = ph - i0
    return x[i0] * (1 - fr) + x[(i0 + 1) % len(x)] * fr

# petrol motor: rubberduck's machine loop no. 6 (CC0)
gas = xloop(load(os.path.join(SRC, 'loops30', 'machine_06.ogg')), int(0.04 * SR))
save_loop('eng_gas', gas, -16)
# steam: machine loop no. 8 for the beat of the pistons, with a boiler's hiss laid over it
sim = load(os.path.join(VS, 'simmer.wav'))
m8 = xloop(load(os.path.join(SRC, 'loops30', 'machine_08.ogg')), int(0.04 * SR))
st = norm(m8, 1) + 0.35 * tile_to(norm(sim, 1), len(m8))
save_loop('eng_steam', st, -16)
save_loop('simmer', sim, -24)
# hooves: four trotting strides by EZduzziteh (CC0), three galloping ones by AntumDeluge from Alan McKinney's recordings (CC BY 3.0)
save_loop('hoof_trot', load(os.path.join(VS, 'trot_hp.wav')), -23.5)
save_loop('hoof_gallop', load(os.path.join(VS, 'gallop1.wav')), -23.5)
# wheels: mostly the low rumble of a loaded bed, with only a little of the gravel crunch and knocking on top,
# so that under a horse it reads as a cart behind the hooves and not as a drummer
wh = load(os.path.join(VS, 'wheels_e.wav'))
Xw = np.fft.rfft(wh); fw = np.fft.rfftfreq(len(wh), 1 / SR)
low = np.fft.irfft(Xw * (1 / (1 + (fw / 350) ** 4)), len(wh))
save_loop('wheels', norm(low, 1) * 0.8 + norm(wh, 1) * 0.2, -20)

# the motor being cranked into life: the running loop slowed right down, catching twice, then running up
n = int(1.2 * SR); t = np.arange(n) / SR
ss = lambda u: np.clip(u, 0, 1) ** 2 * (3 - 2 * np.clip(u, 0, 1))
rate = 0.28 + 0.62 * ss((t - 0.30) / 0.75)
amp = 0.25 + 0.75 * ss((t - 0.25) / 0.5)
for c in (0.06, 0.18): amp = amp + 0.6 * np.exp(-((t - c) / 0.025) ** 2)
amp *= np.minimum(1, (1.2 - t) / 0.22)
start = varispeed(norm(gas, 1), rate) * amp
k = np.arange(int(0.2 * SR)) / SR
clank = sum(w * np.sin(2 * np.pi * f * k) * np.exp(-k / 0.03) for f, w in ((620, 1), (1430, 0.6), (2210, 0.4)))
start[:len(clank)] += 0.35 * clank
save_sfx('engine_start', start, 0.80)
# steam: a valve let go (bart, CC0)
h = load(os.path.join(SRC, 'hisses', 'steam hisses - Marker #2.wav'))
env = np.convolve(np.abs(h), np.ones(256) / 256, 'same'); s0 = int(np.argmax(env > env.max() * 0.3))
seg = h[s0:s0 + int(0.8 * SR)].copy(); tt = np.arange(len(seg)) / SR
seg *= np.minimum(1, tt / 0.012) * np.minimum(1, (tt[-1] - tt) / 0.4)
save_sfx('steam_start', seg, 0.60)

# the Brimstone's barrels turning: a motor's whine, a dry rattle as the barrels pass, a little air; all on whole cycles of one second
def whirr_loop():
    n = SR; t = np.arange(n) / SR
    rng = np.random.default_rng(31); fq = np.fft.rfftfreq(n, 1 / SR)
    whine = sum(np.sin(2 * np.pi * 120 * k * t + rng.uniform(0, 6)) / k ** 1.3 for k in range(1, 9))
    rattle = np.zeros(n)
    for k in range(40):
        i0 = int(k * SR / 40); L = int(0.004 * SR)
        rattle[i0:i0 + L] += rng.standard_normal(L) * np.exp(-np.arange(L) / (0.0012 * SR)) * rng.uniform(0.6, 1.0)
    rattle = np.fft.irfft(np.fft.rfft(rattle) * (1 / (1 + (2500 / np.maximum(fq, 1)) ** 2)), n)
    air = np.fft.irfft(np.fft.rfft(rng.standard_normal(n)) * np.exp(-((np.log2(np.maximum(fq, 1)) - np.log2(1800)) / 0.9) ** 2), n)
    return 0.7 * norm(whine, 1) + 0.3 * norm(rattle, 1) + 0.1 * norm(air * (0.5 + 0.5 * np.cos(2 * np.pi * 40 * t)), 1)
save_loop('whirr', whirr_loop(), -20)
