// Exercise actual private invites without printing them. No room state, voice
// samples or tokens are persisted. The default gateway is local and ephemeral.
import { WebSocket } from 'ws';
import assert from 'node:assert/strict';
import { once } from 'node:events';
import { readFile } from 'node:fs/promises';
import { setTimeout as delay } from 'node:timers/promises';
import { loopback } from './Loopback.mjs';

const version = 7;
const extended = process.argv[2] === '--endurance';
const capacity = extended || process.argv[2] === '--capacity';
const { target, gateway } = process.argv[2] && !capacity ? { target: process.argv[2] } : await loopback();
const clients = [];
const wait = async (check, label, limit = 6000) => {
    const end = performance.now() + limit;
    while (!check()) {
        if (performance.now() > end) throw new Error('Timed out during ' + label);
        await delay(15);
    }
};
// Skip general soldier, charge, smoke and event data. Check the same wire
// format as the game, including frames with active climbers and prone players.
function details(packet) {
    assert.equal(packet[1], version);
    assert.equal(packet[3], 1);
    assert.equal(packet[12], 0);
    let i = 25, prone = 0;
    for (let seat = 0; seat < 6; ++seat) {
        if (packet.readInt16LE(i + 30) < 1213) ++prone;
        i += 76 + (packet.readUInt16LE(i + 74) & 512 ? 16 : 0);
    }
    i += 88;
    for (let n = 0; n < 12; ++n) i += packet.readUInt16LE(i) ? 16 : 2;
    for (let n = 0; n < 8; ++n) i += packet.readUInt16LE(i) ? 8 : 2;
    i += 1 + 22 * packet[i];
    const goal = packet[i + 4], calls = [], airWait = [], barrages = [], gunWait = [];
    i += 9;
    for (let t = 0; t < 2; ++t, i += 7) {
        calls.push(packet[i + 1]); airWait.push(packet.readUInt16LE(i + 2));
        barrages.push(packet[i + 4]); gunWait.push(packet.readUInt16LE(i + 5));
    }
    assert(goal < 2 && calls.every(v => v <= 5) && barrages.every(v => v <= 3));
    assert([...airWait, ...gunWait].every(v => v <= 3000));
    const charges = packet[i];
    assert(charges < 16);
    i += 2;
    for (let seat = 0; seat < 6; ++seat) i += packet[i] ? 13 : 1;
    i += 6 * prone;
    const orders = packet[i++];
    const satchels = [1, 2, 4, 8].filter(bit => charges & bit).length;
    assert.equal(orders, calls[0] + calls[1] + barrages[0] + barrages[1] + satchels);
    const lost = [packet.subarray(i + 1, i + 16), packet.subarray(i + 17, i + 32)].map(b => b.some(Boolean));
    i += 32;
    const tram = packet.readUInt32LE(i);
    assert(tram < 0x1000000);
    i += 4;
    const craters = packet[i++];
    i += 17 * craters;
    const active = packet[i++], salvos = [];
    assert(active <= 8 && craters <= 76 && active <= orders);
    const bits = b => b.toString(2).split('1').length - 1;
    for (let n = 0; n < active; ++n) {
        const serial = packet[i++], source = packet[i++], elapsed = packet.readUInt16LE(i) - 300;
        i += 2;
        const kind = packet[i++], side = packet[i++];
        assert(source < 6 && kind <= 4 && side < 2 && serial <= orders);
        const count = [1, 1, 4, 6, 4][kind];
        i += 24 + 6 * (count - 1) + 1 + 15;
        const parts = [...packet.subarray(i, i + 15)].reduce((sum, octet) => sum + bits(octet), 0);
        i += 15 + 2 + 2 * parts + 4;
        i += 4 + 2 * bits(packet.readUInt32LE(i));
        i += 1 + 17 * packet[i];
        salvos.push({ serial, source, elapsed, kind });
    }
    assert.equal(i, packet.length);
    return { goal, calls, airWait, barrages, gunWait, orders, lost, tram, craters, salvos,
        source: salvos[0]?.source ?? -1, kind: salvos[0]?.kind ?? -1 };
}
async function client() {
    const socket = new WebSocket(target, { perMessageDeflate: false, handshakeTimeout: 5000 });
    const c = { socket, seat: -1, host: -1, mask: 0, serial: 0, rejection: [], frames: 0, bytes: 0, recent: new Map(),
        send: (...bytes) => socket.send(Buffer.from(bytes)),
        air(type, x, y) {
            const action = Buffer.alloc(24);
            action[0] = 8;
            action.writeUInt32LE(++c.serial, 1);
            action.writeUInt32LE(c.tick, 5);
            action[19] = type;
            action.writeInt16LE(x * 100, 20);
            action.writeInt16LE(y * 100, 22);
            socket.send(action);
        }
    };
    clients.push(c);
    c.heartbeat = setInterval(() => {
        if (socket.readyState === WebSocket.OPEN) c.send(10, 0, 0, 0, 0);
    }, 1000);
    socket.on('message', bytes => {
        if (bytes[0] === 129) { c.rejection.push(bytes[1]); return; }
        if (bytes[0] === 128) {
            assert.equal(bytes[1], version);
            c.seat = bytes[2]; c.host = bytes[3]; c.mask = bytes[5]; c.code = bytes.subarray(7, 13);
        } else if (bytes[0] === 130) {
            const now = performance.now();
            if (c.last) (c.gaps ??= []).push(now - c.last);
            c.last = now;
            c.phase = bytes[2]; c.tick = bytes.readUInt32LE(4);
            c.latest = details(bytes);
            c.recent.set(c.tick, bytes);
            if (c.recent.size > 75) c.recent.delete(c.recent.keys().next().value);
            c.bytes += bytes.length; ++c.frames;
        } else if (bytes[0] === 131) c.voice = bytes[1];
    });
    socket.on('error', () => {});
    await once(socket, 'open');
    return c;
}
function compare(squad) {
    const tick = Math.min(...squad.map(c => c.tick));
    const frame = squad[0].recent.get(tick);
    assert(frame && squad.every(c => c.recent.get(tick)?.equals(frame)), 'divergent client frames');
}
// Saturate an isolated gateway. Never run a load test against live rooms.
async function testCapacity() {
    assert(gateway && target.startsWith('ws://127.0.0.1:'));
    const groups = [];
    for (let n = 0; n < 3; ++n) {
        const squad = await Promise.all(Array.from({ length: 6 }, client));
        groups.push(squad);
        const host = squad[0];
        host.send(1, version, 1, 0);
        await wait(() => host.code, 'local lobby');
        for (let seat = 1; seat < 6; ++seat) squad[seat].send(2, version, seat, ...host.code);
        await wait(() => squad.every((c, i) => c.mask === 63 && c.seat === i), 'all seats');
    }
    const overflow = await client();
    overflow.send(1, version, 1, 0);
    await wait(() => overflow.rejection.includes(6), 'Twin Houses room limit');
    const connected = groups.flat();
    for (const [host] of groups) host.send(5);
    await wait(() => connected.every(c => c.phase === 2), 'start 18', 11500);
    const start = performance.now();
    const tick = connected[0].tick;
    let orders = 0;
    // Spend both squads' stocks on real clocks. Each wave includes both
    // sides. Later waves create fresh holes after the opening salvos.
    const volley = async wave => {
        const first = orders;
        for (const [seat, type, x, y] of wave) {
            const clock = type >= 4 ? 'gunWait' : 'airWait';
            await wait(() => connected.every(c => c.latest[clock][seat] === 0), 'rearm', 75000);
            for (const squad of groups) squad[seat].air(type, x, y);
            ++orders;
            await wait(() => connected.every(c => c.latest.orders === orders &&
                c.latest.salvos.length === orders - first), 'overlapping order ' + orders);
        }
        groups.forEach(compare);
        await wait(() => connected.every(c => !c.latest.salvos.length), 'simultaneous impacts', 24500);
        groups.forEach(compare);
    };
    await volley([[0, 2, 2, -14], [1, 3, -2, 3], [0, 4, 0, -3], [1, 5, -6, 0]]);
    assert(connected.every(c => c.latest.barrages.join(',') === '1,1' && c.latest.calls.join(',') === '1,1' &&
        c.latest.craters >= 4 && c.latest.lost[0]));
    if (extended) {
        for (const wave of [
            [[0, 3, 9, -1], [1, 3, 1, 0], [0, 5, 13, 1], [1, 4, -15, 0]],
            [[0, 3, -5, 1], [1, 3, 0, -3], [0, 4, 12, 0], [1, 4, -9, -1]],
            [[0, 3, -12, -4], [1, 3, 18, -2]],
            [[0, 3, 1, 6], [1, 3, -8, 7]]
        ]) await volley(wave);
        assert(connected.every(c => c.latest.calls.join(',') === '5,5' && c.latest.barrages.join(',') === '3,3' &&
            c.latest.orders === 16 && [...c.latest.airWait, ...c.latest.gunWait].every(v => !v)));
        for (const [host, lead] of groups) { host.air(2, 0, -14); lead.air(5, 2, 3); }
        await delay(400);
        assert(connected.every(c => c.latest.orders === 16 && c.latest.source === -1));
        console.log('All support spent, craters per room', groups.map(([host]) => host.latest.craters));
    }
    const hz = (Math.min(...connected.map(c => c.tick)) - tick) * 1000 / (performance.now() - start);
    const gaps = connected.flatMap(c => c.gaps).sort((a, b) => a - b);
    console.log('18 clients in 3 simultaneous rooms. Slowest Hz', hz.toFixed(1),
        'packet gap ms p95/p99/max', ...[.95, .99, 1].map(p => Math.round(gaps[Math.floor((gaps.length - 1) * p)])));
    if (process.platform === 'linux') {
        const pid = gateway.pid;
        const worker = (await readFile('/proc/' + pid + '/task/' + pid + '/children', 'utf8')).trim();
        assert(/^\d+$/.test(worker));
        let peak = 0;
        for (const proc of [pid, worker]) {
            const stats = await readFile('/proc/' + proc + '/status', 'utf8');
            peak += Number(stats.match(/^VmHWM:\s+(\d+)/m)[1]) / 1024;
        }
        console.log('Upper bound of combined peak RSS MiB', peak.toFixed(1));
        assert(peak < 552, 'reserve memory under production ceiling');
    }
    assert(hz > 48, 'rooms maintain simulation cadence');
}

