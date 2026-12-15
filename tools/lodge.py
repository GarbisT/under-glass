"""Snowfall Lodge. Procedural log fire and a quiet, original instrumental
arrangement of the traditional public-domain carol Silent Night.
Requires Python 3, NumPy and FFmpeg. No recorded samples.
"""
import numpy as np
from pathlib import Path
import wave,sys,subprocess,re
root=Path(__file__).parent
F=44100
D=144
N=D*F
tau=2*np.pi
sin,exp=np.sin,np.exp

def init(seed):
    global rng,un,norm,buf
    rng=np.random.default_rng(seed)
    un=rng.uniform
    norm=rng.standard_normal
    buf=np.zeros((N,2),dtype='f')

def axis(d):
    return np.arange(round(d*F))/F

def smooth(x):
    y=np.clip(x,0,1)
    return y*y*(3-2*y)

def place(x,time,pan,amp):
    for ch,s in enumerate((-1,1)):
        j=round((time-s*pan*.00031)*F)%N
        n=min(N-j,len(x))
        y=x*(amp*np.sqrt(1+s*pan*.88))
        buf[j:j+n,ch]+=y[:n]
        if n<len(y):buf[:len(y)-n,ch]+=y[n:]

def filtered(n,pairs):
    f=np.fft.rfftfreq(n,1/F)
    g=10**(.05*np.interp(np.log2(f+.01),np.log2(pairs[::2]),pairs[1::2]))
    g[0]=0
    x=np.fft.irfft((norm(len(f))+1j*norm(len(f)))*g,n)
    return x/np.std(x)

def flutter(t,hz):
    n=max(3,round(t[-1]*hz))
    return np.interp(t,np.linspace(0,t[-1],n),np.tanh(norm(n)))

def layer(shape,amp,rate,wide):
    t=axis(16)
    for i in range(0,D,8):
        shared=(1+.39*flutter(t,rate)+.15*flutter(t,rate*6)+.19*flutter(t,.28))*sin(tau*t/32)
        for side in (-1,1):
            place(filtered(len(t),shape)*shared,i,wide*side,amp*.71)

def reverb(mix,decay):
    n=2**19
    block=n//2
    t=np.arange(block)/F
    f=np.fft.rfftfreq(n,1/F)
    dry=buf.copy()
    for ch in range(2):
        src=dry[:,ch]*.83+dry[:,1-ch]*.24
        ir=norm(len(t))*smooth((t-.012)/.035)*exp(-t*decay)
        ir/=np.linalg.norm(ir)
        for _ in range(16):
            ir[round(F*un(.011,.09))]+=un(-.26,.26)
        h=np.fft.rfft(ir,n)*mix/(1+(f/4400)**2)*smooth((f-42)/80)
        for j in range(0,N,block):
            b=src[j:j+block]
            y=np.fft.irfft(np.fft.rfft(b,n)*h,n)[:len(b)+block-1]
            m=min(len(y),N-j)
            buf[j:j+m,ch]+=y[:m]
            if m<len(y):buf[:len(y)-m,ch]+=y[m:]

def crack(time,amp,size,pan):
    # A short tearing impulse, then several damped wood and firebox resonances.
    T=un(.003,.011)+size**2*un(.026,.106)
    t=axis(T)
    pitch=un(950,2740)/(1+size*5.7)
    noise=norm(len(t))
    x=(noise*.57+np.roll(noise,1)*.31+np.roll(noise,2)*.14)*exp(-t*(23/T))
    x+=.215*noise*exp(-t*9/T)
    for j in range(5):
        h=pitch*un(.61,4.35)
        x+=un(.05,.17)*sin(tau*h*t+un(0,tau))*exp(-t*un(15,35)/T)
    if size>.55:
        x+=.23*sin(tau*un(102,307)*t+.83*(1-exp(-t*220)))*exp(-t*14/T)
    x*=smooth(t/un(.000018,.000118))*smooth((T-t)/.0016)
    # A short, damped resonance of the wood following each split.
    tail=axis(.018+.062*size)
    f=205+.16*pitch
    wood=sin(tau*f*tail)+.42*sin(tau*2.39*f*tail)
    wood*=(.11+.085*size)*exp(-tail/(.002+.008*size))*smooth(tail/.0005)
    wood*=smooth((tail[-1]-tail)/.002)
    y=np.zeros(max(len(x),len(wood)))
    y[:len(x)]=np.convolve(x,[.16,.68,.16],mode='same')
    y[:len(wood)]+=wood
    place(y,time,pan,amp)

