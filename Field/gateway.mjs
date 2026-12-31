import { createServer } from 'node:http';
import { randomBytes, randomInt } from 'node:crypto';
import { spawn } from 'node:child_process';
import { readFileSync, existsSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { WebSocketServer, WebSocket } from 'ws';

// The client submits controls. Only the worker can produce game state.
const protocol = 4, houses = 6, tenements = 1, tagLength = 8, districts = 5, capacity = 18, seats = 6;
// Bound simultaneous deformation jobs and resident collision data separately
// from inexpensive shared Dispatch maps. Reserve space when a host creates a lobby.
const houseCapacity = 3;
const fault = { version: 1, missing: 2, full: 3, taken: 4, host: 5, busy: 6, closed: 7, bad: 8, unready: 9 };
const roomStatus = { lobby: 0, active: 1, ended: 2 };
const file = path => fileURLToPath(new URL(path, import.meta.url));
const port = Number(process.env.RUINS_PORT || 3264);
// Old rooms are available only to the isolated, ephemeral regression worker.
// The live service and a normal developer server expose just Twin Houses.
const archive = process.argv.includes('--archive-fixture') && port !== 3264;
const executable = process.env.RUINS_FIELD || (process.platform === 'win32'
    ? file('../scratch/Field/Release/ruins-field.exe') : file('./ruins-field'));
const rooms = new Map(), codes = new Map();
let counter = 0, ready = false, stopping = false;
// Release the worker's large, short-lived geometry buffers promptly on
// the Linux host. Keep the gateway and Windows allocator settings intact.
const workerEnv = process.platform === 'linux' ? { ...process.env, MALLOC_ARENA_MAX: '2',
    MALLOC_MMAP_THRESHOLD_: '262144', MALLOC_TRIM_THRESHOLD_: '262144' } : process.env;
const worker = spawn(executable, [], { windowsHide: true, env: workerEnv, stdio: ['pipe', 'pipe', 'inherit'] });
function shutdown(failure) {
    if (stopping) return;
    stopping = true;
    for (const ws of hub.clients) ws.close(1012);
    http.close();
    worker.stdin.end();
    setTimeout(() => { worker.kill(); process.exit(failure ? 1 : 0); }, 750);
}
process.on('SIGTERM', () => shutdown(false));
process.on('SIGINT', () => shutdown(false));
worker.on('exit', () => shutdown(true));
worker.on('error', () => shutdown(true));
worker.stdin.on('error', () => shutdown(true));
function order(op, id, detail = []) {
    if (stopping) return;
    if (worker.stdin.writableLength > 1024 * 512) return shutdown(true);
    const buffer = Buffer.allocUnsafe(7 + detail.length);
    buffer.writeUInt16LE(buffer.length - 2);
    buffer[2] = op;
    buffer.writeUInt32LE(id, 3);
    buffer.set(detail, 7);
    worker.stdin.write(buffer);
}
function send(ws, bytes) {
    if (ws.readyState !== WebSocket.OPEN) return;
    if (ws.bufferedAmount > 65536) return ws.terminate();
    ws.send(bytes, { binary: true, compress: false });
}
const asBytes = (...bytes) => Buffer.from(bytes);
const refuse = (ws, err) => send(ws, asBytes(129, err));
const mask = room => room.players.reduce((bits, ws, i) => bits | (ws ? 1 << i : 0), 0);
function update(room) {
    const bits = mask(room);
    if (room.state === roomStatus.active) order(2, room.id, [bits]);
    const calls = Buffer.alloc(seats * tagLength);
    room.players.forEach((p, i) => { if (p?.tag) calls.write(p.tag, i * tagLength, tagLength, 'ascii'); });
    for (const ws of room.players) {
        if (ws) send(ws, asBytes(128, room.protocol, ws.seat, room.host.seat, room.map, bits, room.state, ...Buffer.from(room.code), ...calls));
    }
}
function exit(ws) {
    const room = ws.room;
    if (!room) return;
    room.players[ws.seat] = ws.room = null;
    if (room.host === ws) room.host = room.players.find(Boolean);
    if (room.host) return update(room);
    rooms.delete(room.id);
    codes.delete(room.code);
    order(3, room.id);
}
function code() {
    const alphabet = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
    let result = '';
    do { result = Array.from(randomBytes(6), n => alphabet[n & 31]).join(''); } while (codes.has(result));
    return result;
}
function create(ws, district, mode) {
    const room = { id: ++counter, host: ws, players: Array(seats).fill(null),
        protocol: mode, map: district, code: code(), state: roomStatus.lobby, lastActivity: performance.now() };
    rooms.set(room.id, room);
    codes.set(room.code, room);
    return room;
}
function assign(ws, room, seat) {
    const { players } = room;
    if (seat === 255) {
        // Fill the smaller team first, then prefer an unoccupied leader.
        const balance = players.reduce((b, p, i) => b + (p ? 1 - 2 * (i % 2) : 0), 0);
        seat = players.findIndex((p, i) => !p && i % 2 === Number(balance > 0));
        if (seat < 0) seat = players.findIndex(p => !p);
    }
    if (players.every(Boolean) && !ws.room) return refuse(ws, fault.full);
    if (seat < 0 || seat >= seats) return refuse(ws, fault.bad);
    if (players[seat] && players[seat] !== ws) return refuse(ws, fault.taken);
    if (ws.room) players[ws.seat] = null;
    if (ws.tag) {
        // Keep names local to this room. Friends using identical
        // call signs on different machines need distinct radio labels.
        const root = ws.tag;
        const reserved = ['YOU', 'BOT', 'HOST', 'PLAYER', 'FALK', 'BORIS', 'OTTO', 'LEV', 'EMIL', 'VIKTOR'];
        for (let j = 2; reserved.includes(ws.tag) || players.some(p => p && p.tag === ws.tag); ++j) {
            const tail = String(j);
            ws.tag = root.slice(0, tagLength - tail.length) + tail;
        }
    }
    ws.room = room;
    ws.seat = seat;
    players[seat] = ws;
    update(room);
}
function handle(ws, msg, isBinary) {
    const now = performance.now();
    if (!isBinary || !msg.length || --ws.credit < 0) return ws.close(1008);
    ws.last = now;
    const op = msg[0], n = msg.length;
    let room = ws.room;
    if (op === 10 && n === 5) {
        msg[0] = 132;
        return send(ws, msg);
    }
    if (op === 7 && n === 1) return exit(ws);
    if (op === 1 || op === 2) {
        if (room || --ws.attempts < 0 || n < 2) return ws.close(1008);
        const oldClient = archive && (msg[1] === protocol || (op === 2 && msg[1] === 5));
        if (msg[1] !== houses && !oldClient) return refuse(ws, fault.version);
        const base = op === 1 ? 4 : 9;
        if (n < base || n > base + tagLength) return ws.close(1008);
        const tag = msg.toString('latin1', base);
        if (/[^A-Z0-9]/.test(tag)) return refuse(ws, fault.bad);
        ws.tag = tag;
        if (!ready) return refuse(ws, fault.unready);
        if (op === 1) {
            if (msg[2] >= districts || msg[3] >= seats) return refuse(ws, fault.bad);
            if (rooms.size >= capacity) return refuse(ws, fault.busy);
            if (msg[1] === houses) {
                if (msg[2] !== tenements) return refuse(ws, fault.bad);
                if ([...rooms.values()].filter(r => r.protocol === houses).length >= houseCapacity)
                    return refuse(ws, fault.busy);
            }
            room = create(ws, msg[2], msg[1]);
            return assign(ws, room, msg[3]);
        }
        room = codes.get(msg.toString('latin1', 3, 9));
        if (!room) return refuse(ws, fault.missing);
        if (msg[1] < room.protocol) return refuse(ws, fault.version);
        if (room.state === roomStatus.ended) return refuse(ws, fault.closed);
        return assign(ws, room, msg[2]);
    }
    if (!room) return refuse(ws, fault.missing);
    const playing = room.state === roomStatus.active;
    if (op === 8 && n === (room.protocol === houses ? 24 : 19)) {
        if (playing && --ws.moves >= 0) order(4, room.id, asBytes(ws.seat, ...msg));
        return;
    }
    if (op === 9 && n === 164 && msg[3] <= 88) {
        if (--ws.voice < 0) return;
        // Never store voice. The sender cannot choose the recipients or author.
        const packet = asBytes(131, ws.seat, ...msg.subarray(1));
        for (const target of room.players) {
            if (target && target !== ws && (target.seat % 2) === (ws.seat % 2) && target.bufferedAmount < 8192) send(target, packet);
        }
        return;
    }
    if (--ws.changes < 0) return refuse(ws, fault.busy);
    room.lastActivity = now;
    if (op === 3 && n === 2 && msg[1] < seats && room.state === 0) return assign(ws, room, msg[1]);
    if (ws !== room.host) return refuse(ws, fault.host);
    if (op === 4 && n === 2 && msg[1] < districts && room.state === 0 && room.protocol === protocol) {
        room.map = msg[1];
    } else if (op === 5 && n === 1 && room.state === 0) {
        room.state = roomStatus.active;
        order(1, room.id, [room.map, mask(room), ...randomBytes(4), room.protocol]);
    } else if (op === 6 && n === 1 && room.state === roomStatus.ended) {
        order(3, room.id);
        room.state = roomStatus.lobby;
    } else return refuse(ws, fault.bad);
    update(room);
}
let queue = Buffer.alloc(0);
worker.stdout.on('data', data => {
    queue = queue.length ? Buffer.concat([queue, data]) : data;
    while (queue.length >= 2) {
        const n = queue.readUInt16LE();
        if (n < 6 || n > 8196) return shutdown(true);
        if (queue.length < n + 2) break;
        const id = queue.readUInt32LE(2);
        const payload = queue.subarray(6, n + 2);
        queue = queue.subarray(n + 2);
        if (id === 0) {
            if (payload[0] !== protocol || payload[1] !== districts || payload[2] !== houses) return shutdown(true);
            ready = true;
            console.log('Dispatch worker ready');
            continue;
        }
        const room = rooms.get(id);
        if (!room || room.state !== roomStatus.active) continue;
        if (payload[0] !== 130 || payload[1] !== room.protocol) return shutdown(true);
        for (const ws of room.players) if (ws) send(ws, payload);
        if (payload[2] === 4) {
            room.state = roomStatus.ended;
            room.lastActivity = performance.now();
            update(room);
        }
    }
});
let lastStep = performance.now();
setInterval(() => {
    const time = performance.now();
    if (!rooms.size || !ready) { lastStep = time; return; }
    const steps = Math.min(4, Math.floor((time - lastStep) / 20));
    if (steps > 0) {
        order(5, 0, [steps]);
        lastStep = Math.max(time - 80, lastStep + steps * 20);
    }
}, 7);
const hub = new WebSocketServer({ noServer: true, maxPayload: 192, perMessageDeflate: false });
function replenish(ws, initial = false) {
    ws.credit = Math.min(275, (ws.credit || 0) + 150);
    ws.voice = Math.min(80, (ws.voice || 0) + 52);
    ws.moves = Math.min(96, (ws.moves || 0) + 64);
    ws.changes = Math.min(18, (ws.changes || 0) + 6);
    ws.attempts = Math.min(6, (ws.attempts || 0) + (initial ? 6 : .2));
}
hub.on('connection', ws => {
    replenish(ws, true);
    ws.last = performance.now();
    ws.on('message', (data, binary) => handle(ws, data, binary));
    ws.on('close', () => exit(ws));
    ws.on('error', () => ws.terminate());
});
setInterval(() => {
    const now = performance.now();
    for (const ws of hub.clients) {
        replenish(ws);
        if (now - ws.last > 24000 || (ws.room && ws.room.state !== roomStatus.active &&
            now - ws.room.lastActivity > 30 * 60000)) ws.terminate();
    }
}, 1000);
const files = new Map();
for (const name of ['index.html', 'twin-houses.jpg', 'house-before.jpg', 'house-after.jpg', 'wordmark.svg', 'letter.svg', 'controls.pdf', 'film.js', 'twin-houses.vtt']) {
    const path = file('./Depot/' + name);
    const mime = { html: 'text/html; charset=utf-8', jpg: 'image/jpeg', svg: 'image/svg+xml', pdf: 'application/pdf', js: 'text/javascript; charset=utf-8', vtt: 'text/vtt; charset=utf-8' };
    if (existsSync(path)) files.set('/ruins/' + (name === 'index.html' ? '' : name), [mime[name.split('.').at(-1)], readFileSync(path)]);
}
const http = createServer({ requestTimeout: 6000, headersTimeout: 5000, maxHeaderSize: 8192 }, (req, res) => {
    res.setHeader('X-Content-Type-Options', 'nosniff');
    res.setHeader('Referrer-Policy', 'no-referrer');
    res.setHeader('Content-Security-Policy', "default-src 'none'; img-src 'self'; media-src 'self'; script-src 'self'; style-src 'unsafe-inline'; base-uri 'none'; frame-ancestors 'none'");
    if (!['GET', 'HEAD'].includes(req.method)) return res.writeHead(405).end();
    if (req.url === '/ruins/healthz') {
        res.writeHead(ready && !stopping ? 200 : 503, { 'Content-Type': 'application/json', 'Cache-Control': 'no-store' });
        return res.end(JSON.stringify({ ready: ready && !stopping,
            protocol: archive ? protocol : houses, districts: archive ? districts : 1, houses }));
    }
    const asset = files.get(req.url.split('?')[0]);
    if (!asset) return res.writeHead(404).end();
    res.writeHead(200, { 'Content-Type': asset[0], 'Cache-Control': 'public, max-age=60', 'Content-Length': asset[1].length });
    res.end(asset[1]);
});
http.on('upgrade', (req, socket, head) => {
    socket.on('error', () => socket.destroy());
    if (req.url !== '/ruins/play' || !ready || stopping || hub.clients.size >= 128) {
        socket.end('HTTP/1.1 503 Service Unavailable\r\nConnection: close\r\n\r\n');
        return;
    }
    socket.setNoDelay(true);
    hub.handleUpgrade(req, socket, head, ws => hub.emit('connection', ws));
});
http.listen(port, '127.0.0.1');
