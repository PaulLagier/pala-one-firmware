import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';
import {assets} from './spa_support.mjs';

const flush = () => new Promise(r => setTimeout(r, 0));
async function settle(rounds = 8) {
  for (let i = 0; i < rounds; i++) await flush();
}

// ---- Minimal DOM + Canvas + Window mock for spa.js ------------------------
class MockClassList {
  constructor(el) { this.el = el; this.set = new Set(); }
  _sync(str) { this.set = new Set(String(str || '').split(/\s+/).filter(Boolean)); }
  add(c) { this.set.add(c); this.el._className = [...this.set].join(' '); }
  remove(c) { this.set.delete(c); this.el._className = [...this.set].join(' '); }
  contains(c) { return this.set.has(c); }
}

class MockStyle {
  constructor() { this.width = ''; }
}

class MockElement {
  constructor(tag, doc) {
    this.tagName = tag.toUpperCase();
    this.nodeType = 1;
    this.ownerDocument = doc;
    this.childNodes = [];
    this.parentNode = null;
    this.attrs = {};
    this.listeners = {};
    this.hidden = false;
    this.disabled = false;
    this.checked = false;
    this.value = '';
    this.type = '';
    this.min = 0;
    this.max = 0;
    this.maxLength = 0;
    this.multiple = false;
    this.accept = '';
    this.placeholder = '';
    this.title = '';
    this.alt = '';
    this.href = '';
    this.download = '';
    this.loading = '';
    this.width = 0;
    this.height = 0;
    this.clientWidth = 250;
    this.style = new MockStyle();
    this.classList = new MockClassList(this);
    this._className = '';
    this._text = '';
    this._id = '';
    this._src = '';
    this.complete = false;
    this.files = [];
  }
  get id() { return this._id; }
  set id(v) { this._id = String(v); this.ownerDocument._ids.set(this._id, this); }
  get className() { return this._className; }
  set className(v) { this._className = String(v || ''); this.classList._sync(this._className); }
  get children() { return this.childNodes.filter(c => c.nodeType === 1); }
  get textContent() {
    if (!this.childNodes.length) return this._text;
    return this.childNodes.map(c => c.textContent).join('');
  }
  set textContent(v) {
    this.childNodes.forEach(c => { c.parentNode = null; });
    this.childNodes = [];
    this._text = v == null ? '' : String(v);
  }
  get src() { return this._src; }
  set src(v) {
    this._src = String(v);
    if (this.tagName === 'IMG' && this.ownerDocument.onImgSrc) {
      this.complete = false;
      this.ownerDocument.onImgSrc(this, this._src);
    }
  }
  appendChild(c) {
    c.parentNode = this;
    this.childNodes.push(c);
    if (this.tagName === 'SELECT' && c.tagName === 'OPTION') {
      if (c.selected || this.value === '') this.value = c.value;
    }
    return c;
  }
  setAttribute(k, v) {
    const val = String(v);
    this.attrs[k] = val;
    if (k === 'id') this.id = val;
    else if (k === 'class') this.className = val;
  }
  getAttribute(k) { return Object.hasOwn(this.attrs, k) ? this.attrs[k] : null; }
  removeAttribute(k) { delete this.attrs[k]; }
  addEventListener(ev, fn) { (this.listeners[ev] ||= []).push(fn); }
  contains(node) {
    let cur = node;
    while (cur) {
      if (cur === this) return true;
      cur = cur.parentNode || null;
    }
    return false;
  }
  dispatchEvent(ev) {
    const evt = typeof ev === 'string' ? {type: ev, target: this, currentTarget: this, preventDefault() {}} : ev;
    if (!evt.currentTarget) evt.currentTarget = this;
    (this.listeners[evt.type] || []).slice().forEach(fn => fn(evt));
  }
  click() { this.dispatchEvent({type: 'click', target: this, currentTarget: this, preventDefault() {}}); }
  setPointerCapture() {}
  getContext() {
    return {
      fillStyle: '#fff',
      fillRect() {},
      save() {},
      translate() {},
      rotate() {},
      drawImage() {},
      restore() {},
      getImageData: (_x, _y, w, h) => ({data: new Uint8ClampedArray(w * h * 4)}),
      createImageData: (w, h) => ({data: new Uint8ClampedArray(w * h * 4)}),
      putImageData() {},
    };
  }
}

