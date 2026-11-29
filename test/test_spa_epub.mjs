import assert from 'node:assert/strict';
import {loadSpa, parseMarkup, epub, xhtml, zip, SAMPLE_CHAPTERS} from './spa_support.mjs';

loadSpa('spa-pbt.js');
const {epub: parser} = loadSpa('spa-epub.js');

// Markdown conversion with frontMatter=false drops non-linear TOC nav and keeps prose clean.
const sampleBytes = epub({title: 'Storm\u200b Night', author: 'J. Author', chapters: SAMPLE_CHAPTERS});
const mdRes = await parser.parse(sampleBytes, {format: 'md', frontMatter: false, parse: parseMarkup});
assert.equal(mdRes.title, 'Storm Night');
assert.equal(mdRes.author, 'J. Author');
assert.equal(mdRes.chapters, 2);
assert(!mdRes.text.includes('Contents'));
assert(mdRes.text.includes('# Chapter *One*'));
assert(mdRes.text.includes('*dark*') && mdRes.text.includes('*and*') && mdRes.text.includes('*occasional*'));
assert(mdRes.text.includes('*"Hello,"*'));
assert(mdRes.text.includes('* * *'));
assert(mdRes.text.includes('\\# not a heading'));
assert(mdRes.text.includes('> Quoted **bold** words.'));
assert(!mdRes.text.includes('alert(1)'));
assert(!mdRes.text.includes('\u200b'));
assert(mdRes.text.includes('## Two'));
assert(mdRes.text.includes('Second chapter with an HTML entity.'));

// Plain text mode omits Markdown heading/emphasis markers.
const txtRes = await parser.parse(sampleBytes, {format: 'txt', frontMatter: false, parse: parseMarkup});
assert(!txtRes.text.includes('# Chapter'));
assert(txtRes.text.includes('Chapter One'));

// frontMatter=true keeps linear="no" preface/copyright content while skipping TOC <nav>.
const withFmBytes = epub({
  chapters: [{id: 'pre', href: 'pre.xhtml', linear: false, html: xhtml('<p>Copyright 2026.</p>')}, ...SAMPLE_CHAPTERS],
});
const noFmRes = await parser.parse(withFmBytes, {format: 'md', frontMatter: false, parse: parseMarkup});
assert(!noFmRes.text.includes('Copyright 2026'));
const fmRes = await parser.parse(withFmBytes, {format: 'md', frontMatter: true, parse: parseMarkup});
assert.equal(fmRes.chapters, 3);
assert(fmRes.text.includes('Copyright 2026'));

// Font obfuscation in META-INF/encryption.xml is allowed.
const obfuscated = epub({
  chapters: [{id: 'c1', href: 'ch1.xhtml', html: xhtml('<p>Readable chapter.</p>')}],
  extra: [{
    name: 'META-INF/encryption.xml',
    data: '<encryption xmlns="urn:oasis:names:tc:opendocument:xmlns:container"><EncryptedData><EncryptionMethod Algorithm="http://www.idpf.org/2008/embedding"/><CipherData><CipherReference URI="OEBPS/Fonts/a.woff2"/></CipherData></EncryptedData></encryption>',
  }],
});
const obRes = await parser.parse(obfuscated, {format: 'md', parse: parseMarkup});
assert(obRes.text.includes('Readable chapter.'));

// Encrypted chapter / rights.xml / license.lcpl / ZIP flag=1 are rejected with code 'drm'.
const drmCases = [
  epub({chapters: [{id: 'c1', href: 'c1.xhtml', html: xhtml('<p>x</p>')}], extra: [{name: 'META-INF/rights.xml', data: '<r/>'}]}),
  epub({chapters: [{id: 'c1', href: 'c1.xhtml', html: xhtml('<p>x</p>')}], extra: [{name: 'META-INF/license.lcpl', data: '{}'}]}),
  epub({
    chapters: [{id: 'c1', href: 'c1.xhtml', html: xhtml('<p>x</p>')}],
    extra: [{
      name: 'META-INF/encryption.xml',
      data: '<encryption><EncryptedData><EncryptionMethod Algorithm="http://www.w3.org/2001/04/xmlenc#aes128-cbc"/><CipherData><CipherReference URI="OEBPS/c1.xhtml"/></CipherData></EncryptedData></encryption>',
    }],
  }),
  epub({chapters: [{id: 'c1', href: 'c1.xhtml', html: xhtml('<p>x</p>')}], extra: [{name: 'OEBPS/secret.bin', data: 'x', flags: 1}]}),
];
for (const bad of drmCases) {
  await assert.rejects(parser.parse(bad, {parse: parseMarkup}), e => e.code === 'drm');
}

// Non-EPUB ZIP and empty EPUB fail cleanly.
await assert.rejects(parser.parse(zip([{name: 'hello.txt', data: 'world'}]), {parse: parseMarkup}), e => e.code === 'not_epub');
const emptyEpub = epub({chapters: [{id: 'c1', href: 'c1.xhtml', html: xhtml('<script>ignored</script>')}]});
await assert.rejects(parser.parse(emptyEpub, {parse: parseMarkup}), e => e.code === 'empty');

console.log('test_spa_epub: passed');
