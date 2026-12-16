# Build the game's gun sounds from CC0 field recordings.
# usage: sfx_guns.py <ffsl "Prepared SFX Library" dir> <misc dir> <out dir> [name ...]
import sys, os, subprocess, numpy as np
SR = 44100
LIB, MISC, OUT = sys.argv[1], sys.argv[2], sys.argv[3]
ONLY = set(sys.argv[4:])
_cache = {}
def load(path, speed=1.0):
    key = (path, speed)
    if key not in _cache:
        raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', path, '-f', 'f32le', '-ac', '1', '-ar', str(int(round(SR / speed))), '-'], capture_output=True, check=True).stdout
        _cache[key] = np.frombuffer(raw, dtype=np.float32).astype(np.float64)
    return _cache[key]
def cut(path, at, length, speed=1.0, pre=0.0015):
    """a take starting just before the hit nearest to `at` seconds (source time)"""
    x = load(path, speed)
    c = int(at / speed * SR)
    w0, w1 = max(0, c - int(0.08 * SR)), min(len(x), c + int(0.12 * SR))
    win = np.abs(x[w0:w1]); pk = win.max()
    on = w0 + int(np.argmax(win > pk * 0.12))
    s = max(0, on - int(pre * SR))
    seg = x[s:s + int(length * SR)].copy()
    if len(seg) < int(length * SR): seg = np.concatenate([seg, np.zeros(int(length * SR) - len(seg))])
    return seg / (np.abs(seg).max() + 1e-12)
def onepole_hp(x, fc):
    a = np.exp(-2 * np.pi * fc / SR); y = np.empty_like(x); px = py = 0.0
    for i, v in enumerate(x): py = a * (py + v - px); px = v; y[i] = py
    return y
def onepole_lp(x, fc):
    a = 1 - np.exp(-2 * np.pi * fc / SR); y = np.empty_like(x); s = 0.0
    for i, v in enumerate(x): s += a * (v - s); y[i] = s
    return y
def fade(x, tail, head=0.0007):
    n = len(x); y = x.copy()
    h = int(head * SR); y[:h] *= np.linspace(0, 1, h)
    t = int(tail * n); y[n - t:] *= np.cos(np.linspace(0, np.pi / 2, t)) ** 2
    return y
def place(dst, src, at, gain):
    i = int(at * SR); n = min(len(src), len(dst) - i)
    if n > 0: dst[i:i + n] += src[:n] * gain
def finish(x, drive, peak, tail=0.4, hp=45, lp=None):
    x = onepole_hp(x, hp)
    if lp: x = onepole_lp(x, lp)
    x = x / (np.abs(x).max() + 1e-12)
    if drive > 0: x = np.tanh(x * drive) / np.tanh(drive)
    x = fade(x, tail)
    return x / (np.abs(x).max() + 1e-12) * peak
def save(name, x):
    if ONLY and name not in ONLY: return
    os.makedirs(OUT, exist_ok=True)
    p = os.path.join(OUT, name + '.ogg')
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', str(SR), '-ac', '1', '-i', '-', '-c:a', 'libvorbis', '-q:a', '5', p], input=x.astype(np.float32).tobytes(), check=True)
    rms = np.sqrt(np.mean(x ** 2)); print(f'{name:14s} {len(x) / SR:5.2f}s  peak {np.abs(x).max():.2f}  rms {20 * np.log10(rms + 1e-9):6.1f} dB  {os.path.getsize(p):6d} B')
def F(d, f): return os.path.join(LIB, d, f)
def M(f): return os.path.join(MISC, f)

def shot(name, length, layers, drive=4.5, decay=0.16, peak=0.86, extra=(), hp=45, lp=None, thump=0.0):
    """layers: (path, hit time, gain, speed); extra: (array, at, gain) mechanical sounds laid over the tail.
    The takes are squashed hard so the echo comes up under the crack, then given one clean decay."""
    if ONLY and name not in ONLY: return
    n = int(length * SR); x = np.zeros(n); t = np.arange(n) / SR
    for path, at, gain, speed in layers: place(x, cut(path, at, length, speed), 0, gain)
    x = onepole_hp(x, hp)
    if lp: x = onepole_lp(x, lp)
    x = x / (np.abs(x).max() + 1e-12)
    x = np.tanh(x * drive) / np.tanh(drive)
    x = x * (0.25 + 0.75 * np.exp(-t / decay))
    if thump > 0:
        f = 58 + 60 * np.exp(-t / 0.03)
        x = x + thump * np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t / 0.07)
    x = fade(x, 0.35)
    x = x / (np.abs(x).max() + 1e-12)
    for arr, at, gain in extra: place(x, arr, at, gain)
    x = x / (np.abs(x).max() + 1e-12) * peak
    save(name, x)

