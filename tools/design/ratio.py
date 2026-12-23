# ARCHIVE, second round: engraving + golden rectangle, by night (black metal) and by day (silver).   python3 ratio.py A|B|C night|day out.jpg
import sys
from orna import *
PHI = (1 + 5 ** .5) / 2; ROM = "I II III IV V VI VII VIII".split()
class Look:
    def __init__(s, day): s.day = day; s.ink = (.07, .075, .095) if day else (.955, .965, 1.0)
class P2(Page):
    def __init__(s, img, k): super().__init__(img); s.k = k; s.day = k.day
    def ink(s, a=1.0): s.c.set_source_rgba(*s.k.ink, a)
    def t(s, t, x, y, z=15, al="l", a=1.0): return s.ital(t, x, y, z, al, s.k.ink, min(1, a * (1.12 if s.day else 1)))
    def l(s, t, x, y, z=9.5, al="c", a=1.0): return s.lab(t, x, y, al, z, s.k.ink, a)
    def n(s, x0, y0, x1, y1, w, a=1.0): s.ink(a); needle(s.c, x0, y0, x1, y1, w)
    def ln(s, *q, w=.8, a=1.0): s.line(*q, w=w, col=s.k.ink, alpha=a)
    def glow(s, v, col=(.8, .9, 1)): s.mul(1 - np.clip(v, 0, 1) * .42) if s.day else s.add(v, col)
    def fringe(s, x, y, r, seed, a=1.0):
        """a circle printed out of register"""
        d = np.hypot(X - x, Y - y) - r - .6 * noise(40, seed); gr = .55 + .2 * noise(.7, 9); o, i = gauss(d - .9, 1.1) * gr * a, gauss(d + .9, 1.1) * gr * a
        if s.day: s.over(np.clip(o * 1.15, 0, 1), (.80, .24, .10)); s.over(np.clip(i * 1.15, 0, 1), (.16, .16, .62)); s.mul(1 - gauss(d + 6, 10) * .10)
        else: s.add(o, (1.0, .42, .26)); s.add(i, (.36, .40, 1.0)); s.add(gauss(d + 5, 9) * .10, (.5, .6, 1))
def curtains():
    st = cv2.resize(noise(16, 3, 40, PW) * .6 + noise(60, 4, 40, PW) * .8 + noise(5, 5, 40, PW) * .25, (PW, PH)); return st
def ground(k, a=560, b=1010):
    st = curtains(); L = smooth(-.7, 2.0, st + 1.1 * gauss(X - a, 300) + .7 * gauss(X - b, 170) - .2) * smooth(900, 60, Y + 115 * noise(230, 6)); B = brushed(5); gr = noise(.7, 9)
    if k.day: g = .80 + .020 * B - .27 * L ** 1.3 + .05 * smooth(.2, 1.6, -st) + .020 * gr + .012 * noise(160, 7)
    else: g = .035 + .011 * B + .44 * L ** 1.3; g = g + (.022 + .10 * np.sqrt(np.clip(g, 0, 1))) * gr * .5
    return g.astype(np.float32), L
