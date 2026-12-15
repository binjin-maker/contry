"""Cut, level and encode the soundtrack from the cue sheet.
usage: build_music.py <outdir> <quality> [id ...]
Writes <outdir>/<id>.ogg and <outdir>/report.json
"""
import sys, os, json, subprocess, re, tempfile
import numpy as np
from scipy.ndimage import minimum_filter1d, uniform_filter1d

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sheet

SR = 44100


def decode(path):
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', path, '-ac', '2', '-ar', str(SR), '-f', 'f32le', '-'], capture_output=True).stdout
    return np.frombuffer(raw, dtype=np.float32).reshape(-1, 2).copy()


def rms_db(x, win):
    n = len(x) // win
    if n == 0:
        return np.array([-120.0])
    e = (x[:n * win].reshape(n, win, 2) ** 2).mean((1, 2))
    return 10 * np.log10(e + 1e-12)


def trim_silence(x, lead=True, tail=True, thr=-55.0):
    win = SR // 20
    db = rms_db(x, win)
    act = np.where(db > thr)[0]
    if len(act) == 0:
        return x
    a = max(0, act[0] * win - int(0.03 * SR)) if lead else 0
    b = min(len(x), (act[-1] + 1) * win + int(0.30 * SR)) if tail else len(x)
    return x[a:b]


def quiet_point(x, t, span):
    """centre (s) of the quietest 0.4 s window within t +- span"""
    win = int(0.1 * SR)
    a = max(0, int((t - span) * SR))
    b = min(len(x), int((t + span) * SR))
    if b - a < win * 8:
        return t
    db = rms_db(x[a:b], win)
    k = np.convolve(db, np.ones(4) / 4, mode='valid')
    i = int(np.argmin(k))
    return (a + (i + 2) * win) / SR


def limit(x, ceil, circular):
    """Look-ahead peak limiter that keeps every sample in place (and wraps round for loops)."""
    pk = np.abs(x).max(1)
    need = np.minimum(1.0, ceil / np.maximum(pk, 1e-9))
    if need.min() >= 1.0:
        return x, 0.0
    w = int(0.05 * SR)
    mode = 'wrap' if circular else 'nearest'
    g = minimum_filter1d(need, size=2 * w + 1, mode=mode)
    g = uniform_filter1d(g, size=w, mode=mode)
    return x * g[:, None].astype(np.float32), float(-20 * np.log10(g.min()))


def write_wav(path, x):
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', str(SR), '-ac', '2', '-i', '-', '-c:a', 'pcm_s24le', path], input=x.astype(np.float32).tobytes(), check=True)


def lufs(path):
    r = subprocess.run(['ffmpeg', '-hide_banner', '-nostats', '-i', path, '-af', 'ebur128=peak=true', '-f', 'null', '-'], capture_output=True, text=True).stderr
    s = r[r.rfind('Summary:'):]
    i = re.search(r'I:\s*(-?[\d.]+) LUFS', s)
    p = re.search(r'Peak:\s*(-?[\d.]+) dBFS', s)
    lra = re.search(r'LRA:\s*(-?[\d.]+) LU', s)
    return float(i.group(1)), float(p.group(1)) if p else 0.0, float(lra.group(1)) if lra else 0.0


