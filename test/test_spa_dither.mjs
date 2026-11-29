import assert from 'node:assert/strict';
import {loadSpa} from './spa_support.mjs';

const {dither} = loadSpa('spa-dither.js');
assert.equal(dither.W, 250);
assert.equal(dither.H, 122);
assert.equal(dither.ROW, 32);
assert.equal(dither.BYTES, 3904);

// Alpha compositing on white + brightness/contrast luma calculation.
const rgba = new Uint8ClampedArray([
  0, 0, 0, 255,       // black
  255, 255, 255, 255, // white
  0, 0, 0, 0,         // transparent -> white
]);
const g = dither.grey(rgba);
assert.equal(Math.round(g[0]), 0);
assert.equal(Math.round(g[1]), 255);
assert.equal(Math.round(g[2]), 255);

// Floyd-Steinberg vs threshold produce binary 0/1 arrays of W*H.
const mid = new Float32Array(dither.W * dither.H).fill(127);
const fsBits = dither.dither(mid, 'floyd', 128, false);
assert.equal(fsBits.length, dither.W * dither.H);
let ones = 0;
for (const b of fsBits) {
  assert(b === 0 || b === 1);
  ones += b;
}
assert(ones > 1000 && ones < fsBits.length - 1000);

const invBits = dither.dither(mid, 'threshold', 128, true);
assert.equal(invBits[0], 1);

// Pack / unpack round-trip and LSB-first byte mapping.
const bits = new Uint8Array(dither.W * dither.H);
bits[0] = 1;                  // (0,0) -> byte 0, bit 0
bits[7] = 1;                  // (7,0) -> byte 0, bit 7
bits[8] = 1;                  // (8,0) -> byte 1, bit 0
bits[121 * dither.W + 249] = 1; // last visible pixel
const packed = dither.pack(bits);
assert.equal(packed.length, 3904);
assert.equal(packed[0], 0x81);
assert.equal(packed[1], 0x01);
assert.deepEqual(dither.unpack(packed), bits);
assert.throws(() => dither.unpack(new Uint8Array(10)), RangeError);

const previewRgba = dither.toRgba(bits);
assert.equal(previewRgba.length, dither.W * dither.H * 4);
assert.deepEqual([...previewRgba.subarray(0, 4)], [247, 244, 237, 255]); // bit=1 -> paper
assert.deepEqual([...previewRgba.subarray(4, 8)], [27, 26, 23, 255]);    // bit=0 -> ink

// Image placement calculation.
const p90 = dither.place(122, 250, {mode: 'fit', rotate: 90, zoom: 100});
assert.equal(Math.round(p90.w), 122);
assert.equal(Math.round(p90.h), 250);

console.log('test_spa_dither: passed');
