#!/usr/bin/env python3
"""Tell whether a recording is fluid: the real frames per second and the longest stop.

    smooth.py FILE:START:SECONDS ...
"""
import subprocess,sys,numpy as np
for a in sys.argv[1:]:
    f,s,d=a.rsplit(':',2)
    r=subprocess.run(['ffmpeg','-v','error','-ss',s,'-t',d,'-i',f,'-vf','fps=60,scale=480:270:flags=area,format=gray','-f','rawvideo','-'],stdout=subprocess.PIPE).stdout
    x=np.frombuffer(r,np.uint8).reshape(-1,270*480).astype(np.int16)
    m=np.abs(np.diff(x,axis=0)).mean(1); new=m>0.08
    run=best=0
    for n in new:
        run=0 if n else run+1; best=max(best,run)
    y=x[::2]; m2=np.abs(np.diff(y,axis=0)).mean(1)
    print(f'{f}:{s} real fps {new.sum()/(len(new)/60):.0f}; repeated at 30 fps {100*(m2<=0.08).mean():.0f} %; longest stop {best/60*1000:.0f} ms')
