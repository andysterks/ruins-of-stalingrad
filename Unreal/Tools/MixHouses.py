"""Print the Twin Houses effects from original voices and the existing Ruins effects."""
from pathlib import Path
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfilt
sr = 48000
audio = Path(__file__).parent / "Audio"
rng = np.random.default_rng(21243)

def band(x, low, high):
    return sosfilt(butter(2, [low, high], 'bandpass', fs=sr, output='sos'), x)

def noise(t, low, high):
    x = band(rng.normal(size=t.shape), low, high)
    return x / max(x.std(), 1e-7)

def save(voice, x, level=.87):
    x = np.tanh(.3*x)
    x[-2200:] *= np.linspace(1., 0., 2200)
    x[:20] *= np.linspace(0., 1., 20)
    wavfile.write(audio / f"S_{voice}.wav", sr, np.int16(32766*level*x/max(.0001, np.max(np.abs(x)))))

def voice(name, rate=1.):
    hz, x = wavfile.read(audio / f"S_{name}.wav")
    x = np.asarray(x, dtype=float)/32768.
    if x.ndim == 2:
        x = np.mean(x, axis=1)
    return np.interp(np.arange(0., len(x)-1, rate*hz/sr), np.arange(len(x)), x)

def time(seconds):
    return np.arange(round(seconds*sr))/sr

def put(dest, wave, start, level=1.):
    i = round(sr*start)
    n = min(len(wave), len(dest)-i)
    if n > 0:
        dest[i:i+n] += wave[:n]*level

def weather(t, seconds):
    return np.interp(t, np.arange(0., t[-1]+seconds, seconds), rng.normal(size=int(np.ceil(t[-1]/seconds))+1))

def motor(seconds, dive):
    t = time(seconds)
    a = t/seconds
    envelope = np.interp(a,[0,.11,.46,.51,.62,.78,1],[.049,.18,.85,1.,.34,.11,.0])
    whine = np.interp(a,[0,.22,.41,.47,.55,.59,.74,1.],[265,326,413,473,510,398,265,181])
    wave = np.zeros_like(t)
    for ratio in ([1] if dive else [1.,1.084]):
        hz = np.interp(a,[0,.28,.47,.546,.63,.9],[31,33,37,27,24,21])*ratio
        phase = 2*np.pi*np.cumsum(hz*(1.+.013*weather(t,.041)))/sr
        pulse = .5+.38*np.sin(phase*3.)+.11*np.sin(phase)
        for k in [1.,2.,3.,5.99,6.01,9.,12.,17.94]:
            wave += np.cos(phase*k+rng.uniform(-3,3))*(.97 if k==3. else .42)/np.sqrt(k*.6)
        wave += pulse*(noise(t,60,280)*.67+noise(t,390,2150)*.32)+noise(t,31,91)*.28
    if dive:
        s = 2*np.pi*np.cumsum(whine*(1.+weather(t,.07)*.008))/sr
        siren = np.sin(s)+.52*np.sin(2*s+.06)+.24*np.sin(3*s)+.085*np.sin(s*6)
        wave += .64*siren*(1.+.34*weather(t,.043)) + .22*noise(t,470,2060)
    dry = wave*envelope
    for lag,v in [(.079,.18),(.133,.12),(.292,.085)]:
        put(dry,band(wave,97,1950)*envelope,lag,v)
    save("siren" if dive else "engines", dry, .75)

def burst():
    t = time(5.8)
    x = (noise(t,38,75)*1.38+noise(t,103,262)*.76)*np.exp(-2.04*t)
    x += (noise(t,198,2110)*1.6+noise(t,1970,15800)*.66)*np.exp(-12*t)
    x += np.sin(2*np.pi*(t*42+7*(1-np.exp(-t*16))))*np.exp(-4*t)*1.21
    x *= np.minimum(t*372.,1.)
    put(x,voice("fragment",.78),.001,3.)
    for delay,strength in [(.065,.53),(.127,.37),(.184,.34),(.307,.22),(.58,.16),(.91,.09),(1.18,.04)]:
        put(x,band(x.copy(),54,1342),delay,strength)
    x += noise(t,33,125)*np.exp(-.75*t)*.52
    save("rupture",x,.92)

def masonry():
    t = time(3.7)
    x = np.zeros_like(t)
    for j in range(109):
        off = .01+rng.uniform()**1.54*3.59
        v = rng.uniform(.37,1.1)*np.exp(-.73*off)
        if j%4:
            put(x,voice('brick',rng.uniform(.45,1.74)),off,v)
        else:
            put(x,voice('knock',rng.uniform(.41,1.28)),off,v)
        y = time(rng.uniform(.055,.316))
        put(x,noise(y,56,321)*np.exp(-y*19.),off,v*.637)
    x += (noise(t,34,107)*.6+noise(t,248,1647)*.17)*np.exp(-.98*t)*np.minimum(1.,t*6.)
    save("masonry",x,.73)
    t = time(.86)
    y = (noise(t,120,250)*.53+noise(t,652,2049)*.33)*np.interp(t,[0,.28,.49,.77],[.01,.48,1.,.02])
    for i in range(23):
        put(y,voice("knock",.69+.21*weather(t,.062)[0]),rng.uniform(.04,.54),.43)
    save("cracking",y,.47)

if __name__ == "__main__":
    motor(6.,True)
    motor(6.,False)
    burst()
    masonry()
