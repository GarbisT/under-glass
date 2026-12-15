#pragma once
namespace glass {
// The tank uses the same camera and articulated cross-section rasterizer as
// the forest. Coordinates are in the original 1254-unit reference frame.
struct ReefGarden : Canopy {
 enum Colony { Fan, Staghorn, Rose, Gold, Grass, Cushion };
 vector<Colony> species;
 vector<int> holes;
 vector<float> coverage;
 float sunSlope=0;
 void addCoral(Colony c,float depth,float flex,float delay,initializer_list<Rib> ribs){
  add(Twig,depth,flex,delay,ribs);species.push_back(c);
 }
 void garden(){
  addCoral(Fan,-115,.105f,.4f,{{1142,800,26,0},{1112,742,61,0},{1068,696,107,0},{1054,650,126,0},{1064,602,113,0},{1083,551,92,0},{1112,507,57,0},{1124,487,28,0}});
  addCoral(Staghorn,-44,.026f,.8f,{{173,779,65,0},{185,736,94,0},{176,675,94,0},{183,601,100,0},{162,557,82,0},{121,511,36,0}});
  addCoral(Staghorn,-18,.033f,.5f,{{222,806,44,0},{257,783,75,0},{312,738,137,0},{309,688,153,0},{285,646,116,0},{267,596,90,0},{248,568,32,0}});
  addCoral(Staghorn,4,.036f,.23f,{{260,778,5,27},{313,759,1,29},{381,762,-5,37},{448,759,-3,26},{481,754,1,12}});
  addCoral(Staghorn,20,.034f,1.1f,{{992,887,40,0},{1000,846,62,0},{1009,795,87,0},{1020,747,93,0},{1013,701,34,0}});
  addCoral(Staghorn,53,.037f,1.5f,{{949,914,18,0},{913,882,77,0},{904,849,103,0},{923,810,100,0},{937,773,58,0},{952,750,13,0}});
  addCoral(Rose,20,.135f,.46f,{{477,936,38,0},{453,902,76,0},{450,863,81,0},{437,828,72,0},{430,811,44,0}});
  addCoral(Rose,68,.139f,1.9f,{{865,1005,38,0},{831,972,91,0},{836,932,102,0},{854,888,78,0},{877,868,42,0}});
  addCoral(Rose,113,.165f,.72f,{{159,980,42,0},{169,945,59,0},{164,898,68,0},{156,852,49,0},{151,827,30,0}});
  addCoral(Rose,148,.186f,.98f,{{212,986,29,0},{225,940,48,0},{244,895,61,0},{245,853,57,0},{229,821,33,0}});
  addCoral(Rose,167,.215f,1.44f,{{253,1002,44,0},{273,968,68,0},{302,930,74,0},{309,893,42,0},{312,878,15,0}});
  addCoral(Gold,141,.164f,1.72f,{{1102,1004,34,0},{1101,958,67,0},{1096,930,69,0},{1101,893,56,0},{1101,867,23,0}});
  addCoral(Cushion,185,.044f,.53f,{{943,1056,69,0},{934,1028,88,0},{935,993,97,0},{961,957,68,0},{968,935,28,0}});
  addCoral(Grass,217,.178f,.31f,{{436,1029,35,0},{435,999,85,0},{437,962,139,0},{419,915,120,0},{417,875,95,0},{393,856,59,0}});
 }
 float flow(float x,float y,float s,float phase)const{
  float a=t-.00107f*x+.00073f*y-.29f*s-.075f*phase;
  float envelope=.88f+.13f*sinf(.484f*a-.26f);
  return wind*envelope*(.766f*sinf(1.48f*a)+.29f*sinf(2.07f*a+1.23f)
    +.145f*cosf(2.86f*a+phase+.014f*x)+.095f*sinf(4.14f*a+phase*2.7f-.023f*y));
 }
 // Select material on the appropriate branch. The fan has large openings
 // through which the background water and the moving light must remain visible.
 float pigment(Colony c,V v,float x,float y)const{
  float r=v.x,g=v.y,b=v.z;
  switch(c){
   case Fan: return smooth((r-5)/48)*smooth((1162-x)/29)*smooth((x-932)/17);
   case Staghorn: return smooth((r-18)/66)*smooth((r-g+13)/32+smooth((b-g-17)/34)+smooth((r-88)/54));
   case Rose: return smooth((r-51)/65)*smooth((r-g+21)/36)*smooth((b-g+18)/33);
   case Gold: return smooth((r-110)/84)*smooth((r-b+12)/64);
   case Cushion: return smooth((g-86)/58)*smooth((r-b+43)/68);
   case Grass: return smooth((g-b-2)/42)*smooth((g-44)/62);
  }
  return 0;
 }
 void setup(const vector<Pixel>& src,int width){
  n=width;px=n/1254.f;garden();
  light.resize(S*S);cast.resize(S*S);blur.resize(S*S);
  coverage.assign(n*n,0);understory=src;
  // Split overlapping branches front to back so each tip has one owner.
  for(int m=(int)branches.size()-1;m>=0;--m){
   Branch& b=branches[m];Colony c=species[m];
   raster(b,true,[&](int i,int j,V uv){
    int h=j*n+i;V rgb=src[h].rgb();
    float x=(i+.5f)/px,y=(j+.5f)/px;
    float w=pigment(c,rgb,x,y)*smooth((x-91)/34)*smooth((1165-x)/29);
    if(c==Fan)w*=smooth((x-1030+(741-y)*1.48f)/12);
    if(c==Staghorn && x>760 && y>856)w*=smooth((918-y)/46);
    if(c==Rose&&x>700)w*=smooth((989-y)/24);
    if(c==Grass&&y>979)w*=smooth((x-380)/47);
    float edges=smooth((1-fabsf(uv.y))*10)*smooth(uv.x*9)*smooth((1-uv.x)*15);
    float alpha=w*edges*(1-coverage[h]);
    if(i<b.x0||j<b.y0||i>=b.x0+b.width||j>=b.y0+b.height)return;
    auto& p=b.material[(j-b.y0)*b.width+i-b.x0];
    p.set(rgb*alpha);p.a=byte(alpha*255);
    coverage[h]=min(1.f,coverage[h]+alpha);
   });
  }
  // Diffuse the local water or rock colour into the small areas hidden
  // behind the rest pose. Keep rock and sand pixels outside these areas fixed.
  for(int j=1;j<n-1;j++)for(int i=1;i<n-1;i++){
   int h=i+j*n;if(coverage[h]>.12f)holes.push_back(h);
  }
  vector<Pixel> temp=src;
  for(int step=0;step<max(4,int(px*15));step++){
   for(int h:holes){
    V sum{};float k=0;
    for(int dir:{-1,1,-n,n}){
     float f=1-.986f*coverage[h+dir];sum=sum+understory[h+dir].rgb()*f;k+=f;
    }
    temp[h].set(sum*(1/k));
   }
   for(int h:holes)understory[h]=temp[h];
  }
  for(int h:holes){
   float x=(h%n)/px,y=(h/n)/px;
   V bg=understory[h].rgb();
   if(x>930&&y<760){
    V water=src[(h/n)*n+int((912+16*sinf(y*.021f))*px)].rgb();
    float edge=smooth((x-1090)/78);
    bg=lerp(bg,water,smooth((756-y)/69)*.97f*(1-edge));
   }else if(y<786&&x<480){
    V water=src[(h/n)*n+int((486+18*sinf(y*.016f))*px)].rgb();
    bg=lerp(bg,water,smooth((786-y)/92)*.88f);
   }
   understory[h].set(lerp(src[h].rgb(),bg,smooth(coverage[h]*1.6f)));
  }
 }
 void flex(Branch& b,Colony kind){
  V root=b.verts[U/2].rest,prev=root,anchor=root;
  bool horizontal=fabsf(b.verts[b.verts.size()-U/2-1].rest.y-root.y)<56;
  for(int j=0;j<=b.rows;j++){
   auto row=&b.verts[j*(U+1)];
   V mid=row[U/2].rest;
   float s=row[0].along;
   float f=flow(mid.x,mid.y,s,b.phase),lag=flow(mid.x-143,mid.y,s,b.phase+.46f);
   float swing=f*b.compliance*(.18f+1.28f*s);
   if(horizontal)swing*=.53f;
   float pitch=.64f*lag*b.compliance*s;
   float twist=(kind==Fan?.147f:.65f*b.compliance)*s*lag;
   anchor=anchor+rotate(mid-prev,swing,pitch,twist);
   prev=mid;
   for(int k=0;k<=U;k++){
    auto &v=row[k];
    float q=v.across;
    float ripple=b.compliance*s*q*(.21f*sinf(2.74f*t-4*s+3*q+b.phase)+.25f*f);
    V local=rotate(v.rest-mid,swing*.62f+ripple,pitch+ripple,twist);
    V p=project(anchor+local),rest=project(v.rest);
    float pin=smooth((rest.x-94)/64)*smooth((1163-rest.x)/71);
    if(kind==Grass)pin*=.74f;
    v.pos=lerp(rest,p,pin);
    v.albedo=1+pin*(.76f*pitch-.92f*twist*q+.88f*ripple);
   }
  }
 }
 void castLight(const Branch& b,Colony kind){
  // Each cross section projects a small patch onto the adjacent rock and a
  // second, more diffuse patch onto the sand. Project the posed geometry.
  float rootY=b.verts[U/2].pos.y;
  for(int j=1;j<=b.rows;j+=2){
   const Vertex* row=&b.verts[j*(U+1)];
   for(int k=1;k<U;k+=2){
    auto &v=row[k];V rest=project(v.rest);
    int ix=int(rest.x*px)-b.x0,iy=int(rest.y*px)-b.y0;
    if(ix<0||iy<0||ix>=b.width||iy>=b.height)continue;
    float alpha=b.material[iy*b.width+ix].a/255.f;
    float strength=(kind==Fan?.37f:.55f)+.45f*alpha;
    float height=max(0.f,rootY-v.pos.y);
    float dx=v.pos.x-rest.x;
    float dy=v.pos.y-rest.y;
    float gap=16+.16f*height;
    float depth=kind==Fan?.029f:.054f;
    float x=v.pos.x+sunSlope*gap+.38f*dx;
    float y=v.pos.y+gap+.11f*dy;
    leafShadow(cast,x*S/1254,y*S/1254,4.1f,2.95f,.25f,depth*strength);
    float floorX=v.pos.x+(627-v.pos.x)*.115f+height*sunSlope+.31f*dx;
    float floorY=rootY+.42f*height+24+.24f*dy;
    leafShadow(light,floorX*S/1254,floorY*S/1254,5.6f,3.8f,.17f,.052f*strength);
   }
  }
 }
 // Round, tapered sections of a tentacle with a diffuse underside, a
 // translucent scattering rim, and a narrow highlight facing the surface.
 void tube(Pixel *out,V start,V end,float r0,float r1,V c0,V c1,float shine,bool tip){
  V a=start*px,b=end*px;float dx=b.x-a.x,dy=b.y-a.y;
  float inv=1/(sq(dx)+sq(dy)+.0001f);
  float pad=max(r0,r1)*px+1;
  int L=max(0,int(min(a.x,b.x)-pad)),R=min(n,int(max(a.x,b.x)+pad+1));
  int T=max(0,int(min(a.y,b.y)-pad)),B=min(n,int(max(a.y,b.y)+pad+1));
  for(int j=T;j<B;j++)for(int i=L;i<R;i++){
   float x=i+.5f-a.x,y=j+.5f-a.y,h=sat((x*dx+y*dy)*inv);
   float rx=x-dx*h,ry=y-dy*h,r=px*(r0+h*(r1-r0));
   float d=sqrtf(rx*rx+ry*ry),alpha=sat(r+.5f-d);
   if(alpha==0)continue;
   // Use a single smoothly tapering cylinder normal along the shaft.
   float along=(x*dx+y*dy)*inv;
   float nx=(x-dx*along)/r,ny=(y-dy*along)/r;
   if(tip&&along>1){nx=rx/r;ny=ry/r;}
   float nz=sqrtf(sat(1-nx*nx-ny*ny));
   V pigment=lerp(c0,c1,h);
   float sun=sat(.55f+.31f*nz-.45f*ny+.28f*nx);
   float peak=sq(sq(sq(sat(.69f*nz-.66f*ny+.32f*nx))));
   V lit=pigment*(.32f+.82f*sun)+V{12,29,39}*sq(1-nz)+V{91,109,116}*(shine*peak);
   auto &p=out[i+j*n];p.set(lerp(p.rgb(),lit,alpha));
  }
 }
 void tentacles(Pixel* out){
  // A low mound of individual lobes anchored to the green colony. The free
  // tips respond later than the stalks, with a second wave along each row.
  for(int i=0;i<54;i++){
   int row=i/18;
   float a=(i%18+.84f*rnd(i+67))/17.8f;
   float l=(61.f+37.f*rnd(i+31))*(1-.087f*row);
   float x=373+100*a+1.6f*row;
   float y=962+row*15+22*sq(2*a-1)+14*rnd(i);
   V root={x,y,186.f+row*19.f};
   V p=unproject(root);
   float bend=-.47f+1.31f*a+.31f*rnd(i+69);
   float radius=3.05f+1.9f*rnd(i+93);
   float tint=smooth(2*a+.13f*rnd(i));
   V pigment=lerp(V{45,177,92},V{200,216,21},tint);
   float seed=4*rnd(i+187);
   V previous=root,old=pigment*.35f;float pr=radius;
   for(int j=1;j<=13;j++){
    float s=j/13.f;
    float current=flow(x,y,s,seed);
    float twist=wind*.14f*sinf(t*3.23f+seed*.83f-4.1f*s+5*a);
    float angle=bend+.49f*(s-.37f)+.34f*sinf(5.3f*s+seed)
      +s*(.61f*current+twist)+.125f*row;
    angle=clamp(angle,-1.27f,1.56f);
    float roll=.34f*cosf(4*s+seed)+.26f*s*current;
    p=p+rotate({0,-l/13,0},angle,roll,0);
    V q=project(p);
    float r=radius*(1-.63f*s)+smooth((s-.90f)*10)*.22f*radius;
    float sparkle=1+.09f*sinf(.6f*seed+t*1.41f+1.6f*s)+.13f*current*s;
    V skin=lerp(pigment*.43f,pigment,smooth(.14f+s*1.12f))*sparkle;
    skin=lerp(skin,V{221,252,159},.58f*smooth((s-.75f)*4));
    tube(out,previous,q,pr,r,old,skin,.29f+.59f*s,j==13);old=skin;
    previous=q;pr=r;
   }
   leafShadow(light,(previous.x+33+sunSlope*78)*S/1254,(1053+12*a+.15f*(previous.y-932))*S/1254,
     2.7f,1.58f,.18f,.053f);
  }
 }
 void render(const vector<Pixel>& src,Pixel* out,int size,float now,float strength){
  if(!n)setup(src,size);
  t=now;wind=strength;
  sunSlope=.074f+.162f*flow(590,260,.4f,.9f);
  fill(light.begin(),light.end(),1);fill(cast.begin(),cast.end(),1);
  for(int h:holes)out[h]=understory[h];
  for(size_t m=0;m<branches.size();m++){
   Branch& b=branches[m];flex(b,species[m]);
   draw(b,out);castLight(b,species[m]);
  }
  tentacles(out);
  for(int i=0;i<S*S;i++)light[i]=.36f+.64f*light[i]*cast[i];
  for(int step:{1,S}){
   blur=light;
   for(int y=1;y<S-1;y++)for(int x=1;x<S-1;x++){
    int p=y*S+x;
    light[p]=.25f*(blur[p-step]+2*blur[p]+blur[p+step]);
   }
  }
 }
};
}