# Original PCG64 stream offsets keep the approved gusts, room reflections
# and wood ticks reproducible independently of changes to the other tracks.
def stream_at(offset):
    gen=np.random.PCG64(2812)
    gen.advance(offset)
    rng.bit_generator.state=gen.state

def wind():
    init(2812)
    # Low chimney draft, then outdoor wind through the panes.
    layer([21,-60,40,-18,72,0,133,-4,191,-9,325,-22,830,-52,2000,-76],.193,3.8,.33)
    stream_at(77914112)
    layer([48,-60,111,-11,230,-5,385,0,490,-8,760,-18,1550,-34,4100,-70],.022,.26,.97)
    for _ in range(34):
        t=axis(un(1.3,5.4))
        h=un(610,1350)
        x=filtered(len(t),[98,-49,415,-12,h,0,1.3*h,-9,2.1*h,-17,9400,-58])
        place(x*np.sin(np.pi*t/t[-1])**2,un(0,D),un(-.78,.5),un(.009,.058))
    stream_at(120073845)
    reverb(.146,12.7)
    save("WinterWind",-25)

def fire():
    init(2812)
    stream_at(109211996)
    # Tiny steady ticks and irregular knots releasing several pops at once.
    for j in range(3790):
        crack(un(0,D),un(.09,.47),un(0,.39),un(-.66,.47))
    for j in range(245):
        at=un(0,D)
        pan=un(-.65,.43)
        g=un(.58,1.43)
        for k in range(rng.integers(3,14)):
            crack(at,g*un(.15,.83),un(.18,.79),pan+un(-.1,.1))
            at+=rng.exponential(.016)
    for j in range(85):
        at=(j+un(0,.8))*D/85
        pan=un(-.69,.43)
        crack(at,un(1.7,3.1),un(.66,1),pan)
        for k in range(rng.integers(1,6)):
            crack(at+.009+rng.exponential(.066),un(.4,1.25),un(.24,.87),pan)
    # Only the wood impulses and their short, quiet early reflections.
    dry=buf.copy()
    for delay,level in [(0.011,.086),(.019,.059),(.032,.032)]:
        buf[:]+=level*np.roll(dry[:,::-1],round(F*delay),axis=0)
    buf[:]=np.tanh(buf/2.1)*2.1
    # Put the seam inside a quiet gap so even a player restart is silent.
    gap=F//100
    quiet=np.max(np.abs(buf.reshape(-1,gap,2)),axis=(1,2))
    start=int(np.argmin(quiet))*gap+gap//2
    buf[:]=np.roll(buf,-start,axis=0)
    save("Hearth",-27.7,dither=False)

def note(when,key,gain,pan,tone):
    # Felt piano, music box and quiet bowed harmonics.
    f=440*2**((key-69)/12)
    t=axis(6.4)
    if tone=='hush':
        x=np.zeros(len(t))
        for _ in range(4):
            q=tau*f*t*un(.996,1.004)+un(0,tau)+.23*sin(13*t+un(0,tau))
            x+=.42*(sin(q)+.21*sin(q*2)+.079*sin(q*3))
        x*=smooth(t/1.53)*smooth((t[-1]-t)/3.6)
    else:
        bell=tone=='bell'
        x=np.zeros(len(t))
        harmonics=[(1,1),(2.003,.24),(2.68,.084),(4.07,.043),(6.1,.014)] if bell else [
            (1,1),(2.0009,.51),(3.003,.24),(4.009,.12),(5.02,.083),(6.04,.043),(7.059,.024)]
        for h,v in harmonics:
            q=tau*f*h*t
            x+=v*(sin(q)+.57*sin(q*1.00145+.27))*exp(-t*(.94+.16*(h-1)**1.5))
        x*=smooth(t/(.011 if bell else .022))*smooth((t[-1]-t)/.81)
    place(x,when,pan,gain)

