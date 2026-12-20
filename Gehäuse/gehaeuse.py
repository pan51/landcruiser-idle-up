#!/usr/bin/env python3
"""Gehaeuse fuer das Idle-up-Modul GRJ78, Platine Rev. E (54 x 40 mm).
Erzeugt Unterteil (mit und ohne Befestigungslaschen) und Deckel als STL.
Koordinaten: x/y = Platine von oben, Ursprung = Ecke unten links
(x = KiCad-X - 100, y = 140 - KiCad-Y), z = 0 an der Gehaeuseunterseite.
Aufruf: python3 gehaeuse.py [Zielordner]      (braucht: pip install manifold3d numpy)
"""
import sys, struct, math
import numpy as np
from manifold3d import Manifold, CrossSection, JoinType
SEG = 72

# ---- Platine (aus idleup.kicad_pcb, Rev. E) ----
BW, BH   = 54.0, 40.0
PCB_T    = 1.6
HOLES    = [(4, 4), (50, 4), (4, 36), (50, 36)]          # M3
J1       = dict(x0=4.03, x1=11.40, y0=8.93, y1=31.08, h=9.91)   # Micro-Fit 43045-1212, stehend
J1_LUG   = dict(x0=11.40, x1=12.80, y0=19.30, y1=20.70)        # Rastnase an der Laengsseite
J2       = dict(x0=50.55, x1=52.65, y0=22.81, y1=30.44)        # SWD/Debug 1x6, 1,27 mm
LED2     = (42.4, 38.0)
K1       = dict(x0=16.35, x1=22.85, y0=9.0, y1=19.0, h=5.2)     # hoechstes SMD-Bauteil

# ---- Gehaeuse ----
GAP      = 0.5      # Luft Platine - Wand
WALL     = 2.0
FLOOR    = 2.0
UNDER    = 3.5      # Luft unter der Platine (Loetstifte J1)
LID_T    = 2.0
Z_PCB0   = FLOOR + UNDER            # Unterseite Platine  = 5,5
Z_PCB1   = Z_PCB0 + PCB_T           # Oberseite Platine   = 7,1
Z_TOP    = Z_PCB1 + J1["h"]         # Deckel buendig mit J1 = 17,01
Z_CEIL   = Z_TOP - LID_T            # Innenseite Deckel   = 15,01
R_OUT, R_IN = 3.0, 1.0
SCREW_D  = 3.4      # Durchgang M3
NUT_AF, NUT_DEPTH = 5.8, 3.2        # Sechskantmutter M3 (5,5 mm), Tasche von unten
STAND_R, POST_D = 4.5, 7.0   # Auflage: Eckblock bis 4,5 mm um die Bohrung
CSK_D, CSK_H = 6.6, 1.6             # Senkung fuer M3-Senkkopf
LIP_T, LIP_H, LIP_GAP = 1.2, 2.5, 0.2
J1_CLR   = 0.5
LATCH    = dict(x1=15.2, y0=15.5, y1=24.5)   # Freiraum fuer den Riegel des Steckers
J2_SLOT  = dict(x0=50.0, x1=53.0, y0=22.3, y1=31.0)
LED_D    = 3.0
EAR_L, EAR_W, EAR_T, EAR_HOLE = 11.0, 14.0, 3.0, 4.5

def rrect(x0, y0, x1, y1, r):
    cs = CrossSection([[(x0 + r, y0 + r), (x1 - r, y0 + r), (x1 - r, y1 - r), (x0 + r, y1 - r)]])
    return cs.offset(r, JoinType.Round, 2.0, SEG) if r > 0 else CrossSection([[(x0, y0), (x1, y0), (x1, y1), (x0, y1)]])

def prism(cs, z0, z1):
    return Manifold.extrude(cs, z1 - z0).translate((0, 0, z0))

def box(x0, y0, z0, x1, y1, z1):
    return Manifold.cube((x1 - x0, y1 - y0, z1 - z0)).translate((x0, y0, z0))

def cyl(x, y, z0, z1, d, d2=None):
    return Manifold.cylinder(z1 - z0, d / 2, (d2 if d2 is not None else d) / 2, SEG).translate((x, y, z0))

def hexprism(x, y, z0, z1, af):
    r = af / 2 / math.cos(math.pi / 6)
    pts = [(r * math.cos(math.pi / 3 * i), r * math.sin(math.pi / 3 * i)) for i in range(6)]
    return prism(CrossSection([pts]), z0, z1).translate((x, y, 0))

def eckblock(x, y):
    """Block von der Gehaeuseecke bis STAND_R um die Bohrung, freie Ecke gerundet."""
    sx, sy = (1 if x < BW / 2 else -1), (1 if y < BH / 2 else -1)
    wx, wy = (-GAP - 0.3 if sx > 0 else BW + GAP + 0.3), (-GAP - 0.3 if sy > 0 else BH + GAP + 0.3)
    a = CrossSection([[(wx, wy), (x, wy), (x, y + sy * STAND_R), (wx, y + sy * STAND_R)][::sx * sy]])
    b = CrossSection([[(wx, wy), (x + sx * STAND_R, wy), (x + sx * STAND_R, y), (wx, y)][::sx * sy]])
    return a + b + CrossSection.circle(STAND_R, SEG).translate((x, y))

OX0, OY0, OX1, OY1 = -GAP - WALL, -GAP - WALL, BW + GAP + WALL, BH + GAP + WALL
outer  = rrect(OX0, OY0, OX1, OY1, R_OUT)
cavity = rrect(-GAP, -GAP, BW + GAP, BH + GAP, R_IN)

