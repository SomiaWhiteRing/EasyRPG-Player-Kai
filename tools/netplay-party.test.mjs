import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { test } from 'node:test';
import { runInNewContext } from 'node:vm';

// Exercise the worker's exact implementation without starting WebGL or loading WASM.
const worker = readFileSync(new URL('../resources/emscripten/player-worker.js', import.meta.url), 'utf8');
const source = worker.slice(worker.indexOf('function createPartyNetplay('), worker.indexOf('function createNetplay('));
assert.match(source, /^function createPartyNetplay\(/);
const endpoint = 'https://relay.test/api/netplay/v1/15/auto/identity/payload.signature/?archive=42';
function runtime() {
  const sockets = [];
  const timers = new Set();
  class Socket {
    static OPEN = 1;
    readyState = 0;
    bufferedAmount = 0;
    sent = [];
    constructor(url) {
      this.url = new URL(url);
      sockets.push(this);
    }
    connect() { this.readyState = 1; this.onopen?.(); }
    send(text) { assert.equal(this.readyState, 1); this.sent.push(JSON.parse(text)); }
    deliver(body) { this.onmessage?.({data: JSON.stringify(body)}); }
    close() { this.readyState = 3; }
    disconnect() { this.close(); this.onclose?.(); }
  }
  const create = runInNewContext(source + '\ncreatePartyNetplay', {
    WebSocket: Socket, URL, crypto, performance,
    setTimeout: fn => (timers.add(fn), fn), clearTimeout: fn => timers.delete(fn)
  });
  return {create, sockets, timers};
}

function fixture(role = 0, mode = 0, count = 4) {
  const {create, sockets, timers} = runtime();
  const party = create(endpoint);
  party.open(1204, 0, mode, 3, 0, role, 1);
  const socket = sockets[0];
  socket.connect();
  const status = (phase, extra = {}) => ({
    op: 'room', phase, count, self: role ? 0 : 1, host: role ? 0 : 1, mode,
    match: 707, seed: 337, token: 'token-test', ready: [1, 0], ...extra,
  });
  if (!role) socket.deliver(status(2));
  function start() {
    socket.deliver(status(3));
    party.loaded(55);
    assert.deepEqual(socket.sent.at(-1), {op: 'loaded', map: 55, match: 707});
    socket.deliver(status(4));
    assert.equal(party.get('phase'), 4);
  }
  return {party, socket, sockets, status, start, timers};
}

test('party URL retains signed identity and archive, never seats via the paired handshake', () => {
  const {party, socket, timers} = fixture();
  assert.equal(party.get('available'), 1);
  assert.equal(socket.url.protocol, 'wss:');
  assert.equal(socket.url.pathname, '/api/netplay/v1/15/auto/identity/payload.signature/1204');
  assert.equal(socket.url.searchParams.get('archive'), '42');
  assert.equal(socket.url.searchParams.get('kaiParty'), '1');
  assert.equal(socket.url.searchParams.get('roomAccess'), '1');
  assert.deepEqual(socket.sent[0], {op: 'join', kind: 0, mode: 0, min: 3, max: 0, role: 0, rules: 1, flow: 1, batch: 1});
  assert.equal(party.get('phase'), 2);
  assert.equal(party.isReady(1), 1);
  assert.equal(party.isReady(2), 0);
  party.ready(1);
  party.launch();
  assert.deepEqual(socket.sent.slice(-2), [{op: 'ready', value: 1}, {op: 'launch'}]);
  party.close();
  assert.deepEqual(socket.sent.at(-1), {op: 'leave'});
  assert.equal(timers.size, 0);
  assert.equal(party.get('phase'), 0);
});

test('invalid endpoints and room ranges produce no connection', () => {
  const {create, sockets} = runtime();
  for (const url of [null, 'file:///unused', 'wrong']) assert.equal(create(url), undefined);
  const party = create(endpoint);
  for (const id of [0, -1, 1000000, 2.5]) {
    party.open(id, 1, 1, 3, 0, 0, 0);
    assert.equal(party.get('error'), 5);
  }
  assert.equal(sockets.length, 0);
});

test('ahead columns never hide lagging seats, echoes are consumed exactly once, reset clears buffers', () => {
  const {party, socket, status, start} = fixture(0, 1, 3);
  start();
  party.input(0, 255);
  party.input(1, 0);
  const input = (seat, frame, keys, match = 707) => socket.deliver({op: 'input', match, seat, frame, keys});
  input(1, 0, 255);
  input(1, 1, 0);
  input(3, 0, 45);
  input(2, 0, 211, 55);
  input(2, 0, 128);
  input(2, 0, 128);
  const row = [];
  for (let sample; sample = party.takeFrame(0);) row.push(Array.from(sample));
  assert.deepEqual(row, [[1, 0, 255], [3, 0, 45], [2, 0, 128]]);
  assert.equal(party.takeFrame(0), null);
  assert.deepEqual(Array.from(party.takeFrame(1)), [1, 1, 0]);
  party.finish(0, 19);
  socket.deliver(status(5, {result: 19}));
  assert.equal(party.get('result'), 19);
  party.reset();
  socket.deliver(status(2));
  start();
  assert.equal(party.takeFrame(0), null);
  assert.equal(party.input(0, 5), true);
});

test('rollback batches correct earlier gaps before taking newer input, including duplicate echoes', () => {
  const {party, socket, start} = fixture(0, 1, 3);
  assert.equal(socket.sent[0].batch, 1);
  start();
  party.input(0, 3);
  party.input(1, 4);
  const deliver = inputs => socket.deliver({op: 'inputs', match: 707, inputs});
  deliver([[1, 0, 3], [1, 1, 4]]);
  assert.deepEqual([...party.takeFrame(1)], [1, 0, 3]);
  deliver([[3, 0, 9], [3, 1, 0], [2, 0, 7], [1, 1, 4]]);
  const samples = [];
  for (let item; item = party.takeFrame(1);) samples.push([...item]);
  assert.deepEqual(samples, [[3, 0, 9], [2, 0, 7], [1, 1, 4], [3, 1, 0]]);
  deliver([[2, 1, 255]]);
  assert.deepEqual([...party.takeFrame(1)], [2, 1, 255]);
  assert.equal(party.get('phase'), 4);
  party.close();
});

test('malformed, oversized or unnegotiated rollback batches cannot populate the input queue', () => {
  for (const [mode, inputs] of [[1, []], [1, Array(17).fill([2, 0, 3])],
    [1, [[2, 0, 1], [3, 0]]], [1, [[2, 0, 256]]], [0, [[2, 0, 1]]]]) {
    const {party, socket, start} = fixture(0, mode, 3);
    start();
    socket.deliver({op: 'inputs', match: 707, inputs});
    assert.equal(party.get('error'), 5);
    assert.equal(party.takeFrame(0), null);
  }
});

test('recovery requests the first incomplete row, sends only missing local inputs and ignores superseded socket callbacks', () => {
  const {party, socket, sockets, status, start, timers} = fixture(0, 1, 3);
  start();
  party.input(0, 1);
  party.input(1, 2);
  socket.deliver({op: 'frames', match: 707, start: 0, frames: [[1, 30, 40]]});
  socket.deliver({op: 'input', seat: 2, frame: 1, keys: 31, match: 707});
  socket.disconnect();
  assert.equal(party.get('recovering'), 1);
  party.input(2, 3);
  party.finish(2, 99);
  const retry = [...timers][0];
  timers.delete(retry);
  retry();
  const replacement = sockets[1];
  replacement.connect();
  assert.deepEqual(replacement.sent[0], {op: 'resume', match: 707, token: 'token-test', frame: 1});
  socket.deliver({op: 'error', error: 7, fatal: 1});
  replacement.deliver(status(4));
  replacement.deliver({op:'frames', match: 707, start: 1, frames: [[2, 31, 41]]});
  replacement.deliver({op:'resumed', next: 2});
  assert.equal(party.get('recovering'), 0);
  assert.deepEqual(replacement.sent.slice(1), [
    {op: 'input', match: 707, frame: 2, keys: 3},
    {op: 'finish', match: 707, frame: 2, value: 99},
  ]);
  const samples = [];
  for (let item; item = party.takeFrame(2);) samples.push(Array.from(item));
  assert.equal(samples.length, 6);
  assert.equal(samples.filter(([seat, frame]) => seat === 2 && frame === 1).length, 1);
});

test('spectators and replay readers page large matches, keep local phase 4 until the terminal tick', () => {
  for (const role of [1, 2]) {
    const {party, socket, start, status} = fixture(role);
    start();
    assert.deepEqual(socket.sent.at(-1), {op: 'pull', frame: 0, match: 707});
    assert.equal(party.input(0, 255), false);
    socket.deliver({op: 'frames', start: 0, match: 707, frames: Array(128).fill([1,2,3,4])});
    assert.equal(socket.sent.length, 3);
    for (let i = 0; i < 384; i++) assert.ok(party.takeFrame(Math.floor(i / 4)));
    assert.deepEqual(socket.sent.at(-1), {op: 'pull', frame: 128, match: 707});
    socket.deliver({op: 'frames', start: 128, match: 707, frames: [[4,3,2,1]], live: 1});
    socket.deliver(status(5, {result: 41}));
    assert.equal(party.get('phase'), 4);
    assert.equal(party.get('result'), 0);
    socket.disconnect();
    for (let i = 0; i < 132; i++) assert.ok(party.takeFrame(128));
    assert.equal(party.takeFrame(129), null);
    party.finish(128, 41);
    assert.equal(party.get('phase'), 5);
    assert.equal(party.get('result'), 41);
    assert.equal(socket.sent.length, 4);
  }
});

test('zone changes clear old poses, CAS conflicts expose authoritative values, room messages are FIFO', () => {
  const {party, socket} = fixture(0, 2, 3);
  party.send(0, -66);
  socket.deliver({op:'message', from: 3, value: -66});
  socket.deliver({op:'message', from: 1, value: 0});
  assert.deepEqual(Array.from(party.takeMessage()), [3, -66]);
  assert.deepEqual(Array.from(party.takeMessage()), [1, 0]);
  assert.equal(party.takeMessage(), null);
  party.zone(12);
  party.pose(8, 9, 2);
  const pose = {op:'pose', seat: 2, x: 8, y: 9, dir: 2};
  socket.deliver(pose);
  assert.deepEqual(Array.from(party.getPose(2)), [8, 9, 2]);
  socket.deliver({op:'gone', seat: 2});
  assert.equal(party.getPose(2), null);
  socket.deliver(pose);
  party.zone(13);
  assert.equal(party.getPose(2), null);
  socket.deliver({op:'shared', key: 5, value: 125});
  party.cas(5, 2, 80);
  assert.equal(party.get('casStatus'), 0);
  socket.deliver({op:'cas', key: 5, status: -1, value: 125});
  assert.equal(party.get('casStatus'), -1);
  assert.equal(party.shared(5), 125);
  party.close();
  assert.equal(party.shared(5), 0);
});

test('fatal refusal and stale input are bounded without opening a legacy connection', () => {
  const {party, socket, sockets} = fixture();
  socket.deliver({op:'error', error:3, fatal:1});
  socket.disconnect();
  assert.equal(party.get('phase'), -1);
  assert.equal(party.get('error'), 3);
  assert.equal(sockets.length, 1);
  const bad = fixture();
  bad.start();
  bad.socket.deliver({op:'input', match:707, seat:1, frame:512, keys:0});
  assert.equal(bad.party.get('phase'), -1);
});

test('a viewer rejects a matching score reported at a different terminal frame', () => {
  const {party, socket, start, status} = fixture(2);
  start();
  socket.deliver({op: 'frames', start: 0, match: 707, frames: [[1,2,3,4],[0,0,0,0]], live: 1});
  socket.deliver(status(5, {result: 41, endFrame: 1}));
  assert.equal(party.get('endFrame'), 1);
  party.finish(0, 41);
  assert.equal(party.get('phase'), -1);
  assert.equal(party.get('error'), 8);
});

test('failed simulation releases the seat and exposes an error until closed', () => {
  const {party, socket, start} = fixture();
  start();
  party.abort(8);
  assert.equal(party.get('phase'), -1);
  assert.equal(party.get('error'), 8);
  assert.deepEqual(socket.sent.at(-1), {op: 'leave'});
  party.close();
  assert.equal(party.get('phase'), 0);
});

test('viewer stopping before later pages never waits indefinitely for the result', () => {
  const {party, socket, start, status} = fixture(1);
  start();
  party.finish(0, 41);
  socket.deliver(status(4, {endFrame: 453}));
  assert.equal(party.get('phase'), -1);
  assert.equal(party.get('error'), 8);
});

test('world updates are scoped, old replies cannot complete a newer command and events are FIFO', () => {
  const {party, socket, status} = fixture(0, 2);
  assert.equal(socket.sent[0].ext, 1);
  assert.equal(party.get('world'), 0);
  assert.equal(party.command('post', [1,2,3]), false);
  assert.equal(party.get('status'), -3);
  socket.deliver(status(2, {world:1, archive:1, persistent:1, team:7}));
  assert.equal(party.get('team'), 7);
  party.command('hero', [5,6]);
  party.command('step', [1,0]);
  socket.deliver({op:'reply', serial:1, status:1, values:[5,6]});
  assert.equal(party.get('status'), 0);
  socket.deliver({op:'reply', serial:2, status:1, values:[6,6]});
  assert.deepEqual([...party.query('answer')], [6,6]);
  party.zone(3);
  const update = (name, values, epoch=1) => socket.deliver({op:'update', name, values, epoch});
  update('entity', [5,1,3,6,9,1]);
  update('attr', [5,2,36]);
  assert.deepEqual([...party.query('smooth',5,0)], [16,48,6,1]);
  assert.deepEqual([...party.query('get_attr',5,2)], [36]);
  update('entity', [5,2,3,6,8,2]);
  assert.deepEqual([...party.query('entity',5)], [2,3,6,8,2]);
  update('event', [1,1,2,11,9,1]);
  update('event', [2,2,2,12,10,1]);
  assert.deepEqual([...party.query('event')], [1,1,2,11,9,1]);
  assert.deepEqual([...party.query('event')], [2,2,2,12,10,1]);
  assert.equal(party.query('event').length, 0);
  party.command('hit', [5]);
  party.zone(4);
  socket.deliver({op:'reply', serial:3, status:1, values:[5,6]});
  assert.equal(party.get('status'), -7);
  assert.equal(party.query('answer').length, 0);
  update('entity', [5,3,3,6,9,3]);
  assert.equal(party.query('entity',5).length, 0);
  assert.equal(party.query('get_attr',5,2)[0], 0);
  update('clock', [1,8,2], 2);
  assert.deepEqual([...party.query('clock',1)], [8,2]);
  party.close();
  assert.equal(party.query('clock',1).length, 0);
  assert.equal(party.get('status'), -9);
});

test('roster changes reindex every avatar while preserving monsters, attributes and clocks', () => {
  const {party, socket, status} = fixture(0, 2, 3);
  assert.equal(socket.sent[0].rosterDelta, 1);
  assert.equal(socket.sent[0].zoneBatch, 1);
  socket.deliver(status(2, {world:1, roster:5, removed:0}));
  const part = {op:'snapshot', epoch:0, version:5, seq:1, total:2};
  socket.deliver({...part, page:0, rows:[[0,1,5,4,2,7,8],[1,1,8,22],[2,1,28,4]]});
  assert.equal(party.query('entity',1).length, 0);
  socket.deliver({...part, page:1, rows:[[0,-3,2,1,4,1,2],[0,-2,3,4,2,1,1],[3,15]]});
  assert.equal(party.get('wallet'), 15);
  socket.deliver({op:'poses', rows:[[1,5,3,4],[2,7,4,2]]});
  assert.equal(party.getPose(1), null);
  assert.deepEqual([...party.getPose(2)], [7,4,2]);
  socket.deliver(status(2, {world:1, count:2, roster:6, removed:2}));
  assert.deepEqual([...party.query('entity',-2)], [2,1,4,1,2]);
  assert.equal(party.query('entity',-3).length, 0);
  assert.equal(party.getPose(2), null);
  assert.deepEqual([...party.query('get_attr',1,8)], [22]);
  assert.deepEqual([...party.query('clock',1)], [28,4]);
  socket.deliver({op:'update', epoch:0, seq:2, name:'entity', values:[-2,4,4,2,1,3]});
  assert.deepEqual([...party.query('entity',-2)], [4,4,2,1,3]);
});

test('a missing roster or snapshot page requests one repair and times out safely', () => {
  const {party, socket, status, timers} = fixture(0, 2);
  const baseline = {world:1, roster:1, removed:0};
  socket.deliver(status(2, baseline));
  const part = {op:'snapshot', epoch:0, version:1, seq:1, total:1, page:0, rows:[[2,1,28,4]]};
  socket.deliver(part);
  socket.deliver({...part, version:3, seq:2});
  assert.deepEqual(socket.sent.at(-1), {op:'resync', epoch:0});
  socket.deliver(status(2, {...baseline, roster:3, repair:1}));
  socket.deliver({...part, version:3, seq:3, rows:[[2,1,35,5]]});
  assert.deepEqual([...party.query('clock',1)], [35,5]);
  socket.deliver({op:'update',epoch:0,seq:4,name:'clock',values:[1,42,6]});
  assert.deepEqual([...party.query('clock',1)], [42,6]);
  socket.deliver({...part, version:3, seq:5, total:2});
  assert.deepEqual([...party.query('clock',1)], [42,6]);
  [...timers].at(-1)();
  assert.equal(socket.sent.filter(p => p.op === 'resync').length, 2);
  socket.deliver(status(2, {...baseline, roster:3, repair:1}));
  socket.deliver({...part, version:3, seq:6, total:2});
  [...timers].at(-1)();
  assert.equal(party.get('error'), 9);
  assert.equal(party.get('phase'), -1);
});

test('acknowledge the relay delivery marker without waiting for the game frame', () => {
  const {socket} = fixture(0, 2);
  assert.equal(socket.sent[0].flow, 1);
  socket.deliver({op:'drain',id:11});
  assert.deepEqual(socket.sent.at(-1), {op:'ack',id:11});
});
