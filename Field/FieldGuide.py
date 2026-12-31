"""Build the Windows pocket guide for Dispatch and Twin Houses with Python and ReportLab."""
from pathlib import Path
import shutil
from reportlab.pdfgen.canvas import Canvas
from reportlab.lib.colors import HexColor
from reportlab.pdfbase.pdfmetrics import stringWidth
from reportlab.lib.pagesizes import letter

ROOT = Path(__file__).resolve().parent
OUT = ROOT.parent / 'output' / 'pdf' / 'controls.pdf'
OUT.parent.mkdir(exist_ok=True, parents=True)
width, height = letter
p = Canvas(str(OUT), pagesize=letter, pageCompression=1, invariant=1)
p.setTitle("Dispatch and Twin Houses | Ruins of Stalingrad")
p.setAuthor("Ruins of Stalingrad")
p.setSubject("Windows controls, private rooms and rules for three against three")
paper, ink, secondary = '#faf8f0', '#17211f', '#3c4d4f'
gold, brass, sea, thin = '#f2b459', '#875124', '#286763', '#c7c9bd'
sans, bold, mono = 'Helvetica', 'Helvetica-Bold', 'Courier-Bold'


def rect(x, y, w, h, color):
    p.setFillColor(HexColor(color))
    p.rect(x, height-y-h, w, h, stroke=0, fill=1)


def text(x, baseline, s, face=sans, size=11, color=ink, align='left', fits=None):
    w = stringWidth(s, face, size)
    if fits and w > fits:
        raise ValueError(f'{s} exceeds column by {w-fits:.2f}')
    x -= w * dict(left=0, center=.5, right=1)[align]
    p.setFillColor(HexColor(color))
    p.setFont(face, size)
    p.drawString(x, height-baseline, s)


def stamp(x, y):
    rect(x, y, 40, 27, gold)
    rect(x+2, y+2, 36, 23, ink)
    p.setStrokeColor(HexColor(gold))
    p.setLineWidth(2)
    for a, b in ((1, 1), (39, 1)):
        p.line(x+a, height-y-b, x+20, height-y-15)
    for a, b in ((1, 26), (39, 26)):
        p.line(x+a, height-y-b, x+16+(a > 1)*8, height-y-13)


rect(0, 0, width, height, paper)
rect(0, 0, width, 90, ink)
rect(0, 90, width, 3, gold)
stamp(33, 32)
text(91, 34, 'RUINS OF STALINGRAD    /    3 v 3', mono, 11, gold)
text(90, 64, 'Dispatch', bold, 28.5, paper)
text(579, 38, 'FIELD GUIDE', bold, 13.5, paper, 'right')
text(579, 58, 'WINDOWS   /   01', mono, 10.4, gold, 'right')

for index, (x, label, paragraph) in enumerate([
    (32, 'Recover', ('Walk over the satchel.', 'Watch for the gold envelope.')),
    (224, 'Escort', ('A pulse gives the carrier away', 'every four seconds. Keep moving.')),
    (419, 'Deliver', ('Reach your squad desk.', 'First to three deliveries wins.')),
]):
    text(x, 124, str(index+1).zfill(2), mono, 11.5, brass)
    text(x+23, 125, label, bold, 15)
    for k, line in enumerate(paragraph):
        text(x, 144+14*k, line, sans, 10.65, secondary, fits=176)
rect(32, 174, 548, 1, thin)


def controls(x, y, heading, lines, color=sea):
    text(x, y, heading.upper(), bold, 11.8, color)
    rect(x, y+7, 262, 1.2, color)
    for i, (key, what) in enumerate(lines):
        base = y + 24 + i * 20
        text(x, base, key, mono, 10.35, ink, fits=91)
        text(x+94, base, what, sans, 10.65, ink, fits=169)
        if i < len(lines)-1:
            rect(x, base+6, 262, .45, thin)


