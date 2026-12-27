/* global createEasyRpgEngine */
// Optional, generated trusted pack-only module. No separate fetch, import
// or API is required by a browser without SIMD or the normal Wasm memory.
const maniacArgbPackSimdBase64 = 'AGFzbQEAAAABDgFgCX9/f39/f39/fwF/Ag8BA2VudgZtZW1vcnkCAAIDAgEABwgBBHBhY2sAAArOIQHLIQMFexd/CH5BfyEOAkAgAEUNACACRQ0AIARFDQAgBSAGSQ0AIAMgBkkNACABIAZJDQAgB0UNACAGRQ0AIAAgAnIgBHJBA3ENACAIQQNLDQAgBq0iJSAHrX5C/////wdWDQAgASADciAFckEASA0AIACtIiYgB0EBa60iJyABrX4gJXxCAoZ8Iig/AK1CEIYiKVYNACACrSIqICcgA61+ICV8QgKGfCIrIClWDQAgKSAErSIsICcgBa1+ICV8QgKGfCIlVA0AICYgK1QgKCAqVnENACAlICZWICggLFZxDQAgJSAqViArICxWcQ0AAkACQAJAAkACQCAIDgQAAQIDBAtBACEOIAVBAnQiDyABQQJ0IhVrIRcgA0ECdCIWIBVrIRggDyAWayEZIAQgACIBayEQIAIgAWshESAEIAJrIRIgBkEESSETA0BBACEFAkAgE0UEQEEAIQggBCEDIAIhACABIQUDQCAAIAX9AAAAIgkgCf0NAgEAAwYFBAcKCQgLDg0MDyIJ/QsAACADIAkgCSAJ/Q0DAwMDBwcHBwsLCwsPDw8PIgogCf2eASILIAtBCP2NAf2OAf0MAQABAAEAAQABAAEAAQABAP2OAUEI/Y0BIAogCf2fASIJIAlBCP2NAf2OAf0MAQABAAEAAQABAAEAAQABAP2OAUEI/Y0B/Wb9DAAAAP8AAAD/AAAA/wAAAP/9Uv0LAAAgA0EQaiEDIABBEGohACAFQRBqIQUgBiAIQQRrIghqQQNLDQALQQAgCGsiBSAGTw0BCwJAIAYgBWsiFEEESQ0AIBIgDiAZbGpBEEkNACARIA4gGGxqQRBJDQAgECAOIBdsakEQSQ0AIAVBAnQhAyAFIBRBfHEiCGohBSAIIQADQCACIANqIAEgA2r9AAAAIglBCP2tAf0M/wAAAP8AAAD/AAAA/wAAAP1OIgtBCP2rASAJ/Qz/AAAA/wAAAP8AAAD/AAAA/U4iCkEQ/asB/VAgCf0MAAAA/wAAAP8AAAD/AAAA//1OIgz9UCAJQRD9rQH9DP8AAAD/AAAA/wAAAP8AAAD9TiIN/VD9CwAAIAMgBGogCiAJQRj9rQEiCv21ASIJ/RsAQf8Bbv0QIAn9GwFB/wFu/RoBIAn9GwJB/wFu/RoCIAn9GwNB/wFu/RoD/akBQRD9qwEgDSAK/bUBIgn9GwBB/wFu/RAgCf0bAUH/AW79GgEgCf0bAkH/AW79GgIgCf0bA0H/AW79GgP9qQH9UCALIAr9tQEiCf0bAEH/AW79ECAJ/RsBQf8Bbv0aASAJ/RsCQf8Bbv0aAiAJ/RsDQf8Bbv0aA/2pAUEI/asB/VAgDP1Q/QsAACADQRBqIQMgAEEEayIADQALIAggFEYNAQsgBUECdCEDIAYgBWshBQNAIAIgA2ogASADaigAACIAQQh2Qf8BcSIIQQh0IABB/wFxIhRBEHRyIABBgICAeHEiGnIgAEEQdkH/AXEiG3I2AAAgAyAEaiAUIABBGHYiAGxB/wFuQRB0IAAgG2xB/wFuciAAIAhsQf8BbkEIdHIgGnI2AAAgA0EEaiEDIAVBAWsiBQ0ACwsgBCAPaiEEIAIgFmohAiABIBVqIQEgDkEBaiIOIAdHDQALDAMLIAchFSAFQQJ0IREgA0ECdCESIAFBAnQhEwJAIAZBA00EQCAGQQFGIQMgBkECRiEFA0AgAiAAKAAAIgFBEHQgAUGA/gNxciABQRB2Qf8BcXJBgICAeHIiATYAACAEIAE2AAACQCADDQAgAkEEaiAAQQRqKAAAIgFBEHQgAUGA/gNxciABQRB2Qf8BcXJBgICAeHIiATYAACAEQQRqIAE2AAAgBQ0AIAJBCGogAEEIaigAACIBQRB0IAFBgP4DcXIgAUEQdkH/AXFyQYCAgHhyIgE2AAAgBEEIaiABNgAACyAEIBFqIQQgAiASaiECIAAgE2ohACAVQQFrIhUNAAsMAQsgBiAGQXxxIgFBAXIiAyADIAZJGyIDIAFrIhogA0EDcSIbayEcIANBfHEgAWshFyARIBNrIR0gBCAAayEeIBIgE2shHyACIABrISAgESASayEhIAQgAmshIiAGQQRrIgFBBHEhIyABQQJ2IiRBAWpB/v///wdxIhhBAnQhGSAEIQMgAiEFIAAhCANAIBghFCADIQ4gBSEBIAghD0EAIRYCQCAGAn8gJARAA0AgASAP/QAAAP0MAAAA/wAAAP8AAAD/AAAA//1QIgkgCf0NAgEAAwYFBAcKCQgLDg0MDyIJ/QsAACAOIAn9CwAAIAFBEGogD0EQav0AAAD9DAAAAP8AAAD/AAAA/wAAAP/9UCIJIAn9DQIBAAMGBQQHCgkICw4NDA8iCf0LAAAgDkEQaiAJ/QsAACAOQSBqIQ4gAUEgaiEBIA9BIGohDyAUQQJrIhQNAAsgGSIWICMNARoLIBZBAnQiASACIBAgEmxqaiAAIBAgE2xqIAFq/QAAAP0MAAAA/wAAAP8AAAD/AAAA//1QIgkgCf0NAgEAAwYFBAcKCQgLDg0MDyIJ/QsAACAEIBAgEWxqIAFqIAn9CwAAIBZBBGoLIg9NDQACQCAaQQRJDQAgIiAQICFsakEQSQ0AICAgECAfbGpBEEkNACAeIBAgHWxqQRBJDQAgD0ECdCEOIA8gHGohDyAXIQEDQCAFIA5qIAggDmr9AAAAIglBEP2rASAJ/QwA/wAAAP8AAAD/AAAA/wAA/U79UCAJQRD9rQH9DP8AAAD/AAAA/wAAAP8AAAD9Tv1Q/QwAAAD/AAAA/wAAAP8AAAD//VAiCf0LAAAgAyAOaiAJ/QsAACAOQRBqIQ4gAUEEayIBDQALIBtFDQELIA9BAnQhDgNAIAUgDmogCCAOaigAACIBQRB0IAFBgP4DcXIgAUEQdkH/AXFyQYCAgHhyIgE2AAAgAyAOaiABNgAAIA5BBGohDiAPQQFqIg8gBkkNAAsLIAMgEWohAyAFIBJqIQUgCCATaiEIIBBBAWoiECAVRw0ACwsMAgtBACEOIAVBAnQiDyABQQJ0IhVrIRcgA0ECdCIWIBVrIRggDyAWayEZIAQgACIBayEQIAIgAWshESAEIAJrIRIgBkEESSETA0BBACEFAkAgE0UEQEEAIQggBCEDIAIhACABIQUDQCAAIAX9AAAAIgkgCf0NAgEAAwYFBAcKCQgLDg0MD/0LAAAgAyAJIAkgCf0NAwMDAwcHBwcLCwsLDw8PDyIKIAn9ngEiCyALQQj9jQH9jgH9DAEAAQABAAEAAQABAAEAAQD9jgFBCP2NASAKIAn9nwEiCSAJQQj9jQH9jgH9DAEAAQABAAEAAQABAAEAAQD9jgFBCP2NAf1m/QwAAAD/AAAA/wAAAP8AAAD//VL9CwAAIANBEGohAyAAQRBqIQAgBUEQaiEFIAYgCEEEayIIakEDSw0AC0EAIAhrIgUgBk8NAQsCQCAGIAVrIhRBBEkNACASIA4gGWxqQRBJDQAgESAOIBhsakEQSQ0AIBAgDiAXbGpBEEkNACAFQQJ0IQMgBSAUQXxxIghqIQUgCCEAA0AgAiADaiABIANq/QAAACIJQQj9rQH9DP8AAAD/AAAA/wAAAP8AAAD9TiIKQQj9qwEgCf0M/wAAAP8AAAD/AAAA/wAAAP1OIgtBEP2rAf1QIAn9DAAAAP8AAAD/AAAA/wAAAP/9TiIM/VAgCUEQ/a0B/Qz/AAAA/wAAAP8AAAD/AAAA/U4iDf1Q/QsAACADIARqIAogCUEY/a0BIgr9tQEiCf0bAEH/AW79ECAJ/RsBQf8Bbv0aASAJ/RsCQf8Bbv0aAiAJ/RsDQf8Bbv0aA/2pAUEI/asBIAsgCv21ASIJ/RsAQf8Bbv0QIAn9GwFB/wFu/RoBIAn9GwJB/wFu/RoCIAn9GwNB/wFu/RoD/akB/VAgDSAK/bUBIgn9GwBB/wFu/RAgCf0bAUH/AW79GgEgCf0bAkH/AW79GgIgCf0bA0H/AW79GgP9qQFBEP2rAf1QIAz9UP0LAAAgA0EQaiEDIABBBGsiAA0ACyAIIBRGDQELIAVBAnQhAyAGIAVrIQUDQCACIANqIAEgA2ooAAAiAEEIdkH/AXEiCEEIdCAAQf8BcSIUQRB0ciAAQYCAgHhxIhpyIABBEHZB/wFxIhtyNgAAIAMgBGogCCAAQRh2IgBsQf8BbkEIdCAAIBRsQf8BbnIgACAbbEH/AW5BEHRyIBpyNgAAIANBBGohAyAFQQFrIgUNAAsLIAQgD2ohBCACIBZqIQIgASAVaiEBIA5BAWoiDiAHRw0ACwwBCyAHIRUgBUECdCERIANBAnQhEiABQQJ0IRMCQCAGQQNNBEAgBkEBRiEDIAZBAkYhBQNAIAIgACgAACIBQRB0IAFBgP4DcXIgAUEQdkH/AXFyQYCAgHhyNgAAIAQgAUGAgIB4cjYAAAJAIAMNACACQQRqIABBBGooAAAiAUEQdCABQYD+A3FyIAFBEHZB/wFxckGAgIB4cjYAACAEQQRqIAFBgICAeHI2AAAgBQ0AIAJBCGogAEEIaigAACIBQRB0IAFBgP4DcXIgAUEQdkH/AXFyQYCAgHhyNgAAIARBCGogAUGAgIB4cjYAAAsgBCARaiEEIAIgEmohAiAAIBNqIQAgFUEBayIVDQALDAELIAYgBkF8cSIBQQFyIgMgAyAGSRsiAyABayIaIANBA3EiG2shHCADQXxxIAFrIRcgESATayEdIAQgAGshHiASIBNrIR8gAiAAayEgIBEgEmshISAEIAJrISIgBkEEayIBQQRxISMgAUECdiIkQQFqQf7///8HcSIYQQJ0IRkgBCEDIAIhBSAAIQgDQCAYIRQgAyEOIAUhASAIIQ9BACEWAkAgBgJ/ICQEQANAIAEgD/0AAAD9DAAAAP8AAAD/AAAA/wAAAP/9UCIJIAn9DQIBAAMGBQQHCgkICw4NDA/9CwAAIA4gCf0LAAAgAUEQaiAPQRBq/QAAAP0MAAAA/wAAAP8AAAD/AAAA//1QIgkgCf0NAgEAAwYFBAcKCQgLDg0MD/0LAAAgDkEQaiAJ/QsAACAOQSBqIQ4gAUEgaiEBIA9BIGohDyAUQQJrIhQNAAsgGSIWICMNARoLIBZBAnQiASACIBAgEmxqaiAAIBAgE2xqIAFq/QAAAP0MAAAA/wAAAP8AAAD/AAAA//1QIgkgCf0NAgEAAwYFBAcKCQgLDg0MD/0LAAAgBCAQIBFsaiABaiAJ/QsAACAWQQRqCyIPTQ0AAkAgGkEESQ0AICIgECAhbGpBEEkNACAgIBAgH2xqQRBJDQAgHiAQIB1sakEQSQ0AIA9BAnQhDiAPIBxqIQ8gFyEBA0AgBSAOaiAIIA5q/QAAACIJQRD9qwEgCf0MAP8AAAD/AAAA/wAAAP8AAP1O/VAgCUEQ/a0B/Qz/AAAA/wAAAP8AAAD/AAAA/U79UP0MAAAA/wAAAP8AAAD/AAAA//1Q/QsAACADIA5qIAn9DAAAAP8AAAD/AAAA/wAAAP/9UP0LAAAgDkEQaiEOIAFBBGsiAQ0ACyAbRQ0BCyAPQQJ0IQ4DQCAFIA5qIAggDmooAAAiAUEQdCABQYD+A3FyIAFBEHZB/wFxckGAgIB4cjYAACADIA5qIAFBgICAeHI2AAAgDkEEaiEOIA9BAWoiDyAGSQ0ACwsgAyARaiEDIAUgEmohBSAIIBNqIQggEEEBaiIQIBVHDQALCwsgBiAHbCEOCyAOCwB4CXByb2R1Y2VycwEMcHJvY2Vzc2VkLWJ5AQVjbGFuZ1gyMy4wLjBnaXQgKGh0dHBzOi9naXRodWIuY29tL2xsdm0vbGx2bS1wcm9qZWN0IDg2MmNlYWE3OTNmOGY4ZTg2OTE0NTk1Y2I1MThmZmJmZDE4MmRlYTcpAJ0BD3RhcmdldF9mZWF0dXJlcwkrD211dGFibGUtZ2xvYmFscysTbm9udHJhcHBpbmctZnB0b2ludCsHc2ltZDEyOCsLYnVsay1tZW1vcnkrCHNpZ24tZXh0Kw9yZWZlcmVuY2UtdHlwZXMrCm11bHRpdmFsdWUrD2J1bGstbWVtb3J5LW9wdCsWY2FsbC1pbmRpcmVjdC1vdmVybG9uZw==';
function installManiacArgbPack(module) {
  if (!maniacArgbPackSimdBase64) return;
  let tried = false, memorySeen = null, pack = null;
  module.tryAttachManiacArgbPack = memory => {
    if (tried) return memory === memorySeen && !!pack;
    tried = true;
    memorySeen = memory;
    if (!(memory instanceof WebAssembly.Memory) || !(memory.buffer instanceof ArrayBuffer)) return false;
    try {
      const buffer = Uint8Array.from(atob(maniacArgbPackSimdBase64), c => c.charCodeAt(0));
      if (!WebAssembly.validate(buffer)) return false;
      const side = new WebAssembly.Module(buffer);
      const imports = WebAssembly.Module.imports(side);
      const exports = WebAssembly.Module.exports(side);
      if (imports.length !== 1 || imports[0].module !== 'env' ||
          imports[0].name !== 'memory' || imports[0].kind !== 'memory' ||
          exports.length !== 1 || exports[0].name !== 'pack' || exports[0].kind !== 'function')
        return false;
      pack = new WebAssembly.Instance(side, {env: {memory}}).exports.pack;
      return typeof pack === 'function';
    } catch { return false; }
  };
  module.runManiacArgbPack = (a, as, b, bs, c, cs, w, h, flags) => {
    return pack ? pack(a, as, b, bs, c, cs, w, h, flags) : -1;
  };
}

let engine;
let joystickAvailable = false;
let firstFrame = true;
let forwardedSoundfont = '';
let consoleInputId = 0;
let consoleInput;
let fileOutputConfirmation;
let fileOutputConfirmationId = 0;
let consoleOwned = false;
let consoleGeneration = 0;
let consoleForeground = 7, consoleBackground = 0;
let nameInput, nameInputId = 0;

function beginNameInput(initial) {
  if (engine?.stopping || engine?.stopped || nameInput) return false;
  nameInput = {id: ++nameInputId};
  postMessage({type: 'name-input', id: nameInput.id, initial});
  return true;
}

function pollNameInput() {
  if (!nameInput || !('value' in nameInput)) return null;
  const result = {value: nameInput.value};
  nameInput = undefined;
  return result;
}

function cancelNameInput() {
  if (nameInput) postMessage({type: 'name-input-cancel', id: nameInput.id});
  nameInput = undefined;
}

function consoleCommand(command) {
  if (command.op === 'close') {
    if (!consoleOwned) return true;
    consoleOwned = false;
    consoleGeneration++;
    finishConsoleInput(null);
  } else {
    if (engine?.stopping || engine?.stopped) return false;
    if (command.op === 'open') {
      if (consoleOwned && !command.options) return true;
      if (!consoleOwned) {
        consoleOwned = true;
        consoleGeneration++;
        consoleForeground = 7; consoleBackground = 0;
      }
    } else if (!consoleOwned) return false;
    if (command.op === 'color') {
      if (command.options & 8) consoleForeground = command.foreground & 15;
      if (command.options & 16) consoleBackground = command.background & 15;
    }
  }
  postMessage({type: 'console-command', ...command, generation: consoleGeneration,
    foreground: consoleForeground, background: consoleBackground});
  return true;
}

function finishConsoleInput(value) {
  const request = consoleInput;
  consoleInput = undefined;
  request?.resolve(typeof value === 'string' ? value : null);
}

function readConsoleLine(title) {
  if (!consoleOwned || engine?.stopping || engine?.stopped || consoleInput) return Promise.resolve(null);
  return new Promise(resolve => {
    consoleInput = {id: ++consoleInputId, resolve};
    postMessage({type: 'console-input', id: consoleInput.id, title, generation: consoleGeneration});
  });
}

function finishFileOutputConfirmation(answer) {
  const request = fileOutputConfirmation;
  fileOutputConfirmation = undefined;
  request?.resolve(answer === true);
}

function confirmFileOutput() {
  if (engine?.stopping || engine?.stopped || fileOutputConfirmation) return Promise.resolve(false);
  return new Promise(resolve => {
    fileOutputConfirmation = {id: ++fileOutputConfirmationId, resolve};
    postMessage({type: 'file-output-confirmation', id: fileOutputConfirmation.id});
  });
}

function report(error) {
  postMessage({type: 'error', message: error?.stack || String(error)});
}
self.addEventListener('unhandledrejection', event => report(event.reason));
self.addEventListener('error', event => report(event.error || event.message));

function createPixelRenderer(canvas, scale = 1, preserveDrawingBuffer = false) {
  const gl = canvas.getContext('webgl2', {alpha: false, antialias: false, depth: false, stencil: false, preserveDrawingBuffer});
  if (!gl) return;
  const shader = (type, source) => {
    const value = gl.createShader(type);
    gl.shaderSource(value, source);
    gl.compileShader(value);
    if (!gl.getShaderParameter(value, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(value));
    return value;
  };
  const program = gl.createProgram();
  gl.attachShader(program, shader(gl.VERTEX_SHADER, `#version 300 es
    out vec2 uv;
    void main() {
      vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
      uv = vec2(p.x, 1.0-p.y);
      gl_Position = vec4(p*2.0-1.0, 0.0, 1.0);
    }`));
  gl.attachShader(program, shader(gl.FRAGMENT_SHADER, `#version 300 es
    precision mediump float;
    in vec2 uv;
    uniform sampler2D pixels;
    out vec4 color;
    void main() { color = vec4(texture(pixels, uv).bgr, 1.0); }`));
  gl.linkProgram(program);
  if (!gl.getProgramParameter(program, gl.LINK_STATUS)) throw new Error(gl.getProgramInfoLog(program));
  gl.useProgram(program);
  const texture = gl.createTexture();
  gl.bindTexture(gl.TEXTURE_2D, texture);
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST);
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST);
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE);
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
  let width = 0, height = 0;
  canvas.addEventListener('webglcontextlost', event => {
    event.preventDefault(); report(new Error('游戏画面上下文已丢失，请重新启动游戏。'));
  });
  return (buffer, w, h, pitch) => {
    if (width !== w || height !== h) {
      width = w;
      height = h;
      canvas.width = w * scale;
      canvas.height = h * scale;
      gl.viewport(0, 0, canvas.width, canvas.height);
      gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, w, h, 0, gl.RGBA, gl.UNSIGNED_BYTE, null);
    }
    gl.pixelStorei(gl.UNPACK_ROW_LENGTH, pitch / 4);
    gl.texSubImage2D(gl.TEXTURE_2D, 0, 0, 0, w, h, gl.RGBA, gl.UNSIGNED_BYTE, buffer);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
  };
}

function createRenderer(canvas) {
  const draw = createPixelRenderer(canvas);
  if (!draw) throw new Error('当前浏览器无法在 Worker 中创建游戏画面。');
  let width = 0, height = 0;
  return (pointer, w, h, pitch) => {
    draw(engine.HEAPU8.subarray(pointer, pointer + pitch * h), w, h, pitch);
    if (width !== w || height !== h) {
      width = w;
      height = h;
      postMessage({type: 'size', width: w, height: h});
    }
    if (firstFrame && engine.gameReady) {
      firstFrame = false;
      postMessage({type: 'ready', keys: engine.keyNames, width: w, height: h});
    }
  };
}

function closeNetplayPort(port) {
  port?.postMessage({type: 'close'});
  port?.close();
}

