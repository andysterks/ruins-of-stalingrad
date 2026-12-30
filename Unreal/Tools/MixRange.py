"""Prepare the firing-test sound effects from the two original Sound reels
and the project's combat library. Requires NumPy and SciPy. The resulting
game-ready WAV files are checked in, so this is optional for a normal build.
"""
from pathlib import Path
from argparse import ArgumentParser
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfilt

args = ArgumentParser()
args.add_argument("range", type=Path)
args.add_argument("foley", type=Path)
args.add_argument("library", type=Path)
files = args.parse_args()
out = Path(__file__).resolve().parent / "Audio"
sr = 48000

def clip(name, start=0., length=5., rate=1., cutoff=0):
    path = {"range": files.range, "foley": files.foley}.get(name, files.library / ("S_"+name+".wav"))
    hz, audio = wavfile.read(path)
    a = audio[round(start*hz):round((start+length)*hz)].astype(float)
    if a.ndim == 2:
        a = a.mean(axis=1)
    a = np.interp(np.arange(0, len(a)-1, rate*hz/sr), np.arange(len(a)), a)
    a = sosfilt(butter(2, 39, fs=sr, btype='high', output='sos'),a)
    if cutoff:
        a = sosfilt(butter(2, cutoff, fs=sr, output='sos'),a)
    taper = min(1050, len(a))
    a[-taper:] *= np.linspace(1., 0., taper)
    a[:30] *= np.linspace(0., 1., 30)
    return a / np.max(np.abs(a))

def render(name, layers):
    length = max(round(delay*sr) + len(a) for delay, _, a in layers)
    mix = np.zeros(length)
    for delay, scale, audio in layers:
        i = round(delay*sr)
        mix[i:i+len(audio)] += scale*audio
    mix = np.tanh(mix * 1.18)
    mix = mix / np.max(np.abs(mix)) * .89
    wavfile.write(out/("S_"+name+".wav"),sr, np.round(mix*32767.).astype('<i2'))

# A sharp near report over the wider reflections. The lower layers use
# material from the original project, with the heavy tail kept off the bolt.
for i, offset in enumerate((.016, 2.995, 6.014)):
    crack = clip('range',offset,1.8,.889-.022*i)
    render('mosin'+str(i+1),[(.0,.86,clip('report',0,1.45,.931+.021*i)),
        (.003,.64,crack),(.005,.56,clip('he',0,.46,1.415,340)),
        (.114+i*.006,.105,clip('range',offset,1.12,.81,2700))])
render('fragment',[(.0,.81,clip('range',12.476,3.25,.915)),(.0,.66,clip('he',0,2.93,.895)),
    (.021,.53,clip('explosion',.181,3.6,.986)),(.029,.46,clip('range',8.987,2.51,.83,2000))])
render('cycle',[(.0,.77,clip('foley',8.139,.793,1.09)),(.109,.29,clip('bolt',.704,.35,1.2)),
                 (.18,.115,clip('case',.0,.52,1.29))])
render('feed',[(.0,.6,clip('foley',10.266,.87,.97)),(.29,.4,clip('bolt',.715,.34)),
               (.915,.47,clip('foley',6.172,.24,.84)),(1.19,.42,clip('foley',8.138,.93,1.1))])
render('ringpin',[(.0,.8,clip('foley',6.166,.253,.81)),(.025,.28,clip('case',0,.245,1.5))])
render('knock',[(0,.76,clip('foley',.196,.54,1.4)),(.0,.49,clip('steel1',.0,.21,.665,3800))])
render('strike',[(0,.92,clip('foley',.198,.395,1.21)),(.0,.67,clip('dirt1',0,.364,.77,5500))])
render('fall',[(.0,.9,clip('foley',2.125,.66,.83)),(.0,.3,clip('wood',.744,.79,.935,4400)),
               (.157,.32,clip('foley',.199,.37,1.14)),(.248,.12,clip('steel1',0,.242,.71,3600))])
render('brick',[(.0,.84,clip('dirt1',0,.53)),(.064,.239,clip('wood',.96,.491,1.25))])
render('iron',[(.0,.7,clip('steel1',0,.337,1.17)),(.013,.47,clip('case',0,.78,.855))])