controls(32, 201, 'Movement', [
    ('W A S D', 'Move'),
    ('Shift', 'Sprint forward'),
    ('Space', 'Jump or climb onto cover'),
    ('C / Ctrl', 'Toggle crouch / hold crouch'),
    ('Z', 'Go prone or stand up'),
    ('Q / E', 'Lean left / right'),
    ('F', 'Stand still and hold to bandage'),
])
controls(318, 201, 'Weapons', [
    ('Left mouse', 'Fire'),
    ('Right mouse', 'Aim down sights'),
    ('Aim + Shift', 'Hold steady'),
    ('1 / 2 / R', 'Primary / sidearm / reload'),
    ('Wheel / click', 'Scroll or middle-click to cycle'),
    ('3 or G', 'Select a grenade'),
    ('Hold, release', 'Left to throw, right to lob short'),
])
controls(32, 398, 'Squad', [
    ('X', 'Mark where you aim'),
    ('V / F10', 'Hold to talk / mute radio'),
    ('M / Tab', 'Map / hold for score'),
    ('Tab + C', 'Copy your private room code'),
    ('Space', 'While down, pick home or relay'),
    ('H / Esc', 'Controls / menu'),
])
controls(318, 398, 'Squad lead', [
    ('B', 'Place or pack up a wire relay'),
    ('4', 'Select a smoke screen'),
    ('5', 'Select one mortar barrage'),
    ('Left mouse', 'Confirm support on open ground'),
], brass)
text(318, 506, 'A relay can bring back three soldiers. Enemy', sans, 10.65, secondary, fits=262)
text(318, 521, 'sightlines can jam it. Shooting it can destroy it.', sans, 10.65, secondary, fits=262)
rect(32, 546, 548, 1, thin)
text(32, 577, 'Start a private match', bold, 17.5)
text(580, 576, 'F2   /   SET CALL SIGN', mono, 10.3, brass, 'right')
for i, (key, line) in enumerate([
    ('HOST', 'Host a private match. Choose Twin Houses or Dispatch. Create a room and press C for the code.'),
    ('JOIN', 'Choose Join with code. Paste with Ctrl+V, press Enter and pick a vacant kit.'),
    ('START', 'The host presses Enter. Bots fill open seats. Late arrivals can take over for a bot.'),
    ('SOLO', 'Choose Dispatch vs bots for a full round or Firing range for a practice session.'),
]):
    text(32, 600+20*i, key, mono, 10.35, sea)
    text(97, 600+20*i, line, sans, 10.65, ink, fits=483)

rect(32, 682, 548, 49, '#e6e9df')
rect(32, 682, 3, 49, sea)
text(45, 702, 'Back in action', bold, 11.3)
text(45, 718, 'The view stays with your soldier for 10 seconds. Reinforcements arrive 3 seconds later.', sans, 11, ink, fits=519)
text(32, 760, 'Game and updates', bold, 10.6, secondary)
url = 'https://tanks.sterkowitz.com/ruins/'
text(580, 760, url[8:], mono, 10.9, sea, 'right')
p.linkURL(url, (370, height-766, 580, height-745), relative=0, thickness=0)
p.showPage()

# A schematic of the same house-to-house order as the indoor map test.
rect(0, 0, width, height, paper)
rect(0, 0, width, 90, ink)
rect(0, 90, width, 3, gold)
for x, rise in [(33, 9), (57, 0)]:
    rect(x, 29+rise, 17, 32-rise, gold)
    for j in range(2):
        for k in range(2):
            rect(x+3+j*7, 34+rise+k*8, 4, 5, ink)
text(91, 34, 'RUINS OF STALINGRAD    /    PRIVATE ROOMS + BOTS', mono, 11, gold)
text(90, 64, 'Twin Houses', bold, 28.5, paper)
text(579, 38, 'FIELD GUIDE', bold, 13.5, paper, 'right')
text(579, 58, 'WINDOWS   /   02', mono, 10.4, gold, 'right')

text(32, 126, 'Own the house at the bell', bold, 17.5)
for i, s in enumerate([
    'Host a private match and leave Twin Houses selected, or choose Twin Houses vs bots to play solo.',
    'Each round marks House 16 or 17. Outnumber the enemy inside for eight seconds to capture it.',
    'Both floors and the rubble count. Whoever owns the site at seven minutes wins. If the house is still',
    'neutral, the first capture in overtime wins.',
]):
    text(32, 148+i*15, s, sans, 11.25, secondary, fits=548)