function collectBy(node, pred, out = []) {
  if (!node || !node.childNodes) return out;
  for (const c of node.childNodes) {
    if (c.nodeType === 1) {
      if (pred(c)) out.push(c);
      collectBy(c, pred, out);
    }
  }
  return out;
}

function createHarness() {
  const doc = {
    _ids: new Map(),
    lang: 'en',
    documentElement: null,
    onImgSrc: null,
    createElement(tag) { return new MockElement(tag, doc); },
    createTextNode(text) { return {nodeType: 3, nodeValue: String(text), textContent: String(text), parentNode: null}; },
    getElementById(id) { return doc._ids.get(id) || null; },
    querySelectorAll(sel) {
      if (sel === '#nav a') return collectBy(navEl, el => el.tagName === 'A');
      if (sel === '[data-t]') return collectBy(rootEl, el => el.getAttribute('data-t') !== null);
      if (sel === '[data-lang]') return collectBy(rootEl, el => el.getAttribute('data-lang') !== null);
      return [];
    },
  };
  doc.documentElement = doc.createElement('html');
  const rootEl = doc.createElement('div');
  const subEl = doc.createElement('p'); subEl.id = 'sub';
  const navEl = doc.createElement('nav'); navEl.id = 'nav';
  for (const v of ['library', 'reader', 'bookmarks', 'screensavers', 'settings']) {
    const a = doc.createElement('a');
    a.setAttribute('href', '#' + v);
    a.setAttribute('data-view', v);
    a.setAttribute('data-t', 'nav.' + v);
    navEl.appendChild(a);
  }
  const enBtn = doc.createElement('button'); enBtn.setAttribute('data-lang', 'en'); enBtn.textContent = 'EN';
  const deBtn = doc.createElement('button'); deBtn.setAttribute('data-lang', 'de'); deBtn.textContent = 'DE';
  const themeBtn = doc.createElement('button'); themeBtn.id = 'themeBtn'; themeBtn.setAttribute('data-t', 'theme.dark');
  const viewEl = doc.createElement('main'); viewEl.id = 'view';
  const toastEl = doc.createElement('div'); toastEl.id = 'toast';
  const footEl = doc.createElement('span'); footEl.id = 'foot';
  rootEl.appendChild(subEl); rootEl.appendChild(navEl); rootEl.appendChild(enBtn); rootEl.appendChild(deBtn); rootEl.appendChild(themeBtn);
  rootEl.appendChild(viewEl); rootEl.appendChild(toastEl); rootEl.appendChild(footEl);

  const storageMap = new Map();
  const calls = [];
  const locationObj = {hash: ''};
  const winListeners = {};
  const g = {
    document: doc,
    location: locationObj,
    localStorage: {
      getItem: k => storageMap.has(k) ? storageMap.get(k) : null,
      setItem: (k, v) => { storageMap.set(k, String(v)); },
    },
    confirm: () => true,
    CompressionStream,
    DecompressionStream,
    TextEncoder,
    TextDecoder,
    Blob,
    Promise,
    Uint8Array,
    Uint32Array,
    Uint8ClampedArray,
    Float32Array,
    DataView,
    addEventListener: (ev, fn) => { (winListeners[ev] ||= []).push(fn); },
    setTimeout,
    clearTimeout,
    fetch: null,
  };
  g.globalThis = g;

  function navigate(hash) {
    locationObj.hash = hash.startsWith('#') ? hash : '#' + hash;
    (winListeners.hashchange || []).forEach(fn => fn());
  }

  return {doc, g, calls, viewEl, subEl, enBtn, deBtn, themeBtn, storageMap, navigate};
}

