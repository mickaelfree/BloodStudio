// SPDX-License-Identifier: GPL-3.0-only
// RUBY • typographic compositor. All times are seconds. Coordinates are in a 1280 × 720 stage.
#include "data.hpp"
#include <cairo/cairo.h>
#include <pango/pangocairo.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <string>
#include <cstdio>
#include <cstdlib>
using namespace std;
cairo_t* c;
using Img=cairo_surface_t*;
const int W=1280,H=720;
const int paper=0xffd0c0,ink=0x050102,red=0xff3826,grey=0xc17667,taupe=0x8b3126,rose=0xff6952;
double sat(double x){return max(0.,min(x,1.));}
double ramp(double a,double b,double t){double x=sat((t-a)/(b-a));return x*x*(3-2*x);}
void color(int co,double a=1){cairo_set_source_rgba(c,(co>>16)/255.,((co>>8)&255)/255.,(co&255)/255.,a);}
void block(double x,double y,double w,double h,int co,double a=1){color(co,a);cairo_rectangle(c,x,y,w,h);cairo_fill(c);}
void edge(double x,double y,double w,double h,double r){
 cairo_new_sub_path(c);cairo_arc(c,x+w-r,y+r,r,-M_PI_2,0);cairo_arc(c,x+w-r,y+h-r,r,0,M_PI_2);
 cairo_arc(c,x+r,y+h-r,r,M_PI_2,M_PI);cairo_arc(c,x+r,y+r,r,M_PI,3*M_PI_2);cairo_close_path(c);
}
void card(double x,double y,double w,double h,double r,int co,double a=1){color(co,a);edge(x,y,w,h,r);cairo_fill(c);}
void border(double x,double y,double w,double h,double r,int co,double a=1,double thickness=1.5){color(co,a);edge(x,y,w,h,r);cairo_set_line_width(c,thickness);cairo_stroke(c);}
void line(double x,double y,double xx,double yy,int co,double a=1,double thickness=1){color(co,a);cairo_move_to(c,x,y);cairo_line_to(c,xx,yy);cairo_set_line_width(c,thickness);cairo_stroke(c);}
void dot(double x,double y,double r,int co,double a=1){color(co,a);cairo_arc(c,x,y,r,0,2*M_PI);cairo_fill(c);}
void text(string s,double x,double y,double size,int co,int weight=700,double anchor=0,bool mono=false,double tracking=0,double opacity=1){
 PangoLayout* layout=pango_cairo_create_layout(c);
 PangoFontDescription* f=pango_font_description_new();pango_font_description_set_family(f,mono?"Liberation Mono":"Liberation Serif");
 pango_font_description_set_weight(f,(PangoWeight)weight);pango_font_description_set_absolute_size(f,size*PANGO_SCALE);
 pango_layout_set_font_description(layout,f);pango_layout_set_text(layout,s.c_str(),-1);
 auto attrs=pango_attr_list_new();pango_attr_list_insert(attrs,pango_attr_letter_spacing_new(tracking*PANGO_SCALE));pango_layout_set_attributes(layout,attrs);
 int w,h;pango_layout_get_pixel_size(layout,&w,&h);color(co,opacity);cairo_move_to(c,round(x-anchor*w),round(y-h/2.));pango_cairo_show_layout(c,layout);
 pango_attr_list_unref(attrs);pango_font_description_free(f);g_object_unref(layout);
}
Img image(string file){
 static map<string,Img> cache;
 if(cache.count(file))return cache[file];
 if(cache.size()>12){for(auto [k,v]:cache)cairo_surface_destroy(v);cache.clear();}
 auto s=cairo_image_surface_create_from_png(file.c_str());
 if(cairo_surface_status(s)!=CAIRO_STATUS_SUCCESS){fprintf(stderr,"Missing %s\n",file.c_str());exit(1);}
 cache[file]=s;return s;
}
void pict(string file,double x,double y,double w,double h,double alpha=1){
 Img s=image(file); cairo_save(c);cairo_translate(c,x,y);cairo_scale(c,w/cairo_image_surface_get_width(s),h/cairo_image_surface_get_height(s));
 cairo_set_source_surface(c,s,0,0);cairo_pattern_set_filter(cairo_get_source(c),CAIRO_FILTER_GOOD);cairo_paint_with_alpha(c,alpha);cairo_restore(c);
}
void star(double x,double y,double r,int co){
 cairo_new_path(c);
 for(int i=0;i<10;i++){double a=i*M_PI/5-M_PI/2,r0=r*(i%2?.49:1);cairo_line_to(c,x+r0*cos(a),y+r0*sin(a));}cairo_close_path(c);color(co);cairo_fill(c);
}
string num(double d,int n=0){char out[40];snprintf(out,sizeof out,"%.*f",n,d);return out;}
double out(double u){return 1-pow(1-sat(u),4);}
void cap(string s,double x,double y,int col,int size=20,double anchor=0){
 text(s,x,y,size,col,700,anchor,true,.4);
}
#include <vector>
#include <cstdint>
const int fire=0xff200e,wh=0xffddd8;
double ease(double t){return .5-.5*cos(M_PI*sat(t));}
double frac(double v){return v-floor(v);}
double rnd(double s){return frac(sin(29.122*s+1.771)*47293.19);}
void type(string s,double x,double y,double size,int co=red,double alpha=1,double ratio=.83,double anchor=.5,int weight=400){
 auto l=pango_cairo_create_layout(c);
 auto f=pango_font_description_new();pango_font_description_set_family(f,"Liberation Serif");
 pango_font_description_set_weight(f,(PangoWeight)weight);
 pango_font_description_set_absolute_size(f,size*PANGO_SCALE);
 pango_layout_set_font_description(l,f);pango_layout_set_text(l,s.c_str(),-1);
 int width,height;pango_layout_get_pixel_size(l,&width,&height);
 cairo_save(c);cairo_translate(c,x,y);
 double fit=min(ratio,1148./max(1,width));
 cairo_scale(c,fit,1);color(co,alpha);cairo_move_to(c,-width*anchor,-height*.5);
 pango_cairo_show_layout(c,l);cairo_restore(c);
 pango_font_description_free(f);g_object_unref(l);
}
void halo(double x,double y,double r,int co,double a,double sy=1){
 cairo_save(c);cairo_translate(c,x,y);cairo_scale(c,1,sy);
 auto g=cairo_pattern_create_radial(0,0,0,0,0,r);
 double u=((co>>16)&255)/255.,v=((co>>8)&255)/255.,w=(co&255)/255.;
 cairo_pattern_add_color_stop_rgba(g,0,u,v,w,a);cairo_pattern_add_color_stop_rgba(g,.35,u,v,w,a*.52);
 cairo_pattern_add_color_stop_rgba(g,1,u,v,w,0);cairo_set_source(c,g);cairo_paint(c);cairo_pattern_destroy(g);cairo_restore(c);
}
void laser(double x,double y,double xx,double yy,double thickness=2,double a=1){
 line(x,y,xx,yy,fire,.2*a,thickness*4);line(x,y,xx,yy,red,a,thickness);
 line(x,y,xx,yy,paper,.82*a,thickness*.27);
}
void gem(double x,double y,double r){
 halo(x,y,r*3.1,fire,.44);
 auto g=cairo_pattern_create_radial(x-r*.39,y-r*.44,0,x,y,r);
 cairo_pattern_add_color_stop_rgb(g,0,1,.92,.72);
 cairo_pattern_add_color_stop_rgb(g,.18,1,.48,.26);
 cairo_pattern_add_color_stop_rgb(g,.54,.91,.12,.034);
 cairo_pattern_add_color_stop_rgb(g,.89,.48,.012,.002);
 cairo_pattern_add_color_stop_rgb(g,1,1,.35,.15);
 cairo_set_source(c,g);cairo_arc(c,x,y,r,0,2*M_PI);cairo_fill(c);cairo_pattern_destroy(g);dot(x-r*.32,y-r*.44,r*.113,wh);
}
void air(double t){
 block(0,0,W,H,ink);halo(605+100*sin(.6*t),336,790,0x740705,.265,.75);
 for(int i=0;i<58;i++){
   double x=1280*frac(rnd(i*77)+.002*t),y=720*frac(rnd(i+5.33)-t*(.008+.017*rnd(i)));
   double opacity=pow(.5+.5*sin(t*1.25+i),5)*.51;
   dot(x,y,.5+rnd(i*5)*1.5,red,opacity);
 }
}
void reflect(double t,int row){
 auto surface=cairo_get_target(c);cairo_surface_flush(surface);
 auto px=(uint32_t*)cairo_image_surface_get_data(surface);
 for(int y=row;y<H;y++){
  double v=(y-row)/double(H-row),a=.70*(1-.83*v);
  int sy=row-1-int( .94*(y-row)+v*(6*sin(y*.64+3*t)+6*sin(y*.89-5*t)) );
  sy=clamp(sy,0,row-1);
  int dx=int((1+10*v)*(sin(.29*y+3*t)+sin(.71*y-t)));
  for(int x=0;x<W;x++){
   double ring=hypot((x-640.)*.33,y-row+42.);
   double wave=sin(.22*ring-4*t)+.47*sin(.46*ring-7*t+3);
   int sx=clamp(x+dx+int((v*19+3)*wave),0,W-1);
   uint32_t b=px[W*clamp(sy+int(wave*v*6),0,row-1)+sx];
   int r=min(255,int((b>>16&255)*a+14+15*v+max(0.,wave-1.09)*112));
   px[y*W+x]=0xff000000|(r<<16)|(int((b>>8&255)*a*.69)<<8)|int((b&255)*a*.71);
  }
 }
 cairo_surface_mark_dirty(surface);
}
void word(double t,bool end=false){
 double k=out((t+.03)/.86);
 for(int i=0;i<14;i++){
   double x=i*102-10+sin(i+5*t)*5;
   block(x,0,52,510,0x7d0606,.09+.05*sin(i+4*t));
 }
 halo(640,419,654,fire,.30,.33);
 type("BLOODSTUDIO",640,324,185+23*k,red,k,.695+.036*ease(t/3));
 laser(16,445,1264,445,1.3,.55);
 reflect(t,448);
 if(end){
   block(0,480,W,240,ink,.68);
   cap("github.com/mickaelfree/BloodStudio",640,558,wh,34,.5);
   if(t>.47){star(395,636,18,red);cap("STAR THE PROJECT ON GITHUB",665,636,wh,26,.5);}
 }else{
   if(t>.38)cap("THREE AI AGENTS    /    ONE ROBLOX GAME",640,156,wh,25,.5);
   for(int i=0;i<98;i++){
     double f=t-.12-rnd(i)*.27,vy=90+rnd(i+94)*420;
     if(f>0 && f<vy/406.)dot(75+1120*rnd(i*7)+f*(rnd(i*3)-.5)*153,443-vy*f+406*f*f,1+rnd(i*4)*2.8,red,.8);
   }
 }
}
void world(double t){
 type("JUMP LAB",640,111,116,red,1,.82+.04*ease(t/5));
 double y[]={548,464,281};double x[]={242,609,1012};
 for(int i=0;i<3;i++){
  double width=i==0?298:i==1?240:218,xx=x[i],yy=y[i];
  halo(xx,yy,width*.72,fire,.36,.25);
  block(xx-width/2,yy,width,23,0x580b05);
  laser(xx-width/2,yy,xx+width/2,yy,5);line(xx-width/2,yy+22,xx+width/2,yy+22,red,.76,1.3);
  for(int j=0;j<7;j++)line(xx-width/2+12+j*10,yy+5,xx-width/2+5+j*10,yy+17,red,.5,3);
  cap(i==0?"START":i==1?"STEP":"FINISH",xx,yy+55,rose,23,.5);
 }
 double u=sat((t-.18)/1.53),h=0,xx=0,yy=0;
 if(t<1.95){
  xx=x[0]+u*(x[1]-x[0]);h=8-pow(sqrt(8.)-u*(sqrt(8.)+sqrt(3.)),2); yy=y[0]-h*16.8;
 }else{
  u=sat((t-1.95)/2.12);double v=min(u,.62);
  xx=x[1]+v*(x[2]-x[1]);h=8-pow(sqrt(8.)-v*sqrt(32.),2); yy=y[1]-h*16.66;
  for(double f=0;f<v;f+=.035)dot(x[1]+f*(x[2]-x[1]),y[1]-22-(8-pow(sqrt(8.)-f*sqrt(32.),2))*16.66,2.4,rose,.88);
 }
 gem(xx,yy-23,23);
 laser(1168,y[2],1168,y[1],1.3);for(int i=1;i<3;i++)laser(1156,y[i],1180,y[i],1.3);
 cap("11",1218,373,wh,30,.5);
 cap("JUMP HEIGHT   8 STUDS       /       FINAL STEP   11 STUDS",640,663,wh,23,.5);
}
void forks(double t){
 const char* names[]={"jump","hud","finish"};
 if(t<3.6){
   type("ONE COPY PER AGENT",640,107,93,red,1,.84);
   cap("JumpLab.project.json",267,364,wh,26,.5);
   for(int i=0;i<3;i++){
     double y=242+130*i,f=out((t-.12*i)/1.5);
     laser(459,362,545,362,2,.75);
     cairo_move_to(c,545,362);cairo_curve_to(c,705,362,590,y,800,y);
     color(red,.8);cairo_set_line_width(c,2);cairo_stroke(c);
     gem(545+255*f,362+(y-362)*ease(f),10);
     if(f>.91){block(837,y-29,277,59,0x630703);cap(string("--workspace ")+names[i],975,y,wh,22,.5);}
   }
   gem(460,362,10);cap("NEW AGENT COPY    →    CLI & MCP    →    COPY JSON",640,622,rose,26,.5);
 }else{
   double f=t-3.6;
   type("MCP",403,188,142,red,1,.87);type("or",640,192,87,wh,.88,.92);type("CLI",881,188,142,red,1,.87);
   string cmd="node agents/bloodstudio.mjs fork jump";
   cap("$ "+cmd.substr(0,min(cmd.size(),size_t(f*31)))+(int(t*4)%2?"_":""),111,342,wh,39);
   laser(109,410,110+1060*out(f/.52),410,2.7);
   if(f>.92)cap("node agents/bloodstudio.mjs config --workspace jump",110,485,rose,32);
   if(f>1.3)cap("Paste the JSON into your MCP client.",640,603,paper,30,.5);
 }
}
void code(double t){
 string name[]={"RAISE THE JUMP","ENLARGE THE HUD","SHORTEN THE FLASH"};
 string path[]={"Jump.server.luau","TrailGuide.client.luau","Victory.server.luau"};
 string left[]={"local JUMP_HEIGHT = ","label.TextSize = ","task.wait("};
 string from[]={"8","17","2"},to[]={"16","20","0.75"};
 int i=min(2,int(t/2.3));double u=t-i*2.3;
 type(name[i],640,172,103,red,1,.85);
 cap(path[i],640,294,rose,29,.5);
 double f=ease((u-.39)/.89);bool edited=u>=.84;
 string code=left[i]+(edited?to[i]:from[i])+(i==2?")":"");
 if(edited){double width=(to[i].size())*36;double x=640+code.size()*18-width-(i==2?36:0);block(x-5,365,width+9,81,red);}
 cap(code,640,405,wh,60,.5);
 if(f>0 && f<1){
   double y=325+170*f;laser(134,y,1146,y,3.8);halo(640,y,600,fire,.4,.06);
 }
 cap(edited?"edit_script    →    build_place":"read_script",640,570,rose,29,.5);
}
void results(double t){
 double z=out((t+.1)/.8);
 type("3 VERIFIED BUILDS",640,122,113,red,z,.82);
 string label[]={"JUMP","HUD","FINISH"};
 for(int i=0;i<3;i++){
   double x=253+i*387,f=out((t-.11*i)/1.52);
   laser(x-141,354,x-141+282*f,354,2.4);cap(label[i],x,295,rose,25,.5);
   type(num(f*elapsed[i],3)+" s",x,424,82,wh,1,.88);
 }
 cap("6.365 s OVERALL   /   ORIGINAL UNCHANGED",640,550,wh,28,.5);
 cap("ONE RUN   •   COPIES READY   •   FILE CHECK ONLY   •   PLAYTEST SEPARATELY",640,645,rose,20,.5);
}
void load(double t){
 type("8 MCP WORKERS",640,105,105,red,1,.87);
 double u=out(t/.5);
 for(int j=0;j<8;j++){
  double y=223+j*42, end=1104;
  cap("0"+to_string(j+1),129,y,rose,19);
  laser(189,y,189+(end-189)*u,y,1,.47);
  for(int n=0;n<3;n++){
   double a=frac(t*.52+j*.107+n/3.),x=190+915*a;
   if(x>190+915*u)continue;
   block(x-18,y-7,36,14,n==1?rose:red);halo(x,y,42,fire,.55,.44);
  }
 }
 cap("READ    →    EDIT    →    ROJO BUILD    →    CHECK",640,608,wh,27,.5);
 cap("JUMP LAB   /   LINUX   /   SCRIPTED LOAD   /   NO AI",640,666,rose,20,.5);
}
void rates(double t){
 type(num(bloodRate[3]/rustRate[3],2)+"×",640,153,206,red,1,.9);
 cap("THROUGHPUT   /   8 WORKERS",640,282,wh,28,.5);
 for(int i=0;i<2;i++){
  double y=357+i*116,rate=i==0?bloodRate[3]:rustRate[3];
  double size=rate/bloodRate[3]*1028*out((t-.05-i*.18)/1.31);
  cap(i?"Rustudio":"BloodStudio",125,y,wh,29);cap(num(rate,1)+" cycles/s",1153,y,i?wh:rose,29,1);
  block(125,y+29,1028,30,0x390807);block(125,y+29,size,30,i?0xff9f88:red);
  if(size>0)laser(125+size,y+29,125+size,y+59,3);
 }
 cap("Blood checks classes. Rustudio also loads the document.",640,608,paper,25,.5);
 cap("320 CYCLES PER VARIANT   /   LINUX   /   NO INFERENCE",640,666,rose,20,.5);
}
void ram(double t){
 type("PEAK MEMORY",640,105,114,red,1,.84);
 cap("8 MCP WORKERS    /    LINUX",640,213,wh,24,.5);
 for(int i=0;i<2;i++){
   double x=i?913:370,peak=i?rustRSS[3]:bloodRSS[3],v=out((t-.1*i)/1);
   cap(i?"RUSTUDIO":"BLOODSTUDIO",x,308,rose,28,.5);
   type(num(peak*v),x,413,165,i?paper:red,1,.93);cap("MiB",x,531,wh,36,.5);
 }
 laser(640,279,640,551,2,.75);
 cap("SAMPLED RSS    /    MCP + BUILD TOOLS    /    MODEL EXCLUDED",640,645,rose,23,.5);
}
void launch(double t){
 type("TRY JUMP LAB",640,156,130,red,1,.84);
 cap("AGENTS KIT    /    NODE.JS 24+ AND ROJO 7",640,285,wh,27,.5);
 string names[]={"LINUX","WINDOWS","macOS"},checks[]={"CLI + MCP TESTED","TEST PENDING","TEST PENDING"};
 for(int i=0;i<3;i++){
   double x=239+i*401;
   type(names[i],x,407,74,paper,out((t-i*.13)/.3),.86);
   laser(x-149,464,x+149,464,1.3);
   cap(checks[i],x,511,rose,22,.5);
 }
 cap("OPEN THE LAUNCHER    /    CONNECT YOUR OWN CLIENT",640,642,paper,24,.5);
}
// Separable low-resolution light scatter in two bands. No third-party footage.
using Grid=array<float,W/4*H/4>;
void blur(Grid& a,int r){
 static Grid temp;
 constexpr int w=W/4,h=H/4;
 float inv=1.f/(2*r+1);
 for(int y=0;y<h;y++){
   float sum=0;
   for(int x=-r;x<w;x++){
     if(x+r<w)sum+=a[y*w+x+r];
     if(x>r)sum-=a[y*w+x-r-1];
     if(x>=0)temp[y*w+x]=max(0.f,sum*inv);
   }
 }
 for(int x=0;x<w;x++){
   float sum=0;
   for(int y=-r;y<h;y++){
     if(y+r<h)sum+=temp[(y+r)*w+x];
     if(y>r)sum-=temp[(y-r-1)*w+x];
     if(y>=0)a[y*w+x]=max(0.f,sum*inv);
   }
 }
}
void glow(uint32_t* p,double opacity,bool title){
 static Grid a,b;
 constexpr int w=W/4,h=H/4;
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   int s=0;
   for(int j=0;j<4;j++)for(int i=0;i<4;i++)s+=max(0,int((p[(4*y+j)*W+x*4+i]>>16)&255)-62);
   a[y*w+x]=s/16.f;
 }
 blur(a,1);blur(a,1);b=a;
 blur(b,6);blur(b,5);
 for(int y=0;y<H;y++){
   int v=min(y/4,h-2);
   float fy=(y%4)*.25f;
   for(int x=0;x<W;x++){
     int i=y*W+x,u=min(x/4,w-2),k=v*w+u;float fx=(x%4)*.25f;
     auto interp=[&](Grid& z){return ((1-fx)*z[k]+fx*z[k+1])*(1-fy)+fy*((1-fx)*z[k+w]+fx*z[k+w+1]);};
     float g=(title?.56f:.41f)*interp(a)+(title?.60f:.49f)*interp(b);
     uint32_t q=p[i];
     int R=min(255,int(((q>>16&255)+g)*opacity)),G=min(255,int(((q>>8&255)+g*.136f)*opacity)),B=min(255,int(((q&255)+g*.066f)*opacity));
     p[i]=0xff000000|(R<<16)|(G<<8)|B;
   }
 }
}
void visual(double t){
 air(t);
 if(t<10)word(t-6);
 else if(t<15)world(t-10);
 else if(t<22)forks(t-15);
 else if(t<29)code(t-22);
 else if(t<35)results(t-29);
 else if(t<40)load(t-35);
 else if(t<46)rates(t-40);
 else if(t<50)ram(t-46);
 else if(t<52.6)launch(t-50);
 else word(t-52.6,true);
 double k=1;
 for(double edge:{10.,15.,22.,29.,35.,40.,46.,50.,52.6}){
   double gap=abs(t-edge);if(gap<.15)k=min(k,.18+.82*ease(gap/.15));
 }
 if(t>=55.7)k*=1-ease((t-55.7)/.3);
 auto surf=cairo_get_target(c);cairo_surface_flush(surf);
 glow((uint32_t*)cairo_image_surface_get_data(surf),k,t<10||t>=52.6);
 cairo_surface_mark_dirty(surf);
}
int main(int argc,char** argv){
 auto surf=cairo_image_surface_create(CAIRO_FORMAT_RGB24,W,H);
 c=cairo_create(surf);
 if(argc>=3){
   visual(atof(argv[1]));cairo_surface_write_to_png(surf,argv[2]);
 }else{
   for(int n=144;n<56*24;n++){
     visual(double(n)/24.);
     if(fwrite(cairo_image_surface_get_data(surf),4,W*H,stdout)!=size_t(W*H))return 1;
   }
 }
 cairo_destroy(c);cairo_surface_destroy(surf);
}
