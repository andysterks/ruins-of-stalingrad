// Analyze completed delivery attempts by *actual* spawn. The round report
// in Results.mjs groups by the very first spawn, a different question.
// A leg ends at either a successful delivery or the clock. Recovered bags
// on the same leg are included. Do not treat legs as independent rounds.
import { readFileSync } from 'node:fs';
import assert from 'node:assert/strict';
import { join } from 'node:path';

const root = process.argv[2] || 'scratch/Field';
const read = what => readFileSync(join(root, 'flanks-' + what + '.csv'), 'utf8').trim().split(/\r?\n/).slice(1);
const rounds = new Map();
for (const line of read('rounds')) {
    const [map, seed, first, , , a, b] = line.split(',').map(Number);
    const key = map + '/' + seed;
    assert(!rounds.has(key) && a >= 0 && b >= 0 && Math.max(a, b) <= 3);
    rounds.set(key, { map, first, remaining: [a, b], scored: 0 });
}
const legs = new Map();
for (const line of read('handoffs')) {
    const parts = line.split(',');
    const [map, seed, index, place, start, tick, , slot] = parts.map(Number);
    const game = rounds.get(map + '/' + seed);
    assert(game && game.scored === index && place >= 0 && place <= 2);
    if (index === 0) assert.equal(game.first, place);
    const key = map + '/' + seed + '/' + index;
    let record = legs.get(key);
    if (!record) {
        record = { map, index, place, start, last: start, actor: -1, grabs: 0, resets: 0, score: -1 };
        legs.set(key, record);
    }
    assert(record.place === place && record.start === start && tick >= record.last && record.score === -1);
    record.last = tick;
    switch (parts[6]) {
        case 'pick':
            assert(record.actor < 0 && slot >= 0 && slot < 6);
            record.actor = slot;
            if (!record.grabs++) {
                record.first = slot % 2;
                record.delay = (tick - start) / 50;
            }
            break;
        case 'drop':
            assert.equal(slot, record.actor);
            record.actor = -1;
            break;
        case 'return':
            assert.equal(record.actor, -1);
            record.resets++;
            break;
        case 'score':
            assert.equal(slot, record.actor);
            record.score = slot % 2;
            record.duration = (tick - start) / 50;
            ++game.scored;
            assert(--game.remaining[record.score] >= 0);
            break;
        default: throw Error('Unknown handoff');
    }
}
for (const r of rounds.values()) assert.deepEqual(r.remaining, [0, 0]);
const maps = ['Machine Works', 'Twin Houses', 'Grain Elevator', 'Volga Landing', 'Station Square'];
function describe(title, rows) {
    if (!rows.length) return;
    const percent = (n, total = rows.length) => total ? (100 * n / total).toFixed(1) + '%' : '–';
    const median = key => rows.map(r => r[key]).sort((a, b) => a - b)[Math.floor(rows.length / 2)].toFixed(1);
    const team = id => rows.filter(r => r.first === id);
    const converted = list => percent(list.filter(r => r.first === r.score).length, list.length);
    const count = test => rows.filter(test).length;
    console.log([title, rows.length, percent(team(0).length), percent(count(r => r.score === 0)),
        converted(team(0)), converted(team(1)), percent(count(r => r.grabs > 1)), median('delay'), median('duration')].join(' | '));
}
const filed = [...legs.values()].filter(r => r.score >= 0);
console.log('Completed legs | n | first touch DE | scored DE | retained DE | retained SU | dropped | first touch s | filed s');
for (const [id, title] of maps.entries()) {
    const subset = filed.filter(r => r.map === id);
    describe(title, subset);
    for (const i of [0, 1, 2]) describe('  Spawn ' + (1 + i), subset.filter(r => r.place === i));
}
describe('All', filed);
console.log('Checked %d rounds, %d deliveries, %d unfinished carries.', rounds.size, filed.length, legs.size - filed.length);