// ---- Fixture server & packed book ----------------------------------------
const pbtSandbox = {globalThis: null, TextEncoder, TextDecoder, Blob, Response, CompressionStream, DecompressionStream, Uint8Array, Uint32Array, DataView};
pbtSandbox.globalThis = pbtSandbox;
vm.runInNewContext(fs.readFileSync(path.join(assets, 'spa-pbt.js'), 'utf8'), pbtSandbox);
const pbtBookText = 'Alpha beta gamma.\nSecond line with marker.';
const pbtBookBytes = await pbtSandbox.Pala.pbt.pack(new TextEncoder().encode(pbtBookText));

const H = createHarness();
let maxConcurrentImgs = 0, activeImgs = 0;
H.doc.onImgSrc = (img) => {
  activeImgs++;
  maxConcurrentImgs = Math.max(maxConcurrentImgs, activeImgs);
  setTimeout(() => {
    activeImgs--;
    img.complete = true;
    img.dispatchEvent('load');
  }, 5);
};

let ssState = {
  ok: true, mode: 'single', width: 250, height: 122, bytes: 3904, maxSlots: 4, nextFree: 2, single: true,
  slots: [
    {slot: 0, populated: true},
    {slot: 1, populated: true},
    {slot: 2, populated: false},
    {slot: 3, populated: true},
  ],
};

let bmDeletes = [];
const longPlainPath = '/books/' + 'a'.repeat(85) + '.txt'; // 96 bytes -> .md would exceed limit 90

const BOOTSTRAP = {
  ok: true,
  status: {
    ok: true,
    firmware: '1.2.3-test',
    build: 'abc1234',
    language: 'en',
    languages: [{code: 'en', name: 'English'}, {code: 'de', name: 'Deutsch'}],
    storage: {total: 1000000, used: 200000, free: 800000},
    library: {books: 3, folders: 1},
    limits: {books: 128, folders: 32, folderPath: 64, fileName: 90, uploadName: 89, packedText: 2097152, bookmarks: 10},
    network: {mode: 'sta', ssid: 'HomeWiFi', ip: '192.168.1.50'},
    uptimeMs: 60000,
    freeHeap: 180000,
  },
  library: {
    ok: true,
    folders: [{path: 'Fiction', name: 'Fiction'}],
    books: [
      {id: 0, path: '/books/Sample.md.pbt', name: 'Sample', folder: '', format: 'md.pbt', size: pbtBookBytes.length, page: 3, offset: 0},
      {id: 1, path: longPlainPath, name: 'LongNameBook', folder: '', format: 'txt', size: 120, page: 1, offset: 0},
      {id: 2, path: '/books/Fiction/Novel.md.pbt', name: 'Novel', folder: 'Fiction', format: 'md.pbt', size: pbtBookBytes.length, page: 1, offset: 0},
    ],
  },
};

const SETTINGS = {
  ok: true,
  language: 'en',
  headerTitle: '',
  headerTitleDefault: 'Pala One',
  flipScreen: false,
  darkMode: false,
  sleepIcon: true,
  batteryIndicators: true,
  libraryMenu: [2, 5, 6, 8, 7, 9],
  fontSize: 10,
  lineGap: 1,
  bionic: false,
  halfParagraphGaps: false,
  sleepTimeout: 120,
  noScreensaver: false,
  lockOnSleep: false,
  buttons: {short: 1, double: 2, triple: 3, quad: 8, long: 5, extraLong: 4, clickHold: 6},
  timings: {
    gap: {value: 200, default: 200, min: 50, max: 600},
    sequence: {value: 400, default: 400, min: 150, max: 1000},
    long: {value: 600, default: 600, min: 250, max: 2000},
    veryLong: {value: 1500, default: 1500, min: 600, max: 5000},
    debounce: {value: 25, default: 25, min: 5, max: 100},
  },
  wifi: {ssid: 'HomeWiFi', hasPassword: true},
  wifiMaxNetworks: 4,
  wifiNetworks: [{ssid: 'HomeWiFi', hasPassword: true}],
  statusbar: 0,
  lockIcon: true,
  bookmarkToggle: true,
};

