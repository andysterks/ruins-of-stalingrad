// A real-clock five-round lobby. Two players watch from the shelters while
// four bots fight. Change the district, replace the host during live play,
// and try the next rematch using only the existing invite. Loopback only.
import { WebSocket } from 'ws';
import { once } from 'node:events';
import { setTimeout as delay } from 'node:timers/promises';
import assert from 'node:assert/strict';
import { loopback } from './Loopback.mjs';

const { target, gateway } = await loopback({ archive: true });
const all = new Set();
const started = performance.now();
let fault;
const wait = async (condition, reason, seconds = 8) => {
    const limit = performance.now() + seconds * 1000;
    for (;;) {
        if (fault) throw fault;
        if (gateway.exitCode !== null) throw Error('Worker stopped');
        if (condition()) return;
        if (performance.now() >= limit) throw Error('Waited too long for ' + reason);
        await delay(30);
    }
};
async function watcher() {
    const ws = new WebSocket(target, { perMessageDeflate: false });
    const c = { roster: [], radio: [], reject: [], tick: 0, count: 0, end: null,
        sent: 0, ws, send: (...bytes) => ws.send(Buffer.from(bytes)) };
    all.add(c);
    ws.on('error', err => { fault = err; });
    ws.on('close', () => all.delete(c));
    ws.on('message', m => {
        if (m[0] === 128) {
            assert.equal(m.length, 61);
            c.roster = m;
            if (!m[6]) {
                c.tick = c.count = 0;
                c.radio = [];
                c.end = null;
            }
        } else if (m[0] === 129) c.reject.push(m[1]);
        else if (m[0] === 130) {
            assert.equal(m[3], c.roster[4], 'State from a previous district');
            assert.equal(c.roster[6], 1, 'Frame outside match');
            const tick = m.readUInt32LE(4);
            if (c.tick) assert(tick === c.tick + 2 || (m[2] === 4 && tick === c.tick + 1));
            c.tick = tick;
            ++c.count;
            if (m[2] === 4) c.end = m;
        } else if (m[0] === 131) {
            assert.notEqual(m[1], c.roster[2]);
            assert.equal(m[1] % 2, c.roster[2] % 2);
            c.radio.push(m[1]);
        } else assert.equal(m[0], 132);
    });
    await once(ws, 'open');
    return c;
}
const keep = setInterval(() => {
    for (const c of all) if (c.ws.readyState === WebSocket.OPEN) c.send(10, ++c.sent & 255, 0, 0, 0);
}, 991);
try {
    let host = await watcher(), other = await watcher();
    host.send(1, 4, 0, 0);
    await wait(() => host.roster[5] === 1, 'new room');
    const invite = host.roster.subarray(7, 13);
    other.send(2, 4, 1, ...invite);
    await wait(() => other.roster[5] === 3, 'join');
    const radio = Buffer.alloc(163);
    for (const map of [0, 1, 2, 3, 4]) {
        const old = host.roster[2], second = other.roster[2], incoming = (old + 2) % 6;
        const mask = (1 << second) | (1 << incoming);
        assert.equal(host.roster[3], old);
        assert.equal(old % 2, 1 - second % 2);
        host.send(4, map);
        await wait(() => [other, host].every(c => !c.roster[6] && c.roster[4] === map && !c.tick), 'district vote');
        host.send(5);
        await wait(() => host.tick >= 236 && other.tick >= 236, 'spawn');
        const next = await watcher();
        next.send(2, 4, incoming, ...invite);
        await wait(() => next.tick && host.roster[5] === (mask | 1 << old), 'late join');
        for (const c of [host, other, next]) c.send(9, ...radio);
        await wait(() => host.radio.length === 1 && next.radio.length === 1, 'radio in new district');
        assert.deepEqual(host.radio, [incoming]);
        assert.deepEqual(next.radio, [old]);
        assert.deepEqual(other.radio, []);
        host.ws.terminate();
        const id = Math.min(second, incoming);
        await wait(() => [next, other].every(c => c.roster[3] === id && c.roster[5] === mask), 'host reassignment');
        if (second === id) { host = other; other = next; } else host = next;
        await wait(() => host.roster[6] === 2 && other.roster[6] === 2, 'full round', 535);
        assert(host.end && other.end && host.end.equals(other.end), 'Disagreement on final authoritative state');
        assert(host.tick > 236 && other.tick === host.tick);
        assert(host.count > 100 && other.count > 100);
        const newcomer = await watcher();
        newcomer.send(2, 4, 255, ...invite);
        await wait(() => newcomer.reject.length, 'join at results screen');
        assert.deepEqual(newcomer.reject, [7]);
        newcomer.ws.close();
        host.send(6);
        await wait(() => !host.roster[6] && !other.roster[6], 'same lobby');
        for (const c of [host, other]) {
            assert(c.roster.subarray(7, 13).equals(invite));
            assert.deepEqual(c.reject, []);
        }
        console.log('District', map, 'PASS rematch, original invite, new host, late join, bot replacement, team radio');
    }
    host.send(7);
    await wait(() => other.roster[3] === other.roster[2], 'last player takes over');
    other.send(7);
    other.send(2, 4, 255, ...invite);
    await wait(() => other.reject.length, 'retirement');
    assert.deepEqual(other.reject, [2]);
    console.log('PASS finished all districts in one lobby in', Math.round((performance.now() - started) / 1000), 'seconds');
} finally {
    clearInterval(keep);
    for (const c of all) c.ws.terminate();
    if (gateway.exitCode === null) gateway.kill();
}
