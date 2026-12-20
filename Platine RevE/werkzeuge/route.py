#!/usr/bin/env python3
"""Routet idleup.kicad_pcb (ohne Leiterbahnen) -> routed.kicad_pcb. Raster 0,05 mm, 2 Lagen."""
import pcbnew, ctypes, numpy as np, sys, math, random, time, pickle
NX, NY, G = 1081, 801, 0.05
X0, Y0 = 100.0, 100.0
NC = NX * NY
lib = ctypes.CDLL('/home/claude/router/librouter.so')
P16 = np.ctypeslib.ndpointer(np.int16, flags='C_CONTIGUOUS')
P8 = np.ctypeslib.ndpointer(np.uint8, flags='C_CONTIGUOUS')
P32 = np.ctypeslib.ndpointer(np.int32, flags='C_CONTIGUOUS')
D = ctypes.c_double; I = ctypes.c_int
lib.paint_seg.argtypes = [P16, P16, D, D, D, D, D, I]
lib.paint_rect.argtypes = [P16, P16, D, D, D, D, D, I]
lib.route.argtypes = [P16, P16, P16, P16, P16, P16, P16, P16, P8, P8, P8, I, I, I, I, I, I, P32, I]
lib.route.restype = I

CLR, HW, VR = 0.20, 0.15, 0.30          # Abstand, halbe Leiterbahnbreite, Via-Radius
MT, MV = 0.04, 0.02                      # Rasterzuschlag
RT = CLR + HW + MT                       # Leiterbahnmitte zu fremdem Kupferrand
RV = CLR + VR + MV                       # Via-Mitte zu fremdem Kupferrand
BLOCK = 32000

src = sys.argv[1]; dst = sys.argv[2]; seed = int(sys.argv[3]) if len(sys.argv) > 3 else 1
random.seed(seed)
b = pcbnew.LoadBoard(src)
F, B = pcbnew.F_Cu, pcbnew.B_Cu

class Grid:
    def __init__(s): s.a = np.zeros((2, NC), np.int16); s.b = np.zeros((2, NC), np.int16)
    def rect(s, l, x0, y0, x1, y1, r, n): lib.paint_rect(s.a[l], s.b[l], x0 - X0, y0 - Y0, x1 - X0, y1 - Y0, r, n)
    def seg(s, l, x0, y0, x1, y1, r, n): lib.paint_seg(s.a[l], s.b[l], x0 - X0, y0 - Y0, x1 - X0, y1 - Y0, r, n)
    def clear(s): s.a[:] = 0; s.b[:] = 0

Pg, PVg, Tg, TVg = Grid(), Grid(), Grid(), Grid()
vf_static = np.zeros(NC, np.uint8)

# ---------- Pads ----------
netid = {}; netname = {}
def nid(name):
    if name not in netid: netid[name] = len(netid) + 1; netname[netid[name]] = name
    return netid[name]
pads = []     # dict: net, layers, shape, geometry, cells
unn = 20000
yy, xx = np.mgrid[0:NY, 0:NX]
px_mm = X0 + xx * G; py_mm = Y0 + yy * G

def disk(mask, cx, cy, r):
    ix0 = max(0, int((cx - r - X0) / G) - 1); ix1 = min(NX - 1, int((cx + r - X0) / G) + 2)
    iy0 = max(0, int((cy - r - Y0) / G) - 1); iy1 = min(NY - 1, int((cy + r - Y0) / G) + 2)
    sub = (px_mm[iy0:iy1 + 1, ix0:ix1 + 1] - cx) ** 2 + (py_mm[iy0:iy1 + 1, ix0:ix1 + 1] - cy) ** 2 <= r * r
    m = mask.reshape(NY, NX); m[iy0:iy1 + 1, ix0:ix1 + 1] |= sub.astype(np.uint8)