def build(tid, src, title, credit, o, outdir, q, tmp):
    x = decode(src)
    full = len(x) / SR
    loop = o.get('loop', False)
    note = ''
    if loop:
        if o.get('pad_to'):
            # an mp3 loop comes back a frame short: restore the exact bar count so the wrap stays in time
            n = int(round(o['pad_to'] * SR))
            x = np.concatenate([x, np.zeros((max(0, n - len(x)), 2), dtype=np.float32)])[:n]
    else:
        start = o.get('start', 0.0)
        ln = o.get('len')
        snap = o.get('snap', 5.0)
        fout = o.get('fout', 3.5)
        fin = o.get('fin', 0.0)
        if start == 0:
            lead0 = len(x)
            x = trim_silence(x, tail=False)
            lead0 -= len(x)
        x = trim_silence(x, lead=False)
        nat = len(x) / SR
        a = start
        if start > 0 and fin <= 0:
            fin = 0.05
        if ln is None or a + ln > nat - 14:
            b = nat
            natural = True
            note = 'to natural end'
        else:
            b = a + ln
            natural = False
            if snap > 0:
                b = quiet_point(x, b, snap)
                note = f'cut at {b:.1f}s'
        y = x[int(a * SR):int(b * SR)].copy()
        if fin > 0:
            n = min(len(y), int(fin * SR))
            y[:n] *= (0.5 - 0.5 * np.cos(np.linspace(0, np.pi, n)))[:, None]
        else:
            n = min(len(y), int(0.006 * SR))
            y[:n] *= np.linspace(0, 1, n)[:, None]
        f = o.get('endfade', 0.35) if natural else fout
        n = min(len(y), int(f * SR))
        y[-n:] *= (0.5 + 0.5 * np.cos(np.linspace(0, np.pi, n)))[:, None]
        x = y
    if o.get('mono'):
        x = np.repeat(x.mean(1, keepdims=True), 2, axis=1)  # measured as it will be heard: the same signal on both speakers
    wav = os.path.join(tmp, tid + '.wav')
    write_wav(wav, x)
    I, peak, lra = lufs(wav)
    tgt = o.get('lufs', -18.0)
    gain = tgt - I
    red = 0.0
    for _ in range(3):  # limiting takes a little loudness back, so nudge the gain until the target is met
        y, red = limit(x * 10 ** (gain / 20), 0.794, loop)
        write_wav(wav, y)
        I1, _, _ = lufs(wav)
        if abs(tgt - I1) < 0.15:
            break
        gain += tgt - I1
    af = 'anull'
    out = os.path.join(outdir, tid + '.ogg')
    ac = '1' if o.get('mono') else '2'
    qq = o.get('q', q)
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', wav, '-af', af, '-ac', ac, '-ar', str(SR), '-map_metadata', '-1', '-c:a', 'libvorbis', '-q:a', str(qq), out], check=True)
    os.remove(wav)
    dur = len(x) / SR
    chk = os.path.join(tmp, tid + '_chk.wav')
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', out, '-ac', '2', chk], check=True)  # decode as the game will play it
    I2, peak2, _ = lufs(chk)
    os.remove(chk)
    size = os.path.getsize(out)
    trim = max(0.5, min(1.4, 10 ** ((tgt - I2) / 20)))
    return dict(id=tid, title=title, artist=credit[0], license=credit[1], url=credit[2], dur=round(dur, 2), src_dur=round(full, 1), loop=loop, lufs_in=I, lufs=I2, peak=peak2, lra=lra, gain=round(gain, 1), limited=round(red, 1), bytes=size, kbps=round(size * 8 / dur / 1000), note=note, mono=bool(o.get('mono')), target=tgt, trim=round(trim, 3))


def main():
    outdir, q = sys.argv[1], float(sys.argv[2])
    only = set(sys.argv[3:])
    os.makedirs(outdir, exist_ok=True)
    rp = os.path.join(outdir, 'report.json')
    rep = json.load(open(rp)) if os.path.exists(rp) else {}
    with tempfile.TemporaryDirectory() as tmp:
        for tid, src, title, credit, o in sheet.T:
            if only and tid not in only:
                continue
            r = build(tid, src, title, credit, o, outdir, q, tmp)
            rep[tid] = r
            print(f"{tid:9s} {r['dur']:6.1f}s {r['kbps']:4d}kbps {r['bytes'] / 1e6:5.2f}MB  in {r['lufs_in']:6.1f} -> {r['lufs']:6.1f} LUFS pk {r['peak']:5.1f} g{r['gain']:+5.1f} lim{r['limited']:4.1f} x{r['trim']:.2f} {'LOOP' if r['loop'] else '    '} {r['note']}  | {title} - {credit[0]}")
            json.dump(rep, open(rp, 'w'), indent=1)
    ids = [t[0] for t in sheet.T]
    tot = sum(rep[i]['bytes'] for i in ids if i in rep)
    sec = sum(rep[i]['dur'] for i in ids if i in rep)
    print(f"TOTAL {len([i for i in ids if i in rep])} tracks, {sec / 60:.1f} min, {tot / 1e6:.2f} MB")


main()
