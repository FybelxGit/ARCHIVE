# Design 1, the plate: the found recording is engraved into black metal; the line of light is its age.   python3 plate.py out.jpg [decay 0..1] [strip]
import sys
from orna import *
def engraving(seed, x0=70, x1=1290, yc=292, amp=172):
    r = np.random.default_rng(seed); t = np.linspace(0, 1, 9); a = np.interp(np.arange(W), x0 + (x1 - x0) * np.linspace(0, 1, 17), np.r_[.12, .55, .95, .5, .8, 1, .62, .42, .9, 1, .7, .5, .82, .95, .6, .38, .1])
    a = cv2.GaussianBlur(a.astype(np.float32)[None], (0, 0), 16)[0] * amp; gx, gy = np.meshgrid(np.arange(W), np.arange(H)); region = ((np.abs(gy - yc) < a) & (gx > x0) & (gx < x1)).astype(np.float32)
    o = Ornament(seed); s = np.linspace(0, 1, 700); q = np.stack([x0 + (x1 - x0) * s, yc + 34 * np.sin(s * 9.5 + .4) * np.sin(np.pi * s) ** .5], 1); d = np.gradient(q, axis=0); an = np.arctan2(d[:, 1], d[:, 0]); o.t.append((q, an, 7.5, 2)); cv2.polylines(o.occ, [np.round(q).astype(np.int32)], False, 1, 8)
    fl = [(268, 214, 25), (520, 372, 21), (735, 190, 28), (782, 382, 20), (1010, 222, 23)]
    for x, y, k in fl: cv2.circle(o.occ, (x, y), k + 3, 1, -1)
    o.grow(region, 16000, 300, 17, .05, .050, c=(1.5, 2.3)); return o, a, fl
