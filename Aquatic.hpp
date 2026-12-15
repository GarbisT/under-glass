#pragma once
namespace glass {
inline void World::jelly(int k){
 // Offsetting the bell pulse from the follow-through of the arms gives each
 // animal a short propulsion stroke followed by a longer drift.
 float a=t*(k?.242f:.193f)+k*2.35f;
 float phase=t*(k?4.07f:3.37f)+k*2.1f+.24f*sinf(a*3);
 float contraction=sq(.5f+.5f*cosf(phase));
 float x=(k?.681f:.358f)+.091f*sinf(a)+.022f*sinf(a*2.7f);
 float y=(k?.327f+.063f*sinf(1.41f*a+.31f):.355f-.068f*cosf(1.41f*a-.16f))-.012f*sinf(phase+.15f);
 float size=(k?.047f:.061f)*(1+.058f*cosf(a*2.1f));
 float radius=size*(1-.216f*contraction);
 float height=size*(.739f+.254f*contraction);
 float drag=reefBed.flow(x*1254,y*1254,.8f,.3f);
 float angle=-.067f*drag+.36f*cosf(a)+.112f*sinf(2.4f*a)+.049f*sinf(phase);
 float co=cosf(angle),si=sinf(angle);
 V pearl=k?V{158,247,254}:V{251,193,248};
 V ink=k?V{64,201,245}:V{158,106,237};
 V white=k?V{220,255,255}:V{255,240,255};
 float tilt=.184f+.054f*cosf(2.42f*a);
 auto coord=[&](float u,float v){return V{x+u*co-v*si,y+u*si+v*co,0};};
 // Long marginal filaments and four ruffled oral arms. A pulse propagates
 // along each strand at a different speed and the free ends follow the flow.
 for(int i=0;i<20;i++){
  bool arm=i>=16;
  float theta=i*(arm?1.5707963f:.392699f)+a*.43f;
  float root=cosf(theta)*(arm?.278f:.875f);
  float length=size*(arm?1.48f+.51f*rnd(i):1.66f+1.01f*rnd(i+5*k));
  float prev=0;V p{};
  int steps=arm?32:clamp(int(1.75f*n*length),32,240);
  for(int j=0;j<=steps;j++){
   float h=float(j)/steps;
   float wave=phase-5*h-.4f*sinf(theta);
   float swing=.135f*h*drag+.173f*sinf(2.13f*t-6*h+theta)+.208f*cosf(1.29f*t-3*h);
   float xx=root*size*(1-.202f*sq(.5f+.5f*cosf(wave)))*(1-.32f*h)
      +size*h*(swing+.28f*sinf(.93f*t-2*h)+.23f*sinf(theta))+.31f*angle*length*h*h;
   float yy=length*h*(1-.07f*cosf(wave)*h)+radius*tilt*sinf(theta)*(1-h)-.05f*size;
   float width=size*(arm?.099f:.012f)*(1-.76f*h);
   if(arm){
    float fold=32*h+theta-1.42f*t;
    width*=1+.43f*sinf(fold);
    xx+=size*(.099f*sinf(11*h+theta-phase*.42f)+.041f*sinf(fold));
   }
   V q=coord(xx,yy);
   if(j){
    float power=(arm?.37f:.24f)*(1-.62f*h)*(.87f+.13f*sinf(theta));
    V c=lerp(ink,white,.58f+.36f*cosf(h*31+theta-.86f*t));
    stroke(p.x,p.y,q.x,q.y,prev,width,c,power);
    if(arm)stroke(p.x,p.y,q.x,q.y,prev*.23f,width*.23f,white,.26f*(1-h));
   }
   p=q;prev=width;
  }
 }
 // The projected hemispherical bell has a translucent interior, refractive
 // edge, fine radial canals, scalloped lip and four internal horseshoes.
 V center=coord(0,-height*.42f);
 glow(center.x,center.y,radius*1.72f,height*1.59f,ink,.18f);
 int pad=int(1.49f*size*n+3),ix=x*n,iy=y*n;
 float unit=1.f/n;
 for(int j=iy-pad;j<=iy+pad;j++)for(int i=ix-pad;i<=ix+pad;i++){
  float X=(i+.5f)*unit-x,Y=(j+.5f)*unit-y;
  float u=(co*X+si*Y)/radius,v=(-si*X+co*Y)/height;
  if(fabsf(u)>1.08f||v> .48f)continue;
  float z=sqrtf(sat(1-u*u));
  float az=atan2f(z,u)+.148f*a;
  float lip=tilt*z*radius/height+.026f*sinf(16*az)+.014f*sinf(32*az);
  float dist=1-u*u-sq(min(v,0.f));
  float aa=1/(n*radius);
  float cover=sat(.5f+.48f*dist/aa)*sat(.5f+(lip-v)*height*n);
  if(cover<=0)continue;
  auto &d=out[j*n+i];
  float nz=sqrtf(sat(dist));
  float phi=atan2f(nz,u)+.148f*a;
  float rim=1/(1+sq((lip-v)/(.033f+.4f*aa)));
  float back=1/(1+sq((v+tilt*z*radius/height)/.038f));
  float radial=sq(sq(sq(.5f+.5f*cosf(16*phi))))*sat(1.23f+v);
  float glint=sat(.53f*nz-.78f*v-.356f*u);
  glint=sq(sq(sq(sq(glint))));
  float edge=sq(1-nz);
  float inner=0;
  for(int m=0;m<4;m++){
   float h=m*tau*.25f+.54f*a;
   float px=(u-.221f*cosf(h))/.16f,py=(v+.28f-.107f*sinf(h))/.118f;
   inner=max(inner,1/(1+sq((px*px+py*py-1)*2.1f)));
  }
  float alpha=.186f+.39f*edge+.181f*radial+.136f*inner+.16f*back;
  V tint=lerp(ink,pearl,sat(.63f-.54f*v+.4f*edge));
  V c=lerp(d.rgb(),tint,alpha)+white*(.308f*glint+.16f*radial+.214f*inner+.425f*edge);
  c=lerp(c,white,.84f*rim);
  d.set(lerp(d.rgb(),c,cover));
 }
}
inline void World::streamFish(int k){
 // Oblique view into the pool. The school arcs around the eddy at the foot
 // of the cascade, with the smaller fish lagging behind the leader.
 float s=t*.569f-1.42f*k+.65f+.14f*sinf(t*1.35f+k)+.113f*cosf(.86f*t+3*k);
 float spook=age<2.8f?smooth(age*3.4f)*smooth((2.8f-age)*.55f):0;
 s+=spook*(.29f+.04f*k);
 float half=.132f+.012f*sinf(k*2.7f);
 float cx=.534f+half*sinf(s);
 float cy=.799f+.059f*cosf(s)+.009f*sinf(k*2.2f+.25f)+.009f*sinf(2.4f*s+1.6f*k);
 float len=(.108f-.0065f*k)*(1+.11f*cosf(s));
 float beat=(11.8f+k*.85f)*t+.8f*sinf(t*2.4f+k)+k*5+4*spook;
 float yaw=atan2f(-.103f*sinf(s)+.026f*cosf(2.4f*s+1.6f*k),half*cosf(s))+.046f*sinf(beat);
 float ca=cosf(yaw),sa=sinf(yaw);
 int r=int(n*len*.7f)+3,left=int(n*cx)-r,top=int(n*cy)-r;
 stride=r*4;fill_n(z.data(),stride*stride,-10000.f);
 V fin={221,94,34},dark={47,40,19};
 V coat=k==0?V{246,112,27}:k==1?V{143,191,173}:V{226,161,57};
 auto model=[&](float x,float v,float h,V c){
  float w=.46f-x;
  v+=.146f*w*w*sinf(beat-5.3f*w);
  float q=x*sa+v*ca;
  float X=cx+len*(x*ca-v*sa),Y=cy+len*(.655f*q-.756f*h);
  float ripple=sinf(155*X+264*Y-5.31f*t)+.72f*cosf(108*X-348*Y+4.16f*t);
  X+=.00086f*ripple;Y+=.00049f*ripple;
  V p={2*(n*X-left)-.5f,2*(n*Y-top)-.5f,.756f*q+.655f*h};
  return Point{p,c*(.996f+.092f*ripple)};
 };
 net(38,22,[&](float u,float v){
  float x=-.294f+.757f*u,a=v*tau;
  float side=cosf(a),up=sinf(a);
  float radius=(.02f+.088f*powf(sat(sinf(2.48f*u)),1.54f))*sqrtf(sat((1-u)*5.5f));
  float shine=sq(sq(sat(.69f*up+.7f*side*ca)));
  float band=sat(1-fabsf(up-.49f)*3.94f)*smooth((.83f-u)*12);
  float scale=.084f*sinf(98*u+3*cosf(a*9))*cosf(a*21);
  V c=lerp(coat,dark,.72f*band+.28f*sq(sat(up)));
  float stripe=sat(1-fabsf(up-.77f)*6)*smooth((.88f-u)*11);
  c=c*(.72f+.19f*up+scale)+V{85,94,58}*shine+V{37,32,12}*sat(up)+V{62,61,44}*stripe;
  if(u>.924f)c=c*(1-.38f*smooth((u-.924f)*14));
  return model(x,side*radius,up*radius*1.24f,c);
 });
 net(12,18,[&](float u,float v){
  float a=v*2-1;
  return model(-.271f-u*(.149f+.113f*fabsf(a)),.067f*u*sinf(beat-5.77f),a*(.025f+.123f*u),
    lerp(fin,coat,.27f+.22f*cosf(48*v))*(.96f+.2f*a));
 });
 for(int sign:{-1,1}){
  net(12,8,[&](float u,float v){
   float a=2*v-1;
   return model(.228f-.161f*u+.04f*u*a,sign*(.095f+u*(.084f+.031f*a+.02f*sinf(beat))),-.034f-.034f*u,
     lerp(fin,coat,.54f+.35f*cosf(33*v)));
  });
  net(12,8,[&](float u,float v){
   float rad=.027f*sinf(1.71f*v);
   return model(.347f+rad*cosf(tau*u),sign*(.069f+rad*sinf(tau*u)),.061f+.027f*cosf(1.71f*v),
    v<.53f?V{7,15,12}:V{224,173,81});
  });
 }
 // Resolve underneath the specular surface. Bright water hides the fish
 // while calmer transparent patches reveal the scales and the forked tail.
 glow(cx-.008f,cy+.011f,.069f,.024f,{17,36,26},.37f,false);
 for(int j=0;j<2*r;j++)for(int i=0;i<2*r;i++){
  int x=left+i,y=top+j,p=2*(j*stride+i);
  if(x<0||y<0||x>=n||y>=n)continue;
  int hits=0;V c{};
  for(int off:{0,1,stride,stride+1})if(z[p+off]>-9999){c=c+buffer[p+off].rgb();hits++;}
  if(!hits)continue;
  Pixel &d=out[y*n+x];V water=d.rgb();
  float surface=smooth((water.y-89)/122.f);
  float transmission=(.826f-.016f*k)*(1-.9f*surface);
  V body=lerp(c*(1.f/hits),V{34,78,56},.09f)+water*.046f;
  d.set(lerp(water,body,.25f*hits*transmission));
 }
}
}