for f in b.GetFootprints():
    for p in f.Pads():
        pos = p.GetPosition(); cx, cy = pcbnew.ToMM(pos.x), pcbnew.ToMM(pos.y)
        sx, sy = pcbnew.ToMM(p.GetSize().x), pcbnew.ToMM(p.GetSize().y)
        rot = round(p.GetOrientationDegrees()) % 180
        if rot == 90: sx, sy = sy, sx
        drill = pcbnew.ToMM(p.GetDrillSize().x)
        name = p.GetNetname()
        tht = p.GetAttribute() in (pcbnew.PAD_ATTRIB_PTH, pcbnew.PAD_ATTRIB_NPTH)
        npth = p.GetAttribute() == pcbnew.PAD_ATTRIB_NPTH
        layers = [0, 1] if tht else ([0] if p.IsOnLayer(F) else [1])
        if npth:
            for l in (0, 1):
                Pg.seg(l, cx, cy, cx, cy, drill / 2 + 0.25 + HW + MT, BLOCK)
                PVg.seg(l, cx, cy, cx, cy, drill / 2 + 0.25 + VR + MV, BLOCK)
            disk(vf_static, cx, cy, drill / 2 + 0.5 + 0.15)
            continue
        if name == '':
            unn += 1; n = unn
        else:
            n = nid(name)
        circ = p.GetShape() == pcbnew.PAD_SHAPE_CIRCLE or (tht and abs(sx - sy) < 1e-6 and p.GetShape() != pcbnew.PAD_SHAPE_RECT)
        cells = []
        for l in layers:
            if circ:
                R = sx / 2
                Pg.seg(l, cx, cy, cx, cy, R + RT, n); PVg.seg(l, cx, cy, cx, cy, R + RV, n)
            else:
                Pg.rect(l, cx - sx / 2, cy - sy / 2, cx + sx / 2, cy + sy / 2, RT, n)
                PVg.rect(l, cx - sx / 2, cy - sy / 2, cx + sx / 2, cy + sy / 2, RV, n)
        # Via-Verbot: nicht in/an Pads
        if circ: disk(vf_static, cx, cy, sx / 2 + VR + 0.05 if not tht else max(sx / 2 + VR + 0.05, drill / 2 + 0.5 + 0.15))
        else:
            m = (np.abs(px_mm - cx) <= sx / 2 + VR + 0.05) & (np.abs(py_mm - cy) <= sy / 2 + VR + 0.05)
            vf_static |= m.reshape(-1).astype(np.uint8)
        if n < 20000:
            # Anschlusszellen: Pad-Inneres, um HW geschrumpft (mind. Mittellinie)
            shx = max(sx / 2 - HW, 0.03); shy = max(sy / 2 - HW, 0.03)
            if circ: m = (px_mm - cx) ** 2 + (py_mm - cy) ** 2 <= max(sx / 2 - HW, 0.05) ** 2
            else: m = (np.abs(px_mm - cx) <= shx) & (np.abs(py_mm - cy) <= shy)
            idx = np.flatnonzero(m.reshape(-1))
            pads.append(dict(net=n, layers=layers, idx=idx, cx=cx, cy=cy, ref=f.GetReference(), num=p.GetNumber(), tht=tht))

# Platinenrand (abgerundetes Rechteck 54 x 40, r = 2)
hx, hy, rad = 27.0, 20.0, 2.0
qx = np.abs(px_mm - (X0 + hx)) - (hx - rad); qy = np.abs(py_mm - (Y0 + hy)) - (hy - rad)
sd = np.sqrt(np.maximum(qx, 0) ** 2 + np.maximum(qy, 0) ** 2) + np.minimum(np.maximum(qx, qy), 0) - rad
inside = -sd
EDGE = 0.8      # Sperrflaeche am Rand
edge_t = (inside < EDGE + HW + 0.05).reshape(-1); edge_v = (inside < EDGE + VR + 0.05).reshape(-1)
for l in (0, 1):
    Pg.a[l][edge_t] = BLOCK; PVg.a[l][edge_v] = BLOCK
vf_static |= edge_v.astype(np.uint8)

# ---------- Netze ----------
nets = {}
for i, p in enumerate(pads): nets.setdefault(p['net'], []).append(i)
nets = {n: v for n, v in nets.items() if len(v) > 1}
GND = netid.get('GND')

class Route:           # ein Netz: Segmente + Vias + verbundene Pads
    def __init__(s): s.segs = []; s.vias = []; s.done = False
routes = {n: Route() for n in nets}
vf_dyn = np.zeros(NC, np.uint8)

