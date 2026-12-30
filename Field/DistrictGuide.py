"""Build a five-sheet North-up atlas from the same floors and paths as the match.

Run Field/Check.ps1 -Suite sheets first. Rebuild after changing district geometry.
"""
import csv
import shutil
from collections import defaultdict
from math import hypot
from pathlib import Path

from reportlab.lib.colors import HexColor
from reportlab.lib.pagesizes import landscape, letter
from reportlab.lib.utils import ImageReader
from reportlab.pdfbase.pdfmetrics import stringWidth
from reportlab.pdfgen.canvas import Canvas
from PIL import Image

SOURCE = Path(__file__).resolve().parent
RAW = SOURCE.parent / 'scratch' / 'Field'
OUT = SOURCE.parent / 'output' / 'pdf' / 'districts.pdf'
OUT.parent.mkdir(parents=True, exist_ok=True)
W, H = landscape(letter)
p = Canvas(str(OUT), pagesize=(W, H), pageCompression=1, invariant=1)
p.setTitle('Ruins of Stalingrad | District maps')
p.setAuthor('Ruins of Stalingrad')
p.setSubject('Dispatch | Five ground plans, three satchel locations per district, both filing desks')
paper, ink, slate = '#faf8f0', '#172321', '#415453'
gold, brass, border = '#f3b350', '#885324', '#c1c7bc'
sides = ['#00655f', '#aa3b22']
bold, regular, mono = 'Helvetica-Bold', 'Helvetica', 'Courier-Bold'
# These are keyed by the game's callouts in District.h. No positions are hand drawn.
names = ['Machine Works', 'Twin Houses', 'Grain Elevator', 'Volga Landing', 'Station Square']
photos = ['works', 'houses', 'grain', 'landing', 'square']
notes = {
    'Machine hall': 'Check the gantry before crossing the floor. A rifleman upstairs can cover the pickup.',
    'Sidings': 'The shortest route back crosses the tracks. Smoke the crossing before leaving cover.',
    'Foundry': 'Use the furnace as a landmark. Have one player watch the approach from the rails.',
    'East garden': 'Check the upper windows before breaking from cover. Send one teammate wide.',
    'Tram stop': 'Let the stranded tram shield your pickup. Watch for a second angle from upstairs.',
    'Wash house': 'Mark the windows across the street so your runner knows which side to avoid.',
    'Sack yard': 'Check the spaces between the silos. Take a different gap from your escort.',
    'Grain belt': 'Look up at the conveyor. A player on the bridge can see the crossing below.',
    'Weighbridge': 'Smoke the open stretch and turn back toward your desk before the next signal.',
    'Riverwalk': 'Stay close to the sheds. Have the escort watch the inland side of the quay.',
    'Crane apron': 'Cross under smoke and keep moving. The crane makes this pickup easy to find.',
    'Freight shed': 'Cover the exit before the pickup. Try the edge of the shed for the run home.',
    'Platform 2': 'Use the coach for cover. Check the far doorway before moving along the train.',
    'Ticket hall': 'Watch the gaps between arches. Mark an angle before your runner leaves the hall.',
    'Fountain': 'Smoke the open square. Leave a teammate at the edge to cover the return.',
}


def rgb(code):
    return HexColor(code)


def rect(x, y, w, h, color):
    p.setFillColor(rgb(color))
    p.rect(x, H-y-h, w, h, stroke=0, fill=1)


def polygon(points, color):
    path = p.beginPath()
    path.moveTo(points[0][0], H-points[0][1])
    for x, y in points[1:]:
        path.lineTo(x, H-y)
    path.close()
    p.setFillColor(rgb(color))
    p.drawPath(path, stroke=0, fill=1)


def stroke(points, color, width=1, dash=()):
    p.saveState()
    p.setLineCap(1)
    p.setLineJoin(1)
    p.setLineWidth(width)
    p.setStrokeColor(rgb(color))
    p.setDash(list(dash))
    path = p.beginPath()
    path.moveTo(points[0][0], H-points[0][1])
    for x, y in points[1:]:
        path.lineTo(x, H-y)
    p.drawPath(path, stroke=1, fill=0)
    p.restoreState()


def text(x, y, value, size=10.5, face=regular, color=ink, align=0., limit=None):
    length = stringWidth(value, face, size)
    if limit and length > limit:
        raise ValueError(f'{value} exceeds text width by {length - limit}')
    p.setFillColor(rgb(color))
    p.setFont(face, size)
    p.drawString(x-length*align, H-y, value)