def click(path, at, length, speed=1.0, tail=0.5):
    return fade(cut(path, at, length, speed, pre=0.001), tail)

# ---- mechanical bits
CLK = M('equipmentclicks.wav'); C3 = M('equipment_clicks3.wav'); HRL = M('reload.wav'); PUMP = M('shotguncock_0.wav')
lever = np.zeros(int(0.36 * SR)); place(lever, click(C3, 7.234, 0.14), 0, 0.8); place(lever, click(C3, 7.987, 0.12), 0.15, 1.0)
bolt = np.zeros(int(0.50 * SR)); place(bolt, click(C3, 20.85, 0.20), 0, 0.8); place(bolt, click(C3, 21.30, 0.20), 0.22, 1.0)
pump = click(PUMP, 0.050, 0.40, 1.0, 0.35)

# ---- revolvers
shot('shot_light', 0.55, [(F('Smith & Wesson 642', 'V_22P.wav'), 0.668, 1.0, 1.0), (F('Smith & Wesson 642', 'V_27P.wav'), 0.803, 0.5, 1.04)], drive=3.0, decay=0.11, peak=0.74)
shot('shot_mid', 0.62, [(F('1911', 'A_34P.wav'), 1.541, 1.0, 1.0), (F('Smith & Wesson 642', 'V_27P.wav'), 6.216, 0.6, 0.92)], drive=4.0, decay=0.14, peak=0.80)
shot('shot_mid2', 0.60, [(F('Smith & Wesson 642', 'V_22P.wav'), 5.502, 1.0, 0.90), (F('1911', 'A_42P.wav'), 0.938, 0.6, 1.04)], drive=4.0, decay=0.13, peak=0.80)
shot('shot_heavy', 0.75, [(F('1911', 'A_34P.wav'), 6.655, 1.0, 0.86), (F('Savage 10 .300 Blackout', 'T_17P.wav'), 0.858, 0.7, 1.0)], drive=5.0, decay=0.18, peak=0.86, thump=0.25)
shot('shot_gold', 0.90, [(F('1911', 'A_34P.wav'), 1.541, 1.0, 0.80), (F('Savage 10 .300 Blackout', 'T_17P.wav'), 4.255, 0.8, 0.9), (F('Marlin 336', 'I_17P.wav'), 0.599, 0.5, 1.0)], drive=5.5, decay=0.24, peak=0.88, thump=0.3)
# ---- self-loaders and the Gatling: short, so they can stack
shot('shot_smg', 0.36, [(F('Bersa', 'F_41P.wav'), 0.434, 1.0, 1.0), (F('Walther PPQ', 'X_39P.wav'), 1.407, 0.6, 1.0)], drive=3.5, decay=0.09, peak=0.74)
shot('shot_gatling', 0.34, [(F('Carl Gustav M45', 'G_20P.wav'), 0.344, 1.0, 0.85), (F('Marlin 336', 'I_22P.wav'), 0.738, 0.5, 1.0)], drive=4.5, decay=0.09, peak=0.78, thump=0.15)
# ---- rifles
shot('shot_light2', 0.55, [(F('Ruger Mark III', 'R_30P.wav'), 0.454, 1.0, 1.0), (F('Ruger Single Six', 'S_11P.wav'), 4.909, 0.6, 1.0)], drive=3.0, decay=0.12, peak=0.74)
shot('shot_lever', 0.85, [(F('Model 1894', 'L_17P.wav'), 0.594, 1.0, 1.0), (F('Model 1894', 'L_23P.wav'), 0.569, 0.5, 1.0)], drive=4.5, decay=0.20, peak=0.84, extra=[(lever, 0.36, 0.16)])
shot('shot_bolt', 1.00, [(F('1917', 'B_16P.wav'), 0.604, 1.0, 1.0), (F('1917', 'B_24P.wav'), 1.307, 0.55, 1.0)], drive=5.5, decay=0.26, peak=0.88, extra=[(bolt, 0.46, 0.14)], thump=0.2)
shot('shot_sniper', 1.15, [(F('Mosin Nagant', 'M_26P.wav'), 1.137, 1.0, 0.94), (F('Tikka', 'W_29P.wav'), 0.574, 0.5, 1.0)], drive=5.5, decay=0.34, peak=0.88, thump=0.2)
shot('cannon', 1.30, [(F('Tikka', 'W_24P.wav'), 0.753, 1.0, 0.74), (F('Arisaka', 'E_25P.wav'), 0.524, 0.9, 0.80), (F('Model 12', 'K_17P.wav'), 0.903, 0.5, 0.8)], drive=7.0, decay=0.40, peak=0.90, thump=0.45)
# ---- shotguns
shot('shotgun', 0.80, [(F('Mossberg', 'N_26P.wav'), 0.783, 1.0, 1.0), (F('Mossberg', 'N_30P.wav'), 1.696, 0.6, 1.0)], drive=5.5, decay=0.20, peak=0.86, thump=0.3)
shot('shotgun_dbl', 0.90, [(F('CD', 'H_16P.wav'), 0.604, 1.0, 0.92), (F('Nova', 'O_21P.wav'), 0.429, 0.6, 0.9)], drive=6.0, decay=0.24, peak=0.88, thump=0.35)
shot('shotgun2', 0.84, [(F('Model 12', 'K_17P.wav'), 7.054, 1.0, 1.0), (F('Model 12', 'K_22P.wav'), 0.838, 0.6, 1.0)], drive=5.5, decay=0.20, peak=0.86, extra=[(pump, 0.30, 0.22)], thump=0.3)
# ---- gunfire some way off: thinner, more echo than crack
shot('shot_enemy', 0.65, [(F('Marlin 336', 'I_17P.wav'), 6.844, 1.0, 1.0)], drive=3.0, decay=0.22, peak=0.70, lp=5200)

