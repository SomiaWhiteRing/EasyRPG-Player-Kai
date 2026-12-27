// Node.js 24, with ws installed in the supplied archive checkout.
// node tools/netplay-realms-load.mjs ../VIPRPG-ZH-Archive [seconds-per-layout=30]
// Real Worker network scripts, a temporary signed standalone service and
// SQLite on loopback. Includes client scheduling, not WAN or game rendering.
// Compare 32 people in one area vs. four areas of eight, at five steps/sec.
// Then send the same 32 players into eight team instances and contest loot.
import assert from 'node:assert/strict';
import {randomBytes} from 'node:crypto';
import {mkdtempSync, readFileSync, rmSync} from 'node:fs';
import {createRequire} from 'node:module';
import {tmpdir} from 'node:os';
import {join, resolve} from 'node:path';
import {setTimeout as wait} from 'node:timers/promises';
import {pathToFileURL} from 'node:url';
import {runInNewContext} from 'node:vm';

const [archive, duration = '30'] = process.argv.slice(2);
const seconds = Number(duration);
assert(archive && process.argv.length <= 4 && Number.isInteger(seconds) && seconds >= 1 && seconds <= 3600,
  'Supply the archive checkout path, then an optional duration of 1 to 3600 seconds');
const {issueAccess, startPartyServer} = await import(pathToFileURL(resolve(archive, 'scripts/netplay-party-server.mjs')));
const {WebSocket} = createRequire(resolve(archive, 'package.json'))('ws');
const worker = readFileSync(new URL('../resources/emscripten/player-worker.js', import.meta.url), 'utf8');
const script = worker.slice(worker.indexOf('function createPartyNetplay('), worker.indexOf('function createPartyRoutes('));
let packets = 0, bytes = 0;
class Client extends WebSocket {
  constructor(url) {
    super(url, {origin: 'http://127.0.0.1:3000'});
    this.on('message', text => { packets++; bytes += text.length; });
  }
}
const create = runInNewContext(script + '\ncreatePartyNetplay', {
  WebSocket: Client, URL, performance, clearTimeout, setTimeout, TextEncoder,
});
const root = mkdtempSync(join(tmpdir(), 'kai-realms-'));
const env = {
  KAI_PARTY_OWNER: 'author', KAI_PARTY_PORT: '0',
  KAI_PARTY_SECRET: randomBytes(32).toString('hex'), KAI_PARTY_DB: join(root, 'test.sqlite'),
};
const clients = [];
let app;

function createPeer(user, id, team = 0) {
  const path = issueAccess(env, user, [{scope: 'realm', id, rules: 1, build: user === 'author'}], team);
  const p = create('http://127.0.0.1:' + app.port + path).v2;
  clients.push(p);
  let next = 0;
  async function act(name, ...args) {
    const serial = ++next;
    const deadline = performance.now() + 31000;
    let result = p.run(name, args, 1, serial);
    while (!result) {
      if (performance.now() >= deadline) throw new Error('Timeout waiting for ' + name);
      await wait(1);
      result = p.poll(serial);
    }
    assert.equal(result[0], 1, name + ' ' + args + ' returned ' + result);
    return Array.from(result).slice(1);
  }
  return {act, read: (name, ...args) => Array.from(p.run(name, args, 1, ++next))};
}

async function until(check) {
  const deadline = performance.now() + 5000;
  while (!check()) {
    if (performance.now() >= deadline) throw new Error('Client snapshots diverged');
    await wait(2);
  }
}

