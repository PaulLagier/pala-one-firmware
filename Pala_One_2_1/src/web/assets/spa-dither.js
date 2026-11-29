// Screensaver bitmaps: 250x122, 1 bit per pixel, rows of 32 bytes, LSB
// first, bit set = white. The layout src/ui/screensavers.cpp hands to
// drawXBitmap and /screensavers/thumb converts to BMP.
(function (G) {
  'use strict';
  var P = G.Pala || (G.Pala = {});
  var W = 250, H = 122, ROW = 32, BYTES = ROW * H;

  // Luma of RGBA pixels composited on white, with brightness (-100..100)
  // and contrast (-100..100) applied around mid-grey.
  function grey(rgba, options) {
    options = options || {};
    var brightness = (options.brightness || 0) * 2.55;
    var c = Math.max(-99, Math.min(100, options.contrast || 0)) * 2.55;
    var factor = (259 * (c + 255)) / (255 * (259 - c));
    var out = new Float32Array(rgba.length / 4);
    for (var i = 0, p = 0; p < out.length; i += 4, p++) {
      var a = rgba[i + 3] / 255;
      var l = (rgba[i] * 299 + rgba[i + 1] * 587 + rgba[i + 2] * 114) / 1000;
      l = l * a + 255 * (1 - a);
      out[p] = factor * (l + brightness - 128) + 128;
    }
    return out;
  }

  // 1 = white. `method` is 'threshold' or 'floyd'.
  function dither(levels, method, threshold, invert) {
    var t = threshold == null ? 128 : threshold, bits = new Uint8Array(W * H);
    var work = method === 'floyd' ? Float32Array.from(levels) : levels;
    for (var y = 0; y < H; y++) {
      for (var x = 0; x < W; x++) {
        var p = y * W + x, old = work[p], white = old >= t;
        bits[p] = white !== !!invert ? 1 : 0;
        if (method !== 'floyd') continue;
        var err = old - (white ? 255 : 0);
        if (x + 1 < W) work[p + 1] += err * 7 / 16;
        if (y + 1 < H) {
          if (x > 0) work[p + W - 1] += err * 3 / 16;
          work[p + W] += err * 5 / 16;
          if (x + 1 < W) work[p + W + 1] += err / 16;
        }
      }
    }
    return bits;
  }

  function pack(bits) {
    var out = new Uint8Array(BYTES);
    for (var y = 0; y < H; y++)
      for (var x = 0; x < W; x++)
        if (bits[y * W + x]) out[y * ROW + (x >> 3)] |= 1 << (x & 7);
    return out;
  }

  function unpack(bytes) {
    if (bytes.length !== BYTES) throw new RangeError('Screensaver must be ' + BYTES + ' bytes');
    var bits = new Uint8Array(W * H);
    for (var y = 0; y < H; y++)
      for (var x = 0; x < W; x++)
        bits[y * W + x] = bytes[y * ROW + (x >> 3)] >> (x & 7) & 1;
    return bits;
  }

  function toRgba(bits, ink, paper) {
    ink = ink || [27, 26, 23];
    paper = paper || [247, 244, 237];
    var out = new Uint8ClampedArray(W * H * 4);
    for (var p = 0; p < bits.length; p++) {
      var c = bits[p] ? paper : ink;
      out[p * 4] = c[0]; out[p * 4 + 1] = c[1]; out[p * 4 + 2] = c[2]; out[p * 4 + 3] = 255;
    }
    return out;
  }

  // Placement of a source image on the 250x122 canvas: 'fit' letterboxes,
  // 'fill' crops. zoom is a percentage; pan is in screen pixels; rotation
  // is a multiple of 90 degrees.
  function place(srcW, srcH, options) {
    options = options || {};
    var turn = ((options.rotate || 0) % 360 + 360) % 360, swap = turn % 180 !== 0;
    var w = swap ? srcH : srcW, h = swap ? srcW : srcH;
    var base = (options.mode === 'fill' ? Math.max : Math.min)(W / w, H / h);
    var scale = base * (options.zoom || 100) / 100;
    return {
      cx: W / 2 + (options.panX || 0), cy: H / 2 + (options.panY || 0),
      w: srcW * scale, h: srcH * scale, angle: turn * Math.PI / 180
    };
  }

  P.dither = { W: W, H: H, ROW: ROW, BYTES: BYTES, grey: grey, dither: dither, pack: pack, unpack: unpack, toRgba: toRgba, place: place };
})(typeof globalThis !== 'undefined' ? globalThis : this);
