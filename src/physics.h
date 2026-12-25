#include "core.h"
#include <filesystem>
#include <codecvt>
namespace fs=std::filesystem;
fs::path journal;
HWND host;NOTIFYICONDATAW tray={};
bool paused=false,hold=false;int ticks=0,rangeMode=1;
int moved(){int n=0;for(auto&i:icons)n+=!same(i.pos,i.home);return n;}
struct Motion{double vx=0,vy=0,rx=0,ry=0;ULONGLONG launched=0,alarm=0;};
map<wstring,Motion> motion;
HWND layer;
void restore(){
 unmask();ShowWindow(layer,SW_HIDE);motion.clear();
 for(auto&i:icons){i.pos=i.home;i.wait=0;}
}
bool inBounds(POINT p){
 return p.x>=work.left&&p.x+gap.x*.8<=work.right&&p.y>=work.top&&p.y+gap.y*.85<=work.bottom;
}
// Local spring field. Neighbours are sampled before any desktop position changes.
void ripple(POINT m,double dt){
 const double u=gap.x, R=3.15*u;
 vector<PCUITEMID_CHILD> ids;vector<POINT> pts;
 for(auto&i:icons)if(i.movable&&inBounds(i.home)){
  double hx=i.home.x,hy=i.home.y;
  double dx=hx+.32*u-m.x,dy=hy+.31*gap.y-m.y;
  double d=hypot(dx,dy);
  if(d>R+u&&same(i.pos,i.home)){motion.erase(i.path);continue;}
  auto& v=motion[i.path];
  double x=i.pos.x+v.rx,y=i.pos.y+v.ry;
  double q=max(0.,1-d/R),force=1.38*u*q*q*(3-2*q);
  // Retain the escape side when the pointer crosses the original centre.
  double ax=dx+.68*(x-hx),ay=dy+.68*(y-hy);
  double len=hypot(ax,ay);
  if(len<1){ax=cos((&i-icons.data())*2.4);ay=sin((&i-icons.data())*2.4);len=1;}
  double tx=force*ax/len,ty=force*ay/len;
  double sx=0,sy=0,w=0;
  for(auto&j:icons)if(&i!=&j){
   double dist=hypot(hx-j.home.x,hy-j.home.y);
   if(j.movable&&dist<1.65*u){
    double k=1-dist/(1.65*u);
    sx+=k*(j.pos.x-j.home.x);sy+=k*(j.pos.y-j.home.y);w+=k;
   }
   double a=x-j.pos.x,b=(y-j.pos.y)*u/gap.y,r=hypot(a,b);
   if(r<.86*u&&r>.01){
    double push=2.2*(.86*u-r)/r;
    tx+=a*push;ty+=b*push;
   }
  }
  if(w>0&&d<R+u){tx+=.32*sx/w;ty+=.32*sy/w;}
  auto animate=[&](double z,double target,double& speed,double lo,double hi){
   int n=ceil(dt/.006);double h=dt/n;
   for(int k=0;k<n;k++){
    speed+=((target-z)*310-speed*21)*h;
    z+=h*clamp(speed,-u*7.5,u*7.5);
    if(z<lo||z>hi){z=clamp(z,lo,hi);speed=0;}
   }
   return z;
  };
  x=animate(x,hx+tx,v.vx,min(hx,work.left+2.),max(hx,work.right-u*.81));
  y=animate(y,hy+ty,v.vy,min(hy,work.top+1.),max(hy,work.bottom-gap.y*.85));
  POINT p={lround(x),lround(y)};
  v.rx=x-p.x;v.ry=y-p.y;
  if(d>=R&&hypot(x-hx,y-hy)<1.2&&hypot(v.vx,v.vy)<16){p=i.home;v={};}
  if(!same(i.pos,p)){ids.push_back(i.id);pts.push_back(p);}
 }
 if(ids.empty())return;
 size_t k=0;for(auto&i:icons)if(k<ids.size()&&i.id==ids[k])i.pos=pts[k++];
 
}
void step(POINT m,ULONGLONG now,double dt){
 if(rangeMode==1){ripple(m,dt);return;}
 double unit=gap.x,R=unit*(rangeMode==1?3.05:4.7);
 vector<PCUITEMID_CHILD> ids;vector<POINT> pts;
 for(auto&i:icons)if(i.movable&&inBounds(i.home)){
  double x=i.pos.x,y=i.pos.y;
  double dx=x+unit*.32-m.x,dy=y+gap.y*.35-m.y;
  double d=hypot(dx,dy);if(d>=R&&same(i.pos,i.home)){motion.erase(i.path);continue;}
  auto& v=motion[i.path];auto idx=&i-icons.data();
  double hx=i.home.x-x,hy=i.home.y-y;
  double homeDist=hypot(hx+dx,hy+dy);
  bool returning=d>=R&&now>i.wait&&homeDist>R+unit*.24;
  if(d<R){
   if(!v.launched){
    if(!v.alarm)v.alarm=now;
    if(d>unit*.65&&now-v.alarm<d/unit*57+idx%6*9)continue;
    v.launched=now;
   }
   i.wait=now+380+idx%7*34;
   double age=(now-v.launched)*.001;
   double phase=age*27+idx*1.7;
   double angle=(d<4?idx*2.39996:atan2(dy,dx))+.36*sin(phase)+.27*sin(idx*17.0+age*7);
   // Turn along the wall instead of pushing straight into it.
   double ux=cos(angle),uy=sin(angle);
   if((x<work.left+unit*.32&&ux<0)||(x>work.right-unit*1.13&&ux>0)){
    ux=-.15*ux;uy=uy>=0?1:-1;
   }
   if((y<work.top+unit*.32&&uy<0)||(y>work.bottom-gap.y*.85-unit*.32&&uy>0)){
    uy=-.15*uy;ux=ux>=0?1:-1;
   }
   double flockX=0,flockY=0;int neighbors=0;
   for(auto&j:icons)if(&j!=&i&&j.movable&&hypot(x-j.pos.x,y-j.pos.y)<unit*1.95){
    auto it=motion.find(j.path);if(it==motion.end()||!it->second.launched)continue;
    double vx=it->second.vx,vy=it->second.vy;
    double len=hypot(vx,vy);
    if(len>unit&&ux*vx+uy*vy>0){flockX+=vx/len;flockY+=vy/len;neighbors++;}
   }
   if(neighbors){ux=.72*ux+.28*flockX/neighbors;uy=.72*uy+.28*flockY/neighbors;}
   double speed=unit*(rangeMode==1?3.2:4.6)*(1.12-.32*d/R);
   double gain=1-exp(-dt*12);
   v.vx+=(ux*speed-v.vx)*gain;
   v.vy+=(uy*speed-v.vy)*gain;
   v.vy-=unit*1.15*cos(phase*1.5)*dt*37;
  }else if(returning){
   v.launched=v.alarm=0;
   double gain=1-exp(-dt*12),scale=min(4.5,unit*3.1/max(1.,hypot(hx,hy)));
   v.vx+=(hx*scale-v.vx)*gain;
   v.vy+=(hy*scale-v.vy)*gain;
  }else{
   v.vx*=exp(-dt*4.8);v.vy*=exp(-dt*4.8);
  }
  if(!returning) 
  for(auto&j:icons)if(&i!=&j){
   double ax=x-j.pos.x,ay=(y-j.pos.y)*.86,dist=hypot(ax,ay);
   if(dist>0&&dist<unit*.93){
    double k=(unit*.93-dist)*dt*76/dist;
    v.vx+=k*ax;v.vy+=k*ay;
   }
  }
  double limit=min(unit*5.0,12.0/dt);
  double ratio=limit/max(limit,hypot(v.vx,v.vy));
  v.vx*=ratio;v.vy*=ratio;
  auto bounce=[&](double&z,double&speed,double lo,double hi){
   z+=dt*speed;if(z<lo||z>hi){z=clamp(z,lo,hi);speed*=-.79;}
  };
  bounce(x,v.vx,work.left+2,work.right-unit*.81);
  bounce(y,v.vy,work.top+1,work.bottom-gap.y*.85);
  POINT p={lround(x),lround(y)};
  if(returning&&hypot(hx,hy)<9){p=i.home;v={};}
  if(!same(i.pos,p)){ids.push_back(i.id);pts.push_back(p);i.pos=p;}
 }
 if(ids.empty())return;
 
}