const BOOKMARKS = {
  ok: true,
  books: [{
    id: 0, path: '/books/Sample.md.pbt', name: 'Sample',
    bookmarks: [
      {index: 0, page: 2, offset: 6, ref: '0.k1.1.6', label: 'p2'},
      {index: 1, page: 5, offset: 18, ref: '1.k1.4.18', label: 'p5'},
    ],
  }],
};

function jsonResp(obj) {
  const txt = JSON.stringify(obj);
  return Promise.resolve({ok: true, status: 200, text: () => Promise.resolve(txt)});
}

H.g.fetch = async (url, init = {}) => {
  const method = init.method || 'GET';
  H.calls.push({method, url});
  if (url === '/api/bootstrap') return jsonResp(BOOTSTRAP);
  if (url === '/api/settings' && method === 'GET') return jsonResp(SETTINGS);
  if (url === '/api/settings' && method === 'POST') {
    const body = JSON.parse(init.body);
    let wifiNetworks = SETTINGS.wifiNetworks.slice();
    if (body.wifi && body.wifi.add && body.wifi.add.ssid) {
      wifiNetworks = [{ssid: body.wifi.add.ssid, hasPassword: !!body.wifi.add.password},
        ...wifiNetworks.filter(n => n.ssid !== body.wifi.add.ssid)].slice(0, 4);
    } else if (body.wifi && body.wifi.remove) {
      wifiNetworks = wifiNetworks.filter(n => n.ssid !== body.wifi.remove);
    }
    return jsonResp({...SETTINGS, ...body, wifiNetworks});
  }
  if (url === '/api/restore' && method === 'POST') {
    const body = JSON.parse(init.body);
    return jsonResp({
      ok: true,
      restoredSettings: !!body.settings,
      restoredBooks: Array.isArray(body.books) ? body.books.length : 0,
      matchedBooks: 1,
      restoredBookmarks: 2,
    });
  }
  if (url === '/api/bookmarks') return jsonResp(BOOKMARKS);
  if (url === '/api/bookmarks/delete' && method === 'POST') {
    bmDeletes.push(JSON.parse(init.body));
    return jsonResp({ok: true, path: '/books/Sample.md.pbt'});
  }
  if (url === '/api/screensavers') return jsonResp(ssState);
  if (url === '/api/screensavers/select' && method === 'POST') {
    const body = JSON.parse(init.body);
    if (body.slot !== undefined) ssState = {...ssState, single: true, mode: 'single'};
    return jsonResp(ssState);
  }
  if (url === '/api/screensavers/delete' && method === 'POST') {
    const body = JSON.parse(init.body);
    if (body.slot !== undefined) {
      ssState = {...ssState, slots: ssState.slots.map(s => s.slot === body.slot ? {...s, populated: false} : s)};
    }
    return jsonResp(ssState);
  }
  if (url.startsWith('/download-book?path=')) {
    return {
      ok: true, status: 200,
      arrayBuffer: async () => pbtBookBytes.buffer.slice(pbtBookBytes.byteOffset, pbtBookBytes.byteOffset + pbtBookBytes.byteLength),
    };
  }
  throw new Error('Unexpected fetch: ' + method + ' ' + url);
};

// Load SPA scripts into harness context.
const ctx = vm.createContext(H.g);
for (const file of ['spa-pbt.js', 'spa-epub.js', 'spa-dither.js', 'spa.js']) {
  vm.runInContext(fs.readFileSync(path.join(assets, file), 'utf8'), ctx, {filename: file});
}
await settle();

