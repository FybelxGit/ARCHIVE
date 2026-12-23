# Drums, bass and mix for the preview; every recording in it is ARCHIVE itself.   python3 film_mix.py archive.wav mix.wav
import sys, math, wave, numpy as np
from scipy.signal import butter, sosfilt, sosfiltfilt
SR = 48000; STEP = 60 / 140 / 4; BAR = 16 * STEP; rng = np.random.default_rng(4)
def rd(p): w = wave.open(p); b = np.frombuffer(w.readframes(w.getnframes()), np.uint8).reshape(-1, 3).astype(np.int32); v = b[:, 0] | (b[:, 1] << 8) | (b[:, 2] << 16); return (np.where(v & 0x800000, v - (1 << 24), v) / 8388608.).reshape(-1, 2)
f = lambda x, c, t, o=2: sosfilt(butter(o, c, t, fs=SR, output='sos'), x, axis=0)
T = lambda d: np.arange(int(d * SR)) / SR
def kick(): t = T(.26); q = 48 + 150 * np.exp(-t * 48) + 700 * np.exp(-t * 420); return np.tanh(2.1 * np.sin(2 * np.pi * np.cumsum(q) / SR) * np.exp(-t * 15)) * .9
def clap(): t = T(.34); e = sum(np.where(t >= d, np.exp(-(t - d) * k), 0) for d, k in ((0, 190), (.010, 190), (.021, 24))); return f(rng.standard_normal(len(t)), [900, 6500], 'band') * e * .62 + np.sin(2 * np.pi * (190 + 60 * np.exp(-t * 60)) * t) * np.exp(-t * 32) * .28
def hat(d, op=0): t = T(d); m = sum(np.sign(np.sin(2 * np.pi * q * t + i)) for i, q in enumerate((3170, 4210, 5330, 6470, 7910, 9340))); return f(m * .12 + rng.standard_normal(len(t)) * .55, 7600, 'high', 4) * np.exp(-t * (11 if op else 75)) * .5
def sub(n, d): t = T(d + .05); q = 440 * 2 ** ((n - 69) / 12) * (1 + 1.2 * np.exp(-t * 60)); e = np.minimum(1, t / .003) * np.exp(-t * 1.1) * np.clip((d + .05 - t) / .05, 0, 1); return np.tanh(2.0 * np.sin(2 * np.pi * np.cumsum(q) / SR) * e) * .8
def crash(): t = T(2.6); return f(rng.standard_normal(len(t)), 5200, 'high') * np.exp(-t * 1.9) * .32
A = rd(sys.argv[1]); N = len(A); D = np.zeros((N, 2)); duck = np.ones(N); K, C, H, O, X = kick(), clap(), hat(.09), hat(.42, 1), crash()
def put(x, bar, st, g, pan=0.): i = int((bar * 16 + st) * STEP * SR); x = x[:max(0, N - i)]; D[i:i + len(x), 0] += x * g * math.sqrt(1 - pan); D[i:i + len(x), 1] += x * g * math.sqrt(1 + pan)
def k(bar, st, g=1.): put(K, bar, st, .78 * g); i = int((bar * 16 + st) * STEP * SR); n = int(.2 * SR); m = min(n, N - i); duck[i:i + m] = np.minimum(duck[i:i + m], (1 - .55 * np.exp(-np.arange(n) / (.055 * SR)))[:m])
# F# minor; the roots are the chords of No. 0417, one per two bars, handed over by the film's reader
ROOT = [int(x) for x in sys.argv[3].split(",")]
for bar in range(9, 25):
    full = bar >= 17; odd = bar % 2; c = ((bar - 9) // 2) % 4 if not full else None
    if bar == 16 or bar == 24: k(bar, 0)
    else: [k(bar, s) for s in ([0, 6, 10] if not odd else [0, 7, 13]) if full or s in (0, 10, 7)]
    if bar not in (16,): put(C, bar, 8, .72 if full else .5)
    for s in range(0, 16, 2): put(H, bar, s, (.34 if s % 4 else .44) * (1 if full else .6), -.18)
    if full and bar % 4 in (0, 2): [put(H, bar, 12 + .5 * i, .18 + .03 * i, .25) for i in range(8)]
    if full: put(O, bar, 14 if odd else 6, .24, .2)
    if not full:
        put(sub(ROOT[c], 14 * STEP if not odd else 7 * STEP), bar, 0, .62)
        if odd: put(sub(ROOT[c], 5 * STEP), bar, 10, .55)
# under the chops: the root of the piece that sounds
P = {36: 0, 38: 2, 39: 3, 40: 0, 42: 2, 43: 3, 45: 1, 47: 3, 49: 1, 51: 3}
for two in range(4):
    o = 4 if two % 2 else 0; h = [(0, 6, 36 + o), (6, 6, 38 + o), (12, 4, 36 + o), (16, 6, 45 + o), (22, 4, 39 + o), (26, 6, 47 + o)] if two < 3 else [(0, 6, 36), (6, 6, 42), (12, 4, 39), (16, 8, 43), (24, 8, 51)]
    for st, ln, n in h: put(sub(ROOT[P.get(n, 0)], ln * STEP), 17 + two * 2, st, .74)
for b, g in ((9, .4), (17, .8), (25, .5)): put(X, b, 0, g); r = X[::-1][-int(BAR * SR):] * .6 * g; i = int(b * BAR * SR); D[i - len(r):i] += r[:, None]
drums = np.zeros(N, bool); a = f(A, 140, 'high'); low = np.where((np.arange(N) > 9 * BAR * SR) & (np.arange(N) < 25 * BAR * SR), 1., 0.); low = np.convolve(low, np.ones(2400) / 2400, 'same')[:, None]
M = (a * low * 1.45 + A * (1 - low) * 2.15) * duck[:, None] + D * .62; M = np.where(np.abs(M) > .6, np.sign(M) * (.6 + .36 * np.tanh((np.abs(M) - .6) / .36)), M); e = int(32.2 * BAR * SR); M[e:] *= np.linspace(1, 0, N - e)[:, None] ** 1.5; M *= .89 / np.abs(M).max()
w = wave.open(sys.argv[2], "wb"); w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR); w.writeframes((M * 32767).astype(np.int16).tobytes()); w.close()
print("rms", [round(20 * np.log10(np.sqrt((M[int(a * BAR * SR):int(b * BAR * SR)] ** 2).mean()) + 1e-9), 1) for a, b in ((1, 5), (5, 9), (9, 13), (13, 17), (17, 21), (21, 25), (25, 29), (29, 32))])
