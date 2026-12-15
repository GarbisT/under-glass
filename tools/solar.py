"""Far Side of Dawn • original circular stereo score for Under Glass.
Run with Python, NumPy and FFmpeg. No recorded instruments or samples.
"""
from pathlib import Path
import numpy as np
import wave, re, subprocess

rate=44100
seconds=192
length=rate*seconds
root=Path(__file__).resolve().parent
rng=np.random.default_rng(7511)
roll=rng.uniform
tau=2*np.pi
dry=np.zeros((length,2),dtype='f')
send=np.zeros_like(dry)
sin,exp=np.sin,np.exp

def axis(duration):
    return np.arange(round(duration*rate))/rate

def hz(key):
    return 440*2**((key-69)/12)

def smooth(x):
    y=np.clip(x,0,1)
    return y*y*(3-2*y)

def window(t,attack,tail):
    return smooth(t/attack)*smooth((t[-1]-t)/tail)

def add(buf,at,samples):
    j=round(at*rate)%length
    i=min(len(samples),length-j)
    buf[j:j+i]+=samples[:i]
    if i<len(samples):
        buf[:len(samples)-i]+=samples[i:]

def play(x,start,pan,level,space=0.6):
    for ch,side in enumerate((-1,1)):
        y=x*(level*np.sqrt(1+.85*side*pan))
        at=start-side*pan*.00032
        add(dry[:,ch],at,y)
        add(send[:,ch],at,y*space)

