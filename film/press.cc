// SPDX-License-Identifier: GPL-3.0-only
// Independent motion design. All times are seconds. Coordinates are in a 1280 × 720 stage.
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
const int paper=0xf6f2e8,ink=0x181716,red=0xdc1f3a,grey=0x65605b,taupe=0xc9c3b9,rose=0xff4a58;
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
 PangoFontDescription* f=pango_font_description_new();pango_font_description_set_family(f,mono?"Liberation Mono":"Noto Sans");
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
void title(string s,double x,double y,double size,int col,double ratio=.78,double anchor=0){
 cairo_save(c);cairo_translate(c,x,y);cairo_scale(c,ratio,1);
 text(s,0,0,size,col,950,anchor,false,-.055*size);cairo_restore(c);
}
void roll(string s,double x,double y,double size,int col,double start,double t,double ratio=.78){
 double u=out((t-start)/.43);
 cairo_save(c);cairo_rectangle(c,0,y-size*.64,W,size*1.24);cairo_clip(c);
 title(s,x,y+size*1.28*(1-u),size,col,ratio);cairo_restore(c);
}
void margin(string section,string note,int fg=ink){
 cap("BLOODSTUDIO",52,48,fg);cap(section,1228,48,fg,20,1);
 line(52,78,1228,78,fg,.9,2);line(52,639,1228,639,fg,.9,2);
 cap(note,52,674,fg,19);
 for(int j=0;j<20;j++)block(1110+j*6,662,j%3?2:5,23,fg);
}
void brand(double x,double y,double w,double t){
 double h=w*148/892;
 const int cuts[]={0,121,199,261,332,406,483,556,628,701,775,812,892};
 for(int i=0;i<12;i++){
   double a=out((t-i*.024)/.32),pos=w*cuts[i]/892.;
   cairo_save(c);cairo_rectangle(c,x+pos,y,(cuts[i+1]-cuts[i])*w/892.,h);cairo_clip(c);
   pict("word.png",x,y+(1-a)*h,w,h);cairo_restore(c);
 }
}
void intro(double t){
 block(0,0,W,H,paper);
 double k=out((t+.03)/.6);
 line(640-565*k,117,640+565*k,117,ink,1,2);
 line(640-565*k,602,640+565*k,602,ink,1,2);
 cap("JUMP LAB",77,88,ink);cap("OPEN SOURCE   /   01",1203,88,ink,20,1);
 brand(73,219,1134,t+.14);
 double a=out((t-.52)/.38);
 text("Three AI agents. One Roblox project.",640,490+30*(1-a),43,ink,800,.5,false,-1.7,a);
 if(t>1.3)cap("MCP     +     CLI",640,635,red,23,.5);
}
struct P{double x,y;};
void face(P a,P b,P d,P e,int co,int stroke){
 color(co);cairo_move_to(c,a.x,a.y);cairo_line_to(c,b.x,b.y);cairo_line_to(c,d.x,d.y);cairo_line_to(c,e.x,e.y);cairo_close_path(c);cairo_fill_preserve(c);
 color(stroke);cairo_set_line_width(c,2);cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);cairo_stroke(c);
}
void cube(double x,double y,double w,double z,double h,int top,int left,int right,int stroke){
 P a={x-.866*(w+z),y+.5*(z-w)}, b={x+.866*(w-z),y+.5*(z+w)},
   d={x+.866*(w+z),y+.5*(w-z)}, e={x+.866*(z-w),y-.5*(z+w)};
 face(a,b,{b.x,b.y+h},{a.x,a.y+h},left,stroke);
 face(b,d,{d.x,d.y+h},{b.x,b.y+h},right,stroke);face(a,b,d,e,top,stroke);
}
void jump(double t,bool end){
 // One oblique drawing of the three platform sizes and heights in JumpLab.project.json.
 int fg=end?paper:ink;
 cairo_save(c);cairo_translate(c,919,382);cairo_scale(c,.74,.74);cairo_translate(c,-862,-350);
 const double x=728,y=524,p=14;
 for(int i=0;i<3;i++){
   double z=i==0?0:i==1?14:26,up=i==0?0:i==1?5:16;
   double w=i==0?8:i==1?6:5,d=i==0?7:5;
   double fall=80*(1-out((t+.15-i*.065)/.5));
   cube(x+.866*z*p,y-.5*z*p-up*p+fall,w*p,d*p,2*p,(i==2&&end)?red:paper,taupe,grey,ink);
 }
 double u=sat((t-.65)/(end?1.45:1.75));
 double dh=end?16:8,range=sqrt(dh)+sqrt(max(0.,dh-11));
 double factor=end?range:2*sqrt(dh);
 auto at=[&](double v){double z=14+12*v,high=5+dh-pow(v*factor-sqrt(dh),2);return P{x+.866*z*p,y-.5*z*p-high*p};};
 for(int j=0;j<23;j++){double v=j*.045;if(v>u||(!end&&v>.66))break;P pt=at(v);dot(pt.x,pt.y,3.8,fg);}
 P q=at(end?u:min(.66,u));double offset=end?(.14*sin(3.14*u)):0;
 cairo_save(c);cairo_translate(c,q.x,q.y);cairo_rotate(c,offset);cube(0,-38,19,19,38,end?paper:ink,end?red:paper,end?grey:ink,ink);cairo_restore(c);
 if(!end){
   double tx=1185;
   line(tx,151,tx,305,ink,1,2);for(double yy:{151.,305.})line(tx-8,yy,tx+8,yy,ink,1,2);
   cap("11",tx,334,paper,29,.5);cap("STUDS",tx,359,paper,22,.5);
 }
 cairo_restore(c);
}
void demo(double t){
 block(0,0,W,H,red);margin("01   /   JUMP LAB","ROJO PROJECT    /    LEVEL DIAGRAM",paper);
 roll("ONE GAME.",48,199,114,paper,-.15,t,.81);roll("THREE JOBS.",48,307,111,paper,.04,t,.78);
 const char* jobs[]={"Raise the jump","Enlarge the HUD","Shorten the flash"};
 for(int i=0;i<3;i++)if(t>.53+i*.36){
   double a=out((t-.53-i*.36)/.3);double y=421+i*62;
   cap("0"+to_string(i+1),57,y,ink,23);text(jobs[i],130+35*(1-a),y,35,paper,750,0,false,-1,a);
 }
 jump(t,false);
}
void setup(double t){
 block(0,0,W,H,ink);margin("02   /   CONNECT","MCP OVER STDIO    /    YOUR OWN AI CLIENT",paper);
 roll("GIVE EACH AGENT A COPY.",53,169,86,paper,-.15,t,.83);
 const char* actions[]={"New agent copy","CLI & MCP","Copy JSON"};
 for(int i=0;i<3;i++){
   double x=54+i*401,y=284+30*(1-out((t-.28*i)/.4));
   if(t<i*.28)continue;
   block(x,y,370,104,(i==2?red:paper));cap("0"+to_string(i+1),x+21,y+53,i==2?paper:red,20);
   text(actions[i],x+72,y+52,30,i==2?paper:ink,800,0,false,-1.3);
 }
 if(t>.85)text("Paste the config into your MCP client.",53,445,34,paper,650,0,false,-1.2);
 if(t>1.38){
  cap("OR USE THE CLI",55,521,rose,20);
  string cmd="node agents/bloodstudio.mjs fork jump";int n=min(int(cmd.size()),int((t-1.38)*30));
  cap("$ "+cmd.substr(0,n)+(int(t*4)%2?"_":""),55,576,paper,34);
 }
}
void lanes(double t){
 block(0,0,W,H,paper);margin("03   /   THREE AI AGENTS","MEASURED REPLAY   /   FIRST READ TO VERIFIED BUILD   /   COPIES PREPARED");
 title("JUMP LAB",51,155,91,ink,.89);
 double total=*max_element(finished,finished+3);cap(num(min(total,t),3)+" s",1228,158,red,54,1);
 cap("AGENT",55,243,grey);cap("LUAU EDIT",335,243,grey);cap("BUILD",1225,243,grey,20,1);
 string names[]={"JUMP","HUD","FINISH"},edits[]={"Jump height    8 → 16","Text size     17 → 20","Flash time     2 → 0.75 s"};
 for(int i=0;i<3;i++){
   double y=271+i*118;bool done=t>=finished[i];
   line(54,y+1,1226,y+1,taupe,1,3);
   block(54,y-1,1172*sat(t/finished[i]),5,red);
   title(names[i],52,y+55,52,ink,.9);
   cap(edits[i],335,y+56,ink,31);
   if(done){
     block(939,y+22,287,67,red);
     cap("OK   "+num(elapsed[i],3)+" s",1083,y+55,paper,29,.5);
   }else{
     for(int j=0;j<3;j++)dot(1155+j*28,y+54+6*sin(8*t-j),6,red);
   }
 }
}
void checked(double t){
 block(0,0,W,H,ink);margin("04   /   ROJO + BLOOD","STRUCTURE CHECKED   /   PLAYTEST IN ROBLOX STUDIO",paper);
 roll("3 / 3",44,229,199,rose,-.16,t,.9);roll("RBXL BUILDS",47,389,93,paper,.08,t,.83);
 if(t>.38){text("9 instances per copy",54,492,34,paper,700,0,false,-1);
 text("Original unchanged",54,543,32,paper,480,0,false,-.8);}
 jump(t,true);
}
void rates(double t){
 block(0,0,W,H,paper);margin("05   /   SCRIPTED LOAD","8 MCP WORKERS   /   320 CYCLES EACH VARIANT   /   LINUX   /   NO AI");
 roll("EDIT + BUILD + CHECK",51,159,86,ink,-.1,t,.83);
 title(num(bloodRate[3]/rustRate[3],2)+"×",44,350,182,red,.82);
 text("the throughput",54,475,36,ink,770,0,false,-1.2);
 for(int i=0;i<2;i++){
   double y=271+i*152;double n=i==0?bloodRate[3]:rustRate[3];
   cap(i?"Rustudio":"BloodStudio",600,y,ink,25);
   cap(num(n,1)+" /s",1225,y,ink,25,1);
   block(600,y+32,626,47,0xe0dacf);
   block(600,y+32,626*n/bloodRate[3]*out((t-.18-.14*i)/1.),47,i?ink:red);
 }
 text("Blood counts classes. Rustudio also loads the document.",55,585,27,grey,600,0,false,-.7);
}
void memory(double t){
 block(0,0,W,H,ink);margin("06   /   SAMPLED PEAK RSS","LINUX   /   MCP + BUILD TOOLS   /   MODEL MEMORY EXCLUDED",paper);
 roll("HOW MUCH RAM?",53,162,94,paper,-.1,t,.9);
 cap("MCP WORKERS",56,255,taupe,19);cap("BLOODSTUDIO",881,255,rose,21,1);cap("RUSTUDIO",1228,255,paper,21,1);
 for(int i=0;i<5;i++){
  double y=308+64*i;int n=1<<i;
  cap(to_string(n),55,y,paper,30);
  double a=out((t-i*.075)/.87);
  block(122,y-17,457*bloodRSS[i]/rustRSS[4]*a,15,rose);
  block(122,y+2,457*rustRSS[i]/rustRSS[4]*a,15,paper);
  cap(num(bloodRSS[i])+" MiB",881,y,rose,32,1);cap(num(rustRSS[i])+" MiB",1228,y,paper,32,1);
 }
}
void systems(double t){
 block(0,0,W,H,paper);margin("07   /   THE AGENTS KIT","NODE.JS 24+   /   ROJO 7 FOR BUILDS   /   BRING YOUR AI CLIENT");
 roll("OPEN THE LAUNCHER.",50,158,88,ink,-.1,t,.9);
 string os[]={"LINUX","WINDOWS","macOS"},ext[]={".desktop",".cmd",".command"};
 for(int i=0;i<3;i++){
   double y=267+i*124;
   line(53,y-11,1228,y-11,ink,.5,1.2);
   if(t<i*.2)continue;
   title(os[i],53+60*(1-out((t-i*.2)/.4)),y+42,62,ink,.84);
   cap(ext[i],433,y+47,red,33);cap(i==0?"CLI + MCP TESTED":"AWAITING OS TEST",1226,y+45,i==0?red:grey,24,1);
 }
}
void outro(double t){
 block(0,0,W,H,paper);brand(105,123,1070,t+.21);
 text("Try Jump Lab with your own agent.",640,382,44,ink,800,.5,false,-1.7);
 if(t>.36){block(117,469,1046,94,ink);cap("github.com/mickaelfree/BloodStudio",640,516,paper,35,.5);}
 if(t>.83){star(425,622,21*out((t-.83)/.25),red);text("Star the project on GitHub",662,622,29,red,780,.5,false,-.5);}
}
void frame(double t,bool loop){
 if(loop){
   if(t<1.6)intro(t+.57);
   else if(t<3.6)demo(t-1.42);
   else if(t<8)lanes((t-3.6)*1.62);
   else checked(t-8+.38);
 }else if(t<3)intro(t);
 else if(t<6)demo(t-3);
 else if(t<10)setup(t-6);
 else if(t<17)lanes(t-10);
 else if(t<20)checked(t-17);
 else if(t<24)rates(t-20);
 else if(t<28)memory(t-24);
 else if(t<32)systems(t-28);
 else outro(t-32);
 // Quick angled paper wipe, timed to the percussion.
 const double cuts[]={3,6,10,17,20,24,28,32};
 if(!loop)for(double q:cuts)if(t>q-.125&&t<q+.125){
   double d=double(t-q)/.125;
   double x=d<0?W*(1-ramp(-1,0,d))-100:W*ramp(0,1,d)-100;
   double end=d<0?W+110:x+W+190;
   face({x+100,0},{end,0},{end,H},{x,H},q==3||q==6?ink:red,q==3||q==6?ink:red);
 }
}
int main(int argc,char** argv){
 string mode=argc>1?argv[1]:"main";bool loop=mode=="loop",still=mode=="still";
 int w=loop?800:1920,h=loop?450:1080,fps=loop?10:30;
 auto surf=cairo_image_surface_create(CAIRO_FORMAT_RGB24,w,h);
 c=cairo_create(surf);cairo_scale(c,double(w)/W,double(h)/H);
 for(int i=0;i<(still?1:fps*(loop?10:36));i++){
   frame(still?atof(argv[2]):double(i)/fps,loop);
   cairo_surface_flush(surf);
   if(still){cairo_surface_write_to_png(surf,argv[3]);break;}
   if(fwrite(cairo_image_surface_get_data(surf),4,w*h,stdout)!=size_t(w*h))return 1;
 }
 cairo_destroy(c);cairo_surface_destroy(surf);
}
