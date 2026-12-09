#!/usr/bin/env python3
"""Verify promoted ZIPs against repository source, manifests and default aliases."""
from pathlib import Path
from zipfile import ZipFile
import hashlib,json
from test_frame_inputs import ROOT,TWIN,EFFECTS

def digest(b):return hashlib.sha256(b).hexdigest()
def main():
    downloads=ROOT/'downloads';record=json.loads((downloads/'INPUT_STABILITY_RELEASE.json').read_text())
    packages=record['packages'];assert len(packages)==(8 if TWIN else 1)
    expected={}
    if TWIN:
        for fx in EFFECTS:
            build=fx.parents[4]
            expected['Twin-Lanterns-'+build.name+'-Input-Stability.zip']={p.relative_to(build).as_posix():p.read_bytes() for p in (build/'reshade-shaders').rglob('*') if p.suffix in {'.fx','.fxh'}}
    else:
        expected['OSCO-Guided-Detail-Input-Stability.zip']={p.relative_to(ROOT).as_posix():p.read_bytes() for folder in ['effects','header'] for p in (ROOT/folder).rglob('*') if p.suffix in {'.fx','.fxh'}}
    for item in packages:
        path=downloads/item['file'];data=path.read_bytes()
        assert digest(data)==item['sha256'],path
        assert (downloads/(path.name+'.sha256')).read_text().strip()==digest(data)+'  '+path.name
        with ZipFile(path) as archive:
            assert archive.testzip() is None
            names=archive.namelist();assert len(names)==len(set(names))
            assert not any(Path(n).name=='ReShade.fxh' for n in names)
            assert all(not n.startswith('/') and '..' not in Path(n).parts for n in names)
            actual={n:archive.read(n) for n in names if n.endswith(('.fx','.fxh'))}
            assert actual==expected[path.name],path
            assert {n:digest(b) for n,b in actual.items()}==item['shader_files']
            manifest=json.loads(archive.read('RELEASE_MANIFEST.json'))
            assert manifest['status']=='promoted input-stability update'
            assert not manifest['gpu_tested'] and not manifest['fxc_dxc_driver_compiled']
            assert all(digest(archive.read(n))==sha for n,sha in manifest['files'].items())
            assert set(manifest['files'])==set(names)-{'RELEASE_MANIFEST.json'}
            assert 'VALIDATION.json' in names
    for alias,target in record.get('aliases',{}).items():
        assert (downloads/alias).read_bytes()==(downloads/target).read_bytes()
        assert (downloads/(alias+'.sha256')).read_text().strip()==digest((downloads/alias).read_bytes())+'  '+alias
    if TWIN:
        collection=downloads/'Twin-Lanterns-Family-Input-Stability.zip'
        with ZipFile(collection) as archive:
            assert archive.testzip() is None
            for item in packages:assert archive.read(item['file'])==(downloads/item['file']).read_bytes()
    mirror = downloads/'OSCO_INPUT_STABILITY_RELEASE.json'
    if TWIN and mirror.exists():
        for item in json.loads(mirror.read_text())['packages']:
            path = downloads/item['file']; assert digest(path.read_bytes()) == item['sha256']
            assert (downloads/(path.name+'.sha256')).read_text().strip() == item['sha256']+'  '+path.name
            with ZipFile(path) as archive:
                assert archive.testzip() is None
                manifest = json.loads(archive.read('RELEASE_MANIFEST.json'))
                assert all(digest(archive.read(n)) == h for n,h in manifest['files'].items())
    print('PASS:',len(packages),'promoted packages match exact repository shader bytes, hashes, validation records and aliases.')
if __name__=='__main__':main()
