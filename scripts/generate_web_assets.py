#!/usr/bin/env python3
"""Emit deterministic gzip assets, content-hashed URLs and size/hash metadata.

HTML templates are rendered after every other asset: `{{asset:Name}}` becomes
that asset's content-hashed URL, so a shell always names the exact bytes it
was built with.
"""
import argparse,hashlib,json,re,struct,zlib
from pathlib import Path
CSS='text/css; charset=utf-8';JS='application/javascript; charset=utf-8';HTML='text/html; charset=utf-8'
ITEMS=[('CoreCss','core.css',CSS),('ReadCss','read.css',CSS),('EditorCss','editor.css',CSS),('EditorJs','editor.js',JS),('ReaderJs','reader.js',JS),
       ('SpaCss','spa.css',CSS),('SpaJs',('spa-pbt.js','spa-epub.js','spa-dither.js','spa.js'),JS),('SpaHtml','spa.html',HTML)]
TEMPLATE=re.compile(r'\{\{asset:([A-Za-z]+)\}\}')
def render(text,urls):
    return TEMPLATE.sub(lambda m:urls[m[1]],text)
def write(path,text):
    if not path.exists() or path.read_text()!=text:path.write_text(text)
def gzip(raw):
    compressor=zlib.compressobj(9,zlib.DEFLATED,-15)
    return b'\x1f\x8b\x08\x00\x00\x00\x00\x00\x02\xff'+compressor.compress(raw)+compressor.flush()+struct.pack('<II',zlib.crc32(raw),len(raw))
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--assets',type=Path,required=True);p.add_argument('--out',type=Path,required=True);p.add_argument('--quiet',action='store_true');a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
    header=['#pragma once','#include "src/pure/arduino_compat.h"','#include <stddef.h>','#include <stdint.h>','namespace WebAssets {','enum class Id : uint8_t {'+','.join(row[0]for row in ITEMS)+',Count};','struct Asset {const char* url;const char* mime;const uint8_t* gzip;size_t gzipSize;size_t rawSize;const char* text;};','const Asset& get(Id id);','void serve(Id id,bool immutable=true);','void registerRoutes();','void appendStyle(String& out,Id id);','void appendScript(String& out,Id id);','}']
    cpp=['#include "src/web/web_assets.h"','namespace WebAssets {'];rows=[];report=[];urls={}
    for name,files,mime in ITEMS:
        parts=(files,) if isinstance(files,str) else tuple(files)
        file=parts[-1]
        raw=b'\n'.join((a.assets/f).read_bytes() for f in parts);text=raw.decode('utf-8');template=mime==HTML
        if template:raw=render(text,urls).encode('utf-8')
        packed=gzip(raw);digest=hashlib.sha256(raw).hexdigest();stem,suffix=file.rsplit('.',1);url=f'/assets/{stem}.{digest[:12]}.{suffix}';symbol='asset'+name;urls[name]=url
        cpp+=['static const uint8_t '+symbol+'[]={']
        cpp+=['  '+','.join(str(v)for v in packed[i:i+24])+','for i in range(0,len(packed),24)];cpp+=['};']
        text='nullptr'
        if template:
            # Clients without gzip (curl, probes) get the shell uncompressed.
            plain=raw+b'\0';text='reinterpret_cast<const char*>('+symbol+'Text)'
            cpp+=['static const uint8_t '+symbol+'Text[]={'];cpp+=['  '+','.join(str(v)for v in plain[i:i+24])+','for i in range(0,len(plain),24)];cpp+=['};']
        rows.append('{'+json.dumps(url)+','+json.dumps(mime)+','+symbol+',sizeof('+symbol+'),'+str(len(raw))+','+text+'}')
        entry=dict(name=name,file=file,url=url,rawBytes=len(raw),gzipBytes=len(packed),rawSHA256=digest,gzipSHA256=hashlib.sha256(packed).hexdigest())
        if len(parts)>1:entry['files']=list(parts)
        if template:entry['template']=True
        report.append(entry)
    cpp+=['const Asset& get(Id id){','  static const Asset assets[]={'+','.join(rows)+'};','  size_t index=static_cast<size_t>(id);','  return assets[index<static_cast<size_t>(Id::Count)?index:0];','}','}']
    write(a.out/'web_assets.h','\n'.join(header)+'\n');write(a.out/'web_assets_data.cpp','\n'.join(cpp)+'\n');manifest=dict(assets=report,rawBytes=sum(x['rawBytes']for x in report),gzipBytes=sum(x['gzipBytes']for x in report));write(a.out/'web-assets-manifest.json',json.dumps(manifest,indent=2)+'\n')
    if not a.quiet:print(json.dumps(manifest,indent=2))
if __name__=='__main__':main()