// Like GGPO/Slippi, repeat unacknowledged inputs in new packets. The game still
// receives each frame exactly once, in order; only the wire is unreliable.
function createNetplayInputTransport(send, deliver, disconnect, onInputGaps) {
  const marker = 0x31504e49; // INP1
  const limit = 256;
  let match = 0, localNext = 1, acknowledged = 0, receivedThrough = 0, delivered = 0;
  let ready = false, lastSent = 0, rescueUntil = 0, readyAt = 0;
  const pending = [], incoming = new Map();
  let packetsSent = 0, packetsReceived = 0, repeatedFrames = 0, highestSent = 0;
  let lastPacketAt = 0, lastAckAt = 0, ackRttMs = -1;
  let ackTimer, ackPackets = 0, lastDelivery = 0, maxGap = 0, gaps = 0;
  let peerBuffered = 0;
  let lastFrameAt = 0, maxSendGap = 0, maxHandoff = 0, firstGap = 0, recentGaps = 0;
  let viaSocket = 0, viaDirect = 0, viaTurn = 0, viaTurn443 = 0;
  const transmit = (ackOnly = false) => {
    if (!match) return;
    // Every history packet already acknowledges the contiguous input prefix.
    clearTimeout(ackTimer);
    ackTimer = undefined;
    if (ackOnly) ++ackPackets;
    const count = ackOnly ? 0 : pending.length;
    const packet = new DataView(new ArrayBuffer(16 + count));
    packet.setUint32(0, marker, true);
    packet.setInt32(4, match, true);
    packet.setInt32(8, receivedThrough, true);
    packet.setInt32(12, count ? acknowledged + 1 : 0, true);
    for (let i = 0; i < count; ++i) packet.setUint8(16 + i, pending[i].input);
    repeatedFrames += Math.max(0, Math.min(highestSent, acknowledged + count) - acknowledged);
    highestSent = Math.max(highestSent, acknowledged + count);
    ++packetsSent;
    if (!ackOnly) lastSent = performance.now();
    const now = performance.now();
    // Loss of ACK progress, not a high but stable RTT, opens the backup.
    // Histories include every unacknowledged frame, even while prediction waits.
    if (ready && pending.length && now - Math.max(lastAckAt, pending[0].at, readyAt) >= (lastAckAt ? 150 : 500)) {
      rescueUntil = now + 1500;
    }
    send(packet.buffer, now < rescueUntil);
  };
  const flush = () => {
    if (!ready || delivered === receivedThrough) return;
    const now = performance.now();
    if (lastDelivery) {
      const gap = Math.round(now - lastDelivery);
      maxGap = Math.max(maxGap, gap);
      if (gap >= 100) {
        ++gaps;
        if (!recentGaps || now - firstGap > 5000) {
          firstGap = now;
          recentGaps = 0;
        }
        if (++recentGaps >= 3) onInputGaps?.();
      }
    }
    lastDelivery = now;
    while (ready && delivered < receivedThrough) {
      const frame = ++delivered, [input, at, path] = incoming.get(frame);
      incoming.delete(frame);
      if (path === 'websocket') ++viaSocket;
      else if (path === 'direct') ++viaDirect;
      else if (path === 'turn') ++viaTurn;
      else if (path === 'turn443') ++viaTurn443;
      deliver(match, frame, input, at, path);
    }
  };
  // This continues even when prediction has reached its limit and no new game
  // frames are produced, including when the last input or its ACK was lost.
  const timer = setInterval(() => {
    const now = performance.now();
    if (pending.length && now - lastSent >= 50) transmit();
    if (ready && localNext > 1 && now - (lastDelivery || readyAt) >= 250) onInputGaps?.();
  }, 50);
  return {
    peerBufferedFrames() {
      return ready && peerBuffered && performance.now() - lastDelivery < 250 ? peerBuffered : 0;
    },
    close() {
      clearInterval(timer);
      clearTimeout(ackTimer);
    },
    stats(now) {
      return {
        inputSentPackets: packetsSent, inputReceivedPackets: packetsReceived, inputRepeatedFrames: repeatedFrames,
        inputPending: pending.length, inputIncoming: incoming.size, inputAcknowledged: acknowledged,
        inputReceivedThrough: receivedThrough, inputDelivered: delivered, inputLocalNext: localNext,
        inputSilenceMs: ready && localNext > 1 ? Math.round(now - (lastDelivery || readyAt)) : 0,
        inputPacketAgeMs: lastPacketAt ? Math.round(now - lastPacketAt) : -1,
        inputAckAgeMs: lastAckAt ? Math.round(now - lastAckAt) : -1,
        inputAckOnly: ackPackets, inputAckRttMs: ackRttMs, inputGaps100: gaps, inputMaxGapMs: maxGap,
        inputMaxSendGapMs: maxSendGap, inputMaxRtcHandoffMs: maxHandoff, inputPeerBuffered: peerBuffered,
        inputViaSocket: viaSocket, inputViaDirect: viaDirect, inputViaTurn: viaTurn, inputViaTurn443: viaTurn443,
      };
    },
    start(id, remoteReady) {
      clearTimeout(ackTimer);
      ackTimer = undefined;
      ackPackets = lastDelivery = maxGap = gaps = peerBuffered = 0;
      lastFrameAt = maxSendGap = maxHandoff = firstGap = recentGaps = 0;
      viaSocket = viaDirect = viaTurn = viaTurn443 = 0;
      match = id;
      localNext = 1;
      acknowledged = receivedThrough = delivered = 0;
      ready = remoteReady;
      rescueUntil = 0;
      readyAt = performance.now();
      pending.length = 0;
      incoming.clear();
      packetsSent = packetsReceived = repeatedFrames = highestSent = lastPacketAt = lastAckAt = 0;
      ackRttMs = -1;
    },
    ready(id) {
      if (id !== match) return;
      ready = true;
      readyAt = performance.now();
      flush();
    },
    repair(id, first, masks, path) {
      if (id !== match || first + masks.length - 1 > delivered + limit) return;
      const at = performance.now();
      for (let index = 0; index < masks.length; index++) {
        const frame = first + index;
        if (frame > delivered && !incoming.has(frame)) incoming.set(frame, [masks[index], at, path]);
      }
      while (incoming.has(receivedThrough + 1)) ++receivedThrough;
      flush();
      transmit(true);
    },
    discard(id) {
      if (id !== match) return;
      clearTimeout(ackTimer);
      ackTimer = undefined;
      pending.length = 0;
      incoming.clear();
      ready = false;
    },
    send(id, frame, input) {
      if (id !== match || frame !== localNext || pending.length === limit) {
        disconnect(pending.length === limit ? 'input_backlog' : 'input_sequence');
        return;
      }
      const at = performance.now();
      if (lastFrameAt) maxSendGap = Math.max(maxSendGap, Math.round(at - lastFrameAt));
      lastFrameAt = at;
      pending.push({input, at});
      ++localNext;
      transmit();
    },
    receive(data, path, rtcAt) {
      const count = data.byteLength - 16;
      if (count < 0 || count > limit) return disconnect('input_packet_size');
      const packet = new DataView(data);
      if (packet.getUint32(0, true) !== marker) return disconnect('input_packet_marker');
      if (packet.getInt32(4, true) !== match || !match) return;
      ++packetsReceived;
      lastPacketAt = performance.now();
      if (count && rtcAt !== undefined)
        maxHandoff = Math.max(maxHandoff, Math.round(performance.timeOrigin + lastPacketAt - rtcAt));
      const ack = packet.getInt32(8, true), first = packet.getInt32(12, true);
      if (ack < 0 || ack >= localNext || (count ? first < 1 || first + count - 1 > delivered + limit : first !== 0)) {
        disconnect('input_ack_range');
        return;
      }
      if (ack > acknowledged) {
        // The most recent newly acknowledged frame includes actual input
        // delivery and the peer's ACK delay, independent of the HUD probe.
        ackRttMs = Math.round(lastPacketAt - pending[ack - acknowledged - 1].at);
        pending.splice(0, ack - acknowledged);
        acknowledged = ack;
        lastAckAt = performance.now();
      }
      // Compare the remote sender's newest frame with the ACK carried by
      // that same packet. A positive difference proves it already has our
      // future inputs. Older duplicates and ACK-only packets cannot set it.
      const newest = first + count - 1;
      if (count && newest > receivedThrough) peerBuffered = Math.max(0, ack - newest);
      for (let i = 0; i < count; ++i) {
        const frame = first + i;
        if (frame > delivered) {
          const arrival = incoming.get(frame);
          const input = packet.getUint8(16 + i);
          if (arrival) arrival[0] = input;
          else incoming.set(frame, [input, lastPacketAt, path]);
        }
      }
      while (incoming.has(receivedThrough + 1)) ++receivedThrough;
      flush();
      // Coalesce duplicate arrivals across paths into the next 60 Hz send.
      // A stopped sender still replies, including to a retry after a lost ACK.
      if (count && ackTimer === undefined) ackTimer = setTimeout(() => transmit(true), 20);
    },
  };
}

function createNetplayRouteSelection({round, paths, offer, inputProtocol, diagnostics = false}, {sendControl, sendSocket, sendRelay, socketReady, receive, activate, disconnect, transportStats, reportFailure}) {
  const candidates = new Map();
  let selected, active, backup, directInput, extraTurn;
  let inputAssist = false, requested = false, split = false, alternate = false;
  const send = (type, path, fields) => sendControl({type, round, path, ...fields});
  const sendData = (candidate, data) => {
    if (candidate.port) candidate.port.postMessage({type: 'data', data}, [data]);
    else if (candidate.id === 'relay') sendRelay(data);
    else sendSocket(data);
  };
  const stopProbe = candidate => {
    clearInterval(candidate.interval);
    clearTimeout(candidate.deadline);
  };
  const dispose = (candidate, reason = 'selection_closed') => {
    stopProbe(candidate);
    candidates.delete(candidate.id);
    if (candidate.port && diagnostics) {
      candidate.port.postMessage({type: 'finish-diagnostics', reason});
      setTimeout(() => candidate.port.close(), 500);
    } else closeNetplayPort(candidate.port);
  };
  const isOpen = candidate => candidate && (candidate.port ? candidate.open : socketReady());
  const receiveProbe = (candidate, data) => {
    if (!(data instanceof ArrayBuffer) || data.byteLength !== 10) return false;
    if (!candidate || active) return true;
    const packet = new DataView(data);
    const kind = packet.getUint8(0), sequence = packet.getUint8(1);
    if (packet.getFloat64(2, true) !== round) return true;
    if (kind === 128) {
      if (candidate.id === 'relay') {
        // Mirrored relay probes may arrive twice. Echo only the first copy.
        if (candidate.echoed.has(sequence)) return true;
        candidate.echoed.add(sequence);
      }
      packet.setUint8(0, 129);
      sendData(candidate, data);
    } else if (kind === 129 && candidate.sentAt?.[sequence] !== undefined && candidate.rtts[sequence] === null) {
      const now = performance.now();
      if (now > candidate.probeUntil) return true;
      candidate.rtts[sequence] = Math.round(now - candidate.sentAt[sequence]);
      if (candidate.lastReply !== undefined) candidate.longestGap = Math.max(candidate.longestGap, now - candidate.lastReply);
      candidate.lastReply = now;
    }
    return true;
  };

  const connect = ({id, iceServers, relayOnly, attempt}) => {
    const candidate = {id, open: id === 'websocket', early: []};
    candidates.set(id, candidate);
    if (id === 'websocket' || id === 'relay') {
      if (id === 'relay') candidate.echoed = new Set();
      send('ready', id);
      return;
    }
    const {port1, port2} = new MessageChannel();
    candidate.port = port1;
    port1.onmessage = ({data}) => {
      // A discarded candidate can finish getStats after the selected route starts playing.
      if (diagnostics && data.type === 'ice-stats') {
        send('ice-stats', id, {snapshot: {...data.snapshot, negotiationStartedAt: round}});
        return;
      }
      if (candidates.get(id) !== candidate) return;
      if (data.type === 'open') {
        candidate.open = true;
        if (id === 'turn443') {
          extraTurn = candidate;
          port1.postMessage({type: 'ice-pair'});
        } else send('ready', id);
      } else if (data.type === 'signal') {
        send('signal', id, {value: data.value, attempt});
      } else if (data.type === 'data') {
        if (active && (candidate === active || candidate === backup) && data.data.byteLength === 10) {
          receive(data.data, candidate.id);
          return;
        }
        if (receiveProbe(candidate, data.data)) return;
        if (active === candidate || backup === candidate ||
            ((candidate === directInput || candidate === extraTurn) && data.data.byteLength >= 16))
          receive(data.data, candidate.id, data.rtcAt);
        else if (selected === candidate && candidate.early.length < 256) candidate.early.push(data.data);
      } else if (data.type === 'closed') {
        if (active === candidate) reportFailure(data.reason || 'peer_closed');
        const backupClosed = backup === candidate;
        if (backupClosed) backup = undefined;
        if (directInput === candidate) directInput = undefined;
        if (extraTurn === candidate) extraTurn = undefined;
        send('failed', id, {reason: data.reason, connectionId: data.connectionId, attempt});
        dispose(candidate);
        if (!socketReady() && (active === candidate || backupClosed)) disconnect();
      } else if (data.type === 'ice-pair' && data.final &&
          (active === candidate || backup === candidate || directInput === candidate || extraTurn === candidate)) {
        send('ice-pair', id, {value: data.value});
      } else if (data.type === 'transport-stats' && (active === candidate || backup === candidate)) {
        transportStats(data.value);
      }
    };
    postMessage({type: 'netplay-rtc', path: id, round, port: port2, iceServers, offer, diagnostics, relayOnly, inputProtocol, compareRelay: false}, [port2]);
  };
  for (const path of paths) connect(path);

  return {
    round,
    hasBackup: () => Boolean(backup),
    requestInputPath() {
      if (!inputAssist || requested || !socketReady()) return;
      requested = true;
      send('input-gaps', 'turn443');
    },
    peerRoute() {
      if (backup || extraTurn) return 2;
      if (!active || !candidates.has(active.id)) return 0;
      if (active.id === 'websocket') return socketReady() ? 3 : 0;
      return active.id === 'turn' ? 2 : 1;
    },
    sendRtcData(data) {
      const port = active?.port ?? backup?.port;
      port?.postMessage({type: 'data', data}, [data]);
    },
    requestBackupStats: () => backup?.port.postMessage({type: 'transport-stats'}),
    close(reason = 'selection_closed') {
      for (const candidate of candidates.values()) dispose(candidate, reason);
    },
    receiveSocket(data) {
      return receiveProbe(candidates.get('websocket') ?? candidates.get('relay'), data);
    },
    receive(message) {
      const {type, path} = message;
      if (message.round !== round) return;
      const candidate = candidates.get(path);
      if (active) {
        if (!inputAssist || path !== 'turn443') return;
        if (type === 'input-assist') {
          if (message.split) split = true;
          if (message.iceServers && (!candidate || message.attempt)) {
            if (candidate) dispose(candidate);
            extraTurn = undefined;
            connect({id: path, iceServers: message.iceServers, relayOnly: true, attempt: message.attempt});
          }
        } else if (type === 'signal') candidate?.port.postMessage({type: 'signal', value: message.value});
        return;
      }
      if (type === 'signal') {
        candidate?.port?.postMessage({type: 'signal', value: message.value});
      } else if (type === 'probe' && isOpen(candidate) && !candidate.rtts) {
        const {samples, intervalMs, durationMs} = message;
        if (!Number.isSafeInteger(samples) || samples < 1 || samples > 32 ||
            !Number.isSafeInteger(intervalMs) || intervalMs < 1 ||
            !Number.isSafeInteger(durationMs) || durationMs < samples * intervalMs || durationMs > 5_000) return;
        candidate.sentAt = [];
        candidate.probeUntil = performance.now() + durationMs;
        candidate.rtts = Array(samples).fill(null);
        candidate.longestGap = 0;
        const sendSample = () => {
          const index = candidate.sentAt.length;
          const packet = new DataView(new ArrayBuffer(10));
          packet.setUint8(0, 128);
          packet.setUint8(1, index);
          packet.setFloat64(2, round, true);
          candidate.sentAt.push(performance.now());
          sendData(candidate, packet.buffer);
          if (candidate.sentAt.length === samples) clearInterval(candidate.interval);
        };
        candidate.interval = setInterval(sendSample, intervalMs);
        candidate.deadline = setTimeout(() => {
          stopProbe(candidate);
          candidate.sentAt = undefined;
          send('measurement', path, {rtts: candidate.rtts, longestGapMs: Math.round(candidate.longestGap)});
        }, durationMs);
        sendSample();
      } else if (type === 'select') {
        if (selected) selected.early.length = 0;
        selected = candidate;
        send(isOpen(candidate) ? 'accept' : 'failed', path);
      } else if (type === 'commit' && selected === candidate && candidate) {
        if (!isOpen(candidate)) {
          send('failed', path);
          if (!socketReady()) disconnect();
          return;
        }
        active = candidate;
        const mirror = message.backup === 'turn';
        const backupCandidate = mirror ? candidates.get('turn') : undefined;
        if (isOpen(backupCandidate)) backup = backupCandidate;
        inputAssist = Boolean(message.inputAssist);
        const direct = candidates.get('direct');
        if (message.inputAssist === 'direct' && isOpen(direct)) directInput = direct;
        for (const other of candidates.values()) {
          if (other === active || other === backup || other === directInput) stopProbe(other);
          else dispose(other, 'route_not_selected');
        }
        const sendMirroredInput = mirror || inputAssist ? data => {
          sendSocket(data);
          // A fast but lossy direct path can win individual frames without
          // owning the room. Two TURN associations instead share the load
          // in just the impaired direction. Each carries the full INP1 tail.
          directInput?.port.postMessage({type: 'input', data});
          let target = backup ?? extraTurn;
          if (backup && extraTurn) {
            if (data.byteLength === 16) extraTurn.port.postMessage({type: 'input', data});
            else if (split) {
              alternate = !alternate;
              if (alternate) target = extraTurn;
            }
          }
          target?.port.postMessage({type: 'input', data}, [data]);
        } : undefined;
        const sendDirect = message.directRescue && active.id === 'direct' ? (data, rescue) => {
          if (rescue) sendSocket(data);
          active.port.postMessage({type: 'input', data}, [data]);
        } : undefined;
        activate(active.port, round, inputProtocol, sendDirect ?? sendMirroredInput, message.ready, Boolean(sendDirect));
        for (const packet of active.early) receive(packet);
        active.early.length = 0;
        active.port?.postMessage({type: 'ice-pair'});
        backup?.port.postMessage({type: 'ice-pair'});
        directInput?.port.postMessage({type: 'ice-pair'});
      }
    },
  };
}

function createNetplayDiagnostics(send, snapshot, requestStats) {
  let match = 0, startedAt = 0, lastTick = 0, lastPoll = 0, lastSample = 0, lastRequest = 0;
  let finalTransport;
  let timer, wait, frame = {}, sequence = 0, droppedEvents = 0;
  let waitCount = 0, waitTotalMs = 0, waitMaxMs = 0, workerGapMs = 0, gameTickGapMs = 0, hostGapMs = 0;
  let runtime = {visible: 1, focused: 1}, hostAt = 0;
  const queued = [];
  const timestamp = now => Math.round(performance.timeOrigin + now);
  const flush = () => {
    while (queued.length && send(queued[0])) queued.shift();
  };
  const emit = (kind, details = {}) => {
    if (!match) return;
    const now = performance.now();
    const report = {
      v: 1, kind, sequence: ++sequence, atMs: timestamp(now), match, matchStartedAtMs: timestamp(startedAt),
      ...frame, ...runtime, waitCount, waitTotalMs: Math.round(waitTotalMs), waitMaxMs: Math.round(waitMaxMs),
      workerGapMs, gameTickGapMs, hostGapMs, gameTickAgeMs: Math.round(now - lastTick),
      hostAgeMs: hostAt ? Math.round(now - hostAt) : -1, ...(finalTransport ?? snapshot(now)), ...details,
    };
    if (queued.length === 32) { queued.shift(); ++droppedEvents; }
    queued.push({...report, droppedEvents});
    flush();
  };
  const reportWait = now => {
    if (!wait || wait.reported || now - wait.at < 100) return;
    wait.reported = true;
    emit('wait_start', {waitId: wait.id, waitStartedAtMs: timestamp(wait.at),
      durationMs: Math.round(now - wait.at), waitFrame: wait.frame});
  };
  const finishWait = (now, reason) => {
    if (!wait) return;
    const duration = now - wait.at;
    waitTotalMs += duration;
    waitMaxMs = Math.max(waitMaxMs, duration);
    reportWait(now);
    if (wait.reported) emit('wait_end', {reason, waitId: wait.id, waitStartedAtMs: timestamp(wait.at),
      durationMs: Math.round(duration), waitFrame: wait.frame});
    wait = undefined;
  };
  const end = reason => {
    if (!match) return;
    finishWait(performance.now(), reason);
    emit('end', {reason});
    finalTransport = undefined;
    clearInterval(timer);
    timer = undefined;
    match = 0;
  };
  return {
    flush,
    end,
    preserveTransport() {
      if (match) finalTransport = snapshot(performance.now());
    },
    reset() {
      end('session_close');
      queued.length = 0;
      droppedEvents = 0;
    },
    failure(reason) { emit('input_failure', {reason}); },
    runtime(data) {
      const previous = runtime;
      runtime = {visible: Number(data.visible !== false), focused: Number(data.focused !== false)};
      hostAt = performance.now();
      hostGapMs = Math.max(hostGapMs, data.gapMs ?? 0);
      if (previous.visible !== runtime.visible || previous.focused !== runtime.focused) emit('lifecycle');
      if (data.gapMs >= 250) emit('runtime_gap', {reason: 'host', durationMs: data.gapMs});
    },
    progress(id, simulated, confirmed, received, waiting, presentationQueue, peerReady, replayFrame) {
      const now = performance.now();
      const starting = id !== match;
      if (id !== match) {
        end('match_changed');
        match = id;
        startedAt = lastTick = lastPoll = lastSample = lastRequest = now;
        waitCount = waitTotalMs = waitMaxMs = workerGapMs = gameTickGapMs = hostGapMs = 0;
        timer = setInterval(() => {
          const current = performance.now(), gap = Math.max(0, Math.round(current - lastPoll - 250));
          lastPoll = current;
          workerGapMs = Math.max(workerGapMs, gap);
          if (gap >= 250) emit('runtime_gap', {reason: 'worker', durationMs: gap});
          reportWait(current);
          if (current - lastRequest >= 1000) { lastRequest = current; requestStats(); }
          if (current - lastSample >= 5000) {
            lastSample = current;
            emit('sample', wait ? {waitId: wait.id, durationMs: Math.round(current - wait.at)} : {});
          }
          flush();
        }, 250);
      }
      const tickGap = Math.max(0, Math.round(now - lastTick));
      gameTickGapMs = Math.max(gameTickGapMs, tickGap);
      lastTick = now;
      frame = {frame: simulated, confirmedFrame: confirmed, receivedFrame: received,
        waiting: Number(waiting), presentationQueue, peerReady: Number(peerReady), replayFrame};
      if (starting) emit('start');
      if (tickGap >= 250) emit('runtime_gap', {reason: 'game_tick', durationMs: tickGap});
      if (waiting) {
        wait ??= {id: ++waitCount, at: now, frame: simulated, reported: false};
        reportWait(now);
      } else finishWait(now, 'input_resumed');
    },
  };
}

