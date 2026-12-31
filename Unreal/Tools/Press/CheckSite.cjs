// Exercise the published site, or give a local copy of Twin-Houses.mp4 for
// an isolated run against the match gateway. The nginx byte ranges are also
// checked against the public URL when the final build is available.
const assert = require('node:assert/strict');
const { mkdirSync, readFileSync } = require('node:fs');
const { join, resolve } = require('node:path');
const { chromium } = require('playwright-core');
async function check() {
    const arg = process.argv[2];
    const report = resolve(__dirname, '../../../scratch/Press/SiteQA');
    mkdirSync(report, { recursive: true });
    const remote = arg && arg.startsWith('https://');
    const isolated = remote ? null : await (await import('../../../Field/Loopback.mjs')).loopback();
    let browser;
    try {
        const film = !remote && arg ? readFileSync(resolve(arg)) : null;
        const base = remote ? arg : isolated.target.replace(/^ws/, 'http').replace(/play$/, '');
        if (remote) {
            const range = await fetch(new URL('twin-houses.mp4', base), { headers: { Range: 'bytes=0-63' } });
            assert.equal(range.status, 206);
            assert.equal(range.headers.get('content-type'), 'video/mp4');
            assert.equal((await range.arrayBuffer()).byteLength, 64);
        }
        browser = await chromium.launch(process.env.CHROMIUM ? { executablePath: process.env.CHROMIUM } : { channel: 'msedge' });
        for (const [width, height] of [[1440, 900], [390, 844], [320, 640], [768, 1024], [896, 414]]) {
            const page = await browser.newPage({ viewport: { width, height }, hasTouch: width < 900 });
            page.setDefaultTimeout(remote ? 35000 : 16000);
            let streams = 0;
            const issues = [];
            page.on('pageerror', e => issues.push(e.message));
            page.on('response', r => { if (!r.ok() && r.status() >= 400) issues.push([r.url(), r.status()]); });
            page.on('request', req => { if (req.url().endsWith('.mp4')) streams++; });
            if (film) await page.route('**/twin-houses.mp4', route => {
                const match = /^bytes=(\d+)-(\d*)$/.exec(route.request().headers().range);
                if (!match) return route.fulfill({ body: film, contentType: 'video/mp4' });
                const from = Number(match[1]);
                const last = Math.min(match[2] ? Number(match[2]) : film.length - 1, from + 2097151, film.length - 1);
                const headers = { 'Accept-Ranges': 'bytes',
                    'Content-Range': 'bytes ' + from + '-' + last + '/' + film.length };
                return route.fulfill({ status: 206, body: film.subarray(from, last + 1), headers, contentType: 'video/mp4' });
            });
            await page.goto(base);
            await page.locator('.compare').scrollIntoViewIfNeeded();
            await page.evaluate(() => Promise.all([...document.images].map(img => img.decode())));
            await page.evaluate(() => window.scrollTo(0, 0));
            const snap = name => page.screenshot({ path: join(report, name + width + '.png'), fullPage: name === 'page' });
            await snap('page');
            assert.equal(await page.evaluate(() => document.documentElement.scrollWidth), width);
            assert.doesNotMatch(await page.locator('body').innerText(), /dispatch|papers|machine works|grain elevator|volga landing|station square/i);
            assert.equal(streams, 0, 'No film until requested');
            if (arg && (width === 1440 || width === 390 || height === 414)) {
                await page.locator('#watch').click();
                await page.waitForFunction(() => document.querySelector('video').currentTime > .25);
                await page.evaluate(() => document.querySelector('video').textTracks[0].mode = 'showing');
                await page.waitForFunction(() => document.querySelector('video').textTracks[0].cues?.length);
                const runtime = await page.locator('video').evaluate(v => {
                    v.currentTime = v.duration - 6;
                    return [v.videoWidth, v.videoHeight, v.duration];
                });
                assert.deepEqual(runtime.slice(0, 2), [1920, 1080]);
                const duration = Math.round(runtime[2]);
                assert.equal(await page.locator('#watch span').textContent(), Math.floor(duration / 60) + ':' + String(duration % 60).padStart(2, '0'));
                await page.waitForFunction(() => {
                    const v = document.querySelector('video');
                    return !v.seeking && v.currentTime > v.duration - 5.8 && !v.paused;
                });
                await snap('watch');
                await page.keyboard.press('Escape');
                await page.waitForFunction(() => document.querySelector('video').paused && !document.querySelector('dialog').open);
                await page.locator('#watch').click();
                await page.waitForFunction(() => document.querySelector('video').currentTime > .1);
                await page.locator('dialog button').click();
                await page.waitForFunction(() => document.querySelector('video').paused && !document.querySelector('dialog').open);
            }
            await page.locator('a[href="#rules"]').click();
            const range = page.getByRole('slider');
            await range.press('Home');
            assert.equal(await range.getAttribute('aria-valuetext'), '0% before, 100% after');
            await range.press('End');
            assert.equal(await range.getAttribute('aria-valuetext'), '100% before, 0% after');
            const size = await range.boundingBox();
            const left = { position: { x: size.width * .32, y: size.height * .3 } };
            if (width < 900) await range.tap(left);
            else await range.click(left);
            assert(Math.abs(Number(await range.inputValue()) - 32) < 5);
            await page.locator('a[href="#support"]').click();
            assert(await page.locator('#support').evaluate(el => el.open));
            await page.locator('#support summary').click();
            await page.locator('a[href="#support"]').click();
            assert(await page.locator('#support').evaluate(el => el.open));
            assert.deepEqual(issues, []);
            await page.close();
            console.log('PASS', width + 'x' + height, streams ? 'film, captions, seek, replay,' : '', 'comparison, controls and layout');
        }
    } finally {
        if (browser) await browser.close();
        if (isolated) isolated.gateway.kill();
    }
}
check().catch(error => { console.error(error); process.exitCode = 1; });
