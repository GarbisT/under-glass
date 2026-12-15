#pragma once
namespace glass {
// Tapered, antialiased line with round end caps, for legs, antennae and filament wings.
inline void World::stroke(float x,float y,float a,float b,float w,float end,V color,float opacity){
 float margin=max(w,end)*n+1;
 x*=n;y*=n;a*=n;b*=n;
 int x0=max(0,(int)(min(x,a)-margin)),x1=min(n,(int)(max(x,a)+margin+1));
 int y0=max(0,(int)(min(y,b)-margin)),y1=min(n,(int)(max(y,b)+margin+1));
 float u=a-x,v=b-y,inv=1/(u*u+v*v+.00001f);
 for(int j=y0;j<y1;j++)for(int i=x0;i<x1;i++){
  float X=i+.5f-x,Y=j+.5f-y,h=sat((X*u+Y*v)*inv);
  float mask=sat(n*(w+(end-w)*h)+.5f-sqrtf(sq(X-u*h)+sq(Y-v*h)));
  auto &d=out[j*n+i];if(mask>0&&d.a>244)d.set(lerp(d.rgb(),color,mask*opacity));
 }
}
inline void World::grove(){
 const float inv=1.f/n;
 // The white water and the clear pool have different surface velocities.
 // Two offset flow phases crossfade so the current never reverses.
 for(int j=int(.533f*n);j<.924f*n;j++){
  float y=j*inv;
  bool fall=y<.651f;
  float u=smooth((y-.646f)*13);
  float center=.568f+.025f*sinf((y-.541f)*61)-.059f*u;
  float radius=.05f+.066f*smooth((y-.54f)*17)+.097f*u;
  if(!fall){center=.52f;radius=.176f+.08f*smooth((y-.672f)*13);}
  float a=frac(t*(fall?2.45f:1.04f)),b=frac(a+.5f),mix=.5f+.5f*cosf(tau*a);
  float l=.0018f*sinf(333*y-4*t)+.00125f*sinf(558*y+3*t);
  for(int i=(center-radius)*n;i<(center+radius)*n;i++){
   float x=i*inv;
   float w=sat((radius-fabsf(x-center))*44)*sat((y-.533f)*128)*sat((.924f-y)*50);
   if(sq(x-.498f)+sq(y-.462f)>.216f)continue;
   auto &p=out[j*n+i];V c=p.rgb();
   if(fall)w*=sat((c.z-c.x+10)*.062f)*sat((c.z-32)*.016f);
   else {
    w*=sat((x-.34f+smooth((y-.79f)*65)*.094f)*42)*sat((.68f+.137f*smooth((y-.72f)*16)-x)*47);
    if(y<.724f && x>.58f)w*=1-sat((65-c.z)*.048f);
   }
   if(w<.001f)continue;
   float waves=sinf(155*x+264*y-5.31f*t)+.72f*cosf(108*x-348*y+4.16f*t);
   float dx=fall?.0011f*waves:l+.0018f*waves;
   float dy=fall?.00096f*waves:.00132f*waves;
   float speed=fall?.016f:.0085f;
   float X=i+dx*n,Y=j+dy*n;
   V s=lerp(sample(X,Y-n*speed*(a-.5f)),sample(X,Y-n*speed*(b-.5f)),mix);
   float spec=sq(sat((waves-.6f)*1.13f))*sat((s.x-73)*.011f);
   p.set(lerp(c,s*(1+.064f*waves)+V{65,61,49}*spec,w*.88f));
  }
 }
 for(int k=0;k<3;k++)streamFish(k);
 // Fine spray at the ledges and foam fragments drifting towards the lens.
 for(int k=0;k<115;k++){
  float r=rnd(k+9),s=frac(t*(1.6f+1.5f*r)+rnd(k+33)),h=k%3;
  float x=.566f+(rnd(299+k)-.5f)*(.074f+.025f*h)+.021f*s*(r-.5f);
  float y=.554f+.033f*h+.006f*r-.062f*r*s*(1-s);
  glow(x,y,.0028f,.0038f,{182,220,224},.54f*(1-s));
 }
 for(int k=0;k<85;k++){
  float r=rnd(k+329),s=frac(t*(.14f+r*.126f)+rnd(k+31));
  float x=.551f-.073f*s+(.119f+.211f*s)*(r-.5f)+.014f*sinf(13*s+k);
  float y=.642f+.253f*s;
  glow(x,y,.003f+.005f*s,.0015f+.002f*s,{216,230,202},.43f*sq(sinf(18*s+k))*sinf(3.14f*s));
 }
 plants.render(base,out,n,t,breeze,[&]{bird(0);bird(1);});
 // Gnats entering the light cone.
 for(int i=0;i<38;i++){
  float s=.58f*t+21*rnd(32+i),y=.24f+.35f*rnd(i)+.026f*cosf(2.33f*s)+.007f*sinf(7*s);
  float x=.47f+.25f*rnd(121+i)+.042f*sinf(1.7f*s)+.009f*sinf(9*s);
  float light=plants.sun(x,y);
  glow(x,y,.0021f,.0026f,{255,246,177},light*(.55f+.49f*cosf(6*s)));
 }
 if(age<2.1f){
  for(int j=0;j<3;j++){
   float s=(age-j*.17f)/2;if(s<0||s>1)continue;
   for(int i=0;i<126;i++){
    float a=tau*i/126,x=clamp(tx,.425f,.585f)+.106f*sqrtf(s)*cosf(a);
    float y=clamp(ty,.717f,.805f)+.027f*sqrtf(s)*sinf(a)+s*.041f;
    glow(x,y,.004f,.0017f,{201,220,209},.56f*sq(1-s)*sq(sinf(a+.27f)));
   }
  }
 }
 insect(1);insect(2);treeFrog();insect(0);
}
inline void World::treeFrog(){
 if(skinSize<1)return;
 float w=.151f,ox=.126f,oy=.591f;
 float breath=.5f+.32f*sinf(5.1f*t)+.16f*cosf(8.7f*t);
 float call=sq(sat(1.3f*sinf(1.04f*t-.28f)-.36f))*sq(sat(.66f+.48f*sinf(5.1f*t)));
 // A gnat circles over the bank. Every so often the frog strikes.
 float cycle=fmodf(t+3,10.6f);
 float catchTime=age<1.6f?age:cycle;
 float lunge=sat((catchTime-1.03f)*6.8f)*sat((1.38f-catchTime)*5);
 if(catchTime<1.19f){
  float g=catchTime-1.19f;
  float x=.338f+.023f*sinf(g*7),y=.617f+.021f*sinf(9*g)+.015f*g;
  glow(x,y,.0058f,.0042f,{28,22,10},1,false);
  stroke(x,y,x-.003f,y-.006f,.0009f,.002f,{231,244,218},.82f);
 }
 if(lunge>0){
  float x=ox+.961f*w,y=oy+.457f*w;
  float X=x+(.338f-x)*lunge,Y=y+(.617f-y)*lunge;
  stroke(x,y,X,Y,.0019f,.0013f,{164,86,80});
  stroke(X,Y,X+.003f,Y-.0004f,.0026f,.0016f,{191,122,107});
 }
 float blink=max(smooth(1-fabsf(remainderf(t-1.11f,5.74f))/.178f),smooth(1-fabsf(age-.14f)/.14f));
 // Contact shadow follows the slope of the wet boulder.
 glow(.202f,.714f,.106f,.027f,{5,12,6},.88f,false);
 glow(.219f,.723f,.082f,.025f,{3,10,5},.74f,false);
 float nx=ox+w*.752f,ny=oy+w*.526f;
 float width=w*(.108f+.049f*call),height=w*(.107f+.051f*breath+.081f*call);
 for(int j=int((ny-height)*n);j<(ny+height)*n;j++)for(int i=int((nx-width)*n);i<(nx+width)*n;i++){
  float x=((i+.5f)/n-nx)/width,y=((j+.5f)/n-ny)/height;
  float d=1-x*x-y*y;if(d<0)continue;
  auto &p=out[j*n+i];p.set(lerp(p.rgb(),V{194,177,128}*(.58f+.27f*sqrtf(d)+.21f*x-.13f*y),sat(d*8)));
 }
 // Detailed natural skin over the throat, with a nictitating membrane.
 for(int j=n*oy;j<n*(oy+w);j++)for(int i=n*ox;i<n*(ox+w);i++){
  float x=((i+.5f)/n-ox)/w,y=((j+.5f)/n-oy)/w-.186f*(x-.5f);
  int a=int(x*skinSize),b=int(y*skinSize);
  if(a<0||a>=skinSize||b<0||b>=skinSize)continue;
  auto s=skin[b*skinSize+a];if(!s.a)continue;
  float alpha=s.a/255.f;
  V c=s.rgb()*(.99f-.247f*y)*(.35f+.65f*plants.shade(float(i)/n,float(j)/n));
  float eye=sq((x-.79f)/.063f)+sq((y-.303f)/.065f);
  if(eye<1&&y<.238f+.131f*blink)c=lerp(c,V{115,145,44}*(1-.39f*eye),.94f);
  auto &p=out[j*n+i];p.set(p.rgb()*(1-alpha)+c);
 }
}
inline void World::insect(int k){
 if(k==2){
  // A skimmer hovers, darts and returns to a different patch of water.
  float a=t*.98f,b=t*.69f;
  float x=.52f+.113f*tanhf(4*sinf(b))+.036f*sinf(1.7f*t);
  float y=.606f+.027f*tanhf(3*cosf(a))+.008f*sinf(4*t);
  float sign=tanhf(8*cosf(b)),wing=cosf(68*t);
  stroke(x-.043f*sign,y-.005f,x,y,.0013f,.0026f,{12,32,31});
  stroke(x-.041f*sign,y-.006f,x,y-.001f,.00065f,.0013f,{62,205,204});
  for(int s:{-1,1})for(int d:{-1,1}){
   float p=x+.028f*s+.011f*d,q=y+(.017f+.005f*d)*wing-.012f;
   stroke(x,y,p,q,.0014f,.0029f,{217,243,235},.49f);
   stroke(x,y,p,q,.0006f,.0003f,{85,90,82},.7f);
  }
  stroke(x,y,x+.004f*sign,y,.003f,.002f,{12,24,16});return;
 }
 float a=.64f*t+3.48f*k+.26f*sinf(1.13f*t+k);
 float x=.491f+.212f*sinf(a)+.045f*sinf(3.21f*a+.39f);
 float y=.416f+.119f*cosf(1.82f*a+.71f)+.037f*sinf(5*a)-.074f*k;
 float f=smooth(age*1.35f)*smooth((4.8f-age)*.52f);
 if(!k&&age<4.8f){
  x+=f*(clamp(tx,.25f,.75f)+.063f*sinf(2.4f*t)-x);
  y+=f*(clamp(ty,.225f,.61f)+.035f*cosf(3*t)-y);
 }
 float wingLight=.55f+.43f*plants.shade(x,y)+.26f*plants.sun(x,y);
 float beat=t*(k?32.f:24.f)+1.08f*sinf(t*3.1f)+2*k;
 float glide=smooth((sinf(1.82f*t+k)-.45f)*2);
 float flap=.42f+.91f*sinf(beat)*(1-.82f*glide);
 float len=(k?.062f:.109f)*(.91f+.19f*cosf(1.3f*a));
 float pitch=.46f+.22f*sinf(4*a),bank=.91f*tanhf(3*cosf(a))+.21f*sinf(3.1f*a);
 y+=.005f*sinf(beat-.8f)*(1-glide);
 int radius=int(n*len*.8f)+2,left=n*x-radius,top=n*y-radius;
 stride=radius*4;fill_n(z.data(),stride*stride,-10000.f);
 float cs=cosf(bank),sn=sinf(bank);
 auto project=[&](float u,float v,float h,V c){
  float Y=v*cosf(pitch)-h*sinf(pitch);
  return Point{{2*(n*(x+len*(cs*u-sn*Y))-left)-.5f,2*(n*(y+len*(sn*u+cs*Y))-top)-.5f,h*cosf(pitch)+v*sinf(pitch)},c};
 };
 for(int side:{-1,1}){
  float theta=flap+side*.22f*sinf(3*a);
  for(int fore=0;fore<2;fore++){
   net(29,20,[&](float u,float v){
    float angle=theta+.19f*(v-.5f)+.06f*u*sinf(beat);
    float span=(fore?.49f:.346f)*u;
    float width=(fore?.331f:.295f)*powf(sat(sinf(3.14159f*u)),.46f)*(.91f+.25f*u);
    float along=(fore?-.225f:.14f)*u+(v-.5f)*width+(fore?-.041f:.017f)*sinf(u*3.14f);
    float h=span*sinf(angle)+.018f*fore;
    float edge=min({v,1-v,1-u});
    float vein=powf(sat(cosf(v*39+u*1.8f)),8);
    float shine=wingLight*(.55f+.4f*sq(cosf(angle+.36f*side)));
    V wing=k?V{255,150,26}:lerp(V{12,44,114},V{46,206,244},sat(.6f+v*.45f-u*.51f));
    V c=lerp(V{12,14,24},wing*(shine*(1-.36f*vein+.067f*sinf(90*u+v*11))),smooth((edge-.071f)*18));
    if(u>.861f&&u<.932f&&cosf(31*v)>.51f)c={215,219,192};
    return project(side*span*cosf(angle),along,h,c);
   });
  }
 }
 net(7,8,[&](float u,float v){float r=.024f*sinf(3.14f*v);return project(r*cosf(u*tau),.39f*v-.174f,r*sinf(u*tau)+.035f,{15,20,20});});
 resolve(left,top,radius);
 for(int sign:{-1,1}){
  float u=len*.068f*sign,v=-len*.224f;
  stroke(x+.119f*len*sn,y-.119f*len*cs,x+cs*u-sn*v,y+sn*u+cs*v,.00077f,.00034f,{14,18,14},.84f);
 }
}
inline void World::sandCrab(){
 // An alternating gait keeps one set of feet planted while the other recovers.
 float a=.48f*t-.25f+.53f*sinf(.72f*t);
 float x=.505f+.103f*sinf(a),y=.824f+.014f*sinf(a*2.7f);
 float stridePhase=x*234;
 float strideWeight=sat(fabsf(cosf(a)*(.48f+.382f*cosf(.72f*t)))*2.5f);
 float reach=age<3?smooth(age*4)*smooth((3-age)*.75f):0;
 float light=(.94f+.095f*sinf(3*a+1.5f*t))*(.34f+.66f*reefBed.shade(x,y));
 V rust={166,55,26},amber={226,87,29},pale={255,220,158},brown={69,32,28};
 // Lobed shell with randomly sized ivory flecks. All coordinates are local
 // to the shell or limb so the pattern follows every step.
 auto mottle=[](float x,float y){
  float ix=floorf(x),iy=floorf(y);
  unsigned key=(int(ix)+253)*911+(int(iy)+192)*43;
  float u=x-ix-.28f-.44f*rnd(key),v=y-iy-.28f-.44f*rnd(key+1);
  float r=.041f+.19f*sq(rnd(key+2));
  return smooth((r*r-u*u-v*v)*67+.055f);
 };
 auto joint=[&](float a,float b,float c,float d,float w,float e,V col){
  float A=a*n,B=b*n,dx=(c-a)*n,dy=(d-b)*n;
  float inv=1/(dx*dx+dy*dy+.0001f),pad=n*max(w,e)+1;
  int i0=int(A+min(0.f,dx)-pad),i1=int(A+max(0.f,dx)+pad);
  int j0=int(B+min(0.f,dy)-pad),j1=int(B+max(0.f,dy)+pad);
  for(int j=j0;j<=j1;j++)for(int i=i0;i<=i1;i++){
   float X=i+.5f-A,Y=j+.5f-B;
   float u=sat((X*dx+Y*dy)*inv);
   float r=n*(w+(e-w)*u)*(.93f+.13f*sinf(u*3.14f));
   float px=X-u*dx,py=Y-u*dy,dist=sqrtf(px*px+py*py);
   float alpha=sat(r+.51f-dist);if(!alpha)continue;
   float nx=px/r,ny=py/r,nz=sqrtf(sat(1-sq(dist/r)));
   float shine=sq(sq(sq(sat(.84f*nz-.5f*ny-.21f*nx))));
   float speck=mottle(4*u+nx*1.6f,ny*1.8f+u*1.5f);
   float band=smooth((u-.74f)*13)*smooth((.92f-u)*16);
   V color=lerp(col,pale,.28f*band+.63f*speck);
   float diffuse=sat(.51f+.45f*nz-.47f*ny-.17f*nx);
   color=lerp(brown,color,.24f+.76f*diffuse)*light+V{80,90,90}*shine+V{17,31,44}*(1-nz);
   auto &p=out[j*n+i];p.set(lerp(p.rgb(),color,alpha));
  }
 };
 glow(x,y+.025f,.099f,.023f,{29,47,63},.66f,false);
 glow(x,y+.016f,.057f,.014f,{21,23,38},.81f,false);
 for(int sign:{-1,1}){
  for(int j=0;j<4;j++){
   float step=stridePhase+j*3.14f+sign*1.57f,lift=sat(cosf(step))*strideWeight;
   float dx=-.006f*sinf(step)*strideWeight;
   float knee=x+sign*(.061f-.004f*j)+dx*.48f,Y=y-.018f+.007f*j-lift*.004f;
   float foot=x+sign*(.078f-.008f*j)+dx,fy=y+.012f+.006f*j-lift*.012f;
   joint(x+.016f*sign,y+.005f,knee,Y,.0054f,.0041f,rust);
   float ankle=knee+(foot-knee)*.72f+sign*.003f,ay=Y+(fy-Y)*.61f;
   joint(knee,Y,ankle,ay,.0039f,.0028f,amber);
   joint(ankle,ay,foot,fy,.0028f,.00065f,pale);
   glow(foot,fy+.002f,.011f,.004f,{44,35,34},.49f*(1-lift),false);
  }
 }
 // The carapace is a shallow textured dome, shaded from the surface above.
 float r=.037f,h=.0225f;
 for(int j=(y-h*1.13f)*n;j<(y+h*1.13f)*n;j++)for(int i=(x-r*1.12f)*n;i<(x+r*1.12f)*n;i++){
  float u=((i+.5f)/n-x)/r,v=((j+.5f)/n-y)/h;
  float a=fabsf(u),b=v-.079f*sq(u);
  float edge=.039f*sinf(31*a-4*b)*sat(-b*1.8f)+.039f*cosf(b*23)*smooth((a-.67f)*6);
  float d=1-sq(u*(1+.12f*b))-sq(b)+edge;if(d<-.08f)continue;
  float z=sqrtf(sat(d));
  float seam=1/(1+sq(43*(a-.29f-.21f*v-.109f*sinf(4*v))));
  float ridge=1/(1+sq(36*(v-.27f+.28f*sq(u))));
  float mottled=.45f*sinf(9*a+3*b)+.37f*cosf(13*b-16*a)+.24f*sinf(23*a+7*b);
  float dots=mottle(u*7.7f,v*5.2f)+.42f*mottle(u*15.3f,v*9.7f);
  float rough=rnd(int((24+u)*35)*127+int((v+3)*21))-.5f;
  float fall=sat(.16f+.64f*z-.5f*v-.13f*u+.056f*rough);
  V base=lerp(V{140,42,18},V{248,107,39},sat(.63f+.55f*mottled-.26f*v));
  base=lerp(base,V{255,226,169},sat(.67f*dots+.27f*ridge+.13f*rough));
  V color=lerp(brown,base,fall)*light*(1-.23f*seam);
  float glint=sat(.82f*z-.47f*v-.199f*u+.052f*rough);
  color=color+V{78,91,92}*(sq(sq(sq(sq(glint)))))+V{30,56,69}*sq(1-z);
  auto &p=out[j*n+i];p.set(lerp(p.rgb(),color,sat(d*r*n*.43f+.41f)));
 }
 for(int s:{-1,1}){
  joint(x+.012f*s,y+.002f,x+.004f*s,y+.004f+.0014f*sinf(8*t+s),.0042f,.0033f,rust);
  joint(x+.002f*s,y-.005f,x+.011f*s,y-.018f-.003f*cosf(6*t+s),.00068f,.00027f,pale);
 }
 for(int s:{-1,1}){
  float eye=x+s*.016f;
  joint(eye,y-.006f,eye+s*.003f,y-.016f,.0037f,.0028f,amber);
  stroke(eye+s*.003f,y-.016f,eye+s*.004f,y-.017f,.0035f,.0036f,{27,17,14});
  glow(eye+s*.004f,y-.018f,.0026f,.0026f,{251,239,199},1.6f);
  float p=.5f+.5f*sinf(2.8f*t+s*1.57f),pick=sq(p)*(1-strideWeight*.69f);
  float claw=x+s*(.042f-.018f*pick+.006f*reach),Y=y+.009f-.01f*pick-.019f*reach;
  joint(x+.018f*s,y+.008f,x+.042f*s,y+.015f,.005f,.006f,rust);
  joint(x+.042f*s,y+.015f,claw,Y,.006f,.0095f,amber);
  joint(claw,Y,claw-.008f*s,Y-.003f,.0107f,.0077f,amber);
  joint(claw-.008f*s,Y-.006f,claw-.018f*s,Y-.011f-.005f*p,.0043f,.0009f,pale);
  joint(claw-.008f*s,Y+.001f,claw-.019f*s,Y-.008f+.004f*p,.0046f,.001f,amber);
 }
}
}