// 1. Boot must issue ONLY 1 /api/bootstrap request (never separate /api/status + /api/library).
assert.deepEqual(H.calls.map(c => c.url), ['/api/bootstrap']);
const libPanel = H.viewEl.children.find(p => p.getAttribute('data-panel') === 'library');
assert.equal(libPanel.hidden, false);
const libCard0 = libPanel.children[0];

// Near-limit book hides the "Render as Markdown" button (max length guard matching server).
const asMdButtons = collectBy(libPanel, el => el.tagName === 'BUTTON' && el.textContent === 'Render as Markdown');
assert.equal(asMdButtons.length, 0);

// 2. Visit Settings, Bookmarks, Screensavers once each, then revisit all panels.
H.navigate('settings'); await settle();
const settingsPanel = H.viewEl.children.find(p => p.getAttribute('data-panel') === 'settings');
const settingsFirstChild = settingsPanel.children[0];

H.navigate('bookmarks'); await settle();
const bmPanel = H.viewEl.children.find(p => p.getAttribute('data-panel') === 'bookmarks');
const bmFirstChild = bmPanel.children[0];

H.navigate('screensavers'); await settle(20);
const ssPanel = H.viewEl.children.find(p => p.getAttribute('data-panel') === 'screensavers');
const ssEditorCard = ssPanel.children[0];
const thumbSrcsBefore = collectBy(ssPanel, el => el.tagName === 'IMG').map(img => img.src);
assert.equal(thumbSrcsBefore.length, 4);
assert(thumbSrcsBefore.every(u => u.includes('&v=1')), 'stable initial version query');
assert(maxConcurrentImgs <= 2, 'thumbnails bounded to <= 2 concurrent requests, saw ' + maxConcurrentImgs);

const countsBeforeRevisit = H.calls.length;
for (const viewName of ['library', 'settings', 'bookmarks', 'screensavers', 'library']) {
  H.navigate(viewName);
  await settle();
}
assert.equal(H.calls.length, countsBeforeRevisit, 'revisiting already-loaded panels must issue 0 HTTP calls');
assert.equal(libPanel.children[0], libCard0, 'library panel DOM preserved');
assert.equal(settingsPanel.children[0], settingsFirstChild, 'settings panel DOM preserved');
assert.equal(bmPanel.children[0], bmFirstChild, 'bookmarks panel DOM preserved');
assert.equal(ssPanel.children[0], ssEditorCard, 'screensaver editor DOM preserved');

// 3. Thumbnails only bump v= on the mutated target slot / single.
const useButtons = collectBy(ssPanel, el => el.tagName === 'BUTTON' && el.textContent === 'Use as single');
useButtons[0].click();
await settle(15);
assert.equal(ssPanel.children[0], ssEditorCard, 'Use as single preserves editor card');
const thumbSrcsAfterUse = collectBy(ssPanel, el => el.tagName === 'IMG').map(img => img.src);
assert(thumbSrcsAfterUse.includes('/screensavers/thumb?single=1&v=2'), 'single thumb version bumped to 2');
assert(thumbSrcsAfterUse.includes('/screensavers/thumb?slot=0&v=1'), 'unmutated slot thumb kept v=1');

// 4. Saving settings sends POST /api/settings with 0 follow-up GET calls.
H.navigate('settings'); await settle();
const callsPreSave = H.calls.length;
const saveButtons = collectBy(settingsPanel, el => el.tagName === 'BUTTON' && el.textContent === 'Save');
saveButtons[0].click();
await settle();
assert.deepEqual(H.calls.slice(callsPreSave), [{method: 'POST', url: '/api/settings'}]);

// 5. Language toggle triggers 0 HTTP requests and updates chrome + active panel synchronously.
const callsPreLang = H.calls.length;
H.deBtn.click();
await settle();
assert.equal(H.calls.length, callsPreLang, 'language switch makes 0 network calls');
assert.equal(collectBy(H.doc.getElementById('nav'), el => el.tagName === 'A')[0].textContent, 'Bibliothek', 'nav translated to German');
H.enBtn.click();
await settle();

