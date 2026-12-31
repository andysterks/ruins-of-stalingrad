// Exercise only a temporary loopback gateway spawned by this process.
// Each match has its usual six seats. 100 participants means 17 rooms.
import { WebSocket } from 'ws';
import { loopback } from './Loopback.mjs';
import { once } from 'node:events';
import { readFile } from 'node:fs/promises';
import { setTimeout as delay } from 'node:timers/promises';
import { fileURLToPath } from 'node:url';
import assert from 'node:assert/strict';

const path = name => fileURLToPath(new URL(name, import.meta.url));
const samples = await Promise.all(Array.from({ length: 5 }, (_, i) =>
    readFile(path('../scratch/Field/Orders' + i + '.bin'))));
const seatCount = 6, messageLength = 19, ticks = 1200;
for (const data of samples) assert(data.length >= ticks * seatCount * messageLength);
const { target: local, gateway } = await loopback({ archive: true });
const all = new Set();
let fault;
const check = async (predicate, reason) => {
    const deadline = performance.now() + 11000;
    while (!predicate()) {
        if (fault) throw fault;
        if (gateway.exitCode !== null || performance.now() > deadline) throw Error(reason);
        await delay(8);
    }
};
const percentile = (values, n) => values.slice().sort((a, b) => a - b)[Math.floor(n * values.length)];
async function connect(seat, map) {
    const ws = new WebSocket(local, { perMessageDeflate: false });
    all.add(ws);
    const c = {
        ws, seat, map, roster: null, bytes: 0, current: 0, intervals: [], radio: 0,
        sent: new Float64Array(ticks + 5), ack: 0, actions: [], last: 0, at: 0, ticks: 0, voices: false
    };
    ws.on('error', e => { fault = e; });
    ws.on('close', () => all.delete(ws));
    ws.on('message', data => {
        const now = performance.now();
        if (data[0] === 128) c.roster = data;
        else if (data[0] === 130) {
            const current = data.readUInt32LE(4);
            if (c.current && c.current + 2 !== current) fault = Error('Gap in authoritative stream');
            c.current = current;
            if (!c.at) return;
            if (c.last) c.intervals.push(now - c.last);
            c.last = now;
            c.bytes += data.length;
            ++c.ticks;
            // The first acknowledgement has a fixed offset in every protocol 4 snapshot.
            if (seat === 0) {
                const ack = data.readUInt32LE(25);
                if (ack > c.ack && c.sent[ack]) c.actions.push(now - c.sent[ack]);
                c.ack = ack;
            }
        } else if (data[0] === 131) {
            if (data[1] === seat || (data[1] % 2 !== seat % 2)) fault = Error('Radio leaked outside squad');
            if (c.at) c.radio += data.length;
        } else fault = Error('Unexpected gateway reply ' + data[0]);
    });
    await once(ws, 'open');
    return c;
}
async function room(count, map) {
    const list = await Promise.all(Array.from({ length: count }, (_, i) => connect(i, map)));
    const host = list[0];
    host.ws.send(Buffer.from([1, 4, map, 0]));
    await check(() => host.roster, 'No invite');
    const invite = host.roster.subarray(7, 13);
    for (const c of list.slice(1)) c.ws.send(Buffer.from([2, 4, c.seat, ...invite]));
    await check(() => list.every(c => c.roster && c.roster[5] === (1 << count) - 1), 'Seats incomplete');
    return list;
}
async function measure(count) {
    const rooms = await Promise.all(Array.from({ length: Math.ceil(count / seatCount) },
        (_, i) => room(Math.min(seatCount, count - seatCount * i), i % 5)));
    const clients = rooms.flat();
    for (const [host] of rooms) host.ws.send(Buffer.from([5]));
    await check(() => clients.every(c => c.current), 'No initial snapshot');
    const started = performance.now(), tone = Buffer.alloc(164);
    tone[0] = 9;
    let begin;
    for (let tick = 0; tick < ticks; ++tick) {
        const wait = started + tick * 20 - performance.now();
        if (wait > 0) await delay(wait);
        if (fault) throw fault;
        if (tick === 200) begin = performance.now();
        for (const c of clients) {
            if (tick === 200) c.at = begin;
            const at = (tick * seatCount + c.seat) * messageLength;
            const move = Buffer.from(samples[c.map].subarray(at, at + messageLength));
            move.writeUInt32LE(c.current, 5);
            c.sent[tick + 1] = performance.now();
            c.ws.send(move);
            // One speaker on each side for half of the measured interval.
            if (c.seat < 2 && tick >= 200 && tick % 200 < 100) c.ws.send(tone);
        }
    }
    const duration = (performance.now() - begin) / 1000;
    const frames = clients.flatMap(c => c.intervals);
    const ack = clients.flatMap(c => c.actions);
    const minFrames = Math.min(...clients.map(c => c.ticks));
    const down = Math.round(clients.reduce((s, c) => s + c.bytes, 0) / clients.length / duration);
    const speech = Math.round(clients.reduce((s, c) => s + c.radio, 0) / clients.length / duration);
    assert(minFrames >= 460 && ack.length > rooms.length * 400, 'Insufficient snapshots or acknowledgements');
    assert(clients.filter(c => c.seat >= 2).every(c => c.radio > 0), 'Missing radio');
    console.log(JSON.stringify({ clients: count, rooms: rooms.length, minFrames, seconds: duration.toFixed(2),
        spacingMsP95: percentile(frames, .95).toFixed(1), ackMsP50: percentile(ack, .5).toFixed(1),
        ackMsP95: percentile(ack, .95).toFixed(1), downBps: down, radioBps: speech }));
    for (const c of clients) {
        c.ws.send(Buffer.of(7));
        c.ws.close();
    }
    await check(() => !all.size, 'Socket cleanup stalled');
    await delay(150);
}
try {
    for (const n of [6, 32, 64, 100]) await measure(n);
    if (fault) throw fault;
} finally {
    for (const ws of all) ws.terminate();
    if (gateway.exitCode === null) gateway.kill();
}
