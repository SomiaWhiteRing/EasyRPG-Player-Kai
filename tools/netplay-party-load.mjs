// Run against an adjacent VIPRPG-ZH-Archive checkout with ws installed.
// node tools/netplay-party-load.mjs ../VIPRPG-ZH-Archive [mode=0] [players=32]
//     [observers=4] [seconds=30] [rooms=1] [fps=60]
// Set KAI_NETPLAY_V2=1 to use the isolated lock/roll protocol and V2 event replies.
// Local sockets only. Timing and memory include the clients, without WASM,
// rendering or network simulation. The pool reports all outgoing application
// packets and payload bytes (including heartbeat replies, excluding framing)
// during the input window. Throws on any mismatch or refusal.
import assert from 'node:assert/strict';
import {once} from 'node:events';
import {readFileSync} from 'node:fs';
import {createRequire} from 'node:module';
import {resolve} from 'node:path';
import {monitorEventLoopDelay} from 'node:perf_hooks';
import {setTimeout as wait} from 'node:timers/promises';
import {pathToFileURL} from 'node:url';
import {runInNewContext} from 'node:vm';

const v2 = process.env.KAI_NETPLAY_V2 === '1';
const [archive, ...args] = process.argv.slice(2);
assert.ok(archive, 'Supply the path to the archive checkout');
const [mode = 0, players = 32, observers = 4, seconds = 30, rooms = 1, fps = 60] = args.map(Number);
assert.ok(args.length <= 6 && args.every(x => Number.isSafeInteger(Number(x))));
assert.ok([0, 1].includes(mode) && players > 0 && observers >= 0 && rooms > 0 &&
  (players + observers) * rooms <= 512 && seconds > 0 && fps > 0 && fps <= 120 && seconds * fps <= 216000);

const {PartyPool} = await import(pathToFileURL(resolve(archive, 'scripts/netplay-party.mjs')));
const {WebSocketServer, WebSocket} = createRequire(resolve(archive, 'package.json'))('ws');
const pool = new PartyPool({limit: Math.max(players, observers, 32)});
const server = new WebSocketServer({host: '127.0.0.1', port: 0, maxPayload: 2048, perMessageDeflate: false});
await once(server, 'listening');
const base = 'http://127.0.0.1:' + server.address().port + '/';
let account = 0;
server.on('connection', (socket, req) => {
  pool.connect(Number(new URL(req.url, base).pathname.slice(1)), socket, 'test_' + ++account);
});

const frames = seconds * fps;
const arrivals = [];
const started = new Float64Array(frames);
const input = (seat, frame) => (seat * 29 + frame * 13) & 255;
let completed = 0;
let nextClient;
class MeasuredSocket extends WebSocket {
  client = nextClient;
  get onmessage() { return super.onmessage; }
  set onmessage(fn) {
    const {party, received, remaining} = this.client;
    super.onmessage = event => {
      fn(event);
      for (let row; (row = party.takeFrame(frames - 1));) {
        const [seat, frame, keys] = row;
        assert.equal(frame, received[seat - 1]++);
        assert.equal(keys, input(seat, frame));
        if (--remaining[frame] === 0) {
          arrivals.push(performance.now() - started[frame]);
          completed++;
        }
      }
    };
  }
}

const raw = readFileSync(new URL('../resources/emscripten/player-worker.js', import.meta.url), 'utf8');
const create = runInNewContext(raw.slice(raw.indexOf('function createPartyNetplay('),
  raw.indexOf('function createPartyRoutes(')) + '\ncreatePartyNetplay',
  {URL, WebSocket: MeasuredSocket, setTimeout, clearTimeout, performance, TextEncoder});
const all = [], seats = [];
async function until(check, stage) {
  const deadline = performance.now() + 15000;
  while (!check()) {
    const failed = all.find(p => p.get('error') || p.get('phase') < 0);
    if (failed) throw new Error(stage + ': party error ' + failed.get('error'));
    if (performance.now() >= deadline) throw new Error('Timeout during ' + stage);
    await wait(2);
  }
}

