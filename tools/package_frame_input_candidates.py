#!/usr/bin/env python3
"""Package input-stability candidates or promoted downloads without publishing Git."""
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
import argparse, hashlib, importlib, json, subprocess
from test_frame_inputs import ROOT, TWIN, EFFECTS

RELEASE_DATE = '2026-12-09'
def digest(data): return hashlib.sha256(data).hexdigest()
def write_zip(path, payload, promoted=False):
    manifest = {
        'status': 'promoted input-stability update' if promoted else 'local input-stability candidate',
        'promotion_date': RELEASE_DATE if promoted else None,
        'base_commit': subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip(),
        'fxc_dxc_driver_compiled': False, 'gpu_tested': False,
        'files': {n: digest(d) for n, d in sorted(payload.items())}}
    files = dict(payload)
    files['RELEASE_MANIFEST.json' if promoted else 'CANDIDATE_MANIFEST.json'] = (json.dumps(manifest, indent=2)+'\n').encode()
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('xb') as stream, ZipFile(stream, 'w', compression=ZIP_DEFLATED) as archive:
        for name, data in sorted(files.items()):
            if name.startswith('/') or '..' in Path(name).parts: raise ValueError(name)
            info = ZipInfo(name, date_time=(1980,1,1,0,0,0)); info.compress_type = ZIP_DEFLATED
            info.external_attr = 0o100644 << 16
            archive.writestr(info, data)
    with ZipFile(path) as archive:
        assert archive.testzip() is None
        assert all(digest(archive.read(n)) == h for n,h in manifest['files'].items())
    return {'file': path.name, 'sha256': digest(path.read_bytes()), 'bytes': path.stat().st_size}

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--output-dir', required=True, type=Path)
    ap.add_argument('--promote', action='store_true')
    ap.add_argument('--staged-dir', type=Path, help='Optional original batch to verify exact shader bytes')
    args = ap.parse_args(); results = []
    groups = [(fx.parents[4],fx) for fx in EFFECTS] if TWIN else [(ROOT,None)]
    for build, fx in groups:
        stem = 'Twin-Lanterns-'+build.name if TWIN else 'OSCO-Guided-Detail'
        staged_name = stem+'-Input-Stability-Candidate.zip'
        if TWIN:
            payload = {p.relative_to(build).as_posix():p.read_bytes() for p in (build/'reshade-shaders').rglob('*') if p.is_file()}
        else:
            payload = {p.relative_to(ROOT).as_posix():p.read_bytes() for folder in ['effects','header'] for p in (ROOT/folder).rglob('*') if p.is_file()}
        shader_files = {n:b for n,b in payload.items() if n.endswith(('.fx','.fxh'))}
        staged_hash = None
        if args.staged_dir:
            staged_path = args.staged_dir/staged_name
            with ZipFile(staged_path) as staged:
                previous = {n:staged.read(n) for n in staged.namelist() if n.endswith(('.fx','.fxh'))}
            assert shader_files == previous, 'Shader bytes differ from staged candidate: '+stem
            staged_hash = digest(staged_path.read_bytes())
        payload['LICENSE'] = (ROOT/'LICENSE').read_bytes()
        payload['INPUT_STABILITY.md'] = (ROOT/('Twin-Lanterns/FRAME_INPUT_STABILITY.md' if TWIN else 'FRAME_INPUT_STABILITY.md')).read_bytes()
        if args.promote:
            payload['VALIDATION.json'] = (ROOT/('Twin-Lanterns/INPUT_STABILITY_VALIDATION.json' if TWIN else 'INPUT_STABILITY_VALIDATION.json')).read_bytes()
        if TWIN:
            payload['THIRD_PARTY_NOTICES.md'] = b'Depth transform/linearization in CAMERA_OBSCURA_FrameInput.fxh is adapted from ReShade.fxh (SPDX-License-Identifier: CC0-1.0). Source: https://github.com/crosire/reshade-shaders/blob/slim/Shaders/ReShade.fxh\nThe framework itself is not bundled.\n'
            if build.name == 'Cracked-Crystal':
                p=build/'Twin-Lantern-Cracked-Crystal.ini'; payload[p.name]=p.read_bytes()
            profile_modules = {'Direction-Lab':'direction_lab','Bounce-Lab':'bounce_lab','Provider-Performance':'provider_perf'}
            if build.name in profile_modules:
                payload.update(importlib.import_module('package_twin_lantern_'+profile_modules[build.name]).presets())
            if (build/'DEFAULTS.json').exists(): payload['DEFAULTS.json']=(build/'DEFAULTS.json').read_bytes()
            install = 'Replace the complete existing module with its matching reshade-shaders directory here. Avoid duplicate effect search paths. Enable its existing technique; default control values are unchanged. This standalone ZIP does not include Fog Guard or Lazara.'
        else:
            install = 'Replace effects/ and header/ inside your existing OSCO Guided Detail module (including Lazara vendor/guided_detail if that is your installed copy). Avoid a second copy under another search path. Both effects are included; enable whichever you currently use. Controls/defaults are preserved. ReShade.fxh remains external.'
        title = 'Input stability update' if args.promote else 'Input stability candidate'
        state = 'Promoted '+RELEASE_DATE+'.' if args.promote else 'Local candidate; not a published release.'
        payload['README.md'] = (f'# {build.name if TWIN else "Original OSCO pair"} — {title}\n\n{state}\n\n{install}\n\nSee INPUT_STABILITY.md for the extra capture pass, memory cost and validation scope. Native driver compilation and game/GPU verification remain pending.\n').encode()
        result = write_zip(args.output_dir/(stem+'-Input-Stability'+('' if args.promote else '-Candidate')+'.zip'),payload,args.promote)
        result['staged_candidate_sha256']=staged_hash
        result['shader_files']={n:digest(b) for n,b in sorted(shader_files.items())}
        results.append(result)
    name = ('INPUT_STABILITY_RELEASE.json' if args.promote else ('twin-packages.json' if TWIN else 'osco-packages.json'))
    report = {'promotion_date':RELEASE_DATE,'packages':results} if args.promote else results
    if args.promote and TWIN:
        aliases = {n:'Twin-Lanterns-Cracked-Crystal-Input-Stability.zip' for n in ['Twin-Lantern-Cracked-Crystal.zip','Twin-Lanterns-Default.zip']}
        report['aliases'] = aliases
        report['collection'] = 'Twin-Lanterns-Family-Input-Stability.zip'
        for alias, target in aliases.items():
            data = (args.output_dir/target).read_bytes()
            (args.output_dir/alias).write_bytes(data)
            (args.output_dir/(alias+'.sha256')).write_text(digest(data)+'  '+alias+'\n')
    (args.output_dir/name).write_text(json.dumps(report,indent=2)+'\n')
    if args.promote and TWIN:
        collection = {r['file']:(args.output_dir/r['file']).read_bytes() for r in results}
        collection[name] = (args.output_dir/name).read_bytes()
        collection['README.md'] = b'# Twin Lanterns input-stability family\n\nPromoted 2026-12-09. Choose one inner ZIP and replace its existing module; avoid duplicate effects. Each variant includes installation, resource-cost and validation notes. Native compiler and game/GPU verification remain pending.\n'
        result = write_zip(args.output_dir/report['collection'],collection,True)
        (args.output_dir/(result['file']+'.sha256')).write_text(result['sha256']+'  '+result['file']+'\n')
    for result in results:
        (args.output_dir/(result['file']+'.sha256')).write_text(result['sha256']+'  '+result['file']+'\n')
        print(result['file'],result['bytes'])
if __name__=='__main__': main()
