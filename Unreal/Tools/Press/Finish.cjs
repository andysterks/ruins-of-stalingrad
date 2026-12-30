// Composite the original vector wordmark and the type overlays on top of
// editor captures. No generated renders, sound libraries or room recordings.
const { readFileSync, existsSync, writeFileSync } = require('node:fs');
const { join, resolve } = require('node:path');
const { spawnSync } = require('node:child_process');
const { chromium } = require('playwright-core');
const assert = require('node:assert/strict');
const shots = require('./Dispatch.json');
const root = resolve(process.argv[2]);
const path = file => join(root, file);
const ffmpeg = process.env.FFMPEG || 'ffmpeg';
const mark = readFileSync(resolve(__dirname, '../../../Field/Depot/wordmark.svg'), 'utf8');
const run = args => {
    const r = spawnSync(ffmpeg, ['-hide_banner', '-loglevel', 'warning', '-y', ...args], { stdio: 'inherit' });
    if (r.error) throw r.error;
    assert.equal(r.status, 0, 'Encode failed');
};
const html = body => `<!doctype html><html lang="en"><meta charset="utf-8"><style>
*{box-sizing:border-box}
body{margin:0;color:#fff3dc;font:600 38px/1.2 "Consolas",monospace;letter-spacing:3px}
main{height:1080px;width:1920px;display:flex;flex-direction:column;align-items:flex-start;justify-content:flex-end;padding:0 124px 98px;
background:radial-gradient(ellipse 68% 49% at left bottom,#0a1216f2 0%,#0a12169c 45%,transparent 93%)}
b{font:700 78px/.99 "Segoe UI",Arial,sans-serif;letter-spacing:-2px;text-shadow:1px 2px 13px #0008}
span{margin-top:16px;color:#fcc56d;text-shadow:1px 2px 10px #0009;font-size:36px}
aside{padding:76px 113px;width:100%;height:100vh;background:radial-gradient(ellipse 67% 41% at left top,#0a1216f2 0%,#0a121692 51%,transparent 96%);}
aside b{font-size:65px;letter-spacing:-1px}
aside span{font-size:34px;display:block;margin:0 0 11px}
article{height:1080px;width:1920px;padding:0 0 0 125px;display:flex;flex-direction:column;align-items:flex-start;justify-content:center;
background:linear-gradient(270deg,#071315ba,transparent 14%),linear-gradient(90deg,#091214f9 1%,#0b1416e6 24%,#0b1416c7 42%,#0b141644 67%,transparent 79%)}
article svg{width:906px;height:auto;display:block;margin-top:12px}
article div{margin:48px 0 0 2px;font-size:37px;letter-spacing:2px;color:#d5ddd5}
i{color:#efaf55;font-style:normal}
article span{letter-spacing:.4px;font-weight:400;font-size:37px;margin:70px 0 0 2px;border-top:2px solid #e8dbb94a;padding-top:26px}
</style><body>${body}</body></html>`;
async function cards() {
    const exe = process.env.CHROMIUM;
    const app = await chromium.launch(exe ? { executablePath: exe } : { channel: 'msedge', headless: true });
    try {
        const page = await app.newPage({ viewport: { width: 1920, height: 1080 } });
        const render = async (title, body) => {
            await page.setContent(html(body));
            await page.screenshot({ path: path(title + '.png'), omitBackground: true });
        };
        await render('Harbour', '<main><b>Stalingrad</b><span>OCTOBER 1942</span></main>');
        await render('Objective', '<aside><span>DISPATCH &nbsp; / &nbsp; 3v3</span><b>Bring the satchel home.</b></aside>');
        await render('Rule', '<main><b>First to three deliveries wins.</b></main>');
        await render('Title', `<article>${mark}<div>3v3 &nbsp;<i>/</i>&nbsp; FIVE MAPS &nbsp;<i>/</i>&nbsp; FRIENDS OR BOTS</div><span>tanks.sterkowitz.com/ruins</span></article>`);
    } finally {
        await app.close();
    }
}
function edit() {
    const log = readFileSync(path('report.txt'), 'utf8');
    assert(log.includes('failures=0'), 'Review the capture report');
    const cuts = [...log.matchAll(/cut (\d+) at (\d+) frames (\d+) audio (\d+) district (\d+) seat (\d+) tick (\d+)/g)]
        .map(m => m.slice(1).map(Number));
    assert.equal(cuts.length, shots.length);
    const sound = [], tracks = [];
    const rate = 30, samples = 48000 / rate;
    const sec = frames => (frames / rate).toFixed(6);
    const offsets = {};
    let length = 0;
    for (const [i, at, frames, audio, map, slot, tick] of cuts) {
        const [where, player, , start, duration] = shots[i].shot;
        assert.deepEqual([at, frames, map, slot, tick], [length, duration, where, player, start], 'Recipe differs from recording');
        offsets[shots[i].name] = at;
        length += frames;
        // Each shot has two seconds of pre-roll in the audio capture only.
        // Short fades avoid clicks without shifting the timing of the next shot.
        const fade = i === cuts.length - 1 ? .61 : .048;
        sound.push(`[1:a]aresample=48000,atrim=start_sample=${audio*samples}:end_sample=${(audio+frames)*samples},` +
            `asetpts=PTS-STARTPTS,afade=t=in:d=0.022,afade=t=out:st=${(frames/rate-fade).toFixed(5)}:d=${fade}[a${i}]`);
        tracks.push('[a' + i + ']');
    }
    sound.push(tracks.join('') + 'concat=n=' + cuts.length + ':v=0:a=1,highpass=f=35,' +
        'acompressor=threshold=0.18:ratio=2.6:attack=6:release=125:makeup=1.28,' +
        'loudnorm=I=-16:LRA=10:TP=-1.6,aresample=48000[aud]');
    const filters = ['[0:v]setpts=PTS-STARTPTS,format=yuv420p[source]'];
    let current = 'source';
    const layers = [];
    function card(file, start, stop, fadeIn, fadeOut) {
        const n = layers.length + 2;
        layers.push(file);
        const layer = 'art' + n;
        filters.push(`[${n}:v]format=rgba,trim=end_frame=${stop-start},fade=in:s=0:n=${fadeIn}:alpha=1`+
            `,fade=out:s=${stop-start-fadeOut}:n=${fadeOut}:alpha=1,setpts=PTS-STARTPTS+${start}/30/TB[${layer}]`);
        filters.push(`[${current}][${layer}]overlay=0:0:repeatlast=0:eof_action=pass[view${n}]`);
        current = 'view' + n;
    }
    card('Harbour', 0, offsets.Sprint, 12, 8);
    card('Objective', offsets.Satchel, offsets.Courier, 6, 8);
    card('Rule', offsets.TwinHouses, offsets.Rifle, 6, 7);
    card('Title', offsets.Title, length, 9, 8);
    filters.push(`[${current}]fade=in:0:9,fade=out:${length-12}:12,format=yuv420p[vid]`);
    const script = path('mix.txt');
    writeFileSync(script, [...filters, ...sound].join(';\n'));
    const frames = path('Frames/Frame-%04d.png');
    assert(existsSync(path('Frames/Frame-0000.png')));
    assert(existsSync(path('Frames/Frame-' + String(length-1).padStart(4, '0') + '.png')));
    run(['-framerate', '30', '-i', frames, '-i', path('Dispatch.wav'),
        ...layers.flatMap(card => ['-loop', '1', '-framerate', '30', '-i', path(card + '.png')]),
        '-filter_complex_threads', '4', '-/filter_complex', script, '-map', '[vid]', '-map', '[aud]', '-t', sec(length),
        '-metadata', 'title=Ruins of Stalingrad | Dispatch', '-metadata', 'comment=In-engine footage from local bot matches',
        '-c:v', 'libx264', '-threads', '5', '-preset', 'medium', '-crf', '18', '-g', '60', '-maxrate', '8M', '-bufsize', '12M',
        '-pix_fmt', 'yuv420p', '-c:a', 'aac', '-b:a', '192k', '-movflags', '+faststart', path('Dispatch.mp4')]);
    console.log('Frames', length, 'seconds', sec(length));
}
cards().then(() => { if (!process.argv.includes('--titles-only')) edit(); }).catch(e => { console.error(e); process.exitCode = 1; });
