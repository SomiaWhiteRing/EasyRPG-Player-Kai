import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { test } from 'node:test';
import { runInNewContext } from 'node:vm';

// Exercise the worker's exact implementation without starting WebGL or loading WASM.
const worker = readFileSync(new URL('../resources/emscripten/player-worker.js', import.meta.url), 'utf8');
const endpoint = 'https://relay.test/api/netplay/v1/15/auto/identity/payload.signature/?archive=42';

function fixture(role, mode = 0, count = 4) {
  const sockets = [];
  const timers = new Set();
  class Socket {
    static OPEN = 1;
    readyState = 0;
    bufferedAmount = 0;
    sent = [];
    constructor() { sockets.push(this); }
    connect() { this.readyState = 1; this.onopen?.(); }
    send(text) { assert.equal(this.readyState, 1); this.sent.push(JSON.parse(text)); }
    deliver(body) { this.onmessage?.({data: JSON.stringify(body)}); }
    close() { this.readyState = 3; }
    disconnect() { this.close(); this.onclose?.(); }
  }
  const create = runInNewContext(worker + '\ncreateKaiParty', {
    self: new EventTarget(), WebSocket: Socket, URL, crypto, performance,
    setTimeout: fn => (timers.add(fn), fn), clearTimeout: fn => timers.delete(fn)
  });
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