# ---- 1.2.0: more guns
shot('shot_tiny', 0.42, [(F('Ruger Single Six', 'S_14P.wav'), 0.663, 1.0, 1.0), (F('Bersa', 'F_47P.wav'), 0.329, 0.6, 1.06)], drive=3.0, decay=0.08, peak=0.72)
shot('shot_navy', 0.58, [(F('Smith & Wesson 642', 'V_22P.wav'), 5.502, 1.0, 1.0), (F('Bersa', 'F_41P.wav'), 4.804, 0.6, 0.96)], drive=3.8, decay=0.13, peak=0.78)
shot('shot_dragoon', 0.80, [(F('1911', 'A_34P.wav'), 6.655, 1.0, 0.78), (F('Mossberg', 'N_30P.wav'), 1.696, 0.5, 0.9)], drive=5.5, decay=0.20, peak=0.88, thump=0.35)
shot('shot_handcannon', 0.90, [(F('CD', 'H_21P.wav'), 0.464, 1.0, 0.9), (F('1911', 'A_34P.wav'), 1.541, 0.8, 0.75)], drive=6.5, decay=0.24, peak=0.90, thump=0.45)
shot('shot_twin', 0.46, [(F('1911', 'A_42P.wav'), 4.999, 1.0, 1.0), (F('Smith & Wesson 642', 'V_22P.wav'), 0.668, 0.7, 0.96)], drive=4.0, decay=0.10, peak=0.78)
shot('shot_luger', 0.40, [(F('Walther PPQ', 'X_31P.wav'), 5.238, 1.0, 1.0), (F('Walther PPQ', 'X_39P.wav'), 6.440, 0.6, 1.0)], drive=3.6, decay=0.09, peak=0.76)
shot('shot_carbine', 0.78, [(F('Marlin 336', 'I_17P.wav'), 0.599, 1.0, 1.0), (F('Marlin 336', 'I_22P.wav'), 6.999, 0.5, 1.0)], drive=4.5, decay=0.18, peak=0.84, extra=[(lever, 0.33, 0.15)])
shot('shot_henry', 0.82, [(F('Model 1894', 'L_17P.wav'), 4.360, 1.0, 1.05), (F('Model 1894', 'L_23P.wav'), 4.121, 0.5, 1.05)], drive=4.5, decay=0.19, peak=0.84, extra=[(lever, 0.34, 0.15)])
shot('shot_single', 0.95, [(F('Arisaka', 'E_18P.wav'), 4.485, 1.0, 0.92), (F('Mosin Nagant', 'M_21P.wav'), 1.033, 0.6, 0.9)], drive=5.5, decay=0.28, peak=0.88, thump=0.25)
shot('shot_sharps', 1.10, [(F('Tikka', 'W_24P.wav'), 5.373, 1.0, 0.88), (F('Savage 10 .300 Blackout', 'T_27P.wav'), 0.948, 0.6, 0.85)], drive=6.0, decay=0.34, peak=0.90, thump=0.35)
shot('shot_auto', 0.60, [(F('SKS', 'U_19P.wav'), 2.614, 1.0, 1.0), (F('SKS', 'U_14P.wav'), 3.577, 0.6, 1.0)], drive=5.0, decay=0.14, peak=0.84, thump=0.15)
shot('shot_elephant', 1.40, [(F('Tikka', 'W_24P.wav'), 0.753, 1.0, 0.62), (F('Arisaka', 'E_25P.wav'), 4.026, 0.9, 0.66), (F('Model 12', 'K_17P.wav'), 7.054, 0.6, 0.7)], drive=7.5, decay=0.46, peak=0.92, thump=0.55)
shot('shot_mg', 0.32, [(F('AK-47', 'C_31P.wav'), 4.415, 1.0, 0.9), (F('AK-47', 'C_28P.wav'), 3.253, 0.6, 0.9)], drive=4.5, decay=0.085, peak=0.78, thump=0.12)
shot('shotgun_lever', 0.86, [(F('CD', 'H_21P.wav'), 3.073, 1.0, 1.0), (F('Nova', 'O_17P.wav'), 0.693, 0.8, 1.0)], drive=5.5, decay=0.20, peak=0.86, extra=[(lever, 0.34, 0.16)], thump=0.3)
shot('shotgun_auto', 0.62, [(F('Nova', 'O_17P.wav'), 3.707, 1.0, 1.0), (F('Nova', 'O_21P.wav'), 3.462, 0.6, 1.0)], drive=5.5, decay=0.15, peak=0.84, thump=0.25)
shot('shotgun_big', 1.15, [(F('Model 12', 'K_17P.wav'), 0.903, 1.0, 0.72), (F('Mossberg', 'N_26P.wav'), 4.570, 0.8, 0.75)], drive=7.0, decay=0.36, peak=0.92, thump=0.5)


