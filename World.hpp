#pragma once
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace glass {
using namespace std;
constexpr float tau=6.28318530718f;
inline float sat(float x){return min(1.f,max(0.f,x));}
inline float smooth(float x){x=sat(x);return x*x*(3-2*x);}
inline float sq(float x){return x*x;}
inline float rnd(unsigned i){i=(i^61)^(i>>16); i*=9;i^=i>>4;i*=0x27d4eb2d;i^=i>>15;return (i&65535)/65536.f;}
inline float frac(float x){return x-floorf(x);}
struct V{
 float x,y,z;
 V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
 V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
 V operator*(float f)const{return {x*f,y*f,z*f};}
};
inline V lerp(V a,V b,float f){return a+(b-a)*f;}
inline V unit(V a){return a*(1/sqrtf(sq(a.x)+sq(a.y)+sq(a.z)+.000001f));}
using Byte=unsigned char;
inline Byte byte(float v){return (Byte)clamp(v,0.f,255.f);}
struct Pixel{
 Byte b,g,r,a;
 V rgb()const{return {float(r),float(g),float(b)};}
 void set(V v){b=byte(v.z);g=byte(v.y);r=byte(v.x);}
};
struct Point{ V p,c; };
}
#include "Canopy.hpp"
#include "Garden.hpp"
namespace glass {
struct World{
 Canopy plants;
 ReefGarden reefBed;
 float current=1;
 float breeze=1;
 int n;
 vector<Pixel> base;
 vector<float> z;
 vector<Pixel> buffer; int stride=0;
 Pixel *out;
 float t,age,tx,ty;
 explicit World(int n):n(n),base(n*n),z(n*n,-10000),buffer(n*n){}
 void frame(Pixel *p,bool sea,float time,float since,float x,float y){
  t=time;age=since;tx=x;ty=y;out=p;
  memcpy(p,base.data(),n*n*4);
  if(sea) reef(); else grove();
 }
 // Normalized coordinates, with the origin at the top left of the glass.
 void glow(float x,float y,float a,float b,V color,float power,bool light=true){
  x*=n;y*=n;a=max(.8f,a*n);b=max(.8f,b*n);
  int right=min(n,int(x+a+1)),bottom=min(n,int(y+b+1));
  float ia=1/a,ib=1/b;
  for(int j=max(0,int(y-b));j<bottom;j++){
   float w=1-sq((j+.5f-y)*ib);
   for(int i=max(0,int(x-a));i<right;i++){
    float q=w-sq((i+.5f-x)*ia);
    if(q<=0)continue;
    auto &d=out[j*n+i];
    if(d.a<248)continue;
    float f=q*q*q*power;
    d.set(light?d.rgb()+color*f:lerp(d.rgb(),color,f));
   }
  }
 }
 V sample(float x,float y){
  int i=int(x),j=int(y);float a=x-i,b=y-j;Pixel *p=&base[j*n+i];
  return lerp(lerp(p[0].rgb(),p[1].rgb(),a),lerp(p[n].rgb(),p[n+1].rgb(),a),b);
 }