let serial = 0;
async function call(p, name, args = []) {
  const id = ++serial;
  let result = p.v2.run(name, args, 5, id);
  if (result === null) await until(() => (result = p.v2.poll(id)) !== null, name);
  assert.equal(result[0], 1, name + ' error ' + result[0]);
}

const lag = monitorEventLoopDelay({resolution: 1});
try {
  const opening = [];
  const domain = mode ? 'roll' : 'lock';
  for (let id = 1; id <= rooms; id++) {
    const remaining = new Uint32Array(frames).fill(players * (players + observers));
    for (let i = 0; i < players + observers; i++) {
      const party = create(base);
      nextClient = {party, received: new Uint32Array(players), remaining};
      if (v2) {
        if (i === players) await Promise.all(opening);
        opening.push(i < players ? call(party, domain + ' open', [id, Math.min(players, 2), 0, 1]) :
          call(party, domain + ' watch', [id, 1]));
      } else party.open(id, 0, mode, Math.min(players, 2), 0, Number(i >= players), 1);
      all.push(party);
      if (i < players) seats.push(party);
    }
  }
  await Promise.all(opening);
  await until(() => seats.every(p => p.get('count') === players), 'join');
  if (v2) await Promise.all(seats.map(p => call(p,'match ready',[1])));
  else for (const p of seats) p.ready(1);
  await until(() => seats.every(p => p.isReady(p.get('self'))), 'ready');
  if (v2) await Promise.all(seats.filter(p => p.get('host')).map(p => call(p,'match start')));
  else for (const p of seats) if (p.get('host')) p.launch();
  await until(() => all.every(p => p.get('phase') === 3), 'launch');
  if (v2) await Promise.all(all.map(p => call(p,'match loaded')));
  else for (const p of all) p.loaded(5);
  await until(() => all.every(p => p.get('phase') === 4) &&
    [...pool.rooms.values()].every(r => [...r.viewers].every(v => v.live)), 'load');

  const before = {...pool.budget.metrics};
  const step = 1000 / fps;
  const start = performance.now();
  lag.enable();
  for (let f = 0; f < frames; f++) {
    const delay = start + step * f - performance.now();
    if (delay > 0) await wait(delay);
    else if (f) await wait(0);
    started[f] = performance.now();
    for (const p of seats) assert.ok(p.input(f, input(p.get('self'), f)));
  }
  await until(() => completed === frames * rooms, 'drain');
  lag.disable();
  const elapsedMs = Math.round(performance.now() - start);
  const {sent, bytes, limited, rejected} = pool.budget.metrics;
  assert.equal(limited + rejected, 0);
  for (const p of all) p.finish(frames - 1, 101);
  await until(() => all.every(p => p.get('phase') === 5 && p.get('result') === 101), 'settlement');
  for (const room of pool.rooms.values()) {
    assert.equal(room.last.through, frames);
    for (let f = 0; f < frames; f++) {
      const row = room.last.row(f);
      for (let i = 0; i < players; i++) assert.equal(row[i], input(i + 1, f));
    }
  }
  arrivals.sort((a, b) => a - b);
  const percentile = q => +arrivals[Math.ceil(q * arrivals.length) - 1].toFixed(3);
  console.log(JSON.stringify({v2, mode, players, observers, rooms, fps, frames, elapsedMs,
    packets: sent - before.sent, payloadBytes: bytes - before.bytes, completed,
    p50Ms: percentile(.50), p95Ms: percentile(.95), p99Ms: percentile(.99),
    late: arrivals.filter(ms => ms > step).length, eventLoopP95Ms: lag.percentile(95) / 1e6,
    recordBytes: pool.bytes, rssBytes: process.memoryUsage().rss}));
} finally {
  lag.disable();
  for (const p of all) p.close();
  for (const socket of server.clients) socket.terminate();
  await new Promise(resolve => server.close(resolve));
  clearInterval(pool.timer);
}