# ---- 1.7.0: the full-auto guns. Short takes, so a burst stacks into a rattle instead of a smear.
shot('shot_machpistol', 0.30, [(F('PPSh', 'P_30P.wav'), 4.389, 1.0, 1.08), (F('Ruger Mark III', 'R_30P.wav'), 0.454, 0.5, 1.05)], drive=3.5, decay=0.065, peak=0.74)
shot('shot_drum', 0.36, [(F('PPSh', 'P_16P.wav'), 5.258, 1.0, 0.90), (F('Carl Gustav M45', 'G_31P.wav'), 3.503, 0.6, 0.95)], drive=4.0, decay=0.085, peak=0.78, thump=0.12)
shot('shot_lmg', 0.40, [(F('AR-15', 'D_32P.wav'), 0.711, 1.0, 0.90), (F('AR-15', 'D_24P.wav'), 0.584, 0.6, 0.90)], drive=4.5, decay=0.10, peak=0.80, thump=0.15)
shot('shot_maxim', 0.42, [(F('Mosin Nagant', 'M_26P.wav'), 6.121, 1.0, 0.85), (F('AK-47', 'C_28P.wav'), 6.023, 0.6, 0.85)], drive=5.0, decay=0.10, peak=0.82, thump=0.25)
shot('shotgun_drum', 0.55, [(F('Nova', 'O_21P.wav'), 3.468, 1.0, 0.95), (F('Mossberg', 'N_30P.wav'), 4.963, 0.6, 1.0)], drive=5.5, decay=0.13, peak=0.84, thump=0.25)

# ---- dynamite: big shots slowed right down so the crack becomes a boom and the echo a rumble
shot('exp_big', 1.70, [(F('Tikka', 'W_24P.wav'), 0.753, 1.0, 0.40), (F('Arisaka', 'E_25P.wav'), 0.524, 0.9, 0.50), (F('Model 12', 'K_17P.wav'), 0.903, 0.7, 0.45), (F('Mossberg', 'N_26P.wav'), 0.783, 0.5, 0.55)], drive=8.0, decay=0.50, peak=0.92, thump=0.6, hp=28)

# ---- handling
def one(name, parts, length, peak, hp=150, tail=0.35):
    if ONLY and name not in ONLY: return
    x = np.zeros(int(length * SR))
    for arr, at, gain in parts: place(x, arr, at, gain)
    save(name, finish(x, 0, peak, tail, hp=hp))
one('noammo', [(click(CLK, 1.137, 0.12), 0, 1.0)], 0.13, 0.50, hp=200, tail=0.5)
one('reload', [(click(HRL, 0.604, 0.20), 0, 0.9), (click(C3, 1.482, 0.22), 0.20, 0.7)], 0.44, 0.55)
one('cock', [(click(HRL, 1.038, 0.30), 0, 1.0)], 0.32, 0.55, tail=0.4)
if not ONLY or 'wall' in ONLY:
    # a bullet smacking into a plank wall: a dry wooden knock (a real click, see sfx_impacts.py) over the dulled crack of a small pistol
    x = load(M('../made/wall_knock.wav'))
    save('wall', x / np.abs(x).max() * 0.72)
