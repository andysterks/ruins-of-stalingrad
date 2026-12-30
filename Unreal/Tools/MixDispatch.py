"""Build the field kit from original effects, our existing game library and
the Sound session reel. The exported 48 kHz mono WAVs ship in Tools/Audio.
Usage: python MixDispatch.py <signals.wav> <original game audio folder>
"""
from pathlib import Path
from argparse import ArgumentParser
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfilt

cli = ArgumentParser()
cli.add_argument("signals", type=Path)
cli.add_argument("library", type=Path)
args = cli.parse_args()
out = Path(__file__).resolve().parent / "Audio"
sr = 48000
rng = np.random.default_rng(194210)

def band(wave, lo, hi):
    return sosfilt(butter(2, [lo, hi], fs=sr, btype='bandpass', output='sos'), wave)

def take(name, start, length, rate=1., lo=50., hi=17400.):
    path = args.signals if name == "wire" else args.library / ("S_" + name + ".wav")
    hz, data = wavfile.read(path)
    a = data.astype(float)
    if a.ndim == 2:
        a = a.mean(axis=1)
    seg = a[round(start*hz):round((start+length)*hz)]
    v = np.interp(np.arange(0., len(seg)-1, rate*hz/sr), np.arange(len(seg)), seg)
    v = band(v, lo, hi)
    v[:35] *= np.linspace(0, 1, 35)
    fade = min(len(v)//3, sr//16)
    v[-fade:] *= np.linspace(1, 0, fade)
    return v / np.max(np.abs(v))

def air(length, lo=80, hi=7400, decay=15):
    t = np.arange(round(length*sr))/sr
    a = band(rng.normal(size=len(t)), lo, hi)
    return a*np.minimum(1., t*660)*np.exp(-t*decay) / np.max(np.abs(a))

def render(name, *layers):
    size = max(round(d*sr)+len(v) for d, _, v in layers)
    audio = np.zeros(size)
    for delay, gain, samples in layers:
        i = round(delay*sr)
        audio[i:i+len(samples)] += gain*samples
    audio = np.tanh(audio*1.52)
    audio *= .916/np.max(np.abs(audio))
    audio[-400:] *= np.linspace(1., 0., 400)
    wavfile.write(out/("S_"+name+".wav"), sr, np.int16(np.round(audio*32767)))

for name, source, stretch, gain, tail in [
        ("p38", "mp40", 1.152, .28, .078), ("schmeisser", "mp40", .936, .404, .102),
        ("shpagin", "m1919d", 1.208, .335, .074), ("mg34", "m1919b", 1.027, .591, .095),
        ("dp27", "m1919c", .911, .623, .125)]:
    heavy = name in ('dp27', 'mg34')
    shot = take(source, 0, .69, stretch)
    thump = take('m2b' if heavy else 'm1919a', 0, .356, stretch*1.025, 47, 550)
    steel = take('wire', 9.058, .342, stretch*1.284, 1230)
    distance = take("report", .01, .71, stretch, 166, 2100)
    render(name, (0, .86, shot), (.002, gain, thump), (.013, .196, steel),
           (.006, .172, air(.36, 154, 10100, 26)), (tail, .126, distance),
           (tail*1.61, .059, distance*.71))

render("handset", (0, .88, take('wire', 0., 1.32, .882, 380, 7300)))
render("satchel", (0, .8, take('wire', 3., 2.31, 1.161)),
       (.332, .425, take('pull', 1.39, .606, 1.035)))
render("signal", (0., .822, take('wire', 6., 1.91, 1.21, 500, 4300)),
       (.05, .15, air(1.04, 1340, 5380, 3.7)))
render("change", (0., .67, take('pull', .1, .471, 1.19, 110, 3800)),
       (.114, .414, take('wire', 9.034, .38, .862)))
render("point", (0., .661, take('wire', 6.06, .439, .89, 460, 4010)),
       (.144, .671, take('wire', .003, .5, .846, 176, 6200)))
render("mag", (0., .73, take('wire', 9.031, .56, .783)),
       (.216, .217, take('pull', .094, .892, .97)), (.835, .9, take('reload', .439, .686, 1.05)),
       (1.339, .57, take('bolt', .658, .485, .96)))
render("lob", (0., .87, take('pull', .14, .47, 1.393, 74, 6900)),
       (.004, .54, air(.277, 170, 1300, 16)), (.056, .17, take('case', 0., .306, 1.83)))
render("pass", (0., .93, air(.219, 1700, 9800, 50)), (.002, .83, air(.383, 283, 830, 29)),
       (.063, .29, take('report', .016, .454, 1.8, 510, 2350)))
wind = air(3., 125, 1520, .31)
time = np.arange(len(wind))/sr
render("incoming", (0., .64, wind * np.clip(time*.91, 0., 1.)**2),
       (.0, .182, take("wire", 15.2, 2.72, .951, 133, 5170)),
       (.648, .414, take("wire", 15.16, 2.75, 1.23, 82, 4320)),
       (1.126, .451, air(1.824, 217, 3870, .32)))