// 6. Deleting consecutive bookmarks sends POSTs cleanly with 0 follow-up GET /api/bookmarks and updated refs.
H.navigate('bookmarks'); await settle();
const callsPreBmDel = H.calls.length;
const delBtns1 = collectBy(bmPanel, el => el.tagName === 'BUTTON' && el.textContent === 'Delete');
delBtns1[0].click();
await settle();
const delBtns2 = collectBy(bmPanel, el => el.tagName === 'BUTTON' && el.textContent === 'Delete');
delBtns2[0].click();
await settle();
assert.deepEqual(H.calls.slice(callsPreBmDel), [
  {method: 'POST', url: '/api/bookmarks/delete'},
  {method: 'POST', url: '/api/bookmarks/delete'},
]);
assert.equal(bmDeletes[0].ref, '0.k1.1.6');
assert.equal(bmDeletes[1].ref, '0.k1.4.18', 'second bookmark index/ref shifted cleanly in cache');

// 7. Reader unpacks .md.pbt client-side from /download-book?path=... and remembers last open book on #reader.
const callsPreReader = H.calls.length;
H.navigate('reader/0'); await settle(15);
const downloadCalls = H.calls.slice(callsPreReader);
assert.deepEqual(downloadCalls, [{method: 'GET', url: '/download-book?path=%2Fbooks%2FSample.md.pbt'}]);
const readerPanel = H.viewEl.children.find(p => p.getAttribute('data-panel') === 'reader');
const loadedMeta = collectBy(readerPanel, el => el.tagName === 'P' && el.textContent.includes('loaded'));
assert.equal(loadedMeta.length, 1);

H.navigate('library'); await settle();
const callsPreReaderReturn = H.calls.length;
H.navigate('reader'); await settle();
assert.equal(H.calls.length, callsPreReaderReturn, 'returning to #reader reuses mounted book with 0 fetches');
assert.equal(collectBy(readerPanel, el => el.tagName === 'P' && el.textContent.includes('loaded')).length, 1);

// 8. Theme button toggles light/dark E-Ink tokens & persistence with 0 HTTP requests.
const callsPreTheme = H.calls.length;
assert.equal(H.themeBtn.getAttribute('aria-pressed'), 'false');
H.themeBtn.click();
await settle();
assert.equal(H.calls.length, callsPreTheme, 'theme toggle makes 0 network calls');
assert.equal(H.doc.documentElement.getAttribute('data-theme'), 'dark');
assert.equal(JSON.parse(H.storageMap.get('pala.theme')), 'dark');
assert.equal(H.themeBtn.getAttribute('aria-pressed'), 'true');
H.themeBtn.click();
await settle();
assert.equal(H.doc.documentElement.getAttribute('data-theme'), 'light');

// 9. Split-pane settings switches active category locally with 0 HTTP requests.
H.navigate('settings'); await settle();
const callsPreSetCat = H.calls.length;
const readingPane = collectBy(settingsPanel, el => el.getAttribute('data-set-pane') === 'reading')[0];
const controlsPane = collectBy(settingsPanel, el => el.getAttribute('data-set-pane') === 'controls')[0];
assert.equal(readingPane.hidden, false);
assert.equal(controlsPane.hidden, true);
const controlsBtn = collectBy(settingsPanel, el => el.tagName === 'BUTTON' && el.textContent === 'Controls')[0];
controlsBtn.click();
await settle();
assert.equal(H.calls.length, callsPreSetCat, 'settings category switch makes 0 network calls');
assert.equal(readingPane.hidden, true);
assert.equal(controlsPane.hidden, false);

