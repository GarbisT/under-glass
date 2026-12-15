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
 const V blue={17,73,137},navy={13,29,53},scarlet={222,47,19},gold={243,168,26};
 const V body=k?gold:scarlet, back=k?V{12,107,148}:V{174,31,19};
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
 auto oval=[&](bool face,float a,float b,float c,float l,float h,float w,V upper,V lower){
  net(18,14,[&](float u,float v){
   float m=cosf(3.14159f*u),r=sinf(3.14159f*u),y=sinf(v*tau)*r;
   float plumage=rnd(int(u*62)+137*int(v*32));
   float fringe=sinf(71*u+3*cosf(13*v))*.04f;
   V col=lerp(upper,lower,sat(.5f+2*y))*(.87f-.31f*y+.09f*cosf(v*tau)+fringe+.19f*(plumage-.5f));
   float X=a+m*l,Y=b+h*y,Z=c+w*r*cosf(v*tau);
   return face?head(X,Y,Z,col):model(X,Y,Z,col);
  });
 };
 oval(false,.03f,0,0,.225f,.099f,.092f,back,body);
 oval(true,.2f,-.036f,0,.103f,.09f,.082f,back,body);
 oval(true,.231f,-.038f,.062f,.054f,.044f,.025f,{249,236,198},{186,158,129});
 oval(true,.242f,-.049f,.086f,.013f,.013f*blink,.009f,navy,navy);
 oval(true,.248f,-.055f,.095f,.005f,.005f*blink,.003f,{250,252,238},{213,211,197});
 net(13,12,[&](float u,float v){
  float radius=.043f*sqrtf(1-u);
  return head(.278f+.079f*sinf(2.28f*u),-.032f+.079f*u*u+radius*sinf(v*tau),radius*cosf(v*tau),
      u>.49f||k?navy:V{229,196,141}*(.9f-.15f*sinf(v*tau)));
 });
 for(int side:{-1,1}){
  net(18,9,[&](float u,float v){
   float end=.551f-.188f*v;
   float dy=.065f+.025f*sinf(clock*2.72f)+.021f*power*sinf(flapTime-1.6f)*(1-fold);
   V color=lerp(back,blue,smooth((u-.24f)*1.7f))*(.85f+.14f*cosf(v*19));
   return model(-.089f-u*end,.012f+.03f*v+u*dy,side*v*(.05f+.019f*u),color);
  });
  net(58,38,[&](float u,float v){
   float arm=.19f+.97f*power*sinf(flapTime);
   float hand=.12f+1.12f*power*sinf(flapTime-.72f)-.48f*power*sat(cosf(flapTime));
   float inner=min(.46f,u)*.61f,outer=max(0.f,u-.46f)*.65f;
   float tips=smooth((u-.67f)*3.2f)*.019f*cosf(v*37);
   float span=inner*cosf(arm)+(outer+tips)*cosf(hand);
   float lift=inner*sinf(arm)+(outer+tips)*sinf(hand);
   float chord=(.214f+.068f*sinf(3.14f*u))*sqrtf(sat((1-u)*2));
   float sweep=.066f+.041f*sinf(4*u)-.212f*u*u;
   V color=lerp(back,k?blue:gold,smooth((u-.29f+.12f*v)*11));
   color=lerp(color,navy,smooth((u-.58f+.14f*v)*9));
   color=lerp(color,blue,.56f*smooth((u-.66f)*5));
   V flying={sweep+chord*(.5f-v),-.028f-lift+.033f*v*v,side*span};
   float arc=sqrtf(sat(sinf(u*3.14159f)));
   V tucked={.146f-.496f*u+.018f*cosf(v*33)*u,-.048f+arc*.131f*(v-.5f),
     side*(.047f+.059f*arc-.019f*u-.02f*sq(2*v-1))};
   float scallop=cosf(45*v+3.8f*sinf(u*3.1f));
   tucked.x+=.011f*scallop*smooth(u*2);
   color=color*(.86f+.13f*scallop+.14f*rnd(int(u*100)+int(v*64)*203));
   color=lerp(color,V{41,124,83},.64f*expf(-sq((u+.12f*v-.51f)*21)));
   V p=lerp(flying,tucked,fold);
   return model(p.x,p.y,p.z,color*(.9f+.11f*cosf(arm)*(1-fold)+.083f*cosf(v*43)-.08f*v));
  });
 }
 // At rest the toes are fixed to two points on the bent twig.
 if(reach>0){
   for(int foot:{-1,1}){
     float fx=px+foot*.041f*len;
     float fy=perch(xStem+foot*.041f*len/.263f).y-(twig.y-py);
     float knee=x+len*(.008f+.023f*foot),h=y+.055f*len;
     float ankle=knee+(fx-knee)*reach,sole=h+(fy-h)*reach;
     V bone=foot==1?V{81,68,56}:V{184,154,107};
     stroke(knee,h,ankle,sole,.01f*len,.011f*len,bone);
     stroke(ankle+.022f*len,sole,ankle-.017f*len,sole-.005f*len,.012f*len,.013f*len,bone);
     stroke(ankle-.017f*len,sole-.005f*len,ankle-.026f*len,sole+.022f*len,.012f*len,.005f*len,bone);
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
