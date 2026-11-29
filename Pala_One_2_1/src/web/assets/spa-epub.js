// EPUB -> Markdown / plain text in the browser. A port of Leserei's
// pipeline: the XHTML becomes a small document model (blocks of inline
// nodes), cleanup steps rewrite it, and a serializer prints it.
//   inline: {t:'text',value} {t:'emph'|'strong',children} {t:'code',value}
//           {t:'link',href,title,children} {t:'break'}
//   block:  {t:'heading',level,inline} {t:'para',inline} {t:'sceneBreak'}
//           {t:'list',ordered,items:[{children}]} {t:'quote',children}
//           {t:'codeBlock',value}
(function (G) {
  'use strict';
  var P = G.Pala || (G.Pala = {});

  function EpubError(code, detail) {
    var e = new Error(detail || code);
    e.code = code;
    return e;
  }

  // ---- ZIP ---------------------------------------------------------------
  function inflateRaw(bytes) {
    return new Response(new Blob([bytes]).stream().pipeThrough(new DecompressionStream('deflate-raw')))
      .arrayBuffer().then(function (b) { return new Uint8Array(b); });
  }

  function unzip(data) {
    var v = new DataView(data.buffer, data.byteOffset, data.byteLength), eocd = -1;
    for (var i = data.length - 22; i >= Math.max(0, data.length - 65557); i--) {
      if (v.getUint32(i, true) === 0x06054b50) { eocd = i; break; }
    }
    if (eocd < 0) throw EpubError('not_zip');
    var total = v.getUint16(eocd + 10, true), at = v.getUint32(eocd + 16, true);
    var utf8 = new TextDecoder('utf-8'), entries = {};
    for (var n = 0; n < total; n++) {
      if (at + 46 > data.length || v.getUint32(at, true) !== 0x02014b50) throw EpubError('not_zip');
      var nameLength = v.getUint16(at + 28, true), extra = v.getUint16(at + 30, true), note = v.getUint16(at + 32, true);
      var entry = {
        name: utf8.decode(data.subarray(at + 46, at + 46 + nameLength)),
        flags: v.getUint16(at + 8, true), method: v.getUint16(at + 10, true),
        packed: v.getUint32(at + 20, true), size: v.getUint32(at + 24, true),
        local: v.getUint32(at + 42, true)
      };
      if (entry.packed === 0xffffffff || entry.local === 0xffffffff) throw EpubError('zip64');
      entries[entry.name] = entry;
      at += 46 + nameLength + extra + note;
    }
    function read(name) {
      var e = entries[name];
      if (!e) return Promise.reject(EpubError('missing', name));
      if (e.flags & 1) return Promise.reject(EpubError('drm', name));
      if (v.getUint32(e.local, true) !== 0x04034b50) return Promise.reject(EpubError('not_zip'));
      var start = e.local + 30 + v.getUint16(e.local + 26, true) + v.getUint16(e.local + 28, true);
      var body = data.subarray(start, start + e.packed);
      if (e.method === 0) return Promise.resolve(body);
      if (e.method === 8) return inflateRaw(body);
      return Promise.reject(EpubError('zip_method', String(e.method)));
    }
    function text(name) {
      return read(name).then(function (b) { return new TextDecoder('utf-8').decode(b); });
    }
    return { entries: entries, read: read, text: text };
  }

  // ---- DOM helpers (browser DOMs and the minimal test DOM alike) ---------
  function tag(node) {
    return String(node.localName || node.nodeName || '').toLowerCase().replace(/^.*:/, '');
  }
  function kids(node) { return node && node.childNodes ? Array.prototype.slice.call(node.childNodes) : []; }
  function elements(node) { return kids(node).filter(function (c) { return c.nodeType === 1; }); }
  // Descendant elements in document order matching `test`; the first only
  // unless `all`.
  function find(node, test, all) {
    if (typeof test === 'string') { var name = test; test = function (el) { return tag(el) === name; }; }
    var hits = [];
    (function walk(n) {
      elements(n).forEach(function (c) {
        if (!all && hits.length) return;
        if (test(c)) hits.push(c);
        walk(c);
      });
    })(node);
    return all ? hits : hits[0] || null;
  }
  function textOf(node) {
    if (!node) return '';
    if (node.nodeType === 3 || node.nodeType === 4) return node.nodeValue || '';
    return kids(node).map(textOf).join('');
  }
  function attr(node, name) { return (node && node.getAttribute && node.getAttribute(name)) || ''; }
  function squash(s) { return s.replace(/\s+/g, ' ').trim(); }

  function parseHtml(parse, source) {
    var doc = parse(source, 'application/xhtml+xml');
    return find(doc, 'parsererror') ? parse(source, 'text/html') : doc;
  }
  function bodyOf(doc) { return find(doc, 'body') || elements(doc)[0] || doc; }

  function resolve(base, href) {
    var parts = (base + decodeURIComponent(href.split('#')[0])).split('/'), out = [];
    parts.forEach(function (p) {
      if (p === '..') out.pop();
      else if (p && p !== '.') out.push(p);
    });
    return out.join('/');
  }

  // ---- Extraction ----------------------------------------------------------
  var BLOCK_TAGS = set('p div section article aside blockquote h1 h2 h3 h4 h5 h6 li dt dd tr td th pre figure figcaption header footer main nav');
  var SKIP_TAGS = set('script style nav head');
  function set(words) {
    var out = {};
    words.split(' ').forEach(function (w) { out[w] = 1; });
    return out;
  }
  function isHeading(t) { return /^h[1-6]$/.test(t); }

  function hasNestedBlocks(el) {
    return elements(el).some(function (c) {
      var t = tag(c);
      return BLOCK_TAGS[t] || t === 'ul' || t === 'ol' || t === 'hr';
    });
  }

  function extractInline(el) {
    var inline = [];
    kids(el).forEach(function (node) {
      if (node.nodeType === 3 || node.nodeType === 4) {
        var value = (node.nodeValue || '').replace(/\s+/g, ' ');
        if (value) inline.push({ t: 'text', value: value });
        return;
      }
      if (node.nodeType !== 1) return;
      var t = tag(node);
      if (t === 'br') inline.push({ t: 'break' });
      else if (t === 'strong' || t === 'b') inline.push({ t: 'strong', children: extractInline(node) });
      else if (t === 'em' || t === 'i' || t === 'cite') inline.push({ t: 'emph', children: extractInline(node) });
      else if (t === 'code') inline.push({ t: 'code', value: squash(textOf(node)) });
      else if (t === 'a') {
        inline.push({ t: 'link', href: attr(node, 'href'), title: attr(node, 'title'), children: extractInline(node) });
      } else if (t !== 'img') inline.push.apply(inline, extractInline(node));
    });
    return inline;
  }

  function inlineText(inline) {
    var text = '';
    inline.forEach(function (n) {
      if (n.t === 'text' || n.t === 'code') text += n.value;
      else if (n.children) text += inlineText(n.children);
      else if (n.t === 'break') text += '\n';
    });
    return text.trim();
  }

  function blockText(b) {
    if (b.t === 'heading' || b.t === 'para') return inlineText(b.inline);
    if (b.t === 'quote') return b.children.map(blockText).join(' ').trim();
    if (b.t === 'list') {
      return b.items.map(function (it) { return it.children.map(blockText).join(' '); }).join(' ').trim();
    }
    if (b.t === 'codeBlock') return b.value.trim();
    return '* * *';
  }

  function extractChildren(el) {
    var blocks = [];
    elements(el).forEach(function (c) { blocks.push.apply(blocks, extractBlocks(c)); });
    return blocks;
  }

  function extractBlocks(el) {
    var t = tag(el);
    if (SKIP_TAGS[t]) return [];
    if (t === 'hr') return [{ t: 'sceneBreak' }];
    if (t === 'blockquote') {
      var children = extractChildren(el);
      return children.length ? [{ t: 'quote', children: children }] : [];
    }
    if (t === 'ul' || t === 'ol') {
      var items = [];
      elements(el).forEach(function (li) {
        if (tag(li) !== 'li') return;
        var blocks = hasNestedBlocks(li) ? extractChildren(li) : [{ t: 'para', inline: extractInline(li) }];
        if (blocks.some(blockText)) items.push({ children: blocks });
      });
      return items.length ? [{ t: 'list', ordered: t === 'ol', items: items }] : [];
    }
    if (t === 'pre') {
      var value = textOf(el);
      return value ? [{ t: 'codeBlock', value: value }] : [];
    }
    if (isHeading(t)) {
      var heading = extractInline(el);
      return inlineText(heading) ? [{ t: 'heading', level: +t[1], inline: heading }] : [];
    }
    if (BLOCK_TAGS[t]) {
      if (hasNestedBlocks(el)) return extractChildren(el);
      var inline = extractInline(el);
      return inlineText(inline) ? [{ t: 'para', inline: inline }] : [];
    }
    return extractChildren(el);
  }

  // bodies: <body> elements in spine order -> chapters with blocks.
  function extract(bodies) {
    return bodies.map(extractChildren).filter(function (blocks) { return blocks.length; });
  }

  // ---- Front matter (Leserei's "remove front matter") -----------------------
  var FRONT_MATTER_HREF = /(?:^|\/)(nav|toc|cover|title-?page|titlepage|title|copyright|dedication|halftitle|half-?title|contents?|colophon|imprint|acknowledgments?|epigraph|praises?|alsoby|also-by|about-the-\w+|about-?the-?author|author|frontmatter|front-?matter|fm\d|prelim)(?:[._-]|\.|$)/i;
  var TOC_HEADING = /^(table of contents|contents|inhaltsverzeichnis|table des mati[e\u00e8]res)$/i;

  function isNavBody(body) {
    var nav = find(body, 'nav');
    if (!nav) return false;
    var bodyText = squash(textOf(body)), navText = squash(textOf(nav));
    if (navText.length && bodyText.length && navText.length / bodyText.length > 0.9) return true;
    var blocks = elements(body).filter(function (el) { return !/^(head|script|style)$/.test(tag(el)); });
    return blocks.length === 1 && tag(blocks[0]) === 'nav';
  }

  function isTocBody(body) {
    if (find(body, function (el) { return /\btoc\b/i.test(attr(el, 'epub:type')); })) return true;
    if (TOC_HEADING.test(squash(textOf(find(body, function (el) { return /^h[1-3]$/.test(tag(el)); }))))) return true;
    var links = find(body, function (el) { return tag(el) === 'a' && el.hasAttribute && el.hasAttribute('href'); }, true);
    var text = squash(textOf(body));
    if (links.length >= 4 && text.length && text.length < 8000) {
      var linkText = links.map(function (a) { return squash(textOf(a)); }).join(' ');
      if (linkText.length / text.length > 0.45) return true;
    }
    return false;
  }

  function isFrontMatter(item) {
    if (!item.linear) return true;
    if (item.properties.some(function (p) { return p === 'nav' || p === 'cover-image' || p === 'cover'; })) return true;
    if (FRONT_MATTER_HREF.test(item.href.split('/').pop())) return true;
    return isNavBody(item.body) || isTocBody(item.body);
  }

  // ---- Cleanup steps ---------------------------------------------------------
  // Applies `fn` to every run of sibling blocks, innermost first.
  function siblings(blocks, fn) {
    return fn(blocks.map(function (b) {
      if (b.t === 'quote') return { t: 'quote', children: siblings(b.children, fn) };
      if (b.t === 'list') {
        return { t: 'list', ordered: b.ordered, items: b.items.map(function (it) { return { children: siblings(it.children, fn) }; }) };
      }
      return b;
    }));
  }
  function eachChapter(doc, fn) { return doc.map(function (blocks) { return siblings(blocks, fn); }); }
  function mapBlocks(doc, fn) { return eachChapter(doc, function (blocks) { return blocks.map(fn); }); }

  function mapText(inline, fn) {
    return inline.map(function (n) {
      if (n.t === 'text') return { t: 'text', value: fn(n.value) };
      if (!n.children) return n;
      return withChildren(n, mapText(n.children, fn));
    });
  }
  function withChildren(n, children) {
    var out = {};
    for (var k in n) out[k] = n[k];
    out.children = children;
    return out;
  }
  function mapDocText(doc, fn) {
    return mapBlocks(doc, function (b) {
      return b.inline ? { t: b.t, level: b.level, inline: mapText(b.inline, fn) } : b;
    });
  }

  // Calibre's unsmarten table plus Leserei's extensions.
  var ENTITIES = {
    mdash: '---', '#8212': '---', ndash: '--', '#8211': '--', hellip: '...', '#8230': '...',
    ldquo: '"', rdquo: '"', bdquo: '"', Prime: '"', '#8220': '"', '#8221': '"', '#8222': '"', '#8243': '"',
    lsquo: "'", rsquo: "'", prime: "'", '#8216': "'", '#8217': "'", '#8242': "'"
  };
  var HEX = { 2013: '--', 2014: '---', 2026: '...', 2018: "'", 2019: "'", '201a': "'", '201c': '"', '201d': '"', '201e': '"', 2032: "'", 2033: '"' };
  var CHARS = {};
  [['"', '\u201c\u201d\u201e\u2033\u00ab\u00bb\u201f\uff02\u2036'],
   ["'", '\u2018\u2019\u2032\u2039\u203a\u201a\u201b\u02bc\u02bb\uff07\u2035'],
   ['---', '\u2014\u2015'], ['--', '\u2013'], ['-', '\u2012\u2010\u2011\u2212\uff0d'],
   ['---------', '\u2e3b'], ['------', '\u2e3a'],
   ['...', '\u2026\u22ef'], ['..', '\u2025'], ['.', '\u2024\uff0e'],
   [' ', '\u00a0\u202f\u2000\u2001\u2002\u2003\u2004\u2005\u2006\u2007\u2008\u2009\u200a\u205f\u3000'],
   ['', '\ufeff\u200b\u200c\u200d'], ['*', '\u2022\u2023\u2043\u2219'],
   ['!', '\uff01'], [',', '\uff0c'], [':', '\uff1a'], [';', '\uff1b'], ['?', '\uff1f']
  ].forEach(function (pair) { pair[1].split('').forEach(function (c) { CHARS[c] = pair[0]; }); });
  var CHAR_RE = new RegExp('[' + Object.keys(CHARS).join('') + ']', 'g');

  function unsmarten(text) {
    return text
      .replace(/&(mdash|#8212|ndash|#8211|hellip|#8230|[lrb]dquo|Prime|#822[0-2]|#8243|[lr]squo|prime|#821[67]|#8242);/g,
        function (m, e) { return ENTITIES[e]; })
      .replace(CHAR_RE, function (c) { return CHARS[c]; })
      .replace(/&#x(2013|2014|2026|2018|2019|201a|201c|201d|201e|2032|2033);/gi, function (m, h) { return HEX[h.toLowerCase()]; })
      .replace(/ {2,}/g, ' ');
  }

  var INVISIBLE = /[\u00ad\ufeff\u200b-\u200f\u2060-\u2064]/g;
  function stripInvisible(doc) { return mapDocText(doc, function (s) { return s.replace(INVISIBLE, ''); }); }

  var SCENE_BREAK = '* * *';
  function isAsteriskDivider(line) { return /^\*(\s*\*){2,}$/.test(line); }
  function isSceneBreakLine(line) {
    var t = line.trim(), unescaped = t.replace(/\\\*/g, '*');
    return t === SCENE_BREAK || isAsteriskDivider(t) || (unescaped !== t && isAsteriskDivider(unescaped)) ||
      /^[-_#~=](\s*[-_#~=]){2,}$/.test(t) || /^\.{3,}$/.test(t) || /^[\u00b7\u2022](\s*[\u00b7\u2022]){2,}$/.test(t);
  }

  function standardizeSceneBreaks(doc) {
    return mapBlocks(doc, function (b) {
      if (b.t === 'para' && isSceneBreakLine(inlineText(b.inline))) return { t: 'sceneBreak' };
      if (b.t === 'heading') {
        var text = inlineText(b.inline).trim().replace(/\\\*/g, '*');
        if (isSceneBreakLine(text)) return { t: 'sceneBreak' };
        if (text === '*') return { t: 'para', inline: [{ t: 'text', value: '*' }] };
      }
      return b;
    });
  }

  // Emphasis hugs its words and is set apart from the text around it:
  // `<i>dark </i><i>and</i>` -> `*dark* *and*`.
  var GLUED_PUNCT = /[.!?,;:\])}'"\u00bb\u2026\u201d\u2019]/;
  function isEmphasis(n) { return n.t === 'emph' || n.t === 'strong'; }
  function trimEmphasis(inline) {
    return inline.map(function (n) {
      if (!n.children) return n;
      var children = trimEmphasis(n.children);
      if (isEmphasis(n) && children.length) {
        children = children.slice();
        var first = children[0], last = children[children.length - 1];
        if (first.t === 'text') children[0] = { t: 'text', value: first.value.replace(/^\s+/, '') };
        last = children[children.length - 1];
        if (last.t === 'text') children[children.length - 1] = { t: 'text', value: last.value.replace(/\s+$/, '') };
      }
      return withChildren(n, children);
    });
  }
  function spaceBefore(prev) {
    if (!prev || prev.t !== 'text') return false;
    var v = prev.value, c = v.charAt(v.length - 1), c2 = v.charAt(v.length - 2);
    if (!c || /\s/.test(c)) return false;
    if (/["\u201c\u00ab\u2018]/.test(c) || (c === "'" && (!c2 || /[\s([]/.test(c2)))) return false;
    if (GLUED_PUNCT.test(c)) return true;
    if (!/\w/.test(c)) return false;
    return v.length < 2 || c2 !== "'";
  }
  function spaceAfter(next) {
    if (!next || next.t !== 'text') return false;
    var c = next.value.charAt(0);
    if (!c || /\s/.test(c) || !/\w/.test(c)) return false;
    return next.value.length < 2 || next.value[1] !== "'";
  }
  function italicCleanup(doc) {
    return mapBlocks(doc, function (b) {
      if (!b.inline) return b;
      var trimmed = trimEmphasis(b.inline), out = [];
      trimmed.forEach(function (n, i) {
        var spaced = isEmphasis(n) && inlineText(n.children);
        if (spaced && spaceBefore(out[out.length - 1])) out.push({ t: 'text', value: ' ' });
        out.push(n);
        if (spaced && spaceAfter(trimmed[i + 1])) out.push({ t: 'text', value: ' ' });
      });
      return { t: b.t, level: b.level, inline: out };
    });
  }

  // A paragraph that ends without closing punctuation and is followed by
  // one starting lowercase was most likely a single printed line.
  var PARA_END = /[.!?:)\]"'\u00bb\u2026\u201d\u2019]$/;
  function wraps(a, b) {
    return a && b && a.t === 'para' && b.t === 'para' &&
      !PARA_END.test(inlineText(a.inline)) && /^[a-z]/.test(inlineText(b.inline));
  }
  // Hard-wrapped means one <p> per printed line: at least 10% of the
  // paragraph boundaries look like line wraps. Well-formed books stay far
  // below that, and joining their paragraphs would merge things that
  // belong apart.
  function looksHardWrapped(doc) {
    var paras = 0, wrapped = 0;
    function count(blocks) {
      blocks.forEach(function (b, i) {
        if (b.t === 'quote') count(b.children);
        else if (b.t === 'list') b.items.forEach(function (it) { count(it.children); });
        if (b.t !== 'para') return;
        paras++;
        if (wraps(b, blocks[i + 1])) wrapped++;
      });
    }
    doc.forEach(count);
    return wrapped > 0 && wrapped >= paras * 0.1;
  }

  function appendInline(left, right) {
    var out = left.slice();
    right.forEach(function (n) {
      var prev = out[out.length - 1];
      if (prev && prev.t === 'text' && n.t === 'text') out[out.length - 1] = { t: 'text', value: prev.value + n.value };
      else out.push(n);
    });
    return out;
  }
  function dropTrailing(inline, ch) {
    for (var i = inline.length - 1; i >= 0; i--) {
      var n = inline[i], next = inline.slice();
      if (n.t === 'break') return null;
      if (n.t === 'text' || n.t === 'code') {
        if (n.value.slice(-ch.length) !== ch) return null;
        var value = n.value.slice(0, -ch.length);
        if (value) next[i] = { t: n.t, value: value };
        else next.splice(i, 1);
        return next;
      }
      if (n.children) {
        var children = dropTrailing(n.children, ch);
        if (!children) return null;
        next[i] = withChildren(n, children);
        return next;
      }
    }
    return null;
  }

  function joinPairs(blocks, join) {
    var out = [];
    for (var i = 0; i < blocks.length; i++) {
      var merged = join(blocks[i], blocks[i + 1]);
      if (merged) { out.push(merged); i++; } else out.push(blocks[i]);
    }
    return out;
  }
  function dehyphenate(doc) {
    return eachChapter(doc, function (blocks) {
      return joinPairs(blocks, function (a, b) {
        if (!a || a.t !== 'para' || !b || b.t !== 'para' || !/^(.*\S)-$/.test(inlineText(a.inline))) return null;
        if (!/^[a-z]/.test(inlineText(b.inline))) return null;
        var head = dropTrailing(a.inline, '-');
        return head && { t: 'para', inline: appendInline(head, b.inline) };
      });
    });
  }
  function unwrap(doc) {
    return eachChapter(doc, function (blocks) {
      return joinPairs(blocks, function (a, b) {
        return wraps(a, b) ? { t: 'para', inline: appendInline(appendInline(a.inline, [{ t: 'text', value: ' ' }]), b.inline) } : null;
      });
    });
  }

  function clean(doc) {
    var hardWrapped = looksHardWrapped(doc);
    doc = standardizeSceneBreaks(stripInvisible(mapDocText(doc, unsmarten)));
    doc = italicCleanup(doc);
    return hardWrapped ? unwrap(dehyphenate(doc)) : doc;
  }

  // ---- Serializers -----------------------------------------------------------
  function escapeText(s) { return s.replace(/([\\`*[])/g, '\\$1'); }
  // Leserei escapes `#`, `+`, `-`, `>` and `1. ` at a line start. The device
  // also reads `>` without a space as a quote and `1)` as a list label.
  function escapeLineStart(line) {
    return line.replace(/^>|^([#+-])(?=\s|$)/, '\\$&').replace(/^(\d+)([.)]) /, '$1\\$2 ');
  }
  function ornament(inline) {
    var text = inlineText(inline).trim().replace(/\\\*/g, '*');
    return isAsteriskDivider(text) || text === '*' ? text : null;
  }

  function markdownInline(inline) {
    var text = '', pending = false;
    inline.forEach(function (n) {
      if (pending) {
        pending = false;
        if (!(n.t === 'break' || (n.t === 'text' && /^\s/.test(n.value))) && text && !/\s$/.test(text)) text += ' ';
      }
      if (n.t === 'text') text += escapeText(n.value);
      else if (isEmphasis(n)) {
        // Markers hug the text; edge whitespace moves outside, and empty
        // emphasis vanishes instead of leaving a stray `**`.
        var raw = markdownInline(n.children), inner = raw.trim();
        if (inner) {
          if (/^\s/.test(raw) && text && !/\s$/.test(text)) text += ' ';
          var mark = n.t === 'emph' ? '*' : '**';
          text += mark + inner + mark;
        }
        pending = inner ? /\s$/.test(raw) : raw !== '';
      } else if (n.t === 'code') text += '`' + n.value.replace(/`/g, '\\`').replace(/\s+/g, ' ') + '`';
      else if (n.t === 'link') {
        var label = markdownInline(n.children).trim();
        text += n.href.indexOf('://') >= 0
          ? '[' + label + '](' + n.href + (n.title ? ' "' + n.title.replace(/\s+/g, ' ') + '"' : '') + ')'
          : label;
      } else if (n.t === 'break') text += '  \n';
    });
    return pending ? text + ' ' : text;
  }

  function plainInline(inline) {
    var text = '';
    inline.forEach(function (n) {
      if (n.t === 'text') text += n.value;
      else if (n.children) text += plainInline(n.children);
      else if (n.t === 'code') text += n.value.replace(/\s+/g, ' ');
      else if (n.t === 'break') text += '\n';
    });
    return text.trim();
  }

  function listLines(block, render) {
    var lines = [];
    block.items.forEach(function (item, index) {
      var prefix = block.ordered ? index + 1 + '. ' : '+ ';
      render(item.children).forEach(function (r, bi) {
        r.lines.forEach(function (line, li) { lines.push(bi === 0 && li === 0 ? prefix + line : '  ' + line); });
      });
    });
    return lines;
  }

  function renderMarkdown(blocks) {
    return blocks.map(function (b) {
      var lines;
      if (b.t === 'heading' || b.t === 'para') {
        var orn = ornament(b.inline), text = orn || markdownInline(b.inline).trim();
        lines = !text ? [] : orn ? [orn]
          : b.t === 'heading' ? [new Array(Math.min(Math.max(b.level, 1), 6) + 1).join('#') + ' ' + text]
          : [escapeLineStart(text)];
      } else if (b.t === 'sceneBreak') lines = [SCENE_BREAK];
      else if (b.t === 'codeBlock') lines = b.value.split('\n').map(function (l) { return '    ' + l; });
      else if (b.t === 'quote') {
        lines = [];
        renderMarkdown(b.children).forEach(function (r, i) {
          if (i) lines.push('');
          r.lines.forEach(function (l) { lines.push.apply(lines, l.split('\n')); });
        });
        lines = lines.map(function (l) { return l ? '> ' + l : '>'; });
      } else lines = listLines(b, renderMarkdown);
      return { kind: b.t, lines: lines };
    }).filter(function (r) { return r.lines.length; });
  }

  function renderPlain(blocks) {
    return blocks.map(function (b) {
      var lines;
      if (b.t === 'heading' || b.t === 'para') { var text = plainInline(b.inline); lines = text ? [text] : []; }
      else if (b.t === 'sceneBreak') lines = [SCENE_BREAK];
      else if (b.t === 'codeBlock') lines = b.value.split('\n');
      else if (b.t === 'quote') {
        lines = [];
        renderPlain(b.children).forEach(function (r) { lines.push.apply(lines, r.lines); });
        lines = lines.map(function (l) { return '> ' + l; });
      } else lines = listLines(b, renderPlain);
      return { kind: b.t, lines: lines };
    }).filter(function (r) { return r.lines.length; });
  }

  // Blocks are separated by a blank line, except consecutive lists, and
  // (when `soft`) paragraphs that read as one wrapped sentence.
  function join(rendered, soft, end) {
    var text = '', prev = null;
    rendered.forEach(function (r) {
      if (prev) {
        var blank = !(prev.kind === 'list' && r.kind === 'list');
        if (blank && soft && prev.kind === 'para' && r.kind === 'para') {
          blank = end.test(prev.lines[prev.lines.length - 1]) || /^[A-Z]/.test(r.lines[0]);
        }
        text += blank ? '\n\n' : '\n';
      }
      text += r.lines.join('\n');
      prev = r;
    });
    return text;
  }

  function serialize(doc, format) {
    var text;
    if (format === 'txt') {
      text = doc.map(function (blocks) { return join(renderPlain(blocks), true, PARA_END); })
        .filter(Boolean).join('\n\n\n* * *\n\n\n');
    } else {
      var soft = looksHardWrapped(doc), end = /[.!?:)\]"'\u00bb\u2026\u201d\u2019]\*?\*?$/;
      text = doc.map(function (blocks) { return join(renderMarkdown(blocks), soft, end); })
        .filter(Boolean).join('\n\n\n');
    }
    return text.replace(/\n{5,}/g, '\n\n\n\n');
  }

  // ---- DRM -------------------------------------------------------------------
  var FONT_OBFUSCATION = { 'http://www.idpf.org/2008/embedding': 1, 'http://ns.adobe.com/pdf/enc#RC': 1 };

  function checkDrm(zip, parse) {
    var names = zip.entries;
    if (names['META-INF/rights.xml']) return Promise.reject(EpubError('drm', 'rights.xml'));
    if (names['META-INF/license.lcpl'] || names['META-INF/license.lcpl.sha256']) return Promise.reject(EpubError('drm', 'lcp'));
    for (var name in names) if (names[name].flags & 1) return Promise.reject(EpubError('drm', name));
    if (!names['META-INF/encryption.xml']) return Promise.resolve();
    return zip.text('META-INF/encryption.xml').then(function (xml) {
      find(parse(xml, 'application/xml'), 'encrypteddata', true).forEach(function (item) {
        var method = attr(find(item, 'encryptionmethod'), 'Algorithm');
        var uri = attr(find(item, 'cipherreference'), 'URI');
        if (!method && !uri) return;
        // Obfuscated fonts are not DRM; anything that hides text is.
        if (FONT_OBFUSCATION[method] && (/\.(otf|ttf|woff2?|eot)$/i.test(uri) || !/\.(xhtml?|html?|css|svg|xml|ncx|opf)$/i.test(uri))) return;
        throw EpubError('drm', uri || method);
      });
    });
  }

  function looksEncrypted(text) {
    var sample = text.slice(0, 512), odd = 0;
    if (!sample.trim() || sample.trimStart().charAt(0) === '<') return false;
    for (var i = 0; i < sample.length; i++) {
      var c = sample.charCodeAt(i);
      if (c < 9 || (c > 13 && c < 32) || c === 0xfffd) odd++;
    }
    return odd > sample.length * 0.08;
  }

  // ---- EPUB ------------------------------------------------------------------
  // options: {format:'md'|'txt', frontMatter:true keeps cover, contents
  // and copyright pages, parse: DOMParser stand-in for tests}
  function parse(bytes, options) {
    options = options || {};
    var format = options.format === 'txt' ? 'txt' : 'md', zip;
    var parseXml = options.parse || function (text, type) { return new DOMParser().parseFromString(text, type); };
    return Promise.resolve().then(function () {
      zip = unzip(bytes);
      if (!zip.entries['META-INF/container.xml']) throw EpubError('not_epub');
      return checkDrm(zip, parseXml);
    }).then(function () {
      return zip.text('META-INF/container.xml');
    }).then(function (xml) {
      var root = attr(find(parseXml(xml, 'application/xml'), 'rootfile'), 'full-path');
      if (!root || !zip.entries[root]) throw EpubError('not_epub');
      return zip.text(root).then(function (opf) { return { path: root, doc: parseXml(opf, 'application/xml') }; });
    }).then(function (opf) {
      var base = opf.path.indexOf('/') >= 0 ? opf.path.replace(/[^/]*$/, '') : '';
      var metadata = find(opf.doc, 'metadata') || opf.doc;
      var meta = {
        title: squash(textOf(find(metadata, 'title')).replace(INVISIBLE, '')),
        author: find(metadata, 'creator', true).map(function (n) { return squash(textOf(n).replace(INVISIBLE, '')); })
          .filter(Boolean).join(', '),
        language: textOf(find(metadata, 'language')).trim()
      };
      var manifest = {};
      find(opf.doc, 'item', true).forEach(function (item) {
        var href = attr(item, 'href');
        if (href && (/html/.test(attr(item, 'media-type')) || /\.x?html?$/i.test(href))) {
          manifest[attr(item, 'id')] = { href: resolve(base, href), properties: attr(item, 'properties').split(/\s+/).filter(Boolean) };
        }
      });
      var spine = find(opf.doc, 'itemref', true).map(function (ref) {
        var item = manifest[attr(ref, 'idref')];
        return item && zip.entries[item.href] && { href: item.href, properties: item.properties, linear: attr(ref, 'linear') !== 'no' };
      }).filter(Boolean);
      var job = Promise.resolve();
      spine.forEach(function (item) {
        job = job.then(function () { return zip.text(item.href); }).then(function (html) {
          item.source = html;
          item.body = bodyOf(parseHtml(parseXml, html));
        });
      });
      return job.then(function () {
        var linear = spine.filter(function (item) { return item.linear; });
        var hidden = linear.filter(function (item) { return looksEncrypted(item.source); }).length;
        if (hidden && hidden >= Math.max(1, Math.ceil(linear.length * 0.5))) throw EpubError('drm');
        var kept = options.frontMatter ? spine : spine.filter(function (item) { return !isFrontMatter(item); });
        var doc = extract(kept.map(function (item) { return item.body; }));
        var text = doc.length ? serialize(clean(doc), format) : '';
        if (!text.trim()) throw EpubError('empty');
        return { title: meta.title, author: meta.author, language: meta.language, chapters: doc.length, text: text };
      });
    });
  }

  P.epub = {
    unzip: unzip, parse: parse, extract: extract, clean: clean, serialize: serialize,
    looksHardWrapped: looksHardWrapped, isSceneBreakLine: isSceneBreakLine, unsmarten: unsmarten
  };
})(typeof globalThis !== 'undefined' ? globalThis : this);