def ensemble(note,when,duration,level,pan,voice=False):
    # A family of beating partials, with independent pitch spread per harmonic.
    t=axis(duration)
    n=len(t)
    freq=hz(note)
    gain=window(t,min(duration*.42,roll(2.3,4.7)),min(duration*.42,roll(2.6,4.2)))
    gain*=1+.15*sin(tau*t*roll(.09,.18)+roll(0,tau))
    for side in (-1,1):
        bins=np.zeros(n//2+1,dtype='complex64')
        for k in range(1,36):
            f=freq*k
            if f>8200: break
            width=.23+f*(.005 if voice else .0074)*roll(.86,1.12)
            ix=np.arange(max(1,round((f-4*width)*duration)),round((f+4*width)*duration))
            if voice:
                # Shaded vowel resonances.
                amp=(.35+1.3*exp(-((f-515)/158)**2)+.54*exp(-((f-1040)/260)**2)+.34*exp(-((f-2360)/345)**2))/k
            else:
                amp=(.61+.82*exp(-((f-460)/260)**2)+.63*exp(-((f-1820)/960)**2))/(k**1.14)
            amp*=exp(-f/(4900 if voice else 3550))
            bins[ix]=np.exp(1j*roll(0,tau,len(ix)))*exp(-.5*((ix/duration-f)/width)**2)*amp/np.sqrt(width)
        x=np.fft.irfft(bins,n=n)
        x=x/np.std(x)*gain
        play(x,when,.31*pan+side*.69,.56*level,.72 if not voice else .96)

def pipes(note,when,duration,level,pan,low=False):
    t=axis(duration)
    f=hz(note)
    p=tau*t*f+roll(0,tau)+.035*sin(tau*.31*t)+.024*sin(tau*.62*t)
    stop=[1,.51,.245,.115,.063,.02,.025,.02] if low else [1,.28,.16,.073,.017,.024,.009]
    env=window(t,1.55 if low else 2.45,2.4)
    env*=.92+.08*sin(.88*t+roll(0,tau))
    x=np.zeros(len(t))
    for h,v in enumerate(stop,1):
        x+=v*sin(p*h+roll(0,tau)+.03*sin(t*h*.13))
    x+=.19*sin(2.0019*p+.04*sin(2*t))
    x+=.065*sin(2.997*p+1.4)
    play(x*env,when,pan,level,.24 if low else .55)

def key(note,at,level,pan,glass=False):
    # Soft hammer and two slightly stretched strings, or inharmonic bell modes.
    t=axis(8)
    f=hz(note)
    x=np.zeros(len(t))
    modes=[(1,1),(2.003,.35),(2.711,.088),(4.105,.075),(5.48,.031),(8.39,.012)] if glass else [
        (1,1),(2.001,.48),(3.004,.235),(4.01,.108),(5.021,.096),(6.036,.039),(7.058,.026),(8.09,.020)]
    for h,v in modes:
        if f*h>11000: break
        q=tau*f*h*t
        decay=(.42 if glass else .64)+.09*(h-1)**1.55
        x+=v*(sin(q)+.56*sin(q*1.00107+.34))*exp(-decay*t)
    x*=window(t,.075 if glass else .012,.75)
    play(x,at,pan,level*.60,1.15 if glass else .88)
    play(x,at+.763,-pan*.87,level*.119,.91)
    play(x,at+1.52,pan*.43,level*.057,1.12)

def pulse(note,at,g):
    t=axis(2.3)
    p=tau*hz(note)*t+.6*(1-exp(-t*18))
    x=(sin(p)+.47*sin(p*2)+.21*sin(p*3)+.09*sin(p*4))*exp(-t*3)*window(t,.075,.36)
    play(x,at,0,g,.27)

def air():
    # Crosslapping, decorrelated bands of moving air under the pitched material.
    t=axis(32)
    f=np.fft.rfftfreq(len(t),1/rate)
    profile=1/(1+(f/480)**2)+.053*exp(-((f-2250)/1300)**2)+.018*exp(-((f-5950)/2100)**2)
    profile*=smooth((f-32)/73)
    for start in range(0,seconds,16):
        for p in (-1,1):
            x=np.fft.irfft(np.exp(1j*roll(0,tau,len(f)))*profile)
            play((x/x.std())*sin(np.pi*t/32),start,p,.029,.22)

# One chord every eight seconds. Low D returns in different inversions.
# bass, organ, bowed voices, dynamic level
chords=[
 (38,[45,50,57],[62,65,69,76],.78),
 (34,[41,50,53],[60,62,69,77],.84),
 (29,[41,48,57],[60,65,69,76],.9),
 (36,[43,50,55],[60,64,67,74],.83),
 (38,[45,50,57],[62,65,69,76],.94),
 (31,[43,50,58],[62,65,69,74],.87),
 (34,[41,48,53],[62,65,69,72],.89),
 (36,[43,50,55],[60,62,67,74],.68),
 (38,[45,50,57],[62,64,69,76],.63),
 (33,[45,52,55],[60,64,67,72],.73),
 (34,[41,50,53],[62,65,69,77],.83),
 (31,[43,50,57],[62,67,71,74],.89),
 (38,[45,50,53],[60,65,69,76],.99),
 (36,[43,50,55],[60,64,67,74],1.02),
 (34,[41,48,53],[62,65,69,77],1.09),
 (29,[41,48,57],[60,65,69,76],1.04),
 (31,[43,50,55],[62,67,71,74],1.08),
 (34,[41,50,53],[60,65,69,77],1.11),
 (38,[45,50,57],[62,65,69,76],1),
 (36,[43,50,55],[60,64,67,74],.88),
 (34,[41,48,53],[62,65,69,72],.79),
 (31,[43,50,55],[58,62,67,74],.73),
 (33,[45,52,57],[60,64,69,76],.68),
 (38,[45,50,57],[62,64,69,74],.66),
]
def score():
    air()
    for i,(bass,organ,strings,energy) in enumerate(chords):
        at=i*8.
        pipes(bass,at-.98,10.43,energy*.39,0,True)
        for k,n in enumerate(organ):
            pipes(n,at-1.42+.26*k,10.8,energy*[.22,.169,.103][k],[-.25,.25,-.11][k])
        for k,n in enumerate(strings):
            start=at-1.95+.19*k+roll(-.3,.3)
            ensemble(n,start,12+roll(-.4,.4),energy**1.8*[.116,.096,.086,.061][k],[-.8,.72,.28,-.45][k],k==3)
        if i in (0,1,3,4,5,6,9,10,11,12,13,14,15,16,17,18,19,20,22):
            ensemble(organ[1],at-1,11.8,.13*energy,roll(-.8,.8))
        if i in (2,3,4,5,6,10,11,12,13,14,15,16,17,18,19,20):
            for j in range(8):
                if i<11 and j%2:continue
                pulse(bass+12,at+j,energy*[.215,.096,.137,.107][j%4])
        # Five slowly turning notes behind the long phrases.
        if i in (3,4,5,6,11,12,13,14,15,16,17,18,19):
            pattern=[organ[1],strings[0],strings[2],strings[1],strings[0],organ[2],strings[1],strings[2]]
            for j,n in enumerate(pattern):
                key(n,at+j+.47+roll(-.026,.026),(.136 if j in (0,2,5) else .081)*energy,.55*sin(j*1.8+i))
        if i in (0,5,10,15,20):print("bar",i,flush=True)
    # A repeating call and answer, widening by an octave on the third pass.
    notes=[
      (1,69),(4.5,76),(6,74),(10.5,65),(14.5,69),(18,72),(23,69),
      (26,67),(28.5,64),(31,62),(34.5,69),(37,76),(38.5,74),(42,70),(45.5,69),
      (49,65),(53.5,72),(57,67),(63,62),
      (70,57),(75.5,64),(79,60),(83,62),(85.5,65),(90,67),(94,71),
      (97.5,69),(100,76),(102,74),(106,79),(110.5,76),(114,77),(117,72),(119,69),
      (123,72),(126.5,76),(130,79),(132,74),(135,71),(138,72),(142,77),
      (145,76),(147.5,69),(151,74),(156,67),(159,64),
      (163,62),(169,58),(175,62),(179,64),(185.5,57),(188,62)]
    for at,n in notes:
        key(n,at,.206*roll(.78,1.12),.22*sin(at))
    for at,n in [(2.5,86),(12,81),(20,84),(30,79),(39,81),(52,89),(61,86),
                 (78,81),(86,84),(95,86),(104,91),(115,89),(121,84),(135,86),(141,89),
                 (147,81),(153,79),(166,84),(174,79),(184,81)]:
        key(n,at,.079*roll(.76,1.22),roll(-.85,.85),True)
    # A distant wordless choir over the central swell, with a much quieter echo.
    for at,n,d,g in [(1,69,14,.075),(13,65,13,.08),(27,67,10,.06),(35,69,17,.084),
                     (59,62,20,.064),(81,74,14,.086),(94,69,12,.113),(104,67,11,.088),
                     (109,77,13,.09),(116,72,13,.11),(125,74,15,.096),(132,79,10,.083),
                     (136,77,12,.098),(144,69,13,.079),(154,67,11,.066),(176,64,13,.067)]:
        ensemble(n,at,d,g,roll(-.6,.6),True)

def starlight():
    # Clusters of scattered harmonics rise and fade on opposite sides of the listener.
    constellations=[
      (1,[62,69,76,81]),(15,[65,72,76,81]),(31,[62,69,74,81]),
      (48,[62,65,69,72]),(64,[62,69,74,76]),(86,[62,67,71,74]),
      (106,[60,67,72,76]),(121,[65,69,72,76]),(139,[62,65,69,77]),
      (159,[62,65,69,72]),(178,[57,64,69,76])]
    for i,(start,notes) in enumerate(constellations):
        side=1 if i%2 else -1
        for j in range(26):
            freq=hz(notes[j%4]+(24 if j%5==1 else 12))*2**(roll(-9,9)/1200)
            t=axis(roll(2.2,6.1))
            p=tau*t*freq+roll(0,tau)+roll(.4,2.4)*sin(t*roll(2,4.4))
            x=(sin(p)+.12*sin(2.006*p))*window(t,.52*t[-1],.48*t[-1])
            play(x,start-3+j*.24+roll(-1.3,1.3),side*(j/13-1),roll(.0025,.0085),1.2)
        key(notes[-1]+12,start+2.35,.025,.78*side,True)
    # Bowed glass with a slight pitch glide just before a change of harmony.
    for at,n in [(7,69),(21,72),(44,69),(65,74),(88,62),(102,74),(119,72),(126,76),(144,69),(180,64)]:
        for i in (-1,1):
            t=axis(8.7)
            p=tau*hz(n)*(t*(1+.0009*i)+.013*exp(-t*.63))+.36*sin(t*4.6+.5*i)
            x=(sin(p)+.41*sin(2*p)+.13*sin(3.008*p)+.09*sin(4.01*p))*window(t,5.2,3.5)
            play(x,at-5,i*.72,.033,1.4)

def hall():
    # Circular convolution preserves the entire decay across the loop point.
    n=2**20
    block=n//2
    t=np.arange(block)/rate
    f=np.fft.rfftfreq(n,1/rate)
    for ch in range(2):
        src=.79*send[:,ch]+.29*send[:,1-ch]
        ir=rng.standard_normal(block)*smooth((t-.05)/.21)*exp(-.81*t)
        ir/=np.linalg.norm(ir)
        for _ in range(34):
            ir[round(roll(.031,.28)*rate)]+=roll(-.072,.072)
        h=np.fft.rfft(ir,n)*(1/(1+(f/4600)**2))*smooth((f-40)/120)
        for j in range(0,length,block):
            b=src[j:j+block]
            y=np.fft.irfft(np.fft.rfft(b,n)*h,n)
            add(dry[:,ch],j/rate,y[:len(b)+block-1]*.83)

def master():
    # Gentle compression over the entire phrase, without a change at the seam.
    chunks=dry.reshape(-1,441,2)
    rms=np.sqrt(np.mean(chunks**2,axis=(1,2)))
    env=sum(np.roll(rms,i) for i in range(-130,131))/261
    g=(np.mean(env)/env)**.37
    for j in range(0,len(chunks),100):
        x=np.arange(44100)/44100*100+j
        dry[j*441:(j+100)*441]*=np.interp(x,np.arange(len(g)+1),np.r_[g,g[0]])[:,None]
    def loudness(pcm):
        s=subprocess.run(['ffmpeg','-hide_banner','-f','f32le','-ar',str(rate),'-ac','2','-i','-',
            '-af','ebur128=peak=true','-f','null','-'],input=pcm.tobytes(),capture_output=True,check=True)
        summary=s.stderr.decode().split('Summary:')[-1]
        return [float(re.search(k+r':\s*(-?[0-9.]+)',summary)[1]) for k in ('I','LRA','Peak')]
    loud,ran,peak=loudness(dry)
    gain=min(-24-loud,-3-peak)
    dry[:]*=10**(gain*.05)
    assert np.isfinite(dry).all() and np.abs(dry).max()<.87
    print('LUFS, LRA, dBTP',loud+gain,ran,peak+gain,'correlation',np.corrcoef(dry.T)[0,1])
    print('seam step/std',np.abs(dry[0]-dry[-1])/np.diff(dry,axis=0).std(axis=0))
    with wave.open(str(root/'Solar.wav'),'wb') as w:
        w.setparams((2,2,rate,length,'NONE','not compressed'))
        for x in dry.reshape(-1,rate,2):
            w.writeframes(np.rint(x*32767+rng.triangular(-1,0,1,x.shape)).astype('<i2').tobytes())

if __name__=='__main__':
    score()
    starlight()
    hall()
    master()
