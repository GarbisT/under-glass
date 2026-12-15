#include "Scene.hpp"
#include <cassert>
#include <chrono>
using namespace solar;
int main(int argc,char **argv){
 const char* dir=argc>1?argv[1]:"Solar/Maps";
 {
   Playback state;
   Scene scene(dir);
   vector<P> a(720*720),b(a.size());
   scene.render(a.data(),720,state);
   state.advance(.25);
   state.speed=800;
   state.spin=25;
   state.advance(.25);
   assert(state.orbitTime==2.25 && state.spinTime==.75);
   state.rewind();
   state.guides=false;
   scene.render(b.data(),720,state);
   assert(memcmp(a.data(),b.data(),a.size()*4)!=0);
   state.low=true;
   state.guides=true;
   scene.render(b.data(),720,state);
   assert(memcmp(a.data(),b.data(),a.size()*4)!=0);
   state.low=false;
   scene.render(b.data(),720,state);
   assert(memcmp(a.data(),b.data(),a.size()*4)==0);
   if(argc>2){
      auto f=fopen(argv[2],"wb");
      assert(f && fwrite(a.data(),4,a.size(),f)==a.size());
      fclose(f);
   }
 }
 Textures tx(dir);
 for(int n:{220,286,360,460,560,720,920,1120}){
   View v(tx,n,n%3!=0,n%3?39:30,n%3?-17:-11);
   vector<P> a(n*n),b(n*n);
   v.frame(a.data(),0,0);v.frame(b.data(),0,3);
   int nChanged=0;
   for(int i=0;i<n*n;i++){
     if(memcmp(&a[i],&b[i],4))nChanged++;
     assert(a[i].r<=a[i].a && a[i].g<=a[i].a && a[i].b<=a[i].a);
   }
   assert(nChanged>n*.4f);
   for(int k=1;k<=8;k++){
     auto p0=v.position(k,0),p1=v.position(k,body[k].year);
     assert(dot(p0-p1,p0-p1)<.00001f);
     assert(fabsf(dot(v.position(k,35),v.position(k,35))-sq(body[k].orbit))<.00001f);
   }
   auto start=chrono::steady_clock::now();
   for(int i=0;i<120;i++)v.frame(a.data(),i*2.7,i*3.9);
   printf("ok %d %.2f ms/frame\n",n,chrono::duration<double>(chrono::steady_clock::now()-start).count()*1000/120);
 }
}
