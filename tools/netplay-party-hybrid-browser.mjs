// Run with Node 24, ws 8 and Playwright installed in the working directory:
// node path/to/Kai/tools/netplay-party-hybrid-browser.mjs path/to/VIPRPG-ZH-Archive
// CHROMIUM_PATH is optional. All TCP/UDP sockets in the harness are loopback only.
import assert from 'node:assert/strict';
import {createSocket} from 'node:dgram';
import {readFileSync} from 'node:fs';
import {createServer} from 'node:http';
import {createRequire} from 'node:module';
import {resolve} from 'node:path';
import {setTimeout as wait} from 'node:timers/promises';
import {pathToFileURL} from 'node:url';

const require = createRequire(resolve('package.json'));
const {WebSocketServer} = require('ws');
const {chromium} = require('playwright');
if (!process.argv[2]) throw new Error('Pass the Archive checkout directory');
const {PartyPool} = await import(pathToFileURL(resolve(process.argv[2], 'scripts/netplay-party.mjs')));
const read = file => readFileSync(new URL('../resources/emscripten/' + file, import.meta.url), 'utf8');
const source = read('player-worker.js'), host = read('player-host.js');
const worker = source.slice(source.indexOf('function createPartyNetplay('), source.indexOf('function createNetplay('));
const begin = host.indexOf('  function connectNetplayRtc(');
const bridge = host.slice(begin, host.indexOf('  worker.onmessage = async', begin));
assert.ok(worker.startsWith('function createPartyNetplay(') && bridge.includes('new RTCPeerConnection'));

// The host's actual RTC bridge uses a local STUN binding server for this
// fixture, to gather a loopback candidate even on a host without a LAN.
const stun = createSocket('udp4');
stun.on('message', (request, peer) => {
  if (peer.address !== '127.0.0.1' || request.length < 20 || request.readUInt16BE(0) !== 1 ||
      request.readUInt32BE(4) !== 0x2112a442) return;
  const response = Buffer.alloc(32);
  response.writeUInt16BE(0x0101, 0);
  response.writeUInt16BE(12, 2);
  request.copy(response, 4, 4, 20);
  response.writeUInt16BE(0x0020, 20); // XOR-MAPPED-ADDRESS
  response.writeUInt16BE(8, 22);
  response.writeUInt16BE(1, 24);
  response.writeUInt16BE(peer.port ^ 0x2112, 26);
  response.writeUInt32BE(0x7f000001 ^ 0x2112a442, 28);
  stun.send(response, peer.port, peer.address);
});

const server = createServer((req, res) => {
  if (req.url === '/worker.js') {
    res.setHeader('Content-Type', 'text/javascript');
    return res.end(worker + `
      const party = createPartyNetplay(location.origin + '/api/netplay/v1/7/', true);
      const hints = [], frames = [];
      setInterval(() => {
        for (let v; v = party.takeFrame(512);) (v[0] < 0 ? hints : frames).push(v);
      }, 2);
      onmessage = ({data: [op, ...args]}) => {
        let data;
        if (op === 'status') {
          data = Object.fromEntries(['count', 'phase', 'host', 'self', 'direct', 'via_rtc', 'result']
            .map(k => [k, party.get(k)]));
          data.ready = [1, 2, 3, 4].every(i => party.isReady(i));
          data.size = frames.length;
        } else if (op === 'read') data = {hints, frames};
        else data = party[op](...args);
        postMessage({type: 'reply', data});
      };
    `);
  }
  res.setHeader('Content-Type', 'text/html');
  res.end(`<html><body><script>
    ${bridge}
    const sessions = [];
    window.RTCPeerConnection = class extends window.RTCPeerConnection {
      constructor(args) {
        super({...args, iceServers: [{urls: 'stun:127.0.0.1:${stun.address().port}'}]});
        sessions.push(this);
      }
    };
    const worker = new Worker('/worker.js'), calls = [];
    worker.onerror = e => { throw Error(e.message); };
    worker.onmessage = ({data}) => {
      if (data.type === 'netplay-rtc') connectNetplayRtc(data, () => {});
      else if (data.type === 'reply') calls.shift()(data.data);
    };
    function ask(args) { return new Promise(resolve => { calls.push(resolve); worker.postMessage(args); }); }
  </script></body></html>`);
});
const pool = new PartyPool();
const wss = new WebSocketServer({server});
let next = 0;
wss.on('connection', (client, req) => {
  if (req.headers.origin !== 'http://127.0.0.1:' + server.address().port ||
      !req.url.startsWith('/api/netplay/v1/7/438?')) return client.close();
  const send = client.send.bind(client);
  client.send = data => setTimeout(() => {
    if (client.readyState === 1) send(data);
  }, 38); // Simulate the same one-way relay delay for every packet.
  pool.connect(438, client, 'seat-' + (++next));
});

