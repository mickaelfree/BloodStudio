// SPDX-License-Identifier: GPL-3.0-only
// A procedural miniature stage. g++ -O3 -std=c++17 -fopenmp intro.cc -o intro
// ./intro [frame] | ffmpeg -f rawvideo -pix_fmt bgra -s 1280x720 -r 24 -i - ...
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <omp.h>
using namespace std;
constexpr int W=1280,H=720;
constexpr float pi=3.14159265f;
float clamp1(float x){return min(1.f,max(0.f,x));}
float smooth(float x){x=clamp1(x);return x*x*(3-2*x);}
float ramp(float a,float b,float x){return smooth((x-a)/(b-a));}
float sq(float x){return x*x;}
float pow4(float x){return sq(sq(x));}
float pow8(float x){return sq(pow4(x));}
float noise(unsigned a){
 a^=a>>16;a*=0x7feb352du;a^=a>>15;a*=0x846ca68bu;a^=a>>16;
 return (a&0xffffff)/16777216.f;
}
float textureNoise(int x,int y){return noise(unsigned(x)*10619863u+unsigned(y)*35499247u);}
struct V{
 float x,y,z;
 V(float a=0):x(a),y(a),z(a){}
 V(float a,float b,float c):x(a),y(b),z(c){}
 float& operator[](int i){return i==0?x:i==1?y:z;}
 V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
 V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
 V operator-()const{return {-x,-y,-z};}
 V operator*(float b)const{return {x*b,y*b,z*b};}
 V operator*(V b)const{return {x*b.x,y*b.y,z*b.z};}
 V operator/(float b)const{return *this*(1.f/b);}
 V& operator+=(V b){return *this=*this+b;}
};
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
V unit(V a){return a/sqrtf(max(1.e-16f,dot(a,a)));}
V mix(V a,V b,float u){return a+(b-a)*u;}
struct T {
 V p,x={1,0,0},y={0,1,0},z={0,0,1};
 V rot(V a)const{return x*a.x+y*a.y+z*a.z;}
 V at(V a)const{return p+rot(a);}
 T move(V a)const{return {at(a),x,y,z};}
 T rx(float a)const{float c=cosf(a),s=sinf(a);return {p,x,y*c+z*s,z*c-y*s};}
 T ry(float a)const{float c=cosf(a),s=sinf(a);return {p,x*c-z*s,y,z*c+x*s};}
 T rz(float a)const{float c=cosf(a),s=sinf(a);return {p,x*c+y*s,y*c-x*s,z};}
};
enum Material {Iron,Panel,Edge,Carbon,Chrome,Red,Scarlet,Boot,Glass,Porcelain,
               Hot,Lamp,Eye,Amber,Vent,Paint,Signal};
