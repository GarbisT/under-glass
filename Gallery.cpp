#include "Texture.hpp"
#include "Solar/Scene.hpp"
#include "Lodge.hpp"
#include <cstdlib>
using namespace glass;
int main(int argc,char **argv){
 const int size=argc>1?atoi(argv[1]):640;
 if(size<180||size>1600)return 1;
 const int w=size*9/2,h=size*21/16;
 const std::string root=argc>2?argv[2]:"";
 World a(size),b(size);
 texture(a,(root.empty()?"Art/river.png":root+"/river.png").c_str());
 loadFrog(a,(root.empty()?"Art/frog.png":root+"/frog.png").c_str());
 texture(b,(root.empty()?"Art/tide.png":root+"/tide.png").c_str());
 solar::Scene system(root.empty()?"Solar/Maps":root+"/Maps");
 solar::Playback time;
 Lodge cabin(size,(root.empty()?"Art/lodge.png":root+"/lodge.png").c_str());
 vector<Pixel> lodge(size*size);
 cabin.frame(lodge.data(),2.75f);
 vector<Pixel> p(size*size),q(size*size),frame(w*h);
 vector<solar::P> s(size*size);
 a.frame(p.data(),false,6.85f,100,.46,.48);
 b.frame(q.data(),true,6.85f,100,.44,.625);
 system.render(s.data(),size,time);
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){
   float x=i/(float)w,y=j/(float)h;
   V c=lerp({13,20,33},{69,82,94},smooth(y+.1f));
   c=c+V{35,35,12}*expf(-sq(3*x)-sq(1.7f*y))+V{3,15,28}*expf(-sq(3*(x-.6f))-sq(y*1.6f));
   c=c+V{74,21,0}*expf(-sq(5*(x-.91f))-sq(1.7f*(y-.52f)));
   c=c*(1-.25f*smooth((y-.82f)*5)-.27f*sq(2*x-1));
   for(int k=0;k<4;k++){
     float dx=(x-.5f)*4.5f-(k-1.5f)*1.06f,dy=(y-.5f)*1.3125f-(k==2?.473f:.484f);
     float r=k==1?.39f:.24f;
     c=c*(1-.42f*expf(-sq(dx/(r+.16f))-sq(dy/.068f))-.48f*expf(-sq(sq(dx/r))-sq(dy/.017f)));
   }
   float noise=3*(rnd(i+w*j)-.5f);
   Pixel &d=frame[j*w+i];d.set(c+V{noise,noise,noise});d.a=255;
 }
 for(int k=0;k<4;k++){
   int x0=(w-size)/2+(k-1.5f)*size*1.06f,y0=(h-size)/2;
   for(int j=0;j<size;j++)for(int i=0;i<size;i++){
     int ix=j*size+i;
     Pixel &d=frame[(j+y0)*w+i+x0];
     Pixel src=k==3?lodge[ix]:k==2?Pixel{s[ix].b,s[ix].g,s[ix].r,s[ix].a}:(k?q:p)[ix];
     d.set(src.rgb()+d.rgb()*(1-src.a/255.f));
   }
 }
 fwrite(frame.data(),4,w*h,stdout);
}
