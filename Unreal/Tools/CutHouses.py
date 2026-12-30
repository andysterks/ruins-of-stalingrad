"""Cut actual 30 fps, 1920x1080 HouseLab takes. No interpolation or stock footage.
Exterior cameras use a mix of the game assets. First-person takes use the game mixer.
"""
from pathlib import Path
from argparse import ArgumentParser
import subprocess

here = Path(__file__).resolve().parent
args = ArgumentParser(description=__doc__)
args.add_argument("edit", choices=["compare", "breach", "light", "street", "dive", "scatter", "player", "reel", "all"])
args.add_argument("--ffmpeg", default="ffmpeg")
args.add_argument("--folder", type=Path, default=here.parent / "Saved" / "HouseLab")
args.add_argument("--out", type=Path, default=here.parents[1] / "scratch" / "Reviews" / "TwinHouses")
args = args.parse_args()
args.out.mkdir(parents=True, exist_ok=True)


def plate(text, xpos, width, start=0., stop=9.99, y=44):
    when = f"enable='between(t,{start},{stop})'"
    return (f"drawbox=x={xpos}:y={y}:w={width}:h=64:color=0x101617@0.86:t=fill:{when},"
            f"drawbox=x={xpos}:y={y}:w=6:h=64:color=0xe9b868:t=fill:{when},"
            r"drawtext=fontfile='C\:/Windows/Fonts/bahnschrift.ttf':"
            f"text='{text}':fontsize=30:fontcolor=0xf8eedc:x={xpos+25}:y={y+20}:{when}")


def frame(take, n):
    return args.folder / f"Take{take}" / f"shot{n:04d}.png"


def export(edit):
    comparison = edit in ("compare", "scatter")
    name, take, caption, motor = {
        "scatter": ("Bomb-Spread", 3, "LIGHT BOMBER    /    SAME MARK", "engines"),
        "compare": ("Same-Strike", 2, "STUKA    /    SAME IMPACT POINT", "siren"),
        "breach": ("Satchel", 4, "HOUSE 17    /    SATCHEL", ""),
        "light": ("Light-Bomber", 3, "LIGHT BOMBER    /    TWO HITS", "engines"),
        "street": ("Street-Miss", 5, "LIGHT BOMBER    /    BOTH WIDE", "engines"),
        "dive": ("Stuka", 6, "HOUSE 17    /    STUKA", "siren")
    }[edit]
    dest = args.out / (name + ".mp4")
    inputs, filters = [], []
    for idx in ([take, 5 if edit == "scatter" else 6] if comparison else [take]):
        for n in range(300):
            if not frame(idx, n).is_file():
                raise RuntimeError(f"Missing frame {frame(idx,n)}")
        inputs += ["-framerate", "30", "-threads", "3", "-i", str(frame(idx, 0).parent / "shot%04d.png")]
    if comparison:
        left, right = ("TWO ROOF HITS", "BOTH WIDE") if edit == "scatter" else ("01    /    HOUSE 17", "02    /    HOUSE 17")
        filters.extend([
            "[0:v]format=yuv420p,split[craft][source]",
            "[craft]trim=end_frame=52,setpts=PTS-STARTPTS,"+plate(caption,48,501)+"[a]",
            "[source]trim=start_frame=52,setpts=PTS-STARTPTS,crop=960:1080:592:0[l]",
            "[1:v]format=yuv420p,trim=start_frame=52,setpts=PTS-STARTPTS,crop=960:1080:592:0[r]",
            "[l][r]hstack=inputs=2,drawbox=x=958:y=0:w=4:h=1080:color=0x151918:t=fill,"
            + plate(left, 46, 286)+","+plate(right, 1006, 286)+"[b]",
            "[a][b]concat=n=2:v=1:a=0,fps=30,fade=out:st=9.65:d=0.35[v]"
        ])
    else:
        filters.append("[0:v]format=yuv420p," + plate(caption,48,38+int(len(caption)*15.8),0.,2.72)
                       + ",fade=out:st=9.65:d=0.35[v]")
    mix = []

    def fx(sample, t, gain, ratio=1., pan=0.):
        idx = len(mix) + int(comparison) + 1
        inputs.extend(["-i", str(here / "Audio" / f"S_{sample}.wav")])
        label = f"[s{idx}]"
        filters.append(f"[{idx}:a]aresample=48000,asetrate={round(48000*ratio)},aresample=48000,"
                       f"aformat=channel_layouts=mono,pan=stereo|c0={(1.-pan)*gain:.4f}*c0|c1={(1.+pan)*gain:.4f}*c0,"
                       f"adelay={round(t*1000)}:all=1{label}")
        mix.append(label)

    fx("air", 0., .32)
    fx("drizzle", 0., .098, .92, -.13)
    if motor:
        fx(motor, 0., .58)
    else:
        fx("satchel", 0., .4)
        for j in range(5):
            fx("point", .19+j*.523, .053, 1.43)
    if motor == "engines":
        fx("rupture", 3.079, .87, 1.11, -.29)
        fx("rupture", 3.259, .89, 1.045, .41)
    elif motor:
        fx("rupture", 3.08, 1.31)
    else:
        fx("fragment", 3.025, 1.1, 1.06)
        fx("rupture", 3.037, .68, 1.19)
    if edit != "street":
        fx("cracking", 3.26, .49, 1.22 if not motor else .97, -.24)
        fx("masonry", 3.49, .735, 1.25 if not motor else 1., .15)
        if motor:
            fx("masonry", 4.27, .61, .789, -.29)
            fx("brick", 6.42, .43, .81, .38)
            fx("knock", 7.06, .21, .76, -.42)
    else:
        fx("brick", 3.56, .41, .95, -.26)
    filters.append("".join(mix) + f"amix=inputs={len(mix)}:normalize=0,afade=in:d=0.06,"
                   "afade=out:st=9.18:d=0.8,alimiter=limit=0.89:attack=5:release=105:level=false[a]")
    cmd = [args.ffmpeg, "-hide_banner", "-loglevel", "error", "-y", *inputs,
           "-filter_complex", ";".join(filters), "-map", "[v]", "-map", "[a]",
           "-t", "10", "-c:v", "libx264", "-threads", "7", "-crf", "16",
           "-preset", "veryfast", "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "192k",
           "-movflags", "+faststart", str(dest)]
    subprocess.run(cmd, check=True)
    print(f"Saved {dest}")