 int skinSize=0;
 vector<Pixel> skin;
 void grove();
 void treeFrog();
 void bird(int k);
 void insect(int k);
 void sandCrab();
 void jelly(int k);
 void streamFish(int k);
 void stroke(float x,float y,float a,float b,float w,float end,V color,float opacity=1);
 void resolve(int left,int top,int radius,float opacity=1);
 template<class Shader> void tri(Point a,Point b,Point c,const Shader &shade){
  int n=stride;
  V e=b.p-a.p,f=c.p-a.p;
  float det=e.x*f.y-e.y*f.x;
  if(fabsf(det)<.00001f)return;
  float d=1/det;
  int i0=max(0,(int)ceilf(min({a.p.x,b.p.x,c.p.x}))),i1=min(n-1,(int)max({a.p.x,b.p.x,c.p.x}));
  int j0=max(0,(int)ceilf(min({a.p.y,b.p.y,c.p.y}))),j1=min(n-1,(int)max({a.p.y,b.p.y,c.p.y}));
  for(int j=j0;j<=j1;j++)for(int i=i0;i<=i1;i++){
   float x=i-a.p.x,y=j-a.p.y;
   float u=(x*f.y-y*f.x)*d,v=(y*e.x-x*e.y)*d;
   if(u<-.0002f||v<-.0002f||u+v>1.0002f)continue;
   int h=i+n*j;
   float depth=a.p.z+e.z*u+f.z*v;
   if(depth<z[h])continue;
   z[h]=depth;buffer[h].set(shade(a.c+(b.c-a.c)*u+(c.c-a.c)*v));
  }
 }
 template<class F> void net(int m,int h,F vertex){
  textured(m,h,vertex,[](V c){return c;});
 }
 template<class F,class Shader> void textured(int m,int h,F vertex,const Shader &shade){
  Point row[2][129];
  for(int j=0;j<=h;j++){
   Point *r=row[j&1],*q=row[1-(j&1)];
   for(int i=0;i<=m;i++){
    r[i]=vertex(float(i)/m,float(j)/h);
    if(i&&j){tri(q[i-1],r[i-1],r[i],shade);tri(q[i-1],r[i],q[i],shade);}
   }
  }
 }
 float oceanTime=-1,schoolLift=0;
 void passage();
 void cetacean(bool whale,float cx,float cy,float len,float dir,float pitch,float roll,float beat,float opacity,float yaw);
 void fish(float cx,float cy,float depth,float len,float yaw,float pitch,float beat,int kind);
 void reef();
};
}
namespace glass {
inline void World::fish(float cx,float cy,float depth,float len,float yaw,float pitch,float beat,int kind){
 const int radius=int(n*len*.66f)+2, left=int(n*cx)-radius,top=int(n*cy)-radius;
 stride=4*radius;fill_n(z.data(),stride*stride,-10000.f);
 const bool clown=kind==0, gold=kind==1;
 float ca=cosf(yaw),sa=sinf(yaw),cp=cosf(pitch),sp=sinf(pitch);
 V water={5,100,172},dark={14,22,32},white={242,244,238};
 float haze=.086f+.32f*sat(.93f-depth);
 V pigment=clown?V{253,100,6}:gold?V{252,198,28}:V{62,209,221};
 auto transform=[&](float x,float y,float l,V rgb){
  float w=.49f-x;
  l+=.132f*w*w*sinf(beat-5*w)+.009f*sinf(beat+.6f);
  float X=x*cp-y*sp;
  V p={2*(n*(cx+len*(X*ca-l*sa))-left)-.5f,2*(n*(cy+len*(y*cp+x*sp))-top)-.5f,depth+len*(X*sa+l*ca)};
  return Point{p,lerp(rgb,water,haze)};
 };
 auto section=[](float u){return (.039f+.153f*powf(sat(sinf(2.55f*u)),1.28f))*sqrtf(sat((1-u)*5.5f));};
 auto band=[](float u,float v){
  return min({fabsf(u-.092f)-.048f,fabsf(u-.458f-.064f*expf(-sq((v+.26f)*2.65f)))-.067f,fabsf(u-.736f+.027f*v)-.049f});};
 auto stripe=[&](float u,float v,V color){
  float s=band(u,v);return lerp(lerp(white,dark,smooth(s*145+1)),color,smooth((s-.012f)*120));
 };
 // Texture coordinates travel with the fish, including through a turn.
 // Tabulate the meridian normals once per body instead of per fragment.
 float slope[129];
 for(int i=0;i<=128;i++){
  float u=i/128.f;
  slope[i]=(section(min(1.f,u+.006f))-section(u-.006f))/.00948f;
 }
 float detail=smooth((len*n-33)/68);
 float phase=2.07f*t+17*cx;
 textured(48,28,[&](float u,float v){
  float x=-.306f+.79f*u,r=section(u),angle=tau*v,yy=sinf(angle),zz=cosf(angle);
  float y=r*yy+.013f*sinf(u*6.f);
  auto p=transform(x,y,.55f*r*zz,{});
  p.c={u,yy,zz};return p;
 },[&](V uv){
  float u=sat(uv.x),yy=uv.y,zz=uv.z;
  float x=-.306f+.79f*u;
  float a=u*128;int idx=min(127,int(a));
  float gradient=slope[idx]+(slope[idx+1]-slope[idx])*(a-idx);
  V normal=unit({-gradient,yy,zz*1.68f});
  float nz=sa*normal.x+ca*normal.z;
  float nl=sat(.49f-.76f*normal.y+.41f*nz);
  // Overlapping rows of scale pockets taper around the caudal peduncle.
  float row=(yy+.108f*sinf(4*u))*(clown?9.5f:7.7f)+13;
  int iy=(int)row;
  float dv=frac(row)-.5f;
  float cell=u*(clown?33.f:25.f)+.5f*(iy&1)+.14f*yy;
  int ix=(int)cell;
  float du=frac(cell),lip=du-.27f*dv*dv*4;
  float grain=rnd(iy*223+ix+kind*700);
  float rim=1/(1+sq(14*(lip-.17f)));
  float sheen=1/(1+sq(12*(lip-.31f))+sq(3.9f*(dv+.085f)));
  float scales=detail*smooth((u-.065f)*8)*smooth((.852f-u)*12)*sat(1.38f-1.42f*yy*yy);
  V c=pigment;
  if(clown){
   float rough=.0016f*sinf(31*yy+20*u)+.0018f*(grain-.5f);
   float sd=band(u+rough,yy);
   V pearl=lerp(V{255,249,230},V{170,198,219},sat(.5f+.54f*yy));
   V coat=lerp(V{255,115,7},V{223,55,3},sat(.66f*yy+.24f));
   coat=lerp(coat,V{255,162,63},smooth((yy-.55f)*2.1f));
   float width=.014f+.009f*sq(yy)+.002f*cosf(11*yy);
   c=lerp(lerp(pearl,V{13,15,20},smooth(sd*195+.5f)),coat,smooth((sd-width)*198+.5f));
  }else if(gold){
   c=lerp(V{255,144,6},V{255,223,51},sat(u+.17f-.38f*yy));
   c=lerp(c,V{251,242,171},.61f*sat(yy*1.4f));
  }else{
   c=lerp(V{15,56,126},V{60,220,236},smooth(.93f+yy));
   c=lerp(c,V{190,236,237},sat(.86f*yy));
   c=c+V{38,72,86}*sat(1-fabsf(yy+.17f)*8);
  }
  float gill=u-(.781f+.042f*yy*yy+.019f*yy);
  float cover=sat(1.5f-2*fabsf(yy));
  c=c*(1-.225f*cover/(1+sq(201*gill)));
  c=c+V{43,37,23}*(cover/(1+sq(135*(gill+.012f))));
  float mouth=sat((u-.929f)*70)*sat(1-fabsf(yy-.09f-.85f*(u-.945f))*21);
  c=lerp(c,V{61,32,19},mouth);
  float gleam=sat(.68f*nz-.735f*normal.y);
  gleam=sq(sq(sq(sq(gleam))));
  float sun=sq(sat(.66f*cosf(13*x+5*yy+phase)+.38f))*(.5f-.5f*yy);
  float gloss=(.21f+.79f*grain)*sheen*scales*sat(nz-.48f*yy);
  float light=.418f+.595f*nl+.086f*sun+scales*(.12f*(grain-.5f)-.167f*rim+.043f*sheen);
  c=c*light + V{38,58,77}*sun+V{65,92,100}*gleam+V{35,60,78}*(.62f*sq(1-sat(nz)))+V{60,78,91}*gloss;
  return lerp(c,water,haze);
 });
 // Ray-supported fins. Each ray trails the body by a different phase.
 net(18,50,[&](float u,float v){
  float a=v*2-1;
  float x=-.265f-u*(.233f-.049f*a*a+(clown?0:.092f*fabsf(a)));
  float y=a*(.04f+.099f*u);
  float ray=.5f+.5f*cosf(94.25f*v+.56f*u);x+=.005f*u*u*ray;
  V c=clown?lerp(pigment,dark,smooth((u-.77f)*14)):V{245,183,42};
  if(clown&&u>.93f)c=white;
  c=lerp(c,water,.19f*sq(u)*(1-ray));
  c=c*(.73f+.2f*u+.13f*ray-.17f*a)+V{46,44,31}*(ray*ray*sat(1.3f-u));
  return transform(x,y,.043f*u*sinf(beat-6),c);
 });
 for(int sign:{-1,1}){
  net(68,13,[&](float a,float b){
   float u=.074f+a*(sign<0?.642f:.378f);
   float height=.024f+.049f*sinf(3.14f*a)+.027f*sinf(6.28f*a);
   float y=sign*(section(u)-.022f+height*b);
   V c=clown?stripe(u,sign,pigment):pigment;
   if(clown&&b>.69f)c=b>.94f?white:dark;
   return transform(-.306f+.79f*u-.05f*b,y,.004f*b*sinf(beat),lerp(c,water,.17f*b)*(.83f+.15f*cosf(132*a+1.7f*b)+.13f*b));
  });
  net(32,14,[&](float a,float b){
   float reach=.15f+.05f*sinf(beat+sign),s=(a-.5f)*2;
   V c=clown&&b>.78f?(b>.95f?white:dark):pigment;
   return transform(.193f-b*reach*(1-.18f*s*s),.026f+b*(.065f+.076f*s),sign*(.091f+b*(.059f+.047f*cosf(beat+sign))),lerp(c,water,.18f*b)*(.84f+.16f*cosf(a*62.83f)+.17f*b));
  });
  net(24,12,[&](float a,float b){
   float f=b*1.73f,rad=.042f*sinf(f);
   V iris=lerp(V{163,90,18},V{255,192,60},.53f+.39f*sinf(a*tau)+.08f*cosf(33*a));
   V c=b<.46f?V{2,6,9}:b<.74f?iris:V{15,17,22};
   float x=rad*cosf(a*tau),y=rad*sinf(a*tau);
   if(sq(x-.009f)+sq(y+.012f)<.000058f)c=white;
   return transform(.351f+x,-.041f+y,sign*(.081f+.018f*cosf(f)-x*.28f),c);
  });
 }
 resolve(left,top,radius);
}
inline void World::resolve(int left,int top,int radius,float opacity){
 for(int j=0;j<2*radius;j++)for(int i=0;i<2*radius;i++){
  int x=left+i,y=top+j;
  if(x<0||x>=n||y<0||y>=n)continue;
  int p=2*(j*stride+i);
  auto &d=out[y*n+x];V c={0,0,0};int samples=0;
  for(int off:{0,1,stride,stride+1})if(z[p+off]>-9999){c=c+buffer[p+off].rgb();samples++;}
  if(samples)d.set(d.rgb()+(c-d.rgb()*samples)*(.25f*opacity));
 }
}
inline void World::reef(){
 float inv=1.f/n;
 reefBed.render(base,out,n,t,current);
 // A coarse irradiance grid keeps the moving caustic field inexpensive.
 constexpr int M=112;
 float grid[M+1][M+1];
 for(int j=0;j<=M;j++)for(int i=0;i<=M;i++){
  float x=float(i)/M,y=float(j)/M;
  float surge=reefBed.flow(x*1254,y*1254,.6f,0);
  x+=.014f*surge;
  float w=sinf(32*x+17*y+1.3f*t)+sinf(47*y-21*x-t)+cosf(32*y+14*x+.65f*t);
  float c=1/(1+sq(5*w));
  float ray=x+.31f*(.57f-x)*y+.016f*sinf(6*x+t*.71f)+.008f*surge;
  float beam=sq(sat(.43f+.24f*cosf(42*ray+t*.91f)+.29f*cosf(79*ray-t*.7f)+.16f*sinf(143*ray+.68f*t)));
  grid[j][i]=sat((.68f-y)*2)*beam*.24f+sat((y-.4f)*3)*(.26f*c+.035f*w)+sat((.24f-y)*9)*c*.4f;
 }
 for(int j=n*.087f;j<.891f*n;j++){
  float y=j*inv,v=M*y;int iy=v;v-=iy;
  float mask=sat((y-.087f)*32)*sat((.89f-y)*42);
  float top=sat((.235f-y)*12);
  float a=sinf(339*y+1.8f*t),b=sinf(233*y-1.42f*t);
  for(int i=.09f*n;i<.909f*n;i++){
   float x=i*inv,u=M*x;int ix=u;u-=ix;
   float f=mask*sat(min(x-.09f,.91f-x)*27);
   float light=(1-v)*(grid[iy][ix]*(1-u)+grid[iy][ix+1]*u)+v*(grid[iy+1][ix]*(1-u)+grid[iy+1][ix+1]*u);
   auto &p=out[j*n+i];V c=p.rgb();
   if(top>0){
    float w=sinf(39*x+181*y+1.64f*t);
    c=sample(i+n*f*top*(.003f*a+.002f*b+.0018f*w),j+n*f*top*(.0017f*w+.0011f*b));
   }
   float shadow=y>.42f?reefBed.shade(x,y):1;
   V lit=c+(c*.56f+V{69,121,125})*(f*(light-.04f));
   p.set(lit*(1-f*(1-shadow))); 
  }
 }
 passage();
 for(int i=0;i<88;i++){
  float x=.114f+.759f*rnd(i+237)+.035f*sinf(.68f*t+17*i);
  float y=.16f+.57f*frac(rnd(i+21)-.037f*t);
  glow(x,y,.0024f,.0024f,{148,222,239},.27f+.21f*sinf(i+2*t));
 }
 
 // Small crustaceans drift and dart in the lee of the coral.
 for(int i=0;i<14;i++){
  float a=t*(1.61f+.56f*rnd(i))+i*3.1f;
  float x=.334f+.33f*rnd(i+79)+.014f*tanhf(4*sinf(a))+.032f*sinf(.4f*a);
  float y=.615f+.142f*rnd(i+41)+.018f*tanhf(3*cosf(a*1.6f));
  float d=.005f*cosf(a);
  stroke(x,y,x+d,y+.005f,.0013f,.00027f,{236,215,154},.84f);
  stroke(x,y,x-.003f,y-.003f,.0006f,.00025f,{214,245,251},.65f);
 }
 float startled=age<3.7f?smooth(age*2.7f)*smooth((3.7f-age)*.47f):0;
 auto swim=[&](float ang,float span,float mid,float row,float amp,float size,int kind,float layer,int k){
  float pulse=sinf(1.09f*t+2.91f*k);
  float beat=t*(10.3f+k*.52f)+2*k+1.86f*pulse+.83f*sinf(t*2.41f+k);
  ang+=.146f*pulse*(kind==2?.27f:1)+.09f*sinf(.7f*ang+1); 
  float x=mid+span*sinf(ang),y=row+amp*sinf(ang*1.93f+k*1.7f)+.009f*cosf(t*1.31f+k);
  if(kind==2){
   y-=schoolLift*(k%2?1.26f:.68f);
   float near=sat(1.2f-1.6f*fabsf(tx-x));
   float dx=near*startled*(x<tx?-.089f:.089f);
   x=clamp(x+dx,.153f,.847f);y+=near*startled*(.026f*sinf(k*5)-.007f);
   beat+=startled*5;
  }else{
   float near=sat(1.45f-2*fabsf(x-tx)-1.65f*fabsf(y-ty));
   y+=.043f*startled*near*(ty>y?-1:1);
   x+=.047f*startled*near*(tx>x?-1:1);
   beat+=startled*2.5f;
  }
  float yaw=atan2f(-.36f*sinf(ang),cosf(ang))+.043f*sinf(beat);
  float pitch=.09f*pulse+.16f*cosf(1.93f*ang+k*1.7f)+.046f*sinf(t*2+k);
  fish(x,y,layer+.13f*cosf(ang),size*(1+.1f*cosf(ang)),yaw,pitch,beat,kind);
 };
 for(int k=0;k<5;k++){
  float u=t*.397f+1.8f+.066f*k;
  swim(u,.212f,.5f+.056f*(k-2),.238f+.046f*(k%2),.013f,.076f+.012f*(k%2),2,.07f+.04f*k,k+3);
 }
 jelly(1);jelly(0);
 swim(t*.44f+4.5f+.06f*sinf(t*1.3f),.275f,.5f,.357f,.026f,.149f,1,.48f,2);
 swim(t*.336f+1.86f,.225f,.495f,.553f,.046f,.151f,0,.681f,1);
 swim(t*.372f-.43f+.07f*sinf(t*1.23f),.241f,.5f,.441f,.048f,.199f,0,.987f,0);
 sandCrab();
 for(int i=0;i<64;i++){
  bool burst=i>=40;if(burst&&age>4)break;
  float a=rnd(i+76),b=rnd(i+19);
  float v=burst?age*(.74f+.59f*a)-.56f*b:frac(t*(.14f+.107f*a)+b)*4;
  if(v<0)continue;
  float x=burst?tx+.19f*(a-.5f)*sqrtf(v):((i%3)?.78f:.231f)+.064f*(b-.5f);
  float y=(burst?ty:.658f)-.146f*v;
  x+=.012f*reefBed.flow(1254*x,1254*y,sat(v),.7f)+.013f*sinf(5*v+23*a)+.012f*cosf(3*v+5*b);
  if(y<.143f||x<.094f||x>.9f)continue;
  float r=(.0023f+.0063f*rnd(i+11))*(.7f+.15f*v);
  glow(x,y,1.37f*r,1.37f*r,{170,232,247},.74f);
  glow(x,y,r,r,{2,81,142},.86f,false);
  glow(x-.31f*r,y-.37f*r,.6f*r,.58f*r,{241,255,255},1.42f);
  glow(x+.17f*r,y+.57f*r,.77f*r,.36f*r,{120,231,255},.7f);
 }
}
}

#include "Life.hpp"
#include "Flight.hpp"
#include "Aquatic.hpp"
#include "Passage.hpp"
