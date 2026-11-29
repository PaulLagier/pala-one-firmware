"""Verify release archives, provenance, hashes, determinism and layout guards."""
import hashlib,json,struct,subprocess,sys,tempfile,zipfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'scripts'))
from version import format_fw_version

assert format_fw_version('v3.1.8-21-g53670e7')=='v3.1.8-lf-21-g53670e7'
assert format_fw_version('v3.1.8-21-g53670e7-dirty')=='v3.1.8-lf-21-g53670e7-dirty'
assert format_fw_version('v3.2.0-lf')=='v3.2.0-lf'
assert format_fw_version('v3.2.0-lf.1-2-gabc1234')=='v3.2.0-lf.1-2-gabc1234'
assert format_fw_version('v3.1.8')=='v3.1.8-lf'
assert format_fw_version('53670e7-dirty')=='53670e7-lf-dirty'

version_py=str(root/'scripts/version.py')
subprocess.run([sys.executable,version_py,'--check-stable','v3.2.0-lf.1'],check=True,capture_output=True)
for bad_tag in ('v3.2.0','v3.2.0-lf-rc1'):
    assert subprocess.run([sys.executable,version_py,'--check-stable',bad_tag],capture_output=True).returncode!=0

with tempfile.TemporaryDirectory() as directory:
    temp=Path(directory);site=temp/'site';site.mkdir();out=temp/'out'
    app=bytearray(128);app[0]=0xe9;app[12]=9;app[32:42]=b'v3.2.0-lf\0'
    for board in ['v1_1','v1_2']:
        for language in ['en','de']:(site/f'firmware-{board}-{language}.bin').write_bytes(app)
    table=b''.join(struct.pack('<HBBII16sI',0x50aa,t,s,o,n,b'test',0) for t,s,o,n in [(0,0x10,0x10000,0x1d0000),(0,0x11,0x1e0000,0x1d0000),(1,0x82,0x3b0000,0x450000)])
    (site/'partitions.bin').write_bytes(table)
    for name in ['bootloader.bin','boot_app0.bin']:(site/name).write_bytes(b'fixture')
    command=[sys.executable,str(root/'scripts/package_release.py'),'--site',str(site),'--out',str(out),'--version','v3.2.0-lf','--commit','a'*40]
    subprocess.run(command,check=True,capture_output=True)
    index=json.loads((out/'release.json').read_text());assert len(index['artifacts'])==4
    before={f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in out.iterdir()}
    for item in index['artifacts']:
        archive=out/item['file'];assert hashlib.sha256(archive.read_bytes()).hexdigest()==item['sha256']
        with zipfile.ZipFile(archive) as z:
            assert len(z.namelist())==6
            sums=next(n for n in z.namelist() if n.endswith('/SHA256SUMS'))
            prefix=sums.rsplit('/',1)[0]+'/'
            for line in z.read(sums).decode().splitlines():
                digest,name=line.split('  ');assert hashlib.sha256(z.read(prefix+name)).hexdigest()==digest
            readme=z.read(prefix+'README.txt')
            assert b'0x10000' in readme
            assert b'https://kasulio.github.io/pala-one-firmware/stable/' in readme
            assert b'paullagier.github.io' not in readme
    subprocess.run(command,check=True,capture_output=True)
    assert before=={f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in out.iterdir()}
    for bad_tag in ('v3.2.0','v3.2.0-lf-rc1'):
        bad_cmd=[sys.executable,str(root/'scripts/package_release.py'),'--site',str(site),'--out',str(out),'--version',bad_tag,'--commit','a'*40]
        assert subprocess.run(bad_cmd,capture_output=True).returncode!=0
    (site/'partitions.bin').write_bytes(b'bad')
    assert subprocess.run(command,capture_output=True).returncode!=0
print('Release archives: all four variants, source provenance, checksums, deterministic output and partition rejection passed')