let browser;
try {
  await new Promise(done => stun.bind(0, '127.0.0.1', done));
  await new Promise(done => server.listen(0, '127.0.0.1', done));
  browser = await chromium.launch({executablePath: process.env.CHROMIUM_PATH, args: [
    '--allow-loopback-in-peer-connection', '--disable-background-timer-throttling', '--disable-renderer-backgrounding',
  ]});
  const pages = [], errors = [];
  const call = (page, ...args) => page.evaluate(args => Promise.race([
    ask(args), new Promise((_, reject) => setTimeout(() => reject(Error('Worker timeout')), 6000))
  ]), args);
  const all = (...args) => Promise.all(pages.map(page => call(page, ...args)));
  async function until(condition) {
    const deadline = performance.now() + 10000;
    for (;;) {
      const rows = await all('status');
      if (condition(rows)) return rows;
      if (performance.now() > deadline) throw Error('Timeout: ' + JSON.stringify(rows));
      await wait(30);
    }
  }
  for (const policy of [1, 1, 2, 0]) {
    const page = await browser.newPage();
    pages.push(page);
    page.on('pageerror', e => errors.push(e.message));
    await page.goto('http://127.0.0.1:' + server.address().port);
    await call(page, 'hybrid', policy);
    await call(page, 'open', 438, 0, 1, 4, 4, 0, 1);
  }
  await until(rows => rows.every(p => p.count === 4));
  await all('ready', 1);
  const seats = await until(rows => rows.every(p => p.ready));
  await call(pages[seats.findIndex(p => p.host)], 'launch');
  await until(rows => rows.every(p => p.phase === 3));
  await all('loaded', 101);
  await until(rows => rows.every(p => p.phase === 4));
  const selected = counts => until(rows => rows.every((p, i) => p.direct === counts[i]));
  await selected([2, 2, 2, 0]);
  const closeLinks = page => page.evaluate(() => sessions.forEach(pc => pc.close()));
  const input = (frame, seat) => (frame * 13 + Math.abs(seat)) % 256;
  for (let frame = 0; frame < 72; frame++) {
    if (frame === 24) {
      await closeLinks(pages[0]);
      await selected([0, 1, 1, 0]);
    }
    if (frame === 48) {
      await Promise.all(pages.map(closeLinks));
      await selected([0, 0, 0, 0]);
    }
    await Promise.all(pages.map((page, i) => call(page, 'input', frame, input(frame, seats[i].self))));
    await wait(16);
  }
  const done = await until(rows => rows.every(p => p.size === 288));
  for (const [i, {hints, frames}] of (await all('read')).entries()) {
    assert.equal(hints.length > 0, i < 3);
    assert.ok(done[i].via_rtc >= hints.length);
    for (const [seat, f, keys] of hints) assert.ok(seat < 0 && keys === input(f, seat));
    for (const [seat, f, keys] of frames) assert.ok(seat > 0 && keys === input(f, seat));
    assert.equal(new Set(frames.map(([s, f]) => s + '/' + f)).size, 288);
  }
  await all('finish', 71, 3);
  const result = await until(rows => rows.every(p => p.phase === 5 && p.result === 3));
  assert.deepEqual(result.map(p => p.direct), [2, 2, 2, 0]);
  assert.deepEqual(result.map(p => p.via_rtc), done.map(p => p.via_rtc));
  await all('close');
  assert.deepEqual(errors, []);
  console.log('4 players, 72 frames, partial and complete RTC fallback passed, hints:', done.map(p => p.via_rtc));
} finally {
  await browser?.close();
  for (const client of wss.clients) client.terminate();
  wss.close();
  server.close();
  stun.close();
}
