// Run with the -rounds.csv files emitted by Check.ps1.
// Separate starting positions to avoid hiding a one-sided opening behind
// an even overall win rate. This measures the bots on this build only.
import { readFileSync } from 'node:fs';
import assert from 'node:assert/strict';
const seen = new Set();
const args = process.argv.slice(2);
assert(args.length, 'Pass at least one -rounds.csv path');
const data = args.flatMap(path => {
    const [header, ...records] = readFileSync(path, 'utf8').trim().split(/\r?\n/);
    const keys = header.split(',');
    return records.map(line => {
        const columns = line.split(',').map(Number);
        assert(columns.length === keys.length && columns.every(Number.isFinite), 'Bad simulation row');
        const row = Object.fromEntries(keys.map((k, i) => [k, columns[i]]));
        const key = row.district + '-' + row.seed;
        assert(!seen.has(key), 'Duplicate run ' + key);
        seen.add(key);
        assert([0, 1, -1].includes(row.winner) && row.winner === (row.score0 > row.score1 ? 0 : row.score0 < row.score1 ? 1 : -1));
        assert(row.first >= 0 && row.first <= 2 && row.seconds <= 511 && row.seconds > 0);
        return row;
    });
});
function describe(label, records) {
    const total = k => records.reduce((s, r) => s + r[k], 0);
    const count = winner => records.filter(r => r.winner === winner).length;
    const g = count(0), s = count(1), n = g + s;
    if (!n) return;
    const p = g / n;
    const z = 1.96, z2 = z*z;
    const middle = (p + z2/(2*n)) / (1+z2/n);
    const width = z/(1+z2/n) * Math.sqrt(p*(1-p)/n + z2/(4*n*n));
    const pc = x => (100*x).toFixed(1) + '%';
    const units = [0, 2, 4].map(i => total('kills' + i) + '/' + total('kills' + (i+1)));
    console.log([label, records.length, g + '/' + s + '/' + count(-1), pc(p), pc(middle-width)+'–'+pc(middle+width),
        Math.round(total('seconds')/records.length)+'s', total('score0')+'/'+total('score1'), ...units].join(' | '));
}
const names = ['Machine Works', 'Twin Houses', 'Grain Elevator', 'Volga Landing', 'Station Square'];
console.log('District | rounds | Germany/Soviet/draw | Germany, decided | 95% Wilson | mean | points | lead kills | rifle kills | support kills');
for (const [i, name] of names.entries()) {
    const rows = data.filter(r => r.district === i);
    describe(name, rows);
    for (let k=0; k<3; ++k) describe('    Opening '+(k+1),rows.filter(r => r.first === k));
}
describe('Overall', data);