def music():
    init(2412)
    # Silent Night, 6/8. Two statements with breathing space and a coda.
    melody=[
      [(0,67),(1.5,69),(2,67),(3,64)],[(0,67),(1.5,69),(2,67),(3,64)],
      [(0,74),(3,74)],[(0,71)],[(0,72),(1.5,72),(2,69),(3,72),(4.5,71),(5,69)],
      [(0,67),(1.5,69),(2,67),(3,64)],[(0,72),(1.5,72),(2,69),(3,72),(4.5,71),(5,69)],
      [(0,67),(1.5,69),(2,67),(3,64)],[(0,74),(1.5,74),(2,77),(3,74),(4.5,71),(5,67)],
      [(0,72),(3,76)],[(0,72),(2,67),(3,64),(4.5,67),(5,65)],[(0,62),(3,60)]]
    C=[48,55,64,67,72];G=[43,55,62,65,71];Fmaj=[41,53,60,65,69];Am=[45,52,60,64,69]
    chords=[C,C,G,C,Fmaj,C,Fmaj,C,G,C,C,G]
    for base,key,step in [(4.25,0,.794),(79.5,2,.741)]:
        for i,bar in enumerate(melody):
            at=base+6*step*i
            chord=chords[i]
            for j,(tick,n) in enumerate(bar):
                time=at+step*tick+un(-.024,.024)
                note(time,n+key,un(.19,.254),.04,'piano')
                note(time+.026,n+key+12,un(.036,.073),.38*sin(i*1.8),'bell')

            for tick,d in [(0,0),(1,1),(2,2),(3,3),(4,2),(5,1)]:
                if i==11 and tick>=3:chord=C
                note(at+step*tick+un(-.026,.026),chord[d]+key,.113 if tick==0 else .058,-.32,'piano')
            for d in [1,2]:
                note(at-.75,chord[d]+key,.063,un(-.68,.68),'hush')
        for d in (0,1,2,4):note(base+72*step+.19*d,C[d]+key,.06,.24,'piano')
    for start in [65,136]:
        for j,n in enumerate([76,79,84,86,79]):
            note(start+j*.59,n,.032,(-1)**j*.59,'bell')
    reverb(.83,2.25)
    save('Carols',-27)

def save(name,target,dither=True):
    metrics=subprocess.run(['ffmpeg','-hide_banner','-f','f32le','-ar',str(F),'-ac','2','-i','-',
        '-af','ebur128=peak=true','-f','null','-'],input=buf.tobytes(),capture_output=True,check=True)
    stats=metrics.stderr.decode().split('Summary:')[-1]
    loud,ran,pk=[float(re.search(k+r':\s*(-?[0-9.]+)',stats)[1]) for k in ('I','LRA','Peak')]
    gain=min(target-loud,-4-pk)
    buf[:]*=10**(.05*gain)
    print(name,'LUFS, LRA, dBTP',loud+gain,ran,pk+gain)
    print('seam step/std',np.abs(buf[0]-buf[-1])/np.diff(buf,axis=0).std(axis=0))
    assert np.isfinite(buf).all() and np.abs(buf).max()<.85
    with wave.open(str(root/(name+'.wav')),'wb') as w:
        w.setparams((2,2,F,N,'NONE','not compressed'))
        for x in buf.reshape(-1,F,2):
            # Leave true digital silence between isolated wood crackles.
            noise=rng.triangular(-1,0,1,x.shape) if dither else 0
            w.writeframes(np.rint(x*32767+noise).astype('<i2').tobytes())

if __name__=='__main__':
    if len(sys.argv)==1 or 'fire' in sys.argv:fire()
    if len(sys.argv)==1 or 'wind' in sys.argv:wind()
    if len(sys.argv)==1 or 'music' in sys.argv:music()
