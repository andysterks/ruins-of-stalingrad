// Edit real-time Twin Houses captures. Cut points are game frames, out exclusive.
// Combining audio with its source picture here keeps every impact in sync.
const { readFileSync, writeFileSync, existsSync, mkdirSync, statSync } = require('node:fs');
const { join, resolve } = require('node:path');
const { spawnSync } = require('node:child_process');
const { chromium } = require('playwright-core');
const assert = require('node:assert/strict');
const base = resolve(__dirname, '../../..');
const saved = join(base, 'Unreal/Saved');
const depot = join(base, 'Field/Depot');
const out = resolve(process.argv[2] || join(base, 'scratch/Reviews/Support51'));
const plates = join(out, 'Titles');
mkdirSync(plates, { recursive: true });
const mark = readFileSync(join(depot, 'wordmark.svg'), 'utf8');
const ffmpeg = process.env.FFMPEG || 'ffmpeg';
const fps = 30;
const samples = 48000 / fps;
const seconds = frames => (frames / fps).toFixed(6);
const ff = args => {
    const child = spawnSync(ffmpeg, ['-hide_banner', '-loglevel', 'error', '-nostdin', '-y', ...args], { stdio: 'inherit', windowsHide: true });
    if (child.error) throw child.error;
    assert.equal(child.status, 0, 'FFmpeg failed');
};
const typography = `
*{box-sizing:border-box}
html,body{margin:0}
body{color:#fff4df;font:600 31px/1.15 Consolas,monospace;letter-spacing:4px}
section{position:absolute;left:0;bottom:0;width:1050px;height:486px;display:flex;flex-direction:column;
justify-content:flex-end;align-items:flex-start;padding:0 0 172px 106px;
background:radial-gradient(ellipse 75% 78% at 19% 66%,#060e11c9,#060e1169 48%,transparent 96%);
text-shadow:1px 2px 10px #0009}
section strong{display:block;font:700 84px/1.08 'Segoe UI',Arial,sans-serif;letter-spacing:-2px}
section header,section label,.pledge{display:flex;align-items:center}
header,.pledge{color:#ffc267;gap:19px}
header{margin-bottom:10px}
header:before,section label:before,.pledge:before,.pledge:after{content:'';background:#efab45;width:65px;height:4px}
label{font:650 54px/1.1 'Bahnschrift','Segoe UI',Arial,sans-serif;letter-spacing:3.5px;gap:22px}
section label:before{width:58px;height:6px}
article{width:1920px;height:1080px;background:linear-gradient(180deg,#081012bc,#0e1719e6 49%,#081012ed);
color:#f4efdd;display:flex;flex-direction:column;align-items:center;justify-content:center}
article svg{width:1090px;filter:drop-shadow(0px 5px 14px #0008)}
article .pledge{font-size:36px;letter-spacing:8px;margin:0 0 76px;gap:34px}
article .play{font-size:34px;letter-spacing:5px;margin:75px 0 0}
`;
async function titles() {
    const browser = await chromium.launch(process.env.CHROMIUM ? { executablePath: process.env.CHROMIUM } : { channel: 'msedge' });
    try {
        const page = await browser.newPage({ viewport: { width: 1920, height: 1080 } });
        const render = async (id, html) => {
            await page.setContent('<!doctype html><style>' + typography + '</style>' + html);
            await page.evaluate(() => document.fonts.ready);
            await page.screenshot({ path: join(plates, id + '.png'), omitBackground: true });
        };
        const line = (id, when, order) => render(id,
            '<section><header>' + when + '</header><strong>' + order + '</strong></section>');
        await line('open', 'TWIN HOUSES &nbsp; / &nbsp; 3 v 3', 'Take the house.');
        await line('end', 'AT THE FINAL BELL', 'Hold the ruins.');
        for (const [id, name] of [['mortars', 'MORTARS'], ['plant', 'SATCHEL CHARGE'], ['dive', 'STUKA'],
            ['bombs', 'BOMBING RUN'], ['guns', 'ARTILLERY']]) {
            await render(id, '<section><label>' + name + '</label></section>');
        }
        await render('mark', '<article><div class="pledge">TWIN HOUSES</div>' + mark +
            '<div class="play">PLAY FREE ON WINDOWS</div></article>');
    } finally {
        await browser.close();
    }
}
// Sequence, take, first frame, out, trim gain (dB). Direct picture cuts
// keep the moment of impact sharp. Overlap only the 80 ms of ambient tail.
const shots = [
    ['street', 35, 12, 154, 4],
    ['rush', 35, 285, 424, 4],
    ['inside', 35, 548, 628, 5],
    ['mortars', 39, 218, 318, 11],
    ['plant', 16, 592, 685, 10],
    ['fire', 16, 796, 883, 7],
    ['breach', 16, 952, 996, 6],
    ['dive', 37, 95, 214, 7],
    ['impact', 41, 214, 282, 7],
    ['bombs', 38, 108, 286, 8],
    ['chart', 40, 4, 75, 7],
    ['guns', 40, 231, 389, 10],
    ['hold', 36, 6, 377, 10]
];
function edit() {
    const inputs = [], links = [], at = {}, videos = [];
    let frames = 0, sources = 0, sound;
    const input = (...args) => { inputs.push(...args); return sources++; };
    for (const [id, take, start, outFrame, gain] of shots) {
        const count = outFrame - start;
        at[id] = frames;
        frames += count;
        const dir = join(saved, 'StreetReel/Take' + take);
        for (let n = start; n < outFrame; ++n) assert(existsSync(join(dir, 'shot' + String(n).padStart(4, '0') + '.png')), id + ' missing frame ' + n);
        const src = input('-framerate', fps, '-threads', 2, '-start_number', start, '-t', seconds(count),
            '-i', join(dir, 'shot%04d.png'));
        const wav = join(saved, 'BouncedWavFiles/Street-' + take + '.wav');
        assert(statSync(wav).size >= (outFrame - 1) * samples * 4, id + ' missing audio');
        const snd = input('-i', wav);
        const tag = '[v_' + id + ']';
        links.push('[' + src + ':v]trim=end_frame=' + count + ',setpts=PTS-STARTPTS,setsar=1,format=yuv420p' + tag);
        videos.push(tag);
        const last = id === shots.at(-1)[0];
        const len = count * samples + (last ? 0 : 3840);
        const soundTag = '[s_' + id + ']';
        links.push('[' + snd + ':a]aresample=48000,atrim=start_sample=' + start * samples +
            ':end_sample=' + (start * samples + len) + ',asetpts=PTS-STARTPTS,apad=whole_len=' + len +
            ',volume=' + gain + 'dB' + (last ? ',afade=t=out:st=5.25:d=6.8' : '') + soundTag);
        if (!sound) sound = soundTag;
        else {
            const next = '[x_' + id + ']';
            links.push(sound + soundTag + 'acrossfade=ns=3840:c1=tri:c2=tri' + next);
            sound = next;
        }
    }
    links.push(videos.join('') + 'concat=n=' + shots.length + ':v=1:a=0,fps=30,fade=t=in:n=9[base]');
    let picture = '[base]';
    function caption(id, start, length, ramp = 6, finish = 7) {
        const index = input('-framerate', fps, '-threads', 1, '-i', join(plates, id + '.png'));
        links.push('[' + index + ':v]format=rgba,loop=loop=' + (length - 1) + ':size=1:start=0,' +
            'setpts=N/(30*TB),fade=t=in:n=' + ramp + ':alpha=1,fade=t=out:s=' + (length - finish) +
            ':n=' + finish + ':alpha=1,setpts=PTS+' + start + '/(30*TB)[p' + id + ']');
        links.push(picture + '[p' + id + ']overlay=eof_action=pass:repeatlast=0:format=yuv420[over' + id + ']');
        picture = '[over' + id + ']';
    }
    caption('open', 6, 82);
    caption('mortars', at.mortars + 2, 68);
    caption('plant', at.plant + 3, 72);
    caption('dive', at.dive + 2, 63);
    caption('bombs', at.bombs + 2, 71);
    caption('guns', at.guns + 3, 80);
    caption('end', at.hold + 87, 115, 11, 12);
    caption('mark', at.hold + 242, frames - at.hold - 242, 19, 1);
    links.push(picture + 'fade=t=out:s=' + (frames - 17) + ':n=17,format=yuv420p[v]');
    const toll = input('-i', join(__dirname, 'Toll.wav'));
    links.push('[' + toll + ':a]aresample=48000,volume=4dB,adelay=' + (frames - 208) * samples + 'S:all=1[bell]');
    links.push(sound + '[bell]amix=inputs=2:duration=first:normalize=0,highpass=f=28,' +
        'alimiter=limit=.815:level=false:latency=1:attack=5:release=100,' +
        'afade=t=in:d=0.12,afade=t=out:st=' + seconds(frames - 62) + ':d=2.03,atrim=end_sample=' + frames * samples + '[a]');
    const script = join(plates, 'edit.ffscript');
    writeFileSync(script, links.join(';\n'));
    const proxy = process.argv.includes('--preview');
    const file = join(out, proxy ? 'Preview.mp4' : 'Twin-Houses.mp4');
    ff([...inputs, '-filter_complex_threads', 3, '-/filter_complex', script, '-map', '[v]', '-map', '[a]',
        '-c:v', 'libx264', '-profile:v', 'high', '-level:v', '4.0', '-g', 60, '-threads', 6,
        '-pix_fmt', 'yuv420p', '-preset', proxy ? 'veryfast' : 'medium', '-crf', proxy ? 21 : 17,
        '-maxrate', '10300k', '-bufsize', '17500k', '-c:a', 'aac', '-ar', 48000, '-ac', 2, '-b:a', '192k',
        '-metadata', 'title=Ruins of Stalingrad | Twin Houses', '-movflags', '+faststart', file]);
    console.log(file, frames, 'frames at 30 fps,', seconds(frames), 's');
}

titles().then(() => {
    if (!process.argv.includes('--titles')) edit();
}).catch(error => { console.error(error); process.exitCode = 1; });
