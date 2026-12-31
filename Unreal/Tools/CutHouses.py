"""Cut actual 30 fps, 1920x1080 HouseLab takes. No interpolation or stock footage.
Exterior cameras use a mix of the game assets. First-person takes use the game mixer.
"""
from pathlib import Path
from argparse import ArgumentParser
import subprocess

here = Path(__file__).resolve().parent
args = ArgumentParser(description=__doc__)
args.add_argument("edit", choices=["tuning", "east", "eastpass", "compare", "breach", "light", "street", "dive", "scatter", "player", "reel", "all", "craters", "charges", "shelter", "radio", "map", "battery", "listen", "piles", "mortars"])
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
    comparison = edit in ("compare", "scatter", "tuning")
    name, take, caption, motor = {
        # Take 6 is the archived seed 14 flight from 29c3f65.
        "tuning": ("Stuka-Comparison", 6, "STUKA    /    SAME AIM AND BUILDING", "siren"),
        "east": ("House-16", 7, "HOUSE 16    /    STUKA", "siren"),
        "eastpass": ("Four-Bomb-Pass", 8, "HOUSE 16    /    FOUR LIGHT BOMBS", "engines"),
        "scatter": ("Four-Bombs-Spread", 3, "LIGHT BOMBER    /    SAME MARK", "engines"),
        "compare": ("New-Strike", 2, "STUKA    /    SAME IMPACT POINT", "siren"),
        "breach": ("Satchel-Breach", 4, "HOUSE 17    /    SATCHEL", ""),
        "light": ("Light-Pass", 3, "LIGHT BOMBER    /    FOUR HITS", "engines"),
        "street": ("Wide-Pass", 5, "LIGHT BOMBER    /    ALL FOUR WIDE", "engines"),
        "dive": ("Stuka-Revised", 9, "HOUSE 17    /    STUKA", "siren")
    }[edit]
    dest = args.out / (name + ".mp4")
    inputs, filters = [], []
    for idx in ([take, 5 if edit == "scatter" else 9] if comparison else [take]):
        for n in range(300):
            if not frame(idx, n).is_file():
                raise RuntimeError(f"Missing frame {frame(idx,n)}")
        inputs += ["-framerate", "30", "-threads", "3", "-i", str(frame(idx, 0).parent / "shot%04d.png")]
    if comparison:
        left, right = ("FOUR ROOF HITS", "ALL FOUR WIDE") if edit == "scatter" else ("01    /    HOUSE 17", "02    /    HOUSE 17")
        if edit == "tuning":
            left, right = "PREVIOUS", "REVISED"
        filters.extend([
            "[0:v]format=yuv420p,split[craft][source]",
            "[craft]trim=end_frame=52,setpts=PTS-STARTPTS,"+plate(caption,48,582)+"[a]",
            "[source]trim=start_frame=52,setpts=PTS-STARTPTS,crop=960:1080:592:0[l]",
            "[1:v]format=yuv420p,trim=start_frame=52,setpts=PTS-STARTPTS,crop=960:1080:592:0[r]",
            "[l][r]hstack=inputs=2,drawbox=x=958:y=0:w=4:h=1080:color=0x151918:t=fill,"
            + plate(left, 46, 225 if edit == "tuning" else 304)+","+plate(right, 1006, 225 if edit == "tuning" else 304)+"[b]",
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
        for i, pitch in enumerate((1.18, 1.07, 1.21, 1.12)):
            fx("rupture", 3.079 + .14*i, .62, pitch, -.42 + i*.28)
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


def field_test(name, clips):
    """Continuous gameplay per cut, with the matching game mixer samples."""
    inputs, fx, streams = [], [], []
    for i, (take, start, stop, title) in enumerate(clips):
        base = args.folder.parent
        photos = base / "HouseReel" / f"Take{take}"
        wave = base / "BouncedWavFiles" / f"House17-{take}.wav"
        frames = stop - start
        for n in range(start, stop):
            f = photos / f"shot{n:04d}.png"
            if not f.is_file():
                raise FileNotFoundError(f)
        inputs.extend(["-threads", "2", "-framerate", "30", "-start_number", str(start),
                       "-t", f"{frames/30:.6f}", "-i", str(photos / "shot%04d.png"),
                       "-ss", f"{start/30:.6f}", "-t", f"{frames/30:.6f}", "-i", str(wave)])
        width = 52 + len(title)*16
        label = plate(title, int(960-width/2), width, .16, min(2.6, frames/30-.5), 833) if title else "null"
        if args.edit == "listen":
            label = plate(title, 42, width, .03, frames/30, 42)
        fx.append(f"[{2*i}:v]trim=end_frame={frames},setpts=PTS-STARTPTS,setsar=1,format=yuv420p,"
                  f"{label},fade=in:d=0.11,fade=out:st={(frames-5)/30}:d=0.16[v{i}]")
        fx.append(f"[{2*i+1}:a]aresample=48000,aformat=channel_layouts=stereo,apad,"
                  f"atrim=end_sample={frames*1600},asetpts=PTS-STARTPTS,afade=in:d=0.06,"
                  f"afade=out:st={frames/30-.24}:d=0.23[a{i}]")
        streams.append(f"[v{i}][a{i}]")
    # Keep exactly the same uncompressed gain on both comparison impacts.
    gain = "volume=2dB" if args.edit == "listen" else "volume=5dB,alimiter=limit=.85:level=false:latency=1"
    fx.append("".join(streams)+f"concat=n={len(clips)}:v=1:a=1[v][mix];[mix]{gain}[a]")
    dest = args.out / name
    subprocess.run([args.ffmpeg, "-hide_banner", "-loglevel", "error", "-y", *inputs,
                    "-filter_complex_threads", "3", "-filter_complex", ";".join(fx),
                    "-map", "[v]", "-map", "[a]", "-threads", "4", "-c:v", "libx264",
                    "-preset", "veryfast", "-crf", "17", "-pix_fmt", "yuv420p",
                    "-c:a", "aac", "-b:a", "192k", "-movflags", "+faststart", str(dest)], check=True)
    print(f"Saved {dest}")


def reel():
    """A single review cut. Seconds in the exterior camera are condensed."""
    clips = [
        ("House-16-Opening", 0, 4.8, ""),
        ("House-16", 0, 10, ""),
        ("Four-Bomb-Pass", 0, 10, ""),
        # One placement and both fuses play in real time. Cut across most
        # of the second hold once the player has reached the next window.
        ("Chain-Reaction", 0, 17.7, ""),
        ("Chain-Reaction", 21.65, 34, ""),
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
    # Leave headroom for intersample peaks after the final AAC encode.
    filters.append("".join(parts)+f"concat=n={len(parts)}:v=1:a=1[v][mix];[mix]volume=-2.8dB[a]")
    dest = args.out / "Twin-Houses.mp4"
    subprocess.run([args.ffmpeg, "-hide_banner", "-loglevel", "error", "-y", *inputs,
                    "-filter_complex", ";".join(filters), "-map", "[v]", "-map", "[a]",
                    "-threads", "8", "-c:v", "libx264", "-preset", "fast", "-crf", "17",
                    "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "192k", "-movflags", "+faststart",
                    str(dest)], check=True)
    print(f"Saved {dest}")


# The radio fixture advances the real simulation during each quiet wait.
# Cut at those boundaries so the viewer can see where time has elapsed.
if args.edit == "shelter":
    player(25, "Crater-Cover", 17)
elif args.edit == "map":
    field_test("Bombing-Map.mp4", [
        (27, 0, 210, ""),
        (27, 234, 482, "HOUSE 17    /    FOUR BOMBS"),
    ])
elif args.edit == "radio":
    field_test("Air-Orders.mp4", [
        (26, 0, 142, "PREVIEW    /    CANCEL    /    STUKA"),
        (26, 243, 340, "FIRST CALL    /    SINGLE DIVE"),
        (26, 380, 465, "BOTH AIRCRAFT SHARE THE TIMER"),
        (26, 465, 596, "47 SECONDS LATER    /    BOMBER"),
        (26, 728, 850, "FOUR BOMBS    /    ONE CALL"),
        (26, 990, 1110, "THIRD FLIGHT    /    TWO LEFT"),
    ])
elif args.edit == "listen":
    field_test("Shell-and-Stuka.mp4", [
        (32, 250, 372, "ARTILLERY"),
        (33, 250, 453, "STUKA"),
    ])
elif args.edit == "battery":
    field_test("Gun-Battery.mp4", [(32, 50, 659, "")])
elif args.edit == "piles":
    field_test("House-17-Rubble.mp4", [(31, 71, 686, "")])
elif args.edit == "mortars":
    field_test("Mortar-Craters.mp4", [(28, 50, 523, "")])
elif args.edit == "craters":
    field_test("Crater-Walk.mp4", [
        (19, 119, 447, "LIGHT BOMBER    /    FOUR MISSES"),
        (18, 120, 651, "STUKA    /    STREET IMPACT"),
    ])
elif args.edit == "charges":
    field_test("Satchels.mp4", [
        (20, 11, 499, "SATCHEL    /    BACK WALL"),
        (21, 87, 425, "SATCHEL    /    INSIDE THE HALL"),
        (22, 0, 526, "OTTO    /    BOT ASSAULT"),
    ])
elif args.edit == "all":
    export("east")
    export("eastpass")
elif args.edit not in ("player", "reel"):
    export(args.edit)
if args.edit in ("player", "all"):
    player(15, "House-16-Opening", 12)
    player(16, "Chain-Reaction", 34)
if args.edit in ("reel", "all"):
    reel()