def paint_route(n):
    r = routes[n]
    for (l, x0, y0, x1, y1) in r.segs:
        Tg.seg(l, x0, y0, x1, y1, HW + RT, n); TVg.seg(l, x0, y0, x1, y1, HW + RV, n)
    for (x, y) in r.vias:
        for l in (0, 1):
            Tg.seg(l, x, y, x, y, VR + RT, n); TVg.seg(l, x, y, x, y, VR + RV, n)
        disk(vf_dyn, x, y, 2 * 0.15 + 0.5)          # Loch-zu-Loch 0,5 mm

def rebuild():
    Tg.clear(); TVg.clear(); vf_dyn[:] = 0
    for n in routes: paint_route(n)

PgL, PVgL = Grid(), Grid()
locked = set()
def rebuild_locked():
    PgL.a[:] = Pg.a; PgL.b[:] = Pg.b; PVgL.a[:] = PVg.a; PVgL.b[:] = PVg.b
    for n in locked:
        r = routes[n]
        for (l, x0, y0, x1, y1) in r.segs:
            PgL.seg(l, x0, y0, x1, y1, HW + RT, n); PVgL.seg(l, x0, y0, x1, y1, HW + RV, n)
        for (x, y) in r.vias:
            for l in (0, 1):
                PgL.seg(l, x, y, x, y, VR + RT, n); PVgL.seg(l, x, y, x, y, VR + RV, n)
