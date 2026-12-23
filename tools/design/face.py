# Everything on the panel that never moves: face_night.jpg, face_day.jpg and Seals.inc.   python3 face.py ../../Source
import sys
from ratio import *
def capless(p, x, y, r):     # the cap alone; ticks and needles are drawn by the plug-in
    keep = (p.n, p.ln); p.n = p.ln = lambda *a, **k: None; knob(p, x, y, r, 0); p.n, p.ln = keep
def face(k):
    g, L = ground(k, 330, 1090); g = g * (1 - (.04 if k.day else .22)) + (.02 if k.day else 0); yb = 525
    far = np.clip(gauss((Y - 285) / 1.0, 178) * smooth(-40, 150, X) * smooth(1400, 1210, X) * 1.25, 0, 1); g = g + (.80 - g) * far * .70 if k.day else .030 + (g - .030) * (1 - .90 * far)
    g = g * (1 - (.09 if k.day else .55) * smooth(yb, yb + 1, Y)); p = P2(paint(k, g.astype(np.float32), np.zeros((PH, PW), np.float32)), k)
    for i, x in enumerate(np.linspace(70, 1290, 9)):
        if 0 < i < 8: p.n(x, 88, x, 116, 1.8, .6); p.n(x, 454, x, 482, 1.8, .6)
    p.ink(); wordmark(p.c, 34, 24, 30); p.l("Shelf", 1270, 30.5, 9.5); x0, x1 = 517.5, 842.5; grid(p, (x0, yb, x0, 850), (x1, yb, x1, 850)); p.ln((0, yb), (W, yb), w=1.0, a=.45)
    for s_, X0 in ((-1, x0), (1, x1)):
        S1, S2, S3 = 325, 200, 125; f = lambda a, b: (X0 + s_ * a, yb + b); pts = []
        for cx, cy, r, a in ((S1, 325, S1, 2), (S1, S2, S2, 3), (S1 + S2 - S3, S2, S3, 4), (S1 + 75, S2 + 50, 75, 5)): pts += [f(cx + r * math.cos(b), cy + r * math.sin(b)) for b in np.linspace(a * math.pi / 2, (a + 1) * math.pi / 2, int(r * 1.3))]
        q2 = np.array(pts); l = np.r_[0, np.cumsum(np.hypot(*np.diff(q2, axis=0).T))]; l = l + np.arange(len(l)) * 1e-6; at = (lambda u, q2=q2, l=l: np.array([np.interp(u * l[-1], l, q2[:, 0]), np.interp(u * l[-1], l, q2[:, 1])]))
        cs = f(S1 / 2, 162.5); hide = np.clip(1 - .93 * smooth(154, 148, np.hypot(X - cs[0], Y - cs[1])), 0, 1); timeline(p, at, .06, hide, 1.0, 1.2); grid(p, (*f(S1, 0), *f(S1, 325)), (*f(S1, S2), *f(520, S2)))
    for x, y, r, n in ((680, 687.5, 153, 70), (355, 687.5, 153, 71), (1005, 687.5, 153, 72), (92.5, 625, 87, 73), (1267.5, 625, 87, 74), (92.5, 787, 55, 75), (1267.5, 787, 55, 76)): p.fringe(x, y, r, n)
    capless(p, 680, 676, 98); p.l("Decay", 680, 800, 10); p.t("source", 355, 690, 15, "c", .75); p.t("how it", 1005, 684, 15, "c", .75); p.t("ages", 1005, 700, 15, "c", .75)
    for i, (t, q) in enumerate(AGE): a = 2 * math.pi * (i + .5) / 8 - math.pi / 2; x, y = 1005 + math.cos(a) * 100, 680 + math.sin(a) * 100; capless(p, x, y, 20); p.t(t, x, y + 37, 13.5, "c", .92)
    return p
def seals(out):
    """the six marks as polygons on a circle of radius 1000"""
    L = []
    for i in range(6):
        g = np.random.default_rng(30 + i); m = 2 + (30 + i) % 3; polys = []
        for j in range(m):
            r = 22.; y0 = -.5 + .95 * j / m; l = g.uniform(.75, 1.05); th = g.uniform(-.7, .5); cu = g.uniform(.7, 1.5) * (1 if g.random() < .6 else -1); q, a = curl(np.array([0, y0 * r]), th, l * r * 1.25, cu, .1, 50); q *= min(1, r * .93 / np.abs(q).max()); d = 2.6 * np.sin(np.pi * np.clip(np.linspace(0, 1, 50) * .9 + .1, 0, 1)) ** .8 / 2; k = list(range(0, 50, 3)) + [49]
            polys.append([(q[z, 0] - math.sin(a[z]) * d[z], q[z, 1] + math.cos(a[z]) * d[z]) for z in k] + [(q[z, 0] + math.sin(a[z]) * d[z], q[z, 1] - math.cos(a[z]) * d[z]) for z in reversed(k)])
        L.append("{ " + ", ".join("{ " + ", ".join(f"{int(round(x / 22 * 1000))},{int(round(y / 22 * 1000))}" for x, y in q) + " }" for q in polys) + " },")
    open(out, "w").write("\n".join(L) + "\n")
if __name__ == "__main__":
    o = sys.argv[1]; seals(o + "/Seals.inc")
    for n, d in (("night", False), ("day", True)): p = face(Look(d)); p.s.flush(); cv2.imwrite(f"{o}/assets/face_{n}.jpg", p.a[..., :3], [cv2.IMWRITE_JPEG_QUALITY, 90])
