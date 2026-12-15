#include "Texture.hpp"
#include <cstdlib>
using namespace glass;
int main(int argc,char **argv){
 int n=argc>1?atoi(argv[1]):720, count=argc>2?atoi(argv[2]):1;
 float start=argc>3?atof(argv[3]):0;
 bool stage=argc>4;
 World a(n),b(n);texture(a,"Art/river.png");loadFrog(a,"Art/frog.png");texture(b,"Art/tide.png");
 vector<Pixel> p(n*n),q(n*n);
 int w=n*5/2,h=n*45/32;
 vector<Pixel> backdrop(w*h),frame(w*h);
 if(stage)for(int j=0;j<h;j++)for(int i=0;i<w;i++){
  float x=i/float(w),y=j/float(h);
  V c=lerp({22,27,42},{74,96,109},smooth(y+.1f));
  c=c+V{61,33,13}*expf(-4*sq((x-.17f)*1.8f)-sq(2*y-1))
     +V{14,36,47}*expf(-sq((x-.8f)*3)-sq(2*y-.68f));
  c=c*(1-.23f*smooth((y-.82f)*5)-.27f*sq(2*x-1));
  float dx=(x-(x<.5f?.27f:.73f))*2.5f,dy=(y-.843f)*1.40625f;
  float r=x<.5f?.22f:.39f;
  c=c*(1-.42f*expf(-sq(dx/(r+.16f))-sq(dy/.068f))-.48f*expf(-sq(sq(dx/r))-sq(dy/.017f)));
  float noise=3*(rnd(i+w*j)-.5f);
  Pixel &d=backdrop[j*w+i];d.set(c+V{noise,noise,noise});d.a=255;
 }
 for(int i=0;i<count;i++){
  float t=start+i/30.f;
  a.frame(p.data(),false,t,t<8?100:t-8,.46,.48);
  b.frame(q.data(),true,t,t<6?100:t-6,.44,.625);
  if(!stage){
   for(int j=0;j<n;j++){fwrite(&p[n*j],4,n,stdout);fwrite(&q[n*j],4,n,stdout);}
  }else{
   frame=backdrop;
   for(int k=0;k<2;k++){
    int x0=w*(k?.73f:.27f)-n/2,y0=(h-n)/2;
    for(int j=0;j<n;j++)for(int u=0;u<n;u++){
     Pixel &d=frame[(j+y0)*w+u+x0],s=(k?q:p)[j*n+u];
     d.set(s.rgb()+d.rgb()*(1-s.a/255.f));
    }
   }
   fwrite(frame.data(),4,w*h,stdout);
  }
 }
}
