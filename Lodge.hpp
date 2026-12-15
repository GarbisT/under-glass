#pragma once
#include "Texture.hpp"
#include <array>
namespace glass {
// Dimensions and occlusion boundaries use the approved 1254 px cabin artwork.
struct Lodge{
 int n;
 float px;
 vector<Pixel> base;
 Pixel* out=nullptr;
 struct Lamp{float x,y,phase,speed;};
 struct Surface{int index;float light,offset;};
 vector<Surface> room;
 vector<Lamp> bulbs;
 float t=0,light=0,shift=0;
 static float ga(float x){return expf(-x*x);}
 static float mix(float a,float b,float w){return a+(b-a)*w;}
 static float edge(float x,float a,float b){return smooth((x-a)/(b-a));}
 static float noise(float x,float y){
    int i=int(floorf(x)),j=int(floorf(y));
    float a=smooth(x-i),b=smooth(y-j);
    unsigned id=unsigned(i)+unsigned(j)*3917u;
    return mix(mix(rnd(id),rnd(id+1),a),mix(rnd(id+3917),rnd(id+3918),a),b)*2-1;
 }
 explicit Lodge(int size,const char *path):n(size),px(size/1254.f){
    {World src(n);texture(src,path);base=std::move(src.base);}
    prepare();
 }
 template<class F> void region(float l,float top,float r,float end,F draw){
    int i0=max(0,int(l*px)),i1=min(n,int(ceilf(r*px)));
    int j0=max(0,int(top*px)),j1=min(n,int(ceilf(end*px)));
    for(int j=j0;j<j1;j++)for(int i=i0;i<i1;i++)
      draw((i+.5f)/px,(j+.5f)/px,out[j*n+i]);
 }
 V source(float x,float y)const{
    x=clamp(x*px-.5f,0.f,n-1.01f);y=clamp(y*px-.5f,0.f,n-1.01f);
    int i=int(x),j=int(y);float u=x-i,v=y-j;const Pixel* p=&base[j*n+i];
    return lerp(lerp(p->rgb(),p[1].rgb(),u),lerp(p[n].rgb(),p[n+1].rgb(),u),v);
 }
 void bloom(float x,float y,float a,float b,V color){
    region(x-a,y-b,x+a,y+b,[&](float i,float j,Pixel &p){
      float d=1-sq((i-x)/a)-sq((j-y)/b);
      if(d>0 && p.a==255)p.set(p.rgb()+color*(d*d*d));
    });
 }
 void prepare();
 void fire();
 void atmosphere();
 void retriever();
 void frame(Pixel* result,float time){
   t=time;out=result;memcpy(out,base.data(),n*n*sizeof(Pixel));
   fire();
   retriever();
   for(const auto& v:room){
     Pixel& p=out[v.index];
     float q=light*v.light+shift*v.offset;
     V c=p.rgb();
     p.set(c+V{c.x+23,c.y*.88f+9,c.z*.58f+2}*q);
   }
   atmosphere();
 }
};
inline void Lodge::prepare(){
 for(auto& p:base)if(p.a<255){p.r=min(p.r,p.a);p.g=min(p.g,p.a);p.b=min(p.b,p.a);}
 out=base.data();
 region(38,28,1216,1174,[&](float x,float y,Pixel& p){if(sq(x-627)+sq(y-598)<sq(554))p.a=255;});
 // Find actual warm lamp cores and keep the brightest distinct centers.
 vector<pair<int,Lamp>> hits;
 region(147,232,1176,719,[&](float x,float y,Pixel& p){
    bool tree=x>817 && fabsf(x-984)<62+.37f*(y-225) && y<697;
    bool mantel=x<487&&y>314+.23f*(x-148)&&y<385+.23f*(x-148);
    if(!(tree||mantel)||p.r<218||p.g<155||p.b>p.g+1)return;
    if(mantel && ((x<267&&x>202)||(x>269&&x<321)||(x>416&&x<461)))return;
    hits.push_back({int(p.r)+p.g+p.b,{x,y,0,0}});
 });
 sort(hits.begin(),hits.end(),[](auto& a,auto& b){return a.first>b.first;});
 for(auto h:hits){
    Lamp b=h.second;bool near=false;
    for(auto q:bulbs)if(sq(q.x-b.x)+sq(q.y-b.y)<sq(15)){near=true;break;}
    if(near)continue;
    int id=bulbs.size();
    b.phase=tau*rnd(39*id);b.speed=.78f+1.69f*rnd(343*id+17);
    bulbs.push_back(b);
    if(bulbs.size()>=144)break;
 }

 region(40,150,1100,1140,[&](float x,float y,Pixel& p){
   if(p.a!=255||p.b>p.r||sq(x-627)+sq(y-597)>sq(567))return;
   float hot=ga((x-217)/369)*ga((y-629)/323);
   float ground=ga((x-464)/452)*ga((y-803)/170);
   float w=.78f*hot+.45f*ground+.13f*ga((x-812)/229)*ga((y-908)/204);
   float offset=.12f*w*sinf(x*.014f+y*.006f);
   if(x>135&&x<319&&y>534&&y<690)w*=.23f;
   if(w>.018f)room.push_back({int(&p-base.data()),w,offset});
 });
}
inline void Lodge::fire(){
 // Buoyant fuel rises through three overlapping sheets. A slower eddy field rolls
 // the fine reacting edges in from the sides as the plume climbs.
 float draft=noise(t*1.35f,8.4f);
 float lift=.44f*noise(t*2.7f,44.1f)+.29f*noise(t*5.2f,58.4f)+.20f*noise(t*9.4f,15.2f);
 float flux=0,moment=0;int samples=0;
 region(130,520,324,716,[&](float x,float y,Pixel& p){
   float top=526.5f+.00112f*sq(x-220);
   float border=edge(y,top,top+3)*edge(x,131,136)*edge(x,322,318);
   if(border<=0)return;
   float h=671-y;
   // The front logs and cast iron bars sit in front of the flame bed.
   float log1=max(max(138-x,x-220),max(668-.609f*(x-138)-y,y-701+.614f*(x-138)));
   float log2=max(max(226-x,x-283),max(632+.355f*(x-226)-y,y-657-.37f*(x-226)));
   float backMask=1.f-max(edge(log1,5,0),edge(log2,5,0))*edge(p.g,195,100);
   backMask*=edge(y,678,643)+edge(y,643,678)*edge(p.g,102,192);
   backMask*=edge(y,693,670);
   if(x>178 && y>648 && p.r<83)backMask=0;
   float wall=border*edge(x,141,174)*edge(x,292,253)*edge(y,675,650)*backMask;
   V brick=source(282+fabsf(fmodf(x+7,53)-26),y);
   float firebrick=clamp((brick.y-98)*.37f,-20.f,18.f);
   float mortar=ga((frac((y+x*.021f)/26)*26-1.2f)/1.28f);
   float wash=sat((y-top)/108.f);
   float bounce=sat(wash*(.77f+.22f*lift)+.11f*draft);
   V rear=lerp({59,21,6},{215,87,9},bounce)+V{1.f,.55f,.13f}*(firebrick+18*noise(.061f*x,.108f*y)-mortar*23);
   V bg=lerp(p.rgb(),rear,wall);
   if(y<668 && (x<185||x>250))bg=bg*(1+(.11f*lift+.04f*draft)*border);
   float intensity=0,thin=0;
   if(h>-16 && x>138&&x<300){
     float Y=h-186*t;
     float sway=noise(x*.021f,Y*.014f);
     float wide=noise(.008f*x,(h-121*t)*.01f);
     float twist=noise(x*.051f+wide,(h-212*t)*.028f);
     float wobble=sat(h*.012f+.19f);
     float X=x+(sway*11+twist*5+wide*11+draft*9)*wobble;
     X+=2.1f*noise(x*.093f+twist,(h-t*195)*.053f);
     float veil=0;
     float licks=noise(.132f*X+twist*.6f,Y*.023f+sway*.5f);
     float streak=noise(.216f*X+twist*.9f,(h-t*232)*.046f);
     X+=licks*3.4f+streak*1.3f;
     float H=h+11*sway+6*twist;
     for(int s=0;s<3;s++){
       float travel=H-(155.f+s*31)*t;
       float a=X+12*noise(X*.035f+s*19,travel*.022f)+s*4;
       float b=noise(a*.111f+s*32,travel*.026f);
       float c=noise(a*.18f+2*b+9*s,travel*.084f);
       float dist=a-(s==0?184.f:s==1?225.f:254.f);
       float height=(s==1?120.f:s==0?85.f:72.f)*(1+.41f*lift);
       float fuel=1.07f-sq(dist/(s==1?31:24))-H/height+.31f*b+.146f*licks+.077f*streak+.16f*c+.18f*wide+.14f*sway;
       float filaments=noise(a*.125f+b,travel*.048f-3*s);
       float strands=noise(a*.28f+b+c,travel*.093f+twist);
       float core=sat(fuel+.23f*filaments+.093f*strands);
       veil+=sat(fuel*.8f+.17f+.1f*strands);
       float front=ga((fuel-.18f+.13f*filaments+.053f*strands)*9);
       intensity+=core*(.49f+.30f*b+.24f*filaments+.15f*c)+front*.284f*edge(fuel,-.21f,.2f);
       thin+=front*edge(fuel,-.24f,.08f);
     }
     intensity=(max(.0f,intensity)+veil*.11f)*edge(y,top,top+14)*edge(h,-16,11)*edge(x,139,159)*edge(x,298,277);
     if(h>30){flux+=sat(intensity);moment+=sat(intensity)*(x-215);samples++;}
   }

   // Light emission and absorption through the turbulent fronts.
   V flame=V{255,82,3}+V{0,189,39}*sat(intensity*1.39f)+V{0,12,189}*sat((intensity-.48f)*1.36f)+V{0,16,56}*sat(thin);
   float alpha=1-expf(-intensity*4.1f);
   float ember=edge(y,636,672)*edge(y,718,682)*edge(p.r,122,250);
   float heat=noise(x*.124f,y*.077f-t*1.3f)+.48f*noise(x*.043f,t*2);
   bg=bg+V{44,63,20}*(ember*heat);
   if(y>=622)bg=bg+V{31,10,1}*(edge(y,622,655)*ga((x-222)/65)*(.34f+.52f*lift)*edge(p.r,51,171));
   p.set(lerp(bg,flame,alpha*backMask*border));
 });
 float burn=flux/max(1,samples);
 light=clamp((burn-.126f)*1.13f+.139f*lift+.057f*noise(t*7.f,22.3f),-.22f,.22f);
 shift=clamp(moment/max(1.f,flux)*.073f+.56f*draft,-1.f,1.f);
 bloom(219+shift*12,611,116,132,V{52,26,6}*(.45f+light));
 // Lifted flecks of charcoal accelerate in the hot gas before burning out.
 for(int i=1;i<37;i++){
   float dur=.49f+rnd(i*77)*.97f,phase=t/dur+rnd(i*17),u=frac(phase);
   int seed=i*837+int(phase)*331;
   if(rnd(seed)<.49f)continue;
   float x=162+rnd(seed+1)*101+sin(u*6+i)*u*13+u*shift*6,y=668-159*u*(.55f+.62f*rnd(seed+2));
   float m=edge(y,530,547)*edge(u,0,.18f)*edge(u,.91f,.38f);
   if(m>0){
     bloom(x,y,5,7,V{104,52,5}*m);
     bloom(x,y,max(2.f,1.55f/px),4.4f,V{251,194,71}*m);
   }
 }
}
#include "LodgeLife.hpp"
} // namespace glass
