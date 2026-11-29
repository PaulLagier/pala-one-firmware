// Shared helpers for the single-page-app tests: load the shipped scripts,
// a small DOM good enough for DOMParser-shaped input, and a ZIP writer.
import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';
import zlib from 'node:zlib';
import {fileURLToPath} from 'node:url';

export const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
export const assets = path.join(root, 'Pala_One_2_1/src/web/assets');

export function loadSpa(...names) {
  for (const name of names) vm.runInThisContext(fs.readFileSync(path.join(assets, name), 'utf8'), {filename: name});
  return globalThis.Pala;
}

// ---- DOM ------------------------------------------------------------------
const XML_ENTITIES = {amp: '&', lt: '<', gt: '>', quot: '"', apos: "'"};
const HTML_ENTITIES = {...XML_ENTITIES, nbsp: ' ', shy: '­', mdash: '—', ndash: '–', hellip: '…',
  lsquo: '‘', rsquo: '’', ldquo: '“', rdquo: '”', eacute: 'é', uuml: 'ü', szlig: 'ß'};
const VOID = new Set(['br', 'hr', 'img', 'meta', 'link', 'input', 'col', 'area', 'base', 'wbr', 'source']);

class Node {
  constructor(type, name, attrs) {
    this.nodeType = type; this.childNodes = [];
    if (type === 1) { this.nodeName = name; this.localName = name.replace(/^.*:/, ''); this.attrs = attrs; }
  }
  getAttribute(name) { return Object.hasOwn(this.attrs, name) ? this.attrs[name] : null; }
  hasAttribute(name) { return Object.hasOwn(this.attrs, name); }
  get textContent() { return this.nodeType === 3 ? this.nodeValue : this.childNodes.map(c => c.textContent).join(''); }
}

function decode(text, html) {
  return text.replace(/&(#x[0-9a-f]+|#\d+|\w+);/gi, (m, e) => {
    if (e[0] === '#') return String.fromCodePoint(e[1] === 'x' || e[1] === 'X' ? parseInt(e.slice(2), 16) : +e.slice(1));
    const table = html ? HTML_ENTITIES : XML_ENTITIES;
    if (e in table) return table[e];
    if (html) return m;
    throw new Error('undefined entity ' + e);
  });
}

