// node tools/netplay-domains-test.mjs ../VIPRPG-ZH-Archive
// Real Worker entry points and signed local WS. No changes to the site's data.
import assert from 'node:assert/strict';
import {randomBytes} from 'node:crypto';
import {mkdtempSync, readFileSync, rmSync} from 'node:fs';
import {createRequire} from 'node:module';
import {tmpdir} from 'node:os';
import {join, resolve} from 'node:path';
import {setTimeout as delay} from 'node:timers/promises';
import {pathToFileURL} from 'node:url';
import {runInNewContext} from 'node:vm';

const archive = resolve(process.argv[2]);
const {issueAccess, startPartyServer} = await import(pathToFileURL(join(archive,'scripts/netplay-party-server.mjs')));
const {WebSocket} = createRequire(join(archive,'package.json'))('ws');
const dir = mkdtempSync(join(tmpdir(),'netplay-domains-'));
const env = {KAI_PARTY_DB:join(dir,'game.sqlite'), KAI_PARTY_PORT:0, KAI_PARTY_SECRET:randomBytes(32).toString('hex')};
const worker = readFileSync(new URL('../resources/emscripten/player-worker.js',import.meta.url),'utf8');
const code = worker.slice(worker.indexOf('function createPartyNetplay('),worker.indexOf('function createPartyRoutes('));
const active = [];
let serial = 0, app;
const until = async fn => {
  const end = performance.now() + 5000;
  while (!fn()) {
    if (performance.now() > end) throw Error('Waiting for other player');
    await delay(2);
  }
};
function player(i) {
  const sockets = new Map();
  const create = runInNewContext(code + '\ncreateKaiParty', {URL,performance,setTimeout,clearTimeout,
    WebSocket:class extends WebSocket {
      constructor(url) {
        super(url,{origin:'http://127.0.0.1:3000'});
        sockets.set(new URL(url).searchParams.get('kaiDomain'), this);
      }
      emit(name, ...args) {
        if (name === 'message' && this.interrupt && JSON.parse(args[0]).op === 'answer') {
          this.interrupt = false;
          this.terminate();
          return true;
        }
        return super.emit(name,...args);
      }
    }});
  const targets = ['map','table','lock','roll'].map(scope => ({scope,id:7,rules:1}));
  targets.push({scope:'records',id:1});
  const api = create('http://127.0.0.1:' + app.port + issueAccess(env,'u'+i,targets));
  active.push(api);
  const read = (name,...args) => Array.from(api.v2.run(name,args,1,++serial));
  async function call(name,...args) {
    const id = ++serial;
    let result = api.v2.run(name,args,1,id);
    if (result === null) await until(() => (result=api.v2.poll(id)) !== null);
    return Array.from(result);
  }
  const ok = async (name,...args) => {
    const result = await call(name,...args);
    assert.equal(result[0],1,name+' '+result);
    return result.slice(1);
  };
  return {read,call,ok,sockets,api};
}