function createNetplayRecordingOutbox() {
  if (!self.indexedDB || !navigator.locks) return;
  const writers = new Set();
  const range = id => IDBKeyRange.bound([id, 0], [id, Number.MAX_SAFE_INTEGER]);
  const result = request => new Promise((resolve, reject) => {
    request.onsuccess = () => resolve(request.result);
    request.onerror = () => reject(request.error);
  });
  const committed = transaction => new Promise((resolve, reject) => {
    transaction.oncomplete = resolve;
    transaction.onabort = () => reject(transaction.error);
  });
  let database, uploading, controller, nextUpload = 0;
  const open = () => {
    if (!database) {
      const request = indexedDB.open('easyrpg-netplay-recording', 1);
      request.onupgradeneeded = () => {
        request.result.createObjectStore('outbox', {keyPath: 'id'});
        request.result.createObjectStore('segments', {keyPath: ['id', 'seq']});
      };
      database = result(request).catch(error => {
        database = undefined;
        throw error;
      });
    }
    return database;
  };

  const save = record => {
    if (record.saving) return record.saving;
    if (!record.events.length && record.grant === record.savedGrant && !record.ended) return;
    const events = record.events.slice();
    const closed = record.ended;
    const grant = record.grant;
    record.saving = (async () => {
      await record.lock;
      const db = await open();
      const tx = db.transaction(['outbox', 'segments'], 'readwrite');
      const done = committed(tx);
      tx.objectStore('outbox').put({
        id: record.id, grant, closed,
        elapsed: Math.round(performance.now() - record.at), dropped: record.dropped,
      });
      if (events.length) tx.objectStore('segments').put({id: record.id, seq: record.seq, events});
      await done;
      record.events.splice(0, events.length);
      if (events.length) ++record.seq;
      record.savedGrant = grant;
      if (closed && !record.events.length && grant === record.grant) {
        if (writers.delete(record)) record.release();
        nextUpload = 0;
      }
    })().catch(error => console.warn('netplay recording local save', error)).finally(() => { record.saving = undefined; });
    return record.saving;
  };

  const upload = async (db, record) => {
    const segments = await result(db.transaction('segments').objectStore('segments').getAll(range(record.id)));
    const events = segments.flatMap(segment => segment.events);
    if (!record.closed) events.push(['end', 'interrupted', record.elapsed, record.dropped]);
    const encoder = new TextEncoder();
    let seq = 0, index = 0;
    while (index < events.length) {
      if (writers.size) return;
      const batch = [];
      let size = 0;
      while (index < events.length) {
        const text = JSON.stringify(events[index]);
        const bytes = encoder.encode(text).byteLength + 1;
        if (batch.length && size + bytes > 240_000) break;
        batch.push(text);
        size += bytes;
        ++index;
      }
      if (seq >= (record.uploaded ?? 0)) {
        controller = new AbortController();
        const timeout = setTimeout(() => controller?.abort(), 15_000);
        try {
          const response = await fetch('/api/netplay-recordings/upload', {
            method: 'POST',
            headers: {'Content-Type': 'application/json', 'X-Netplay-Recording-Grant': record.grant},
            body: `{"seq":${seq},"events":[${batch.join(',')}]}`,
            signal: controller.signal,
          });
          if (!response.ok) throw new Error(`HTTP ${response.status}`);
        } finally {
          clearTimeout(timeout);
          controller = undefined;
        }
        record.uploaded = seq + 1;
        const tx = db.transaction('outbox', 'readwrite');
        const done = committed(tx);
        tx.objectStore('outbox').put(record);
        await done;
      }
      ++seq;
    }
    const tx = db.transaction(['outbox', 'segments'], 'readwrite');
    const done = committed(tx);
    tx.objectStore('outbox').delete(record.id);
    tx.objectStore('segments').delete(range(record.id));
    await done;
  };

  const tick = () => {
    for (const record of writers) {
      if (!record.ended && !record.grant) record.requestGrant();
      save(record);
    }
    if (writers.size || uploading || !navigator.onLine || performance.now() < nextUpload) return;
    nextUpload = performance.now() + 5000;
    uploading = (async () => {
      const db = await open();
      const records = await result(db.transaction('outbox').objectStore('outbox').getAll());
      for (const record of records) {
        if (writers.size) return;
        if (!record.grant) continue;
        await navigator.locks.request('netplay-recording:' + record.id, {ifAvailable: true}, async lock => {
          if (!lock || writers.size) return;
          // The outbox entry may have changed while another tab held the lock.
          const latest = await result(db.transaction('outbox').objectStore('outbox').get(record.id));
          if (latest) await upload(db, latest);
        });
      }
    })().catch(() => {}).finally(() => { uploading = undefined; });
  };
  setInterval(tick, 1000);
  return {
    start(record) {
      record.id = crypto.randomUUID();
      record.seq = 0;
      const hold = new Promise(resolve => { record.release = resolve; });
      record.lock = new Promise((resolve, reject) => {
        navigator.locks.request('netplay-recording:' + record.id, async () => {
          resolve();
          await hold;
        }).catch(reject);
      });
      writers.add(record);
      controller?.abort();
      tick();
    },
    save,
    async flush() {
      for (const record of writers) {
        await record.saving;
        if (writers.has(record)) await save(record);
      }
    },
  };
}

const netplayRecordingOutbox = createNetplayRecordingOutbox();

function createAvatarReader(paths, origin) {
  const avatars = new Map();
  return (path, pointer, size) => {
    if (!paths.has(path)) return 0;
    if (!avatars.has(path)) {
      const source = new URL(path, origin);
      if (source.origin !== new URL(origin).origin) return 0;
      avatars.set(path, null);
      fetch(source).then(response => response.blob()).then(createImageBitmap).then(image => {
        const canvas = new OffscreenCanvas(size, size);
        const ctx = canvas.getContext('2d');
        const crop = Math.min(image.width, image.height);
        ctx.drawImage(image, (image.width - crop) / 2, (image.height - crop) / 2, crop, crop, 0, 0, size, size);
        image.close();
        avatars.set(path, ctx.getImageData(0, 0, size, size).data);
      }).catch(() => {});
    }
    const bytes = avatars.get(path);
    if (!bytes) return 0;
    engine.HEAPU8.set(bytes, pointer);
    return 1;
  };
}

function createGameServices(path, workId, runtimeBase, switchSpace) {
  if (!path) return;
  try { importScripts(new URL(path, runtimeBase).href); }
  catch { return; }
  if (typeof self.createEasyRpgGameServices !== 'function') return;
  const send = self.createEasyRpgGameServices(workId);
  const responses = new Map(), assets = new Set();
  let sequence = 0;
  return {
    request(name, payload) {
      const id = ++sequence;
      Promise.resolve().then(() => name === 'netplay.space'
        ? {data: {selected: switchSpace(JSON.parse(payload).space)}}
        : send(name, JSON.parse(payload))).then(result => {
        for (const asset of result.avatars ?? []) assets.add(asset);
        responses.set(id, JSON.stringify(result.data));
      }).catch(() => responses.set(id, '{"error":"unavailable"}'));
      return id;
    },
    take(id) {
      const value = responses.get(id);
      responses.delete(id);
      return value;
    },
    avatar: createAvatarReader(assets, location.origin),
  };
}

// Spectators use the directory, never the input transport or its ACKs.
// Each player keeps one byte per local frame until the next match. Even
// on direct RTC the confirmed prefix can be published on first demand.
function createNetplayWatch(directory, control, exitSeat) {
  let key;
  let enabled = false, advanced = false, available = false, room, dirty = false, rejected, preview;
  let history, request, timer, stream, update;
  const send = (socket, message) => {
    if (socket?.readyState !== WebSocket.OPEN) return false;
    socket.send('watch:' + JSON.stringify(message));
    return true;
  };
  const stop = () => {
    clearTimeout(timer);
    request = timer = undefined;
  };
  function flush() {
    timer = undefined;
    const socket = directory();
    if (!available || !history?.start || request?.match !== history.match) return;
    const {match, inputs, checks, through} = history;
    if (socket?.readyState !== WebSocket.OPEN) return;
    if (socket.bufferedAmount > 4096) {
      timer = setTimeout(flush, 100);
      return;
    }
    if (!request.header) {
      send(socket, {op: 'head', match, start: history.start});
      request.header = true;
    }
    if (request.rounds && history.round && request.round !== history.round.frame) {
      send(socket, {op:'round', match, round:history.round});
      request.round = history.round.frame;
    }
    const first = request.first;
    const end = Math.min(through + 1, first + 1024);
    if (end <= first) return;
    // Prefix the input bytes with the first frame and any 60-frame digests.
    const from = Math.ceil(first / 60);
    const n = Math.ceil(end / 60) - from;
    const bytes = new Uint8Array(12 + n * 4 + end - first);
    const view = new DataView(bytes.buffer);
    view.setUint32(0, match, true);
    view.setUint32(4, first, true);
    view.setUint32(8, n, true);
    for (let i = 0; i < n; ++i) view.setUint32(12 + i * 4, checks[from + i], true);
    bytes.set(inputs.subarray(first, end), 12 + n * 4);
    socket.send(bytes);
    request.first = end;
    if (end <= through) timer = setTimeout(flush, 40);
  }
  function publish() {
    if (request && timer === undefined) timer = setTimeout(flush, 0);
  }
  function fail() {
    if (stream) {
      if (stream.round && room?.seat === 0) {
        // Keep the subscription, but restart from the original confirmed
        // inputs if the compact round reset did not agree with the players.
        send(directory(), {op:'resume', id:room.id, instance:room.instance,
          match:stream.match, next:0, full:true});
      }
      update = {match: stream.match, aborted: true};
      stream = undefined;
      dirty = true;
    }
  }
  function readInputs(data) {
    if (!stream || data.byteLength < 12) return;
    const view = new DataView(data);
    if (view.getUint32(0, true) !== stream.match) return;
    const first = view.getUint32(4, true), n = view.getUint32(8, true);
    const offset = 12 + n * 4, count = (data.byteLength - offset) / 2;
    if (!Number.isInteger(count) || count <= 0 || first + count > 216001 ||
        n !== Math.ceil((first + count) / 60) - Math.ceil(first / 60)) return fail();
    if (first > stream.next) return fail();
    for (let i = 0; i < n; ++i)
      stream.checks[Math.ceil(first / 60) + i] = view.getUint32(12 + i * 4, true);
    if (stream.next >= first + count) return;
    update ??= {match: stream.match};
    update.frames ??= [];
    for (let i = stream.next - first; i < count; ++i)
      update.frames.push(view.getUint16(offset + i * 2, true));
    stream.next = first + count;
    dirty = true;
  }
  function receive(data) {
    if (data instanceof ArrayBuffer) {
      readInputs(data);
      return true;
    }
    if (typeof data !== 'string' || !data.startsWith('watch:')) return false;
    let message;
    try { message = JSON.parse(data.slice(6)); } catch { return true; }
    switch (message?.op) {
      case 'hello':
        available = true;
        if (room?.seat === 0) send(directory(), {op:'resume', id:room.id, instance:room.instance,
          match:stream?.match, next:stream?.next});
        break;
      case 'state':
        if (message.seat === 0 && room?.seat > 0) {
          exitSeat();
          stop();
          history = undefined;
        }
        if (message.seat) stream = update = undefined;
        if (message.seat || message.pair !== room?.pair || message.phase === 'waiting') preview = undefined;
        room = message;
        dirty = true;
        break;
      case 'crowd':
        if (room && room.instance === message.instance && room.seat) {
          room.count = message.count;
          dirty = true;
        }
        break;
      case 'closed':
      case 'rejected':
        if (!room?.seat) {
          room = stream = update = preview = undefined;
          rejected = message.reason;
          dirty = true;
        }
        break;
      case 'publish':
        stop();
        if (message.match && Number.isInteger(message.first) && message.first >= 0) {
          request = message;
          publish();
        }
        break;
      case 'preview':
        if (advanced && room?.seat === 0 && room.phase === 'select' && room.instance === message.instance &&
            room.pair === message.pair) {
          preview = message.start;
          dirty = true;
        }
        break;
      case 'begin':
        if (room?.seat === 0 && stream?.match !== message.match) {
          if (preview?.seed !== message.match || message.round) preview = undefined;
          stream = {match:message.match, next:message.round?.frame ?? 0, checks:[], round:!!message.round};
          update = {match:message.match, start:message.start, players:message.players, round:message.round};
          dirty = true;
        }
        break;
      case 'end':
        if (stream && stream.match === message.match) {
          if (!message.terminal) fail();
          else {
            update ??= {match:stream.match};
            update.terminal = message.terminal;
            update.outcome = message.outcome;
            dirty = true;
          }
        }
        break;
    }
    return true;
  }
  function bind() {
    if (enabled) send(directory(), {op:'bind', key, advanced});
  }
  function clear() {
    stop();
    history = stream = update = rejected = room = preview = undefined;
    dirty = true;
  }
  function watch(command) {
    if (!command) {
      if (!dirty) return;
      const change = {room:room ?? null, rejected, stream:update, preview};
      dirty = false;
      update = rejected = undefined;
      return change;
    }
    switch (command.op) {
      case 'enable':
        if (!enabled) {
          advanced = command.advanced === true;
          enabled = true;
          key = crypto.randomUUID().replaceAll('-', '').slice(0, 24);
          bind();
        }
        break;
      case 'join':
        if (!available || !send(directory(), command)) {
          rejected = 'closed';
          dirty = true;
        }
        break;
      case 'exit':
        send(directory(), {op:'exit'});
        clear();
        break;
      case 'arena':
        if (room?.seat && room.phase === 'select') send(directory(), {...command, pair:room.pair});
        break;
      case 'restart':
        if (stream?.round) fail();
        break;
      case 'played':
        if (stream?.match === command.match) stream = update = undefined;
        break;
      case 'setup':
      case 'bench':
        if (room?.seat && (command.op !== 'bench' || available))
          send(control(), {...command, pair:room.pair});
        break;
    }
  }
  return {
    get enabled() { return enabled; },
    get advanced() { return advanced; },
    get skipOpening() { return room?.seat === 0 && !preview; },
    get key() { return enabled ? key : undefined; },
    get watching() { return room?.seat === 0; },
    get publishing() { return room?.seat > 0 && room.modern; },
    watch, bind, receive, clear,
    offline() {
      available = false;
      stop();
      dirty = true;
      if (room?.seat) {
        room.count = 0;
      }
    },
    open(match) {
      history = {match, inputs:new Uint8Array(216001), checks:[], sent:0, through:-1};
      if (request && request.match !== match) stop();
    },
    start(match, start) {
      if (history?.match !== match) return;
      history.start = start;
      publish();
    },
    round(frame, first, second, maniacSeed, rng) {
      if (!advanced || !history?.start) return;
      history.round = {frame, first, second, maniacSeed, rng};
      publish();
    },
    local(match, frame, input) {
      if (history?.match !== match || frame !== history.sent + 1 || frame >= history.inputs.length) return;
      history.inputs[frame] = input;
      history.sent = frame;
    },
    progress(match, frame, terminal = false) {
      if (history?.match !== match) return;
      history.through = Math.min(frame, history.sent);
      if (request && (terminal || history.through + 1 - request.first >= 12)) publish();
    },
    check(frame, digest) { if (history) history.checks[frame / 60] = digest; },
    verify(frame, digest) {
      const expected = stream?.checks[frame / 60];
      if (expected !== undefined && expected !== digest) fail();
    },
  };
}

// Only this projection knows the positional v1 recording fields. A v2
// title may omit the legacy arguments entirely.
function projectLegacyStart(first, second, rounds, blind) {
  return rounds ? {fighters: [first, second], rounds, blind} : {};
}