def engrave(k, g, mk, v, inside, whole, lum, depth=1.0):
    """cut an ornament into the ground. inside: hammered field, whole: 1 where time has not eaten it, lum: light on the relief"""
    far = cv2.resize(cv2.GaussianBlur(cv2.resize(inside.astype(np.float32), (PW // 8, PH // 8), interpolation=cv2.INTER_AREA), (0, 0), 9), (PW, PH)); cells = noise(3.0, 11) + .5 * noise(1.5, 12); h = height(mk, 3.4) - v * mk * 2.4 + cells * .85 * inside * (1 - mk) * (.45 + .55 * whole); e, t = shine(h, soft=.75); sh = cv2.GaussianBlur(mk, (0, 0), 5); sh = np.clip(np.roll(sh, (5, 4), (0, 1)) - mk, 0, 1); tint = None
    if k.day:
        fld = inside * (1 - mk); g = (g + (.80 - g) * np.clip(far * 1.2, 0, 1) * .75) * (1 - .05 * fld) + fld * (.20 * np.clip(t, -1, .5)); g = g * (1 - mk) + mk * (.54 + .46 * np.clip(t, -.95, .9)); g += e * mk * .30; g *= 1 - .55 * sh
        rim = np.clip(cv2.dilate(mk.astype(np.float32), np.ones((3, 3))) - mk, 0, 1); g *= 1 - .55 * rim
    else: g = (.030 + (g - .030) * (1 - .93 * np.clip(far * 1.35, 0, 1))) * (1 - .5 * sh); g = g * (1 - mk * .6) + mk * lum * (.13 + .34 * np.clip(t, 0, 1)) + e * lum * (mk * 1.65 + inside * .40 * (1 - mk) * (.55 + .45 * whole))
    return g, e * mk
def paint(k, g, em):
    if k.day: img = color(g, (.055, .055, .085), (.965, .972, .985)); return img
    return color(g, (.004, .006, .013), (.93, .95, 1.0)) + (em * (.5 + .5 * np.sin(X * .006 + Y * .004)))[..., None] * np.array([.10, .0, .08], np.float32)
def stemfill(c, q, an, wd): c.new_path(); [c.line_to(q[i, 0] - math.sin(an[i]) * wd[i], q[i, 1] + math.cos(an[i]) * wd[i]) for i in range(len(q))]; [c.line_to(q[i, 0] + math.sin(an[i]) * wd[i], q[i, 1] - math.cos(an[i]) * wd[i]) for i in reversed(range(len(q)))]; c.close_path(); c.fill()
def growth(seed, q, env, fl, w=4.2, tries=16000, Lmax=300, taper=None, block=None):
    """the fullest of several plants"""
    best = None
    for k in range(14):
        z = plant(seed + 100 * k, q, env, fl, w, tries, Lmax, taper, block); i = np.linspace(0, len(q) - 1, 9).astype(int); d = []
        for a, b in zip(i[:-1], i[1:]):
            for sg in (1, -1): m = (a + b) // 2; cx = q[m, 0] - math.sin(z[2][m]) * sg * env[m] * .5; cy = q[m, 1] + math.cos(z[2][m]) * sg * env[m] * .5; r = int(env[m] * .45); u = z[0].occ[max(0, int(cy) - r):int(cy) + r, max(0, int(cx) - r):int(cx) + r]; d.append(u.mean() if u.size else 0)
        v = np.mean(d) + 1.2 * np.percentile(d, 12)
        if best is None or v > best[0]: best = (v, z)
    o, reg, an, s, U = best[1]; return finish(o, reg, U, q, an, s, fl, w, taper)
def plant(seed, q, env, fl, w, tries, Lmax, taper, block):
    """ornament along the path q, inside a sleeve of half width env[i]"""
    d = np.gradient(q, axis=0); an = np.unwrap(np.arctan2(d[:, 1], d[:, 0])); o = Ornament(seed); o.t.append((q, an, w * 1.8, 2)); cv2.polylines(o.occ, [np.round(q).astype(np.int32)], False, 1, 8); reg = np.zeros((H, W), np.uint8); U = np.zeros((H, W), np.float32); s = np.linspace(0, 1, len(q))
    for i in range(0, len(q), 2): cv2.circle(reg, tuple(int(z) for z in np.round(q[i])), int(env[i]), 1, -1)
    for i in reversed(range(0, len(q), 4)): cv2.circle(U, tuple(int(z) for z in np.round(q[i])), int(env[i] * 1.25 + 8), float(s[i]), -1)
    if block is not None: reg[block] = 0
    for x, y, r in fl: cv2.circle(o.occ, (int(x), int(y)), int(r) + 3, 1, -1)
    o.grow(reg.astype(np.float32), tries // 2, Lmax, 17, .05, .050, c=(1.5, 2.3), full=.5); return o, reg, an, s, U
def finish(o, reg, U, q, an, s, fl, w, taper):
    wd = w * (np.sin(np.pi * s) ** .35 if taper is None else taper(s))
    def body(c): o.t[0] = (q, an, 0, 1); o.draw(c); o.t[0] = (q, an, w * 1.8, 2); stemfill(c, q, an, wd); [flower(c, *f, turn=f[0]) for f in fl]
    def cuts(c): o.veins(c, .55); c.set_line_width(.6); [flower(c, *f, turn=f[0], part=1) for f in fl]; [(c.new_path(), c.arc(f[0], f[1], f[2] * .17, 0, 7), c.stroke()) for f in fl]
    ins = cv2.resize(cv2.GaussianBlur(reg.astype(np.float32), (0, 0), 9), (PW, PH)); return mask(body), mask(cuts), smooth(.25, .95, ins), cv2.resize(cv2.GaussianBlur(U, (0, 0), 14), (PW, PH)), an

# ------------------------------------------------------------ parts
def knob(p, x, y, r, v, ticks=13, tl=3.5, gap=3, ptr=None, hot=False):
    for i in range(ticks): a = -2.36 + 4.72 * i / (ticks - 1); l = tl * (1.9 if ticks > 50 and i % 25 == 0 else 1); p.ln((x + math.sin(a) * (r + gap), y - math.cos(a) * (r + gap)), (x + math.sin(a) * (r + gap + l), y - math.cos(a) * (r + gap + l)), w=.75 if r < 60 else 1.1, a=.95 if i / (ticks - 1) <= v + .01 else .30)
    q = r * (.84 if r < 60 else .96); n = int(q * 2 * S); b, a = np.mgrid[0:n, 0:n].astype(np.float32); u = (a - n / 2 + .5) / (n / 2); w = (b - n / 2 + .5) / (n / 2); R = np.hypot(u, w); an = np.arctan2(w, u); al = np.clip((1 - R) * n / 2, 0, 1)
    tr = np.random.default_rng(int(x + y)).standard_normal(n + 9).astype(np.float32); tr = np.convolve(tr, [.2, .3, .3, .2], "same")[(R * n / 2).astype(int).clip(0, n)]; big = 0 if r < 60 else 1; ed = .90 if not big else .955; hi = np.abs(np.cos(an + .95)) ** (14 + 8 * big); lo = np.abs(np.cos(an - .42)) ** 22; bev = np.clip(-(u * .5 + w * .85), 0, 1)
    if p.day: f = .70 + .27 * hi + .10 * lo - .10 * np.abs(np.sin(an + .95)) ** 6 + .016 * tr; f = np.where(R > ed, .40 + .58 * bev, f)
    else: f = .050 + (.60 - .08 * big) * hi + .16 * lo + .014 * tr; f = np.where(R > ed, .10 + .72 * bev ** 1.6, f)
    x0, y0 = int(round(x * S - n / 2)), int(round(y * S - n / 2)); dd = np.hypot(X - x - r * .06, Y - y - r * .11); p.mul(1 - (.42 if p.day else .5) * smooth(q * 1.22, q * .92, dd)); p.s.flush(); z = p.a[y0:y0 + n, x0:x0 + n, :3]; z[:] = np.clip(z * (1 - al[..., None]) + color(f, (.05, .05, .07) if p.day else (0, .003, .01), (.98, .985, 1)) * 255 * al[..., None], 0, 255).astype(np.uint8); p.s.mark_dirty()
    a = -2.36 + 4.72 * v; r0, r1 = (.15, 1.02) if not big else (.28, 1.20); p.n(x + math.sin(a) * q * r0, y - math.cos(a) * q * r0, x + math.sin(a) * q * r1, y - math.cos(a) * q * r1, 3 if not big else 6)
def seal(p, x, y, r, seed, on):
    p.ring(x, y, r, 1.0 if on else .7, col=p.k.ink, alpha=1 if on else .45); g = np.random.default_rng(seed); al = 1 if on else .6; p.n(x, y - r * 1.32, x, y + r * 1.32, 2.2, al); m = 2 + seed % 3; c = p.c
    for j in range(m):
        y0 = -.5 + .95 * j / m; L = g.uniform(.75, 1.05); th = g.uniform(-.7, .5); cu = g.uniform(.7, 1.5) * (1 if g.random() < .6 else -1); q, a = curl(np.array([0, y0 * r]), th, L * r * 1.25, cu, .1, 50); q *= min(1, r * .93 / np.abs(q).max()); d = 2.6 * np.sin(np.pi * np.clip(np.linspace(0, 1, 50) * .9 + .1, 0, 1)) ** .8 / 2
        for s in (1, -1): p.ink(al); c.new_path(); [c.line_to(x + s * (q[i, 0] - math.sin(a[i]) * d[i]), y + q[i, 1] + math.cos(a[i]) * d[i]) for i in range(50)]; [c.line_to(x + s * (q[i, 0] + math.sin(a[i]) * d[i]), y + q[i, 1] - math.cos(a[i]) * d[i]) for i in reversed(range(50))]; c.fill()
    if on: p.glow(gauss(np.hypot(X - x, Y - y) - r, 7) * .22)
SRC = ("Choir", "Strings", "Piano", "Music box", "Organ", "Voice"); AGE = (("Tape", .42), ("Copies", .55), ("Dust", .30), ("Gaps", .22), ("Bleach", .48), ("Warp", .35), ("Room", .60), ("Mix", 1.0))
def daynight(p, x=1333, y=27, r=9):
    c = p.c; p.ring(x, y, r, 1.0, col=p.k.ink); p.ink(); c.new_path(); c.arc(x, y, r, math.pi / 2, 1.5 * math.pi) if p.day else c.arc(x, y, r, -math.pi / 2, math.pi / 2); c.fill()
    for i in range(8): a = i * math.pi / 4; l = 5.5 if i % 2 == 0 else 3; p.n(x + math.cos(a) * (r + 2.5), y + math.sin(a) * (r + 2.5), x + math.cos(a) * (r + 2.5 + l), y + math.sin(a) * (r + 2.5 + l), 1.6)
def star(p, x, y, z=30, turn=.5):
    p.glow(gauss(np.hypot(X - x, Y - y), z * .62) * (.9 if not p.day else .7), (.85, .92, 1)); [p.n(x - math.cos(i * math.pi / 2 + turn) * q, y - math.sin(i * math.pi / 2 + turn) * q, x + math.cos(i * math.pi / 2 + turn) * q, y + math.sin(i * math.pi / 2 + turn) * q, 4.2) for i, q in ((0, z), (1, z * .45))]
def golden(n=5, arcs=None):
    out = []
    for cx, cy, r, a in ((850, 850, 850, 2), (850, 510, 510, 3), (1020, 510, 340, 4), (1020, 680, 170, 5), (1020, 680, 170, 6))[:n]: out += [(cx + r * math.cos(b), cy + r * math.sin(b)) for b in np.linspace(a * math.pi / 2, (a + 1) * math.pi / 2, int(r * 1.3))[:-1]]
    q = np.array(out); l = np.r_[0, np.cumsum(np.hypot(*np.diff(q, axis=0).T))]; return q, (lambda u: np.array([np.interp(u * l[-1], l, q[:, 0]), np.interp(u * l[-1], l, q[:, 1])]))
def timeline(p, at, D, hide=None, end=1.0, w=2.6):
    def path(c, u0, u1, z): c.set_line_width(z); c.new_path(); [c.line_to(*at(u)) for u in np.linspace(u0, u1, 500)]; c.stroke()
    a, b = mask(lambda c: path(c, 0, D, w)), mask(lambda c: path(c, D, end, 1.0)) * crumble(np.full((PH, PW), .42, np.float32), 90)
    if hide is not None: a, b = a * hide, b * hide
    if p.day: p.mul(1 - .25 * cv2.GaussianBlur(a, (0, 0), 9))
    else: p.add(cv2.GaussianBlur(a, (0, 0), 14) * .9 + cv2.GaussianBlur(a, (0, 0), 4) * .4, (.75, .85, 1))
    p.over(np.clip(a, 0, 1) * .97, p.k.ink); p.over(b * .8, p.k.ink)
def grid(p, *seg): [p.ln((a, b), (c, d), w=.6, a=.35) for a, b, c, d in seg]
GRID = ((850, 0, 850, 850), (1020, 510, 1020, 850), (850, 510, 1360, 510), (850, 680, 1020, 680))
def tick(p, at, u, name, dx, dy, al, z=9): x, y = at(u); x2, y2 = at(u + .002); n = math.hypot(x2 - x, y2 - y); nx, ny = -(y2 - y) / n, (x2 - x) / n; p.n(x - nx * z, y - ny * z, x + nx * z, y + ny * z, 2); name and p.t(name, x + dx, y + dy, 15, al, .88)
def ages(p, x, y, R, r, start=.5, lab=1.0): [(knob(p, x + math.cos(a) * R, y + math.sin(a) * R, r, q), p.t(t, x + math.cos(a) * R, y + math.sin(a) * R + r + 17 * lab, 13.5, "c", .92)) for i, (t, q) in enumerate(AGE) for a in [2 * math.pi * (i + start) / 8 - math.pi / 2]]

# ------------------------------------------------------------ A: the engraving lives in the great circle
def A(k, decay=.37):
    g, L = ground(k); D1 = np.hypot(X - 425, Y - 425); g = g * (1 - (.10 if k.day else .55) * smooth(412, 380, D1)); s = np.linspace(0, 1, 700)
    q = np.stack([82 + 686 * s, 392 + 26 * np.sin(s * 8.2 + .3) * np.sin(np.pi * s) ** .5], 1); wave = np.interp(s, np.linspace(0, 1, 13), [.10, .55, .95, .62, .86, 1, .70, .92, 1, .60, .85, .48, .08]); chord = np.sqrt(np.clip(334 ** 2 - (q[:, 0] - 425) ** 2, 60, None)); env = np.minimum(wave * 228, chord * .92) * .98
    m, v, ins, U, an = growth(12, q, env, [(262, 306, 21), (420, 488, 24), (585, 300, 20)], 4.2, 18000, 250, None, np.hypot(*(np.meshgrid(np.arange(W), np.arange(H))[i] - 425 for i in (0, 1))) > 344); loc = np.clip(decay * 1.75 * smooth(-.05, 1.08, U) ** 1.4 + decay * .16, 0, 1.2); w = crumble(loc, 40); g, em = engrave(k, g, m * w, v, ins, w, .72 + .65 * gauss(X - 330, 330)); p = P2(paint(k, g, em), k)
    grid(p, *GRID); C = ((425, 425, 413), (1105, 255, 243), (1190, 680, 160), (935, 765, 77), (935, 595, 77)); [p.fringe(*c, 70 + i) for i, c in enumerate(C)]
    if not k.day: p.mul(1 - .72 * smooth(162, 120, np.hypot(X - 1190, Y - 680))); p.mul(1 - .5 * smooth(240, 190, np.hypot(X - 1105, Y - 255)))
    # the wave runs round the engraving, one eighth per slice
    r = np.random.default_rng(4); n = 288; wv = np.convolve(r.random(n) * .5 + .5, np.ones(3) / 3, "same") * (.45 + .55 * np.abs(np.sin(np.arange(n) / n * 8 * math.pi)) ** .6)
    for i in range(n):
        t = i / n; a = -math.pi / 2 + 2 * math.pi * t
        if .36 < t < .64 or r.random() < decay * 1.2 * t * (t > .3): continue
        l = 20 * wv[i]; p.ln((425 + math.cos(a) * (376 - l), 425 + math.sin(a) * (376 - l)), (425 + math.cos(a) * (376 + l * .8), 425 + math.sin(a) * (376 + l * .8)), w=1.2, a=.95 if t < .125 else .45)
    q2, at = golden(); D = .06 + .80 * decay; hide = 1 - .80 * smooth(408, 398, D1) * smooth(300, 330, D1 * 0 + 330) * (ins > .02) - 0; hide = np.clip(1 - .88 * smooth(172, 164, np.hypot(X - 1190, Y - 680)) - .88 * smooth(80, 74, np.hypot(X - 935, Y - 595)) - .9 * smooth(80, 74, np.hypot(X - 935, Y - 765)) - .85 * smooth(182, 176, np.hypot(X - 1105, Y - 255)), 0, 1)
    timeline(p, at, D, hide * (1 - .97 * np.clip(cv2.GaussianBlur((m * w).astype(np.float32), (0, 0), 1.2) * 1.5, 0, 1)) * (1 - .55 * ins)); star(p, *at(D)); [tick(p, at, *z) for z in ((.06, "today", 16, 14, "l"), (.66, "100 years", -14, 6, "r"))]
    p.t("No. 0417", 425, 668, 14, "c", .8); p.t("Winter Choir, found in a flooded chapel", 425, 693, 22, "c"); p.t("F# minor    84 bpm    8 bars", 425, 716, 14, "c", .8)
    [seal(p, 425 + (i - 2.5) * 52, 762 - abs(i - 2.5) ** 2 * 1.6, 16, 30 + i, i == 0) for i in range(6)]; p.t("Choir", 425, 812, 15, "c")
    knob(p, 1105, 245, 142, decay, 101, 7, 12); p.l("Decay", 1105, 418, 10.5); p.t("10 years", 1105, 444, 21, "c"); ages(p, 1190, 672, 104, 21); p.t("how it", 1190, 676, 15, "c", .75); p.t("ages", 1190, 692, 15, "c", .75)
    p.glow(gauss(np.hypot(X - 935, Y - 595) - 70, 16) * .30); p.n(935, 535, 935, 577, 3); p.n(935, 613, 935, 655, 3); p.l("Find", 935, 599.5, 12.5); p.l("Keep", 935, 753, 10); p.ln((905, 765), (965, 765), a=.45); p.l("Drag", 935, 785, 10); p.ink(); wordmark(p.c, 20, 18, 23); daynight(p); return p

# ------------------------------------------------------------ B: the frieze, cut at the golden section
def B(k, decay=.37):
    g, L = ground(k, 330, 1090); g = g * (1 - (.04 if k.day else .45)) + (.02 if k.day else 0); hx = 80 + 1200 * decay; yb = 525
    import plate; o, a, fl = plate.engraving(7); q, an, w0, _ = o.t[0]; sh = lambda c: c.translate(0, -7)
    def body(c): sh(c); o.t[0] = (q, an, 0, 1); o.draw(c); o.t[0] = (q, an, w0, 2); stemfill(c, q, an, 4.2 * np.sin(np.pi * np.linspace(0, 1, len(q))) ** .35); [flower(c, *f, turn=f[0]) for f in fl]
    def cuts(c): sh(c); o.veins(c, .55); c.set_line_width(.6); [flower(c, *f, turn=f[0], part=1) for f in fl]; [(c.new_path(), c.arc(f[0], f[1], f[2] * .17, 0, 7), c.stroke()) for f in fl]
    m, v = mask(body), mask(cuts); Ax = np.interp(X[0], np.arange(W), a)[None]; ins = smooth(1.12, .72, np.abs(Y - 285) / (Ax + 8)) * smooth(60, 120, X) * smooth(1300, 1240, X); U = np.clip((X - 70) / 1220, 0, 1); loc = np.clip(decay * 1.75 * smooth(-.02, 1.1, U) ** 1.5 + decay * .16, 0, 1.2); w = crumble(loc, 40); g, em = engrave(k, g, m * w, v, ins, w, .72 + .65 * gauss(X - 520, 480))
    lo = smooth(yb, yb + 1, Y); g = g * (1 - (.09 if k.day else .55) * lo); Bn = brushed(5)
    if not k.day: g = g + np.clip(gauss(Y - yb, 1.5 + 2.6 * gauss(X - hx, 150)) * (.32 + .95 * gauss(X - hx, 210)) + gauss(Y - yb, 32) * (.55 + .16 * Bn) * gauss(X - hx, 330) * .6, 0, 1.4)
    else: g = g * (1 - gauss(Y - yb, 34) * gauss(X - hx, 330) * (.42 + .10 * Bn)) * (1 - gauss(Y - yb, 1.2 + 1.6 * gauss(X - hx, 150)) * (.55 + .45 * gauss(X - hx, 260)))
    p = P2(paint(k, g, em), k); cut = np.linspace(70, 1290, 9)
    for i, x in enumerate(cut):
        if 0 < i < 8: p.n(x, 88, x, 116, 1.8, .6); p.n(x, 454, x, 482, 1.8, .6)
        if i < 8: p.t(ROM[i], (x + cut[i + 1]) / 2, 486, 14, "c", 1 if i == 3 else .6)
    p.glow(gauss(X - 596, .9) * smooth(100, 150, Y) * smooth(462, 420, Y) * .8, (1, 1, 1))
    p.ink(); wordmark(p.c, 34, 24, 30); p.t("No. 0417", 680, 30, 14, "c", .8); p.t("Winter Choir, found in a flooded chapel", 680, 54, 22, "c"); p.t("F# minor    84 bpm    8 bars", 680, 74, 14, "c", .8); daynight(p); p.l("Shelf", 1270, 30.5, 9.5)
    # below: golden rectangle, square, golden rectangle; two spirals meet at the dial
    x0, x1 = 517.5, 842.5; grid(p, (x0, yb, x0, 850), (x1, yb, x1, 850)); at = {}
    for s_, X0 in ((-1, x0), (1, x1)):
        S1, S2, S3 = 325, 200, 125; f = lambda a, b: (X0 + s_ * a, yb + b); pts = []
        for cx, cy, r, a in ((S1, 325, S1, 2), (S1, S2, S2, 3), (S1 + S2 - S3, S2, S3, 4), (S1 + 75, S2 + 50, 75, 5)): pts += [f(cx + r * math.cos(b), cy + r * math.sin(b)) for b in np.linspace(a * math.pi / 2, (a + 1) * math.pi / 2, int(r * 1.3))]
        q2 = np.array(pts); l = np.r_[0, np.cumsum(np.hypot(*np.diff(q2, axis=0).T))]; l = l + np.arange(len(l)) * 1e-6; at = (lambda u, q2=q2, l=l: np.array([np.interp(u * l[-1], l, q2[:, 0]), np.interp(u * l[-1], l, q2[:, 1])]))
        cs = f(S1 / 2, 162.5); hide = np.clip(1 - .93 * smooth(154, 148, np.hypot(X - cs[0], Y - cs[1])), 0, 1); timeline(p, at, .06, hide, 1.0, 1.2)
        a_ = f(S1, 0); b_ = f(S1, 325); grid(p, (*a_, *b_), (*f(S1, S2), *f(520, S2)))
    p.fringe(680, 687.5, 153, 70); p.fringe(x0 - 162.5, 687.5, 153, 71); p.fringe(x1 + 162.5, 687.5, 153, 72); p.fringe(x0 - 425, yb + 100, 91, 73); p.fringe(x1 + 425, yb + 100, 91, 74); p.fringe(x0 - 425, 787, 55, 75, .9); p.fringe(x1 + 425, 787, 55, 76, .9)
    knob(p, 680, 676, 98, decay, 101, 6, 9); p.l("Decay", 680, 800, 10); p.t("10 years", 680, 822, 18, "c")
    cx = x0 - 162.5; [(seal(p, cx + math.cos(a) * 94, 684 + math.sin(a) * 94, 22, 30 + i, i == 0), p.t(n_.replace("Music box", "Box"), cx + math.cos(a) * 94, 684 + math.sin(a) * 94 + 39, 13.5, "c", 1 if i == 0 else .75)) for i, n_ in enumerate(SRC) for a in [2 * math.pi * i / 6 - math.pi / 2]]; p.t("source", cx, 690, 15, "c", .75)
    ages(p, x1 + 162.5, 680, 100, 20); p.t("how it", x1 + 162.5, 684, 15, "c", .75); p.t("ages", x1 + 162.5, 700, 15, "c", .75)
    fx, fy = x0 - 425, yb + 100; p.glow(gauss(np.hypot(X - fx, Y - fy) - 84, 16) * .30); p.n(fx, fy - 74, fx, fy - 24, 3.4); p.n(fx, fy + 20, fx, fy + 70, 3.4); p.l("Find", fx, fy + 4.5, 14); p.l("Again", fx, 790, 9.5)
    kx = x1 + 425; p.l("Keep", kx, fy + 4, 13); p.n(kx - 62, fy, kx - 34, fy, 2.4); p.n(kx + 34, fy, kx + 62, fy, 2.4); p.l("Drag", kx, 790, 9.5)
    for t, u in (("today", 0), ("1 year", .18), ("10 years", .37), ("50 years", .62), ("100 years", .82), ("forgotten", 1)): x = 80 + 1200 * u; p.n(x, yb - 7, x, yb + 1, 1.6, .8); on = abs(u - decay) < .02; p.t(t, x, yb - 13, 14.5, "c", 1 if on else .7)
    p.n(hx, yb - 36 + 48, hx, yb - 2, 3) ; return p

# ------------------------------------------------------------ C: the golden spiral itself is the stem
def C(k, decay=.45):
    g, L = ground(k, 470, 1120); q, at0 = golden(3); f_ = np.array([680., 425.]); q = f_ + (q - f_) * .955; at = lambda u: f_ + (at0(u) - f_) * .955; s = np.linspace(0, 1, len(q)); wave = np.interp(s, np.linspace(0, 1, 21), [.35, .7, 1, .6, .9, 1, .62, .95, 1, .55, .85, 1, .6, .8, 1, .7, .9, .6, .8, .5, .12]); env = wave * (138 - 82 * s); block = None
    F = lambda u, o, r: (lambda z, z2: (z[0] - (z2 - z)[1] / np.hypot(*(z2 - z)) * o, z[1] + (z2 - z)[0] / np.hypot(*(z2 - z)) * o, r))(at(u), at(u + .001)); fl = [F(.13, 62, 24), F(.27, -58, 25), F(.41, 50, 21), F(.56, 44, 20), F(.70, 34, 16)]
    m, v, ins, U, an = growth(9, q, env, fl, 5.4, 22000, 230, lambda s: (1 - s) ** .55 * smooth(-.02, .05, s) + .12); loc = np.clip(decay * 1.75 * smooth(0, 1.12, U) ** 1.35 + decay * .10, 0, 1.2); w = crumble(loc, 40); g, em = engrave(k, g, m * w, v, ins, w, .80 + .6 * gauss(np.hypot(X - 330, Y - 260), 420)); p = P2(paint(k, g, em), k)
    grid(p, *GRID); star(p, *at(.44), 34, .2)
    for i in range(9):      # slices across the stem
        u = i / 8 * .92 + .03; a, b = at(u), at(u + .002); t = (b - a) / np.hypot(*(b - a)); nx, ny = -t[1], t[0]; e = np.interp(u, s, env)
        if i < 8: z = at(u + .0575); z2 = at(u + .0595); t2 = (z2 - z) / np.hypot(*(z2 - z)); e2 = np.interp(u + .0575, s, env) + (14 if i < 5 else 2); p.t(ROM[i], z[0] - t2[1] * e2, z[1] + t2[0] * e2 + 5, 14, "c", 1 if i == 3 else .7)
        for sg in (1, -1): p.n(a[0] + nx * sg * (e - 12), a[1] + ny * sg * (e - 12), a[0] + nx * sg * (e + 12), a[1] + ny * sg * (e + 12), 2, .8)
    cx, cy = 592, 592; p.fringe(cx, cy, 246, 70); p.fringe(1022, 334, 150, 71); p.fringe(1112, 606, 80, 72); p.fringe(935, 595, 77, 73); p.fringe(935, 765, 77, 74)
    if not k.day: p.mul(1 - .55 * smooth(236, 200, np.hypot(X - cx, Y - cy)))
    knob(p, cx, cy - 6, 98, decay, 101, 6, 9); p.l("Decay", cx, cy + 117, 10); p.t("18 years", cx, cy + 138, 18, "c"); ages(p, cx, cy - 8, 186, 23, .5)
    p.t("No. 0417", 1022, 262, 15, "c", .8); p.t("Winter Choir", 1022, 306, 33, "c"); p.t("found in a flooded chapel", 1022, 334, 19, "c"); p.ln((962, 354), (1082, 354), a=.4); p.t("F# minor   84 bpm   8 bars", 1022, 378, 15, "c", .85); p.t("today", 92, 838, 15, "l", .9); p.t("forgotten", 1050, 838, 15, "l", .9)
    x, y = 1112, 606; p.glow(gauss(np.hypot(X - x, Y - y) - 74, 16) * .32); p.n(x, y - 66, x, y - 22, 3.4); p.n(x, y + 20, x, y + 64, 3.4); p.l("Find", x, y + 4.5, 13)
    [seal(p, 935 + (i % 3 - 1) * 43, 577 + (i // 3) * 46, 14, 30 + i, i == 0) for i in range(6)]; p.l("Keep", 935, 753, 10); p.ln((905, 765), (965, 765), a=.45); p.l("Drag", 935, 785, 10); p.ink(); wordmark(p.c, 30, 28, 38); daynight(p); return p
if __name__ == "__main__": globals()[sys.argv[1]](Look(sys.argv[2] == "day")).save(sys.argv[3])
