#!/usr/bin/env python3
"""Rev. E: Netzliste aendern, Bauteile ergaenzen, neu platzieren (ohne Routing)."""
import pcbnew, json, sys
L = '/usr/share/kicad/footprints/'
MM = pcbnew.FromMM

# Projektdatei: Netzklassen
pro = json.load(open('idleup.kicad_pro'))
ns = pro['net_settings']
d = ns['classes'][0]
d.update(track_width=0.3, clearance=0.2, via_diameter=0.6, via_drill=0.3)
ns['classes'] = [d]
ns['netclass_patterns'] = []
rules = pro['board']['design_settings'].setdefault('rules', {})
rules.update(min_clearance=0.2, min_track_width=0.25, min_via_diameter=0.6, min_through_hole_diameter=0.3,
             min_hole_to_hole=0.5, min_hole_clearance=0.25, min_copper_edge_clearance=0.5,
             min_via_annular_width=0.13, min_resolved_spokes=1)
json.dump(pro, open('idleup.kicad_pro', 'w'), indent=2)

import shutil
# 1) alte Leiterbahnen entfernen (Textfilter, einzeilige segment-/via-Eintraege)
txt = open('base_D1.kicad_pcb').read().split('\n')
txt = [l for l in txt if not (l.startswith('  (segment ') or l.startswith('  (via '))]
open('idleup.kicad_pcb', 'w').write('\n'.join(txt))
b = pcbnew.LoadBoard('idleup.kicad_pcb')
assert len(b.GetTracks()) == 0
FPS = {f.GetReference(): f for f in b.GetFootprints()}

def net(name):
    n = b.FindNet(name)
    if n is None:
        n = pcbnew.NETINFO_ITEM(b, name)
        b.Add(n)
    return n

def fp(ref):
    return FPS[ref]

def setnets(ref, mapping):
    f = fp(ref)
    seen = set()
    for p in f.Pads():
        if p.GetNumber() in mapping:
            p.SetNet(net(mapping[p.GetNumber()])); seen.add(p.GetNumber())
    assert seen == set(mapping), (ref, seen)

def add(ref, value, lib, name, nets):
    f = pcbnew.FootprintLoad(L + lib + '.pretty', name)
    f.SetReference(ref); f.SetValue(value)
    b.Add(f); FPS[ref] = f
    setnets(ref, nets)
    return f

def replace(ref, value, lib, name, nets):
    old = fp(ref); b.Remove(old); del FPS[ref]
    return add(ref, value, lib, name, nets)

R = ('Resistor_SMD', 'R_0603_1608Metric')
C = ('Capacitor_SMD', 'C_0603_1608Metric')
SOT = ('Package_TO_SOT_SMD', 'SOT-23')

# 2) Netzliste Rev. E
setnets('J1', {'5': 'EPA_SNS'})
setnets('R27', {'1': 'LED_C', '2': 'LED_A'}); fp('R27').SetValue('3k3')
add('Q3', 'MMBT5401', *SOT, {'1': 'LED_B', '2': '+12V_SW', '3': 'LED_C'})
add('R38', '39k', *R, {'1': 'DRAIN', '2': 'LED_B'})
add('R39', '100k', *R, {'1': 'LED_B', '2': '+12V_SW'})
setnets('R30', {'1': '+12V_SW', '2': 'SW_EXT'}); fp('R30').SetValue('10k')
setnets('R29', {'1': 'SW_EXT', '2': 'SW_IN'}); fp('R29').SetValue('100k')
add('R42', '39k', *R, {'1': 'SW_IN', '2': 'GND'})
add('D6', 'BAT54S', *SOT, {'1': 'GND', '2': '+3V3', '3': 'SW_IN'})
add('R40', '100k', *R, {'1': 'EPA_SNS', '2': 'EPA_ADC'})
add('R41', '100k', *R, {'1': 'EPA_ADC', '2': '+3V3'})
add('C28', '10n', *C, {'1': 'EPA_ADC', '2': 'GND'})
add('D7', 'BAT54S', *SOT, {'1': 'GND', '2': '+3V3', '3': 'EPA_ADC'})
setnets('U5', {'7': 'EPA_ADC', '19': 'GND', '20': 'GND', '26': 'DBG_TX'})
fp('U5').SetValue('STM32G431KBT6')
replace('J2', 'SWD+TX', 'Connector_PinHeader_1.27mm', 'PinHeader_1x06_P1.27mm_Vertical',
        {'1': '+3V3', '2': 'SWDIO', '3': 'SWCLK', '4': 'NRST', '5': 'GND', '6': 'DBG_TX'})
replace('D1', 'SM4007PL', 'Diode_SMD', 'D_SOD-123F', {'1': '+12V_SW', '2': '+12V_IN'})

