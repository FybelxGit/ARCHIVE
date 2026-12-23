# ARCHIVE drawing kit: ornament that grows from a seed, engraved metal, chalk, fog. Everything is drawn, no photos.
import math, numpy as np, cv2, cairocffi as cairo
S = 2; W, H = 1360, 850; PW, PH = W * S, H * S
yy, xx = np.mgrid[0:PH, 0:PW].astype(np.float32); X, Y = xx / S, yy / S
def noise(sig, seed, h=PH, w=PW):
    k = max(1, int(sig / 3)); r = np.random.default_rng(seed).standard_normal((h // k + 9, w // k + 9)).astype(np.float32); r = cv2.GaussianBlur(r, (0, 0), max(.6, sig / k)); r = (r - r.mean()) / r.std()
    return r[:h, :w] if k == 1 else cv2.resize(r, (w, h), interpolation=cv2.INTER_CUBIC)
def fbm(sig, seed, o=5, sx=1.0): return sum(noise(sig / 2 ** i, seed + i) * .55 ** i for i in range(o)) / 1.9
def smooth(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def gauss(x, w): return np.exp(-(x / w) ** 2)
def mask(fn, scale=S):
    w, h = int(W * scale), int(H * scale); s = cairo.ImageSurface(cairo.FORMAT_A8, w, h); c = cairo.Context(s); c.scale(scale, scale); c.set_line_cap(1); c.set_line_join(1); fn(c); s.flush()
    return np.frombuffer(bytes(s.get_data()), np.uint8).reshape(h, s.get_stride())[:, :w].astype(np.float32) / 255

# ------------------------------------------------------------ growing
def curl(p, th, L, c, eps=.05, n=90, bend=0.0):
    """a tendril that rolls up like a fern: radius shrinks towards the end"""
    s = np.linspace(0, 1, n); a = th + c * np.log((1 + eps) / (1 - s + eps)) + bend * s; d = np.stack([np.cos(a), np.sin(a)], 1) * L / (n - 1); q = np.vstack([[p], p + np.cumsum(d[:-1], 0)]); return q, a
class Ornament:
    def __init__(self, seed): self.r = np.random.default_rng(seed); self.t = []; self.occ = np.zeros((H, W), np.uint8)
    def add(self, q, a, w, kind=0): self.t.append((q, a, w, kind)); cv2.polylines(self.occ, [np.round(q).astype(np.int32)], False, 1, max(1, int(w * 1.9 + 2)))
    def free(self, q, w, region, lim):
        i = np.round(q[16:]).astype(int); ok = (i[:, 0] > 2) & (i[:, 0] < W - 2) & (i[:, 1] > 2) & (i[:, 1] < H - 2)
        if ok.mean() < 1: return False
        return self.occ[i[:, 1], i[:, 0]].mean() < lim and region[i[:, 1], i[:, 0]].mean() > .97
    def grow(self, region, tries=1500, Lmax=170, Lmin=26, lim=.03, w=.034, leaves=True, c=(1.25, 1.9), full=0.0):
        """fill `region` (H x W, 0..1) with tendrils that branch off what is there, long ones first"""
        r = self.r
        for k in range(tries):
            L = Lmax * (Lmin / Lmax) ** (k / tries) * r.uniform(.8, 1.15); q, a, w0, kd = self.t[r.integers(len(self.t))] if not full or r.random() > .3 else self.t[0]
            if w0 < L * w * full: continue
            i = int(r.uniform(.05, .72) * (len(q) - 1)); sd = 1 if r.random() < .5 else -1
            n, b = curl(q[i], a[i] + sd * r.uniform(.25, .75), L, sd * r.uniform(*c), r.uniform(.035, .09)); ww = min(w0 * .9, L * w)
            if not self.free(n, ww, region, lim): continue
            self.add(n, b, ww)
            if leaves and L > 46:
                for j in range(1, 2 + int(L / 42)):      # acanthus: strands that peel off the back
                    i2 = int((.04 + .085 * j) * 89); m, b2 = curl(n[i2], b[i2] - sd * (.10 + .05 * j), L * (.62 - .06 * j), sd * r.uniform(.45, .8), .12)
                    if self.free(m, ww * .5, region, .55): self.add(m, b2, ww * .62, 1)
    def draw(self, c, k=1.0, bulbs=True, extra=0.0):
        for q, a, w, kd in self.t:
            n = len(q); s = np.linspace(0, 1, n); wd = (w * (.28 + .72 * (1 - s) ** .8) if kd == 0 else w * np.sin(np.pi * np.clip(s * .93 + .07, 0, 1)) ** .7) * k / 2 + extra; nx, ny = -np.sin(a) * wd, np.cos(a) * wd
            c.new_path(); [c.line_to(*p) for p in zip(q[:, 0] + nx, q[:, 1] + ny)]; [c.line_to(*p) for p in zip((q[:, 0] - nx)[::-1], (q[:, 1] - ny)[::-1])]; c.close_path(); c.fill()
            if bulbs and kd == 0: c.arc(q[-1, 0], q[-1, 1], w * .42 * k + extra, 0, 7); c.fill()
    def veins(self, c, lw=.5):
        for q, a, w, kd in self.t:
            if w < 2.6: continue
            c.set_line_width(lw)
            for o in (-.22, .2):
                m = len(q) * 4 // 5; s = np.linspace(0, .8, m); d = o * w * (1 - s); c.new_path(); [c.line_to(q[i, 0] - math.sin(a[i]) * d[i], q[i, 1] + math.cos(a[i]) * d[i]) for i in range(3, m)]; c.stroke()
def flower(c, x, y, r, turn=0, n=6, part=0):
    for i in range(n):
        a = turn + i * 2 * math.pi / n; ux, uy = math.cos(a), math.sin(a); vx, vy = -uy, ux; p = lambda u, v: (x + r * (ux * u + vx * v), y + r * (uy * u + vy * v))
        if part == 0: c.move_to(*p(.16, 0)); c.curve_to(*p(.35, .42), *p(.85, .46), *p(1, .06)); c.curve_to(*p(.95, 0), *p(.95, 0), *p(1, -.06)); c.curve_to(*p(.85, -.46), *p(.35, -.42), *p(.16, 0)); c.fill()
        else: [(c.move_to(*p(.3, 0)), c.line_to(*p(.72, o)), c.stroke()) for o in (-.17, 0, .17)]
def needle(c, x0, y0, x1, y1, w):
    dx, dy = x1 - x0, y1 - y0; l = math.hypot(dx, dy); nx, ny = -dy / l * w / 2, dx / l * w / 2; mx, my = x0 + dx * .5, y0 + dy * .5
    c.new_path(); c.move_to(x0, y0); c.curve_to(x0 + dx * .3 + nx * .4, y0 + dy * .3 + ny * .4, mx + nx - dx * .1, my + ny - dy * .1, mx + nx, my + ny); c.curve_to(mx + nx + dx * .1, my + ny + dy * .1, x1 - dx * .3 + nx * .4, y1 - dy * .3 + ny * .4, x1, y1)
    c.curve_to(x1 - dx * .3 - nx * .4, y1 - dy * .3 - ny * .4, mx - nx + dx * .1, my - ny + dy * .1, mx - nx, my - ny); c.curve_to(mx - nx - dx * .1, my - ny - dy * .1, x0 + dx * .3 - nx * .4, y0 + dy * .3 - ny * .4, x0, y0); c.close_path(); c.fill()

# ------------------------------------------------------------ surfaces
def height(m, R):
    """rounded profile, R in design px"""
    d = cv2.distanceTransform((m > .5).astype(np.uint8), cv2.DIST_L2, 5); t = np.clip(d / (R * S), 0, 1); return np.sqrt(np.clip(1 - (1 - t) ** 2, 0, 1)) * R * S
def shine(h, lx=-.5, ly=-.8, sharp=.13, soft=.8):
    """polished metal: narrow reflections of a dark room with two windows"""
    h = cv2.GaussianBlur(h.astype(np.float32), (0, 0), soft); gx, gy = cv2.Sobel(h, cv2.CV_32F, 1, 0, scale=.125), cv2.Sobel(h, cv2.CV_32F, 0, 1, scale=.125); k = 1 / np.sqrt(1 + gx * gx + gy * gy); nx, ny = -gx * k, -gy * k
    t = nx * lx + ny * ly; u = nx * -ly + ny * lx
    return gauss(t - .55, sharp * 1.5) * 1.0 + gauss(t - .86, .07) * .8 + gauss(t + .62, sharp) * .34 + gauss(u - .7, .1) * .35 + .10 * np.clip(t, 0, 1), t
def brushed(seed, vertical=True, n=260):
    r = np.random.default_rng(seed).standard_normal((PH, PW)).astype(np.float32); b = cv2.blur(r, (1, n) if vertical else (n, 1)); return b / b.std()
def crumble(d, seed):
    """1 = whole, 0 = gone; d is the local decay 0..1"""
    n = .5 + .20 * noise(26, seed) + .12 * noise(5, seed + 1) + .09 * noise(1.6, seed + 2); return smooth(-.05, .05, n - d * 1.25 + .06)
def color(v, lo=(.045, .05, .062), hi=(.93, .95, .98), warm=None):
    """grey 0..1 to BGR float, cool shadows"""
    v = np.clip(v, 0, 1.3)[..., None]; a = np.array(lo[::-1], np.float32); b = np.array(hi[::-1], np.float32); return a + (b - a) * v
class Page:
    def __init__(self, bgr):
        a = np.clip(bgr * 255 + np.random.default_rng(3).random((PH, PW, 1)).astype(np.float32) - .5, 0, 255).astype(np.uint8); self.a = np.dstack([a, np.full((PH, PW), 255, np.uint8)]).copy(); self.s = cairo.ImageSurface.create_for_data(memoryview(self.a.reshape(-1)), cairo.FORMAT_RGB24, PW, PH); self.c = cairo.Context(self.s); self.c.scale(S, S); self.c.set_line_cap(1); self.c.set_line_join(1)
    def text(self, t, x, y, size, col=(.86, .88, .9), al="l", face="Inter", bold=False, it=False, track=0.0, alpha=1.0, rot=0.0):
        c = self.c; c.save(); c.select_font_face(face, 1 if it else 0, 1 if bold else 0); c.set_font_size(size); wd = sum(c.text_extents(q)[4] + track * size for q in t) - track * size if track else c.text_extents(t)[4]
        c.translate(x, y); c.rotate(rot); q = -wd / 2 if al == "c" else -wd if al == "r" else 0; c.set_source_rgba(*col, alpha)
        if track:
            for ch in t: c.move_to(q, 0); c.show_text(ch); q += c.text_extents(ch)[4] + track * size
        else: c.move_to(q, 0); c.show_text(t)
        c.restore(); c.new_path(); return wd
    def lab(self, t, x, y, al="c", size=8.6, col=(.80, .82, .85), alpha=1.0): return self.text(t.upper(), x, y, size, col, al, track=.12, bold=True, alpha=alpha)
    def ital(self, t, x, y, size=15, al="l", col=(.86, .88, .9), alpha=1.0): return self.text(t, x, y, size, col, al, "Almendra", it=True, alpha=alpha)
    def line(self, *p, w=.8, col=(.8, .82, .85), alpha=1.0): c = self.c; c.set_source_rgba(*col, alpha); c.set_line_width(w); c.new_path(); [c.line_to(*q) for q in p]; c.stroke()
    def ring(self, x, y, r, w=.8, col=(.8, .82, .85), alpha=1.0, a0=0, a1=7): c = self.c; c.set_source_rgba(*col, alpha); c.set_line_width(w); c.new_path(); c.arc(x, y, r, a0, a1); c.stroke()
    def add(self, v, col=(1, 1, 1)):
        """light on top: v 0..1 float map"""
        self.s.flush(); self.a[..., :3] = cv2.add(self.a[..., :3], np.clip(v[..., None] * np.array(col[::-1], np.float32) * 255, 0, 255).astype(np.uint8)); self.s.mark_dirty()
    def mul(self, v): self.s.flush(); self.a[..., :3] = np.clip(self.a[..., :3] * v[..., None], 0, 255).astype(np.uint8); self.s.mark_dirty()
    def over(self, m, col): self.s.flush(); m = m[..., None]; self.a[..., :3] = np.clip(self.a[..., :3] * (1 - m) + np.array(col[::-1], np.float32) * 255 * m, 0, 255).astype(np.uint8); self.s.mark_dirty()
    def save(self, p): self.s.flush(); cv2.imwrite(p, self.a[..., :3], [cv2.IMWRITE_JPEG_QUALITY, 92])

# ------------------------------------------------------------ word mark: needles and hooks
def wordmark(c, x, y, h, sp=.80):
    w = h * .085; N = lambda a, b, d, e, k=1.0: needle(c, x + a * h, y + b * h, x + d * h, y + e * h, w * k)
    def hook(px, py, th, L, cu, k=1.0, eps=.12):
        q, a = curl(np.array([x + px * h, y + py * h]), th, L * h, cu, eps); n = len(q); s = np.linspace(0, 1, n); d = w * k * np.sin(np.pi * np.clip(s * .9 + .1, 0, 1)) ** .8 / 2 + .25; c.new_path(); [c.line_to(q[i, 0] - math.sin(a[i]) * d[i], q[i, 1] + math.cos(a[i]) * d[i]) for i in range(n)]; [c.line_to(q[i, 0] + math.sin(a[i]) * d[i], q[i, 1] - math.cos(a[i]) * d[i]) for i in reversed(range(n))]; c.close_path(); c.fill()
    def arc(px, py, th, L, turn, k):
        s = np.linspace(0, 1, 90); a = th + turn * s; d = np.stack([np.cos(a), np.sin(a)], 1) * L * h / 89; q = np.array([x + px * h, y + py * h]) + np.cumsum(d, 0); e = w * k * np.sin(np.pi * np.clip(s * .94 + .03, 0, 1)) ** .9 / 2 + .2
        c.new_path(); [c.line_to(q[i, 0] - math.sin(a[i]) * e[i], q[i, 1] + math.cos(a[i]) * e[i]) for i in range(90)]; [c.line_to(q[i, 0] + math.sin(a[i]) * e[i], q[i, 1] - math.cos(a[i]) * e[i]) for i in reversed(range(90))]; c.close_path(); c.fill()
    P = math.pi; x0 = x
    N(.06, 1.12, .40, -.34, 1.1); N(.36, -.12, .72, 1.05, 1.5); N(.02, .66, .74, .60, .8); hook(.08, 1.02, P * .9, .34, 1.0, .8); x += .84 * h                      # A
    N(.12, -.12, .12, 1.32, 1.4); arc(-.06, .10, -.5, 1.28, 3.9, 1.5); N(.24, .50, .74, 1.14, 1.4); x += .82 * h            # R
    arc(.62, .16, -2.35, 1.75, -4.1, 1.7); N(.64, -.06, .60, .36, .8); x += .80 * h                                                              # C
    N(.12, -.42, .12, 1.08, 1.4); N(.66, -.06, .66, 1.36, 1.4); N(-.04, .50, .86, .46, .9); x += .92 * h                                                       # H
    N(.12, -.20, .12, 1.22, 1.5); N(-.06, .02, .32, -.02, .8); N(-.06, 1.0, .32, .98, .8); x += .42 * h                                                         # I
    N(.02, -.10, .38, 1.28, 1.5); N(.36, 1.16, .74, -.30, 1.1); hook(.06, -.02, P * 1.1, .26, -1.0, .8); x += .80 * h                                            # V
    N(.14, -.08, .14, 1.12, 1.5); N(.06, .04, .74, -.04, 1.0); N(.06, .52, .60, .48, .9); hook(.10, .98, .12, .72, -.45, 1.2, .3)                                 # E
    return x + .72 * h - x0

def chalk(m, seed, w=1.0, rough=.35):
    """the outline of a mask as a dry line"""
    k = np.ones((3, 3), np.uint8); b = (cv2.GaussianBlur(m, (0, 0), .8) > .5).astype(np.uint8); e = (cv2.dilate(b, k, iterations=max(1, int(round(w * S / 2)))) - cv2.erode(b, k)).astype(np.float32); e = cv2.GaussianBlur(e, (0, 0), .7)
    return e * np.clip(1.0 - rough * (.5 + .7 * noise(1.4, seed) + .4 * noise(9, seed + 1)), .12, 1)
def mirrored(seed, cx, cy, region, stems, tries=5000, Lmax=150, Lmin=16, w=.05, c=(1.3, 2.2)):
    """right half grows, left half is its mirror"""
    o = Ornament(seed); reg = region.copy(); reg[:, :int(cx) + 2] = 0
    for p, th, L, cu, ww in stems: q, a = curl(np.array([cx + p[0], cy + p[1]]), th, L, cu, .06); o.add(q, a, ww)
    o.grow(reg, tries, Lmax, Lmin, .05, w, c=c)
    def fn(ctx, k=1.0, extra=0.0):
        o.draw(ctx, k, extra=extra); ctx.save(); ctx.translate(2 * cx, 0); ctx.scale(-1, 1); o.draw(ctx, k, extra=extra); ctx.restore()
    return fn
