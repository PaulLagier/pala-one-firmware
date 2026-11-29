// PBT1 packed-book encoder and the upload text pipeline, byte-compatible
// with scripts/pack_book.py and src/pure/packed_book.h.
(function (G) {
  'use strict';
  var P = G.Pala || (G.Pala = {});
  var BLOCK = 4096, MAX = 2097152, RAW = 0x80000000;
  var table;

  function crc32(bytes) {
    if (!table) {
      table = new Uint32Array(256);
      for (var n = 0; n < 256; n++) {
        var c = n;
        for (var k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
        table[n] = c >>> 0;
      }
    }
    var crc = 0xffffffff;
    for (var i = 0; i < bytes.length; i++) crc = table[(crc ^ bytes[i]) & 255] ^ (crc >>> 8);
    return (crc ^ 0xffffffff) >>> 0;
  }

  function streamBytes(bytes, transform) {
    return new Response(new Blob([bytes]).stream().pipeThrough(transform))
      .arrayBuffer().then(function (b) { return new Uint8Array(b); });
  }
  // RFC 1950 zlib streams, as zlib.compress() writes them.
  function deflate(bytes) { return streamBytes(bytes, new CompressionStream('deflate')); }
  function inflate(bytes) { return streamBytes(bytes, new DecompressionStream('deflate')); }

  // Port of normalizeTypography() + compactText() in src/pure/text_util.cpp:
  // the bytes the device would have stored for the same text uploaded raw.
  function prepare(input) {
    var n = input.length, out = new Uint8Array(n), o = 0, i = 0;
    var lastSpace = false, newlines = 0, anchor = 0;
    if (n >= 3 && input[0] === 0xef && input[1] === 0xbb && input[2] === 0xbf) i = 3;
    function put(c) {
      if (c === 13) return;
      if (c === 9) c = 32;
      if (c === 10) {
        o = Math.min(o, anchor);
        if (++newlines <= 2) { out[o++] = 10; anchor = o; }
        lastSpace = false;
        return;
      }
      newlines = 0;
      if (c === 32) {
        if (!lastSpace) { out[o++] = 32; lastSpace = true; }
        return;
      }
      lastSpace = false;
      out[o++] = c;
      anchor = o;
    }
    while (i < n) {
      var b0 = input[i], b1 = input[i + 1], b2 = input[i + 2];
      if (b0 === 0xc2 && i + 1 < n) {
        if (b1 === 0xa0) { put(32); i += 2; continue; }
        if (b1 === 0xab || b1 === 0xbb) { put(34); i += 2; continue; }
        if (b1 === 0x91 || b1 === 0x92) { put(39); i += 2; continue; }
      }
      if (b0 === 0xe2 && i + 2 < n && b1 === 0x80) {
        if (b2 >= 0x98 && b2 <= 0x9b) { put(39); i += 3; continue; }
        if ((b2 >= 0x9c && b2 <= 0x9f) || b2 === 0xb9 || b2 === 0xba) { put(34); i += 3; continue; }
        if (b2 >= 0x93 && b2 <= 0x95) { put(45); i += 3; continue; }
        if (b2 === 0xa6) { put(46); put(46); put(46); i += 3; continue; }
      }
      put(b0);
      i++;
    }
    while (o > 0 && (out[o - 1] === 32 || out[o - 1] === 10)) o--;
    return out.slice(0, o);
  }

  function u32(view, at, value) { view.setUint32(at, value >>> 0, true); }

  function mapPool(count, limit, fn) {
    if (!count) return Promise.resolve();
    var next = 0, workers = [], n = Math.min(count, limit || 1);
    function run() {
      var i = next++;
      if (i >= count) return Promise.resolve();
      return Promise.resolve().then(function () { return fn(i); }).then(run);
    }
    for (var w = 0; w < n; w++) workers.push(run());
    return Promise.all(workers);
  }

  // `options.deflate` swaps the compressor (tests inject a deterministic
  // one); the container framing never depends on it.
  function pack(text, options) {
    var compress = (options && options.deflate) || deflate;
    if (!(text.length > 0 && text.length <= MAX))
      return Promise.reject(new RangeError('Text must contain 1 through ' + MAX + ' bytes'));
    try { new TextDecoder('utf-8', { fatal: true }).decode(text); }
    catch (e) { return Promise.reject(e); }
    var count = Math.ceil(text.length / BLOCK), blocks = new Array(count);
    return mapPool(count, 8, function (b) {
      var chunk = text.subarray(b * BLOCK, Math.min(text.length, (b + 1) * BLOCK));
      return compress(chunk).then(function (z) {
        var raw = z.length >= chunk.length;
        blocks[b] = { raw: raw, crc: crc32(chunk), payload: raw ? chunk : z };
      });
    }).then(function () {
      var tableEnd = 16 + 4 * (count + 1), size = tableEnd;
      blocks.forEach(function (x) { size += 8 + x.payload.length; });
      var out = new Uint8Array(size), view = new DataView(out.buffer);
      out.set([80, 66, 84, 49]);
      u32(view, 4, text.length); u32(view, 8, BLOCK); u32(view, 12, count);
      var cursor = tableEnd;
      u32(view, 16, cursor);
      blocks.forEach(function (x, i) {
        u32(view, cursor, x.payload.length + (x.raw ? RAW : 0));
        u32(view, cursor + 4, x.crc);
        out.set(x.payload, cursor + 8);
        cursor += 8 + x.payload.length;
        u32(view, 16 + 4 * (i + 1), cursor);
      });
      return out;
    });
  }

  // Full decode with every check the firmware makes; used to verify a
  // freshly packed book before it leaves the browser.
  function unpack(data, options) {
    var expand = (options && options.inflate) || inflate;
    var view = new DataView(data.buffer, data.byteOffset, data.byteLength);
    function fail(why) { return Promise.reject(new Error('PBT1: ' + why)); }
    if (data.length < 20 || String.fromCharCode(data[0], data[1], data[2], data[3]) !== 'PBT1') return fail('magic');
    var size = view.getUint32(4, true), count = view.getUint32(12, true);
    if (!size || size > MAX || view.getUint32(8, true) !== BLOCK || count !== Math.ceil(size / BLOCK)) return fail('header');
    var tableEnd = 16 + 4 * (count + 1);
    if (data.length < tableEnd || view.getUint32(16, true) !== tableEnd ||
        view.getUint32(16 + 4 * count, true) !== data.length) return fail('offsets');
    var out = new Uint8Array(size);
    return mapPool(count, 8, function (b) {
      var start = view.getUint32(16 + 4 * b, true), end = view.getUint32(20 + 4 * b, true);
      var stored = view.getUint32(start, true), length = stored & 0x7fffffff;
      var expected = Math.min(BLOCK, size - b * BLOCK), payload = data.subarray(start + 8, end);
      if (end - start !== length + 8 || !length || length > BLOCK) return fail('block ' + b);
      var raw = stored >= RAW;
      return (raw ? Promise.resolve(payload) : expand(payload)).then(function (block) {
        if (block.length !== expected || (raw && length !== expected)) return fail('size ' + b);
        if (crc32(block) !== view.getUint32(start + 4, true)) return fail('crc ' + b);
        out.set(block, b * BLOCK);
      });
    }).then(function () { return out; });
  }

  function utf8Length(s) { return new TextEncoder().encode(s).length; }

  // Mirrors sanitizeUploadedFilename() so the device keeps the name the
  // browser chose: safe bytes only, no "..", and "/books/" + name must fit
  // BookInfo::path. A stem that itself ends in a book extension would
  // change the format the device infers (".md" + ".pbt"), so it is dropped.
  function fileName(stem, ext, limit) {
    limit = (limit || 89) - 1;
    var clean = String(stem || '').normalize('NFC').replace(/[\u0000-\u001f\u007f]/g, '')
      .replace(/[^A-Za-z0-9_\- .,;'!()&\u0080-\uffff]/g, '_');
    for (;;) {
      var next = clean.replace(/\.(txt|md|markdown|epub|pbt)$/i, '');
      if (next === clean) break;
      clean = next;
    }
    clean = clean.replace(/\.{2,}/g, '.').replace(/^[.\s]+/, '').trim() || 'book';
    var chars = Array.from(clean);
    while (chars.length > 1 && utf8Length(chars.join('') + ext) > limit) chars.pop();
    clean = chars.join('').replace(/[.\s_-]+$/, '') || 'book';
    return clean + ext;
  }

  P.pbt = {
    BLOCK: BLOCK, MAX: MAX, crc32: crc32, deflate: deflate, inflate: inflate, mapPool: mapPool,
    prepare: prepare, pack: pack, unpack: unpack, fileName: fileName, utf8Length: utf8Length
  };
})(typeof globalThis !== 'undefined' ? globalThis : this);