// 10. Library folder chips filter books in-place with 0 HTTP requests.
H.navigate('library'); await settle();
const callsPreChip = H.calls.length;
assert.equal(collectBy(libPanel, el => el.className === 'book-row').length, 3);
const fictionChip = collectBy(libPanel, el => el.className === 'chip' && el.textContent === 'Fiction')[0];
fictionChip.click();
await settle();
assert.equal(H.calls.length, callsPreChip, 'folder chip filter makes 0 network calls');
assert.equal(collectBy(libPanel, el => el.className === 'book-row').length, 1);
const allChip = collectBy(libPanel, el => el.className === 'chip' && el.textContent === 'All')[0];
allChip.click();
await settle();
assert.equal(collectBy(libPanel, el => el.className === 'book-row').length, 3);

// 11. Settings exposes darkMode without legacyControls, manages multiple Wi-Fi networks, and restores backups.
H.navigate('settings'); await settle();
assert.equal(collectBy(settingsPanel, el => el.textContent === 'Legacy controls').length, 0);
const settingsReadingPane = collectBy(settingsPanel, el => el.getAttribute('data-set-pane') === 'reading')[0];
const darkModeBoxes = collectBy(settingsReadingPane, el => el.tagName === 'LABEL' && el.textContent.includes('Dark mode'));
assert.equal(darkModeBoxes.length, 1);

const controlsCatBtn = collectBy(settingsPanel, el => el.tagName === 'BUTTON' && el.textContent === 'Controls')[0];
controlsCatBtn.click();
await settle();
const darkControlsPane = collectBy(settingsPanel, el => el.getAttribute('data-set-pane') === 'controls')[0];
const darkModeOpt = collectBy(darkControlsPane, el => el.tagName === 'OPTION' && String(el.value) === '8' && el.textContent === 'Dark mode');
assert(darkModeOpt.length >= 1, 'Controls dropdown includes Dark mode action');

const wifiCatBtn = collectBy(settingsPanel, el => el.tagName === 'BUTTON' && el.textContent === 'Wi-Fi')[0];
wifiCatBtn.click();
await settle();
const wifiPane = collectBy(settingsPanel, el => el.getAttribute('data-set-pane') === 'wifi')[0];
assert(wifiPane.textContent.includes('HomeWiFi'));
const wifiSsidInput = collectBy(wifiPane, el => el.tagName === 'INPUT' && el.type === 'text')[0];
wifiSsidInput.value = 'CafeWiFi';
const wifiSaveBtn = collectBy(wifiPane, el => el.tagName === 'BUTTON' && el.textContent === 'Save')[0];
wifiSaveBtn.click();
await settle();
const updatedWifiPane = collectBy(settingsPanel, el => el.getAttribute('data-set-pane') === 'wifi')[0];
assert(updatedWifiPane.textContent.includes('CafeWiFi'), 'saved Wi-Fi list updates from POST response');

const sysCatBtn = collectBy(settingsPanel, el => el.tagName === 'BUTTON' && el.textContent === 'System')[0];
sysCatBtn.click();
await settle();
const sysPane = collectBy(settingsPanel, el => el.getAttribute('data-set-pane') === 'system')[0];
const backupLink = collectBy(sysPane, el => el.tagName === 'A' && el.href === '/api/backup')[0];
assert(backupLink, 'backup download link points to /api/backup');
const restoreInput = collectBy(sysPane, el => el.tagName === 'INPUT' && el.type === 'file')[0];
const backupPayload = JSON.stringify({
  schemaVersion: 1,
  settings: {darkMode: true},
  lastBook: '/books/Sample.md.pbt',
  books: [{path: '/books/Sample.md.pbt', offset: 120, page: 2, bookmarks: [{page: 1, offset: 60}]}],
});
restoreInput.files = [{text: async () => backupPayload}];
const callsPreRestore = H.calls.length;
restoreInput.dispatchEvent({type: 'change', target: restoreInput});
await settle(15);
assert.equal(H.calls[callsPreRestore].url, '/api/restore');
assert.equal(H.calls[callsPreRestore].method, 'POST');
assert.equal(H.calls[callsPreRestore + 1].url, '/api/bootstrap');

console.log('test_spa_nav: passed');