// Independent of the paired transport. A legacy endpoint must reject the JSON
// handshake before seating anyone, even if it ignores the kaiParty query.
function createPartyNetplay(endpoint, rtcSupported = false, refresh) {
  if (!endpoint || typeof WebSocket !== 'function') return;
  let base;
  try { base = new URL(endpoint); } catch { return; }
  if (base.protocol === 'https:') base.protocol = 'wss:';
  if (base.protocol === 'http:') base.protocol = 'ws:';
  if (!['ws:', 'wss:'].includes(base.protocol)) return;
  base.searchParams.set('kaiParty', '1');
  base.searchParams.set('roomAccess', '1');

  // Only the authenticated host can renew a ticket. Never send a resume
  // token or a pending write to a different service or work.
  let renewing;
  function ticketScope(path) {
    const ticket = /^(.*\/identity\/)([\w-]+)\.[\w-]+\/$/.exec(path);
    if (!ticket) throw new Error('Missing party ticket');
    // Compare the host's grants, excluding expiry. The server verifies the signature.
    const [user, room, access, , team, rules] = JSON.parse(atob(ticket[2].replace(/-/g, '+').replace(/_/g, '/')));
    return JSON.stringify([ticket[1], user, room, access, team, rules]);
  }
  function renew() {
    if (!renewing) renewing = refresh().then(value => {
      const url = new URL(value);
      if (url.protocol === 'https:') url.protocol = 'wss:';
      if (url.protocol === 'http:') url.protocol = 'ws:';
      if (url.origin !== base.origin || url.username || url.password ||
          ticketScope(base.pathname) !== ticketScope(url.pathname)) return false;
      base.pathname = url.pathname;
      return true;
    }).catch(() => false).finally(() => { renewing = undefined; });
    return renewing;
  }

  const integer = (n, lo = 0, hi = 2147483647) => Number.isInteger(n) && n >= lo && n <= hi;
  const value = n => integer(n, -2147483648);
  let socket, timer, address, join, state, token, ready, lastMessage, deadline;
  let lastFinish, end, pull, live, received, complete, missing, pending, firstPending, queued, sent;
  let watchResume = false, resultResume = false;
  let inputTimer, replacement;
  let v2;
  let nextPolicy = 0, policy = 0, routes;
  const releaseRoutes = () => {
    if (!routes) return;
    state.via_rtc = routes.get('via_rtc');
    state.direct = routes.get('peak');
    routes.close();
    routes = undefined;
  };
  const messages = [], poses = new Map(), shared = new Map();
  // Social commands share the authenticated socket, never the rollback queue.
  // Replies are correlated with the latest request, even across a zone change.
  let epoch, serial, zoneStart, answer, turn, request;
  let rosterVersion, snapshot, sequence, repairing, snapshotTimer;
  const nextVersion = n => n % 2147483647 + 1;
  const zoneTypes = ['entity', 'attr', 'clock', 'wallet'];
  const entities = new Map(), attributes = new Map(), clocks = new Map(), events = [];
  function resetZone() {
    clearTimeout(snapshotTimer);
    snapshot = undefined;
    repairing = false;
    sequence = 0;
    entities.clear();
    attributes.clear();
    clocks.clear();
  }
  function resetExtensions() {
    resetZone();
    rosterVersion = zoneStart = serial = epoch = 0;
    answer = turn = request = [];
    events.length = 0;
  }
  function watchSnapshot() {
    clearTimeout(snapshotTimer);
    snapshotTimer = setTimeout(() => repairing ? close(9) : repairZone(), 4000);
  }
  function repairZone() {
    snapshot = undefined;
    if (!repairing) {
      repairing = true;
      watchSnapshot();
      if (!send({op: 'resync', epoch})) close(9);
    }
  }
  function roster(packet) {
    // Seats are compacted on departure. Only negative entity IDs are
    // avatars. Keep monsters, attributes, interpolation and clocks intact.
    poses.clear();
    messages.length = 0;
    turn = request = [];
    const {removed, count, roster: version} = packet;
    const gap = rosterVersion && (version !== nextVersion(rosterVersion) ||
      count !== state.count + (removed ? -1 : 1));
    const first = !rosterVersion;
    rosterVersion = version;
    if (first || packet.repair === 1) {
      snapshot = undefined;
      watchSnapshot();
      return;
    }
    if (gap || snapshot) return repairZone();
    if (!removed) return;
    const moved = [];
    for (const [id, avatar] of entities) {
      if (id > -removed) continue;
      entities.delete(id);
      const fields = attributes.get(id);
      attributes.delete(id);
      if (id === -removed) continue;
      avatar.data[0] = avatar.last[0] = id + 1;
      moved.push([id + 1, avatar, fields]);
    }
    for (const [id, avatar, fields] of moved) {
      entities.set(id, avatar);
      if (fields) attributes.set(id, fields);
    }
  }
  function receiveSnapshot(p) {
    if (!join.zoneBatch || !state.world || p.epoch !== epoch) return;
    if (!integer(p.seq, 1) || !integer(p.total, 1, 64) || !integer(p.page, 0, p.total - 1) ||
        !Array.isArray(p.rows)) return close(5);
    if (rosterVersion && p.version !== rosterVersion) return repairZone();
    if (!p.page) {
      if (sequence && !repairing && p.seq !== nextVersion(sequence)) return repairZone();
      snapshot = {seq: p.seq, total: p.total, page: 0, rows: []};
      watchSnapshot();
    }
    if (!snapshot || p.seq !== snapshot.seq || p.total !== snapshot.total ||
        p.page !== snapshot.page) return repairZone();
    if (snapshot.rows.length + p.rows.length > 3072) return close(10);
    for (const row of p.rows) {
      if (!Array.isArray(row) || !integer(row[0], 0, 3) ||
          row.length !== [7, 4, 4, 2][row[0]] || !row.every(value)) return close(5);
      snapshot.rows.push(row);
    }
    if (++snapshot.page !== snapshot.total) return;
    // All pages are checked before replacing the visible zone in one task.
    const {rows, seq} = snapshot;
    resetZone();
    sequence = seq;
    for (const [type, ...values] of rows) {
      update({name: zoneTypes[type], values, epoch});
      if (state.phase < 0) return;
    }
  }
  function update(p) {
    if (p.seq !== undefined && zoneTypes.includes(p.name)) {
      if (p.epoch !== epoch) return;
      if (snapshot || repairing || !sequence || p.seq !== nextVersion(sequence)) return repairZone();
      sequence = p.seq;
    }
    const v = p.values;
    if (!Array.isArray(v) || v.length > 6 || !v.every(value)) return close(5);
    if (p.op === 'reply') {
      if (p.serial === serial && serial > zoneStart && value(p.status)) {
        state.status = p.status;
        answer = v;
      }
      return;
    }
    const [id, a, b] = v;
    if (p.name === 'turn' && v.length === 3) {
      turn = v;
      request = [];
    } else if (p.name === 'request' && v.length === 4 && state.host) {
      request = v;
    } else if (p.name === 'event' && v.length === 6) {
      if (events.length >= 256) return close(10);
      events.push(v);
    } else if (p.name === 'wallet' && v.length === 1) {
      state.wallet = id;
    } else if (p.epoch !== epoch) return;
    else if (p.name === 'entity' && v.length === 6) {
      if (!v[5]) {
        entities.delete(id);
        attributes.delete(id);
      } else {
        if (!entities.has(id) && entities.size >= 1024) return close(10);
        entities.set(id, {data: v, last: entities.get(id)?.data ?? v, at: performance.now()});
      }
    } else if (p.name === 'clock' && v.length === 3) {
      if (!clocks.has(id) && clocks.size >= 64) return close(10);
      if (a || b) clocks.set(id, [a, b]);
      else clocks.delete(id);
    } else if (p.name === 'attr' && v.length === 3 && entities.has(id)) {
      const fields = attributes.get(id) ?? new Map();
      if (b && !fields.has(a) && fields.size >= 16) return close(10);
      if (b) fields.set(a, b);
      else fields.delete(a);
      attributes.set(id, fields);
    }
  }
  function query(name, id, field) {
    switch (name) {
      case 'turn': return turn;
      case 'request': return request;
      case 'event': return events.shift() ?? [];
      case 'answer': return answer;
      case 'entity': return entities.get(id)?.data.slice(1) ?? [];
      case 'clock': return clocks.get(id) ?? [];
      case 'get_attr': return [attributes.get(id)?.get(field) ?? 0];
      case 'smooth': {
        // Render-only interpolation in pixels for stock 16px RM tiles.
        const entity = entities.get(id);
        if (!entity) return [];
        const {last, data, at} = entity;
        const t = field > 0 ? Math.min(1, (performance.now() - at) / field) : 1;
        const pixel = i => Math.round(16 * (last[i] + (data[i] - last[i]) * t));
        return [pixel(1), pixel(2), data[3], 1];
      }
      default: return [];
    }
  }
  function command(name, args) {
    answer = [];
    if (state.phase !== 2 || !state.world || serial === 2147483647) {
      state.status = -3;
      return false;
    }
    state.status = 0;
    if (!send({op: 'command', serial: ++serial, name, args})) {
      state.status = -9;
      return false;
    }
    return true;
  }
  const resetMatch = () => {
    stopInputWatch();
    releaseRoutes();
    state.direct = state.via_rtc = 0;
    lastFinish = end = undefined;
    live = pull = watchResume = resultResume = false;
    complete = queued = sent = 0;
    received = [];
    pending = new Map();
    firstPending = Infinity;
    unacked.clear();
  };
  const unacked = new Map();
  const detach = leave => {
    stopInputWatch();
    releaseRoutes();
    clearTimeout(timer);
    const old = socket;
    socket = undefined;
    if (!old) return;
    if (leave && old.readyState === WebSocket.OPEN) {
      try { old.send('{"op":"leave"}'); } catch { /* already disconnected */ }
    }
    old.close();
  };
  const close = (error = 0) => {
    detach(true);
    nextPolicy = 0;
    state = {phase: error ? -1 : 0, error};
    v2?.onMatch(null);
    token = undefined;
    ready = [];
    messages.length = 0;
    poses.clear();
    shared.clear();
    resetExtensions();
    resetMatch();
  };
  close();
  const send = packet => {
    if (socket?.readyState !== WebSocket.OPEN) return false;
    if (socket.bufferedAmount > 262144) {
      close(10);
      return false;
    }
    try {
      socket.send(JSON.stringify(packet));
      return true;
    } catch {
      disconnected();
      return false;
    }
  };

  // In order per seat, but one seat can be many frames ahead of another.
  // Retain the first incomplete frame across reconnects and ignore its
  // already-delivered columns when the server retransmits a complete row.
  function enqueue(seat, frame, keys) {
    if (!integer(seat, 1, state.count) || !integer(frame) || !integer(keys, 0, 255)) return close(5);
    if (frame < received[seat - 1]) return;
    if (frame !== received[seat - 1] || frame - complete > 256 || queued >= 262144) return close(10);
    if (seat === state.self) {
      if (unacked.get(frame) !== keys) return close(8);
      unacked.delete(frame);
    }
    routes?.confirm(seat, frame, keys);
    received[seat - 1]++;
    if (frame === complete && --missing === 0) {
      complete++;
      for (const next of received) if (next === complete) missing++;
    }
    if (!pending.has(frame)) pending.set(frame, {samples: [], index: 0});
    pending.get(frame).samples.push([seat, frame, keys]);
    firstPending = Math.min(firstPending, frame);
    queued++;
  }
  function requestPage() {
    if (!state.role || state.phase !== 4 || live || pull || end || queued > 32 * state.count) return;
    pull = send({op: 'pull', frame: complete, match: state.match});
  }
  function enterRoom(packet) {
    const {phase, count, self, host, mode, match, seed} = packet;
    if (!integer(phase, 2, 5) || !integer(count, 1, 262144) || !integer(self, 0, count) ||
        (join.role === 0) !== (self > 0) || mode !== join.mode ||
        (phase >= 3 && (!integer(match, 1, 999999) || !integer(seed, 1, 999999)))) return close(5);
    if (state.role === 1 && state.recovering) {
      // Never reset the viewer onto a new match. Keep already enqueued
      // inputs and pull only rows after the last complete network row.
      if (phase < 4 || match !== state.match || seed !== state.seed || count !== state.count ||
          packet.map !== state.map || packet.watchCursor !== complete) return close(7);
      state.recovering = 0;
      live = pull = false;
    }
    if (packet.endFrame !== undefined) {
      if (!integer(packet.endFrame, 0, 215999)) return close(5);
      // A viewer which stopped too early will never drain another history page.
      if (lastFinish && packet.endFrame !== lastFinish.frame) return close(8);
      state.endFrame = packet.endFrame;
    }
    if (phase === 5 && state.role && !lastFinish) {
      // The server finished before the viewer's map consumed its last frame.
      if (state.phase !== 4 || match !== state.match) return close(7);
      end = packet;
      return;
    }
    if (phase === 2 && state.phase !== 2) { resetMatch(); delete state.endFrame; }
    if (phase === 3 && state.phase !== 3) {
      resetMatch();
      received = new Array(count).fill(0);
      missing = count;
    }
    if (phase >= 4 && (match !== state.match || count !== state.count || self !== state.self)) return close(7);
    if (phase === 5 && (!lastFinish || lastFinish.value !== packet.result ||
        (state.endFrame !== undefined && lastFinish.frame !== state.endFrame))) return close(8);
    if (phase === 2 && mode === 2) {
      if (packet.roster !== undefined) {
        if (!integer(packet.roster, 1) || !integer(packet.removed, 0, count + 1)) return close(5);
        roster(packet);
      }
      state.world = Number(packet.world === 1);
      state.ordered = state.world;
      state.team = integer(packet.team, 0, 999999) ? packet.team : 0;
      state.archive = Number(packet.archive === 1);
      state.persistent = Number(packet.persistent === 1);
    }
    if (join.op === 'match2') {
      if (packet.v2 !== 1 || !integer(packet.delay,0,8) || !integer(packet.window,0,8) ||
          !integer(packet.audience,0,512) || !integer(packet.min,1) || !integer(packet.max,1)) return close(3);
      if (state.role === 1 && phase === 4) watchResume = integer(packet.watchCursor);
      if (!state.role && phase === 4) resultResume = packet.resultResume === 1;
      for (const key of ['rules','min','max','delay','window','audience']) state[key] = packet[key];
    }
    if (packet.token) token = packet.token;
    ready = Array.isArray(packet.ready) ? packet.ready : [];
    Object.assign(state, {phase, count, self, mode, host: host ? 1 : 0, match: match || 0,
      seed: seed || 0, map: packet.map || 0, result: packet.result || 0, error: packet.error || 0});
    if (phase === 5) {
      stopInputWatch();
      state.recovering = 0;
      releaseRoutes();
    }
    if (join.op === 'match2') v2.onMatch(packet);
    requestPage();
  }
  function receive(data) {
    if (typeof data !== 'string' || data.length > 524288) return close(10);
    let p;
    try { p = JSON.parse(data); } catch { return close(5); }
    if (!p || typeof p.op !== 'string') return close(5);
    lastMessage = performance.now();
    if (p.op === 'drain' && integer(p.id, 1)) return send({op: 'ack', id: p.id});
    if (p.op === 'control' && join.op === 'match2') return v2.onMatch(p);
    if (p.op === 'snapshot') return receiveSnapshot(p);
    if (p.op === 'update' || p.op === 'reply') return update(p);
    if (p.op === 'room') return enterRoom(p);
    if (p.op === 'route') {
      if (!join.hybrid || p.match !== state.match || state.recovering ||
          (state.phase !== 3 && state.phase !== 4)) return;
      if (p.kind !== 'peers') return routes?.signal(p);
      if (routes || !Array.isArray(p.seats) || !p.seats.length || p.seats.length > 4 ||
          !p.seats.every(n => integer(n, 1, state.count) && n !== state.self) ||
          new Set(p.seats).size !== p.seats.length) return;
      const iceServers = ['localhost', '127.0.0.1', '[::1]'].includes(base.hostname)
        ? [] : [{urls: ['stun:stun.cloudflare.com:3478', 'stun:stun.nextcloud.com:443']}];
      routes = createPartyRoutes(state.match, state.self, p.seats, policy, iceServers,
        packet => socket?.bufferedAmount < 65536 && send(packet),
        (seat, frame) => state.phase === 4 && frame >= received[seat - 1] && frame <= complete + 64);
      return;
    }
    if (p.op === 'error') {
      state.error = integer(p.error, 1) ? p.error : 5;
      if (p.fatal) close(state.error);
      return;
    }
    if (p.op === 'pong') return;
    if (p.op === 'message' && integer(p.from, 1, state.count) && value(p.value)) {
      if (messages.length >= 256) return close(10);
      messages.push([p.from, p.value]);
    } else if (p.op === 'poses' && join.poseBatch) {
      if (!Array.isArray(p.rows) || p.rows.length > state.count) return close(5);
      for (const row of p.rows) {
        if (!Array.isArray(row) || row.length !== 4 || !integer(row[0], 1, state.count) ||
            !row.every(value) || !integer(row[3], 0, 9)) return close(5);
        if (row[0] !== state.self) poses.set(row[0], row.slice(1));
      }
    } else if (p.op === 'pose' && integer(p.seat, 1, state.count) && value(p.x) && value(p.y) && value(p.dir)) {
      poses.set(p.seat, [p.x, p.y, p.dir]);
    } else if (p.op === 'gone') {
      poses.delete(p.seat);
    } else if (p.op === 'clear') {
      poses.clear();
      if (p.roster || p.epoch === epoch) {
        resetZone();
        if (rosterVersion) watchSnapshot();
      }
      if (p.roster) {
        messages.length = 0;
        turn = request = [];
      }
    } else if ((p.op === 'shared' || p.op === 'cas') && integer(p.key) && value(p.value)) {
      if (!p.value) shared.delete(p.key);
      else {
        if (!shared.has(p.key) && shared.size >= 256) return close(10);
        shared.set(p.key, p.value);
      }
      if (p.op === 'cas') state.casStatus = p.status === 1 ? 1 : -1;
    } else if (state.phase === 4 && p.op === 'resumed' && state.recovering) {
      if (!integer(p.next, 0, sent)) return close(7);
      state.recovering = 0;
      for (const [frame, keys] of unacked) {
        if (frame >= p.next && !send({op: 'input', match: state.match, frame, keys})) return;
      }
      if (lastFinish) send(lastFinish);
      watchInputs();
    } else if (state.phase === 4 && p.match === state.match) {
      if (p.op === 'input') {
        enqueue(p.seat, p.frame, p.keys);
      } else if (p.op === 'inputs') {
        if (!join.batch || state.mode !== 1 || !Array.isArray(p.inputs) ||
            !p.inputs.length || p.inputs.length > 16) return close(5);
        for (const entry of p.inputs) {
          if (!Array.isArray(entry) || entry.length !== 3) return close(5);
          enqueue(...entry);
          if (state.phase < 0) return;
        }
      } else if (p.op === 'frames') {
        if (!Array.isArray(p.frames) || p.frames.length > 128 || !integer(p.start)) return close(5);
        for (let i = 0; i < p.frames.length; i++) {
          const row = p.frames[i];
          if (!Array.isArray(row) || row.length !== state.count) return close(5);
          for (let seat = 1; seat <= row.length; seat++) {
            enqueue(seat, p.start + i, row[seat - 1]);
            if (state.phase < 0) return;
          }
        }
        pull = false;
        live = !!p.live;
        requestPage();
      }
    }
  }

  function stopInputWatch() {
    clearTimeout(inputTimer);
    inputTimer = undefined;
    const old = replacement;
    replacement = undefined;
    old?.close();
  }
  function resumeRequest() {
    const modern = join.op === 'match2';
    const result = resultResume && lastFinish;
    return {op: modern ? 'resume2' : 'resume', token, match: state.match,
      ...(modern && {mode: join.mode}), frame: result ? Math.min(complete, result.frame + 1) : complete,
      ...(result && {resultFrame: result.frame})};
  }
  function waitingForInput() {
    return state.phase === 4 && !state.recovering && token && join.op === 'match2' &&
      state.mode === 1 && (lastFinish ? resultResume : sent > complete);
  }
  function watchInputs() {
    if (inputTimer !== undefined || !waitingForInput()) return;
    inputTimer = setTimeout(checkInputs, 100);
  }
  function checkInputs() {
    inputTimer = undefined;
    if (!waitingForInput()) return;
    const quiet = performance.now() - lastMessage;
    if (quiet < 100) return watchInputs();
    // A missing remote seat can stall the row even on a healthy connection.
    // Check liveness before trying a different socket, including at the last row.
    if (quiet < 200) {
      if (send({op: 'ping'})) watchInputs();
      return;
    }
    const since = lastMessage;
    let next;
    try { next = replacement = new WebSocket(address); } catch { return watchInputs(); }
    const cancel = () => {
      if (replacement !== next) return;
      stopInputWatch();
      if (waitingForInput()) inputTimer = setTimeout(checkInputs, 500);
    };
    inputTimer = setTimeout(cancel, 1500);
    next.onerror = next.onclose = cancel;
    next.onopen = () => {
      if (replacement !== next) return;
      if (lastMessage !== since || !waitingForInput()) return cancel();
      // Keep the seat and uplink until the server accepts the handoff.
      // A full pool or a rejected ticket must not evict the original socket.
      next.onmessage = ({data}) => {
        if (replacement !== next) return;
        if (typeof data !== 'string' || data.length > 524288) return cancel();
        let packet;
        try { packet = JSON.parse(data); } catch { return cancel(); }
        if (packet?.op !== 'room') return cancel();
        switchSocket(next);
        enterRoom(packet);
      };
      try { next.send(JSON.stringify(resumeRequest())); } catch { cancel(); }
    };
  }
  function switchSocket(next) {
    replacement = undefined;
    detach(false);
    state.recovering = 1;
    deadline = performance.now() + 10000;
    attach(next);
  }
  function disconnected() {
    detach(false);
    if (state.phase === 5 || end) return;
    if (state.phase !== 4 || (state.role ? !watchResume : !token)) return close(state.error || 9);
    const now = performance.now();
    if (!state.recovering) {
      deadline = now + 10000;
      state.recovering = 1;
    }
    if (now >= deadline) return close(9);
    timer = setTimeout(connect, Math.min(300, deadline - now));
  }
  async function connect() {
    if (state.recovering && performance.now() >= deadline) return close(9);
    if (refresh) {
      const opening = state;
      const ok = await renew();
      if (opening !== state) return;
      if (!ok) return state.recovering ? disconnected() : close(9);
      if (state.recovering && performance.now() >= deadline) return close(9);
      address.pathname = base.pathname + address.pathname.split('/').pop();
    }
    let current;
    try { current = new WebSocket(address); } catch { return disconnected(); }
    attach(current);
  }
  function attach(current) {
    socket = current;
    lastMessage = performance.now();
    current.onopen = () => {
      if (current !== socket) return;
      if (state.recovering && state.role === 1) {
        send({...join, watchCursor: complete, match: state.match, seed: state.seed, map: state.map});
        return;
      }
      send(state.recovering ? resumeRequest() : join);
    };
    current.onmessage = ({data}) => { if (current === socket) receive(data); };
    current.onclose = current.onerror = () => {
      if (current !== socket) return;
      // The relay may close the superseded connection before the first reply.
      if (replacement?.readyState === WebSocket.OPEN && replacement.onmessage) switchSocket(replacement);
      else disconnected();
    };
    const tick = () => {
      if (current !== socket) return;
      const now = performance.now();
      if (state.recovering && now >= deadline) return close(9);
      const timeout = state.recovering ? 2500 : state.phase === 1 ? 10000 : 15000;
      if (now - lastMessage >= timeout) return disconnected();
      if (current.readyState === WebSocket.OPEN && !state.recovering && !send({op: 'ping'})) return;
      timer = setTimeout(tick, state.recovering ? Math.min(2500, deadline - now) : 5000);
    };
    timer = setTimeout(tick, state.recovering ? Math.min(2500, deadline - lastMessage) : 5000);
  }

  const api = {
    control: send,
    hybrid(value) {
      if (state.phase <= 0) nextPolicy = value === 1 || value === 2 ? value : 0;
    },
    open(room, kind, mode, min, max, role, rules, modern = false) {
      policy = nextPolicy;
      close();
      if (!integer(room, 1, 999999) || !integer(kind, 0, 2) || !integer(mode, 0, 2) ||
          !integer(min, 1) || !integer(max) || (max && min > max) || !integer(role, 0, 2) ||
          !integer(rules)) return close(5);
      address = new URL(base);
      address.pathname = address.pathname.replace(/\/?$/, '/' + room);
      if (modern) address.searchParams.set('kaiDomain',mode ? 'roll' : 'lock');
      join = {op: modern ? 'match2' : 'join', kind, mode, min, max, role, rules, flow: 1};
      if (!role && mode !== 2) join.batch = 1;
      if (policy && rtcSupported && !role && mode === 1 &&
          typeof MessageChannel === 'function' && typeof postMessage === 'function') join.hybrid = 1;
      if (mode === 2) Object.assign(join, {ext: 1, rosterDelta: 1, zoneBatch: 1, poseBatch: 1});
      state = {phase: 1, mode, role};
      connect();
    },
    close: () => close(),
    abort: error => close(error),
    get(field) {
      if (field === 'status' && state.phase !== 2) return -9;
      if (field === 'remaining') return state.recovering ? Math.max(0,Math.ceil((deadline-performance.now())/1000)) : 0;
      if (field === 'available') return 1;
      if (field === 'endFrame') return state.endFrame ?? -1;
      if (routes && (field === 'direct' || field === 'via_rtc')) return routes.get(field);
      if (field === 'direct' && state.phase !== 5) return 0;
      return integer(state[field], -2147483648) ? state[field] : 0;
    },
    isReady(seat) { return ready[seat - 1] ? 1 : 0; },
    ready: value => state.phase === 2 && send({op: 'ready', value: value ? 1 : 0}),
    launch: () => state.phase === 2 && send({op: 'launch'}),
    loaded: map => state.phase === 3 && send({op: 'loaded', map, match: state.match}),
    input(frame, keys) {
      if (state.phase !== 4 || state.role || lastFinish) return false;
      if (frame !== sent || !integer(keys, 0, 255) || unacked.size >= 256) return close(5);
      unacked.set(sent++, keys);
      watchInputs();
      routes?.input(frame, keys);
      return state.recovering || send({op: 'input', match: state.match, frame, keys});
    },
    takeFrame(maxFrame) {
      if (state.phase !== 4) return null;
      // A later packet may fill a gap behind the first inserted Map key.
      // Drain the earliest *available* row without waiting on missing seats.
      if (firstPending <= maxFrame && pending.size) {
        const row = pending.get(firstPending);
        const sample = row.samples[row.index++];
        if (row.index === row.samples.length) {
          pending.delete(firstPending);
          if (!pending.size) firstPending = Infinity;
          else do { firstPending++; } while (!pending.has(firstPending));
        }
        queued--;
        requestPage();
        return sample;
      }
      return routes?.take(maxFrame) ?? null;
    },
    finish(frame, value) {
      if (state.phase !== 4 || lastFinish) return false;
      if (state.endFrame !== undefined && frame !== state.endFrame) return close(8);
      lastFinish = {op: 'finish', match: state.match, frame, value};
      if (state.role) {
        if (end) enterRoom(end);
        return true;
      }
      watchInputs();
      return state.recovering || send(lastFinish);
    },
    reset: () => state.phase === 5 && send({op: 'reset'}),
    send: (to, value) => state.phase === 2 && send({op: 'send', to, value}),
    takeMessage: () => messages.shift() || null,
    zone(value) {
      if (state.phase !== 2) return false;
      poses.clear();
      if (!state.world) return send({op: 'zone', value});
      resetZone();
      if (rosterVersion) watchSnapshot();
      zoneStart = serial;
      answer = [];
      state.status = -7;
      epoch = epoch % 2147483647 + 1;
      return send({op: 'zone', value, epoch});
    },
    pose: (x, y, dir) => state.phase === 2 && send({op: 'pose', x, y, dir}),
    getPose: seat => poses.get(seat) || null,
    cas(key, expected, value) {
      if (state.phase !== 2) return false;
      state.casStatus = 0;
      return send({op: 'cas', key, expected, value});
    },
    command, query,
    shared: key => shared.get(key) ?? 0,
  };
  v2 = api.v2 = createDomainClient(base,api,refresh && renew);
  return api;
}

