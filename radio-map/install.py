"""Install an incremental Brown module pack next to the base installer."""
from pathlib import Path
import sys, json, shutil, argparse
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'release'))
import importlib.util
spec=importlib.util.spec_from_file_location("base",here.parent/"release"/"install.py")
base=importlib.util.module_from_spec(spec)
spec.loader.exec_module(base)
base.VERSION='Brown-Map-v1.5'
base.MODULES={'radio_map':'Radio Map','signal_decoder':'Signal Decoder','ais_rx':'AIS','adsb_rx':'ADS-B'}

def apply(root,dry):
    base.check_host()
    prev=json.loads((root/'config.json').read_bytes())
    folder=next((Path(x).parent for x in prev["modules"] if Path(x).stem in ("peoria_decoder","signal_decoder")),root)
    base.install(root,here,list(base.MODULES),dry)
    if dry:return
    for name in ("dmr-directory.sqlite","dmr-history.sqlite"):
        source=folder/name
        target=root/base.VERSION/name
        if source.is_file() and not target.exists() and not target.is_symlink():
            shutil.copyfile(source,target)
            target.chmod(0o600)
    dest=root/'radio-map.json'
    if not dest.exists():shutil.copyfile(here/'stations.json',dest)
    cfg=root/'config.json'
    old=cfg.read_bytes()
    data=json.loads(old)
    if not any(x['module']=='radiosonde_decoder' for x in data['moduleInstances'].values()):
        if 'Radiosonde' not in data['moduleInstances']:
            data['moduleInstances']['Radiosonde']={'enabled':True,'module':'radiosonde_decoder'}
            base.replace_config(cfg,old,json.dumps(data,indent=4).encode())

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--dry-run',action='store_true')
    parser.add_argument('--restore',type=Path)
    args=parser.parse_args()
    if args.restore:base.main()
    else:apply(base.ROOT,args.dry_run)
