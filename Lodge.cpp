#include "Lodge.hpp"
#include <cstdlib>
using namespace glass;
int main(int argc,char **argv){
 int n=argc>1?atoi(argv[1]):720,count=argc>2?atoi(argv[2]):1;
 float start=argc>3?atof(argv[3]):0;
 bool raw=argc>4;
 if(n<180||n>2508)return 1;
 Lodge scene(n,"Art/lodge.png");
 vector<Pixel> p(n*n),matte(n*n);
 for(int j=0;j<n&&!raw;j++)for(int i=0;i<n;i++){
   float x=(i+.5f)/n-.5f,h=(j+.5f)/n;
   V c=lerp({17,26,32},{66,57,51},smooth(h));
   c=c+V{41,18,6}*(Lodge::ga((x+.41f)*3.1f)*Lodge::ga((h-.41f)*2.4f));
   c=c*(1-.83f*Lodge::ga((h-.985f)*71)*Lodge::ga(x*4.4f)-.36f*Lodge::ga((h-.98f)*29)*Lodge::ga(x*3.1f));
   float grain=2*(rnd(i+j*n)-.5f);
   matte[j*n+i].set(c+V{grain,grain,grain});
 }
 for(int k=0;k<count;k++){
   scene.frame(p.data(),start+k/30.f);
   if(!raw)for(int j=0;j<n*n;j++){
      auto& c=p[j];if(c.a<255)c.set(c.rgb()+matte[j].rgb()*(1-c.a/255.f));c.a=255;
   }
   fwrite(p.data(),4,n*n,stdout);
 }
}