function createKaiParty(endpoint, rtcSupported, refresh) {
  return createPartyNetplay(endpoint,rtcSupported,refresh) ?? {
    v2:createDomainClient(null,null), get:() => 0, close() {}
  };
}

// V2 runs separate, bounded channels. The event interpreter owns the only
// reference to its request ID. No global "last reply" is used for new games.
function createDomainClient(base, match, renew) {
  const requests = new Map(), channels = new Map(), uncertain = new Map();
  // When a page changes while waiting, discard its variable destinations.
  // Retain a short-lived receipt only. Repeating the same operation in a
  // fresh event must lead to reconciliation, not a second submission.
  const detached = new Map();
  const mutations = new Set(['map cas', 'table play', 'table judge', 'world hit', 'world loot', 'world cas',
    'raid cas', 'build publish', 'notes post', 'notes erase', 'notes flag', 'rank submit', 'ghost publish']);
  const openings = new Set(['map enter', 'table open', 'table create', 'table join', 'world enter',
    'world visit', 'build start', 'build temp']);
  const exits = new Set(['map leave', 'table leave', 'world leave', 'build publish', 'build cancel']);
  const localWorld = new Set(['world info', 'world persistent', 'world zone', 'world who', 'world entity',
    'world smooth', 'world attr', 'world clock', 'raid info']);
  const realm = createRealmsClient();
  const records = createRecordsClient((op, args, id) => request('records', 1, op, args, id));
  const poses = new Map(), keys = new Map(), messages = [], events = [];
  let table = [], map = [], turn = [], asked = [], due = 0;
  let contest = false, waiting, hybrid = false;
  const clock = () => performance.now();
  const valid = x => Number.isInteger(x) && x >= -2147483648 && x <= 2147483647;
  const phase = () => match?.get('phase') || 0;
  function clear(scope) {
    if (scope === 'realm') realm.reset();
    if (scope === 'map') {
      poses.clear();
      keys.clear();
      map = [];
      messages.length = 0;
    }
    if (scope === 'table') {
      table = turn = asked = [];
      events.length = 0;
    }
  }
  function update(scope, name, v) {
    if (scope === 'realm') return realm.update(name, v);
    if (!Array.isArray(v) || v.length > 512 || !v.every(valid)) return false;
    if (scope === 'map') {
      if (name === 'info' && (v.length === 7 || v.length === 8)) {
        if (v.length === 8) {
          // Seats above the departed member shift down by one. The
          // queued messages still carry the old identities.
          const removed = v[7];
          if (v[1] !== map[1] - 1 || removed < 1 || removed > map[1] || removed === map[0]) return false;
          const previous = [...poses];
          poses.clear();
          for (const [seat,pose] of previous) {
            if (seat !== removed) poses.set(seat > removed ? seat - 1 : seat, pose);
          }
          messages.length = 0;
        } else if (!map.length || map[3] !== v[3]) {
          poses.clear();
          messages.length = 0;
        }
        map = v;
      } else if (name === 'crowd' && v.length === 2) {
        if (!map.length || v[0] < 1 || v[0] > map[5] || v[1] < 0 || v[1] > map[1] || v[1] === map[0]) return false;
        map[2] = v[0];
        if (v[1]) poses.delete(v[1]);
      } else if (name === 'message' && v.length === 2) {
        if (messages.length < 256) messages.push([1,...v]);
      } else if (name === 'poses' && !(v.length % 4)) {
        for (let i = 0; i < v.length; i += 4) {
          if (v[i] < 1 || v[i] > map[1]) return false;
          if (v[i] !== map[0]) poses.set(v[i], [1,...v.slice(i + 1, i + 4)]);
        }
      } else if (name === 'keys' && !(v.length % 2)) {
        for (let i = 0; i < v.length; i += 2) {
          if (!v[i + 1]) keys.delete(v[i]);
          else keys.set(v[i], v[i + 1]);
        }
        if (keys.size > 256) return false;
      } else return false;
    } else if (scope === 'table') {
      if (name === 'info' && v.length === 4) table = v;
      else if (name === 'event' && v.length === 6 && events.length < 256) events.push(v);
      else if (name === 'request' && v.length === 4) asked = v;
      else if (name === 'turn' && v.length === 4) {
        table[3] = Number(!!v[2]);
        turn = v[2] ? v : [];
        due = v[3] ? clock() + 1000 * v[3] : 0;
        asked = [];
      } else return false;
    } else return false;
    return true;
  }
  function terminate(c, fault = -9) {
    if (channels.get(c.scope) !== c) return;
    channels.delete(c.scope);
    clear(c.scope);
    clearTimeout(c.timer);
    c.connected(false);
    for (const task of c.inflight.values()) task.done(task.write ? [-11] : [fault]);
    c.inflight.clear();
    try { c.socket.close(); } catch { /* already closed */ }
  }
  function channel(scope, room) {
    const addr = new URL(base);
    addr.pathname = addr.pathname.replace(/\/?$/, '/' + room);
    addr.searchParams.set('kaiDomain', scope);
    const socket = new WebSocket(addr);
    const c = {scope, room, socket, inflight:new Map(), serial:0, last:clock(), joined:false};
    c.linked = new Promise(resolve => { c.connected = resolve; });
    channels.set(scope, c);
    c.send = packet => {
      if (socket.readyState !== 1 || socket.bufferedAmount > 262144) return false;
      try { socket.send(JSON.stringify(packet)); return true; } catch { return false; }
    };
    const tick = () => {
      if (channels.get(scope) !== c) return;
      if (clock() - c.last > 14000 || (c.token && !c.send({op:'ping'}))) return terminate(c);
      if (scope === 'records' && !c.inflight.size && clock() - c.idle > 30000) return terminate(c);
      c.timer = setTimeout(tick,4000);
    };
    c.timer = setTimeout(tick,4000);
    socket.onopen = () => { if (!c.send({op:'link',scope})) terminate(c); };
    socket.onmessage = ({data}) => {
      if (channels.get(scope) !== c) return;
      if (typeof data !== 'string' || data.length > 16384) return terminate(c,-10);
      let p;
      try { p = JSON.parse(data); } catch { return terminate(c,-5); }
      c.last = clock();
      if (p?.op === 'drain' && valid(p.id)) return c.send({op:'ack',id:p.id});
      if (p?.op === 'pong') return;
      if (p?.op === 'error' && valid(p.error)) {
        c.fault = -p.error;
        return terminate(c,c.fault);
      }
      if (!c.token && p?.op === 'linked' && typeof p.token === 'string' && p.token.length === 36) {
        c.token = p.token;
        c.connected(true);
        return;
      }
      if (!c.token) return terminate(c,-3);
      if (p?.op === 'update' && update(scope,p.name,p.values)) return;
      if (p?.op !== 'answer' || !valid(p.serial) || !Array.isArray(p.result) || !p.result.length ||
          p.result.length > 163 || !p.result.every(valid)) return terminate(c,-5);
      const task = c.inflight.get(p.serial);
      if (!task) return;
      c.inflight.delete(p.serial);
      c.idle = clock();
      task.done(p.result);
    };
    socket.onclose = socket.onerror = () => terminate(c);
    return c;
  }
  async function request(scope, room, name, args, id, check) {
    if (!base) return [-3];
    if (!Number.isInteger(room) || room < 1 || room > 999999) return [-5];
    const start = openings.has(name);
    const job = requests.get(id);
    if (!job || job.deadline <= clock()) return [-9];
    if (!channels.has(scope)) {
      if (!start && scope !== 'records' && !check) return [-6];
      if (renew && !await renew()) return [-9];
      if (requests.get(id) !== job || job.result || job.deadline <= clock()) return [-9];
    }
    const c = channels.get(scope) ?? channel(scope,room);
    if (c.room !== room) return [-6];
    if (start && (c.joined || c.joining)) return [-6];
    if (start) c.joining = true;
    job.channel = c;
    if (!c.token && !await c.linked) return [c.fault ?? -9];
    if (channels.get(scope) !== c || requests.get(id) !== job) return [-7];
    if (c.inflight.size >= 64) return [-10];
    const serial = ++c.serial, write = mutations.has(name);
    const result = await new Promise(resolve => {
      const packet = {op:'call',name,args,serial};
      if (check) packet.token = check.token;
      c.inflight.set(serial,{done:resolve,write});
      if (write) job.receipt = {scope,room,token:c.token,serial,key:job.key,owner:id};
      if (!c.send(packet)) {
        c.inflight.delete(serial);
        job.receipt = undefined;
        terminate(c);
        resolve([-9]);
      }
    });
    if (start) {
      c.joining = false;
      c.joined = result[0] === 1;
      if (!c.joined) terminate(c);
    }
    if ((exits.has(name) && result[0] === 1) || (check && !c.joined && scope !== 'records')) terminate(c);
    return result;
  }
  function finishMatch(answer) {
    if (!waiting) return;
    const {resolve} = waiting;
    waiting = undefined;
    resolve(answer);
  }
  function onMatch(packet) {
    if (!contest) return;
    if (!packet) {
      contest = false;
      finishMatch([-(match.get('error') || 9)]);
    } else if (packet.op === 'room' && waiting?.enter) {
      finishMatch([packet.v2 === 1 ? 1 : -3]);
    } else if (packet.op === 'control' && packet.serial === waiting?.id && valid(packet.status)) {
      finishMatch([packet.status]);
    }
  }
  function matchCall(name,args,mapId,id) {
    if (!match) return [-3];
    const [domain,verb] = name.split(' ');
    const enter = ['open','create','join','watch','replay'].includes(verb);
    if (waiting) return [-6];
    if (enter) {
      if (contest || phase() > 0 || channels.has('map') || channels.has('table') || channels.has('realm') ||
          requests.size > 1 || uncertain.size) return [-6];
      const mode = Number(domain === 'roll'), role = verb === 'watch' ? 1 : verb === 'replay' ? 2 : 0;
      const [room,min,max,rules] = args;
      const kind = role ? 2 : ['open','create','join'].indexOf(verb);
      const response = new Promise(resolve => { waiting = {enter:true,id,resolve}; });
      if (mode && hybrid) match.hybrid(1);
      hybrid = false;
      match.open(room,kind,mode,role ? 1 : min,role ? 0 : max,role,role ? min : rules,true);
      contest = phase() > 0;
      if (!contest) finishMatch([-(match.get('error') || 5)]);
      return response;
    }
    if (!contest) return [-6];
    if (name === 'match leave') {
      match.close();
      contest = false;
      return [1];
    }
    const response = new Promise(resolve => { waiting = {id, resolve}; });
    if (!match.control({op:'control',serial:id,name,args:name === 'match loaded' ? [mapId] : args})) finishMatch([-9]);
    return response;
  }
  async function check(original,id) {
    const ref = uncertain.get(original);
    if (!ref) return [-11];
    const reply = await request(ref.scope,ref.room,'check',[ref.serial],id,ref);
    if (reply[0] !== 1 || reply.length < 2) return [-11];
    const result = reply.slice(1);
    if (result[0] !== -11) {
      uncertain.delete(original);
      records.resolve(original,result);
    }
    return result;
  }
  function execute(name,a,mapId,id) {
    const get = key => match?.get(key) ?? 0;
    if (name.startsWith('sys has ')) return [Number(!!base || name === 'sys has ghost')];
    if (name === 'sys check') return check(a[0],id);
    switch (name) {
      case 'match phase': return [phase() < 0 ? -(get('error') || 9) : phase()];
      case 'match info': return ['self','count','host','role','rules'].map(get);
      case 'match rules': return ['min','max','delay','window','audience'].map(get);
      case 'match recovery': return [get('recovering'),get('remaining')];
      case 'match ready_at': return [match?.isReady(a[0]) || 0];
      case 'match result': return [Number(phase() === 5),get('result'),get('endFrame')];
      case 'roll routes': return [get('direct'),get('via_rtc')];
      case 'roll hybrid': case 'roll relay':
        if (!base || contest) return [0];
        hybrid = name === 'roll hybrid';
        return [1];
    }
    const domain = name.split(' ')[0];
    if (['lock','roll','match'].includes(domain)) return matchCall(name,a,mapId,id);
    if (contest && !['notes','rank','ghost'].includes(domain)) return [-6];
    if (contest && (phase() !== 5 || get('role'))) return [-6];
    if (['notes','rank','ghost'].includes(domain)) return records.run(name,a,id);
    if (localWorld.has(name)) return realm.read(name,a);
    switch (name) {
      case 'table info': return table;
      case 'table turn': return turn.length ? [turn[0],turn[1],due ? Math.max(0,Math.ceil((due-clock())/1000)) : 0] : [];
      case 'table ask': { const row = asked; asked = []; return row; }
      case 'table event': return events.shift() ?? [];
      case 'map info': return map.slice(0,5);
      case 'map crowd': return map.length ? [map[2],map[5],map[6]] : [];
      case 'map get': return [keys.get(a[0]) ?? 0];
      case 'map other': return poses.get(a[0]) ?? [];
      case 'map hear': return messages.shift() ?? [];
      case 'map pose': case 'map tell': case 'map say': {
        const c = channels.get('map');
        if (c?.joined) {
          const packet = {op:'call',serial:++c.serial,name,args:a};
          if (name === 'map tell' && a[0]) packet.generation = map[4];
          if (!c.send(packet)) terminate(c);
        }
        return [];
      }
    }
    const scope = domain === 'map' || domain === 'table' ? domain : 'realm';
    if (openings.has(name) && ((scope === 'map' && channels.has('realm')) ||
        (scope === 'realm' && channels.has('map')))) return [-6];
    return request(scope,openings.has(name) ? a[0] : channels.get(scope)?.room ?? 1,name,a,id);
  }
  function expire(id, job) {
    if (requests.get(id) !== job || job.result) return;
    if (job.channel) terminate(job.channel);
    if (waiting?.id === id) match.close();
    job.result = [job.receipt || job.check ? -11 : -9];
  }
  function run(name,args,mapId,id) {
    const bulk = ['world enter','world visit','world go','raid enter','raid leave','ghost publish','ghost load'].includes(name);
    const timeout = bulk ? 29500 : 9500;
    const job = {deadline:clock()+timeout,check:name === 'sys check'};
    if (mutations.has(name)) {
      const scope = name.startsWith('map ') ? 'map' : name.startsWith('table ') ? 'table' :
        /^(rank|notes|ghost) /.test(name) ? 'records' : 'realm';
      const room = scope === 'records' ? 1 : channels.get(scope)?.room;
      job.key = JSON.stringify([scope,room,name,args,name === 'ghost publish' ? records.recording() : 0]);
      const receipt = detached.get(job.key);
      if (receipt) {
        detached.delete(job.key);
        if (receipt.until > clock()) {
          uncertain.set(id,receipt);
          if (name === 'ghost publish') records.transfer(receipt.owner,id);
          return [-11];
        }
        if (name === 'ghost publish') records.abandon(receipt.owner);
      }
    }
    requests.set(id,job);
    let result;
    try { result = execute(name,args,mapId,id); } catch { result = [-9]; }
    if (Array.isArray(result)) {
      requests.delete(id);
      return result;
    }
    job.timer = setTimeout(() => expire(id,job),timeout);
    result.then(answer => { job.result ??= answer; }, () => expire(id,job));
    return null;
  }
  function poll(id) {
    const job = requests.get(id);
    if (!job) return [-9];
    if (!job.result && clock() >= job.deadline) expire(id,job);
    if (!job.result) return null;
    clearTimeout(job.timer);
    requests.delete(id);
    if (job.result[0] === -11 && job.receipt) uncertain.set(id,job.receipt);
    return job.result;
  }
  function drop(id) {
    const job = requests.get(id);
    if (job) {
      clearTimeout(job.timer);
      if (waiting?.id === id) match.close();
      if (job.channel?.joining) terminate(job.channel);
      requests.delete(id);
    }
    const receipt = uncertain.get(id) ?? job?.receipt;
    if (receipt?.key) {
      if (detached.size >= 128) {
        const key = detached.keys().next().value;
        records.abandon(detached.get(key).owner);
        detached.delete(key);
      }
      detached.set(receipt.key,{...receipt,owner:id,until:clock()+60000});
    }
    uncertain.delete(id);
  }
  function reset() {
    for (const id of requests.keys()) drop(id);
    for (const c of channels.values()) terminate(c);
    if (contest) match.close();
    records.reset();
    uncertain.clear();
    detached.clear();
    contest = hybrid = false;
  }
  const active = () => !!(contest || requests.size || uncertain.size || channels.has('map') ||
    channels.has('realm') || channels.has('table'));
  return {run,poll,drop,reset,active,onMatch};
}

// One local recording and one immutable playback cache. Neither samples nor
// point lookups touch the socket. Only completed runs are visible to others.
function createRecordsClient(request) {
  const maxSamples = 3600, page = 40;
  const valid = (x, min = 0, max = 2147483647) => Number.isInteger(x) && x >= min && x <= max;
  const validSample = (values, i, last) => valid(values[i], 0, 215999) &&
    (last < 0 ? values[i] === 0 : values[i] > last) &&
    valid(values[i + 1], -2147483648) && valid(values[i + 2], -2147483648) && valid(values[i + 3], 0, 9);
  let draft, upload, playback, loading;
  function reset() {
    draft = upload = playback = loading = undefined;
  }
  function resolve(requestId, answer) {
    if (upload && upload.id === requestId && answer[0] !== -11) {
      if (answer[0] === 1) draft = undefined;
      upload = undefined;
    }
  }
  async function publish(requestId) {
    if (!draft?.rows.length || upload) return [-6];
    const token = upload = {id: requestId};
    const {course, version, rows} = draft;
    const samples = rows.length / 4;
    let committing = false;
    try {
      for (let offset = 0; offset < samples; offset += page) {
        const end = Math.min(offset + page, samples);
        const reply = await request('ghost chunk',
          [course, version, samples, offset, ...rows.slice(offset * 4, end * 4)], requestId);
        if (upload !== token) return [-7];
        if (reply[0] !== 1 || reply[1] !== end) {
          upload = undefined;
          return [reply[0] === 1 ? -8 : reply[0] === -11 ? -9 : reply[0]];
        }
      }
      committing = true;
      const reply = await request('ghost publish', [course, version, samples], requestId);
      if (upload !== token) return [-7];
      if (reply[0] === 1 && !valid(reply[1], 1)) return [-11];
      resolve(requestId, reply);
      return reply;
    } catch {
      if (upload !== token) return [-7];
      if (committing) return [-11];
      upload = undefined;
      return [-9];
    }
  }
  async function load(args, requestId) {
    if (loading) return [-6];
    if (args.length !== 3 || !valid(args[0], 1, 999999) || !valid(args[1]) || !valid(args[2], 1)) return [-5];
    const token = loading = {};
    const rows = [];
    let last = -1, samples, end;
    try {
      do {
        const offset = rows.length / 4;
        const reply = await request('ghost load', [...args, offset], requestId);
        if (loading !== token) return [-7];
        if (reply[0] !== 1) return [reply[0]];
        if (!offset) {
          samples = reply[1];
          end = reply[2];
          if (!valid(samples, 1, maxSamples) || !valid(end, 0, 215999)) return [-8];
        }
        if (reply[1] !== samples || reply[2] !== end ||
            reply.length !== 3 + 4 * Math.min(page, samples - offset)) return [-8];
        for (let i = 3; i < reply.length; i += 4) {
          if (!validSample(reply, i, last)) return [-8];
          last = reply[i];
          rows.push(last, reply[i + 1], reply[i + 2], reply[i + 3]);
        }
      } while (rows.length < samples * 4);
      if (last !== end) return [-8];
      playback = {last, rows};
      return [1, last];
    } catch {
      return [-9];
    } finally {
      if (loading === token) loading = undefined;
    }
  }
  function run(op, args, requestId) {
    switch (op) {
      case 'ghost begin':
        if (draft || args.length !== 2 || !valid(args[0], 1, 999999) || !valid(args[1])) return [0];
        draft = {id: requestId, course: args[0], version: args[1], rows: [], last: -1};
        return [1];
      case 'ghost sample':
        if (!draft || upload || args.length !== 4 || draft.rows.length >= maxSamples * 4 ||
            !validSample(args, 0, draft.last)) return [0];
        draft.rows.push(...args);
        draft.last = args[0];
        return [1];
      case 'ghost discard':
        if (upload) return [0];
        draft = undefined;
        return [1];
      case 'ghost publish': return publish(requestId);
      case 'ghost load': return load(args, requestId);
      case 'ghost point': {
        if (!playback || !valid(args[0], 0, playback.last)) return [0, 0, 0, 0, 0];
        const rows = playback.rows;
        let lo = 0, hi = rows.length / 4;
        while (lo + 1 < hi) {
          const mid = (lo + hi) >>> 1;
          if (rows[mid * 4] <= args[0]) lo = mid;
          else hi = mid;
        }
        const i = lo * 4;
        return [1, rows[i], rows[i + 1], rows[i + 2], rows[i + 3]];
      }
      case 'ghost clear':
        if (loading) return [0];
        playback = undefined;
        return [1];
      case 'notes post': case 'notes read': case 'notes words': case 'notes erase': case 'notes flag':
      case 'rank submit': case 'rank read': case 'rank mine': case 'ghost find':
        return request(op, args, requestId);
      default: return [-3];
    }
  }
  function transfer(previous,id) {
    if (upload?.id === previous) upload.id = id;
  }
  function abandon(previous) {
    if (upload?.id === previous) {
      // Never turn an indeterminate publication into a second copy.
      draft = upload = undefined;
    }
  }
  return {run, reset, resolve, transfer, abandon, recording:() => draft?.id};
}