def disk(x, y, r, fill):
    p.setFillColor(rgb(fill))
    p.circle(x, H-y, r, stroke=0, fill=1)


def spot(x, y, letter, r=10.5):
    disk(x, y, r+1.55, paper)
    disk(x, y, r, ink)
    disk(x, y, r-1.27, gold)
    text(x, y+3.46, letter, 10.3, bold, ink, .5)


def desk(x, y, color, r=9.1):
    for a, c in ((r+1.55, paper), (r, color), (r*.495, paper)):
        polygon([(x-a,y), (x,y-a), (x+a,y), (x,y+a)], c)


def base(x, y, team):
    rect(x-11, y-8, 22, 16, paper)
    rect(x-9.75, y-6.75, 19.5, 13.5, sides[team])
    text(x, y+3.1, ['DE','SU'][team], 9.6, mono, paper, .5)


def chart(n):
    with (RAW / f'Sheet{n}.csv').open(encoding='utf-8', newline='') as stream:
        rows = csv.reader(stream)
        header = next(rows)
        assert header[:2] == ['sheet', names[n].upper()]
        w, h, density = map(int, header[2:])
        dots = defaultdict(list)
        for key, x, y, z in rows:
            assert abs(float(z)) < .01, f'{key} needs a multi-level route'
            dots[key].append((float(x), float(y)))
    terrain = (RAW / f'Sheet{n}.grid').read_bytes()
    assert len(terrain) == w*h and set(terrain) <= {0, 1, 2, 3}
    # This raster is drawn from collision categories. Its natural resolution
    # is eight samples per metre. All routes, marks and lettering are vectors.
    grid = Image.frombytes('P', (w,h), terrain)
    palette = ['384948','938a73','c5cfbf','eee9db']
    grid.putpalette(list(bytes.fromhex(''.join(palette))))
    return w/density, h/density, ImageReader(grid.convert('RGB')), dots


def path_line(pts, color, team):
    stroke(pts, paper, 4.25)
    stroke(pts, color, 2.25, () if team == 0 else (4.6,3.24))
    lengths = [hypot(b[0]-a[0], b[1]-a[1]) for a,b in zip(pts,pts[1:])]
    d = .399*sum(lengths)
    for a, b, dl in zip(pts, pts[1:], lengths):
        if d > dl or dl < .001:
            d -= dl
            continue
        u,v = (b[0]-a[0])/dl, (b[1]-a[1])/dl
        x,y = a[0]+d*u, a[1]+d*v
        for r,c in [(5.25,paper), (3.8,color)]:
            polygon([(x+u*r*1.64,y+v*r*1.64),
                     (x-u*r-v*r,y-v*r+u*r),
                     (x-u*r+v*r,y-v*r-u*r)], c)
        break


def map_frame(w, h, ground, dots):
    left, top, width, height = 28,108,459,378
    scale = min((width-4)/w, (height-4)/h)
    xx,yy = left+(width-scale*w)/2,top+(height-scale*h)/2
    def place(pt):
        return xx+pt[0]*scale,yy+pt[1]*scale
    rect(left,top,width,height,'#deded3')
    rect(xx-.9,yy-.9,w*scale+1.8,h*scale+1.8,ink)
    p.drawImage(ground,xx,H-yy-h*scale,w*scale,h*scale)
    for j in range(-4,5):
        gx = xx + scale*(w*.5+10*j)
        if xx < gx < xx+scale*w:
            stroke([(gx,yy),(gx,yy+h*scale)],'#a6ada0',.28,(1.,3.))
    for j in range(1,9):
        gy = yy+scale*10*j
        if gy < yy+h*scale:
            stroke([(xx,gy),(xx+scale*w,gy)],'#a6ada0',.28,(1.,3.))
    pickups = list(dots)[:3]
    order = sorted(range(3),key=lambda j:dots[pickups[j]][0][1])
    for team, color in enumerate(sides):
        for j in order:
            route = dots[f'path{team}{j}']
            assert route[0] == dots[pickups[j]][0]
            assert hypot(*(a-b for a,b in zip(route[-1],dots[f'desk{team}'][0]))) < .92
            path_line(list(map(place,route)), color, team)
    for team,color in enumerate(sides):
        base(*place(dots['base'+str(team)][0]),team)
        desk(*place(dots['desk'+str(team)][0]),color)
    for letter,j in zip('ABC',order):
        spot(*place(dots[pickups[j]][0]),letter)
    text(left,99,'GROUND PLAN    /    M  IN GAME',9.65,mono,slate)
    text(left+width,99,f'{w:g} x {h:g} m     /     NORTH UP',9.5,mono,slate,1.)
    routes = []
    for j in order:
        lengths = []
        for team in range(2):
            route = dots[f'path{team}{j}']
            dist = sum(hypot(b[0]-a[0], b[1]-a[1]) for a,b in zip(route,route[1:]))
            lengths.append(round(dist))
        routes.append((pickups[j], lengths))
    return routes,scale

