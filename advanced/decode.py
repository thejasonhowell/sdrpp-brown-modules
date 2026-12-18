"""Bounded offline workers. Inputs are temporary files from Brown."""
import sys,subprocess as sp,wave,datetime,os
from pathlib import Path
mode,folder,dial,slot=sys.argv[1:]
tools=Path(__file__).resolve().parent
os.chdir(folder)
def run(argv,data=None):
    return sp.run(argv,input=data,stdout=sp.PIPE,stderr=sp.PIPE,timeout=30,check=True).stdout
try:
    if mode=='wspr_rx':
        name=datetime.datetime.fromtimestamp(int(slot)*120,datetime.timezone.utc).strftime('%y%m%d_%H%M.wav')
        with wave.open(name,'wb') as w:
            w.setparams((1,2,12000,0,'NONE','NONE'))
            w.writeframes(Path('in').read_bytes())
        data=run(['/Applications/wsjtx.app/Contents/MacOS/wsprd','-f',str(float(dial)),name])
    elif mode=='ism_rx':
        data=run([tools/'rtl_433','-r','cu8:in','-s','250000','-F','json','-M','time:off'])
    else:
        frames=run([tools/'dump978'],Path('in').read_bytes())
        data=run([tools/'uat2text'],frames) if frames else b''
    text=data.decode(errors='replace').strip()[-24000:]
except Exception as e:
    text='Helper failed: '+str(e)
Path('out').write_text(text)