async function bench(id, zoneSize) {
  const admin = createPeer('author', id);
  await admin.act('build start', id, 1, 32);
  const zones = 32 / zoneSize;
  for (let i = 1; i <= zones; i++) {
    await admin.act('build zone', i, zoneSize);
    await admin.act('build arena', 20, 15, 3, 2);
    for (let m = 1; m <= 40 / zones; m++) {
      await admin.act('build spawn', m, 4, 2, 1, 5);
      await admin.act('build prize', m, 9);
      for (let a = 1; a <= 4; a++) await admin.act('build attr', m, a, 42 + a);
    }
  }
  await admin.act('build instance', 1, 4);
  await admin.act('build arena', 20, 15, 3, 2);
  await admin.act('build shared', 1, 4, 2, 7);
  await admin.act('build team', 2, 4, 2, 7);
  await admin.act('build personal', 3, 4, 2, 7);
  await admin.act('build publish');
  const players = Array.from({length: 32}, (_, i) => createPeer('player' + i, id, 1 + Math.floor(i / 4)));
  await Promise.all(players.map((p, i) => p.act('world enter', id, 1, 1 + Math.floor(i / zoneSize))));
  await until(() => players.every(p => p.read('world info')[2] === 32));
  for (const p of players) {
    assert.equal(p.read('world info')[3], zoneSize);
    assert.equal(p.read('world persistent')[0], 1);
    assert.equal(p.read('world zone')[0], zoneSize);
    assert.equal(p.read('world who', 1)[0], 1);
    assert.equal(p.read('world entity', 1)[4], 1);
    assert.equal(p.read('world attr', 1, 3)[0], 45);
    assert.equal(p.read('world smooth', 1, 0)[0], 1);
  }
  const initial = packets, initialBytes = bytes;
  const started = performance.now();
  const times = [];
  for (let frame = 0; frame < seconds * 5; frame++) {
    await wait(Math.max(0, Math.floor(started + frame * 200 - performance.now())));
    const t = performance.now();
    await Promise.all(players.map(p => p.act('world step', frame % 2 ? -1 : 1, 0)));
    times.push(performance.now() - t);
  }
  await wait(Math.max(1, started + seconds * 1000 - performance.now()));
  const elapsedMs = performance.now() - started;
  const messages = packets - initial, payloadBytes = bytes - initialBytes;
  const steps = seconds * 5 * 32;
  assert(messages >= steps * (zoneSize + 1)); // Heartbeat replies also count.
  for (const p of players) {
    for (let i = 1; i <= zoneSize; i++) {
      const [visible, actor] = p.read('world who', i);
      assert.equal(visible, 1);
      assert.equal(p.read('world entity', actor)[1], 3 + seconds % 2);
    }
    assert.equal(p.read('world who', zoneSize + 1)[0], 0);
  }
  times.sort((x, y) => x - y);
  const teams = await Promise.all(players.map(p => p.act('raid enter', 1)));
  assert.equal(new Set(teams.map(x => x[0])).size, 8);
  await until(() => players.every(p => p.read('raid info')[3] === 4));
  const payouts = [];
  for (let k = 1; k <= 3; k++) {
    const amounts = await Promise.all(players.map(p => p.act('world loot', k)));
    payouts.push(amounts.reduce((n, [v]) => n + v, 0));
  }
  assert.deepEqual(payouts, [7, 56, 224]);
  await Promise.all(players.map(p => p.act('raid leave')));
  await Promise.all(players.map(p => p.act('world leave')));
  const {limited, rejected} = app.metrics();
  assert.equal(limited + rejected, 0);
  console.log(JSON.stringify({
    players: 32, seconds, zoneSize, steps, packets: messages, payloadBytes,
    packetsPerSecond: Math.round(messages * 1000 / elapsedMs),
    bytesPerSecond: Math.round(payloadBytes * 1000 / elapsedMs),
    roundP95Ms: +times[Math.ceil(times.length * .95) - 1].toFixed(3), limited, rejected, payouts,
  }));
  for (const p of clients.splice(0)) p.reset();
}
try {
  app = await startPartyServer(env);
  await bench(752, 32);
  await bench(753, 8);
} finally {
  for (const p of clients) p.reset();
  if (app) await app.close();
  rmSync(root, {recursive: true, force: true});
}