struct Vertex {V p,n;};
struct Face {Vertex a,b,c;Material m;};
vector<Face> scene;
void tri(Vertex a,Vertex b,Vertex c,Material m){scene.push_back({a,b,c,m});}
void quad(Vertex a,Vertex b,Vertex c,Vertex d,Material m){tri(a,b,c,m);tri(a,c,d,m);}
void box(T t,V size,float r,Material m,int steps=1,float dome=0){
 V h=size*.5f;
 r=min({r,h.x,h.y,h.z});
 int div=r?steps:0,flat=dome?8:1,N=2*div+flat;
 for(int axis=0;axis<3;++axis)for(float sign:{-1.f,1.f}){
  int u=(axis+1)%3,v=(axis+2)%3;
  auto point=[&](int i,int j){
   V a,b;
   a[axis]=sign*(h[axis]-r);b[axis]=sign;
   auto coord=[&](int k,int n){
    a[k]=(h[k]-r)*(clamp1(float(n-div)/flat)*2-1);
    if(n<div)b[k]=float(n-div)/div;
    if(n>div+flat)b[k]=float(n-div-flat)/div;
   };
   coord(u,i);coord(v,j);
   b=unit(b);a+=b*r;
   if(dome){
    a.z+=dome*(1-sq(a.x/h.x)-.55f*sq(a.y/h.y));
    b=unit(b+V(2*dome*b.z*a.x/sq(h.x),1.1f*dome*b.z*a.y/sq(h.y),0));
   }
   return Vertex{t.at(a),t.rot(b)};
  };
  Vertex line[32],prev[32];
  for(int j=0;j<=N;++j){
   for(int i=0;i<=N;++i)line[i]=point(i,j);
   if(j)for(int i=1;i<=N;++i)quad(prev[i-1],prev[i],line[i],line[i-1],m);
   copy(line,line+N+1,prev);
  }
 }
}
void tube(T t,float r,float length,Material m,int segments=24){
 float e=min(r*.13f,length*.22f);
 Vertex prev[6];
 for(int i=0;i<=segments;++i){
  float a=2*pi*i/segments;
  V n=t.x*cosf(a)+t.y*sinf(a),f=t.z*(length*.5f);
  Vertex p[6]={{t.p-f,-t.z},{t.p+n*(r-e)-f,-t.z},
    {t.p+n*r-f+t.z*e,n},{t.p+n*r+f-t.z*e,n},
    {t.p+n*(r-e)+f,t.z},{t.p+f,t.z}};
  if(i)for(int j=1;j<6;++j)quad(prev[j-1],prev[j],p[j],p[j-1],m);
  copy(p,p+6,prev);
 }
}
float timeS,opened,on;
V headP;
T faceAxes;
float eyeShift,eyeLevel,eyeSize;
void bot(){
 float t=timeS;
 float wake=ramp(1.50f,2.52f,t),look=ramp(2.85f,4.52f,t);
 float lean=.034f*sinf(2.6f*t);
 T base={{0,0,0}};
 T chest=base.move({lean*.46f,.99f+.018f*sinf(3.2f*t),0}).ry(-.15f+.22f*look);
 box(chest,{.99f,.79f,.70f},.185f,Red,4);
 box(chest.move({0,.075f,.274f}),{.81f,.46f,.206f},.103f,Scarlet,3);
 box(chest.move({0,-.165f,.345f}),{.54f,.115f,.047f},.018f,Carbon,2);
 for(int i=-3;i<=3;++i)box(chest.move({i*.066f,-.163f,.369f}),{.031f,.045f,.006f},.003f,i<1?Amber:Iron);
 // A three-piece enamel cube inset on the chest.
 T badge=chest.move({0,.108f,.382f});
 for(float s:{-1.f,1.f}){
  auto plate=[&](V a,V b,V c,V d){
   V n=badge.z;quad({badge.at(a),n},{badge.at(b),n},{badge.at(c),n},{badge.at(d),n},Porcelain);
  };
  plate({s*.01f,-.020f,0},{s*.103f,.032f,0},{s*.103f,-.072f,0},{s*.01f,-.125f,0});
  if(s>0)plate({0,.004f,0},{.105f,.057f,0},{0,.113f,0},{-.105f,.057f,0});
 }
 tube(chest.move({0,.409f,0}).rx(pi*.5f),.25f,.235f,Carbon);
 for(float s:{-1.f,1.f}){
  T foot=base.move({s*.305f,.17f,s*.034f}).ry(.12f*s);
  box(foot.move({0,-.09f,.074f}),{.49f,.142f,.716f},.064f,Boot,2);
  box(foot.move({0,.025f,.058f}),{.496f,.254f,.70f},.098f,Red,3);
  box(foot.move({0,.025f,.409f}),{.262f,.045f,.013f},.006f,Panel);
  box(foot.move({0,.332f,0}),{.34f,.485f,.382f},.091f,Carbon,3);
  tube(foot.move({0,.304f,.186f}),.153f,.119f,Chrome);
  tube(foot.move({0,.304f,.255f}),.126f,.036f,Scarlet);
  tube(foot.move({0,.49f,0}).rx(pi*.5f),.201f,.085f,Edge);
  T arm=chest.move({s*.546f,.137f,.012f});
  float wave=s>0?ramp(3.02f,3.98f,t)*(1-ramp(5.15f,6.1f,t)):0;
  tube(arm.ry(s*pi*.5f),.193f,.29f,Carbon);
  arm=arm.rz(s*(.19f+.072f*sinf(2.5f*t+s)+wave*1.22f)).rx(-.18f);
  box(arm.move({s*.065f,-.061f,0}),{.302f,.354f,.433f},.126f,Red,3);
  tube(arm.move({s*.207f,-.05f,0}).ry(s*pi*.5f),.098f,.038f,Porcelain);
  tube(arm.move({.04f*s,-.251f,0}).rx(pi*.5f),.119f,.328f,Chrome);
  T elbow=arm.move({.045f*s,-.356f,0});
  tube(elbow,.137f,.307f,Carbon);
  tube(elbow.move({0,0,.151f}),.076f,.04f,Edge);
  T hand=elbow.rz(s*(-.26f+wave*(1.85f+.31f*sinf(9*t)))).rx(-.45f);
  box(hand.move({0,-.193f,0}),{.289f,.29f,.332f},.082f,Scarlet,3);
  tube(hand.move({0,-.34f,0}).rx(pi*.5f),.15f,.085f,Boot);
  box(hand.move({0,-.456f,0}),{.286f,.238f,.272f},.093f,Carbon,2);
  for(int i=-1;i<=1;++i){
   box(hand.move({i*.096f,-.544f-.044f*wave,.075f}),{.087f,.168f+.094f*wave,.172f},.039f,Edge,3);
  }
  box(hand.move({-s*.164f,-.458f,.087f}).rz(-s*.45f),{.11f,.175f,.141f},.052f,Edge,3);
 }
 float tilt=.265f*(1-wake)-.052f*sinf(2.55f*t)-.044f*look+.115f*ramp(5.18f,5.9f,t);
 float yaw=-.48f+.27f*wake+.369f*look-.115f*ramp(4.65f,5.96f,t);
 T head=chest.move({0, .468f, .025f}).ry(yaw).rx(tilt).rz(-.115f+.145f*wake+.088f*sinf(t*2.7f)).move({0,.652f,0});
 headP=head.p;faceAxes=head;
 box(head,{1.759f,1.30f,1.244f},.298f,Red,6);
 box(head.move({0,0,-.221f}),{1.63f,1.237f,.136f},.065f,Boot,3);
 box(head.move({0,0,.084f}),{1.787f,1.33f,1.158f},.28f,Scarlet,6);
 box(head.move({0,-.012f,.51f}),{1.677f,1.091f,.418f},.208f,Carbon,5,.051f);
 box(head.move({0,-.008f,.549f}),{1.604f,1.016f,.385f},.19f,Glass,6,.067f);
 float blink=1-.96f*expf(-sq((t-3.02f)/.073f))-.96f*expf(-sq((t-5.22f)/.081f));
 float eyeOpen=.025f+.327f*blink*ramp(1.31f,1.72f,t);
 for(float s:{-1.f,1.f}){
  eyeShift=.042f*sinf(3.43f*t)*(1-look);eyeLevel=.012f+.026f*sinf(t*3);eyeSize=eyeOpen;
  float x=.298f*s+eyeShift;
  T eye=head.move({x,eyeLevel,.806f}).ry(x*.18f).rz(-s*.031f);
  eye.z=eye.z*.24f;
  box(eye,{.157f,eyeOpen,.16f},.075f,Eye,6);
  T ear=head.move({s*.869f,.012f,.001f}).ry(s*pi*.5f);
  tube(ear,.317f,.164f,Boot,40);
  tube(ear.move({0,0,.071f}),.267f,.097f,Chrome,40);
  tube(ear.move({0,0,.127f}),.205f,.060f,Red,36);
  tube(ear.move({0,0,.16f}),.122f,.012f,Carbon,24);
  tube(ear.move({0,0,.168f}),.069f,.012f,Amber,24);
  for(int j=0;j<3;++j)box(head.move({s*(.50f+j*.059f),-.56f,.534f}).rz(.28f*s),{.027f,.069f,.15f},.012f,Carbon);
 }
 T aerial=head.move({-.52f,.597f,-.172f}).rz(.26f+.046f*sinf(6*t));
 tube(aerial.rx(-pi/2),.093f,.172f,Boot);
 tube(aerial.move({0,.168f,0}).rx(-pi/2),.027f,.214f,Chrome);
 box(aerial.move({0,.296f,0}),V(.149f),.074f,Red,5);
 box(aerial.move({0,.31f,0}),V(.137f),.068f,Hot,4);
}
void hangar(){
 T world={{0,0,0}};
 for(float s:{-1.f,1.f}){
  T wall=world.move({s*3.86f,2.50f,-3.6f});
  box(wall,{.46f,5.1f,11.50f},0,Panel);
  for(int j=0;j<5;++j){
   T strut=world.move({s*3.16f,0,1.66f-j*2.39f});
   box(strut.move({0,2.20f,0}),{.466f,4.4f,.69f},.062f,Iron);
   box(strut.move({-s*.23f,1.9f,.04f}),{.18f,3.8f,.383f},.03f,Edge);
   box(strut.move({-s*.309f,1.87f,.21f}),{.097f,2.72f,.101f},.025f,j%2?Hot:Lamp);
   box(strut.move({-s*.56f,3.68f,0}).rz(s*.861f),{.416f,1.955f,.738f},.037f,Panel);
   box(strut.move({-s*.61f,3.568f,.381f}).rz(s*.861f),{.074f,1.36f,.053f},.019f,Hot);
   for(int k=0;k<4;++k){
    T pipe=strut.move({s*.265f,1.02f+.217f*k,0});
    tube(pipe,.072f,2.46f,Edge,12);
   }
   for(float h:{.5f,1.02f})tube(strut.move({-s*.49f,h,-1.19f}),.047f,2.389f,Edge,10);
   box(strut.move({-s*.49f,.543f,-.41f}),{.08f,1.072f,.095f},.01f,Edge);
   if(s>0)box(strut.move({-3.16f,4.42f,0}),{6.56f,.395f,.76f},.056f,Iron);
  }
  T door=world.move({s*(.012f+opened*3.62f),0,1.94f});
  auto slab=[&](float x,float y,float z,float w,float h,float d,float r,Material m){
   box(door.move({s*x,y,z}),{w,h,d},r,m,2);
  };
  slab(2.31f,2.25f,0,4.61f,4.5f,.424f,.052f,Iron);
  slab(.164f,2.21f,.197f,.263f,4.38f,.272f,.049f,Edge);
  slab(.063f,2.21f,.343f,.051f,4.33f,.027f,.009f,Hot);
  slab(.369f,2.21f,.215f,.155f,4.36f,.085f,.018f,Carbon);
  for(int i=0;i<3;++i){
   float yc=.34f+1.61f*i;
   slab(2.13f,yc,.257f,3.30f,1.53f,.217f,.061f,Panel);
   slab(2.15f,yc,.36f,3.03f,1.276f,.065f,.029f,Iron);
   for(float f:{-1.f,1.f}){
    slab(2.146f,yc+f*.542f,.394f,2.789f,.04f,.031f,.009f,Edge);
    for(int k=0;k<5;++k){
     T rivet=door.move({s*(.612f+k*.73f),yc+f*.655f,.374f});
     tube(rivet,.045f,.021f,Chrome,8);
     tube(rivet.move({0,0,.014f}),.022f,.012f,Carbon,6);
    }
   }
   for(int k=0;k<6;++k)slab(2.78f,yc-.342f+k*.135f,.395f,.926f,.061f,.035f,.011f,Vent);
   slab(.816f,yc,.397f,.224f,.797f,.058f,.025f,Carbon);
   slab(.816f,yc,.433f,.079f,.585f,.029f,.013f,i==1?Signal:Hot);
   box(door.move({s*1.249f,yc,.416f}).rz(-s*.453f),{.215f,1.23f,.124f},.036f,Panel);
   box(door.move({s*1.249f,yc,.482f}).rz(-s*.453f),{.046f,.854f,.018f},.008f,Paint);
  }
  float unlock=ramp(.21f,.73f,timeS);
  for(float yc:{1.12f,2.735f}){
   slab(.473f+unlock*.893f,yc,.46f,.933f,.317f,.233f,.041f,Edge);
   slab(.457f+unlock*.893f,yc,.582f,.749f,.194f,.027f,.009f,Carbon);
   for(int k=0;k<4;++k)box(door.move({s*(.214f+unlock*.893f+.15f*k),yc,.599f}).rz(-s*.446f),{.07f,.168f,.015f},.006f,k==3?Signal:Paint);
  }
  for(int j=0;j<6;++j)slab(.377f,j*.669f+.37f,.319f,.161f,.155f,.137f,.022f,Edge);
  T pillar=world.move({s*3.26f,2.09f,2.67f});
  box(pillar,{.768f,4.239f,.83f},.079f,Iron);
  box(pillar.move({-s*.278f,0,.413f}),{.152f,3.915f,.099f},.021f,Carbon);
  box(pillar.move({-s*.278f,0,.468f}),{.065f,3.13f,.043f},.014f,Lamp);
  for(int j=0;j<7;++j)box(pillar.move({0,j*.57f-1.727f,.209f}),{.79f,.122f,.633f},.028f,Panel);
  for(int j=0;j<8;++j){
   T curb=world.move({s*2.187f,.032f,4.05f-j*1.82f});
   box(curb,{.266f,.065f,1.739f},.018f,Iron);
   box(curb.move({0,.028f,0}),{.053f,.023f,1.302f},.006f,Hot);
  }
  T bay=world.move({s*2.085f,1.91f,-4.73f});
  box(bay,{1.037f,3.92f,.759f},.083f,Iron);
  for(float q:{-.31f,.31f}){
   box(bay.move({s*q,0,.39f}),{.129f,3.55f,.15f},.041f,Carbon);
   box(bay.move({s*q,0,.479f}),{.064f,3.264f,.05f},.02f,Hot);
  }
  for(int j=0;j<8;++j)box(bay.move({0,-1.56f+j*.45f,.359f}),{.455f,.218f,.136f},.019f,Panel);
 }
 box(world.move({0,2.3f,-8.71f}),{7.95f,5.10f,.39f},0,Iron);
 box(world.move({0,4.70f,-3.72f}),{8.f,.35f,12.41f},0,Panel);
 for(int j=0;j<13;++j)box(world.move({0,.15f+j*.347f,-8.35f}),{6.9f,.202f,.203f},.018f,Panel);
 for(float s:{-1.f,1.f}){
  box(world.move({1.47f*s,2.21f,-8.201f}),{.151f,3.792f,.109f},.025f,Hot);
  box(world.move({2.29f*s,3.824f,-3.58f}),{.186f,.165f,1.735f},.03f,Lamp);
 }
 box(world.move({0,4.337f,2.724f}),{8.53f,.706f,.995f},.033f,Iron);
 box(world.move({0,4.103f,3.182f}),{4.538f,.062f,.195f},.026f,Hot);
}
struct Camera {
 V eye,right,up,forward;
 float f;
 Camera(V from,V focus,float lens,V upHint={0,1,0}):eye(from),forward(unit(focus-from)),f(lens){
  right=unit(cross(forward,upHint));up=cross(right,forward);
 }
 V ray(float x,float y)const{return forward+right*((x-W/2)/f)+up*((H/2-y)/f);}
 V project(V a)const{
  V d=a-eye;float z=dot(d,forward);
  return {W*.5f+f*dot(d,right)/z,H*.5f-f*dot(d,up)/z,z};
 }
};
struct Pixel{float z=0;V n;Material mat=Iron;};
constexpr int band=24;
struct Raster{
 struct Job{V a,b,c,n,m,l;Material mat;};
 Camera cam;
 int size,w,h;
 vector<Pixel> p;
 vector<vector<Job>> jobs;
 Raster(Camera c,int ss):cam(c),size(ss),w(W*size),h(H*size),p(w*h),jobs((h+band-1)/band){}
 void draw(bool mirror){
  for(const Face &face:scene){
   V eye=cam.eye;
   if(mirror)eye.y*=-1;
   if(dot(face.a.n+face.b.n+face.c.n,eye-face.a.p)<-.09f)continue;
   auto project=[&](V a){
    if(mirror)a.y*=-1;
    V q=cam.project(a);q.x=q.x*size-.5f;q.y=q.y*size-.5f;return q;
   };
   V a=project(face.a.p),b=project(face.b.p),c=project(face.c.p);
   if(min({a.z,b.z,c.z})<.12f||min({a.x,b.x,c.x})>=w||max({a.x,b.x,c.x})<0)continue;
   int lo=max(0,int(ceilf(min({a.y,b.y,c.y})))),hi=min(h-1,int(floorf(max({a.y,b.y,c.y}))));
   if(hi<lo)continue;
   a.z=1/a.z;b.z=1/b.z;c.z=1/c.z;
   for(int k=lo/band;k<=hi/band;++k)jobs[k].push_back({a,b,c,face.a.n*a.z,face.b.n*b.z,face.c.n*c.z,face.m});
  }
  #pragma omp parallel for schedule(dynamic)
  for(int k=0;k<int(jobs.size());++k){
   for(auto &t:jobs[k]){
    V a=t.a,b=t.b,c=t.c;
    int x0=max(0,int(ceilf(min({a.x,b.x,c.x})))),x1=min(w-1,int(floorf(max({a.x,b.x,c.x}))));
    int y0=max(k*band,int(ceilf(min({a.y,b.y,c.y})))),y1=min((k+1)*band-1,int(floorf(max({a.y,b.y,c.y}))));
    float det=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
    if(fabsf(det)<1.e-6f)continue;
    float ux=(c.y-a.y)/det,uy=(a.x-c.x)/det,vx=(a.y-b.y)/det,vy=(b.x-a.x)/det;
    for(int y=y0;y<=y1;++y){
     float u=ux*(x0-a.x)+uy*(y-a.y),v=vx*(x0-a.x)+vy*(y-a.y);
     auto ptr=&p[y*w+x0];
     for(int x=x0;x<=x1;++x,u+=ux,v+=vx,++ptr){
      if(u<-.00004f||v<-.00004f||u+v>1.00004f)continue;
      float z=a.z+u*(b.z-a.z)+v*(c.z-a.z);
      if(z<=ptr->z)continue;
      *ptr={z,t.n*(1-u-v)+t.m*u+t.l*v,t.mat};
     }
    }
   }
  }
 }
};
float stripe(float v,float w){return 1.f/(1+pow4(v/w));}
float spot(float v){v=clamp1(v);return pow8(v)*pow8(v);}
float halo(float d){return 1/(1+d);}
V lighting(Material mat,V p,V n,V view,float ao){
 static const V albedo[]={
  {.044f,.054f,.069f},{.104f,.129f,.16f},{.18f,.211f,.241f},
  {.018f,.021f,.029f},{.347f,.388f,.443f},{.46f,.012f,.011f},
  {.77f,.017f,.015f},{.013f,.014f,.02f},{.004f,.008f,.014f},
  {.748f,.66f,.49f}};
 static const V key=unit({-.72f,.96f,.56f}),fill=unit({.82f,.42f,.018f}),rim=unit({-.46f,.63f,-1});
 if(mat==Hot)return {4.7f,.111f,.026f};
 if(mat==Lamp)return {5.f,2.52f,.99f};
 if(mat==Eye)return V(4.5f,3.69f,2.218f)*on;
 if(mat==Amber)return V(2.82f,.51f,.065f)*(.23f+.77f*on);
 if(mat==Signal)return V(4.5f,.107f,.012f)*(.14f+.86f*sq(cosf(timeS*6)));
 bool robot=(mat>=Red&&mat<=Porcelain)||fabsf(p.x)<1.9f&&fabsf(p.z)<1.28f;
 V base=mat==Vent?V(.007f):mat==Paint?V(.74f,.289f,.057f):albedo[mat];
 float edge=1-clamp1(dot(n,view));
 V r=n*(2*dot(n,view))-view;
 float sky=n.y*.5f+.5f;
 float k=clamp1(dot(n,key)),side=clamp1(dot(n,fill)),back=clamp1(dot(n,rim));
 float under=1;
 if(robot){
  float dr=sq(p.x-headP.x)+sq(p.z-headP.z);
  under=1-.76f*ramp(headP.y-.42f,headP.y-.72f,p.y)*ramp(.19f,1.53f,p.y)*halo(dr*2.7f);
  under*=.44f+.56f*ramp(0,.35f,p.y);
 }
 float light=robot?(.09f+.91f*ramp(.02f,.78f,opened)):1;
 V white={1,.803f,.624f},cold={.401f,.666f,1};
 V ambient=V(.025f,.034f,.062f)+V(.154f,.183f,.237f)*sky;
 V d=ambient+(white*(1.448f*k)+cold*(.64f*side))*light*under;
 d+=V(2.69f,.178f,.058f)*(back*back+.09f)*(.59f+.41f*opened);
 float redlight=halo(sq((fabsf(p.x)-opened*3.62f)*2.1f)+sq((p.z-2.37f)*2.5f));
 d+=V(1.63f,.033f,.016f)*redlight;
 V color=base*d*ao;
 float gloss=mat==Glass?.102f:(mat==Chrome?.93f:mat==Red||mat==Scarlet?.56f:.193f);
 if(mat==Carbon||mat==Boot)gloss=.085f;
 V spec=white*(spot(dot(r,key))*.96f)+cold*(spot(dot(r,fill))*.71f);
 float strip= stripe(r.y-.598f+.113f*r.x,.099f)*stripe(r.x+.54f,.466f);
 spec+=white*(strip*1.72f);
 spec+=cold*(.79f*stripe(r.x-.812f,.073f)*stripe(r.y-.182f,.455f));
 spec+=V(1,.785f,.52f)*(1.36f*stripe(r.x+.879f,.049f)*stripe(r.y-.28f,.61f));
 spec+=V(1,.199f,.043f)*(2.38f*stripe(r.z+.486f,.17f)*stripe(r.y-.243f,.933f));
 float fresnel=pow4(edge);
 spec+=V(.97f,.085f,.027f)*(fresnel*2.2f+1.53f*spot(dot(r,rim)));
 if(mat==Glass){
  V f=p-headP;
  float dx=fabsf(dot(f,faceAxes.x)-eyeShift)-.298f;
  float dy=max(0.f,fabsf(dot(f,faceAxes.y)-eyeLevel)-max(0.f,eyeSize*.5f-.072f));
  color+=V(.12f,.079f,.043f)*(on*ramp(0,.29f,eyeSize)*halo(132.f*(dx*dx+dy*dy)));
  color+=cold*(.022f*ramp(-.16f,.69f,r.y)+.078f*fresnel);
  spec+=V(.55f,.752f,1.f)*(.92f*stripe(r.y-.337f+.19f*r.x,.073f)*stripe(r.x+.51f,.241f));
 }
 if(!robot){
  float grain=textureNoise(int((p.x+p.z)*391),int(p.y*542));
  float bands=textureNoise(int(p.x*39+p.z*39),int(p.y*45));
  color=color*((.68f+grain*.26f+bands*.19f)*(mat==Paint?.87f:.58f));
  spec=spec*(.28f+.24f*grain);
 }
 color+=spec*(max(.068f,light)*gloss*ao*under);
 if(!robot){
  float depth=ramp(1.81f,-7.f,p.z);
  float hot=halo(.77f*sq(p.x)+.421f*sq(p.y-1.6f));
  color=mix(color,V(.472f,.018f,.006f),depth*(.134f+.52f*hot));
  color+=V(.57f,.016f,.005f)*(redlight*.173f);
 }
 return color;
}
float occlusion(const Raster& b,int x,int y,float z,V n){
 float occ=0;
 int radius=min(28,max(4,int(b.cam.f*.068f/z)));
 int idx=(y*b.size)*b.w+x*b.size;
 if(x<radius||x>=W-radius||y<radius||y>=H-radius)return 1;
 float sx=dot(n,b.cam.right),sy=-dot(n,b.cam.up),sz=-dot(n,b.cam.forward);
 for(int i=0;i<8;i++){
  int r=i<4?radius:max(2,radius/3);
  int dx=i<4?(i&1?r:-r):(i>=6?0:i&1?r:-r);
  int dy=i<4?(i&2?r:-r):(i>=6?i&1?r:-r:0);
  float inv=b.p[idx+(dy*b.w+dx)*b.size].z;
  if(inv<=0)continue;
  float dz=z-1/inv;
  if(fabsf(dz)>.30f)continue;
  float v=(dx*sx+dy*sy)*z/b.cam.f+dz*sz;
  occ+=clamp1((v-.007f)/(r*z/b.cam.f+.016f))*(1-fabsf(dz)*3.18f);
 }
 return max(.29f,1-occ*.116f);
}
vector<V> reflected(W*H),rgb(W*H);
vector<float> depth(W*H);
vector<uint32_t> bgra(W*H);
V floorColor(V p,V d,int x,int y){
 float grain=textureNoise(int(p.x*563),int(p.z*738));
 float wet=textureNoise(int(p.x*28),int(p.z*176));
 float rough=.82f+grain*.14f+.17f*wet;
 float longDist=fabsf(p.z)*.25f;
 float stretch=1.6f+longDist*3.1f;
 V reflection;
 int dx=int((grain-.5f)*3.6f),dy=int((wet-.5f)*stretch*4);
 for(int k=-3;k<=3;k++){
  int yy=clamp(y+dy+int(k*stretch),0,H-1),xx=clamp(x+dx+(k%2),0,W-1);
  reflection+=reflected[yy*W+xx]*(k==0?.28f:.12f);
 }
 float foot1=sq((fabsf(p.x)-.303f)/.311f)+sq((p.z-.083f)/.489f);
 float contact=(1-.918f*halo(sq(foot1)))*(1-.716f*halo(sq(p.x*.803f)+sq(p.z*.935f)));
 contact*=1-.56f*halo(sq((p.z-2.03f)*2.48f))*ramp(3.62f*opened-.12f,3.62f*opened+.12f,fabsf(p.x));
 float tileX=fabsf(remainderf(p.x+.735f,1.47f)),tileZ=fabsf(remainderf(p.z+.51f,1.08f));
 float seam=min(tileX,tileZ);
 V base=V(.031f,.037f,.052f)*(.71f+wet*.22f+grain*.225f);
 if(fabsf(fabsf(p.x)-1.81f)<.043f&&wet>.07f)base=V(.28f,.135f,.054f);
 if(seam<.012f)base=V(.002f);
 else if(seam<.018f)base=V(.107f,.115f,.135f);
 float amount=.12f+.51f*pow4(1-fabsf(d.y));
 V c=base+reflection*(rough*amount);
 c+=V(.221f,.008f,.002f)*halo(sq((fabsf(p.x)-opened*3.62f)*4.29f)+sq((p.z-2.21f)*1.58f));
 c+=V(.11f,.017f,.004f)*halo(sq(p.x*1.1f)+sq((p.z+1.2f)*.535f));
 return c*(contact*(seam<.012f?.26f:1));
}
void paint(Raster& b,bool mirror){
 const auto& cam=b.cam;
 int ss=b.size;
 #pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;++y)for(int x=0;x<W;++x){
  int idx=y*W+x;
  V d=cam.ray(x+.5f,y+.5f),view=-unit(d);
  float ground=d.y<-.001f?-cam.eye.y/d.y:500.f;
  if(mirror&&ground>22){reflected[idx]={};continue;}
  V sum;
  const auto& first=b.p[y*ss*b.w+x*ss];
  int samples=ss*ss;
  if(ss==2){
   const Pixel *ptr=&first;
   bool same=true;
   for(int j:{1,b.w,b.w+1})same&=ptr[j].mat==ptr->mat&&fabsf(ptr[j].z-ptr->z)<.001f&&dot(ptr[j].n-ptr->n,ptr[j].n-ptr->n)<.001f*ptr->z*ptr->z;
   if(same||first.z==0&&ptr[1].z+ptr[b.w].z+ptr[b.w+1].z==0)samples=1;
  }
  for(int i=0;i<samples;++i){
   const auto& pix=b.p[(y*ss+i/ss)*b.w+x*ss+i%ss];
   float z=pix.z>0?1/pix.z:200.f;
   V p=cam.eye+d*z,normal=unit(pix.n);
   if(mirror){
    p.y*=-1;view.y*=-1;
    if(z<ground-.017f||pix.z==0)continue;
   }
   V c;
   if(!mirror&&z>ground){
    z=ground;
    c=floorColor(cam.eye+d*z,-view,x,y);
   } else if(pix.z>0){
    float ao=mirror?1:occlusion(b,x,y,z,normal);
    c=lighting(pix.mat,p,normal,view,ao);
   } else c=V(.031f,.017f,.023f);
   if(!mirror&&i==0)depth[idx]=z;
   sum+=c;
  }
  (mirror?reflected:rgb)[idx]=sum/float(samples);
 }
}
float tonemap(float x){
 x=max(0.f,x);
 return sqrtf(clamp1((x*(2.51f*x+.03f))/(x*(2.43f*x+.59f)+.14f)));
}
void finish(const Camera& cam,int frame){
 float focus=dot(headP-cam.eye,cam.forward)-.44f;
 #pragma omp parallel for schedule(static)
 for(int y=0;y<H;++y)for(int x=0;x<W;++x){
  int idx=y*W+x;
  float z=depth[idx],dof=clamp1((z-focus-.46f)/4.3f);
  float radius=dof*(1.75f+3.8f*opened);
  V c=rgb[idx];
  if(radius>.8f&&x>8&&x<W-8&&y>8&&y<H-8){
   float count=1;
   static const float points[][2]={{.1f,.57f},{-.42f,.52f},{-.69f,-.21f},{-.34f,-.49f},{.39f,-.41f},{.718f,.05f},{.96f,-.33f},{.73f,.62f},{.253f,.953f},{-.618f,.797f},{-.96f,.07f},{-.734f,-.693f},{-.119f,-.978f},{.553f,-.811f}};
   for(auto& q:points){
    int i=idx+int(roundf(q[0]*radius))+W*int(roundf(q[1]*radius));
    if(depth[i]<focus+.03f)continue;
    c+=rgb[i];count++;
   }
   c=c/count;
  }
  float sx=(x-W/2.f)/W,sy=(y-H/2.f)/H;
  float vignette=1-.88f*(sx*sx+sy*sy);
  c=c*(vignette*1.14f);
  float grain=(textureNoise(x+frame*673,y+frame*381)-.5f)*3.1f;
  auto channel=[&](float a){return unsigned(clamp(tonemap(a)*255.f+grain,0.f,255.f));};
  bgra[idx]=0xff000000u|(channel(c.x)<<16)|(channel(c.y)<<8)|channel(c.z);
 }
}
void render(int frame){
 timeS=frame/24.f;
 float u=timeS/6.f,travel=smooth(.04f+.95f*u);
 opened=ramp(.57f,2.49f,timeS);
 on=.015f+.985f*ramp(1.26f,1.57f,timeS);
 scene.clear();bot();hangar();
 V eye={-.94f+.99f*travel,1.136f+.617f*travel,9.351f-5.302f*travel};
 V aim={.01f,1.613f+.362f*smooth(u),.09f};
 Camera cam(eye,aim,1145+69*travel);
 {Raster r(cam,1);r.draw(true);paint(r,true);}
 {Raster r(cam,2);r.draw(false);paint(r,false);}
 finish(cam,frame);
}
int main(int argc,char **argv){
 omp_set_num_threads(min(5,omp_get_max_threads()));
 int first=argc>1?atoi(argv[1]):0,last=argc>1?first+1:144;
 if(first<0||last>144)return 2;
 scene.reserve(110000);
 for(int frame=first;frame<last;++frame){
  render(frame);
  if(fwrite(bgra.data(),4,W*H,stdout)!=size_t(W*H))return 1;
 }
 return 0;
}
