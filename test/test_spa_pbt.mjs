import assert from 'node:assert/strict';
import crypto from 'node:crypto';
import zlib from 'node:zlib';
import {loadSpa} from './spa_support.mjs';

const {pbt} = loadSpa('spa-pbt.js');
const enc = new TextEncoder();

// Multi-block UTF-8 prose (> 4096 B) + incompressible block check.
const prose = ('Chapter One — “Café & Grüße.”  Extra   spaces\r\n\r\n\r\nNext line.\tTail\n').repeat(140);
const rawBytes = enc.encode(prose);
const packed = await pbt.pack(rawBytes);

// Independently verify PBT1 framing against Node/zlib (matches scripts/pack_book.py).
const view = new DataView(packed.buffer, packed.byteOffset, packed.byteLength);
assert.equal(String.fromCharCode(...packed.subarray(0, 4)), 'PBT1');
assert.equal(view.getUint32(4, true), rawBytes.length);
assert.equal(view.getUint32(8, true), 4096);
const blocks = Math.ceil(rawBytes.length / 4096);
assert.equal(view.getUint32(12, true), blocks);
const tableEnd = 16 + 4 * (blocks + 1);
assert.equal(view.getUint32(16, true), tableEnd);
assert.equal(view.getUint32(16 + 4 * blocks, true), packed.length);

const decodedChunks = [];
for (let b = 0; b < blocks; b++) {
  const start = view.getUint32(16 + 4 * b, true);
  const end = view.getUint32(20 + 4 * b, true);
  const stored = view.getUint32(start, true);
  const crc = view.getUint32(start + 4, true);
  const payload = packed.subarray(start + 8, end);
  assert.equal(payload.length, stored & 0x7fffffff);
  const plain = stored >= 0x80000000 ? payload : zlib.inflateSync(payload);
  assert.equal(pbt.crc32(plain), crc);
  decodedChunks.push(plain);
}
assert.deepEqual(Buffer.concat(decodedChunks), Buffer.from(rawBytes));
assert.deepEqual(await pbt.unpack(packed), rawBytes);

// Incompressible short UTF-8 payload falls back to raw block flag (0x80000000).
const noisy = enc.encode('A!#Z9@qW%3^kL&2*mP');
const noisyPacked = await pbt.pack(noisy);
const nv = new DataView(noisyPacked.buffer, noisyPacked.byteOffset, noisyPacked.byteLength);
const firstAt = nv.getUint32(16, true);
assert(nv.getUint32(firstAt, true) >= 0x80000000);
assert.deepEqual(await pbt.unpack(noisyPacked), new Uint8Array(noisy));

// Rejection cases: empty & invalid UTF-8.
await assert.rejects(pbt.pack(new Uint8Array(0)));
await assert.rejects(pbt.pack(new Uint8Array([0xff, 0xfe])));

// Upload normalization (BOM strip, CR drop, tabs/spaces collapse, smart quotes).
const prepared = new TextDecoder().decode(pbt.prepare(enc.encode('\ufeff“Hi\u00a0there” —   test\r\n\r\n\r\n\r\nend  \n')));
assert.equal(prepared, '"Hi there" - test\n\nend');

// Filename sanitization and byte-length cap for .md.pbt / .pbt.
assert.equal(pbt.fileName('Novel.epub', '.md.pbt'), 'Novel.md.pbt');
assert.equal(pbt.fileName('Story.md.pbt', '.md.pbt'), 'Story.md.pbt');
assert.equal(pbt.fileName('Draft..txt', '.pbt'), 'Draft.pbt');
assert.equal(pbt.fileName('Moby Dick; or, The Whale', '.pbt'), 'Moby Dick; or, The Whale.pbt');
assert.equal(pbt.fileName('a"b\\c?', '.pbt'), 'a_b_c.pbt');
const longName = pbt.fileName('Ü'.repeat(80), '.md.pbt');
assert(longName.endsWith('.md.pbt'));
assert(pbt.utf8Length(longName) <= 88);

console.log('test_spa_pbt: passed');