// Show a new zone only after its last page arrives. No per-frame polling
// of the server. Roster deltas change actor IDs, not the world definition.
function createRealmsClient() {
  let state, pending;
  const valid = x => Number.isInteger(x) && Math.abs(x) <= 999999;
  const metadata = v => Array.isArray(v) && v.length === 9 && v.every(valid) && v[0] < 0 &&
    v[2] >= v[3] && v[2] <= 512 && v[3] > 0 && v[3] <= v[5] && v[5] <= 512 && v[4] > 0;
  const empty = () => ({entities: new Map(), attributes: new Map(), clocks: new Map(), heroes: []});
  function reset() { state = pending = undefined; }
  function apply(s, rows) {
    if (!Array.isArray(rows) || rows.length > 3072) return false;
    let changed = false;
    for (const row of rows) {
      if (!Array.isArray(row) || !row.every(valid)) return false;
      const [kind, id, a, b] = row;
      if (kind === 0 && row.length === 7 && id) {
        const previous = s.entities.get(id);
        if (!a) {
          s.entities.delete(id);
          s.attributes.delete(id);
        } else {
          if (!previous && s.entities.size >= 640) return false;
          const data = row.slice(2);
          s.entities.set(id, {data, previous: previous?.data ?? data, at: performance.now()});
        }
        if (id < 0 && (!previous || !a)) changed = true;
      } else if (kind === 1 && row.length === 4 && s.entities.has(id)) {
        const attrs = s.attributes.get(id) ?? new Map();
        if (!attrs.has(a) && attrs.size >= 16) return false;
        attrs.set(a, b);
        s.attributes.set(id, attrs);
      } else if (kind === 2 && row.length === 4 && (s.clocks.has(id) || s.clocks.size < 32)) {
        s.clocks.set(id, [a, b]);
      } else return false;
    }
    if (changed) s.heroes = [...s.entities.keys()].filter(id => id < 0).sort((a, b) => b - a);
    return true;
  }
  function update(name, values) {
    if (name !== 'realm' || !Array.isArray(values)) return false;
    const [kind, data, index, total, rows] = values;
    if (kind === 3) { reset(); return true; }
    if (kind === 0) {
      if (!metadata(data) || !valid(index) || !valid(total) || total < 1 || total > 64) return false;
      if (!index) pending = {...empty(), meta: data, next: 0, total};
      if (!pending || pending.next !== index || pending.total !== total ||
          !data.every((x, i) => pending.meta[i] === x) || !apply(pending, rows)) return false;
      if (++pending.next === total) {
        if (!pending.entities.has(data[0]) || pending.heroes.length !== data[3]) return false;
        state = pending;
        pending = undefined;
      }
      return true;
    }
    if (!state || pending) return false;
    if (kind === 1) return apply(state, data);
    if (kind !== 2 || !metadata(data) || data[0] !== state.meta[0] ||
        (index && !apply(state, [index])) || state.heroes.length !== data[3]) return false;
    state.meta = data;
    return true;
  }
  function read(op, args) {
    const [id, field] = args;
    const [me, team, total, count, zone, cap, version, instance, persistent] =
      state?.meta ?? [0, 0, 0, 0, 0, 0, 0, 0, 0];
    switch (op) {
      case 'world info': return [me, team, total, count, zone];
      case 'world persistent': return [persistent];
      case 'world zone': return [count, cap, zone, version];
      case 'raid info': return instance ? [1, instance, zone, count] : [0, 0, 0, 0];
      case 'world who': return state && id > 0 && id <= count ? [1, state.heroes[id - 1]] : [0, 0];
      case 'world entity': return state?.entities.get(id)?.data ?? [0, 0, 0, 0, 0];
      case 'world clock': return state?.clocks.get(id) ?? [0, 0];
      case 'world attr': return [state?.attributes.get(id)?.get(field) ?? 0];
      case 'world smooth': {
        const e = state?.entities.get(id);
        if (!e) return [0, 0, 0, 0];
        const p = field > 0 ? Math.min(1, Math.max(0, performance.now() - e.at) / field) : 1;
        const pixel = i => Math.round(16 * (e.previous[i] + (e.data[i] - e.previous[i]) * p));
        return [1, pixel(1), pixel(2), e.data[3]];
      }
      default: return [-3];
    }
  }
  return {update, read, reset};
}

// The host owns RTCPeerConnection. Use its existing MessagePort bridge, one
// per selected neighbour. The ordered relay remains authoritative. RTC can
// improve rollback predictions but cannot release a frame or affect a replay.
function createPartyRoutes(match, self, seats, policy, iceServers, send, offerHint) {
  const links = new Map();
  let early = 0, peak = 0;
  function directCount() {
    let count = 0;
    for (const link of links.values()) if (link.active) ++count;
    return count;
  }
  const close = link => {
    if (!links.delete(link.seat)) return;
    clearTimeout(link.timer);
    link.port.postMessage({type: 'close'});
    link.port.close();
  };
  const relay = (link, kind, fields) => {
    const packet = {op: 'route', match, to: link.seat, kind, ...fields};
    // Exceeding the relay's byte limit would disconnect the whole seat.
    // Include the JSON envelope and escaped line breaks in the size check.
    if (kind === 'signal' && new TextEncoder().encode(JSON.stringify(packet)).byteLength > 2048) return false;
    return send(packet);
  };
  const push = (link, command, sequence, keys = 0) => {
    const data = new ArrayBuffer(12);
    const view = new DataView(data);
    view.setUint8(0, command);
    view.setUint8(1, keys);
    view.setUint32(4, match);
    view.setUint32(8, sequence);
    link.port.postMessage({type: 'input', data}, [data]);
  };
  // Measure a full round trip to the SAME player over each path. Require
  // consecutive wins before activating direct, but fall back on one timeout.
  function probe(link) {
    const seq = ++link.sequence;
    link.probe = {seq, start: performance.now()};
    push(link, 1, seq);
    if (!relay(link, 'ping', {seq})) return close(link);
    link.timer = setTimeout(() => {
      link.probe = null;
      link.active = false;
      link.wins = 0;
      probe(link);
    }, 1200);
  }
  function measure(link, path, seq) {
    const sample = link.probe;
    if (!sample || sample.seq !== seq || sample[path] !== undefined) return;
    sample[path] = performance.now() - sample.start;
    if (sample.rtc === undefined || sample.relay === undefined) return;
    clearTimeout(link.timer);
    link.probe = null;
    if (policy === 2 || sample.rtc + 1 < sample.relay) {
      link.active = ++link.wins >= 2;
      if (link.active) peak = Math.max(peak, directCount());
    } else {
      link.active = false;
      link.wins = 0;
    }
    link.timer = setTimeout(() => probe(link), seq < 3 ? 150 : 1800);
  }
  function receive(link, data) {
    if (data?.byteLength !== 12) return close(link);
    const view = new DataView(data);
    if (view.getUint32(4) !== match) return;
    const kind = view.getUint8(0), seq = view.getUint32(8);
    if (kind === 1) {
      const now = performance.now();
      if (now - link.lastPing >= 50) {
        link.lastPing = now;
        push(link, 2, seq);
      }
    } else if (kind === 2) measure(link, 'rtc', seq);
    else if (kind === 3 && offerHint(link.seat, seq) && !link.hints.has(seq)) {
      link.hints.set(seq, {keys: view.getUint8(1), taken: false});
      ++early;
    }
  }
  for (const seat of seats) {
    const {port1: port, port2} = new MessageChannel();
    const link = {port, seat, hints: new Map(), lastPing: -Infinity, sequence: 0, wins: 0};
    links.set(seat, link);
    link.timer = setTimeout(() => close(link), 10000);
    port.onmessage = ({data}) => {
      if (!links.has(seat)) return;
      if (data.type === 'signal') {
        if (!relay(link, 'signal', {value: data.value})) close(link);
      } else if (data.type === 'open') {
        clearTimeout(link.timer);
        probe(link);
      } else if (data.type === 'data') receive(link, data.data);
      else if (data.type === 'closed') close(link);
    };
    postMessage({type: 'netplay-rtc', round: 'party-' + match, path: seat, offer: self < seat,
      port: port2, iceServers, compareRelay: false, inputProtocol: 1}, [port2]);
  }
  return {
    signal({from, kind, value, seq}) {
      const link = links.get(from);
      if (!link) return;
      if (kind === 'signal') link.port.postMessage({type: 'signal', value});
      else if (kind === 'ping') relay(link, 'pong', {seq});
      else if (kind === 'pong') measure(link, 'relay', seq);
    },
    input(frame, keys) {
      for (const link of links.values()) if (link.active) push(link, 3, frame, keys);
    },
    confirm(seat, frame, keys) {
      const link = links.get(seat);
      const hint = link?.hints.get(frame);
      if (!hint) return;
      link.hints.delete(frame);
      if (hint.keys !== keys) close(link); // Drop conflicting peer path only.
    },
    take(maximum) {
      for (const link of links.values()) {
        for (const [frame, hint] of link.hints) {
          if (frame > maximum || hint.taken) continue;
          hint.taken = true;
          return [-link.seat, frame, hint.keys];
        }
      }
      return null;
    },
    get(field) {
      if (field === 'via_rtc') return early;
      return field === 'peak' ? peak : directCount();
    },
    close() { for (const link of links.values()) close(link); },
  };
}

