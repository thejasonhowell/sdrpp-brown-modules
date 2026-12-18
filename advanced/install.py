"""Install local builds from build/advanced after compiling prerequisites."""
import importlib.util,json,hashlib,shutil,tempfile,subprocess as sp
from pathlib import Path
root=Path(__file__).resolve().parent.parent
spec=importlib.util.spec_from_file_location("base",root/'release/install.py')
base=importlib.util.module_from_spec(spec)
spec.loader.exec_module(base)
def apply(profile,dry=False,version="1.6"):
    base.check_host()
    base.VERSION='Brown-Advanced-v'+version
    base.MODULES={'dsd_legacy':'VHF Digital Modes','voice_monitor':'Voice Monitor',
                  'm17_decoder':'M17 Decoder'}
    with tempfile.TemporaryDirectory() as t:
        pkg=Path(t)
        (pkg/'modules').mkdir()
        hashes={}
        for key in base.MODULES:
            path=root/'build/advanced'/(key+'.dylib')
            sp.run(['codesign','--verify','--strict',path],check=True)
            shutil.copy(path,pkg/'modules')
            hashes[path.name]=hashlib.sha256(path.read_bytes()).hexdigest()
        (pkg/'hashes.json').write_text(json.dumps(hashes))
        base.install(profile,pkg,base.MODULES,dry)
if __name__=='__main__':
    import sys
    if '--restore' in sys.argv:
        base.VERSION='Brown-Advanced-v1.6'
        base.main()
    else:
        apply(base.ROOT,'--dry-run' in sys.argv)