try {
  app = await startPartyServer(env);
  const all = Array.from({length:32},(_,i) => player(i));
  const [a,b,c,d,e] = all;
  const seated = [a,b,c,d];
  for (const p of seated) {
    await p.ok('map enter',7,1,32,1,8);
    await p.ok('table open',7,4,4,1);
  }
  await a.ok('table host',30,1,13);
  await a.ok('table play',1,6,2);
  assert.deepEqual(a.read('table ask'),[1,1,6,2]);
  const mixed = await Promise.all([a.ok('rank submit',1,1,100), a.ok('map cas',1,0,1),
    a.ok('notes post',7,1,1,2,3), a.ok('table judge',1,1,10)]);
  assert.deepEqual(mixed,[[100,1],[1,1],[],[]]);
  await Promise.all(all.slice(4).map((p,i) => p.ok('map enter',7,1,32,Math.floor((i+4)/8)+1,8)));
  await until(() => a.read('map info')[1] === 32);
  assert.deepEqual(await a.call('map go',2,8),[-2]);
  assert.deepEqual(a.read('map info').slice(0,4),[1,32,8,1]);
  assert.deepEqual(await e.call('table join',7,4,4,1),[-2]);
  for (const p of seated) {
    assert.deepEqual(p.read('table event'),[1,1,6,2,10,1]);
    assert.deepEqual(p.read('table turn').slice(0,2),[2,2]);
  }
  assert.deepEqual(await a.call('table play',1,2,2),[-4]);
  assert.deepEqual(await a.call('roll open',7,2,4,1),[-6]);
  const before = app.metrics();
  for (let step=0;step<60;step++) {
    for (const [i,p] of all.entries()) p.read('map pose',i,step,2);
    if (step%6 === 5) await delay(60);
  }
  await until(() => b.read('map other',1)[2] === 59);
  assert.equal(b.read('map other',all[8].read('map info')[0]).length,0);
  const after = app.metrics();
  assert.ok(after.sent - before.sent < 800);
  console.log('32 clients, 4 zones, simultaneous table and persistent writes, 1920 poses', after.sent-before.sent,'sends');
  await e.ok('map leave');
  assert.equal(b.read('table turn')[0],2);
  await a.ok('table end');
  await a.ok('table auto',30,1,13);
  const round = a.read('table turn')[0];
  await a.ok('table play',round,5,66);
  assert.equal(a.read('table event')[5],-2);
  assert.deepEqual(a.read('table event'),[round,1,5,66,66,1]);
  // Lose the reply *after* SQLite committed, then look up the original result.
  a.sockets.get('records').interrupt = true;
  assert.deepEqual(await a.call('notes post',7,1,1,4,5),[-11]);
  const lost = serial;
  assert.deepEqual(await a.call('sys check',lost),[1]);
  const [last] = await a.ok('notes read',7,1,0);
  assert.deepEqual(await a.ok('notes words',7,1,last),[4,5]);
  const [first] = await a.ok('notes read',7,1,last);
  assert.deepEqual(await a.ok('notes words',7,1,first),[2,3]);
  assert.deepEqual(await a.ok('notes read',7,1,first),[0,0]);
  // A page change releases its variable destinations but must not permit
  // a fresh event to duplicate an unresolved write to the same board.
  a.sockets.get('records').interrupt = true;
  assert.deepEqual(await a.call('notes post',7,1,1,6,7),[-11]);
  a.api.v2.drop(serial);
  assert.deepEqual(await a.call('notes post',7,1,1,6,7),[-11]);
  assert.deepEqual(await a.call('sys check',serial),[1]);
  const [newest] = await a.ok('notes read',7,1,0);
  assert.deepEqual(await a.ok('notes words',7,1,newest),[6,7]);
  assert.equal((await a.ok('notes read',7,1,newest))[0],last);
  await Promise.all(seated.map(p => p.ok('table leave')));
  await Promise.all(all.filter(p => p !== e).map(p => p.ok('map leave')));
  for (const kind of ['lock','roll']) {
    await a.ok(kind+' create',7,2,2,1);
    await b.ok(kind+' join',7,2,2,1);
    await a.ok('match audience',0);
    assert.deepEqual(await c.call(kind+' watch',7,1),[-2]);
    await a.ok('match audience',2);
    await a.ok(kind === 'roll' ? 'roll window' : 'lock delay',3);
    await c.ok(kind+' watch',7,1);
    assert.deepEqual(c.read('match rules'),[2,2,kind==='roll'?0:3,kind==='roll'?3:0,2]);
    await a.ok('match ready',1);
    await b.ok('match ready',1);
    await a.ok('match start');
    await until(() => [a,b,c].every(p => p.read('match phase')[0] === 3));
    await Promise.all([a,b,c].map(p => p.ok('match loaded')));
    await until(() => [a,b,c].every(p => p.read('match phase')[0] === 4));
    assert.deepEqual(await a.call('rank submit',1,1,777),[-6]);
    for (let f=0; f<12; f++) {
      if (f===6) {
        b.sockets.get(kind).terminate();
        await until(() => b.read('match recovery')[0] === 1);
        await until(() => b.read('match recovery')[0] === 0);
        assert.equal(b.read('match phase')[0],4);
      }
      a.api.input(f,1);
      b.api.input(f,2);
      for (const p of [a,b,c]) {
        const row = [];
        await until(() => {
          for (let x; (x=p.api.takeFrame(f));) row.push(Array.from(x));
          return row.length===2;
        });
        assert.deepEqual(row.sort((l,r) => l[0]-r[0]),[[1,f,1],[2,f,2]]);
      }
    }
    for (const p of [a,b,c]) p.api.finish(11,5);
    await until(() => [a,b,c].every(p => p.read('match phase')[0] === 5));
    assert.deepEqual(c.read('match result'),[1,5,11]);
    assert.deepEqual(await c.call('rank submit',1,1,777),[-6]);
    await d.ok(kind+' replay',7,1);
    await d.ok('match loaded');
    let count=0;
    await until(() => {
      while (d.api.takeFrame(11)) count++;
      return count===24;
    });
    d.api.finish(11,5);
    await until(() => d.read('match phase')[0]===5);
    await Promise.all([c,d].map(p=>p.ok('match leave')));
    await a.ok('match again');
    await Promise.all([a,b].map(p=>p.ok('match leave')));
  }
  assert.equal(app.metrics().limited,0);
  assert.equal(app.metrics().reserved,0);
  console.log('PASS mixed sessions, duplicate-free recovery, live and replay, both match protocols');
} finally {
  for (const p of active) p.v2.reset();
  if (app) await app.close();
  rmSync(dir,{recursive:true,force:true});
}
