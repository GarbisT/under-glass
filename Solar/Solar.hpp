#pragma once
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
namespace solar {
using namespace std;
constexpr float tau=6.28318530718f, rad=tau/360;
inline float sq(float x){return x*x;}
inline float sat(float x){return clamp(x,0.f,1.f);}
inline float sm(float u){u=sat(u);return u*u*(3-2*u);}
inline float ga(float x){return expf(-x*x);}
inline float frac(float x){return x-floorf(x);}
inline float rand01(uint32_t n){n^=n>>16;n*=0x7feb352d;n^=n>>15;n*=0x846ca68b;n^=n>>16;return (n&65535)/65536.f;}
struct V{
 float x,y,z;
 V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
 V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
 V operator*(float v)const{return {x*v,y*v,z*v};}
 V operator*(V a)const{return {x*a.x,y*a.y,z*a.z};}
};
inline V mix(V a,V b,float u){return a+(b-a)*u;}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V unit(V a){return a*(1/sqrtf(max(1.e-12f,dot(a,a))));}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
using B=unsigned char;
inline B byte(float v){return (B)clamp(v+.5f,0.f,255.f);}
struct P{
 B b,g,r,a;
 V rgb()const{return {float(r),float(g),float(b)};}
 void set(V v){b=byte(v.z);g=byte(v.y);r=byte(v.x);}
};
constexpr uint32_t flags=kCGImageAlphaPremultipliedFirst|(uint32_t)kCGBitmapByteOrder32Little;
struct Map{
 int w=0,h=0;vector<P> px;
 void read(string file,int dim){
   auto url=CFURLCreateFromFileSystemRepresentation(nullptr,(const UInt8*)file.c_str(),file.size(),false);
   auto src=CGImageSourceCreateWithURL(url,nullptr);CFRelease(url);
   if(!src){fprintf(stderr,"Failed to load %s\n",file.c_str());exit(1);}
   auto im=CGImageSourceCreateImageAtIndex(src,0,nullptr);CFRelease(src);
   w=min(dim,(int)CGImageGetWidth(im));h=w*CGImageGetHeight(im)/CGImageGetWidth(im);px.resize(w*h);
   auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
   auto ctx=CGBitmapContextCreate(px.data(),w,h,8,w*4,space,flags);
   CGContextSetInterpolationQuality(ctx,kCGInterpolationHigh);
   CGContextDrawImage(ctx,CGRectMake(0,0,w,h),im);
   CGContextRelease(ctx);CGColorSpaceRelease(space);CGImageRelease(im);
 }
 V sample(float u,float v)const{
   u=frac(u)*w;v=sat(v)*(h-1.001f);
   int x=int(u),y=int(v),x1=(x+1)%w;u-=x;v-=y;
   auto p=&px[y*w];
   return mix(mix(p[x].rgb(),p[x1].rgb(),u),mix(p[x+w].rgb(),p[x1+w].rgb(),u),v);
 }
};
struct Planet{
 const char* name;float orbit,radius,start,year,day,tilt,az,inc,haze;V sky;
};
// Scenic display scale. Periods in playback seconds, angles in degrees.
const Planet body[]={
 {"sun",0,.147f,0,1,69,7,0,0,0,{}},
 {"mercury",.227f,.022f,323,25,53,.03f,0,5,0,{}},
 {"venus_atmosphere",.307f,.038f,154,38,72,177.4f,22,2,.52f,{255,174,90}},
 {"earth_daymap",.39f,.053f,39,54,18,23.44f,-10,0,1,{49,155,255}},
 {"mars",.47f,.032f,256,73,18.5f,25.2f,55,1.8f,.3f,{244,119,63}},
 {"jupiter",.608f,.109f,207,120,10.6f,3.13f,20,1.3f,.19f,{239,195,153}},
 {"saturn",.727f,.085f,349,176,11.3f,26.73f,-137,2.4f,.22f,{245,215,154}},
 {"uranus",.820f,.059f,130,232,15,97.77f,12,.8f,.43f,{96,238,255}},
 {"neptune",.887f,.057f,62,305,14.4f,28.32f,24,1.7f,.5f,{74,134,255}},
 {"moon",.089f,.0145f,-20,9,9,6.7f,0,5,0,{}}
};
struct Textures{
 Map planet[10],cloud,night,ring,star;
 Textures(string root,int res=1024){
  for(int i=0;i<10;i++)planet[i].read(root+"/"+body[i].name+".jpg",min(2048,max(96,int(res*body[i].radius*7))));
  cloud.read(root+"/earth_clouds.jpg",res/2);night.read(root+"/earth_nightmap.jpg",res/2);
  ring.read(root+"/saturn_ring_alpha.png",2048);star.read(root+"/stars_milky_way.jpg",4096);
 }
};
struct View{
 int n;float r,cx,cy,angle,tilt;bool guides;
 Textures& tex; vector<P> backdrop;P* pix;
 V X,Y,N;
 View(Textures& a,int size,bool paths=true,float elevation=39,float roll=-17):n(size),r(.464f*n),cx(.5f*n),cy(.469f*n),angle(roll*rad),tilt(elevation*rad),guides(paths),tex(a),backdrop(n*n){
  X={cosf(angle),sinf(angle),0};
  Y={-X.y*sinf(tilt),X.x*sinf(tilt),cosf(tilt)};N=cross(X,Y);
  pix=backdrop.data();stage();stars();if(paths)tracks();
 }
 V position(int i,float t)const{
  auto& b=body[i];float a=b.start*rad-t*tau/b.year,inc=b.inc*rad;
  return (X*cosf(a)+(Y*cosf(inc)+N*sinf(inc))*sinf(a))*b.orbit;
 }
 void point(V q,float width,V c,float strength=1){
  float x=cx+q.x*r-.5f,y=cy+q.y*r-.5f,sz=max(.72f,width);
  int L=std::max(0,int(x-sz)),R=min(n-1,int(x+sz)),T=max(0,int(y-sz)),D=min(n-1,int(y+sz));
  for(int j=T;j<=D;j++)for(int i=L;i<=R;i++){
    float m=sat(1-(sq(i-x)+sq(j-y))/sq(sz));
    P &p=pix[j*n+i];p.set(p.rgb()+c*(m*m*strength));
  }
 }
 void stage();
 void stars();
 void tracks();
 void orb(int k,V pos,float t);
 void dust(float t);
 void frame(P* out,float t,float spinTime);
};
#include "Stage.hpp"
#include "Bodies.hpp"
}
