"""Twin Houses artillery, a short report distinct from the air strike.

FieldGun.wav is an original isolated Sound effect. Keep the source out of
the folder imported by Unreal. Render with NumPy and SciPy as in MixHouses.
"""
import numpy as np
from scipy.io import wavfile
from MixHouses import audio, sr, time, band, noise, put, save, voice, rng


def render():
    rate, recording = wavfile.read(audio.parent / "Takes" / "FieldGun.wav")
    take = recording.astype(float) / 32768.
    if take.ndim == 2:
        take = take.mean(axis=1)
    onset = max(0, np.flatnonzero(abs(take) > .02)[0] - int(.002*rate))
    take = take[onset:]
    crack = np.interp(np.arange(0, len(take)-1, rate*.88/sr), np.arange(len(take)), take)
    t = time(2.25)
    # Short mid-bass pressure wave followed by a hard return from the
    # opposite frontage. Leave the sustained sub-bass for the dive bomb.
    body = (1.25*noise(t, 86, 212)+.87*noise(t, 224, 945))*np.exp(-10.6*t)
    body += 1.37*np.sin(2*np.pi*(96*t+3.4*(1-np.exp(-t*47))))*np.exp(-21*t)
    body += noise(t, 310, 5100)*np.exp(-36*t)*.73
    body *= np.minimum(1., t*680.)
    put(body, band(crack, 126, 14200), .001, 3.48)
    wave = body.copy()
    for delay, gain in [(.055,.36), (.121,.215), (.282,.11), (.446,.056)]:
        put(wave, band(body, 142, 2460), delay, gain)
    for delay in [.124,.188,.251,.326,.37,.524,.67,.952]:
        put(wave, voice("brick", rng.uniform(.94, 1.73)), delay, rng.uniform(.18,.52)*np.exp(-delay*1.61))
    save("artillery", band(wave, 69, 15200), .91)

    # A single descending rush. End it at contact even as the player
    # moves, without the second rising whistle of the long warning cue.
    t = time(1.45)
    f = t / 1.45
    pitch = np.interp(f, [0., .31, .58, .8, .93, 1.], [1652., 1501., 1370., 1120., 790., 635.])
    pitch += 6*np.sin(t*52) + 13*noise(t, 2., 16.)
    phase = np.cumsum(pitch)*2*np.pi/sr
    air = noise(t, 240, 2650)*.6 + noise(t, 440, 1140)*.24
    air += .85*np.sin(phase) + .215*np.cos(phase*2.012) + .15*np.sin(phase*.78)
    rush = noise(t, 143, 890) + .55*noise(t, 872, 6230)
    rise = np.interp(f, [0., .18, .47, .71, .935, 1.], [0., .08, .22, .43, .81, 1.])
    save("shellwind", air*rise*(1-.39*f**4) + .89*rush*f**6, .63)


if __name__ == "__main__":
    render()
