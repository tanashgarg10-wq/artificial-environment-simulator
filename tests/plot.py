"""Generate the guide's exact output-state chart from the C++ scenario."""
import csv
from pathlib import Path

folder = Path(__file__).resolve().parent
with (folder / 'simulated.csv').open() as handle:
    events = list(csv.DictReader(handle))
events = [e for e in events if int(e['ms']) >= 60000]
items = ['<svg xmlns="http://www.w3.org/2000/svg" width="1100" height="398" viewBox="0 0 1100 398">',
         '<title>Simulated controller outputs in the first 28 seconds after dawn</title>',
         '<rect width="1100" height="398" rx="14" fill="#f4f7f5"/>',
         '<g font-family="Arial, sans-serif" fill="#173b35">']

def label(x, y, value, size=16, weight=400, color="#173b35", anchor="start"):
    items.append(f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{weight}" fill="{color}" text-anchor="{anchor}">{value}</text>')

def x(event):
    return 186 + (int(event['ms']) - 60000) * .031

label(36, 40, 'Control requests after scheduled lights-on', 25, 700)
label(1060, 39, 'SIMULATED INPUTS', 15, 700, '#267766', 'end')
label(36, 70, 'Filled intervals show active requests. The final sample at 28 s restores the lamp request.', 17)
for s in range(0,29,2):
    xx = 186 + 31 * s
    items.append(f'<path d="M{xx},111 V320" stroke="#dce4e0"/>')
    label(xx, 100, f'{s}s', 14, 400, '#43655f', 'middle')
for i, (key, name, color) in enumerate([
        ('lamp','Grow light','#c98516'),('fan','Ventilation','#247769'),
        ('mist','Humidifier','#3079a6'),('cut','Heat lockout','#b44b39'),
        ('air_fault','Sensor fault','#683f76')]):
    y = 119 + 42 * i
    label(36, y+20, name, 17, 600)
    items.append(f'<rect x="186" y="{y}" width="868" height="26" fill="#e2eae5"/>')
    for a,b in zip(events,events[1:]):
        if a[key]=='1':
            items.append(f'<rect x="{x(a)}" y="{y}" width="{x(b)-x(a)}" height="26" fill="{color}"/>')
label(36, 362, '02 s   Dry air starts a pulse', 16, 600)
label(366, 362, '16 s   Heat suppresses the lamp', 16, 600)
label(740, 362, '26 s   Bad reading clears outputs', 16, 600)
items.append('</g></svg>')
(folder.parent/'docs'/'response.svg').write_text('\n'.join(items)+'\n')
