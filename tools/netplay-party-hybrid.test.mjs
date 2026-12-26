import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {test} from 'node:test';
import {runInNewContext} from 'node:vm';

const worker = readFileSync(new URL('../resources/emscripten/player-worker.js', import.meta.url), 'utf8');
const source = worker.slice(worker.indexOf('function createPartyNetplay('), worker.indexOf('function createNetplay('));

function fixture(policy = 1, mode = 1, role = 0, capable = true) {
  const timers = new Map(), messages = [], output = [], links = [];
  let now = 0, socket;
  class Socket {
    static OPEN = 1;
    readyState = 1;
    bufferedAmount = 0;
    constructor() { socket = this; }
    close() { this.readyState = 3; }
    send(value) { messages.push(JSON.parse(value)); }
  }
  class Channel {
    port1 = {postMessage: msg => output.push(msg), close() {}};
    port2 = {};
    constructor() { links.push(this.port1); }
  }
  const create = runInNewContext(source + '\ncreatePartyNetplay', {
    WebSocket: Socket, MessageChannel: Channel, URL, TextEncoder, postMessage() {}, performance: {now: () => now},
    setTimeout(f, ms) { timers.set(f, now + ms); return f; }, clearTimeout(f) { timers.delete(f); }
  });
  const party = create('https://relay.test/game/', capable);
  const relay = packet => socket.onmessage({data: JSON.stringify(packet)});
  const rtc = packet => links[0].onmessage({data: packet});
  const lookup = key => party.get(key);
  const tick = ms => {
    now += ms;
    for (const [f, at] of [...timers]) if (at <= now && timers.delete(f)) f();
  };
  const open = () => {
    party.open(438, 0, mode, 3, 0, role, 1);
    socket.onopen();
    return messages.at(-1);
  };
  const data = (kind, seq, keys = 0, match = 11) => {
    const view = new DataView(new ArrayBuffer(12));
    view.setUint8(0, kind);
    view.setUint8(1, keys);
    view.setUint32(4, match);
    view.setUint32(8, seq);
    rtc({type: 'data', data: view.buffer});
  };
  const status = {op: 'room', match: 11, seed: 222, self: 1, count: 3, mode, ready: [1, 1, 1]};
  const start = () => {
    relay({...status, phase: 3});
    relay({op: 'route', kind: 'peers', match: 11, seats: [2]});
    relay({...status, phase: 4, token: 'test'});
    rtc({type: 'open'});
  };
  const sample = (seq, faster = true) => {
    const pong = {op: 'route', kind: 'pong', from: 2, match: 11, seq};
    assert.equal(messages.at(-1).seq, seq);
    tick(5);
    if (faster) data(2, seq); else relay(pong);
    tick(25);
    if (faster) relay(pong); else data(2, seq);
  };
  party.hybrid(policy);
  const join = open();
  return {party, tick, relay, rtc, data, start, sample, join, open, lookup, output, messages, timers};
}

test('only a consenting player using Web rollback offers direct links, once per open', () => {
  for (const args of [[0], [3], [1, 0], [1, 2], [1, 1, 1], [1, 1, 2], [1, 1, 0, false]]) {
    const f = fixture(...args);
    assert.equal(f.join.hybrid, undefined);
    f.party.close();
  }
  const f = fixture();
  assert.equal(f.join.hybrid, 1);
  f.party.close();
  assert.equal(f.open().hybrid, undefined);
  f.party.close();
  f.party.hybrid(1);
  f.party.close();
  assert.equal(f.open().hybrid, undefined);
  f.party.close();
});

test('signal limit counts the full UTF-8 packet and retires only the oversized path', () => {
  const f = fixture();
  f.start();
  const value = {description: {type: 'offer', sdp: 'm=application 9\r\n' + '界'.repeat(580)}};
  const packet = {op: 'route', match: 11, to: 2, kind: 'signal', value};
  value.description.sdp += 'x'.repeat(2048 - Buffer.byteLength(JSON.stringify(packet)));
  f.rtc({type: 'signal', value});
  assert.deepEqual(f.messages.at(-1), packet);
  assert.equal(Buffer.byteLength(JSON.stringify(f.messages.at(-1))), 2048);
  const before = f.messages.length;
  value.description.sdp += 'x';
  assert.ok(JSON.stringify(packet).length < 2048);
  f.rtc({type: 'signal', value});
  assert.equal(f.messages.length, before);
  assert.equal(f.output.at(-1).type, 'close');
  assert.equal(f.lookup('phase'), 4);
  assert.ok(f.party.input(0, 54));
  assert.deepEqual(f.messages.at(-1), {op: 'input', match: 11, frame: 0, keys: 54});
  f.party.close();
});

test('compare both paths, change on slowdown, fall back on missing direct pong', () => {
  for (const policy of [1, 2]) {
    const f = fixture(policy);
    f.start();
    f.sample(1);
    assert.equal(f.lookup('direct'), 0);
    f.tick(150);
    f.sample(2);
    assert.equal(f.lookup('direct'), 1);
    assert.ok(f.party.input(0, 78));
    const early = new DataView(f.output.at(-1).data);
    assert.equal(early.getUint8(0), 3);
    assert.equal(early.getUint8(1), 78);
    assert.deepEqual(f.messages.at(-1), {op: 'input', match: 11, frame: 0, keys: 78});
    f.tick(150);
    f.sample(3, false);
    assert.equal(f.lookup('direct'), policy === 1 ? 0 : 1);
    f.tick(1800);
    f.tick(1200);
    assert.equal(f.lookup('direct'), 0);
    f.party.close();
    assert.equal(f.timers.size, 0);
  }
});

test('only the sender seat can hint, only the relay can confirm, disagreement retires the link', () => {
  const f = fixture();
  f.start();
  f.data(3, 0, 42, 99); // different match
  f.data(3, 2000, 42); // too far ahead
  assert.equal(f.party.takeFrame(7), null);
  f.data(3, 0, 17);
  f.data(3, 0, 58);
  assert.deepEqual([...f.party.takeFrame(0)], [-2, 0, 17]);
  assert.equal(f.lookup('via_rtc'), 1);
  assert.equal(f.party.takeFrame(0), null);
  f.relay({op: 'input', match: 11, frame: 0, keys: 58, seat: 2});
  assert.deepEqual([...f.party.takeFrame(0)], [2, 0, 58]);
  assert.equal(f.output.at(-1).type, 'close');
  f.data(3, 1, 44);
  assert.equal(f.party.takeFrame(1), null);
  assert.equal(f.lookup('phase'), 4);
  f.party.close();
});
