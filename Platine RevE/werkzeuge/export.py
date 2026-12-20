import pcbnew, csv, collections, sys
b = pcbnew.LoadBoard('idleup.kicad_pcb')
LCSC = {'SM4007PL': ('C64898', 'MDD SM4007PL, 1 A / 1000 V, SOD-123FL'), 'SMAJ24A': ('', 'SMAJ24A (z. B. Littelfuse), SMA'),
 '10u/50V': ('C13585', 'Samsung CL31A106KBHNNNE, 10 µF 50 V X5R 1206'), '100n/50V': ('C14663', 'Yageo CC0603KRX7R9BB104, 100 nF 50 V X7R'),
 '100n': ('C14663', 'Yageo CC0603KRX7R9BB104, 100 nF 50 V X7R'), 'TPS7B6950QDBVRQ1': ('C132202', 'TI TPS7B6950QDBVRQ1'),
 'TLV75533PDBVR': ('C404027', 'TI TLV75533PDBVR'), 'MCP6002T-E/MS': ('C627415', 'Microchip MCP6002T-E/MS'),
 'STM32G431KBT6': ('C529357', 'ST STM32G431KBT6 (-40…85 °C)'), '10u': ('C15850', 'Samsung CL21A106KAYNNNE, 10 µF 25 V X5R 0805'),
 '4u7': ('C1779', 'Samsung CL21A475KAQNNNE, 4,7 µF 25 V X5R 0805'), '1u': ('C15849', 'Samsung CL10A105KB8NNNC, 1 µF 50 V X5R 0603'),
 '600R@100MHz': ('C19330', 'Murata BLM18AG601SN1D, 600 Ω @ 100 MHz, 500 mA'),
 '10k': ('C25804', '10 kΩ 1 % 0603'), '100k': ('C25803', '100 kΩ 1 % 0603'), '20k': ('C4184', '20 kΩ 1 % 0603'), '1k': ('C21190', '1 kΩ 1 % 0603'),
 '15k': ('C22809', '15 kΩ 1 % 0603'), '100R': ('C22775', '100 Ω 1 % 0603'), '470R': ('C23179', '470 Ω 1 % 0603'), '3k3': ('C22978', '3,3 kΩ 1 % 0603'),
 '39k': ('C23153', '39 kΩ 1 % 0603'), '1n': ('C1588', '1 nF 50 V X7R 0603'), '10n': ('C57112', '10 nF 50 V X7R 0603'),
 'G6K-2F-Y DC12': ('C397194', 'Omron G6K-2F-Y DC12'), 'BAT54S': ('C47546', 'Nexperia BAT54S,215'), 'BSS138': ('C52895', 'onsemi BSS138, 50 V'),
 'AO3400A': ('C20917', 'AOS AO3400A'), 'MMBT5401': ('C8326', 'MMBT5401, PNP 150 V'), '1N4148W': ('C81598', '1N4148W SOD-123'),
 'grün': ('C72043', 'Everlight 19-217/GHC-YR1S2/3T, LED gruen 0603'), 'Micro-Fit 2x6': ('', 'Molex 43045-1212 (THT)')}
ROT = [('SOT-23', 270), ('MSOP', 270), ('LQFP', 270), ('Relay_DPDT_Omron_G6K', 270)]
import re
def key(r): m = re.match(r'([A-Z]+)(\d+)', r); return (m.group(1), int(m.group(2)))
groups = collections.OrderedDict(); cpl = []; net = []
for f in sorted(b.GetFootprints(), key=lambda f: key(f.GetReference())):
    ref = f.GetReference(); val = f.GetValue(); fpn = str(f.GetFPID().GetLibItemName())
    for p in f.Pads():
        if p.GetNumber(): net.append((ref, val, p.GetNumber(), p.GetNetname()))
    if ref.startswith('H') or ref == 'J2': continue
    v = '100n' if val == '100n/50V' else val
    groups.setdefault((v, fpn), []).append(ref)
    off = [o for pat, o in ROT if fpn.startswith(pat)]
    rot = (f.GetOrientationDegrees() + (off[0] if off else 0)) % 360
    cpl.append((ref, '%.3fmm' % pcbnew.ToMM(f.GetPosition().x), '%.3fmm' % -pcbnew.ToMM(f.GetPosition().y), 'Top', '%g' % rot))
with open('JLC_BOM.csv', 'w', newline='', encoding='utf-8') as fh:
    w = csv.writer(fh, lineterminator='\n'); w.writerow(['Comment', 'Designator', 'Footprint', 'JLCPCB Part #', 'Hersteller-Teilenummer / Hinweis'])
    for (v, fpn), refs in groups.items():
        l, note = LCSC[v]; w.writerow([v, ','.join(refs), fpn, l, note])
with open('JLC_CPL.csv', 'w', newline='', encoding='utf-8') as fh:
    w = csv.writer(fh, lineterminator='\n'); w.writerow(['Designator', 'Mid X', 'Mid Y', 'Layer', 'Rotation']); w.writerows(cpl)
with open('Netzliste_RevE.csv', 'w', newline='', encoding='utf-8') as fh:
    w = csv.writer(fh, lineterminator='\n'); w.writerow(['Bauteil', 'Wert', 'Pin', 'Netz']); w.writerows(net)
print('BOM-Zeilen', len(groups), 'CPL', len(cpl), 'Pins', len(net))