def body(x, top, content):
    words, line, lines = content.split(), '', []
    for word in words:
        more = (line+' '+word).strip()
        if stringWidth(more,regular,10.75) > 216:
            lines.append(line)
            line = word
        else:
            line = more
    lines.append(line)
    assert len(lines) <= 3
    for i,s in enumerate(lines):
        text(x,top+13.8*i,s,10.75,regular,slate,limit=216)


def draw_page(idx):
    p.bookmarkPage(f'sheet{idx}')
    p.addOutlineEntry(names[idx],f'sheet{idx}')
    rect(0,0,W,H,paper)
    rect(0,0,W,72,ink)
    rect(0,72,W,2.5,gold)
    text(28,25,'RUINS OF STALINGRAD    /    DISPATCH',10.65,mono,gold)
    text(27,55,names[idx],27.25,bold,paper)
    text(W-28,26,'DISTRICT MAPS',10.5,mono,paper,1.)
    text(W-28,53,f'0{idx+1}   /   05',14.5,mono,gold,1.)
    labels,scale = map_frame(*chart(idx))
    for i,team in enumerate(['German spawn','Soviet spawn']):
        x=40+i*139
        base(x,507,i)
        text(x+17,510.5,team,10.8,bold,sides[i])
        stroke([(x-9,530),(x+12,530)],sides[i],2.1,() if i==0 else (4.,3.25))
        desk(x+15,530,sides[i],7.25)
        text(x+29,533.5,'Route to desk',10.,regular,slate)
    x=484-10*scale
    for n in range(2):
        rect(x+n*scale*5,503,scale*5,4,[ink,'#a7aa9e'][n])
    text(x-8,509,'10 m',9.5,mono,slate,1.)
    for n,(name,fill) in enumerate([('Blocked','#384948'),('Low','#938a73'),('Covered','#c5cfbf')]):
        tx=[304,372,424][n]
        rect(tx,525,8,8,fill)
        text(tx+12,532.5,name,10.,regular,slate)
    rect(501.5,91,.85,449,border)
    x=518
    p.drawImage(str(SOURCE/'Depot'/(photos[idx]+'.jpg')),x,H-92-138.375,246,138.375)
    text(x,256,'Three possible pickups',17.25,bold)
    text(x,274,'Distances follow the routes to each desk.',10.9,regular,slate)
    for k,(area, lengths) in enumerate(labels):
        y=304+84*k
        rect(x,y-16,246,.75,border)
        spot(x+10,y+4,'ABC'[k])
        text(x+29,y+8,area,13.1,bold,limit=112)
        for t in (0,1):
            text(x+246-53*(1-t),y+7,('DE','SU')[t] + f' {lengths[t]} m',9.45,mono,sides[t],1.,49)
        body(x+29,y+26,notes[area])
    rect(28,549,736,.9,border)
    text(28,567,'Open any district',10.2,bold,brass)
    text(764,567,'Press M and look for the gold envelope. Your position pulses to the enemy every four seconds while carrying.',10.,regular,slate,1.)
    for n,title in enumerate(names):
        x=28+n*148.2
        rect(x,576,143.2,24,ink if idx==n else '#e1e5da')
        text(x+71.6,591.3,str(n+1).zfill(2)+'   '+title,10.1,bold,gold if idx==n else ink,.5,139)
        p.linkRect('',f'sheet{n}',(x,H-600,x+143.2,H-576),relative=0,thickness=0)
    p.showPage()


for i in range(len(names)):
    draw_page(i)
p.save()
shutil.copyfile(OUT, SOURCE / 'Depot' / OUT.name)
print('Built five district sheets in',OUT)
