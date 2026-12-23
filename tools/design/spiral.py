# Design 2, the spiral: the window is a golden rectangle, every circle is an instrument, the spiral runs from today to forgotten.
import sys
from orna import *
from plate import seal, dial
def main(out, decay=.37):
    # curtains of light on old film
    st = cv2.resize(noise(16, 3, 40, PW) * .6 + noise(60, 4, 40, PW) * .8 + noise(5, 5, 40, PW) * .25, (PW, PH)); fall = noise(230, 6) * .5
    L = smooth(-.7, 2.0, st + 1.1 * gauss(X - 560, 300) + .7 * gauss(X - 1010, 150) - .2) * smooth(900, 60, Y + 120 * fall) * 1.0 + .22 * smooth(-.4, 1.8, st) * gauss(X - 240, 260) * gauss(Y - 640, 260)
    g = .035 + .60 * L ** 1.25; grain = noise(.7, 9); g = g + (.030 + .13 * np.sqrt(np.clip(g, 0, 1))) * grain * .55; dark = 1 - .62 * gauss(np.hypot(X - 425, Y - 430), 250) ** 1.0 * .9; g *= dark
    g *= 1 - .75 * smooth(262, 200, np.hypot(X - 1105, Y - 255)) * .75; g *= 1 - .8 * smooth(168, 130, np.hypot(X - 1190, Y - 680))
    p = Page(color(g, (.012, .013, .020), (.80, .89, .98))); c = p.c
    C = [(425, 425, 413), (1105, 255, 243), (1190, 680, 160), (935, 765, 77), (935, 595, 77)]
    for x in (850, 1020): p.line((x, 0 if x == 850 else 510), (x, 850), w=.6, alpha=.35)
    p.line((850, 510), (1360, 510), w=.6, alpha=.35); p.line((850, 680), (1020, 680), w=.6, alpha=.35)
    for i, (x, y, r) in enumerate(C):      # coloured edges like a bad scan
        d = np.hypot(X - x, Y - y); wob = .6 * noise(40, 70 + i); p.add(gauss(d - r - wob - .9, 1.1) * (.55 + .2 * grain), (1.0, .42, .26)); p.add(gauss(d - r - wob + .9, 1.1) * (.55 + .2 * grain), (.36, .40, 1.0)); p.add(gauss(d - r + 5, 9) * .10, (.5, .6, 1))
    # the spiral: line of time
    sp = []
    for cx, cy, r, a0, a1 in ((850, 850, 850, math.pi, 1.5 * math.pi), (850, 510, 510, 1.5 * math.pi, 2 * math.pi), (1020, 510, 340, 0, .5 * math.pi), (1020, 680, 170, .5 * math.pi, math.pi), (1020, 680, 170, math.pi, 1.5 * math.pi)):
        n = int(r * 1.2); sp += [(cx + r * math.cos(a), cy + r * math.sin(a)) for a in np.linspace(a0, a1, n)]
    sp = np.array(sp); ln = np.r_[0, np.cumsum(np.hypot(*np.diff(sp, axis=0).T))]; at = lambda u: (np.interp(u * ln[-1], ln, sp[:, 0]), np.interp(u * ln[-1], ln, sp[:, 1])); D = .06 + .80 * decay
    def path(k, u0, u1, w): k.set_line_width(w); k.new_path(); [k.line_to(*at(u)) for u in np.linspace(u0, u1, 500)]; k.stroke()
    a = mask(lambda k: path(k, 0, D, 2.6)); b = mask(lambda k: path(k, D, 1, 1.0)); br = crumble(np.full((PH, PW), .42, np.float32), 90)
    keep = 1 - .85 * smooth(172, 164, np.hypot(X - 1190, Y - 680)) - .85 * smooth(80, 74, np.hypot(X - 935, Y - 595)); b = b * keep
    p.add(cv2.GaussianBlur(a, (0, 0), 14) * .9 + cv2.GaussianBlur(a, (0, 0), 4) * .4, (.75, .85, 1)); p.over(np.clip(a, 0, 1) * .97, (.95, .97, .99)); p.over(b * br * .8, (.8, .84, .9))
    for t, u in (("today", .06), ("1 year", .20), ("50 years", .53), ("100 years", .66), ("forgotten", .86)):
        x, y = at(u); x2, y2 = at(u + .002); n = math.hypot(x2 - x, y2 - y); nx, ny = -(y2 - y) / n, (x2 - x) / n; c.set_source_rgb(1, 1, 1); needle(c, x - nx * 9, y - ny * 9, x + nx * 9, y + ny * 9, 2); 
        dx, dy, al = {"today": (16, 14, "l"), "1 year": (-14, -10, "r"), "50 years": (6, -14, "l"), "100 years": (-14, 6, "r"), "forgotten": (0, -13, "c")}[t]; p.ital(t, x + dx, y + dy, 15, al, alpha=.85)
    x, y = at(D); p.add(gauss(np.hypot(X - x, Y - y), 20) * .9, (.85, .92, 1)); c.set_source_rgb(1, 1, 1)
    for i in range(4): q = (30, 13)[i % 2]; an = i * math.pi / 2 + .5; needle(c, x - math.cos(an) * q, y - math.sin(an) * q, x + math.cos(an) * q, y + math.sin(an) * q, 4)
    # the find: a sigil of light with the wave around it
    R = np.hypot(np.arange(W)[None] - 425., np.arange(H)[:, None] - 385.); reg = (R < 232).astype(np.float32)
    fn = mirrored(21, 425, 385, reg, [((7, -170), 1.2, 300, .55, 6), ((4, 60), -.6, 260, -1.5, 9), ((4, -90), -.9, 240, 1.9, 9), ((4, 150), .2, 190, -1.9, 8)], 5200, 170, 26, .06)
    def whole(k): fn(k); needle(k, 425, 100, 425, 660, 9); needle(k, 425 - 262, 385, 425 + 262, 385, 6); needle(k, 425 - 80, 505, 425 + 80, 505, 5)
    m = mask(whole); cr = crumble(decay * (.15 + .95 * smooth(180, 640, Y + 60 * noise(60, 33))), 50); e = chalk(m, 44, 1.0, .25) * cr; p.add(cv2.GaussianBlur(m * cr, (0, 0), 7) * .20 + cv2.GaussianBlur(e, (0, 0), 3) * .8, (.80, .90, 1)); p.over(np.clip(e * 1.1, 0, 1), (.97, .98, 1))
    rng = np.random.default_rng(4); n = 288; wav = np.convolve(rng.random(n) * .5 + .5, np.ones(3) / 3, "same") * (.45 + .55 * np.abs(np.sin(np.arange(n) / n * 8 * math.pi)) ** .6 * (.6 + .4 * np.sin(np.arange(n) / 23.)))
    for i in range(n):
        t = i / n; an = -math.pi / 2 + 2 * math.pi * t
        if .345 < t < .655 or (rng.random() < decay * 1.3 * t * (t > .3)): continue
        l = 26 * wav[i]; on = .125 * .0 < t < .125; p.line((425 + math.cos(an) * (360 - l), 425 + math.sin(an) * (360 - l)), (425 + math.cos(an) * (360 + l * .75), 425 + math.sin(an) * (360 + l * .75)), w=1.3, col=(1, 1, 1), alpha=.95 if on else .50)
    p.ital("No. 0417", 425, 688, 14, "c", alpha=.75); p.ital("Winter Choir, found in a flooded chapel", 425, 712, 21, "c"); p.ital("F# minor    84 bpm    8 bars", 425, 734, 14, "c", alpha=.75)
    for i, t in enumerate(("Choir", "Strings", "Piano", "Box", "Organ", "Voice")): seal(p, 425 + (i - 2.5) * 54, 772 - abs(i - 2.5) ** 2 * 1.6, 17, 30 + i, i == 0)
    p.ital("Choir", 425, 822, 14, "c", alpha=.9)
    # decay
    x, y = 1105, 255; p.add(gauss(np.hypot(X - x, Y - y) - 150, 16) * .10, (.7, .82, 1))
    for i in range(101): an = -2.36 + 4.72 * i / 100; l = 14 if i % 25 == 0 else 7; p.line((x + math.sin(an) * 158, y - math.cos(an) * 158), (x + math.sin(an) * (158 + l), y - math.cos(an) * (158 + l)), w=1.1, col=(1, 1, 1), alpha=.95 if i <= decay * 100 else .28)
    dsk = np.hypot(X - x, Y - y); an = np.arctan2(Y - y, X - x); v = .045 + .50 * np.abs(np.cos(an + .95)) ** 26 + .16 * np.abs(np.cos(an - .35)) ** 30 + .012 * noise(1, 5, 1, 900)[0][(dsk * 3).astype(int).clip(0, 899)] * 2; dm = smooth(142, 141, dsk); v = np.where(dsk > 134, .10 + .7 * np.clip(-(np.cos(an) * .5 + np.sin(an) * .85), 0, 1) ** 2, v)
    p.s.flush(); p.a[..., :3] = np.clip(p.a[..., :3] * (1 - dm[..., None]) + color(v, (0, .003, .01), (.90, .95, 1)) * 255 * dm[..., None], 0, 255).astype(np.uint8); p.s.mark_dirty()
    an = -2.36 + 4.72 * decay; c.set_source_rgb(1, 1, 1); needle(c, x + math.sin(an) * 40, y - math.cos(an) * 40, x + math.sin(an) * 178, y - math.cos(an) * 178, 6); p.lab("Decay", x, y + 158, size=10); p.ital("10 years", x, y + 184, 20, "c")
    # ways to age, find, keep
    for i, (t, q) in enumerate((("Tape", .42), ("Copies", .55), ("Dust", .30), ("Gaps", .22), ("Bleach", .48), ("Warp", .35), ("Room", .60), ("Mix", 1.0))): an = 2 * math.pi * i / 8 - math.pi / 2 + math.pi / 8; x, y = 1190 + math.cos(an) * 104, 672 + math.sin(an) * 104; dial(p, x, y, 21, q); p.ital(t, x, y + 38, 13.5, "c", alpha=.92)
    p.ital("how it", 1190, 676, 15, "c", alpha=.7); p.ital("ages", 1190, 692, 15, "c", alpha=.7)
    p.add(gauss(np.hypot(X - 935, Y - 595) - 70, 16) * .30, (.8, .9, 1)); c.set_source_rgb(1, 1, 1); needle(c, 935, 535, 935, 578, 3); needle(c, 935, 612, 935, 655, 3); p.lab("Find", 935, 600, size=12, col=(1, 1, 1))
    p.lab("Keep", 935, 752, size=9.5); p.line((905, 764), (965, 764), alpha=.4); p.lab("Drag", 935, 784, size=9.5); c.set_source_rgb(1, 1, 1); wordmark(c, 20, 18, 21); p.save(out)
if __name__ == "__main__": main(sys.argv[1])
