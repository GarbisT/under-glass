#include "Texture.hpp"
#include <cstdlib>
using namespace glass;
int main(int argc,char **argv){
 int n=argc>1?atoi(argv[1]):768, count=argc>2?atoi(argv[2]):1;
 float start=argc>3?atof(argv[3]):0;
 World reef(n);texture(reef,"Art/tide.png");
 reef.current=argc>4?atof(argv[4]):1;
 int pad=argc<=5?n/16:0,dim=n+2*pad;
 vector<Pixel> p(n*n),matte(dim*dim),shot;
 for(int j=0;j<dim;j++)for(int i=0;i<dim;i++){
  float x=(i+.5f-pad)/n,y=(j+.5f-pad)/n;
  V bg=lerp({18,28,44},{51,82,102},smooth(y+.1f));
  bg=bg+V{14,41,57}*expf(-sq(x*1.65f-1.6f)-sq(y*1.55f-.3f));
  bg=bg*(1-.14f*sq(2*x-1)-.68f*expf(-sq((y-.984f)/.018f)-sq((x-.5f)/.386f))-.27f*expf(-sq((y-.981f)/.044f)-sq((x-.5f)/.455f)));
  float noise=2.3f*(rnd(i+dim*j)-.5f);
  Pixel &d=matte[j*dim+i];d.set(bg+V{noise,noise,noise});d.a=255;
 }
 for(int i=0;i<count;i++){
  float t=start+i/30.f;
  reef.frame(p.data(),true,t,100,.55,.42);
  if(!pad){fwrite(p.data(),4,n*n,stdout);continue;}
  shot=matte;
  for(int j=0;j<n;j++)for(int u=0;u<n;u++){
   Pixel &d=shot[(j+pad)*dim+u+pad],s=p[j*n+u];
   d.set(s.rgb()+d.rgb()*(1-s.a/255.f));
  }
  fwrite(shot.data(),4,dim*dim,stdout);
 }
}