rect(32, 215, 266, 164, ink)
for x in (158, 163, 167, 172):
    rect(x, 215, 1, 164, '#62706c')
rect(156, 273, 18, 46, '#40524e')
text(165, 300, 'TRAM', mono, 8.8, paper, 'center')
for x, label, tint in [(82, 'HOUSE 17', '#9d6152'), (206, 'HOUSE 16', '#a58552')]:
    text(x+24, 238, label, mono, 10.5, gold if x == 82 else paper, 'center')
    for j in range(3):
        for k in range(7):
            rect(x+j*16, 248+k*16, 15, 15, tint)
for x in (82, 206):
    rect(x+(-9 if x == 206 else 48), 281, 8, 15, '#baa77d')
    rect(x+(-9 if x == 206 else 48), 329, 8, 15, '#baa77d')
p.setStrokeColor(HexColor(gold))
p.setLineWidth(2)
p.circle(120, height-303, 22, fill=0, stroke=1)
p.setFillColor(HexColor(gold))
p.circle(120, height-303, 3, fill=1, stroke=0)
p.setFillColor(HexColor(paper))
p.circle(230, height-319, 6, fill=1, stroke=0)
p.setFillColor(HexColor(ink))
p.circle(230, height-319, 3, fill=1, stroke=0)

text(318, 228, 'CALL FROM COVER', bold, 11.8, brass)
rect(318, 235, 262, 1.2, brass)
for i, s in enumerate([
    'As leader, stand in House 16 (white dot).',
    'Press 7 and click House 17 across the street.',
    'The gold circle marks the area you picked.',
    'All four bombs can miss it.',
    '',
    'You can call from either house or your spawn.',
    'The clock keeps running while the map is open.',
    'Split five flights between dives and bombing runs.',
    'Mortars and artillery share three barrages.',
]):
    text(318, 256+i*14.5, s, sans, 11, secondary, fits=262)

controls(32, 412, 'Fire support', [
    ('7 or M', 'Open the map for a bombing run'),
    ('5 on map', 'Select a single Stuka dive'),
    ('8', 'Mortars, six rounds within 12 m'),
    ('9', 'Artillery, four shells within 16 m'),
    ('Left mouse', 'Confirm the target on the map'),
    ('R-click / Esc', 'Cancel for free before you call'),
    ('5 off map', 'Call a Stuka at the crosshair'),
])
controls(318, 412, 'On the ground', [
    ('Hold 6', 'Plant a satchel on a close surface'),
    ('Z', 'Go prone in cover or stand up'),
    ('B', 'Set or retrieve your relay'),
    ('Tab', 'Check scores and support timers'),
    ('F7 offline', 'Switch modes and reset the street'),
    ('Esc', 'Menu. Online play continues.'),
    ('V online', 'Hold for squad radio'),
], brass)
rect(32, 586, 548, 1, thin)
text(32, 616, 'Try a breach', bold, 17.5)
for i, s in enumerate([
    'Pick leader or rifleman. Press F7 in a bot round for unlimited demolition. Aim at a wall or beam',
    'within 2.4 m and hold 6 for five seconds. When the fuse starts, you have five seconds to get clear.',
    'Try a second charge beside the opening. Walk onto the rubble and press Z to take cover.',
]):
    text(32, 637+i*15, s, sans, 11.25, secondary, fits=548)
rect(32, 682, 548, 49, '#e6e9df')
rect(32, 682, 3, 49, sea)
text(45, 702, 'Both groups unlock at 6:00 on the seven-minute clock', bold, 11.3)
text(45, 718, 'Each group rearms in 60 seconds. You can call a barrage while your aircraft refuel.', sans, 11, ink, fits=519)
text(32, 760, 'Game and updates', bold, 10.6, secondary)
text(580, 760, url[8:], mono, 10.9, sea, 'right')
p.linkURL(url, (370, height-766, 580, height-745), relative=0, thickness=0)
p.showPage()
p.save()
shutil.copyfile(OUT, ROOT / 'Depot' / 'controls.pdf')
print(OUT)