path = np.zeros(200000, np.int32)
def cell_xy(c):
    i = c % NC; return X0 + (i % NX) * G, Y0 + (i // NX) * G

def tree_mask(n):
    """Zellen des bereits verbundenen Teilbaums: erstes Pad + alles, was daran haengt."""
    return None

def route_net(n, soft_allowed=True):
    """Verbindet alle Pads des Netzes. Rueckgabe: Menge herausgeworfener Netze (bei soft) oder None bei Fehlschlag."""
    r = routes[n]; r.segs = []; r.vias = []; r.done = False
    pl = nets[n]
    # Start: Pad nahe am Schwerpunkt
    mx = sum(pads[i]['cx'] for i in pl) / len(pl); my = sum(pads[i]['cy'] for i in pl) / len(pl)
    start = min(pl, key=lambda i: (pads[i]['cx'] - mx) ** 2 + (pads[i]['cy'] - my) ** 2)
    srcm = np.zeros(2 * NC, np.uint8); dstm = np.zeros(2 * NC, np.uint8)
    owner = {}
    def add_pad(i, m, val=1):
        for l in pads[i]['layers']: m[l * NC + pads[i]['idx']] = val
    add_pad(start, srcm)
    todo = [i for i in pl if i != start]
    for i in todo: add_pad(i, dstm)
    ripped = set()
    gnd = (n == GND)
    viac, c0, c1 = (250, 11, 10) if gnd else (700, 10, 13)
    while todo:
        ln = lib.route(PgL.a, PgL.b, Tg.a, Tg.b, PVgL.a, PVgL.b, TVg.a, TVg.b, (vf_static | vf_dyn),
                       srcm, dstm, n, 0, viac, c0, c1, 0, path, len(path))
        if ln == 0:
            if not soft_allowed: return None
            vown = vf_static.copy()
            for (vx, vy) in r.vias: disk(vown, vx, vy, 0.8)
            ln = lib.route(PgL.a, PgL.b, Tg.a, Tg.b, PVgL.a, PVgL.b, TVg.a, TVg.b, vown,
                           srcm, dstm, n, 1, viac, c0, c1, 4000, path, len(path))
            if ln == 0:
                print('  kein Weg (auch nicht mit Verdraengen) fuer', netname[n], 'offen:', [(pads[i]['ref'], pads[i]['num']) for i in todo][:8])
                return None
            # gekreuzte Netze bestimmen
            victims = set()
            cells = path[:ln]
            for k in range(ln):
                c = int(cells[k]); l = c // NC; i = c % NC
                via = (k + 1 < ln and int(cells[k + 1]) % NC == i and int(cells[k + 1]) // NC != l)
                for g, ls in ((Tg, [l]),) + (((TVg, [0, 1]), (Tg, [0, 1])) if via else ()):
                    for q in ls:
                        for v in (int(g.a[q][i]), int(g.b[q][i])):
                            if v and v != n and v < 20000 and v not in locked: victims.add(v)
            if not victims:
                print('  keine Verdraenger fuer', netname[n], 'offen:', [(pads[i]['ref'], pads[i]['num']) for i in todo][:6])
                return None
            for v in victims:
                routes[v].segs = []; routes[v].vias = []; routes[v].done = False
            ripped |= victims
            rebuild()
            for (l, x0, y0, x1, y1) in r.segs:
                Tg.seg(l, x0, y0, x1, y1, HW + RT, n); TVg.seg(l, x0, y0, x1, y1, HW + RV, n)
            continue      # erneut hart versuchen
        cells = [int(c) for c in path[:ln]]
        # Zielpad bestimmen
        c0_ = cells[0]
        hit = None
        for i in todo:
            l0 = c0_ // NC
            if l0 in pads[i]['layers'] and (c0_ % NC) in pads[i]['_set']: hit = i; break
        assert hit is not None
        # Pfad -> Segmente/Vias
        segs = []; vias = []
        k = 0
        while k < ln - 1:
            ca, cb = cells[k], cells[k + 1]
            la, lb = ca // NC, cb // NC
            xa, ya = cell_xy(ca); xb, yb = cell_xy(cb)
            if la != lb:
                vias.append((xa, ya)); k += 1; continue
            dx, dy = round((xb - xa) / G), round((yb - ya) / G)
            j = k + 1
            while j < ln - 1:
                cc, cd = cells[j], cells[j + 1]
                if cc // NC != cd // NC: break
                x1, y1 = cell_xy(cc); x2, y2 = cell_xy(cd)
                if (round((x2 - x1) / G), round((y2 - y1) / G)) != (dx, dy): break
                j += 1
            xe, ye = cell_xy(cells[j])
            segs.append((la, xa, ya, xe, ye)); k = j
        r.segs += segs; r.vias += vias
        for (l, x0, y0, x1, y1) in segs:
            Tg.seg(l, x0, y0, x1, y1, HW + RT, n); TVg.seg(l, x0, y0, x1, y1, HW + RV, n)
        for (x, y) in vias:
            for l in (0, 1):
                Tg.seg(l, x, y, x, y, VR + RT, n); TVg.seg(l, x, y, x, y, VR + RV, n)
            disk(vf_dyn, x, y, 0.8)
        # Baum erweitern
        for c in cells: srcm[c] = 1
        add_pad(hit, srcm); add_pad(hit, dstm, 0)
        todo.remove(hit)
        # ueberlappende Pads desselben Netzes (z. B. Via-Pads im Befestigungsloch) gelten als verbunden
        changed = True
        while changed:
            changed = False
            for i in list(todo):
                if any(srcm[l * NC + pads[i]['idx']].any() for l in pads[i]['layers']):
                    add_pad(i, srcm); add_pad(i, dstm, 0); todo.remove(i); changed = True
        for i in todo: add_pad(i, dstm)
    r.done = True
    return ripped

for p in pads: p['_set'] = set(p['idx'].tolist())

if len(sys.argv) > 4 and sys.argv[4] == 'check':
    bad = 0
    for n in nets:
        for i in nets[n]:
            srcm = np.zeros(2 * NC, np.uint8); dstm = np.zeros(2 * NC, np.uint8)
            for l in pads[i]['layers']: srcm[l * NC + pads[i]['idx']] = 1
            for j in nets[n]:
                if j != i and pads[j]['ref'] != pads[i]['ref']:
                    for l in pads[j]['layers']: dstm[l * NC + pads[j]['idx']] = 1
            dstm[srcm > 0] = 0
            if dstm.sum() == 0: continue
            ln = lib.route(Pg.a, Pg.b, Tg.a, Tg.b, PVg.a, PVg.b, TVg.a, TVg.b, vf_static, srcm, dstm, n, 1, 300, 10, 10, 4000, path, len(path))
            if ln == 0: bad += 1; print('EINGESCHLOSSEN', netname[n], pads[i]['ref'], pads[i]['num'], pads[i]['cx'], pads[i]['cy'], len(pads[i]['idx']))
    print('check fertig, eingeschlossen:', bad); sys.exit(0)

def span(n):
    xs = [pads[i]['cx'] for i in nets[n]]; ys = [pads[i]['cy'] for i in nets[n]]
    return (max(xs) - min(xs)) + (max(ys) - min(ys))
PWR = [netid[x] for x in ('+3V3', '+5V', '+12V_SW', 'VDDA') if x in netid]
order = sorted([n for n in nets if n != GND and n not in PWR], key=lambda n: (len(nets[n]) > 2, span(n)))
order += PWR + [GND]
queue = list(order); fails = []; t0 = time.time(); rips = 0; ripcount = {}
rebuild_locked()
unlocks = 0
while queue:
    n = queue.pop(0)
    tn = time.time()
    res = route_net(n)
    if time.time() - tn > 8: print('  %s: %.0f s' % (netname[n], time.time() - tn))
    if res is None:
        if locked and unlocks < 3:
            print('  entsperre', [netname[v] for v in locked]); unlocks += 1
            for v in locked: ripcount[v] = 0
            locked.clear(); rebuild_locked(); queue.append(n); continue
        fails.append(n); print('FEHLGESCHLAGEN', netname[n]); continue
    for v in res:
        ripcount[v] = ripcount.get(v, 0) + 1; rips += 1
        if v not in queue: queue.append(v)
    if res: print(netname[n], 'verdraengt', [netname[v] for v in res])
    if ripcount.get(n, 0) >= 2 and n != GND and n not in locked:
        locked.add(n); rebuild_locked(); print('  gesperrt:', netname[n])
    if rips > 150: print('Abbruch: zu viele Verdraengungen'); break
print('Zeit %.1f s, Verdraengungen %d, offen %s' % (time.time() - t0, rips, [netname[n] for n in fails + queue]))

# ---------- Versorgungsleiterbahnen verbreitern, wo Platz ist ----------
WIDE = {netid[x] for x in ('+12V_IN', '+12V_SW', '+5V', '+3V3', 'VDDA', 'DRAIN', 'GND') if x in netid}
rebuild()
def cell_ok(l, n):
    return ((Pg.a[l] == 0) | ((Pg.a[l] == n) & (Pg.b[l] == 0))) & ((Tg.a[l] == 0) | ((Tg.a[l] == n) & (Tg.b[l] == 0)))
from scipy.ndimage import binary_erosion
wide_segs = set(); nw = 0
for n in WIDE:
    if n not in routes: continue
    okm = [binary_erosion(cell_ok(l, n).reshape(NY, NX), structure=np.ones((5, 5), bool)) for l in (0, 1)]
    for k, (l, x0, y0, x1, y1) in enumerate(routes[n].segs):
        steps = max(1, int(round(max(abs(x1 - x0), abs(y1 - y0)) / G)))
        good = True
        for q in range(steps + 1):
            x = x0 + (x1 - x0) * q / steps; y = y0 + (y1 - y0) * q / steps
            ix = int(round((x - X0) / G)); iy = int(round((y - Y0) / G))
            if not okm[l][iy, ix]: good = False; break
        if good: wide_segs.add((n, k)); nw += 1
print('verbreitert:', nw)

# ---------- in die Platine schreiben ----------
MM = pcbnew.FromMM
nseg = nvia = 0
for n, r in routes.items():
    ni = b.FindNet(netname[n])
    for k, (l, x0, y0, x1, y1) in enumerate(r.segs):
        t = pcbnew.PCB_TRACK(b); t.SetStart(pcbnew.VECTOR2I(MM(x0), MM(y0))); t.SetEnd(pcbnew.VECTOR2I(MM(x1), MM(y1)))
        t.SetWidth(MM(0.5 if (n, k) in wide_segs else 2 * HW)); t.SetLayer(F if l == 0 else B); t.SetNet(ni); b.Add(t); nseg += 1
    for (x, y) in r.vias:
        v = pcbnew.PCB_VIA(b); v.SetPosition(pcbnew.VECTOR2I(MM(x), MM(y))); v.SetWidth(MM(2 * VR)); v.SetDrill(MM(0.3))
        v.SetLayerPair(F, B); v.SetNet(ni); b.Add(v); nvia += 1
b.Save(dst)
print('Segmente', nseg, 'Vias', nvia)
pickle.dump({netname[n]: (r.segs, r.vias) for n, r in routes.items()}, open(dst + '.routes.pkl', 'wb'))
