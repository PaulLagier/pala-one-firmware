#!/usr/bin/env python3
"""Exercise the actual firmware reader and caches beyond their RAM window.

Only filesystem, NVS, display bus and platform miniz are host adapters. Page
turning, metadata, layout, font decoder, PBT streams and cache code are real.
The test binary is the reader_window_tests target in test/CMakeLists.txt.
"""
import argparse
from pathlib import Path
import subprocess
import tempfile

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--binary',type=Path,required=True)
a=p.parse_args()
with tempfile.TemporaryDirectory(prefix='pala-reader-window-') as directory:
    temp=Path(directory)
    import struct,zlib
    data=temp/'data';data.mkdir()
    pattern="Kapitel Eins\nMüller liest über Bluetooth. Absätze bleiben erhalten.\n\n".encode()
    raw=(pattern*((2*1024*1024)//len(pattern)+1))[:2*1024*1024]
    records=[];offsets=[];headerSize=16+4*((len(raw)+4095)//4096+1)
    offset=headerSize
    for start in range(0,len(raw),4096):
        block=raw[start:start+4096];packed=zlib.compress(block,6);stored=len(packed)>=len(block)
        payload=block if stored else packed;record=struct.pack('<II',len(payload)|(0x80000000 if stored else 0),zlib.crc32(block))+payload
        offsets.append(offset);records.append(record);offset+=len(record)
    offsets.append(offset)
    (data/'5.raw').write_bytes(raw)
    (data/'5.pbt').write_bytes(b'PBT1'+struct.pack('<III',len(raw),4096,len(records))+struct.pack('<'+'I'*len(offsets),*offsets)+b''.join(records))
    webRaw=("Unique beginning\n\nCanonical target marker here.\n\n" + "Different later text.\n"*60).encode()
    (data/'web.raw').write_bytes(webRaw)
    packed=zlib.compress(webRaw,6)
    record=struct.pack('<II',len(packed),zlib.crc32(webRaw))+packed
    (data/'web.pbt').write_bytes(b'PBT1'+struct.pack('<III',len(webRaw),4096,1)+struct.pack('<II',24,24+len(record))+record)
    subprocess.run([str(a.binary),str(data)],check=True)
