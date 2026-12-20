#!/usr/bin/env python3
"""Rev. E: geroutete Platine -> Bestueckungsdruck, Zonen fuellen, Endstand speichern."""
import pcbnew, sys
MM = pcbnew.FromMM
b = pcbnew.LoadBoard('routed.kicad_pcb')
FPS = {f.GetReference(): f for f in b.GetFootprints()}
INSIDE = {'U3': 0, 'U4': 0, 'U5': 0, 'K1': 0}
for ref, f in FPS.items():
    r = f.Reference()
    r.SetTextSize(pcbnew.VECTOR2I(MM(0.8), MM(0.8))); r.SetTextThickness(MM(0.15))
    if ref in INSIDE:
        r.SetVisible(True); r.SetPosition(f.GetPosition()); r.SetTextAngleDegrees(INSIDE[ref])
    elif ref in ('J1', 'J2'):
        r.SetVisible(True)
    else:
        r.SetVisible(False)
    f.Value().SetVisible(False)
FPS['J2'].Reference().SetPosition(pcbnew.VECTOR2I(MM(151.6), MM(118.6)))
def text(s, x, y, layer, h=0.8, ang=0):
    t = pcbnew.PCB_TEXT(b); t.SetText(s); t.SetPosition(pcbnew.VECTOR2I(MM(x), MM(y))); t.SetLayer(layer)
    t.SetTextSize(pcbnew.VECTOR2I(MM(h), MM(h))); t.SetTextThickness(MM(0.15)); t.SetTextAngleDegrees(ang)
    if layer == pcbnew.B_SilkS: t.SetMirrored(True)
    b.Add(t)
for d in list(b.GetDrawings()):
    if isinstance(d, pcbnew.PCB_TEXT) and d.GetText() == 'HB':
        b.Remove(d)
text('3V3', 149.0, 110.2, pcbnew.F_SilkS, 0.8)
text('TX', 149.5, 116.55, pcbnew.F_SilkS, 0.8)
LIBS = [('R_0603', 'Resistor_SMD'), ('C_', 'Capacitor_SMD'), ('L_0603', 'Inductor_SMD'), ('LED_', 'LED_SMD'),
        ('SOT-23', 'Package_TO_SOT_SMD'), ('MSOP', 'Package_SO'), ('LQFP', 'Package_QFP'), ('D_', 'Diode_SMD'),
        ('Relay_', 'Relay_SMD'), ('Molex_', 'Connector_Molex'), ('PinHeader_', 'Connector_PinHeader_1.27mm'),
        ('MountingHole', 'MountingHole')]
for f in FPS.values():
    name = str(f.GetFPID().GetLibItemName())
    lib = [l for p, l in LIBS if name.startswith(p)]
    assert len(lib) == 1, name
    f.SetFPID(pcbnew.LIB_ID(lib[0], name))
pcbnew.ZONE_FILLER(b).Fill(b.Zones())
b.Save('idleup_final.kicad_pcb')
