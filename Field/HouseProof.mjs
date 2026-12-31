// Exercise actual private invites without printing them. No room state, voice
// samples or tokens are persisted. The default gateway is local and ephemeral.
import { WebSocket } from 'ws';
import assert from 'node:assert/strict';
import { once } from 'node:events';
import { readFile } from 'node:fs/promises';
import { setTimeout as delay } from 'node:timers/promises';
import { loopback } from './Loopback.mjs';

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
    assert.equal(packet[1], 5);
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
    const goal = packet[i + 4], calls = [packet[i + 10], packet[i + 14]];
    const cooldown = packet.readUInt16LE(i + 11), barrages = packet[i + 17] >> 4;
    assert(goal < 2 && calls.every(v => v <= 3) && cooldown <= 4500);
    i += 19;
    for (let seat = 0; seat < 6; ++seat) i += packet[i] ? 13 : 1;
    i += 6 * prone;
    const orders = packet[i++];
    const lost = [packet.subarray(i + 1, i + 16), packet.subarray(i + 17, i + 32)].map(b => b.some(Boolean));
    i += 32;
    const tram = packet.readUInt32LE(i);
    assert(tram < 0x1000000);
    i += 4;
    const craters = packet[i++];
    i += 17 * craters;
    const source = packet[i++] - 1;
    assert(source >= -1 && source < 6 && craters <= 36, 'size=' + packet.length + ' tick=' + packet.readUInt32LE(4) +
        ' offset=' + i + ' orders=' + orders + ' craters=' + craters + ' prone=' + prone);
    if (source < 0) assert.equal(i, packet.length);
    return { goal, calls, cooldown, barrages, orders, lost, tram, craters, source, kind: source >= 0 ? packet[i + 2] : -1 };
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
            assert.equal(bytes[1], 5);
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
        host.send(1, 5, 1, 0);
        await wait(() => host.code, 'local lobby');
        for (let seat = 1; seat < 6; ++seat) squad[seat].send(2, 5, seat, ...host.code);
        await wait(() => squad.every((c, i) => c.mask === 63 && c.seat === i), 'all seats');
    }
    const overflow = await client();
    overflow.send(1, 5, 1, 0);
    await wait(() => overflow.rejection.includes(6), 'Twin Houses room limit');
    const connected = groups.flat();
    for (const [host] of groups) host.send(5);
    await wait(() => connected.every(c => c.phase === 2), 'start 18', 11500);
    const start = performance.now();
    const tick = connected[0].tick;
    let orders = 0;
    for (const [seat, type, x, y] of [[0, 2, 2, -14], [1, 3, -2, 3], [0, 4, 0, -3], [1, 5, -6, 0]]) {
        for (const squad of groups) squad[seat].air(type, x, y);
        ++orders;
        await wait(() => connected.every(c => c.latest.orders === orders && c.latest.source === -1), 'simultaneous order ' + orders, 20500);
        groups.forEach(compare);
    }
    assert(connected.every(c => c.latest.barrages === 3 && c.latest.calls.join(',') === '1,1' &&
        c.latest.craters >= 4 && c.latest.lost[0]));
    // Spend both squads' remaining aircraft after real cooldowns. Late
    // stages have to retain the first craters as well as the new ones.
    if (extended) {
        for (const [wave, passes] of [
            [[3, 9, -1], [3, 1, 0]],
            [[3, -5, 1], [2, 0, 14]]
        ].entries()) {
            await wait(() => connected.every(c => c.tick >= tick + (wave + 1) * 5040), 'rearm', 115000);
            for (const [seat, [type, x, y]] of passes.entries()) {
                for (const squad of groups) squad[seat].air(type, x, y);
                ++orders;
                await wait(() => connected.every(c => c.latest.orders === orders && c.latest.source === -1),
                    'late support ' + orders, 25500);
                groups.forEach(compare);
            }
        }
        assert(connected.every(c => c.latest.calls.join(',') === '3,3' && c.latest.orders === 8));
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
    assert.equal(health.houses, 5);
    const group = await Promise.all(Array.from({ length: 8 }, client));
    const [host, lead, rifle, , , , control, spare] = group;
    const squad = group.slice(0, 6);
    host.send(1, 5, 1, 0);
    control.send(1, 5, 1, 1);
    await wait(() => host.code && control.code, 'create houses');
    spare.send(2, 4, 255, ...host.code);
    host.send(4, 2);
    await wait(() => spare.rejection.includes(1) && host.rejection.includes(8), 'legacy and map guards');
    for (let i = 1; i < 6; ++i) squad[i].send(2, 5, i, ...host.code);
    await wait(() => squad.every((c, i) => c.mask === 63 && c.seat === i), 'six seats');
    host.send(5); control.send(5);
    await wait(() => squad.every(c => c.phase === 2) && control.phase === 2, 'live', 11000);
    compare(squad);
    const audio = Buffer.alloc(163);
    rifle.send(9, ...audio);
    rifle.air(3, 4, 1);
    host.air(2, 99, 80);
    await wait(() => host.voice === 2 && squad[4].voice === 2 && host.tick > 218, 'team radio');
    assert(lead.voice === undefined && !host.latest.orders);
    host.air(2, 0, -14);
    host.air(0, 0, 0);
    await wait(() => squad.every(c => c.latest.source === 0 && c.latest.kind === 0), 'Stuka');
    assert(host.latest.cooldown > 4100);
    compare(squad);
    host.socket.terminate();
    await wait(() => squad.slice(1).every(c => c.host === 1 && c.mask === 62), 'host migration');
    spare.send(2, 5, 0, ...host.code);
    squad[0] = spare;
    await wait(() => spare.latest?.source === 0 && spare.mask === 63, 'joining in flight');
    await wait(() => squad.every(c => c.latest.source === -1 && c.latest.lost[0]), 'collapse', 16500);
    compare(squad);
    assert(!control.latest.orders && !control.latest.lost.some(Boolean));
    assert(squad.every(c => c.latest.tram === 0));
    control.air(2, 6, 3.05);
    spare.air(2, 1, 14);
    await delay(320);
    assert.equal(lead.latest.orders, 1);
    lead.air(3, -8, 4);
    await wait(() => squad.every(c => c.latest.source === 1 && c.latest.kind === 2), 'second team pass');
    compare(squad);
    await wait(() => squad.every(c => c.latest.source === -1 && c.latest.orders === 2), 'bomber settled', 16500);
    compare(squad);
    assert.deepEqual(lead.latest.calls, [1, 1]);
    await wait(() => control.latest.source === -1 && (control.latest.tram & 256), 'independent tram destroyed', 5500);
    assert.equal(control.latest.orders, 1);
    assert(!control.latest.craters && !control.latest.lost.some(Boolean));
    assert(lead.frames > 480);
    control.socket.terminate();
    const remaining = spare.latest.cooldown;
    assert(remaining > 0 && !spare.latest.barrages);
    spare.air(4, 0, 2);
    await wait(() => squad.every(c => c.latest.source === 0 && c.latest.kind === 3), 'mortars while rearming');
    compare(squad);
    assert.equal(lead.latest.barrages, 1);
    assert(lead.latest.cooldown <= remaining);
    await wait(() => squad.every(c => c.latest.source === -1 && c.latest.orders === 3), 'six shells settled', 18500);
    compare(squad);
    assert.deepEqual(lead.latest.calls, [1, 1]);
    spare.air(4, 0, -14);
    rifle.air(4, 0, 14);
    await delay(330);
    assert.equal(lead.latest.orders, 3);
    assert.equal(lead.latest.barrages, 1);
    spare.air(5, -4, 0);
    await delay(250);
    assert.equal(lead.latest.orders, 3);
    lead.air(5, -4, 0);
    await wait(() => squad.every(c => c.latest.source === 1 && c.latest.kind === 4), 'artillery while rearming');
    compare(squad);
    await wait(() => squad.every(c => c.latest.source === -1 && c.latest.orders === 4), 'heavy shells settled', 21000);
    compare(squad);
    assert.equal(lead.latest.barrages, 3);
    assert.deepEqual(lead.latest.calls, [1, 1]);
    console.log('PASS Twin Houses, six seats, team radio, host migration in flight, shared damage, independent air and barrage budgets, isolated tram damage, frames',
        lead.frames, 'down B/s', Math.round(25 * lead.bytes / lead.frames));
}

try {
    await (capacity ? testCapacity() : prove());
} finally {
    for (const c of clients) { clearInterval(c.heartbeat); c.socket.terminate(); }
    if (gateway) gateway.kill();
}
