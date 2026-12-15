"""Under Glass • two original, continuous stereo sound environments."""
from pathlib import Path
import numpy as np
import sys, wave
F=44100
D=150
N=D*F
tau=2*np.pi
sin=np.sin
def bell(x):return np.maximum(0,np.sin(x))
exp=np.exp
folder=Path(__file__).parent
def init(seed):
    global rng,un,norm,dry,send
    rng=np.random.default_rng(seed)
    un=rng.uniform
    norm=rng.standard_normal
    dry=np.zeros((N,2),np.float32)
    send=np.zeros_like(dry)
def axis(d):
    return np.arange(round(d*F))/F
def contour(q,pts):
    # smooth frequency transitions without a corner at every knot
    z=np.array(pts); k=np.clip(np.searchsorted(z[::2],q)-1,0,len(z)//2-2)*2
    a=np.clip((q-z[k])/(z[k+2]-z[k]),0,1)
    return z[k+1]+(z[k+3]-z[k+1])*a*a*(3-2*a)
def wobble(t,rate):
    n=max(3,int(t[-1]*rate+1))
    return np.interp(t,np.linspace(0,t[-1],n+1),np.tanh(norm(n+1)))
def edge(t,attack,release):
    return (np.minimum(1,t/attack)*np.minimum(1,(t[-1]-t)/release))**1.25
def noise(n,shape):
    # interpolated spectral levels in dB
    f=np.fft.rfftfreq(n,1/F)
    g=10**(.05*np.interp(np.log2(f+.00001),np.log2(shape[::2]),shape[1::2]))
    g[0]=0
    x=np.fft.irfft((norm(len(f))+1j*norm(len(f)))*g,n)
    return x/x.std()
def band(n,hz,width):
    return noise(n,[hz*(1-width*.98),-74,hz*(1-width*.56),-9,hz,0,hz*(1+width*.56),-9,hz*(1+width),-78])
def cycle(rate):
    n=max(4,round(rate*D)); y=np.tanh(norm(n))
    ix=np.arange(N,dtype=np.float32)*(n/N)
    return np.interp(ix,np.arange(n+1),np.r_[y,y[0]]).astype('f')
level=1
def track(fn,db=0):
    global level
    level=10**(db*.05)
    fn()
    level=1
def place(x,at,pan=0,wet=0):
    x=x*level
    # Equal power panning, with a small interaural delay.
    for ch,s in enumerate((-1,1)):
        i=round(F*(at-s*.00032*pan))%N
        n=min(len(x),N-i)
        y=x*np.sqrt(1+s*pan*.91)
        dry[i:i+n,ch]+=y[:n]
        if wet:send[i:i+n,ch]+=wet*y[:n]
        if n<len(x):
            dry[:len(x)-n,ch]+=y[n:]
            if wet:send[:len(x)-n,ch]+=wet*y[n:]
def environment(ocean):
    # Wrap convolution tails into the start of the loop. Each side
    # gets its own pattern of early reflections and diffuse late returns.
    block=131072; fft=block*2
    t=axis(2.7 if ocean else 1.12)
    for c in range(2):
        a=send[:,c]*.84+send[:,1-c]*.34
        ir=norm(len(t))*np.minimum(1,np.maximum(0,(t-.026)/.05))*exp(-t*(2.5 if ocean else 6.1))
        ir/=np.linalg.norm(ir)
        for i in range(18):
            j=round(F*un(.032,.33 if ocean else .18))
            ir[j]+=un(-.25,.25)
        h=np.fft.rfft(ir,fft)
        f=np.fft.rfftfreq(fft,1/F)
        h/=1+(f/(4600 if ocean else 5800))**2
        for k in range(0,N,block):
            b=a[k:k+block]
            y=np.fft.irfft(np.fft.rfft(b,fft)*h,fft)[:len(b)+len(ir)-1]
            n=min(len(y),N-k)
            dry[k:k+n,c]+=y[:n]
            if n<len(y):dry[:len(y)-n,c]+=y[n:]
def layer(shape,amp,width,env):
    # independent overlapping noise segments for the centre and the sides
    n=F*10
    for k in range(0,N,n):
        win=np.sin(np.arange(n*2)*np.pi/(2*n))
        mid=noise(2*n,shape)*np.sqrt(1-width**2)
        for c in range(2):
            x=(mid+noise(2*n,shape)*width)*amp*win
            dry[k:k+n,c]+=x[:n]
            j=(k+n)%N
            dry[j:j+n,c]+=x[n:]
    # envelope applied in separate buffer by bed()
def bed(shape,amp,width,env):
    old=dry.copy()
    dry.fill(0)
    layer(shape,amp,width,env)
    dry[:]*=env[:,None]
    dry[:]+=old
def show(name):
    x=dry.astype('d')
    print(name, 'rms,peak', np.round([np.sqrt((x*x).mean()),np.max(np.abs(x))],3),flush=True)
def pop(at,p,hz,a,d,bend,wet=0):
    t=axis(7*d)
    z=t/d
    phi=tau*hz*d*(z+bend*(z-1+exp(-z)))
    x=(sin(phi)+.085*sin(2.015*phi))*exp(-z)*(-np.expm1(-11*z))
    place(x*a,at,p,wet)
def brook():
    flow=cycle(.31)*.17+cycle(1.7)*.09+cycle(12)*.06
    bed([28,-80,70,-13,140,-3,245,0,350,-4,600,-24,1200,-64,2400,-90],.21,.43,1+flow)
    bed([80,-80,175,-24,360,-3,570,0,815,-6,1400,-12,3000,-34,6700,-82],.28,.68,1+flow+.08*cycle(6))
    bed([170,-85,600,-25,1250,-5,1800,0,2850,-5,4500,-11,8100,-26,15000,-63],.16,.85,1+flow+.14*cycle(4)+.09*cycle(19))
    # Running water has many simultaneous brief resonances. Several
    # stable positions along the bank, with different rock and pool sizes.
    for p,hz in [(-.68,1050),(-.49,1580),(-.38,730),(-.12,465),(.26,1250),(.71,860)]:
        for i in range(round(15*D)):
            at=un(0,D)
            f=np.clip(hz*rng.lognormal(0,.35),235,3400)
            pop(at,p+un(-.12,.12),f,un(.14,.66)*(845/f)**.28*(1+flow[int(at*F)]),un(.002,.012),un(.02,.23))
    for i in range(275):
        at=un(0,D);p=un(-.81,.51);v=un(.36,.9)
        for j in range(rng.integers(2,7)):
            pop(at,p,un(355,1650),v*un(.4,1.35),un(.006,.026),un(.12,.48),.08)
            at+=un(.011,.081)
    # droplets from the canopy with a small splash, hollow plink and fizz
    for when in [1.32,6,14,24,28,34,41,57,62,69,82,92,98,103,114,127,141,148]:
        p=un(-.74,.81)
        for j in range(rng.integers(1,4)):
            at=when+un(0,1.1)
            t=axis(.16)
            x=noise(len(t),[320,-74,1030,-8,2650,0,5900,-5,10900,-22,20500,-80])
            place(.35*x*exp(-49*t)*edge(t,.002,.025),at,p,.17)
            pop(at+.005,p,un(520,1150),un(.72,1.46),.023,.45,.22)
            for k in range(14):pop(at+.012+un(0,.07),p,un(1300,5200),un(.09,.31),un(.001,.006),.26)
    show('stream')
def canopy():
    wind=cycle(.084)*.5+cycle(.25)*.37+.13*cycle(.78)
    wind=np.clip(.60+wind*.82,.05,1.4)
    bed([27,-86,64,-15,105,-1,155,0,350,-11,500,-26,1000,-72],.36,.62,.34+wind)
    bed([87,-74,234,-24,448,-6,745,0,1400,-6,2700,-12,5050,-22,10300,-49,17300,-85],.23,.9,.09+wind+.13*cycle(2.4))
    # A gust arrives at one side of the canopy first. Leaves rustle in short flurries.
    for at in [3.1,14.4,25.9,39.7,47.1,59,71,81,91,99,114,120,133,145]:
        a=un(.72,1.3);side=rng.choice([-1,1]);d=un(4,10)
        for k in range(4):
            p=side*(.81-.52*k)
            start=at+k*un(.35,.68)
            t=axis(d*un(.7,1.2));g=bell(np.pi*t/t[-1])**1.65
            x=noise(len(t),[65,-85,196,-14,360,0,950,-9,2450,-17,6100,-27,12300,-54,20300,-89])
            place(.185*a*x*g*(1+.29*wobble(t,3)),start,p)
            x=noise(len(t),[370,-81,1220,-9,2940,0,5600,-3,10900,-13,19100,-58])
            place(.066*a*x*g*(1+.52*wobble(t,5)+.33*wobble(t,28)),start,p)
            for i in range(78):
                ts=axis(un(.016,.109))
                rustle=norm(len(ts));rustle=np.diff(rustle,prepend=0)
                rustle=np.convolve(rustle,[.24,.6,.87,.61,.21],mode='same')
                offset=un(.05,.95)
                place(un(.016,.084)*a*rustle*bell(np.pi*ts/ts[-1])**1.7*bell(np.pi*offset),start+offset*t[-1],p+un(-.09,.09))
    show('canopy')
def insects():
    # diffused calls of cicadas and distant, overlapping stridulation
    for p,f in [(-.74,3720),(.62,4550),(.23,5730),(-.28,6800)]:
        for i in range(32):
            d=un(4,13);t=axis(d);at=un(0,D)
            c=f*un(.967,1.05)
            phase=np.cumsum(un(43,96)*(1+.115*wobble(t,1.38)))*tau/F
            env=(.69+.31*sin(phase))*(.8+.65*wobble(t,2))*bell(np.pi*t/d)**1.35
            place(env*band(len(t),c,un(.07,.17))*un(.015,.044),at,p+un(-.15,.15))
    # cricket groups with a different rhythm on each bank
    for p,base,gap,number in [(-.71,4090,.53,4),(.57,5170,.78,3),(.77,3140,.38,5),(-.34,6320,1.1,6)]:
        at=un(.1,2.1)
        while at<D:
            v=un(.058,.178)*(4200/base)**.46
            for j in range(rng.integers(3,10)):
                freq=base*un(.988,1.014)
                for k in range(number):
                    t=axis(un(.014,.025))
                    x=sin(tau*freq*(t+.018*t*t/t[-1])+.11*norm(len(t)))
                    place(x*v*bell(np.pi*t/t[-1])**1.25*un(.62,1.14),at+k*.031,p,.18)
                at+=gap*un(.83,1.14)
            at+=un(2,7)
    show('insects')
def croak(at,p,base,d,amp,rate):
    # Pulses excite two throat resonances, with a slow downward pitch bend.
    t=axis(d);q=t/d
    f=base*(1+.14*bell(np.pi*q)-.17*q+.026*wobble(t,59))
    pulse=tau*rate*np.cumsum(1+.12*wobble(t,14)-.16*q)/F
    phi=tau*np.cumsum(f)/F+.16*sin(pulse)
    gate=(.16+.84*(.5+.5*sin(pulse))**1.75)*edge(t,.024,.094)
    x=sum(a*sin(k*phi+.45*k) for k,a in enumerate([0,.31,.78,.62,.22,.33,.15,.06]))
    x+=.19*band(len(t),base*3.4,.94)
    place(x*amp*gate,at,p,.34)
def frogs():
    for at in [1.01,8.7,18.3,25.9,36,49,58.4,64.9,72.7,87,95,108,116,122.4,139,145]:
        base=un(173,216)
        for k in range(rng.integers(2,5)):
            croak(at,-.42,base*un(.94,1.06),un(.22,.41),un(.46,.79),un(28,38))
            at+=un(.46,.96)
        if un()<.82:
            for k in range(rng.integers(2,4)):
                croak(at,.72,un(256,308),un(.17,.28),un(.24,.51),un(39,51))
                at+=un(.37,.52)
    # higher-pitched two-syllable tree frogs
    for p,base in [(.41,1210),(-.83,1550)]:
        at=un(2,7)
        while at<D:
            v=un(.18,.39)
            for k in range(rng.integers(2,6)):
                b=base*un(.98,1.02)
                for off,d,f in [(0,.082,b*.83),(.128,.134,b*1.11)]:
                    t=axis(d);q=t/d
                    z=tau*np.cumsum(f*(1+.08*sin(q*np.pi)-q*.094+.005*wobble(t,80)))/F
                    x=(sin(z)+.32*sin(z*2)+.18*sin(z*3))*(.8+.2*sin(tau*47*t))
                    place(x*bell(np.pi*q)**.66*v,at+off,p,.41)
                at+=un(.75,1.34)
            at+=un(6,14)
    show('frogs')
def birdnote(at,p,d,hz,shape,v,rich=.22,trill=0,wet=.38):
    t=axis(d);q=t/d
    freq=hz*contour(q,shape)*(1+.006*wobble(t,63)+.012*sin(tau*un(16,25)*t)*q+trill*.041*sin(t*113))
    phi=tau*np.cumsum(freq)/F
    x=sin(phi)+rich*(.73*sin(2*phi+.34)+.41*sin(3*phi+.67)+.15*sin(4*phi))
    # breath, flutter and a secondary, slightly detuned voice
    x+=.075*band(len(t),hz,.68)+.088*sin(1.014*phi+sin(t*39))
    x*=edge(t,min(.028,.3*d),.42*d)*(.92+.125*wobble(t,28))*(1-trill*(.5-.5*sin(t*113)))
    place(x*v,at,p,wet)
def birds():
    def phrase(at,p,hz,v):
        # swoop, two rising whistles, a fluttering terminal flourish
        speed=un(.85,1.1)
        for offset,d,shape,a,r in [
            (0,.149,[0,1.43,.2,1.22,.81,.82,1,.85],.76,0),
            (.21,.096,[0,.86,.54,1.03,1,1.19],.62,0),
            (.393,.266,[0,.89,.54,1.23,.84,1.25,1,1.14],1,0),
            (.694,.36,[0,1.18,.32,1.02,.58,1.08,1,.74],.79,.67)]:
            birdnote(at+offset*speed,p,d*speed,hz*un(.975,1.021),shape,a*v,.24,r)
    for at in [.52,13.3,31.9,48,62.2,74.9,94.7,103,127.5,141.9]:
        phrase(at,-.58,un(2040,2360),un(.42,.64))
        if un()<.76:phrase(at+un(1.68,2.88),.66,un(2380,2800),un(.18,.34))
    # distant fluted, lower-pitched canopy birds
    for at in [5,23,42.2,54.1,68,85,100,116,133]:
        p=un(.22,.72);v=un(.38,.57)
        f=un(775,1070)
        for j in range(rng.integers(2,4)):
            birdnote(at,p,.31,f,[0,.71,.22,.81,.67,1,1,1.01],v,.48,0,.58)
            birdnote(at+.38,p,.46,f,[0,1.07,.26,1.14,.65,1.09,1,.76],v*.9,.38,0,.58)
            at+=un(1.27,1.75);f*=un(.96,1.03);v*=.84
    # a layer of smaller, scattered canopy voices, always varying
    for i in range(68):
        at=un(0,D);p=un(-.94,.94);b=un(2550,4090);v=un(.097,.284)
        n=rng.integers(3,10)
        for j in range(n):
            d=un(.047,.132)
            birdnote(at,p,d,b*un(.93,1.06),[0,1.11,.26,1.19,.87,.79,1,.76],v*un(.68,1.21),.14,0,.51)
            at+=d+un(.023,.123)
    # brief far-off rasping flock with two partly independent voices
    for at in [10.6,38.2,70.5,111.1,137]:
        for i in range(rng.integers(2,5)):
            t=axis(un(.22,.43));q=t/t[-1]
            f=un(610,808)*(.79+.32*sin(q*np.pi)+.047*wobble(t,94))
            z=tau*np.cumsum(f)/F
            y=sum(sin(k*z)*a for k,a in enumerate([0,.3,.7,.62,.45,.21]))
            y+=.38*sin(2.18*z)+.27*band(len(t),1800,.9)
            place(y*bell(np.pi*q)**1.4*un(.12,.22),at,-.72+.25*i,.63)
            at+=un(.33,.64)
    show('birds')
def save(name):
    assert np.isfinite(dry).all()
    show('reflections')
    dry[:]-=dry.mean(axis=0,dtype='d')
    dry.tofile(folder/(name+'.f32'))
if 'river' in sys.argv:
    init(4285)
    brook()
    canopy()
    track(insects,4.0)
    track(frogs,4.3)
    track(birds,3.4)
    environment(False)
    save('river')
def surge():
    tide=.25*cycle(.125)+.085*cycle(.53)
    bed([15,-86,32,-32,61,-3,88,0,139,-4,235,-18,477,-46,1070,-86],.31,.39,1+tide)
    bed([32,-84,88,-22,145,-8,232,0,310,-3,475,-9,780,-20,1840,-52,3300,-85],.205,.61,1+tide+.12*cycle(1.7))
    bed([92,-87,202,-35,365,-11,530,-1,760,-3,1310,-9,2580,-24,4430,-47,9100,-78],.096,.85,.85+tide+.12*cycle(3.1))
    bed([360,-94,840,-14,1490,0,2510,-4,4620,-14,7650,-32,14800,-76],.036,.86,1+tide+.19*cycle(.7)+.09*cycle(6))
    # small breakers heard below the surface; the wash blooms then boils away
    at=-.7
    while at<D:
        p=un(-.65,.65);power=un(.62,1.42)
        for k in range(3):
            t=axis(un(3.2,6.8));q=t/t[-1]
            x=noise(len(t),[38,-73,86,-7,157,0,320,-4,515,-10,870,-15,1620,-26,3040,-55,6090,-84])
            env=bell(np.pi*q**.6)**1.85*(1+.25*wobble(t,3.8))
            place(x*env*.122*power,at+k*.52,p*(1-k))
        for k in range(203):
            prog=un(0,1)
            pop(at+1+prog*2.7,p+un(-.25,.25),un(630,3200),un(.037,.135)*power*(1-.67*prog),un(.0018,.0087),un(.02,.23))
        at+=un(6.6,11.8)
    show('surf')
def bubbles():
    # near and far plumes of aeration
    for i in range(166):
        at=un(0,D);p=un(-.71,.71);d=un(.5,2.1)
        hz=np.exp(un(np.log(275),np.log(1210)));v=un(.135,.47)*(525/hz)**.26
        for j in range(rng.integers(8,28)):
            q=un(0,1);f=hz*un(.74,1.39)*(1+.63*q)
            pop(at+d*q,p+.17*q,f,v*un(.5,1.12)*(1-.35*q),un(.007,.032),un(.11,.38),.19)
    for i in range(4400):
        pop(un(0,D),un(-.9,.9),un(600,2650),un(.04,.17),un(.003,.011),un(.1,.26))
    for at in [1.1,10.6,18.1,24.3,36.4,48.1,62,70,83.5,97,105.5,113,119,135,145]:
        p=un(-.63,.65)
        for i in range(rng.integers(4,8)):
            f=un(242,628)*(1+i*.086)
            pop(at,p+.035*i,f,un(.37,.73),un(.022,.048),un(.21,.41),.33)
            at+=un(.068,.27)
    show('bubbles')
def reef_life():
    # fine snapping, stony ticks, distant fish knocks
    for i in range(3800):
        t=axis(un(.003,.013));a=un(.012,.091)
        x=norm(len(t));x=np.convolve(x,[.21,.56,.58,.21,-.19,-.46,-.21],mode='same')
        place(x*a*exp(-t*543)*edge(t,.00016,.0018),un(0,D),un(-.91,.91),.22)
    for k in range(52):
        at=un(0,D);p=un(-.83,.83)
        for i in range(rng.integers(2,7)):
            t=axis(un(.02,.061));f=un(960,3620)
            x=sin(tau*f*t)+.47*sin(tau*f*1.72*t)+.38*norm(len(t))
            place(x*un(.068,.22)*edge(t,.0007,.009)*exp(-t*129),at,p,.31)
            at+=un(.024,.27)
    for k in range(25):
        at=un(0,D);p=un(-.77,.77);f=un(131,248)
        for i in range(rng.integers(3,10)):
            t=axis(.119)
            z=tau*f*un(.92,1.08)*t*(1-1.42*t)
            x=(sin(z)+.68*sin(2*z)+.27*sin(3*z))*edge(t,.006,.034)*exp(-t*30)
            place(x*un(.17,.43),at,p,.39)
            at+=un(.074,.175)
    show('reef life')
def voice(at,p,d,path,amp,whale=True):
    t=axis(d);q=t/t[-1]
    if whale:
        wob=.008*sin(tau*un(3,5)*t+.8*sin(11*t))+.012*wobble(t,11)+.004*wobble(t,45)
        phi=tau*np.cumsum(contour(q,path)*(1+wob))/F
        x=np.zeros_like(t)
        for k,v in enumerate([0,.66,.97,.55,.31,.23,.146,.114,.075,.05,.024,.009]):
            if not k: continue
            # formants move from lower to upper harmonics then back
            x+=v*sin(k*phi+un(0,tau)+.21*sin(k*5*t))*(.73+.24*sin(tau*q+.69*k)+.095*wobble(t,9))
        x+=.087*band(len(t),590,.97)+.14*sin(2.027*phi)
        env=bell(np.pi*q)**.91*(.88+.12*wobble(t,6))
        place(x*env*amp*1.22,at,p,.65)
        place(.15*x*env*amp,at+.41,-p*.8,.51)
    else:
        f=contour(q,path)*(1+.003*wobble(t,81)+.004*sin(137*t))
        phi=tau*np.cumsum(f)/F
        x=(sin(phi)+.124*sin(2*phi)+.045*sin(3*phi)+.059*band(len(t),3200,.9))
        x*=bell(np.pi*q)**.88*(.85+.22*wobble(t,15))
        place(x*amp,at,p,.52)
        place(x*amp*.21,at+.172,-p,.36)
def cetaceans():
    # Two whale passages over the full 150 s, followed by a distant reply.
    for at,p,tune,v in [(3.2,-.44,1,.41),(79.8,.51,.84,.38)]:
        def sing(offset,d,notes,gain,pan):
            path=np.array(notes,dtype=float);path[1::2]*=tune
            voice(at+offset,pan,d,path,v*gain)
        sing(0,4.85,[0,132,.12,166,.38,246,.58,252,.86,201,1,132],1,p)
        sing(5.4,3.61,[0,181,.21,159,.6,124,.74,139,1,80],.83,p*.72)
        sing(10.7,3.33,[0,236,.31,322,.54,304,.78,217,1,165],.5,-p)
    for at,p in [(51,.63),(126,-.67)]:
        voice(at,p,4.7,[0,83,.19,115,.45,186,.81,161,1,118],.273)
    show('whales')
    # Dolphin whistles with fast click trains and a quieter answering animal.
    for at,p in [(18.9,.62),(64.8,-.52),(111,.7),(139.2,-.36)]:
        f=un(.83,1.09)
        def whistle(offset,d,path,gain,pan):
            z=np.array(path,dtype=float);z[1::2]*=f
            voice(at+offset,pan,d,z,gain,False)
        whistle(.53,.69,[0,1880,.24,2240,.57,3720,.73,3960,.9,3310,1,2900],.184,p)
        whistle(1.46,.45,[0,3620,.37,3100,.67,2520,1,3120],.125,p*.63)
        whistle(2.74,.81,[0,2450,.23,3810,.5,3010,.72,3070,1,2070],.115,-p*.81)
        if at<100:whistle(4.3,.52,[0,1890,.19,2600,.51,3050,.68,2830,1,3890],.141,p*.19)
        for start,side in [(at,p),(at+2.03,-p*.8),(at+4.9,p*.24)]:
            cur=start
            for j in range(36):
                t=axis(.008)
                x=sin(t*tau*un(3250,5610)*(1-41*t))+.42*norm(len(t))
                place(x*un(.106,.21)*edge(t,.00021,.002)*exp(-t*930),cur,side,.52)
                cur+=un(.8,1.2)*(.009+.062*exp(-j*.112))
    show('dolphins')
if 'reef' in sys.argv:
    init(10023)
    surge()
    track(bubbles,1.3)
    track(reef_life,3.5)
    cetaceans()
    environment(True)
    save('reef')
