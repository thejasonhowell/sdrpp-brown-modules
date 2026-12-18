"""Run from repository root after building and committing the release sources."""
from pathlib import Path
import argparse
import hashlib
import json
import subprocess as sp
import tempfile
import zipfile
import shutil
from install import MODULES


def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()


def pack(folder, dest):
    with zipfile.ZipFile(dest, 'w', zipfile.ZIP_DEFLATED) as stream:
        for file in sorted(folder.rglob('*')):
            if file.is_file():
                stream.write(file, file.relative_to(folder.parent))
    with zipfile.ZipFile(dest) as stream:
        assert stream.testzip() is None


def main():
    cli = argparse.ArgumentParser()
    cli.add_argument('destination', type=Path)
    cli.add_argument('dependencies', type=Path, help='Directory with itpp.tar.gz and mbelib.tar.gz')
    cli.add_argument('--legacy', type=Path, default=Path('dsd-legacy/dsd_legacy.dylib'))
    args = cli.parse_args()
    dest = args.destination.resolve()
    dest.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as temp:
        base = Path(temp)
        out = base / 'SDRpp-Brown-Modules-v1.0-macOS-arm64'
        src = base / 'SDRpp-Brown-Modules-v1.0-source'
        (out / 'modules').mkdir(parents=True)
        (src / 'dependencies').mkdir(parents=True)
        for file in ['release/INSTALL.md', 'release/install.py', 'release/NOTICES.md', 'COPYING']:
            shutil.copy(file, out)
        shutil.copy('dsd-legacy/mbelib/COPYRIGHT', out / 'mbelib-COPYRIGHT')
        shutil.copy('dsd-legacy/itpp/COPYING', out / 'IT++-COPYING')
        manifest = {}
        for key in MODULES:
            name = key + '.dylib'
            lib = args.legacy if key == 'dsd_legacy' else next(Path('.').glob('*/'+name))
            assert b'/Users/' not in lib.read_bytes()
            sp.run(['codesign','--verify','--strict',lib],check=True)
            assert sp.check_output(['lipo','-archs',lib]).strip() == b'arm64'
            deps = sp.check_output(['otool','-L',lib],text=True).splitlines()[2:]
            assert all(d.strip().startswith(('@rpath/','/usr/lib/','/System/Library/')) for d in deps)
            shutil.copy(lib, out / 'modules')
            manifest[name] = digest(lib)
        (out/'hashes.json').write_text(json.dumps(manifest,indent=2))
        with zipfile.ZipFile(base/'repo.zip','w') as z:
            for item in sp.check_output(['git','ls-files'],text=True).splitlines():
                z.write(item)
        with zipfile.ZipFile(base/'repo.zip') as z:
            z.extractall(src)
        for folder in ('core','decoder_modules/radio','decoder_modules/ch_extravhf_decoder'):
            shutil.copytree(Path('brown')/folder,src/'brown'/folder)
        for file in ('license','sdrpp_module.cmake','CMakeLists.txt'):
            shutil.copy(Path('brown')/file,src/'brown')
        for name in ('itpp.tar.gz','mbelib.tar.gz'):
            shutil.copy(args.dependencies/name,src/'dependencies')
        hashes = []
        for folder in (out,src):
            path = dest/(folder.name+'.zip')
            pack(folder,path)
            hashes.append(digest(path)+'  '+path.name)
        (dest/'SHA256SUMS.txt').write_text('\n'.join(hashes)+'\n')


if __name__ == '__main__':
    main()
