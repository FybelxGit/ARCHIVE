# Design 3, the glass: a drawn landscape behind pressed glass; time frosts the pane and breaks the chalk.
import sys
from orna import *
from plate import dial
def land():
    hz = 372; sky = smooth(0, hz, Y); cl = fbm(150, 5, 6); cl = cv2.resize(cv2.resize(cl, (PW, PH // 3)), (PW, PH)) if False else cl
    top, bot = np.array([.36, .22, .33]), np.array([.80, .70, .78]); a = (top + (bot - top) * (sky ** 1.3)[..., None]) * (1 + .20 * cl * (1 - .5 * sky))[..., None]
    for k, (base, amp, v, sig) in enumerate(((330, 34, (.50, .42, .53), 190), (352, 26, (.33, .28, .38), 120), (366, 15, (.17, .15, .21), 60))):
        r = noise(sig, 60 + k, 60, PW)[30] + .22 * noise(26, 70 + k, 60, PW)[30] + .10 * noise(9, 75 + k, 60, PW)[30] + .05 * noise(3, 78 + k, 60, PW)[30]; e = base - amp * r - (110 * smooth(980, 1360, X[0]) if k == 2 else 0) - (50 * smooth(330, 0, X[0]) if k == 1 else 0); m = smooth(-.8, .8, Y - e[None])[..., None]; fog = smooth(-10, 60, Y - e[None])[..., None] * .35; a = a * (1 - m) + (np.array(v) * (1 - fog) + np.array([.60, .52, .60]) * fog) * m
    sea = smooth(hz - 1, hz + 1, Y)[..., None]; dep = np.clip((Y - hz) / (H - hz), .004, 1); q = cv2.resize(noise(3, 81, PH, PW // 14), (PW, PH), interpolation=cv2.INTER_CUBIC) * .5 + cv2.resize(noise(13, 82, PH, PW // 9), (PW, PH), interpolation=cv2.INTER_CUBIC)
    foam = smooth(.35, 1.9, q + .9 * fbm(60, 84, 5) * dep + .5 * dep); s = np.array([.40, .39, .47]) * (1 - .45 * dep[..., None]) * (1 + .10 * q[..., None]) + np.array([.62, .62, .66]) * (foam * (.35 + .65 * dep))[..., None]; a = a * (1 - sea) + s * sea
    rk = .22 * fbm(60, 90, 6) + 2.0 * smooth(0, 150, Y - 470 + 34 * noise(120, 97, 60, PW)[30] * 1 - 130 * smooth(480, 200, X) - 110 * smooth(900, 1150, X) + 120); m = (smooth(1.0, 1.16, rk) * smooth(hz + 8, hz + 30, Y))[..., None]; a = a * (1 - m) + (np.array([.13, .11, .13]) * (1 + .5 * fbm(9, 95, 3))[..., None]) * m
    return np.clip(a, 0, 1).astype(np.float32)
def main(out, decay=.34):
    A = land(); wx0, wx1, wy0, wy1 = 206, 1154, 92, 560
    inx = np.minimum(np.minimum(X - wx0, wx1 - X), np.minimum(Y - wy0, wy1 - Y)); clear = smooth(-1, 1, inx)
    # ribbons pressed into the glass
    o = Ornament(3); reg = np.ones((H, W), np.float32); r = np.random.default_rng(8)
    for x, y, t in ((0, 200, .3), (0, 640, -.4), (1360, 300, 2.8), (1360, 700, 3.6), (500, 850, -1.3), (980, 850, -1.9), (400, 0, 1.2), (1000, 0, 1.9)): q, a = curl(np.array([x, y], float), t, 420, 1.2 * (1 if r.random() < .5 else -1), .1); o.add(q, a, 11)
    o.grow(reg, 9000, 300, 34, .12, .05, leaves=False, c=(1.7, 2.6)); fl = mask(lambda c: o.draw(c, 1.0))
    peb = noise(4.2, 21) + .45 * noise(2.2, 22); h = height(fl, 4.2) * 1.5 + peb * 1.15 * (1 - fl); h = cv2.GaussianBlur(h.astype(np.float32), (0, 0), 1.1); gx, gy = cv2.Sobel(h, cv2.CV_32F, 1, 0, scale=.125), cv2.Sobel(h, cv2.CV_32F, 0, 1, scale=.125)
    soft = cv2.GaussianBlur(cv2.resize(A, (PW // 4, PH // 4), interpolation=cv2.INTER_AREA), (0, 0), 13); soft = cv2.resize(soft, (PW, PH)); K = 210; gl = cv2.remap(soft, xx + gx * K, yy + gy * K, cv2.INTER_LINEAR, borderMode=cv2.BORDER_REFLECT)
    lum = gl.mean(2, keepdims=True); gl = lum * .62 + gl * .38; e, t = shine(h, -.35, -.9, .12, .6); gl = gl * (.92 - .66 * smooth(420, 850, Y))[..., None] * (1 - .30 * np.clip(-t * 2.2, 0, 1))[..., None] + (e * (.40 - .22 * smooth(400, 850, Y)))[..., None]
    fog = np.clip(.10 + decay * (.55 + .35 * fbm(170, 120, 5)) + .5 * gauss(inx, 26), 0, .8)[..., None]; cv = cv2.GaussianBlur(A, (0, 0), 1.2) * (1 - fog) + (cv2.resize(soft, (PW, PH)) * .8 + .13) * fog; cv *= (.84 + .035 * noise(.7, 130))[..., None]; k = clear[..., None]; img = gl * (1 - k) + cv * k
    rim = gauss(inx, 2.2) * .5 + gauss(inx - 6, 1.2) * .12; img = img + rim[..., None] * np.clip(.35 - (Y - 330) / 700, .1, 1)[..., None] - (gauss(inx + 5, 6) * .18)[..., None]
    p = Page(img[..., ::-1]); c = p.c; p.mul(1 - .50 * smooth(568, 640, Y)); p.mul(1 - .50 * smooth(86, 20, Y))
    # the chalk: one half grows, the other answers
    yc = 318; gx_, gy_ = np.meshgrid(np.arange(W), np.arange(H)); u = np.abs(gx_ - 680) / 440.; env = 175 * (.55 + .45 * np.abs(np.sin(u * 7.5 + .8))) * np.clip(1.12 - u, 0, 1) ** .45; reg = ((np.abs(gy_ - yc) < env) & (u < 1)).astype(np.float32)
    fn = mirrored(5, 680, yc, reg, [((5, 10), -.45, 420, 1.0, 9), ((5, 30), .5, 400, -1.1, 9), ((5, -60), -1.0, 260, 1.9, 8), ((5, 90), 1.2, 200, -1.8, 8)], 5000, 190, 24, .055)
    spikes = [(30, 60, 14, -195), (60, 20, 110, -205), (150, -10, 300, -200), (230, 0, 440, -150), (250, 30, 455, 40), (160, 60, 330, 205), (60, 80, 150, 210)]
    def whole(k): fn(k); [needle(k, 680 + s * a, yc + b, 680 + s * d, yc + e_, 8) for a, b, d, e_ in spikes for s in (1, -1)]
    m = mask(whole); cr = crumble(decay * (.35 + .85 * np.clip(np.abs(X - 680) / 400, 0, 1)), 50); e = chalk(m, 44, 1.1, .5) * cr; p.mul(1 - .28 * np.clip(cv2.GaussianBlur(m, (0, 0), 9), 0, 1)); p.over(np.clip(e * 1.15, 0, 1), (.96, .97, .94))
    for i in range(1, 8): x = 206 + 948 * i / 8; c.set_source_rgba(.96, .97, .94, .8); needle(c, x, 96, x, 122, 2); (i in (1, 2, 6, 7)) and needle(c, x, 530, x, 556, 2)
    p.ital("No. 0417", 226, 146, 14, alpha=.85, col=(1, 1, 1)); p.ital("F# minor    84 bpm    8 bars", 1134, 146, 14, "r", alpha=.85, col=(1, 1, 1)); p.ital("Winter Choir, found in a flooded chapel", 680, 548, 21, "c", col=(1, 1, 1)); 
    # two totems: what it is, how old it is
    li = (.64, .53, .70)
    for x, seed, name, lev in ((108, 11, "Source", None), (1252, 12, "Decay", decay)):
        yy0, yy1 = 108, 548; reg = ((np.abs(gx_ - x) < 62 - 16 * np.abs(np.sin((gy_ - 90) / 74.))) & (gy_ > yy0) & (gy_ < yy1)).astype(np.float32); st = [((3, -205 + i * 88), -.5 if i % 2 else .55, 118, 1.7 if i % 2 else -1.7, 13) for i in range(5)]; f = mirrored(seed, x, 328, reg, st, 1500, 90, 34, .10, (1.4, 2.0))
        def tot(k): f(k, 1.25, .8); needle(k, x, 92, x, 566, 15)
        m = mask(tot); sh = np.roll(cv2.GaussianBlur(m, (0, 0), 8), (8, 6), (0, 1)); p.mul(1 - .5 * sh)
        if lev is None: p.over(m * .93, li)
        else: y = 566 - 474 * lev; f1 = smooth(-3, 3, Y - y - 3 * noise(9, 140)); p.over(m * f1 * .95, li); p.over(m * (1 - f1) * .55, (.13, .10, .15)); ed = chalk(m, 150, .6, .1) * (1 - f1); p.over(ed * .8, li); p.line((x - 74, y), (x - 50, y), w=1.4, col=(1, 1, 1)); p.line((x + 50, y), (x + 74, y), w=1.4, col=(1, 1, 1)); 
    p.lab("Source", 108, 596, col=(.95, .95, .97)); p.ital("Choir", 108, 616, 17, "c", col=(1, 1, 1)); p.lab("Decay", 1252, 596, col=(.95, .95, .97)); p.ital("10 years", 1252, 616, 17, "c", col=(1, 1, 1))
    for i, (t, q) in enumerate((("Tape", .42), ("Copies", .55), ("Dust", .30), ("Dropouts", .22), ("Bleach", .48), ("Warp", .35), ("Room", .60), ("Mix", 1.0))): x = 262 + i * 119.4; p.mul(1 - .45 * gauss(np.hypot(X - x, Y - 660), 40)); dial(p, x, 660, 30, q); p.ital(t, x, 714, 15.5, "c", col=(1, 1, 1))
    c.set_source_rgb(1, 1, 1); wordmark(c, 36, 26, 30)
    for i, t in enumerate(("Find", "Keep", "Shelf", "Drag")):
        x = 1070 + i * 72; p.lab(t, x, 47, col=(1, 1, 1), alpha=1 if i == 0 else .85)
        if i == 0: p.ring(x, 44, 25, 1.1, col=(1, 1, 1)); needle(c, x - 40, 44, x - 25, 44, 2); needle(c, x + 25, 44, x + 40, 44, 2)
    # frosted keys
    n = 36; kw = W / n; y0 = 752
    for i in range(n): g = cairo.LinearGradient(0, y0, 0, 850); g.add_color_stop_rgba(0, .8, .82, .88, .14); g.add_color_stop_rgba(1, .92, .93, .97, .42); c.rectangle(i * kw + .7, y0, kw - 1.4, 98); c.set_source(g); c.fill(); c.rectangle(i * kw + .7, y0, kw - 1.4, 1); c.set_source_rgba(1, 1, 1, .5); c.fill(); i < 8 and p.ital("I II III IV V VI VII VIII".split()[i], (i + .5) * kw, 840, 13, "c", col=(1, 1, 1))
    for i in range(n - 1):
        if i % 7 in (0, 1, 3, 4, 5): x = (i + 1) * kw - kw * .28; c.rectangle(x, y0, kw * .56, 58); c.set_source_rgba(.035, .03, .045, .93); c.fill(); c.rectangle(x, y0 + 56, kw * .56, 1); c.set_source_rgba(1, 1, 1, .25); c.fill()
    p.save(out)
if __name__ == "__main__": main(sys.argv[1])