# 3) Platzierung (x, y, Drehung)
P = {
 # fest
 'J1': (106.5, 127.5, 90), 'U5': (138.5, 118.5, 0), 'J2': (151.6, 110.2, 0),
 'K1': (119.6, 126.0, 0),
 # Versorgung (unten)
 'D1': (110.9, 134.9, 180), 'D2': (117.0, 135.8, 0), 'C1': (123.2, 135.0, 0), 'C2': (123.2, 137.6, 0),
 'U1': (128.0, 135.8, 0), 'C3': (132.2, 134.8, 0), 'C4': (132.2, 137.0, 0),
 'U2': (136.4, 135.8, 0), 'C5': (140.6, 134.8, 0),
 # Relaistreiber, LED-Treiber (ueber K1)
 'D4': (119.6, 119.2, 0), 'Q2': (115.5, 116.0, 0), 'C25': (118.95, 115.2, 180), 'R26': (118.95, 116.8, 180),
 'Q1': (122.4, 116.1, 0), 'Q3': (122.4, 110.6, 0), 'R39': (118.95, 111.3, 0), 'R38': (118.95, 112.9, 0),
 # obere Reihe links: steckernahe Eingangsteile
 'R34': (110.2, 106.5, 0), 'R35': (113.3, 106.5, 0), 'R36': (116.4, 106.5, 0), 'C27': (119.5, 106.5, 0),
 'R30': (110.2, 104.9, 0), 'R27': (113.3, 104.9, 0),
 'R9': (110.2, 103.3, 0), 'R10': (113.3, 103.3, 0), 'R11': (116.4, 103.3, 0),
 'R12': (110.2, 101.7, 0), 'R13': (113.3, 101.7, 0), 'R14': (116.4, 101.7, 0),
 # obere Reihe rechts / ueber dem MCU
 'D7': (131.5, 105.6, 0), 'R37': (138.1, 106.5, 0), 'R28': (141.2, 104.9, 0), 'LED2': (144.3, 104.9, 0),
 'C11': (134.9, 108.9, 0), 'R31': (135.4, 111.6, 90), 'D5': (138.3, 111.0, 270), 'D6': (142.0, 111.0, 270),
 'R29': (145.3, 109.4, 0), 'C26': (145.3, 111.0, 0), 'R42': (145.3, 112.6, 0),
 # Analogspalten links vom MCU
 'R6': (126.3, 112.6, 0), 'R7': (126.3, 114.2, 0), 'R8': (126.3, 115.8, 0),
 'R3': (126.3, 117.4, 0), 'R4': (126.3, 119.0, 0), 'R5': (126.3, 120.6, 0),
 'R23': (126.3, 122.2, 0), 'R24': (126.3, 123.8, 0),
 'R40': (131.7, 109.4, 0), 'R41': (131.7, 111.0, 0),
 'C9': (131.7, 114.0, 180), 'C8': (131.7, 115.6, 180), 'C15': (131.7, 117.2, 180), 'C16': (131.7, 118.8, 180),
 'C28': (131.7, 120.4, 180), 'C23': (131.7, 122.0, 180), 'C12': (131.7, 123.6, 180),
 # Eingangspuffer
 'U3': (128.9, 126.4, 0), 'R2': (126.3, 129.2, 0), 'C14': (129.4, 129.2, 0), 'R1': (126.3, 130.8, 0), 'C13': (129.4, 130.8, 0),
 # unter dem MCU
 'C7': (140.1, 125.0, 180), 'C6': (140.1, 126.6, 180), 'FB1': (143.3, 125.0, 180), 'C17': (143.3, 126.6, 0),
 'C18': (134.0, 125.2, 270), 'R32': (135.6, 125.2, 270), 'R33': (137.2, 125.2, 270),
 'U4': (135.6, 129.2, 0), 'C19': (140.9, 128.4, 0), 'R21': (140.9, 130.0, 0), 'R22': (144.0, 130.0, 0), 'C22': (144.0, 128.4, 0),
 # Reihe y=132.3
 'C20': (116.6, 132.3, 0), 'C21': (122.8, 132.3, 0), 'R16': (126.8, 132.3, 0), 'R15': (129.9, 132.3, 0),
 'R17': (133.0, 132.3, 0), 'R20': (136.1, 132.3, 0), 'R18': (139.2, 132.3, 0), 'R19': (142.3, 132.3, 0),
 # rechts vom MCU
 'C10': (145.2, 121.3, 0), 'R25': (145.2, 119.7, 0), 'C24': (148.3, 119.7, 0), 'D3': (148.0, 123.9, 0),
}
if len(sys.argv) > 1:
    exec(open(sys.argv[1]).read())      # Korrekturen an P

placed = set()
for ref, (x, y, rot) in P.items():
    f = fp(ref)
    f.SetOrientationDegrees(0)
    f.SetPosition(pcbnew.VECTOR2I(MM(x), MM(y)))
    f.SetOrientationDegrees(rot)
    placed.add(ref)
allrefs = set(FPS)
missing = sorted(r for r in allrefs - placed if not r.startswith('H'))
print('nicht platziert:', missing)

# 4) Bestueckungsdruck: Referenzen der Kleinteile nur auf F.Fab
for f in FPS.values():
    r = f.Reference()
    ref = f.GetReference()
    if ref[0] in 'RC' or ref.startswith('FB') or ref.startswith('LED'):
        r.SetVisible(False)
    r.SetTextSize(pcbnew.VECTOR2I(MM(0.8), MM(0.8))); r.SetTextThickness(MM(0.15))
for dr in b.GetDrawings():
    if isinstance(dr, pcbnew.PCB_TEXT) and 'Rev.' in dr.GetText():
        dr.SetText('IDLE-UP GRJ78 Rev.E')

b.Save('idleup.kicad_pcb')
print('Bauteile:', len(allrefs))
