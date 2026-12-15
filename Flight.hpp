#pragma once
namespace glass {
// The perch, feet and bird share one position function, including the settling
// of the branch under each bird and the recoil when it pushes off.
inline void World::bird(int k){
 const float period=18.6f;
 float clock=fmodf(t,period);
 float pass=floorf(t/period);
 auto ease=[](float x,float a,float b){return smooth((x-a)/(b-a));};
 auto arrive=[&](int i){return (i?3.82f:5.82f)+.28f*sinf(pass*1.72f+i*.41f);};
 auto depart=[&](int i){return arrive(i)+(i?3.8f:4.05f)+.38f*sinf(pass*2.7f+i);};
 float load=0;
 for(int i=0;i<2;++i){
   float a=clock-arrive(i),d=clock-depart(i);
   auto impulse=[](float u){return u>0?expf(-u*5.2f)*sinf(u*19):0.f;};
   load+=(i?.38f:1.f)*(.0029f*(ease(a,0,.14f)-ease(d,0,.13f))+.0042f*(impulse(a)-impulse(d)));
 }
 float gust=plants.air(488,542,1.26f,.78f,.45f);
 auto perch=[&](float u){
    float x=.352f+.263f*u+.0022f*gust*u;
    float y=.458f-.055f*u-.009f*sinf(3.86f*u)+.0032f*sinf(10.2f*u)+.00085f*sinf(23*u);
    return V{x,y+sq(u)*(.0046f*gust+load),0};
 };
 if(k==0){
   // A narrow mossy bough extending from behind the main trunk.
   // Continuous bark grain along the limb. Thin patches of lichen
   // catch the shaft of light above the river.
   for(int i=int(.349f*n);i<=int(.62f*n);i++){
     float u=((i+.5f)/n-.352f)/(.263f+.0022f*gust);
     if(u<0||u>1)continue;
     V a=perch(u);
     float radius=(.0076f-.0068f*u)*(.91f+.08f*sinf(46*u)+.07f*sinf(115*u)+.04f*sinf(357*u));
     for(int j=int(n*(a.y-radius))-1;j<=int(n*(a.y+radius))+1;j++){
        float v=((j+.5f)/n-a.y)/radius;
        float coverage=sat(radius*n*(1-fabsf(v))+.5f);
        if(!coverage)continue;
        float grain=rnd(int(353*u)*163+int(v*8+32));
        float ridges=cosf(18*v+1.64f*sinf(u*55))*.11f;
        V bark=lerp(V{32,24,17},V{124,96,59},sat(.37f-.57f*v+ridges+.28f*(grain-.5f)));
        float moss=smooth((.29f+.19f*sinf(45*u)+.21f*grain-.93f-v)*3);
        V color=lerp(bark,V{103,113,41}*(.56f+.65f*grain),moss);
        Pixel &p=out[j*n+i];
        p.set(lerp(p.rgb(),color,coverage*smooth(u*20)));
     }
   }
   // Sample two small sprays directly from the canopy's leaf material.
   for(int k:{0,1}){
     float u=k?.90f:.25f;
     V base=perch(u);
     stroke(base.x,base.y,base.x+.012f,base.y+.013f,.00125f,.00058f,{61,52,24},.97f);
     auto &twig=plants.branches[k?9:11];
     float s=k?.41f:.54f;
     float x0=base.x-.002f,y0=base.y-.002f;
     float sx=k?552:545,sy=k?223:433;
     float reach=k?.055f:.074f;
     for(int j=int(n*(y0-.019f));j<int(n*(y0+.068f));j++)
     for(int i=int(n*(x0-.008f));i<int(n*(x0+reach));i++){
        float dx=(i+.5f)/n-x0,dy=(j+.5f)/n-y0;
        float rot=k?-.302f+.071f*gust:.34f+.097f*gust;
        float a=sx+(dx*cosf(rot)+dy*sinf(rot))*1254/s;
        float b=sy+(dy*cosf(rot)-dx*sinf(rot))*1254/s;
        float u=a*plants.px-twig.x0,v=b*plants.px-twig.y0;
        int ix=int(floorf(u)),iy=int(floorf(v));
        if(ix<0||iy<0||ix>=twig.width-1||iy>=twig.height-1)continue;
        auto q=&twig.material[iy*twig.width+ix];int stride=twig.width;
        u-=ix;v-=iy;
        auto alpha=((1-v)*((1-u)*q->a+u*q[1].a)+v*((1-u)*q[stride].a+u*q[stride+1].a))/255;
        if(alpha<.012f)continue;
        V leaf=lerp(lerp(q[0].rgb(),q[1].rgb(),u),lerp(q[stride].rgb(),q[stride+1].rgb(),u),v);
        Pixel &dest=out[j*n+i];
        float f=smooth((reach-dx)*220)*smooth((.068f-dy)*130);
        dest.set(dest.rgb()*(1-f*alpha)+leaf*(f*.71f));
     }
   }
 }
 float land=clock-arrive(k),away=clock-depart(k);
 float span=k?3.53f:3.98f;
 if(land < -span || away>2.65f)return;
 float settle=ease(land,-.42f,.11f)*ease(away,.44f,-.08f);
 float fold=ease(land,.015f,.46f)*ease(away,.04f,-.35f);
 float reach=ease(land,-.58f,-.055f)*ease(away,.37f,.03f);
 float crouch=expf(-sq((land-.075f)*10))+.87f*expf(-sq((away+.096f)*8.7f));
 float f=sat(-land/span),exit=sat(away/2.65f);
 float speed=f*(1-.46f*expf(-f*13));
 float jump=exit*(1-.48f*expf(-exit*14));
 float phase=pass*1.67f+k*2.06f;
 float len=(k?.099f:.125f)*(1-.32f*smooth(f)-.21f*smooth(exit));
 float xStem=k?.503f:.776f;
 V twig=perch(xStem);
 float px=twig.x,py=twig.y-(.0076f-.0068f*xStem)*.82f;
 float flapTime=land*(k?22.6f:19.2f)+1.2f+.45f*sinf(land*4.4f);
 float glide=smooth((sinf(land*2.88f+phase+.95f)-.36f)*2.8f)*smooth(f*4);
 float power=1-.91f*glide;
 float roll=(.33f+.19f*sinf(clock*2.3f+phase))*(1-settle);
 float yaw=.19f+.27f*(1-settle)+.09f*sinf(clock*1.77f+phase);
 float pitch=-.08f-.22f*sinf(f*7+phase)-.25f*sinf(exit*6.3f+.63f);
 pitch+=(-.986f+.29f*crouch+.039f*sinf(3.46f*clock+phase)-pitch)*settle;
 float x=px-.048f*len*settle+(.956f-px)*speed-(px-.212f)*jump;
 float y=py-len*(.195f-.055f*crouch+.005f*sinf(clock*5+k));
 y+=f*((k?-.086f:-.114f)+.034f*sinf(7*f+phase))-.028f*sinf(f*6.f)*smooth(f*8);
 y-=.104f*sin(exit*2.8f)+.064f*exit;
 y+=.0032f*power*sinf(flapTime-.85f)*(1-reach);
 if(x>.83f+len || x<.35f-len)return;
 const int r=int(n*len*.99f)+2,left=int(n*x)-r,top=int(n*y)-r;
 stride=r*4;fill_n(z.data(),stride*stride,-10000.f);
 const float cy=cosf(yaw),sy=sinf(yaw),cp=cosf(pitch),sp=sinf(pitch);
 const float ca=cosf(roll),sa=sinf(roll);
 float mist=.046f+.14f*smooth(f*1.6f)+.075f*plants.sun(x,y);
 auto model=[&](float a,float b,float c,V color){
  float up=b*ca-c*sa,side=b*sa+c*ca;
  float along=a*cp-up*sp,vertical=a*sp+up*cp;
  V p={2*(n*(x-len*(along*cy-side*sy))-left)-.5f,
       2*(n*(y+len*vertical)-top)-.5f,along*sy+side*cy};
  return Point{p,lerp(color,V{176,181,160},mist)};
 };
 // Keep the head level as the body rotates upright, with small glances
 // and a blink while resting.
 float glance=(ease(land,.66f,.88f)-ease(land,1.36f,1.59f))-(ease(land,2.1f,2.37f)-ease(land,2.91f,3.18f));
 float neck=settle*(.92f+.265f*glance-.21f*crouch);
 float blink=1-.91f*expf(-sq((land-1.08f-.26f*k)*24));
 auto head=[&](float a,float b,float c,V color){
   float i=a-.156f,j=b+.01f;
   return model(.156f+cosf(neck)*i-sinf(neck)*j,-.01f+sinf(neck)*i+cosf(neck)*j,c,color);
 };
 // Short staggered rows on the chest and lengthening coverts on the wings.
 // Evaluate in the bird's own coordinates so every marking travels with it.
 float detail=smooth((len*n-46)/195),micro=smooth((len*n-145)/245);
 auto airColor=[&](V c){return lerp(c,V{176,181,160},mist);};
 auto vane=[&](float d,float w,float strength){
   float row=floorf(d);
   float b=0,a=0,shadow=0,seed=0;
   for(int i=-1;i<=0;++i){
     float r=row+i;
     float p=w+.49f*r+.11f*sinf(r*23.8f+w*1.6f);
     unsigned id=unsigned(int(floorf(p))+213*int(r)+43019);
     seed=rnd(id);
     b=2*(frac(p)-.5f)+.055f*sinf(d*5+seed*11);
     a=r+1.07f+.415f*(1-b*b)+.214f*(seed-.5f)-d;
     if(a>=0||i==0)break;
     shadow=-a;
   }
   float x=fabsf(b);
   float fibers=cosf(32*d-15*x+1.7f*sinf(b*5)+seed*30);
   float rim=expf(-sq((a-.08f)*10));
   float shaft=expf(-sq(13*b));
   float shade=(seed-.5f)*.21f+.066f-.13f*b*b-.065f*b;
   shade+=detail*(.092f*rim-.13f*sq(sat(x))-.04f*sat(a)+.11f*shaft);
   if(shadow>0)shade-=(.09f+.186f*detail)*expf(-shadow*4.8f);
   return 1+strength*(shade+.082f*fibers*micro);
 };
 auto plumage=[&](bool face,float a,float b,float l,float h,float w){
  textured(48,52,[&](float u,float v){
   float m=cosf(u*tau*.5f),r=sinf(u*tau*.5f),y=sinf(v*tau)*r,z=r*cosf(v*tau);
   float fray=.008f*detail*sinf(31*u+2*sinf(60*v))*cosf(v*188.496f);
   float X=a+m*l,Y=b+h*y*(1+fray),Z=w*z*(1+fray);
   Point p=face?head(X,Y,Z,{}):model(X,Y,Z,{});
   p.c={u,v,0};return p;
  },[&](V q){
   float m=cosf(q.x*tau*.5f),r=sinf(q.x*tau*.5f),y=sinf(q.y*tau)*r,z=r*cosf(q.y*tau);
   float th=face?pitch+neck:pitch;
   float nx=m*.73f,ny=y*ca-z*sa,nz=z*ca+y*sa;
   V normal=unit({nx*cosf(th)-ny*sinf(th),nx*sinf(th)+ny*cosf(th),nz});
   float light=-.48f*normal.x-.76f*normal.y+.46f*normal.z;
   float softness=expf(-sq((m-.03f)*2.1f));
   light+=.17f*softness*(z-.5f);
   float rim=sq(1-sat(normal.z)) * smooth(light+.13f);
   float u=q.x+.044f*sinf(tau*q.y)*r;
   float v=q.y+.017f*sinf(u*6+2.7f*q.y*tau)+.0041f*sinf(u*14+23*q.y)*r;
   float feathers=vane(u*(face?13:18)+.14f*sinf(32*v),v*(face?49:46),face?.48f:.58f);
   float belly=smooth((y+.03f+.08f*sinf(m*4))*3.9f+.4f);
   V color=k?lerp(V{0,102,146},V{255,176,25},belly):lerp(V{159,12,24},V{231,39,19},belly);
   if(!face){
     float occlusion=expf(-sq((y-.24f+.19f*m)*4))*smooth((.76f-m)*4)*fold;
     color=color*(1-.23f*occlusion);
     color=color*(1-.23f*expf(-sq((m-.65f)*7))*smooth(y*3+.4f));
     color=lerp(color,k?V{255,206,49}:V{252,77,27},.36f*sat(y+.2f)*expf(-sq(m*2)));
   }else{
     float jaw=smooth((y-.39f-.24f*m)*10);
     if(k){
       color=lerp(V{5,105,159},V{42,142,88},smooth((m-y-.66f)*1.6f));
       color=lerp(color,V{14,26,34},jaw);
       color=lerp(color,V{252,173,29},smooth((y-.74f+.22f*(-m))*11));
     }else color=lerp(V{194,14,24},V{243,38,19},sat(.41f+.42f*m-.46f*y));
   }
   float wisps=sin(v*428+2.6f*sinf(u*36+v*239)+u*11)+.54f*sinf(v*1012+u*13.3f+1.5f*sinf(u*32+v*278));
   feathers+=.053f*wisps*detail;
   color=color*((.72f+.365f*light+.125f*sat(normal.z))*feathers);
   if(!face){
     float depth=smooth((.27f-y)*3.2f)*smooth((.7f-m)*4)*fold;
     color=color*(1-.28f*depth-.14f*expf(-sq((m-.71f)*6))*smooth(2.4f*y));
   }
   color=color+V{77,48,21}*(rim*feathers)+V{15,13,11}*sq(sat(light));
   if(face){
     float A=m-.32f,B=y+.052f;
     float outline=sq(A/.621f)+sq((B-.04f*A)/(.425f+.14f*A))+.022f*sinf(53*y)+.024f*sinf(42*m);
     float patch=smooth((1-outline)*6);
     float line=y+.11f*m-.49f*sq(m-.61f);
     float streak=expf(-sq(4.1f*sinf((line+.25f)*22)))*smooth((line+.11f)*8)*smooth((.64f-m)*4);
     V cheek=lerp(V{252,243,216},V{174,137,111},sat(.36f+1.13f*y));
     cheek=cheek*(.79f+.20f*light+.08f*z+.028f*wisps*detail-.17f*expf(-sq((m-.8f)*9)));
     cheek=lerp(cheek,k?V{15,34,41}:V{164,57,38},streak*(k?.94f:.48f));
     color=lerp(color,cheek,patch);
   }
   return airColor(color);
  });
 };
 plumage(false,.03f,0,.225f,.102f,.094f);
 plumage(true,.2f,-.036f,.103f,.09f,.082f);
 auto jewel=[&](float x,float y,float z,float a,float b,float h,V c,V top){
  net(20,20,[&](float u,float v){
    float r=sinf(u*tau*.5f),j=r*sinf(tau*v);
    return head(x+a*cosf(u*tau*.5f),y+b*j,z+h*r*cosf(tau*v),lerp(c,top,sat(.5f-.5f*j)));
  });
 };
 jewel(.242f,-.049f,.074f,.0161f,.0156f*blink,.008f,{31,20,19},{71,47,38});
 jewel(.243f,-.049f,.080f,.0132f,.0129f*blink,.006f,{157,119,63},{242,211,142});
 jewel(.244f,-.049f,.085f,.0093f,.0098f*blink,.004f,{7,9,10},{12,23,26});
 jewel(.247f,-.054f,.089f,.0037f,.0035f*blink,.002f,{208,238,249},{255,255,255});
 jewel(.302f,-.008f,.0f,.038f,.029f,.037f,{11,13,16},{73,68,59});
 net(36,28,[&](float u,float v){
   float radius=.043f*sqrtf(1-u),b=sinf(v*tau),c=cosf(v*tau);
   V ivory=lerp(V{145,102,67},V{252,232,189},sat(.62f-.57f*b-.31f*u+.21f*c));
   V ebony=lerp(V{7,9,13},V{67,75,78},sat(.24f-.4f*b+.14f*c));
   V shade=lerp(ivory,ebony,k?1:smooth((u-.42f+.08f*b+.015f*sinf(20*b))*10));
   shade=shade+V{54,50,45}*expf(-sq((b+.53f)*6))*(1-u);
   return head(.278f+.079f*sinf(2.28f*u),-.032f+.079f*u*u+radius*b,radius*c,shade);
 });
 jewel(.302f,-.056f,.032f,.006f,.0037f,.004f,{27,22,18},{68,57,52});
 for(int side:{-1,1}){
  textured(32,22,[&](float u,float v){
   float end=.551f-.188f*v+.018f*sin(18.85f*v);
   float dy=.065f+.025f*sinf(clock*2.72f)+.021f*power*sinf(flapTime-1.6f)*(1-fold);
   Point p=model(-.089f-u*end,.012f+.03f*v+u*dy,side*v*(.05f+.019f*u),{});
   p.c={u,v,0};return p;
  },[&](V q){
   float u=q.x,v=q.y,b=frac(v*3+.06f*u);
   V color=lerp(k?V{11,123,155}:V{185,26,28},k?V{15,56,107}:V{16,60,125},smooth((u+.32f*v-.17f)*2.1f));
   color=color*(.76f+.31f*b+.24f*expf(-sq((b-.6f)*18))-.32f*expf(-sq(b*9))+.046f*micro*sinf(u*264-22*fabsf(b-.6f)));
   return airColor(color);
  });
  float arm=.19f+.97f*power*sinf(flapTime);
  float hand=.12f+1.12f*power*sinf(flapTime-.72f)-.48f*power*sat(cosf(flapTime));
  textured(65,64,[&](float u,float v){
   float inner=min(.46f,u)*.61f,outer=max(0.f,u-.46f)*.65f;
   float scallop=sq(2*frac(v*7+.18f)-1);
   float tips=smooth((u-.67f)*3.2f)*(.009f-.046f*scallop);
   float span=inner*cosf(arm)+(outer+tips)*cosf(hand);
   float lift=inner*sinf(arm)+(outer+tips)*sinf(hand);
   float chord=(.214f+.068f*sinf(3.14f*u))*sqrtf(sat((1-u)*2));
   float sweep=.066f+.041f*sinf(4*u)-.212f*u*u;
   V flying={sweep+chord*(.5f-v),-.028f-lift+.033f*v*v,side*span};
   float arc=sqrtf(sat(sinf(u*3.14159f))),convex=1-sq(2*v-1);
   V tucked={.146f-.496f*u+(.028f*scallop-.009f)*u+.051f*u*v,-.03f+arc*(.176f-.042f*u)*(v-.5f)-.023f*u,
     side*(.052f+.049f*arc+.025f*arc*convex-.018f*u-.009f*sq(2*v-1))};
   V p=lerp(flying,tucked,fold);
   Point pt=model(p.x,p.y,p.z,{});
   pt.c={u,v,0};return pt;
  },[&](V q){
   float u=q.x,v=q.y;
   float s=u+.15f*v+.04f*sinf(3.14f*v)+.016f*sinf(21*v);
   float f=v*(6.1f+u*.88f)+.60f*sinf(u*3.1f)+.14f;
   float b=frac(f);
   float t=frac(f+.38f);
   float d=u+.135f*v+.046f*sq(2*t-1);
   V upper=k?V{7,147,177}:V{202,18,16};
   V middle=k?V{12,101,156}:V{239,169,26};
   V cover=lerp(upper,middle,smooth((d-.30f+.024f*sinf(37*v))*13));
   cover=lerp(cover,k?V{14,72,131}:V{32,128,100},smooth((d-.487f)*18));
   float feathers=vane(9.7f*s,f+.51f*u,1.05f);
   feathers+=.041f*detail*cosf(108*f+32*u+3*sinf(80*u+f*17));
   cover=cover*feathers;
   float quill=expf(-sq((b-.45f)*22));
   float overlap=expf(-sq(b*7));
   float sheen=expf(-sq((s-.69f+.09f*b)*4));
   V primary=lerp(V{14,31,65},V{8,88,157},sheen*(.91f-.28f*v));
   primary=primary*(.81f+.25f*b-.58f*overlap+.16f*detail*quill+.061f*micro*sinf(304*u-27*fabsf(b-.45f)));
   primary=primary+V{35,74,89}*(.47f*quill+.22f*sq(sat(b)));
   float join=u+.125f*v+.038f*sq(2*b-1)+.031f*sinf(6*v);
   V wing=lerp(cover,primary,smooth((join-.548f)*39));
   float shade=.7f+.24f*sinf(v*3.14159f)+.18f*(1-v)-.12f*u;
   shade+=.16f*fold*cosf(4*u+v*1.6f)+.08f*(1-fold)*cosf(arm);
   wing=wing*shade+V{45,43,26}*(sq(1-v)*(.5f+.5f*fold)*feathers);
   return airColor(wing);
  });
 }
 // At rest the toes are fixed to two points on the bent twig.
 if(reach>0){
   for(int foot:{-1,1}){
     float fx=px+foot*.041f*len;
     float fy=perch(xStem+foot*.041f*len/.263f).y-(twig.y-py);
     float knee=x+len*(.008f+.023f*foot),h=y+.055f*len;
     float ankle=knee+(fx-knee)*reach,sole=h+(fy-h)*reach;
     V bone=foot==1?V{43,36,28}:V{96,81,68};
     stroke(knee,h,ankle,sole,.009f*len,.008f*len,bone);
     stroke(knee-.003f*len,h,ankle-.003f*len,sole,.0026f*len,.002f*len,bone*1.52f);
     stroke(ankle+.002f*len,sole,ankle-.006f*len,sole+.022f*len,.006f*len,.0032f*len,bone);
     stroke(ankle-.006f*len,sole+.022f*len,ankle-.003f*len,sole+.03f*len,.0032f*len,.001f*len,{31,25,24});
     stroke(ankle+.022f*len,sole,ankle-.017f*len,sole-.005f*len,.008f*len,.009f*len,bone);
     stroke(ankle-.017f*len,sole-.005f*len,ankle-.026f*len,sole+.022f*len,.009f*len,.003f*len,bone);
   }
 }
 // The trunks conceal the leading edge and the last tail feathers separately.
 // Never fade the whole animal as a function of its flight time.
 if(x+len>.79f||x-len<.415f){
   for(int j=0;j<stride;j++){
     float v=(top+.5f*j)/n;
     float L=.386f+.01f*cosf(v*31)+.002f*sinf(234*v);
     float R=.823f+.017f*sin(27*v)+.002f*sin(176*v);
     int start=clamp(int(2*(L*n-left)),0,stride),end=clamp(int(2*(R*n-left)),0,stride);
     fill_n(z.data()+j*stride,start,-10000.f);
     fill(z.data()+j*stride+end,z.data()+(j+1)*stride,-10000.f);
   }
 }
 resolve(left,top,r);
}
}