function createNetplay(endpoint, rtcSupported, runtimeBase, recordingMaps) {
  if (!endpoint) return;
  const archive = new URL(endpoint).searchParams.get('archive');
  const base = rtcSupported ? new URL('rtc/', endpoint) : new URL(endpoint);
  if (base.protocol === 'https:') base.protocol = 'wss:';
  else if (base.protocol === 'http:') base.protocol = 'ws:';
  else if (base.protocol !== 'wss:' && base.protocol !== 'ws:') return;
  const directory = new URL('rooms', base);
  const guest = crypto.getRandomValues(new Uint16Array(1))[0].toString(16).padStart(4, '0');
  directory.searchParams.set('guest', guest);
  const directoryHttp = new URL(directory);
  directoryHttp.protocol = base.protocol === 'wss:' ? 'https:' : 'http:';
  let socket, state = 0, joinResult = 0, routeEnded = false;
  let rtcPort, rtcRound, rtcSelected = false, directRescue = false, routeSelection, recheck, inputTransport, peerMatch, pendingReady;
  let legacyRelayOnly = false;
  const directoryTimeout = 5000;
  let subscription, directoryDeadline = 0, nextProbe = 0, retry = 0, watchRetry, directoryTimer;
  let fallback = false, nextPoll = 0, poll;
  let rooms, identity, roomSettings, online = -1;
  let probe = 0, probeSent = 0, latency = -1;
  let resumeToken, resumeTimer, controlTimer, resumeDeadline = 0;
  let inputMatch, lastInputAt = 0, inputs = 0, peakInputGap = 0;
  let sentMatch = 0, sentFrame = -1;
  const avatarPaths = new Set();
  const inbox = [], frames = [];
  const finishMarker = 0x314e4946;
  // A 512-byte JSON outcome can double in size when encoded inside a
  // report with 192 input masks. Match the relay including its prefix.
  const finishLimit = 2048;
  let finishCapable = false, finishOptIn = false, customResult = false, finish, finishTimer;
  let repairPlainInputs;
  let diagnosticsAccepted = false, rtcStats = {}, rtcStatsAt = 0;
  const client = new URL(runtimeBase).pathname.split('/').filter(Boolean).at(-1) || 'unknown';
  let recordingEnabled = false, recording;
  const audience = createNetplayWatch(() => subscription, () => socket, () => close('spectate'));
  const recordingsAwaitingGrant = new Map();
  const recordEvent = event => {
    if (!recording || recording.ended) return;
    // Bound the unsaved tail when the device cannot commit a checkpoint.
    if (recording.events.length < 4096) recording.events.push(event);
    else recording.dropped++;
  };
  const finishRecord = reason => {
    if (recording?.started && !recording.ended) {
      recording.events.push(['end', reason, Math.round(performance.now() - recording.at), recording.dropped]);
      recording.ended = true;
      netplayRecordingOutbox.save(recording);
    }
  };
  const sendFinish = (packet, peer = false) => {
    const text = JSON.stringify(packet);
    if (socket?.readyState === WebSocket.OPEN) socket.send('room:finish:' + text);
    if (peer && (rtcSelected || routeSelection?.hasBackup())) {
      // RTC only repairs inputs. Keep the repair datagram readable by v1.
      const {type, match, frame, first, second, inputs} = packet;
      const payload = new TextEncoder().encode(JSON.stringify({type, match, frame, first, second, inputs}));
      const data = new Uint8Array(4 + payload.length);
      new DataView(data.buffer).setUint32(0, finishMarker, true);
      data.set(payload, 4);
      if (routeSelection) routeSelection.sendRtcData(data.buffer);
      else rtcPort?.postMessage({type: 'data', data: data.buffer}, [data.buffer]);
    }
  };
  const applyFinishDecision = (status, reason) => {
    if (!finish || finish.status) return;
    finish.status = status;
    clearTimeout(finishTimer);
    if (status < 0) {
      inputTransport?.discard(finish.match);
      finish.incoming.clear();
      diagnostics.end(reason);
      finishRecord(reason);
    }
  };
  const expireFinish = () => {
    if (!finish || finish.status || finish.mode === 'legacy') return;
    sendFinish({type: 'abort', match: finish.match});
    applyFinishDecision(-1, 'finish_timeout');
  };
  const announceFinish = () => {
    if (!finishCapable || !finish) return;
    sendFinish({type: 'start', match: finish.match, enabled: finish.enabled, ...(finish.custom && {custom: true})});
    if (finish.status < 0) sendFinish({type: 'abort', match: finish.match});
    else if (finish.terminal && !finish.status && finish.mode !== 'legacy') sendFinish(finish.terminal, true);
  };
  const retryFinish = () => {
    if (!finish?.terminal || finish.status || finish.mode === 'legacy') return;
    const remaining = finish.deadline - performance.now();
    if (remaining <= 0) return expireFinish();
    if (finish.mode === 'pending') sendFinish({type: 'start', match: finish.match, enabled: finish.enabled, ...(finish.custom && {custom: true})});
    sendFinish(finish.terminal, true);
    finishTimer = setTimeout(retryFinish, Math.min(1000, remaining));
  };
  const receiveFinish = (text, path, server) => {
    let packet;
    if (!finish || text.length + 'room:finish:'.length > finishLimit) return;
    try { packet = JSON.parse(text); } catch { return; }
    if (packet?.match !== finish.match) return;
    if (server && packet.type === 'ready') {
      finish.mode = packet.enabled ? 'sync' : 'legacy';
      if (finish.mode === 'legacy') clearTimeout(finishTimer);
      return;
    }
    if (server && packet.type === 'decision') {
      if (packet.status === -1) applyFinishDecision(-1, packet.reason);
      else if (packet.status === 1 && finish.terminal && ['frame', 'first', 'second'].every(key => finish.terminal[key] === packet[key])) {
        const expected = finish.terminal.outcome;
        if ((finish.custom || (expected && packet.outcome)) && expected !== packet.outcome) {
          applyFinishDecision(-1, 'finish_mismatch');
        } else applyFinishDecision(1);
      }
      return;
    }
    if (packet.type !== 'terminal' || !finish.enabled || finish.mode === 'legacy' || finish.status || finish.terminal ||
        !Number.isSafeInteger(packet.frame) || packet.frame < 1 || packet.frame > 0x7fffffff ||
        !Array.isArray(packet.inputs) || packet.inputs.length > Math.min(192, packet.frame) ||
        !packet.inputs.every(mask => Number.isInteger(mask) && mask >= 0 && mask <= 255)) return;
    const first = packet.frame - packet.inputs.length + 1;
    if (inputTransport) inputTransport.repair(finish.match, first, packet.inputs, path);
    else repairPlainInputs?.(finish.match, first, packet.inputs, path);
  };
  const transportStats = value => { rtcStats = value; rtcStatsAt = performance.now(); };
  const diagnostics = createNetplayDiagnostics(
    report => {
      if (recording?.match === report.match) recordEvent(['diagnostic', report]);
      if (!diagnosticsAccepted || socket?.readyState !== WebSocket.OPEN || socket.bufferedAmount > 16_384) return false;
      socket.send('room:diagnostic:' + JSON.stringify({...report, client}));
      return true;
    },
    now => ({
      peerRttMs: latency, socketState: socket?.readyState ?? 3, socketBufferedBytes: socket?.bufferedAmount ?? 0,
      queuedFrames: frames.length, deliveredInputs: inputs, paused: Number(Boolean(engine?.paused)),
      ...inputTransport?.stats(now), ...rtcStats, rtcStatsAgeMs: rtcStatsAt ? Math.round(now - rtcStatsAt) : -1,
    }),
    () => {
      rtcPort?.postMessage({type: 'transport-stats'});
      routeSelection?.requestBackupStats();
    },
  );
  const isIdentity = person => typeof person?.name === 'string' && typeof person.avatar === 'string';
  const updateDirectory = (list, local, count) => {
    if (!Array.isArray(list) || !list.every(room => Number.isSafeInteger(room?.id) &&
        Array.isArray(room.players) && room.players.every(isIdentity) &&
        (room.locked === undefined || typeof room.locked === 'boolean'))) return;
    avatarPaths.clear();
    for (const {players} of list) for (const {avatar} of players) avatarPaths.add(avatar);
    if (local) avatarPaths.add(local.avatar);
    rooms = JSON.stringify(list);
    if (local) identity = JSON.stringify(local);
    online = Number.isInteger(count) && count >= 0 && count <= 0x7fffffff ? count : -1;
    return true;
  };
  const endDirectory = connection => {
    if (subscription !== connection) return;
    clearInterval(directoryTimer);
    audience.offline();
    subscription = undefined;
    if (!fallback) {
      rooms = '';
      online = -1;
    }
    fallback = true;
    const delay = audience.watching || audience.publishing ? 500 : 2000;
    retry = performance.now() + delay;
    connection.close();
    // The room map polls rooms(), but neither the battle nor the local
    // input driver does. A lost directory must not reset a working RTC pair.
    if (audience.enabled) watchRetry = setTimeout(() => {
      if (!subscription) subscribe();
    }, delay);
  };
  // Neither a battle nor a spectator playback calls rooms(). Check for
  // half-open directory sockets even when the browser emits no close event.
  // Never tear down the control socket or the data channel on this timeout.
  const probeDirectory = now => {
    if (subscription && directoryDeadline && now >= directoryDeadline) endDirectory(subscription);
    if (subscription?.readyState === WebSocket.OPEN && !directoryDeadline && now >= nextProbe) {
      directoryDeadline = now + (audience.watching || audience.publishing ? 3000 : directoryTimeout);
      subscription.send('directory:ping');
    }
  };
  const subscribe = () => {
    clearTimeout(watchRetry);
    if (audience.enabled) directory.searchParams.set('watch', '1');
    const connection = subscription = new WebSocket(directory);
    if (audience.enabled) directoryTimer = setInterval(() => probeDirectory(performance.now()), 500);
    connection.binaryType = 'arraybuffer';
    connection.onopen = () => { if (subscription === connection) audience.bind(); };
    directoryDeadline = performance.now() + directoryTimeout;
    nextProbe = 0;
    connection.onerror = connection.onclose = () => endDirectory(connection);
    connection.onmessage = ({data}) => {
      if (subscription !== connection) return;
      if (audience.receive(data) || data === 'directory:pong') {
        directoryDeadline = 0;
        nextProbe = performance.now() + (audience.watching || audience.publishing ? 1500 : directoryTimeout);
        return;
      }
      if (typeof data !== 'string') return;
      let snapshot;
      try { snapshot = JSON.parse(data); } catch { return; }
      if (!isIdentity(snapshot?.identity) || !updateDirectory(snapshot.rooms, snapshot.identity, snapshot.online)) return;
      fallback = false;
      directoryDeadline = 0;
      nextProbe = performance.now() + directoryTimeout;
      poll?.abort();
    };
  };
  const stopDirectory = () => {
    clearTimeout(watchRetry);
    clearInterval(directoryTimer);
    audience.offline();
    audience.clear();
    const previous = subscription;
    subscription = undefined;
    poll?.abort();
    poll = undefined;
    fallback = false;
    retry = 0;
    nextPoll = 0;
    rooms = identity = undefined;
    online = -1;
    previous?.close();
  };
  const refreshDirectory = () => {
    stopDirectory();
    rooms = '';
    fallback = true;
  };
  const clear = () => {
    inbox.length = 0;
    frames.length = 0;
    latency = -1;
    inputMatch = undefined;
    lastInputAt = inputs = peakInputGap = 0;
    sentMatch = 0;
    sentFrame = -1;
    peerMatch = undefined;
    pendingReady = undefined;
  };
  const closeRecheck = () => {
    recheck?.close();
    recheck = undefined;
  };
  const closeRtc = (reason = 'connection_replaced') => {
    closeRecheck();
    inputTransport?.close();
    inputTransport = undefined;
    if (routeSelection) routeSelection.close(reason);
    else closeNetplayPort(rtcPort);
    routeSelection = undefined;
    rtcPort = undefined;
    rtcRound = undefined;
    rtcSelected = directRescue = false;
    legacyRelayOnly = false;
    rtcStats = {};
    rtcStatsAt = 0;
  };
  const close = (reason = 'local_leave') => {
    if (reason !== 'spectate' && !audience.watching) audience.clear();
    // Send on the existing ordered control socket before closing RTC or the socket.
    // This is diagnostic evidence, not an acknowledgement or a new leave handshake.
    if (diagnosticsAccepted && socket?.readyState === WebSocket.OPEN)
      socket.send(`room:leaving:${reason}:${routeSelection?.round ?? rtcRound ?? 0}`);
    finishRecord('closed');
    recording = undefined;
    recordingsAwaitingGrant.clear();
    recordingEnabled = false;
    clearTimeout(finishTimer);
    finishCapable = finishOptIn = customResult = false;
    finish = undefined;
    diagnostics.reset();
    diagnosticsAccepted = false;
    clearTimeout(resumeTimer);
    clearTimeout(controlTimer);
    resumeToken = undefined;
    resumeDeadline = 0;
    const old = socket;
    socket = undefined;
    clear();
    state = joinResult = 0;
    routeEnded = false;
    roomSettings = '';
    closeRtc(reason);
    old?.close(1000);
  };
  const send = (...values) => {
    if (state < 3) return;
    const direct = rtcSelected && (values.length > 1 || resumeToken);
    if (values.length === 3) {
      [sentMatch, sentFrame] = values;
      if (audience.publishing) {
        if (sentFrame === -1) audience.open(sentMatch);
        else audience.local(sentMatch, sentFrame, values[2]);
      }
      if (sentFrame === -1) {
        clearTimeout(finishTimer);
        finish = finishCapable ? {
          match: sentMatch, enabled: finishOptIn, custom: customResult, mode: finishOptIn ? 'pending' : 'legacy',
          status: 0, history: new Map(), incoming: new Map(), received: 0,
          waitAt: 0, waitFrame: -1,
        } : undefined;
        announceFinish();
      } else if (finish?.enabled && finish.mode !== 'legacy') {
        finish.history.set(sentFrame, values[2]);
        finish.history.delete(sentFrame - 256);
      }
      if (recordingEnabled && sentFrame === -1) {
        finishRecord('next_match');
        recording = {match: sentMatch, at: performance.now(), events: [], dropped: 0};
      }
      if (recording?.match === sentMatch && sentFrame >= 0) recordEvent(['local', sentFrame, values[2]]);
      if (inputTransport) {
        if (sentFrame >= 0) {
          inputTransport.send(...values);
          return;
        }
        inputTransport.start(sentMatch, peerMatch === sentMatch);
      }
    }
    const bytes = new DataView(new ArrayBuffer(values.length * 4));
    values.forEach((value, index) => bytes.setInt32(index * 4, value, true));
    if (direct) {
      rtcPort?.postMessage({type: 'data', data: bytes.buffer}, [bytes.buffer]);
    } else if (socket?.readyState === WebSocket.OPEN) {
      socket.send(bytes.buffer);
    } else if (values.length === 3 && sentFrame === -1 && routeSelection?.hasBackup()) {
      pendingReady = bytes.buffer;
    }
  };
  return {
    close,
    send,
    watch: audience.watch,
    skipOpening: () => audience.skipOpening,
    watchRound: audience.round,
    watchAdvanced: () => audience.advanced,
    watchEnabled: () => audience.enabled,
    watchCheckpoint: audience.verify,
    peerBufferedFrames: () => inputTransport?.peerBufferedFrames() ?? 0,
    progress(match, frame, confirmed, received, waiting, pending, ready, replay) {
      if (routeEnded) return true;
      audience.progress(match, confirmed);
      diagnostics.progress(match, frame, confirmed, received, waiting, pending, ready, replay);
      if (finish?.match !== match) return false;
      if (finish.status < 0) return true;
      if (finish.mode !== 'sync' || !waiting) {
        finish.waitAt = 0;
      } else {
        const now = performance.now();
        if (!finish.waitAt || finish.waitFrame !== received) {
          finish.waitAt = now;
          finish.waitFrame = received;
        } else if (now - finish.waitAt >= 10_000) {
          expireFinish();
        }
      }
      return finish.status < 0;
    },
    setFinishSync(enabled, custom = false) {
      finishOptIn = enabled;
      customResult = custom;
    },
    finishStatus: () => routeEnded ? -1 : !finish || finish.mode === 'legacy' ? 1 : finish.status,
    takeRouteEnded() {
      const ended = routeEnded;
      routeEnded = false;
      return ended;
    },
    endMatch(reason) {
      diagnostics.end(reason);
      if (recording?.terminal && reason === 'match_end') {
        recordEvent(['cleanup', Math.round(performance.now() - recording.at)]);
      } else {
        finishRecord(reason);
      }
    },
    recording: () => recordingEnabled || audience.publishing,
    recordStart(match, seed, map, first, second, rounds, maniacSeed, rng, blind, session) {
      const start = {seed, map: recordingMaps?.[map] ?? map, ...projectLegacyStart(first, second, rounds, blind),
        maniacSeed, rng, ...(session && {session})};
      audience.start(match, start);
      if (recording?.match !== match || recording.started) return;
      recording.events.unshift(['start', {client, ...start}]);
      recording.started = true;
      recordingsAwaitingGrant.set(match, recording);
      let requestedAt = -Infinity;
      recording.requestGrant = () => {
        const now = performance.now();
        if (socket?.readyState !== WebSocket.OPEN || now - requestedAt < 3000) return;
        requestedAt = now;
        socket.send('room:record:open:' + match);
      };
      netplayRecordingOutbox.start(recording);
    },
    recordCheckpoint(frame, digest) {
      audience.check(frame, digest);
      recordEvent(['checkpoint', frame, digest]);
    },
    recordTerminal(frame, first, second, outcome) {
      audience.progress(sentMatch, frame, true);
      if (finish?.enabled && finish.mode !== 'legacy' && !finish.status && first >= 0 && second >= 0) {
        const inputs = [];
        for (let index = frame; index > 0 && inputs.length < 192 && finish.history.has(index); index--) {
          inputs.push(finish.history.get(index));
        }
        finish.terminal = {type: 'terminal', match: finish.match, frame, first, second, inputs: inputs.reverse(), ...(outcome && {outcome})};
        finish.deadline = performance.now() + 16_000;
        clearTimeout(finishTimer);
        retryFinish();
      }
      if (!recording) return;
      recording.terminal = true;
      recordEvent(['terminal', frame, first, second, Math.round(performance.now() - recording.at), ...(outcome ? [outcome] : [])]);
    },
    recordResult() {
      if (!recording?.terminal) return;
      recordEvent(['result', Math.round(performance.now() - recording.at)]);
      finishRecord('settled');
    },
    runtime: diagnostics.runtime,
    stopDirectory,
    refreshDirectory,
    state: () => state,
    joinResult: () => joinResult,
    roomSettings() {
      const snapshot = roomSettings;
      roomSettings = undefined;
      return snapshot;
    },
    setPassword(enabled, code) {
      if ((state === 2 || state === 3) && socket?.readyState === WebSocket.OPEN) {
        socket.send('room:password:' + JSON.stringify({enabled, code}));
      }
    },
    rooms() {
      const now = performance.now();
      probeDirectory(now);
      if (!subscription && now >= retry) subscribe();
      if (fallback && !poll && now >= nextPoll) {
        const request = poll = new AbortController();
        const deadline = setTimeout(() => request.abort(), directoryTimeout);
        nextPoll = now + 1200;
        fetch(directoryHttp, {credentials: 'same-origin', cache: 'no-store', signal: request.signal}).then(async response => {
          const list = response.ok ? await response.json() : undefined;
          if (poll === request && fallback && !updateDirectory(list)) {
            rooms = '';
            online = -1;
          }
        }).catch(() => {
          if (poll === request && fallback) {
            rooms = '';
            online = -1;
          }
        }).finally(() => {
          clearTimeout(deadline);
          if (poll === request) poll = undefined;
        });
      }
      const snapshot = rooms;
      rooms = undefined;
      return snapshot;
    },
    identity() {
      const snapshot = identity;
      identity = undefined;
      return snapshot;
    },
    online: () => online,
    // Overlay route: 0 unavailable, 1 direct, 2 TURN (including mirrored input), 3 WebSocket.
    peerRoute() {
      if (state < 3) return 0;
      if (routeSelection) return routeSelection.peerRoute();
      if (rtcSelected) return rtcPort ? (legacyRelayOnly ? 2 : 1) : 0;
      return socket?.readyState === WebSocket.OPEN ? 3 : 0;
    },
    peerLatency(poll, reset) {
      if (reset) latency = -1;
      if (poll && state >= 3) {
        probe = (probe + 1) | 0;
        probeSent = performance.now();
        send(0, probe);
      }
      return latency;
    },
    avatar: createAvatarReader(avatarPaths, directoryHttp),
    open(room, mode, password = null) {
      if (room < 1 || room > 999999) return;
      close('room_replaced');
      const address = new URL(String(room), base);
      address.searchParams.set('guest', guest);
      address.searchParams.set('roomAccess', '1');
      if (mode) address.searchParams.set('mode', mode);
      if (rtcSupported) {
        address.searchParams.set('rtc', '1');
        address.searchParams.set('rtcProbe', '2');
      }
      address.searchParams.set('heartbeat', '1');
      address.searchParams.set('inputStats', '1');
      address.searchParams.set('diagnostics', '1');
      address.searchParams.set('routeIceDiagnostics', '1');
      if (netplayRecordingOutbox) address.searchParams.set('recording', '2');
      address.searchParams.set('finishSync', '1');
      if (archive) address.searchParams.set('archive', archive);
      address.searchParams.set('routeSelection', '1');
      if (rtcSupported) {
        address.searchParams.set('routeInputMirror', '1');
        address.searchParams.set('routeInputAssist', '1');
        address.searchParams.set('routeRecovery', '1');
        address.searchParams.set('routeRecheck', '2');
      }
      address.searchParams.set('inputProtocol', '1');
      if (rtcSupported) address.searchParams.set('rtcResume', '1');
      const sendRtc = value => {
        if (socket?.readyState === WebSocket.OPEN) {
          socket.send(rtcRound === undefined ? 'rtc:' + value : `rtc:round:${rtcRound}:${value}`);
        }
      };
      state = 1;
      const ended = (result = 0) => {
        const inRoom = state >= 2;
        close('transport_ended');
        if (audience.watching) return;
        state = -1;
        joinResult = result;
        if (inRoom || (result && result !== 4 && result !== 5)) refreshDirectory();
      };
      const receiveInput = (match, frame, input, at = performance.now(), path = 'websocket') => {
        const settled = finish?.match === match && (finish.status < 0 || finish.terminal);
        if (!settled && frames.length >= 256) {
          diagnostics.failure('gameplay_queue');
          return ended();
        }
        const now = performance.now();
        if (inputMatch === match && lastInputAt) peakInputGap = Math.max(peakInputGap, now - lastInputAt);
        inputMatch = match;
        lastInputAt = now;
        inputs++;
        if (recording?.match === match) recordEvent(['remote', frame, input, Math.round(at - recording.at), path]);
        if (!settled) frames.push([match, frame, input]);
      };
      repairPlainInputs = (match, first, masks, path, at = performance.now()) => {
        if (finish?.match !== match || finish.status < 0 || first + masks.length - 1 > finish.received + 256) return;
        for (let i = 0; i < masks.length; i++) {
          const frame = first + i;
          if (frame > finish.received && !finish.incoming.has(frame)) finish.incoming.set(frame, [masks[i], at, path]);
        }
        while (finish?.match === match && finish.incoming.has(finish.received + 1)) {
          const frame = ++finish.received;
          const input = finish.incoming.get(frame);
          finish.incoming.delete(frame);
          receiveInput(match, frame, ...input);
        }
      };
      const enableInputTransport = (protocol, sendInput = data => rtcPort?.postMessage({type: 'input', data}, [data])) => {
        if (protocol !== 1) return;
        inputTransport = createNetplayInputTransport(
          sendInput, receiveInput,
          reason => { diagnostics.failure(reason); ended(); },
          () => routeSelection?.requestInputPath());
      };
      const receiveMatchData = (data, path = 'websocket', rtcAt) => {
        if (data instanceof ArrayBuffer && data.byteLength === 10) {
          recheck?.receiveSocket(data);
          return;
        }
        if (finishCapable && data instanceof ArrayBuffer && data.byteLength > 16 && data.byteLength <= 1028 &&
            new DataView(data).getUint32(0, true) === finishMarker) {
          receiveFinish(new TextDecoder().decode(new Uint8Array(data, 4)), 'finish_' + path, false);
        } else if (inputTransport && data instanceof ArrayBuffer && data.byteLength >= 16) {
          if (!(finish?.status < 0 && new DataView(data).getInt32(4, true) === finish.match)) inputTransport.receive(data, path, rtcAt);
        } else if (data instanceof ArrayBuffer && data.byteLength === 8) {
          const packet = new DataView(data), kind = packet.getInt32(0, true), number = packet.getInt32(4, true);
          if (kind === 0) send(1, number);
          else if (kind === 1 && number === probe) latency = Math.trunc(performance.now() - probeSent);
        } else if (data instanceof ArrayBuffer && data.byteLength === 12 && frames.length < 256) {
          const packet = new DataView(data);
          const match = packet.getInt32(0, true), frame = packet.getInt32(4, true);
          if (frame >= 0) {
            const input = packet.getInt32(8, true);
            if (finish?.enabled && finish.match === match && finish.mode !== 'legacy' && frame > 0) repairPlainInputs(match, frame, [input], path);
            else receiveInput(match, frame, input, performance.now(), path);
          } else {
            frames.push([match, frame, packet.getInt32(8, true)]);
            peerMatch = match;
            inputTransport?.ready(match);
          }
        } else if (data instanceof ArrayBuffer && data.byteLength === 4 && inbox.length < 256) {
          inbox.push(new DataView(data).getInt32(0, true));
        } else {
          ended();
        }
      };
      const sendRouteControl = message => {
        if (socket?.readyState === WebSocket.OPEN) socket.send('route:' + JSON.stringify(message));
      };
      const watchControl = connection => {
        clearTimeout(controlTimer);
        if (!resumeToken) return;
        controlTimer = setTimeout(() => {
          if (socket === connection && resumeToken) reconnect(connection);
        }, 10_000);
      };
      const receiveRoomMessage = ({data, target: connection}) => {
        if (socket !== connection) return;
        if (typeof data === 'string' && audience.receive(data)) return;
        if (data === 'room:finish:1') {
          finishCapable = true;
          return;
        }
        if (typeof data === 'string' && data.startsWith('room:finish:')) {
          receiveFinish(data.slice(12), 'finish_websocket', true);
          return;
        }
        if (data === 'room:record:2') {
          recordingEnabled = !!netplayRecordingOutbox;
          return;
        }
        if (typeof data === 'string' && data.startsWith('room:record:grant:')) {
          const [, , , match, grant] = data.split(':');
          const pending = recordingsAwaitingGrant.get(Number(match));
          if (pending) {
            recordingsAwaitingGrant.delete(Number(match));
            pending.grant = grant;
            netplayRecordingOutbox.save(pending);
          }
          return;
        }
        if (typeof data === 'string' && data.startsWith('room:settings:')) {
          let settings;
          try { settings = JSON.parse(data.slice(14)); } catch { return; }
          if (typeof settings?.enabled === 'boolean' && typeof settings.code === 'string' && settings.code.length <= 64) {
            roomSettings = JSON.stringify({enabled: settings.enabled, code: settings.code});
          }
          return;
        }
        if (typeof data === 'string' && data.startsWith('room:rejected:')) {
          const reasons = {full: 1, closed: 2, password_required: 4, password_incorrect: 5};
          const reason = data.slice(14);
          ended(Object.hasOwn(reasons, reason) ? reasons[reason] : 0);
          return;
        }
        if (data === 'room:diagnostics:1') {
          diagnosticsAccepted = true;
          diagnostics.flush();
          return;
        }
        if (data instanceof ArrayBuffer && data.byteLength === 10) {
          (recheck ?? routeSelection)?.receiveSocket(data);
          return;
        }
        if (data === 'room:ping' || data === 'room:ping:stats') {
          connection.send('room:pong');
          watchControl(connection);
          if (data === 'room:ping:stats' && inputs) {
            connection.send(`room:input:${inputs}:${Math.round(peakInputGap)}:${latency}`);
          }
        } else if (typeof data === 'string' && data.startsWith('route:')) {
          let message;
          try { message = JSON.parse(data.slice(6)); } catch { return; }
          if (message?.type === 'rejected') {
            if (state === 1 && (message.round === undefined || message.round === routeSelection?.round)) {
              const reasons = {full: 1, closed: 2, transport: 3};
              ended(Object.hasOwn(reasons, message.reason) ? reasons[message.reason] : 0);
            }
          } else if ((message?.type === 'start' && (state === 1 || state === 2)) ||
              (message?.type === 'recheck' && state >= 3 && finish && finish.match === message.match && !finish.status)) {
            const checking = message.type === 'recheck';
            if (!Number.isSafeInteger(message.round) || !Array.isArray(message.paths) || message.paths.length > 3 ||
                !message.paths.every(path => (checking ? ['relay', 'direct'] : ['websocket', 'direct', 'turn']).includes(path?.id))) return;
            if (checking) closeRecheck();
            else closeRtc();
            const selection = createNetplayRouteSelection(message, {
              sendControl: sendRouteControl, socketReady: () => socket?.readyState === WebSocket.OPEN,
              sendSocket: bytes => { if (socket?.readyState === WebSocket.OPEN) socket.send(bytes); },
              sendRelay(bytes) {
                if (!rtcSelected && socket?.readyState === WebSocket.OPEN) socket.send(bytes);
                // TURN-only uses its active port, mirrored relay also sends via the open TURN backup.
                routeSelection?.sendRtcData(bytes);
              },
              receive: receiveMatchData, transportStats, disconnect: ended,
              reportFailure: reason => { diagnostics.failure(reason); diagnostics.end(reason); },
              activate(port, round, protocol, sendMirroredInput, ready, rescue) {
                if (checking) {
                  // A finish-time promotion can precede the last rendered
                  // result. Keep this match's counters until diagnostics.end.
                  if (!ready) diagnostics.preserveTransport();
                  recheck = undefined;
                  closeRtc();
                  routeSelection = selection;
                }
                directRescue = rescue;
                rtcPort = port; rtcRound = round; rtcSelected = Boolean(port);
                if (port || sendMirroredInput) enableInputTransport(protocol, sendMirroredInput);
                if (checking && ready) {
                  // This commit carries the peer's ordinary ready packet. Queue it before
                  // delivering any inputs that already arrived on the faster direct path.
                  const [match, seed] = ready;
                  frames.push([match, -1, seed]);
                  peerMatch = match;
                  inputTransport?.start(match, true);
                }
              },
            });
            if (checking) recheck = selection;
            else routeSelection = selection;
          } else if (message?.type === 'resumed' && recheck) {
            if (message.round === recheck.round && message.path === 'direct') recheck.receive({...message, type: 'commit'});
            else closeRecheck();
          } else if (recheck && message?.round === recheck.round) {
            if (message.type === 'keep') closeRecheck();
            else recheck.receive(message);
          } else if (message) routeSelection?.receive(message);
        } else if (typeof data === 'string' && /^room:resume:[A-Za-z0-9_-]{32}$/.test(data)) {
          resumeToken = data.slice('room:resume:'.length);
          watchControl(connection);
        } else if (data === 'room:route-ended') {
          routeEnded = true;
          diagnostics.end('route_closed');
          finishRecord('route_closed');
          if (finish && !finish.status) applyFinishDecision(-1, 'route_closed');
          finishCapable = false;
          finish = undefined;
          clear();
          resumeToken = undefined;
          closeRtc('route_ended');
        } else if (data === '2' || data === '3' || data === '4') {
          if (data === '2') {
            routeEnded = false;
            diagnostics.end('peer_left');
            finishRecord('peer_left');
            if (finish && finish.mode !== 'legacy' && !finish.status) applyFinishDecision(-1, 'peer_left');
            finishCapable = false;
            clear();
            resumeToken = undefined;
            closeRtc('peer_left');
          }
          state = Number(data);
          resumeDeadline = 0;
          nextPoll = 0;
          if (pendingReady) {
            connection.send(pendingReady);
            pendingReady = undefined;
          }
          if (state >= 3) {
            watchControl(connection);
            announceFinish();
          }
        } else if (data === 'rtc:webrtc') {
          rtcSelected = true;
          rtcPort?.postMessage({type: 'ice-pair'});
        } else if (data === 'rtc:websocket') {
          inputTransport?.close();
          inputTransport = undefined;
          const port = rtcPort;
          rtcPort = undefined;
          rtcRound = undefined;
          rtcSelected = directRescue = false;
          port?.postMessage({type: 'fallback'});
          if (port) setTimeout(() => port.close(), 500);
        } else if (typeof data === 'string' && /^rtc:probe:(ping|pong):[01]$/.test(data)) {
          const [, , kind, sample] = data.split(':');
          if (kind === 'ping') sendRtc('probe:pong:' + sample);
          else rtcPort?.postMessage({type: 'socket-probe-pong', sample: Number(sample)});
        } else if (typeof data === 'string' && data.startsWith('rtc:start:')) {
          const {port1, port2} = new MessageChannel();
          const {iceServers, offer, negotiationStartedAt, scoped, relayOnly, compareRelay, inputProtocol} = JSON.parse(data.slice('rtc:start:'.length));
          const iceDiagnostics = Number.isSafeInteger(negotiationStartedAt);
          closeRtc();
          legacyRelayOnly = Boolean(relayOnly);
          rtcPort = port1;
          enableInputTransport(inputProtocol);
          rtcRound = iceDiagnostics && scoped ? negotiationStartedAt : undefined;
          port1.onmessage = ({data}) => {
            if (socket !== connection && rtcPort !== port1) return;
            if (data.type === 'ice-stats') {
              if (iceDiagnostics && socket?.readyState === WebSocket.OPEN) {
                socket.send('rtc:ice-stats:' + JSON.stringify({...data.snapshot, negotiationStartedAt}));
              }
              if (data.snapshot.phase === 'fallback' || data.snapshot.phase === 'failure') port1.close();
              return;
            }
            if (rtcPort !== port1) return;
            if (data.type === 'data') receiveMatchData(data.data, 'rtc', data.rtcAt);
            else if (data.type === 'transport-stats') transportStats(data.value);
            else if (data.type === 'signal') sendRtc('signal:' + JSON.stringify(data.value));
            else if (data.type === 'diagnostic') {
              sendRtc('diag:' + data.milestone);
            }
            else if (data.type === 'ice-pair' && data.final === rtcSelected) {
              sendRtc(`ice-pair:${data.final ? 'webrtc' : 'pending'}:${data.value}`);
            }
            else if (data.type === 'socket-probe') sendRtc('probe:ping:' + data.sample);
            else if (data.type === 'open') sendRtc('ready');
            else if (data.type === 'closed') {
              diagnostics.failure(data.reason || 'peer_closed');
              diagnostics.end(data.reason || 'peer_closed');
              rtcPort = undefined;
              if (data.diagnosticsPending) setTimeout(() => port1.close(), 500);
              else port1.close();
              sendRtc('fail');
              if (rtcSelected && socket?.readyState !== WebSocket.OPEN) ended();
            }
          };
          postMessage({type: 'netplay-rtc', port: port2, iceServers, offer, diagnostics: iceDiagnostics, relayOnly, compareRelay, inputProtocol}, [port2]);
        } else if (typeof data === 'string' && data.startsWith('rtc:signal:')) {
          try {
            rtcPort?.postMessage({type: 'signal', value: JSON.parse(data.slice('rtc:signal:'.length))});
          } catch {
            sendRtc('diag:invalid_signal');
            sendRtc('fail');
          }
        } else if (data instanceof ArrayBuffer && data.byteLength === 4 && inbox.length < 256) {
          inbox.push(new DataView(data).getInt32(0, true));
        } else if (!rtcSelected || (directRescue && data instanceof ArrayBuffer && data.byteLength >= 16 &&
            new DataView(data).getUint32(0, true) === 0x31504e49)) {
          receiveMatchData(data);
        }
      };
      const reconnect = connection => {
        if (socket !== connection) return;
        clearTimeout(controlTimer);
        if (!resumeToken || !(rtcSelected || routeSelection?.hasBackup())) return ended();
        diagnostics.failure('control_disconnected');
        socket = undefined;
        diagnosticsAccepted = false;
        connection.close(4000);
        if (!resumeDeadline) {
          resumeDeadline = performance.now() + 15_000;
          connect();
        } else if (performance.now() < resumeDeadline) {
          resumeTimer = setTimeout(connect, 1000);
        } else {
          ended();
        }
      };
      const connect = () => {
        const url = new URL(address);
        if (resumeToken) {
          url.searchParams.delete('mode');
          url.searchParams.set('resume', resumeToken);
        }
      const connection = socket = new WebSocket(url);
        connection.binaryType = 'arraybuffer';
        connection.onopen = () => {
          if (socket === connection && !resumeToken) connection.send('room:join:' + JSON.stringify({code: password, watch: audience.key}));
        };
        connection.onmessage = receiveRoomMessage;
        connection.onclose = connection.onerror = () => reconnect(connection);
        if (resumeDeadline) {
          // A stalled upgrade may produce neither an error nor a close event.
          controlTimer = setTimeout(() => reconnect(connection), Math.min(5000, Math.max(0, resumeDeadline - performance.now())));
        }
      };
      connect();
    },
    receive: () => inbox.shift(),
    receiveFrame() {
      const next = frames[0];
      // A faster peer can reach the rollback window before this browser's next tick.
      if (next?.[0] === sentMatch && next[1] > sentFrame + 1) return;
      return frames.shift();
    },
  };
}