// XML modes fail like a browser: the result holds a <parsererror>.
export function parseMarkup(text, type) {
  const html = type === 'text/html', doc = new Node(9);
  const stack = [doc];
  const top = () => stack[stack.length - 1];
  const re = /<!--[\s\S]*?-->|<!\[CDATA\[([\s\S]*?)\]\]>|<\?[\s\S]*?\?>|<!DOCTYPE[^>]*>|<\/\s*([^\s>]+)\s*>|<([^\s/>]+)((?:\s+[^\s=/>]+(?:\s*=\s*(?:"[^"]*"|'[^']*'|[^\s>]+))?)*)\s*(\/?)>|([^<]+)/gi;
  try {
    let m;
    while ((m = re.exec(text))) {
      if (m[1] !== undefined) { const t = new Node(4); t.nodeValue = m[1]; top().childNodes.push(t); }
      else if (m[2]) {
        const name = html ? m[2].toLowerCase() : m[2];
        let i = stack.length - 1;
        while (i > 0 && stack[i].nodeName !== name) i--;
        if (i === 0) { if (html) continue; throw new Error('unmatched </' + name + '>'); }
        if (!html && i !== stack.length - 1) throw new Error('mismatched </' + name + '>');
        stack.length = i;
      } else if (m[3]) {
        const name = html ? m[3].toLowerCase() : m[3], attrs = {};
        for (const a of m[4].matchAll(/([^\s=/>]+)(?:\s*=\s*(?:"([^"]*)"|'([^']*)'|([^\s>]+)))?/g))
          attrs[a[1]] = decode(a[2] ?? a[3] ?? a[4] ?? '', html);
        const el = new Node(1, name, attrs);
        top().childNodes.push(el);
        if (!m[5] && !(html && VOID.has(name))) stack.push(el);
      } else if (m[6] !== undefined) {
        const t = new Node(3); t.nodeValue = decode(m[6], html); top().childNodes.push(t);
      }
    }
    if (!html && stack.length !== 1) throw new Error('unclosed <' + top().nodeName + '>');
  } catch (e) {
    const error = new Node(9), el = new Node(1, 'parsererror', {});
    const t = new Node(3); t.nodeValue = e.message; el.childNodes.push(t); error.childNodes.push(el);
    return error;
  }
  return doc;
}

// ---- ZIP ------------------------------------------------------------------
// entries: [{name, data: string|Uint8Array, method: 0|8, flags}]
export function zip(entries) {
  const {crc32} = globalThis.Pala.pbt, enc = new TextEncoder(), parts = [], central = [];
  let offset = 0;
  for (const e of entries) {
    const data = typeof e.data === 'string' ? enc.encode(e.data) : e.data;
    const method = e.method ?? 8, body = method === 8 ? zlib.deflateRawSync(data) : data, name = enc.encode(e.name);
    const local = Buffer.alloc(30); local.writeUInt32LE(0x04034b50, 0); local.writeUInt16LE(20, 4);
    local.writeUInt16LE((e.flags ?? 0) | 0x800, 6); local.writeUInt16LE(method, 8); local.writeUInt32LE(crc32(data), 14);
    local.writeUInt32LE(body.length, 18); local.writeUInt32LE(data.length, 22); local.writeUInt16LE(name.length, 26);
    const dir = Buffer.alloc(46); dir.writeUInt32LE(0x02014b50, 0); dir.writeUInt16LE(20, 4); dir.writeUInt16LE(20, 6);
    dir.writeUInt16LE((e.flags ?? 0) | 0x800, 8); dir.writeUInt16LE(method, 10); dir.writeUInt32LE(crc32(data), 16);
    dir.writeUInt32LE(body.length, 20); dir.writeUInt32LE(data.length, 24); dir.writeUInt16LE(name.length, 28); dir.writeUInt32LE(offset, 42);
    parts.push(local, name, body); central.push(dir, name);
    offset += 30 + name.length + body.length;
  }
  const size = central.reduce((n, b) => n + b.length, 0), end = Buffer.alloc(22);
  end.writeUInt32LE(0x06054b50, 0); end.writeUInt16LE(entries.length, 8); end.writeUInt16LE(entries.length, 10);
  end.writeUInt32LE(size, 12); end.writeUInt32LE(offset, 16);
  return new Uint8Array(Buffer.concat([...parts, ...central, end]));
}

const CONTAINER = `<?xml version="1.0"?><container version="1.0" xmlns="urn:oasis:names:tc:opendocument:xmlns:container"><rootfiles><rootfile full-path="OEBPS/content.opf" media-type="application/oebps-package+xml"/></rootfiles></container>`;

export function xhtml(body, title = 'x') {
  return `<?xml version="1.0" encoding="utf-8"?><!DOCTYPE html><html xmlns="http://www.w3.org/1999/xhtml" xmlns:epub="http://www.idpf.org/2007/ops"><head><title>${title}</title><style>p{margin:0}</style></head><body>${body}</body></html>`;
}

// A minimal EPUB 3: chapters [{id, href, html, linear}] plus extra entries.
export function epub({title = 'Test Book', author = 'A. Writer', chapters, extra = []}) {
  const items = chapters.map(c => `<item id="${c.id}" href="${c.href}" media-type="application/xhtml+xml"/>`).join('');
  const spine = chapters.map(c => `<itemref idref="${c.id}"${c.linear === false ? ' linear="no"' : ''}/>`).join('');
  const opf = `<?xml version="1.0" encoding="utf-8"?><package xmlns="http://www.idpf.org/2007/opf" version="3.0" unique-identifier="id"><metadata xmlns:dc="http://purl.org/dc/elements/1.1/"><dc:identifier id="id">urn:x</dc:identifier><dc:title>${title}</dc:title><dc:creator>${author}</dc:creator><dc:language>en</dc:language></metadata><manifest><item id="css" href="style.css" media-type="text/css"/>${items}</manifest><spine>${spine}</spine></package>`;
  return zip([
    {name: 'mimetype', data: 'application/epub+zip', method: 0},
    {name: 'META-INF/container.xml', data: CONTAINER},
    {name: 'OEBPS/content.opf', data: opf},
    {name: 'OEBPS/style.css', data: 'p{text-indent:1em}'},
    ...chapters.map(c => ({name: 'OEBPS/' + decodeURIComponent(c.href), data: c.html, method: c.method})),
    ...extra,
  ]);
}

// A chapter that exercises every conversion rule.
export const SAMPLE_CHAPTERS = [
  {id: 'nav', href: 'nav.xhtml', linear: false, html: xhtml('<nav epub:type="toc"><ol><li>Contents</li></ol></nav>')},
  {id: 'c1', href: 'Text/ch1.xhtml', html: xhtml(
    '<h1>Chapter <em>One</em></h1>' +
    '<p>It was a <i>dark </i><i>and</i> stormy night​; the rain fell in tor-\n   rents­&#8212;except at <em>occasional </em>intervals.</p>' +
    '<p><i>&#8220;Hello,&#8221;</i>she said. Price: 2 * 3 = 6 and a [link].<a epub:type="noteref" href="#n1">1</a></p>' +
    '<p>  # not a heading</p>' +
    '<blockquote><p>Quoted <b>bold</b> words.</p></blockquote>' +
    '<hr/>' +
    '<ul><li>First item</li><li>Second <strong>item</strong></li></ul>' +
    '<ol start="3"><li>Third</li><li>Fourth</li></ol>' +
    '<p class="poem">Roses are red,<br/>violets are blue.</p>' +
    '<script>alert(1)</script><aside epub:type="footnote" id="n1"><p>A footnote.</p></aside>' +
    '<p style="display:none">Hidden</p><div><span style="font-style:italic">Styled</span> span.</div>')},
  {id: 'c2', href: 'Text/ch%202.xhtml', html: xhtml('<hr/><h2>Two</h2><p>Second chapter&nbsp;with an HTML entity.</p><hr/><hr/><p>After the break.</p><hr/>')},
];
