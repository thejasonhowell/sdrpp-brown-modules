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
    cli.add_argument('--tree', type=Path, default=Path('.'), help='Clean build directory')
    args = cli.parse_args()
    tree = args.tree.resolve()
    dest = args.destination.resolve()
    dest.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as temp:
        base = Path(temp)
        src = base / 'SDRpp-Modules-v1.1-source'
        (src / 'dependencies').mkdir(parents=True)
        outputs = []
        for host in ('brown', 'standard'):
            out = base / f'SDRpp-{host.title()}-Modules-v1.1-macOS-arm64'
            outputs.append(out)
            (out / 'modules').mkdir(parents=True)
            for file in ['release/INSTALL.md', 'release/NOTICES.md', 'COPYING']:
                shutil.copy(file, out)
            installer = Path('release/install.py').read_text()
            (out / 'install.py').write_text(installer.replace('TARGET = "brown"', f'TARGET = "{host}"'))
            if host == 'brown':
                shutil.copy(tree/'dsd-legacy/mbelib/COPYRIGHT', out / 'mbelib-COPYRIGHT')
                shutil.copy(tree/'dsd-legacy/itpp/COPYING', out / 'IT++-COPYING')
            manifest = {}
            for key in MODULES:
                if host == 'standard' and key in ('dsd_legacy','spectrum_tools'):
                    continue
                name = key + '.dylib'
                lib = tree/'dsd-legacy'/name if key == 'dsd_legacy' else tree/'build'/host/name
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
            shutil.copytree((tree/'brown')/folder,src/'brown'/folder)
        for file in ('license','sdrpp_module.cmake','CMakeLists.txt'):
            shutil.copy((tree/'brown')/file,src/'brown')
        for name in ('itpp.tar.gz','mbelib.tar.gz'):
            shutil.copy(args.dependencies/name,src/'dependencies')
        shutil.copytree(tree/'standard/core',src/'standard/core')
        for file in ('license','CMakeLists.txt'):
            shutil.copy(tree/'standard'/file,src/'standard')
        hashes = []
        for folder in outputs + [src]:
            path = dest/(folder.name+'.zip')
            pack(folder,path)
            hashes.append(digest(path)+'  '+path.name)
        (dest/'SHA256SUMS.txt').write_text('\n'.join(hashes)+'\n')


if __name__ == '__main__':
    main()