const storageWrites = new Map();
function writeStorage(files, callback) {
  const id = crypto.randomUUID();
  const timer = setTimeout(() => {
    storageWrites.delete(id);
    callback(new Error('存档写入超时。'));
  }, 120000);
  storageWrites.set(id, error => {
    clearTimeout(timer);
    callback(error ? new Error(error) : null);
  });
  postMessage({type: 'storage-write', id, files});
}

let observe;
let checkpointWorker, videoExportService;

function createBackgroundPlayer(start) {
  const script = new URL('player-worker.js', start.runtimeBase);
  if (!start.storage) return new Worker(script);
  // WebView serves installed scripts through its page resource interceptor.
  // A nested Worker script request can bypass it, while importScripts uses it.
  const bootstrap = URL.createObjectURL(new Blob(['importScripts(' + JSON.stringify(script.href) + ');'],
    {type: 'application/javascript'}));
  try {
    return new Worker(bootstrap);
  } finally {
    URL.revokeObjectURL(bootstrap);
  }
}

function createReplayCheckpoints(start) {
  let worker;
  const checkpoints = new Map();
  const close = () => {
    worker?.terminate();
    worker = undefined;
    checkpoints.clear();
  };
  return {
    start(payload) {
      close();
      if (typeof Worker !== 'function' || typeof OffscreenCanvas !== 'function') return;
      try { worker = createBackgroundPlayer(start); }
      catch { return; }
      const active = worker;
      worker.onmessage = ({data}) => {
        if (worker !== active) return;
        if (data.type === 'replay-checkpoint') {
          checkpoints.set(data.frame, data.bytes);
          if (start.observe) postMessage({type: 'player-event', event: {type: 'replay-checkpoint', frame: data.frame, bytes: data.bytes.length}});
        } else if (data.type === 'replay-checkpoint-done') {
          worker.terminate();
          worker = undefined;
        } else if (data.type === 'error') {
          if (start.observe) postMessage({type: 'log', level: 'warn', message: `Replay Worker: ${data.message}`});
          worker.terminate();
          worker = undefined;
        }
      };
      worker.onerror = () => { active.terminate(); if (worker === active) worker = undefined; };
      worker.postMessage({
        type: 'replay-precompute', payload, storage: start.storage, packages: start.packages,
        arguments: start.arguments, runtimeBase: start.runtimeBase, runtimeData: start.runtimeData,
        wasmModule: start.wasmModule, engineName: start.engineName, workId: start.workId,
      });
    },
    close,
    find(index, minimum) {
      let best = -1;
      for (const frame of checkpoints.keys()) if (frame <= index && frame >= minimum && frame > best) best = frame;
      if (best >= 0 && start.observe)
        postMessage({type: 'player-event', event: {type: 'replay-checkpoint-used', target: index, frame: best}});
      return best;
    },
    size: frame => checkpoints.get(frame)?.length ?? 0,
    copy: (frame, address) => engine.HEAPU8.set(checkpoints.get(frame), address),
  };
}

function createVideoExportService(start, services) {
  let active, status, filename;
  const close = () => {
    active?.terminate();
    active = undefined;
  };
  return {
    request(name, json) {
      if (name === 'video.capture') return 0;
      if (name !== 'video.export') return services?.request(name, json) ?? 0;
      const {operation, payload} = JSON.parse(json);
      if (operation === 'cancel' && !filename) {
        close();
        return 0;
      }
      if ((operation === 'prepare' || operation === 'start') && !active) {
        const fail = message => {
          filename = undefined;
          status = {error: true};
          postMessage({type: 'log', level: 'warn', message: `Video export: ${message}`});
          close();
        };
        let worker;
        try { worker = createBackgroundPlayer(start); }
        catch (error) { fail(String(error)); return 0; }
        active = worker;
        worker.onerror = event => fail(event.message || 'Background Player could not load its script');
        worker.onmessage = ({data}) => {
          if (active !== worker) return;
          if (data.type === 'video-export-progress') status = {progress: data.progress};
          else if (data.type === 'video-export-ready') {
            status = {progress: 99};
            postMessage({type: 'download', bytes: data.bytes, filename, mimeType: 'video/mp4', videoExport: true}, [data.bytes]);
            close();
          } else if (data.type === 'error') fail(data.message);
        };
        const {storage, packages, arguments: args, runtimeBase, runtimeData, wasmModule, engineName, workId} = start;
        worker.postMessage({type: 'video-export-prepare', storage, packages, arguments: args,
          runtimeBase, runtimeData, wasmModule, engineName, workId});
      }
      if (operation !== 'start') return 0;
      if (!active) return 0;
      status = undefined;
      filename = payload.filename;
      active.postMessage({type: 'video-export-start', payload});
      return -1;
    },
    take(id) {
      if (id !== -1) return services?.take(id);
      return JSON.stringify(status ?? {progress: 0});
    },
    avatar: services?.avatar,
    saved: error => {
      filename = undefined;
      status = error ? {error: true} : {progress: 100, done: true};
    },
    close,
  };
}

let preparedExport;

self.onmessage = async ({data}) => {
  try {
    if (data.type === 'video-export-saved') {
      videoExportService?.saved(data.error);
      return;
    }
    if (data.type === 'storage-written') {
      const complete = storageWrites.get(data.id);
      storageWrites.delete(data.id);
      complete?.(data.error);
      return;
    }
    if (data.type === 'joystick-availability') {
      joystickAvailable = data.available === true;
      return;
    }
    if (data.type === 'video-export-start') {
      const start = await preparedExport;
      await start(data.payload);
      return;
    }
    if (data.type === 'replay-precompute' || data.type === 'video-export-prepare') {
      const {runtimeBase, engineName} = data;
      self.requestAnimationFrame = callback => setTimeout(() => callback(performance.now()), 0);
      importScripts(new URL('player-files.js', runtimeBase).href, new URL(`${engineName}.js`, runtimeBase).href);
      const storage = self.openPlayerStorage(data.storage);
      const argumentsForReplay = (data.arguments ?? []).filter((arg, index, args) =>
        !['--start-map-id', '--start-position', '--load-game-id', '--skip-logo', '--new-game'].includes(arg) &&
        !['--start-map-id', '--start-position', '--load-game-id'].includes(args[index - 1]) &&
        args[index - 2] !== '--start-position');
      const options = {
        workId: data.workId, gamePackages: storage?.packages ?? data.packages, readGameFile: storage?.read,
        getPreloadedPackage: () => data.runtimeData,
        instantiateWasm: (imports, receiveInstance) => {
          const instance = new WebAssembly.Instance(data.wasmModule, imports);
          receiveInstance(instance, data.wasmModule);
          return instance.exports;
        },
        locateFile: path => new URL(path.replace(/^easyrpg-player\.wasm$/, `${engineName}.wasm`), runtimeBase).href,
        print: () => {}, printErr: () => {},
        onAbort: message => report(new Error(message)),
      };
      const start = async (payload, mode) => {
        engine = await createEasyRpgEngine({
          ...options, ...mode, canvas: new OffscreenCanvas(1, 1), sampleRate: 48000, keyNames: {},
          gameArguments: [...argumentsForReplay, '--skip-logo', '--new-game', '--start-map-id', String(payload.map),
            '--start-position', String(payload.x), String(payload.y)],
          replayInput: JSON.stringify(payload.data),
          getJoystickAvailable: () => false, consoleCommand: () => {}, getConsoleGeneration: () => 0,
        });
        engine.initApi();
      };
      if (data.type === 'video-export-prepare') {
        importScripts(new URL('player-video-export.js', runtimeBase).href);
        preparedExport = self.prepareVideoExport(options, runtimeBase, createPixelRenderer, Boolean(storage), report).then(createCapture =>
          async payload => {
            const capture = await createCapture(payload.scale ?? 2);
            self.requestAnimationFrame = capture.schedule;
            return start(payload, {
              videoExportTick: 0, audioCapabilities: capture.capabilities, audioCommand: capture.command,
              gameServices: {request: capture.service},
              present: (pointer, width, height, pitch) =>
                capture.present(engine.HEAPU8.subarray(pointer, pointer + pitch * height), width, height, pitch),
              captureVideoFrame: () => capture.capture(engine),
            });
          }, error => () => { throw error; });
      } else {
        await start(data.payload, {
          audioCapabilities: {fluidsynth: false, fluidStatus: ''}, audioCommand: () => {}, present: () => {},
          replayCheckpoint: (frame, bytes) => postMessage({type: 'replay-checkpoint', frame, bytes}, [bytes.buffer]),
          replayCheckpointDone: () => postMessage({type: 'replay-checkpoint-done'}),
        });
      }
      return;
    }
    if (data.type === 'start') {
      if (engine) throw new Error('Player already started');
      joystickAvailable = data.joystickAvailable === true;
      const present = createRenderer(data.canvas);
      const engineName = data.engineName;
      importScripts(new URL('player-files.js', data.runtimeBase).href,
        new URL(`${engineName}.js`, data.runtimeBase).href);
      const storage = self.openPlayerStorage(data.storage);
      checkpointWorker = createReplayCheckpoints(data);
      const refreshParty = space => data.refreshPartyEndpoint ? () => new Promise(resolve => {
        const {port1, port2} = new MessageChannel();
        const finish = value => {
          clearTimeout(timer);
          port1.close();
          resolve(value);
        };
        const timer = setTimeout(() => finish(null), 3000);
        port1.onmessage = event => finish(event.data);
        postMessage({type: 'party-endpoint', space, port: port2}, [port2]);
      }) : undefined;
      const switchSpace = space => {
        if (!Object.hasOwn(data.netplaySpaces ?? {}, space) || !engine?.netplay || engine.netplay.state() > 0 || engine.party?.get('phase') > 0 || engine.party?.v2?.active()) return false;
        const next = createNetplay(data.netplaySpaces[space], data.netplayRtc, data.runtimeBase, data.recordingMaps);
        if (!next) return false;
        if (engine.netplay.watchEnabled()) next.watch({op: 'enable', advanced:engine.netplay.watchAdvanced()});
        engine.netplay.stopDirectory();
        engine.netplay.close();
        engine.netplay = next;
        engine.party?.v2?.reset();
        engine.party?.close();
        engine.party = createKaiParty(data.netplaySpaces[space], data.netplayRtc, refreshParty(space));
        return true;
      };
      videoExportService = createVideoExportService(data, createGameServices(data.gameServices, data.workId, data.runtimeBase, switchSpace));
      observe = data.observe;
      let generation = 0;
      const audioPort = data.audioPort;
      audioPort.onmessage = ({data: state}) => {
        if (engine && state.generation === generation) engine.audioState = state;
      };
      engine = await createEasyRpgEngine({
        canvas: data.canvas, workId: data.workId, sampleRate: data.sampleRate,
        audioCapabilities: data.audioCapabilities,
        gamePackages: storage?.packages ?? data.packages, gameArguments: data.arguments, keyNames: {},
        readGameFile: storage?.read,
        mountSaves: storage && ((FS, paths) => storage.mountSaves(FS, paths, writeStorage)),
        movieSource: storage?.movieSource,
        party: createKaiParty(data.netplayEndpoint, data.netplayRtc, refreshParty(null)),
        netplay: createNetplay(data.netplayEndpoint, data.netplayRtc, data.runtimeBase, data.recordingMaps),
        gameServices: videoExportService,
        observeInputCheckpoint: observe ? (frame, digest) =>
          postMessage({type: 'player-event', event: {type: 'input-checkpoint', frame, digest}}) : undefined,
        startReplayPrecompute: payload => checkpointWorker.start(JSON.parse(payload)),
        closeReplayPrecompute: () => checkpointWorker.close(),
        findReplayCheckpoint: checkpointWorker.find,
        replayCheckpointSize: checkpointWorker.size,
        copyReplayCheckpoint: checkpointWorker.copy,
        audioCommand: command => {
          if (command.op === 'config' && command.soundfont?.startsWith('/') && engine && command.soundfont !== forwardedSoundfont) {
            try {
              command.file = {path: command.soundfont, bytes: engine.FS.readFile(command.soundfont)};
              forwardedSoundfont = command.soundfont;
            } catch (error) { console.warn(`Soundfont could not be forwarded: ${error}`); }
          }
          if (command.op === 'bgm' || command.op === 'stop') {
            generation++;
            if (engine) engine.audioState = {playing: command.op === 'bgm', playedOnce: false, ticks: 0};
          }
          if (observe) postMessage({type: 'player-event', event: {type: 'audio', op: command.op, path: command.path}});
          audioPort.postMessage({...command, generation}, command.file ? [command.file.bytes.buffer] : []);
        },
        getPreloadedPackage: () => data.runtimeData,
        instantiateWasm: (imports, receiveInstance) => {
          const instance = new WebAssembly.Instance(data.wasmModule, imports);
          receiveInstance(instance, data.wasmModule);
          return instance.exports;
        },
        locateFile: path => new URL(path.replace(/^easyrpg-player\.wasm$/, `${engineName}.wasm`), data.runtimeBase).href,
        setStatus: () => postMessage({type: 'startup-progress'}),
        readConsoleLine,
        useSystemNameInput: () => data.systemNameInput === true,
        beginNameInput, pollNameInput, cancelNameInput,
        confirmFileOutput,
        getJoystickAvailable: () => joystickAvailable,
        consoleCommand,
        getConsoleGeneration: () => consoleGeneration,
        present,
        print: (...values) => postMessage({type: 'log', level: 'info', message: values.join(' ')}),
        printErr: (...values) => postMessage({type: 'log', level: 'error', message: values.join(' ')}),
        onAbort: message => report(new Error(message)),
      });
      installManiacArgbPack(engine);
      engine.initApi();
    } else if (engine) {
      if (data.type === 'name-input-result') {
        if (nameInput?.id === data.id && !('value' in nameInput))
          nameInput.value = typeof data.value === 'string' ? data.value : null;
      }
      else if (data.type === 'console-input-result') {
        if (consoleInput?.id === data.id) finishConsoleInput(data.value);
      }
      else if (data.type === 'file-output-confirmation-result') {
        if (fileOutputConfirmation?.id === data.id) finishFileOutputConfirmation(data.answer);
      }
      else if (data.type === 'console-closed') {
        if (consoleOwned && data.generation === consoleGeneration) consoleCommand({op: 'close'});
      }
      else if (data.type === 'key') engine._web_key(data.key, data.pressed ? 1 : 0);
      else if (data.type === 'mouse') engine._web_mouse(data.x, data.y, data.focus ? 1 : 0, data.absolute ? 1 : 0);
      else if (data.type === 'mouse-relative') engine._web_mouse_relative(data.dx, data.dy);
      else if (data.type === 'pointer-locked') engine._web_pointer_locked(data.locked ? 1 : 0);
      else if (data.type === 'touch') engine._web_touch(data.id, data.x, data.y, data.pressed ? 1 : 0);
      else if (data.type === 'gamepad') engine._web_gamepad(...data.axes, ...data.triggers);
      else if (data.type === 'netplay-network-change') engine.netplay?.refreshDirectory();
      else if (data.type === 'netplay-runtime') engine.netplay?.runtime(data);
      else if (data.type === 'focus') {
        engine._web_focus(data.focused ? 1 : 0, data.fullscreen ? 1 : 0);
        if (observe) postMessage({type: 'player-event', event: {type: 'focus', focused: data.focused, paused: Boolean(engine.paused)}});
        engine.netplay?.runtime(data);
      } else if (data.type === 'capture') engine._web_capture();
      else if (data.type === 'stop') {
        videoExportService?.close();
        checkpointWorker?.close();
        engine.stopping = true;
        engine.netplay?.stopDirectory();
        engine.netplay?.endMatch('closed');
        engine.party?.v2?.reset();
        engine.party?.close();
        cancelNameInput();
        consoleCommand({op: 'close'});
        finishConsoleInput(null);
        finishFileOutputConfirmation(false);
        await netplayRecordingOutbox?.flush();
        if (engine.stopped) engine.syncSaves().then(() => postMessage({type: 'stopped'})).catch(() => {});
        else engine._web_stop();
      }
      else if (data.type === 'movie-state') {
        if (engine.webMovie?.id === data.id) Object.assign(engine.webMovie, data.state);
      }
      else if (data.type === 'upload') {
        // A file picker can finish after exit, including while a save flush is being retried.
        if (engine.stopping || engine.stopped) return;
        const bytes = new Uint8Array(data.bytes);
        const pointer = engine._malloc(bytes.length);
        try {
          engine.HEAPU8.set(bytes, pointer);
          if (data.kind === 'save') engine.api_private.uploadSavegameStep2(data.slot, pointer, bytes.length);
          else if (data.kind === 'soundfont') {
            engine.api_private.uploadSoundfontStep2(data.name, pointer, bytes.length);
            forwardedSoundfont = '';
          }
          else if (data.kind === 'font') engine.api_private.uploadFontStep2(data.name, pointer, bytes.length);
          engine.api.refreshScene();
        } finally { engine._free(pointer); }
      }
    }
  } catch (error) { report(error); }
};