def main(out, decay=.38, seed=7):
    o, a, fl = engraving(seed)
    def body(c):
        q, an, w, _ = o.t[0]; o.t[0] = (q, an, 0, 1); o.draw(c); o.t[0] = (q, an, w, 2); s = np.linspace(0, 1, len(q)); wd = 4.2 * np.sin(np.pi * s) ** .35
        c.new_path(); [c.line_to(q[i, 0] - math.sin(an[i]) * wd[i], q[i, 1] + math.cos(an[i]) * wd[i]) for i in range(len(q))]; [c.line_to(q[i, 0] + math.sin(an[i]) * wd[i], q[i, 1] - math.cos(an[i]) * wd[i]) for i in reversed(range(len(q)))]; c.fill(); [flower(c, *f, turn=f[0]) for f in fl]
    def cuts(c): o.veins(c, .55); c.set_line_width(.6); [flower(c, *f, turn=f[0], part=1) for f in fl]; [(c.arc(f[0], f[1], f[2] * .17, 0, 7), c.stroke()) for f in fl]
    m, v = mask(body), mask(cuts)
    loc = np.clip(decay * 1.75 * smooth(60, 1460, X) ** 1.5 + decay * .16, 0, 1.2); k = crumble(loc, 40); mk = m * k
    # ground: hammered inside the picture, brushed outside
    A = np.interp(X[0], np.arange(W), a)[None]; inside = smooth(1.12, .72, np.abs(Y - 292) / (A + 8)) * smooth(60, 120, X) * smooth(1300, 1240, X)
    cells = noise(3.0, 11) + .5 * noise(1.5, 12); h = height(mk, 3.4) * 1.0 - v * mk * 2.4 + cells * .85 * inside * (1 - mk) * (.45 + .55 * k); spec, t = shine(h, soft=.75)
    B = brushed(5); band = Y - (592 - (X - 680) * .0); light = gauss(X - 560, 520) * gauss(Y - 270, 260)
    g = .040 + .012 * B * .6 + .05 * light * (1 + .25 * B) + .012 * noise(1.0, 8) * .5
    amb = .62 + .78 * light + .18 * gauss(X - 1120, 260) * gauss(Y - 330, 200)
    g = g * (1 - .45 * inside) + mk * amb * (.10 + .26 * np.clip(t, 0, 1)) + spec * amb * (mk * 1.15 + inside * .60 * (1 - mk)) * (.96 - .35 * np.clip(loc, 0, 1)); sh = cv2.GaussianBlur(mk, (0, 0), 5); g *= 1 - .5 * np.clip(np.roll(sh, (5, 4), (0, 1)) - mk, 0, 1)
    # dust and scratches of the years
    dust = (noise(1.1, 60) > 3.25 - 1.0 * np.clip(loc, 0, 1)) * smooth(0, .6, loc) * inside; g += cv2.GaussianBlur(dust.astype(np.float32), (0, 0), .7) * .5
    # the line of light, warmest where the needle of time stands
    hx = 150 + 1060 * decay; streak = gauss(Y - 575, 1.5 + 2.6 * gauss(X - hx, 150)) * (.30 + .95 * gauss(X - hx, 210)) + gauss(Y - 575, 34) * (.55 + .30 * B * .55) * gauss(X - hx, 330) * .62; streak *= smooth(96, 170, X) * smooth(1264, 1190, X); g = g + np.clip(streak, 0, 1.4)
    img = color(g, (.0, .003, .010), (.955, .965, 1.0)); tint = (.5 + .5 * np.sin(X * .006 + Y * .004))[..., None] * (spec * mk)[..., None] * np.array([.13, .0, .10], np.float32); p = Page(img + tint * .8)
    # lower part: a second sheet
    c = p.c; p.mul(1 - .55 * smooth(628, 634, Y)); p.line((0, 630), (W, 630), alpha=.35)
    c.set_source_rgb(.90, .92, .95); wordmark(c, 34, 24, 30)
    p.ital("No. 0417", 680, 34, 14, "c", alpha=.66); p.ital("Winter Choir, found in a flooded chapel", 680, 56, 20, "c")
    for i, t in enumerate(("Find", "Keep", "Shelf")):
        x = 1130 + i * 72; p.lab(t, x, 44, col=(1, 1, 1) if i == 0 else (.72, .74, .78)); 
        if i == 0: p.ring(x, 41, 25, .9, alpha=.9); needle(c, x - 40, 41, x - 25, 41, 2); needle(c, x + 25, 41, x + 40, 41, 2)
    for i, (t, x) in enumerate((("F# minor", 80), ("84 bpm", 150), ("8 bars", 214))): p.ital(t, x, 104, 14, "c", alpha=.75)
    p.ital("drag into the song", 1284, 104, 14, "r", alpha=.75); p.line((1290, 100), (1306, 100), (1301, 96), alpha=.7); p.line((1306, 100), (1301, 104), alpha=.7)
    # slices
    cut = [70, 212, 372, 520, 676, 838, 980, 1130, 1290]
    for i, x in enumerate(cut):
        if 0 < i < 8: c.set_source_rgba(.85, .87, .9, .55); needle(c, x, 112, x, 142, 1.8); needle(c, x, 446, x, 478, 1.8)
        if i < 8: p.ital("I II III IV V VI VII VIII".split()[i], (x + cut[i + 1]) / 2, 494, 14, "c", alpha=1 if i == 3 else .55)
    p.add(gauss(X - 596, .8) * smooth(118, 160, Y) * smooth(470, 430, Y) * .7 + gauss(X - 596, 16) * smooth(118, 200, Y) * smooth(470, 390, Y) * .10)
    # years
    for t, u in (("today", 0), ("1 year", .18), ("10 years", .38), ("50 years", .62), ("100 years", .82), ("forgotten", 1)): x = 150 + 1060 * u; p.line((x, 588), (x, 594), alpha=.6); p.ital(t, x, 612, 15 if abs(u - decay) < .03 else 14, "c", alpha=1 if abs(u - decay) < .03 else .6)
    c.set_source_rgb(1, 1, 1); needle(c, hx, 536, hx, 612 - 26, 3.4); needle(c, hx - 15, 575, hx + 15, 575, 2.4); p.lab("Decay", hx + 12, 546, "l")
    # sources: engraved seals, and the seven ways to age
    p.lab("Source", 66, 662, "l", alpha=.7); p.lab("How it ages", 640, 662, "l", alpha=.7)
    for i, t in enumerate(("Choir", "Strings", "Piano", "Music box", "Organ", "Voice")): seal(p, 92 + i * 84, 704, 25, 30 + i, i == 0); p.ital(t, 92 + i * 84, 750, 14, "c", alpha=1 if i == 0 else .62)
    for i, (t, q) in enumerate((("Tape", .42), ("Copies", .55), ("Dust", .30), ("Dropouts", .22), ("Bleach", .48), ("Warp", .35), ("Room", .60), ("Mix", 1.0))): dial(p, 668 + i * 84, 704, 25, q); p.ital(t, 668 + i * 84, 750, 14, "c", alpha=.85)
    keys(p, 772, 78, ()); p.save(out)
