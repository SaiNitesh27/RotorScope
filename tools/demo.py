"""Create a reproducible SVG from the compiled analyzer's CSV output."""
import math
import random
import subprocess
from pathlib import Path

rng = random.Random(27)
levels = [120]*4 + [760]*6 + [120]*4
samples = [round(980 + a*math.sin(math.tau*n/32) + 90*math.sin(math.tau*n/16)
                 + rng.uniform(-20, 20)) for a in levels for n in range(256)]
csv = subprocess.check_output(["./rotor"], input=" ".join(map(str, samples)), text=True)
rows = [list(map(int, line.split(","))) for line in csv.splitlines()]
for i, (rms, hz, alarm, clipped, *bins) in enumerate(rows):
    print(f"{i*125:4}–{(i+1)*125:4} ms   RMS {rms:3} mg   peak {hz:3} Hz   alarm {alarm}")
svg = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 960 460" width="960" height="460">',
       '<title>Simulated vibration and alarm state across fourteen frames</title>',
       '<rect width="960" height="460" rx="18" fill="#102636"/>']
mint, orange, muted = "#64e7c5", "#ffb468", "#b2c7d5"
def label(x, y, text, size=16, color=muted):
    svg.append(f'<text x="{x}" y="{y}" fill="{color}" font-family="sans-serif" font-size="{size}">{text}</text>')
def rect(x, y, width, height, color):
    svg.append(f'<rect x="{x}" y="{y}" width="{width}" height="{height}" fill="{color}" rx="2"/>')
label(40, 48, "RotorScope   /   Simulated motor vibration", 26, "white")
label(40, 82, "2,048 samples/s     •     125 ms per frame     •     8 Hz per bin")
label(40, 136, "AC RMS  (mg)", 19, "white")
label(560, 136, "Frame 7   /   Peak amplitude (mg)", 19, "white")
for k in [0, 200, 400, 600]:
    y = 340 - k*.3
    label(40, y+5, k, 14)
    rect(80, y, 420, 1, "#385464")
for i, row in enumerate(rows):
    height = row[0]*.3
    rect(84+i*30, 340-height, 21, height, mint)
    rect(84+i*30, 357, 21, 9, orange if row[2] else "#385464")
    label(88+i*30, 388, i+1, 13)
label(40, 428, "Orange marks frames with the alarm active", 16, orange)
for k, value in enumerate(rows[6][4:29]):
    h = value*.21
    rect(562+14*k, 340-h, 10, h, mint)
    if k in [8,16]: label(554+14*k, 330-h, value, 15, mint)
    if k%4 == 0: label(556+14*k, 366, k*8, 14)
rect(560, 340, 350, 1, muted)
label(560, 396, "Frequency (Hz)   •   first 25 bins")
label(560, 428, "Dominant frequency: " + str(rows[6][1]) + " Hz", 18, mint)
Path("docs/demo.svg").write_text("\n".join(svg + ["</svg>"]) + "\n")