async function prove() {
    const health = await (await fetch(target.replace(/^ws/, 'http').replace('/play', '/healthz'))).json();
    assert.deepEqual(health, { ready: true, protocol: version, districts: 1, houses: version });
    const depot = target.replace(/^ws/, 'http').replace(/play$/, '');
    const page = await (await fetch(depot)).text();
    assert.match(page, /Twin Houses/);
    assert.match(page, /href="twin-houses\.mp4"/);
    assert.match(page, /satchel/i);
    assert.doesNotMatch(page, /dispatch|districts\.pdf|carry (the )?papers/i);
    for (const name of ['dispatch.vtt', 'districts.pdf', 'works.jpg', 'landing.jpg', 'grain.jpg', 'square.jpg']) {
        assert.equal((await fetch(depot + name, { method: 'HEAD' })).status, 404, name);
    }
    for (const [name, mime] of [['controls.pdf', 'application/pdf'], ['film.js', 'text/javascript'],
        ['house-before.jpg', 'image/jpeg'], ['house-after.jpg', 'image/jpeg'],
        ['twin-houses.jpg', 'image/jpeg'], ['twin-houses.vtt', 'text/vtt']]) {
        const asset = await fetch(depot + name, { method: 'HEAD' });
        assert.equal(asset.status, 200, name);
        assert.equal(asset.headers.get('content-type').split(';')[0], mime, name);
        assert(Number(asset.headers.get('content-length')) > 0);
    }
    const group = await Promise.all(Array.from({ length: 8 }, client));
    const [host, lead, rifle, , , , control, spare] = group;
    const squad = group.slice(0, 6);
    host.send(1, version, 1, 0);
    control.send(1, version, 1, 1);
    await wait(() => host.code && control.code, 'create houses');
    spare.send(1, 4, 1, 0); // Even the old paper game on this same street is hidden.
    spare.send(1, version, 2, 0);
    spare.send(2, 4, 255, ...host.code);
    spare.send(2, 5, 255, ...host.code);
    spare.send(2, 6, 255, ...host.code);
    host.send(4, 2);
    await wait(() => spare.rejection.filter(n => n === 1).length === 4 && spare.rejection.includes(8) && host.rejection.includes(8), 'legacy and map guards');
    for (let i = 1; i < 6; ++i) squad[i].send(2, version, i, ...host.code);
    await wait(() => squad.every((c, i) => c.mask === 63 && c.seat === i), 'six seats');
    // Keep the second street neutral while the first room comes under fire.
    const idle = await Promise.all(Array.from({ length: 5 }, client));
    for (const [k, c] of idle.entries()) c.send(2, version, [0,2,3,4,5][k], ...control.code);
    await wait(() => control.mask === 63, 'second street seated');
    host.send(5); control.send(5);
    await wait(() => squad.every(c => c.phase === 2) && control.phase === 2, 'live', 11000);
    compare(squad);
    const audio = Buffer.alloc(163);
    rifle.send(9, ...audio);
    rifle.air(3, 4, 1);
    host.air(2, 99, 80);
    await wait(() => host.voice === 2 && squad[4].voice === 2 && host.tick > 218, 'team radio');
    assert(lead.voice === undefined && !host.latest.orders);
    assert(squad.every(c => [...c.latest.airWait, ...c.latest.gunWait].every(v => v === 0)));
    host.air(2, 0, -14);
    host.air(0, 0, 0);
    await wait(() => squad.every(c => c.latest.source === 0 && c.latest.kind === 0), 'Stuka');
    assert(host.tick < 700 && host.latest.airWait[0] > 2700 && host.latest.gunWait[0] === 0);
    // Keep the full pattern (8.25 m drift plus up to 5.775 m of
    // spacing) clear of the tram. Only the control room targets it.
    lead.air(3, -17, 0);
    await wait(() => squad.every(c => c.latest.salvos.length === 2 &&
        c.latest.salvos[1].source === 1 && c.latest.salvos[1].kind === 2), 'counterstrike in flight');
    compare(squad);
    host.socket.terminate();
    await wait(() => squad.slice(1).every(c => c.host === 1 && c.mask === 62), 'host migration');
    spare.send(2, version, 0, ...host.code);
    squad[0] = spare;
    await wait(() => spare.latest?.salvos.length === 2 && spare.mask === 63, 'joining two flights');
    assert(!control.latest.orders && !control.latest.lost.some(Boolean));
    control.air(2, 6, 3.05);
    spare.air(2, 1, 14);
    await delay(320);
    assert.equal(lead.latest.orders, 2);
    await wait(() => squad.every(c => c.latest.source === -1 && c.latest.lost[0] && c.latest.craters > 0),
        'both flights changed the street', 16500);
    assert(squad.every(c => c.latest.tram === 0));
    compare(squad);
    assert.deepEqual(lead.latest.calls, [1, 1]);
    await wait(() => control.latest.source === -1 && (control.latest.tram & 256), 'independent tram destroyed', 5500);
    assert.equal(control.latest.orders, 1);
    assert(!control.latest.craters && !control.latest.lost.some(Boolean));
    assert(lead.frames > 200);
    control.socket.terminate();
    for (const c of idle) c.socket.terminate();
    const remaining = spare.latest.airWait[0];
    assert(remaining > 0 && !spare.latest.barrages[0]);
    spare.air(4, 0, 2);
    await wait(() => squad.every(c => c.latest.source === 0 && c.latest.kind === 3), 'mortars while rearming');
    compare(squad);
    assert.deepEqual(lead.latest.barrages, [1, 0]);
    assert(lead.latest.airWait[0] <= remaining && lead.latest.gunWait[0] > 2700);
    await wait(() => squad.every(c => c.latest.salvos[0]?.elapsed >= 0), 'first mortar hit');
    compare(squad);
    assert.deepEqual(lead.latest.calls, [1, 1]);
    spare.air(4, 0, -14);
    rifle.air(4, 0, 14);
    await delay(330);
    assert.equal(lead.latest.orders, 3);
    assert.deepEqual(lead.latest.barrages, [1, 0]);
    spare.air(5, -4, 0);
    await delay(250);
    assert.equal(lead.latest.orders, 3);
    lead.air(5, -4, 0);
    await wait(() => squad.every(c => c.latest.salvos.length === 2 && c.latest.salvos[1].kind === 4), 'artillery during a mortar barrage');
    compare(squad);
    await wait(() => squad.every(c => c.latest.source === -1 && c.latest.orders === 4), 'heavy shells settled', 21000);
    compare(squad);
    assert.deepEqual(lead.latest.barrages, [1, 1]);
    assert.deepEqual(lead.latest.calls, [1, 1]);
    console.log('PASS Twin Houses, six seats, team radio, host migration during two flights, shared damage, independent air and barrage budgets, isolated tram damage, frames',
        lead.frames, 'down B/s', Math.round(25 * lead.bytes / lead.frames));
}

try {
    await (capacity ? testCapacity() : prove());
} finally {
    for (const c of clients) { clearInterval(c.heartbeat); c.socket.terminate(); }
    if (gateway) gateway.kill();
}
