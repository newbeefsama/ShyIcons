import subprocess as sp,sys,time,pathlib
from pathlib import Path
ff=sys.argv[1]
duration=float(sys.argv[2])
name=sys.argv[3]
signal=Path('go.signal')
signal.unlink(missing_ok=True)
flags=sp.CREATE_NO_WINDOW
with open(name+'.log','w',encoding='utf-8') as err:
    live=sp.Popen(['live.exe',str(duration+1.6)],stdout=sp.PIPE,stderr=err,creationflags=flags)
    first=live.stdout.readline().decode().strip()
    print(first,flush=True)
    if not first.startswith('window ready'):raise RuntimeError('stage failed '+str(live.poll()))
    rec=sp.Popen([ff,'-v','warning','-y','-f','gdigrab','-draw_mouse','0','-framerate','60','-i','title=ShyIcons-Live-Stage','-t',str(duration+1.25),'-an','-vf','fps=60,format=yuv420p','-c:v','h264_nvenc','-preset','p4','-cq','14','-b:v','0','-movflags','+faststart',name+'.mp4'],creationflags=flags,stdout=err,stderr=err)
    time.sleep(.83)
    signal.touch()
    rc=rec.wait(timeout=duration+18)
    print(live.communicate(timeout=duration+15)[0].decode(),flush=True)
    signal.unlink(missing_ok=True)
    if rc!=0:raise RuntimeError('record failed: '+str(rc))
    print("Capture complete",flush=True)
