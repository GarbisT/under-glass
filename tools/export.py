from pathlib import Path
import numpy as np,sys,wave,subprocess,re
root=Path(__file__).parent
for name in sys.argv[1:]:
 path=root/(name+'.f32')
 def loudness(pcm):
    cmd=['ffmpeg','-hide_banner']+(['-ar','44100','-ac','2','-f','f32le'] if pcm.suffix=='.f32' else [])+['-i',str(pcm),'-af','ebur128=peak=true','-f','null','-']
    s=subprocess.run(cmd,capture_output=True,check=True).stderr.decode()
    return np.array([float(re.search(k+r':\s*(-?[0-9.]+)',s.split('Summary:')[-1])[1]) for k in ('I','LRA','Peak')])
 loud=loudness(path)
 gain=-24-loud[0]
 print(name,loud,'gain',gain)
 x=np.fromfile(path,dtype='f').reshape(-1,2)*10**(gain/20)
 print('stereo correlation', np.corrcoef(x.T)[0,1])
 y=x.mean(axis=1).reshape(-1,4410)
 a=np.abs(np.fft.rfft(y*np.hanning(y.shape[1]),axis=1))**2/4410**2*5.333333
 for lo,hi in [(40,140),(140,370),(370,780),(780,1350),(1350,2600),(2600,4200),(4200,7600),(7600,14000)]:
    w=10*np.log10(a[:,lo//10:hi//10].sum(axis=1))
    print(lo,hi,np.round(np.percentile(w,[5,50,95,99,100]),1), 'loudest at',np.argmax(w)*.1)
 assert np.isfinite(x).all() and abs(x).max()<.8
 # preserve the composition, minimize the boundary amplitude in both channels
 n=np.argmax(-np.abs(x[:13000]).max(axis=1)[1:]-np.abs(x[:12999]).max(axis=1))+1
 y=np.roll(x,-n,axis=0)
 print('boundary in seconds',n/44100,'difference / std',np.abs(y[0]-y[-1])/np.diff(y,axis=0).std(axis=0))
 out=root/('Rainforest.wav' if name=='river' else 'Ocean.wav')
 with wave.open(str(out),'wb') as w:
    w.setparams((2,2,44100,len(y),'NONE','not compressed'))
    w.writeframes(np.rint(y*32767).astype('<i2').tobytes())
 print(out,loudness(out))