def player(take, name, seconds):
    folder = args.folder.parent / "HouseReel" / f"Take{take}"
    for n in range(seconds*30):
        file = folder / f"shot{n:04d}.png"
        if not file.is_file():
            raise RuntimeError(f"Missing frame {file}")
    sound = args.folder.parent / "BouncedWavFiles" / f"House17-{take}.wav"
    dest = args.out / (name + ".mp4")
    subprocess.run([args.ffmpeg, "-loglevel", "error", "-y", "-framerate", "30",
                    "-i", str(folder/"shot%04d.png"), "-i", str(sound), "-t", str(seconds),
                    "-vf", f"fade=in:st=0:d=0.19,fade=out:st={seconds-.27}:d=0.27",
                    "-af", f"volume=2.67,afade=in:st=0:d=0.1,afade=out:st={seconds-.53}:d=0.5,"
                           "alimiter=limit=.87:level=false,apad", "-threads", "7", "-c:v", "libx264",
                    "-preset", "veryfast", "-pix_fmt", "yuv420p", "-crf", "16", "-c:a", "aac",
                    "-b:a", "192k", "-movflags", "+faststart", str(dest)], check=True)
    print(f"Saved {dest}")


def reel():
    """A single review cut. Seconds in the exterior camera are condensed."""
    clips = [
        ("Same-Strike", 0, 10, ""),
        ("Target-Circle", 0, 2.6, ""),
        ("Bomb-Spread", 0, 10, ""),
        ("Through-the-Wall", 0, 12, plate("SATCHEL    /    5 SECOND FUSE", 48, 462, .25, 3.9)),
        ("Into-the-Ruins", 3, 18, plate("STUKA    /    STREET LEVEL", 48, 424, 0, 2.85)+","+
            plate("PRONE    /    RUBBLE COVER", 48, 444, 9.47, 11.04)),
    ]
    inputs, filters, parts = [], [], []
    for i, (name, start, end, label) in enumerate(clips):
        inputs.extend(["-threads", "3", "-i", str(args.out / (name+".mp4"))])
        layers = ("," + label) if label else ""
        filters.append(f"[{i}:v]trim=start_frame={round(start*30)}:end_frame={round(end*30)},"
                       f"setpts=PTS-STARTPTS,setsar=1{layers}[v{i}]")
        filters.append(f"[{i}:a]aresample=48000,aformat=channel_layouts=stereo,"
                       f"atrim=start={start}:end={end},asetpts=PTS-STARTPTS,"
                       f"afade=in:d=0.055,afade=out:st={end-start-.115}:d=0.11[a{i}]")
        parts.append(f"[v{i}][a{i}]")
    filters.append("".join(parts)+f"concat=n={len(parts)}:v=1:a=1[v][a]")
    dest = args.out / "House-17.mp4"
    subprocess.run([args.ffmpeg, "-hide_banner", "-loglevel", "error", "-y", *inputs,
                    "-filter_complex", ";".join(filters), "-map", "[v]", "-map", "[a]",
                    "-threads", "8", "-c:v", "libx264", "-preset", "fast", "-crf", "17",
                    "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "192k", "-movflags", "+faststart",
                    str(dest)], check=True)
    print(f"Saved {dest}")


outdoor = ["compare", "breach", "light", "street", "dive", "scatter"]
for part in outdoor:
    if args.edit in (part, "all"):
        export(part)
if args.edit in ("player", "all"):
    player(10, "Through-the-Wall", 12)
    player(11, "Into-the-Ruins", 18)
    player(12, "Target-Circle", 14)
if args.edit in ("reel", "all"):
    reel()