def seal(p, x, y, r, seed, on):
    c = p.c; p.ring(x, y, r, 1.0 if on else .7, alpha=1 if on else .42); rr = np.random.default_rng(seed); c.set_source_rgba(.95, .96, 1, 1 if on else .55)
    n = 2 + seed % 3; needle(c, x, y - r * 1.32, x, y + r * 1.32, 2.2)
    for k in range(n):
        y0 = -.5 + .95 * k / n; L = rr.uniform(.75, 1.05); th = rr.uniform(-.7, .5); cu = rr.uniform(.7, 1.5) * (1 if rr.random() < .6 else -1)
        for m in (1, -1):
            q, a = curl(np.array([0, y0 * r]), th, L * r * 1.25, cu, .1, 50); s = np.linspace(0, 1, 50); d = 2.6 * np.sin(np.pi * np.clip(s * .9 + .1, 0, 1)) ** .8 / 2; c.new_path()
            if np.abs(q).max() > r * .93: q *= r * .93 / np.abs(q).max()
            [c.line_to(x + m * (q[i, 0] - math.sin(a[i]) * d[i]), y + q[i, 1] + math.cos(a[i]) * d[i]) for i in range(50)]; [c.line_to(x + m * (q[i, 0] + math.sin(a[i]) * d[i]), y + q[i, 1] - math.cos(a[i]) * d[i]) for i in reversed(range(50))]; c.fill()
    if on: p.add(gauss(np.hypot(X - x, Y - y) - r, 7) * .20)
def dial(p, x, y, r, v, dark=True):
    c = p.c; g = cairo.LinearGradient(x - r, y - r, x + r, y + r)
    for i in range(13): a = -2.36 + 4.72 * i / 12; p.line((x + math.sin(a) * (r + 3), y - math.cos(a) * (r + 3)), (x + math.sin(a) * (r + 6.5), y - math.cos(a) * (r + 6.5)), w=.7, alpha=.9 if i / 12 <= v + .01 else .3)
    q = r * .84; n = int(q * 2 * S); yy_, xx_ = np.mgrid[0:n, 0:n].astype(np.float32); u = (xx_ - n / 2 + .5) / (n / 2); w = (yy_ - n / 2 + .5) / (n / 2); R = np.hypot(u, w); an = np.arctan2(w, u)
    turn = np.random.default_rng(int(x)).standard_normal(2 * n).astype(np.float32); turn = np.convolve(turn, [.25, .5, .25], "same"); f = .07 + .62 * np.abs(np.cos(an + .85)) ** 14 + .16 * np.abs(np.cos(an - .5)) ** 20 + .018 * turn[(R * n).astype(int).clip(0, 2 * n - 1)]; f = np.where(R > .90, .10 + .75 * np.clip(-(u * .5 + w * .85), 0, 1) ** 2, f); al = np.clip((1 - R) * n / 2, 0, 1)[..., None]
    p.s.flush(); x0, y0 = int(round(x * S - n / 2)), int(round(y * S - n / 2)); z = p.a[y0:y0 + n, x0:x0 + n, :3]; z[:] = np.clip(z * (1 - al) + color(f, (.0, .003, .01), (.95, .965, 1)) * 255 * al, 0, 255).astype(np.uint8); p.s.mark_dirty()
    a = -2.36 + 4.72 * v; c.set_source_rgb(1, 1, 1); needle(c, x + math.sin(a) * q * .15, y - math.cos(a) * q * .15, x + math.sin(a) * q * 1.05, y - math.cos(a) * q * 1.05, 3.0)
def keys(p, y, h, down=(), n=36, x=0, w=W):
    c = p.c; kw = w / n
    for i in range(n):
        d = i in down; g = cairo.LinearGradient(0, y, 0, y + h); g.add_color_stop_rgb(0, *((.10, .105, .12) if not d else (.45, .47, .52))); g.add_color_stop_rgb(1, *((.19, .195, .215) if not d else (.93, .945, .98))); c.rectangle(x + i * kw + .5, y, kw - 1, h); c.set_source(g); c.fill(); c.set_source_rgba(1, 1, 1, .16); c.rectangle(x + i * kw + .5, y, kw - 1, .8); c.fill()
        if i < 8: p.ital("I II III IV V VI VII VIII".split()[i], x + (i + .5) * kw, y + h - 9, 12, "c", alpha=.8)
    for i in range(n - 1):
        if i % 7 in (0, 1, 3, 4, 5): X0 = x + (i + 1) * kw - kw * .28; g = cairo.LinearGradient(X0, 0, X0 + kw * .56, 0); g.add_color_stop_rgb(0, .11, .115, .13); g.add_color_stop_rgb(.2, .015, .017, .022); g.add_color_stop_rgb(1, .03, .033, .04); c.rectangle(X0, y, kw * .56, h * .60); c.set_source(g); c.fill()
if __name__ == "__main__": main(sys.argv[1], float(sys.argv[2]) if len(sys.argv) > 2 else .38)
