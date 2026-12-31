// Give each local test its own isolated worker and ephemeral loopback port.
// A script using this helper cannot accidentally exercise the live service.
import { spawn } from 'node:child_process';
import { once } from 'node:events';
import { createServer } from 'node:net';
import { setTimeout as delay } from 'node:timers/promises';
import { fileURLToPath } from 'node:url';
import { WebSocket } from 'ws';

export async function loopback({ archive = false } = {}) {
    const endpoint = createServer();
    endpoint.listen(0, '127.0.0.1');
    await once(endpoint, 'listening');
    const port = endpoint.address().port;
    await new Promise(resolve => endpoint.close(resolve));
    const flags = [fileURLToPath(new URL('./gateway.mjs', import.meta.url))];
    if (archive) flags.push('--archive-fixture');
    const gateway = spawn(process.execPath, flags, {
        windowsHide: true,
        env: { ...process.env, RUINS_PORT: String(port) },
        stdio: ['ignore', 'pipe', 'inherit']
    });
    let started = false;
    gateway.stdout.on('data', data => { if (data.includes('Dispatch worker ready')) started = true; });
    const target = 'ws://127.0.0.1:' + port + '/ruins/play';
    try {
        const end = performance.now() + 14000;
        while (!started) {
            if (gateway.exitCode !== null || performance.now() > end) {
                throw Error('Loopback gateway failed to start. Build the match worker first.');
            }
            await delay(10);
        }
        const probe = new WebSocket(target, { perMessageDeflate: false, handshakeTimeout: 1500 });
        await once(probe, 'open');
        probe.close();
        await once(probe, 'close');
        return { target, gateway };
    } catch (error) {
        if (gateway.exitCode === null) gateway.kill();
        throw error;
    }
}