def unterteil(laschen):
    m = prism(outer, 0, Z_CEIL) - prism(cavity, FLOOR, Z_CEIL + 1)
    for x, y in HOLES:                                   # Auflagen unter der Platine: Eckbloecke
        m += prism(eckblock(x, y), FLOOR - 0.01, Z_PCB0)
    if laschen:
        ym = BH / 2
        for sx, xa in ((-1, OX0), (1, OX1)):
            xe = xa + sx * EAR_L
            ear = rrect(min(xa - sx * R_OUT, xe), ym - EAR_W / 2, max(xa - sx * R_OUT, xe), ym + EAR_W / 2, 3.0)
            m += prism(ear, 0, EAR_T) - prism(cavity, FLOOR, Z_CEIL + 1)
            m -= cyl(xa + sx * (EAR_L - 5.0), ym, -1, EAR_T + 1, EAR_HOLE)
    for x, y in HOLES:
        m -= cyl(x, y, -1, Z_PCB0 + 1, SCREW_D)
        m -= hexprism(x, y, -1, NUT_DEPTH, NUT_AF)
    return m

def deckel():
    m = prism(outer, Z_CEIL, Z_TOP)
    lip_o = cavity.offset(-LIP_GAP, JoinType.Round, 2.0, SEG)
    lip_i = cavity.offset(-LIP_GAP - LIP_T, JoinType.Round, 2.0, SEG)
    m += prism(lip_o - lip_i, Z_CEIL - LIP_H, Z_CEIL + 0.01)
    for x, y in HOLES:                                   # Niederhalter auf der Platine
        m += cyl(x, y, Z_PCB1, Z_CEIL + 0.01, POST_D)
    for x, y in HOLES:
        m -= cyl(x, y, Z_PCB1 - 1, Z_TOP + 1, SCREW_D)
        m -= cyl(x, y, Z_TOP - CSK_H, Z_TOP + 0.01, SCREW_D, CSK_D + 0.01)
    j1 = rrect(J1["x0"] - J1_CLR, J1["y0"] - J1_CLR, J1["x1"] + J1_CLR, J1["y1"] + J1_CLR, 0.5)
    latch = rrect(J1["x1"], LATCH["y0"], LATCH["x1"], LATCH["y1"], 0.5)
    m -= prism(j1 + latch, Z_PCB1 + 1, Z_TOP + 1)
    m -= prism(rrect(J2_SLOT["x0"], J2_SLOT["y0"], J2_SLOT["x1"], J2_SLOT["y1"], 0.5), Z_CEIL - 0.01, Z_TOP + 1)
    m -= cyl(LED2[0], LED2[1], Z_CEIL - LIP_H - 1, Z_TOP + 1, LED_D)
    return m

def pruefkoerper():
    """Platine mit J1, Rastnase, Stecker 43025-1200 (gesteckt) und K1 - nur fuer die Kollisionspruefung."""
    pcb = box(0, 0, Z_PCB0, BW, BH, Z_PCB1)
    j1 = box(J1["x0"], J1["y0"], Z_PCB1, J1["x1"], J1["y1"], Z_TOP)
    lug = box(J1_LUG["x0"], J1_LUG["y0"], Z_PCB1 + 3, J1_LUG["x1"], J1_LUG["y1"], Z_TOP)
    stecker = box(J1["x0"], J1["y0"], Z_TOP, J1["x1"], J1["y1"], Z_PCB1 + 17.64)       # gesteckte Hoehe 17,64 mm
    riegel = box(J1["x1"], 17.0, Z_PCB1 + 3, 14.6, 23.0, Z_PCB1 + 17.64)               # Riegel: Mass geschaetzt
    k1 = box(K1["x0"], K1["y0"], Z_PCB1, K1["x1"], K1["y1"], Z_PCB1 + K1["h"])
    stifte = Manifold()                                                                # Loetstifte und Zapfen unten
    for i in range(6):
        for px in (6.5, 9.5):
            stifte += cyl(px, 12.5 + 3.0 * i, Z_PCB0 - 2.0, Z_PCB0, 1.5)
    for py in (9.5, 30.5):
        stifte += cyl(10.44, py, Z_PCB0 - 2.0, Z_PCB0, 2.0)
    return dict(Platine=pcb, J1=j1, Rastnase=lug, Stecker=stecker, Riegel=riegel, K1=k1, Loetstifte=stifte)

def stl(m, path, flip=False):
    mesh = m.to_mesh()
    v = np.asarray(mesh.vert_properties)[:, :3].astype(np.float64)
    t = np.asarray(mesh.tri_verts)
    if flip:                                             # Deckel mit der Aussenseite aufs Druckbett
        v = v * np.array([1, -1, -1]) + np.array([0, BH, Z_TOP])
    else:
        v = v.copy()
    tri = v[t]
    n = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)
    with open(path, "wb") as f:
        f.write(b"Idle-up-Modul GRJ78 Gehaeuse Rev. E".ljust(80, b" "))
        f.write(struct.pack("<I", len(tri)))
        for i in range(len(tri)):
            f.write(struct.pack("<12fH", *n[i], *tri[i].ravel(), 0))

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    stl(unterteil(True),  f"{out}/Gehäuse Unterteil mit Laschen.stl")
    stl(unterteil(False), f"{out}/Gehäuse Unterteil ohne Laschen.stl")
    stl(deckel(),         f"{out}/Gehäuse Deckel.stl", flip=True)
    print("Aussenmass %.1f x %.1f x %.1f mm" % (OX1 - OX0, OY1 - OY0, Z_TOP))
