import WebSocket from 'ws';
import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import { setTimeout as after } from 'node:timers/promises';
import { fileURLToPath } from 'node:url';
import { once } from 'node:events';

const target = process.argv[2] || 'ws://127.0.0.1:36236/ruins/play';
const clients = [], stdin = [];
let gateway;
const packet = (...x) => Buffer.from(x);
const check = async (assertion, why, wait = 5000) => {
    const end = performance.now() + wait;
    do {
        if (assertion()) return;
        await after(10);
    } while (performance.now() < end);
    throw Error('Timed out waiting for ' + why);
};
async function client() {
    const socket = new WebSocket(target, { perMessageDeflate: false, handshakeTimeout: 6000 });
    const c = { socket, roster: [], reject: [], radio: [], frames: 0, bytes: 0, last: null, ticks: [], pings: [], times: new Map(),
        send: (...bytes) => socket.send(packet(...bytes)), close: () => socket.close(),
        ping: () => {
            const token = c.times.size + 1;
            c.times.set(token, performance.now());
            c.send(10, token, 0, 0, 0);
        } };
    clients.push(c);
    socket.on('message', (msg, binary) => {
        assert(binary);
        switch (msg[0]) {
        case 128: assert.equal(msg.length, 61); assert.equal(msg[1], 4); c.roster = msg; break;
        case 129: c.reject.push(msg[1]); break;
        case 130: {
            const t = performance.now();
            assert.equal(msg[1], 4);
            assert.equal(msg[3], 3);
            assert(msg.length >= 570 && msg.length < 8192);
            if (c.last) {
                assert.equal(msg.readUInt32LE(4) - c.last.readUInt32LE(4), 2);
                c.ticks.push(t - c.time);
            }
            c.time = t;
            c.last = msg;
            ++c.frames;
            c.bytes += msg.length;
            break;
        }
        case 131: assert.equal(msg.length, 165); c.radio.push(msg[1]); break;
        case 132: c.pings.push(performance.now() - c.times.get(msg[1])); break;
        default: throw Error('Unknown response');
        }
    });
    socket.on('error', () => {});
    await once(socket, 'open');
    return c;
}
function pct(samples, n) {
    const values = samples.toSorted((a, b) => a - b);
    return values[Math.floor(n * values.length)].toFixed(1);
}
try {
    if (!process.argv[2]) {
        gateway = spawn(process.execPath, [fileURLToPath(new URL('./gateway.mjs', import.meta.url))], {
            env: { ...process.env, RUINS_PORT: '36236' }, windowsHide: true, stdio: ['ignore', 'pipe', 'inherit']
        });
        let up = false;
        gateway.stdout.on('data', data => { if (data.includes('worker ready')) up = true; });
        await check(() => up, 'local worker', 13000);
    }
    const health = await (await fetch(target.replace(/^ws/, 'http').replace('/play', '/healthz'))).json();
    assert.deepEqual(health, { ready: true, protocol: 4, districts: 5 });
    const [host, second, third, fourth, fifth, sixth, spare] = await Promise.all(Array.from({ length: 7 }, client));
    spare.send(1, 3, 1, 1);
    host.send(1, 4, 1, 0, ...Buffer.from('NEVA'));
    await check(() => host.roster[5] === 1 && spare.reject.includes(1), 'host');
    const code = host.roster.subarray(7, 13);
    const call = (person, i) => person.roster.toString('ascii', 13 + 8 * i, 21 + 8 * i).replaceAll('\0', '');
    assert.equal(call(host, 0), 'NEVA');
    assert(/^[A-HJ-NP-Z2-9]{6}$/.test(code.toString()));
    second.send(2, 4, 255, ...code, ...Buffer.from('NEVA'));
    await check(() => second.roster[2] === 1, 'auto team assignment');
    assert.equal(call(second, 1), 'NEVA2');
    second.send(5);
    second.send(3, 0);
    await check(() => second.reject.length === 2, 'control validation');
    assert.equal(second.reject[0], 5); assert.equal(second.reject[1], 4);
    second.send(3, 4);
    await check(() => second.roster[2] === 4, 'change side');
    assert.equal(call(second, 4), 'NEVA2');
    assert.equal(call(second, 1), '');
    host.send(4, 3);
    for (const [i, seat] of [[third, 1], [fourth, 2], [fifth, 3], [sixth, 5]]) i.send(2, 4, seat, ...code);
    const squad = [host, third, fourth, fifth, second, sixth];
    await check(() => squad.every((p, i) => p.roster[4] === 3 && p.roster[2] === i && p.roster[5] === 63), 'six seats');
    spare.send(2, 4, 255, ...code);
    await check(() => spare.reject.includes(3), 'full');
    host.send(5);
    await check(() => squad.every(p => p.frames && p.roster[6] === 1), 'authoritative frames');
    const sample = Buffer.alloc(163);
    for (let i = 0; i < 6; ++i) for (const player of squad) player.send(9, ...sample);
    await check(() => squad.every(p => p.radio.length >= 12), 'team audio');
    for (const [i, player] of squad.entries()) {
        assert.equal(player.radio.length, 12);
        assert(player.radio.every(j => j !== i && (j & 1) === (i & 1)));
        let serial = 0;
        const timer = setInterval(() => {
            if (player.socket.readyState !== WebSocket.OPEN) return;
            const msg = Buffer.alloc(19);
            msg[0] = 8;
            msg.writeUInt32LE(++serial, 1); msg.writeUInt32LE(player.last.readUInt32LE(4), 5);
            msg.writeInt16LE(i % 2 ? -31000 : 500, 9);
            msg[13] = 120;
            msg[15] = 1;
            msg.writeUInt16LE(serial % 30 === 0 ? 4096 : 0, 17);
            player.socket.send(msg);
            if (serial % 20 === 1) player.ping();
        }, 20);
        stdin.push(timer);
    }
    const before = host.last.readInt16LE(36);
    await check(() => squad.every(p => p.last.readUInt32LE(4) >= 308 && p.last[2] === 2), 'six playing clients', 13000);
    assert(host.last.readUInt32LE(25) > 180);
    assert(Math.abs(host.last.readInt16LE(36) - before) > 20);
    const pings = squad.flatMap(p => p.pings), ticks = squad.flatMap(p => p.ticks);
    assert(pings.length > 44);
    console.log('6 players • frames', squad.reduce((a, p) => a + p.frames, 0),
        'RTT p50/p95 ms', pct(pings, .5), pct(pings, .95), 'spacing p50/p95 ms', pct(ticks, .5), pct(ticks, .95),
        'down B/s', Math.round(host.bytes * 25 / host.frames));
    host.socket.terminate();
    await check(() => squad.slice(1).every(p => p.roster[3] === 1 && p.roster[5] === 62), 'owner transfer');
    await after(700);
    spare.send(2, 4, 0, ...code);
    await check(() => spare.frames > 1 && spare.roster[5] === 63, 'take over bot');
    assert.equal(spare.last.readUInt32LE(25), 0);
    assert.equal(call(spare, 0), '');
    spare.send(8, 1, 0, 0, 0, ...Buffer.alloc(14));
    await check(() => spare.last.readUInt32LE(25) === 1, 'new input serial');
    for (const player of squad.slice(1)) player.close();
    await check(() => spare.roster[5] === 1 && spare.roster[3] === 0, 'bot fill');
    spare.send(7);
    spare.send(2, 4, 1, ...code);
    await check(() => spare.reject.includes(2), 'cleanup');
    console.log('PASS seats, launch, controls, radio isolation, authority transfer, fresh input, mid-round reconnect, room cleanup');
} finally {
    for (const timer of stdin) clearInterval(timer);
    for (const c of clients) c.socket.terminate();
    if (gateway) gateway.kill();
}
