// Node.js 24, with ws installed in the supplied archive checkout.
// node tools/netplay-records-load.mjs ../VIPRPG-ZH-Archive [clients=32]
// Uses the real web worker's command path against a temporary loopback
// server. No production credentials, game rendering, or WAN are involved.
import assert from 'node:assert/strict';
import { randomBytes } from 'node:crypto';
import { mkdtempSync, readFileSync, rmSync } from 'node:fs';
import { createRequire } from 'node:module';
import { tmpdir } from 'node:os';
import { join, resolve } from 'node:path';
import { monitorEventLoopDelay } from 'node:perf_hooks';
import { setTimeout as wait } from 'node:timers/promises';
import { pathToFileURL } from 'node:url';
import { runInNewContext } from 'node:vm';

const [archive, count = '32'] = process.argv.slice(2);
const clients = Number(count);
assert(archive && process.argv.length <= 4 && Number.isInteger(clients) && clients >= 1 && clients <= 128,
  'Supply the archive checkout path and an optional 1 to 128 simultaneous users');
const { issuePath, issueAccess, startPartyServer } =
  await import(pathToFileURL(resolve(archive, 'scripts/netplay-party-server.mjs')));
const WebSocket = createRequire(resolve(archive, 'package.json'))('ws');
const source = readFileSync(new URL('../resources/emscripten/player-worker.js', import.meta.url), 'utf8');
const code = source.slice(source.indexOf('function createPartyNetplay('), source.indexOf('function createNetplay('));
let sent = 0, received = 0, sentBytes = 0, receivedBytes = 0;
class MeteredSocket extends WebSocket {
  constructor(url) {
    super(url, { origin: 'http://127.0.0.1:3000' });
    this.on('message', message => {
      received++;
      receivedBytes += message.length;
    });
  }
  send(data) {
    const size = Buffer.byteLength(data);
    assert(size <= 2048);
    sent++;
    sentBytes += size;
    super.send(data);
  }
}
const create = runInNewContext(code + '\ncreateKaiParty', {
  URL, WebSocket: MeteredSocket, performance, setTimeout, clearTimeout, TextEncoder,
});
const dir = mkdtempSync(join(tmpdir(), 'kai-records-'));
const env = {
  KAI_PARTY_SECRET: randomBytes(32).toString('base64'), KAI_PARTY_PORT: '0', KAI_PARTY_DB: join(dir, 'game.db'),
};
const handles = [];
let server;
function client(i, legacy = false) {
  const name = 'actor' + i;
  const path = legacy ? issuePath(env, name, 1, 'play', 0, 1) : issueAccess(env, name, [{ scope: 'records', id: 1 }]);
  const handle = create('http://127.0.0.1:' + server.port + path).v2;
  handles.push(handle);
  let serial = 0;
  async function reply(id) {
    const deadline = performance.now() + 31000;
    let result;
    while (!(result = handle.poll(id))) {
      if (performance.now() >= deadline) throw new Error('Timeout waiting for command ' + id);
      await wait(1);
    }
    return Array.from(result);
  }
  return (op, ...args) => {
    const id = ++serial;
    const result = handle.run(op, args, 0, id);
    return result ? Array.from(result) : reply(id);
  };
}
async function close() {
  for (const handle of handles.splice(0)) handle.reset();
  if (server) await server.close();
  server = null;
}

const samples = 3600;
const lag = monitorEventLoopDelay({ resolution: 1 });
try {
  server = await startPartyServer(env);
  assert.deepEqual(await client(0, true)('rank submit', 2, 8, 55), [-4]);
  const writers = Array.from({ length: clients }, (_, i) => client(i));
  const beforeRecording = sent;
  for (const [i, write] of writers.entries()) {
    assert.deepEqual(write('ghost begin', 10, 1), [1]);
    for (let j = 0; j < samples; j++) {
      assert.deepEqual(write('ghost sample', j * 60, 2147483647 - i, -2147483648 + j, 9), [1]);
    }
    assert.deepEqual(write('ghost sample', 215999, 0, 0, 0), [0]);
  }
  assert.equal(beforeRecording, sent);
  lag.enable();
  const start = performance.now();
  const ids = await Promise.all(writers.map(async (write, i) => {
    const [record, note, score] = await Promise.all([
      write('ghost publish'), write('notes post', 11, 1, 1, i, 1), write('rank submit', 3, 1, 20 + i),
    ]);
    assert.equal(record[0], 1);
    assert.equal(note[0], 1);
    assert.equal(score[0], 1);
    return record[1];
  }));
  assert.equal(new Set(ids).size, clients);
  const uploadMs = Math.round(performance.now() - start);
  const upload = server.metrics();
  assert.equal(upload.limited + upload.rejected, 0);
  await close();
  server = await startPartyServer(env);
  const readers = Array.from({ length: clients }, (_, i) => client(i));
  const restart = performance.now();
  await Promise.all(readers.map(async (read, i) => {
    const [record, note, score] = await Promise.all([
      read('ghost load', 10, 1, ids[i]), read('notes read', 11, 1, 0), read('rank mine', 3, 1),
    ]);
    assert.deepEqual(record, [1, 215940]);
    assert.equal(note[0], 1);
    assert.equal(note[2], 1);
    assert.deepEqual(score, [1, 1, 20 + i, clients - i]);
    const [status, author, word] = await read('notes words', 11, 1, note[1]);
    assert(status === 1 && author >= 0 && author < clients && word === 1);
    // A failed download must not replace a valid playback cache.
    assert.deepEqual(await read('ghost load', 10, 2, ids[i]), [-1]);
  }));
  const downloadMs = Math.round(performance.now() - restart);
  const download = server.metrics();
  lag.disable();
  assert.equal(download.limited + download.rejected, 0);
  const beforePlayback = sent;
  for (const [i, read] of readers.entries()) {
    for (let j = 0; j < samples; j++) {
      assert.deepEqual(read('ghost point', j * 60 + (j < samples - 1 ? 59 : 0)),
        [1, j * 60, 2147483647 - i, -2147483648 + j, 9]);
    }
    assert.deepEqual(read('ghost point', 215950), [0, 0, 0, 0, 0]);
    assert.deepEqual(read('ghost clear'), [1]);
  }
  assert.equal(beforePlayback, sent);
  console.log(JSON.stringify({
    clients, samples, uploadMs, downloadMs, sent, sentBytes, received, receivedBytes,
    eventLoopP95Ms: lag.percentile(95) / 1e6, localPoints: samples * clients, playbackPackets: sent - beforePlayback,
    limited: upload.limited + download.limited,
  }));
} finally {
  lag.disable();
  await close();
  rmSync(dir, { recursive: true, force: true });
}
