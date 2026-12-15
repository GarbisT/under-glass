inline void View::dust(float t){
 for(int i=1;i<=2300;i++){
   float radB=.537f+.048f*(rand01(i*5)+rand01(i*5+1)-1);
   float a=tau*(rand01(i*5+2)-t/(94+300*(radB-.537f)));
   V p=(X*cosf(a)+Y*sinf(a))*radB+N*((rand01(i*5+3)-.5f)*.025f);
   float f=rand01(i*5+4);f=f*f*f;
   point(p,max(1.05f,r*(.0011f+.0027f*f)),{201,179,156},(.11f+.84f*f)*(.81f+.45f*p.z));
 }
}
inline void View::orb(int k,V pos,float t){
 auto &b=body[k];float R=r*b.radius,px=cx+pos.x*r,py=cy+pos.y*r;
 V axis=N*cosf(b.tilt*rad)+(X*cosf(b.az*rad)+Y*sinf(b.az*rad))*sinf(b.tilt*rad);
 V east=unit(cross({0,0,1},axis)),mid=cross(axis,east);
 V sun=unit(pos*(-1));
 float spin=frac(t/b.day+.21f*k+.08f+(k==3?.21f:0));
 int span=int(R*(k==6?2.36f:k?1.19f:2.05f))+2;
 for(int y=max(0,int(py)-span);y<=min(n-1,int(py)+span);y++)
 for(int x=max(0,int(px)-span);x<=min(n-1,int(px)+span);x++){
   P &p=pix[y*n+x];float u=(x+.5f-px)/R,v=(y+.5f-py)/R,dd=u*u+v*v;
   float d=sqrtf(dd),z=sqrtf(max(0.f,1-dd));
   V back=p.rgb();
   float alpha=sat((1-d)*R+.5f);
   float ringA=0;V ringC={};bool near=false;
   if(k==6){
     float zz=-(u*axis.x+v*axis.y)/axis.z;
     V q={u,v,zz};float a=sqrtf(dot(q,q));
     if(a>1.16f && a<2.32f){
       int j=int((2.32f-a)*(2047/1.16f));
       P rp=tex.ring.px[j+tex.ring.w*60];
       ringA=sm(rp.a/212.f)*.94f;
       float dp=dot(sun,q),shadow=dp<0?sm((dot(q,q)-dp*dp-.88f)*5):1;
       ringC=rp.rgb()*(255.f/max(1.f,float(rp.a)))*(.33f+.83f*shadow)+V{19,16,10};
       near=zz>0;
       if(!near)back=mix(back,ringC,ringA);
     }
   }
   if(k==0 && d>.96f && d<2.04f){
     float a=atan2f(v,u),s=max(0.f,d-1);
     float phase=11*a+1.9f*sinf(31*a+t*.34f)+t*.16f;
     float f=sin(phase)+.61f*cosf(73*a+4*sinf(18*a-t*.41f))+.38f*cosf(173*a+t*.69f);
     float flare=(.7f+.27f*f)*expf(-s*(14+5*f));
     float plumes=ga((s-.058f-.038f*sinf(phase))*70)*sq(sat(f*.88f));
     back=back+V{249,108,16}*(flare+.83f*plumes)+V{255,185,69}*expf(-s*52);
   }
   if(b.haze>0 && d<1.17f && d>.94f){
     float l=sat(.49f+.65f*(u*sun.x+v*sun.y));
     back=back+b.sky*(b.haze*expf(-fabsf(d-1)*23)*(.22f+.8f*l));
   }
   if(alpha>0){
     V normal=unit({u,v,z});
     float longitude=.5f+atan2f(dot(normal,east),dot(normal,mid))/tau-spin;
     float latitude=.5f-asinf(clamp(dot(normal,axis),-1.f,1.f))/3.14159265f;
     V c=tex.planet[k].sample(longitude,latitude);
     if(!k){
       float g=tex.planet[0].sample(longitude*3+.003f*sinf(v*61+t*.38f),.18f+.64f*latitude).y;
       float heat=sat((c.y+.14f*c.z+g*.34f-94)/213);
       c=mix({249,72,3},{255,244,145},heat)*(.78f+.24f*z)+V{63,52,32}*ga((1-d)*22);
     }else{
       float lit=dot(normal,sun);
       float facing=sqrtf(sat((lit+.084f)/1.084f));
       // Soft reflected sky light along the night hemisphere.
       float fill=(k>=7?.39f:k==3?.23f:.275f)*(.52f+.48f*z);
       float lambert=fill+(.995f-fill)*facing+.075f*sat(z)+.048f*sat(-v);
       float fresnel=sq(1-z);
       float rim=sat(.41f+.78f*lit);
       if(k==6 && abs(dot(axis,sun))>.01f){
         float q=-dot(normal,axis)/dot(axis,sun);V cast=normal+sun*q;
         float rho=sqrtf(dot(cast,cast));
         if(q>0 && rho>1.16f && rho<2.32f){
           int j=int((2.32f-rho)*(2047/1.16f));
           lambert*=1-.29f*tex.ring.px[j+tex.ring.w*60].a/255.f;
         }
       }
       if(k==3){
         V cloud=tex.cloud.sample(longitude-t*.0026f,latitude);
         float sea=sat((c.z-c.x)*.032f);
         c=mix(c*V{1.09f,1.10f,1.28f},V{249,250,255},sat(cloud.x/201));
         c=c+V{138,155,158}*(sea*powf(sat(dot(normal,unit(sun+V{0,0,1}))),72));
         c=c*lambert+tex.night.sample(longitude,latitude)*(1.37f*sm(-lit*5));
       }else{
         if(k==8)c=c*V{1.23f,1.31f,1.23f};
         if(k==7)c=c*V{1.02f,1.17f,1.17f};
         if(k==6)c=(c-V{166,152,132})*1.48f+V{179,168,143};
         if(k==5)c=(c-V{115,111,102})*1.21f+V{142,129,117};
         if(k==2)c=c*V{1.08f,1,.84f};
         if(k==4)c=c*V{1.29f,1.06f,.94f};
         c=c*lambert;
       }
       c=c+V{3,5,10}*(1-facing)+V{14,19,25}*(sat(.5f-u*.4f-v*.3f)*(1-facing))+b.sky*(b.haze*(.8f*fresnel+.13f)*rim);
       c=c+V{255,195,121}*(.18f*fresnel*rim);
     }
     back=mix(back,c,alpha);
   }
   if(near)back=mix(back,ringC,ringA);
   p.set(back);
 }
}
inline void View::frame(P* out,float t,float spinTime){
 pix=out;memcpy(out,backdrop.data(),n*n*sizeof(P));
 point({},.83f*r,{165,74,15},.24f);point({},.453f*r,{195,80,11},.48f);
 point({},.268f*r,{255,138,29},.74f);
 dust(t);
 V pos[10];int order[10];
 for(int i=0;i<10;i++){pos[i]=position(i,t);order[i]=i;}
 pos[9]=pos[3]+pos[9];
 sort(order,order+10,[&](int a,int b){return pos[a].z<pos[b].z;});
 for(int i:order)orb(i,pos[i],i==9?t:spinTime);
}
