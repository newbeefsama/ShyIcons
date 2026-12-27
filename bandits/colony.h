#pragma once
#include "encounter.h"
#include "resident.h"

namespace raid {
struct Member {
    PointF home,feet,from,dest;
    double start=0,arrive=0,until=0,emerge=0;
    float energy=1,run=0,mix=0,zoom=0,steps=0;
    int activity=0,face=1;
};
struct Colony {
    Member m[5];
    float w,h,s;
    unsigned seed;
    double last=-1, born=0;
    int captain=0, visits=0;
    Colony(int width,int height,float zoom,unsigned randomSeed):w(float(width)),h(float(height)),s(zoom),seed(randomSeed){}
    float random(){
        seed=1664525u*seed+1013904223u;
        return float(seed>>8)/16777216.f;
    }
    PointF fit(float x,float y)const{
        return {clamp(x,53*s,w-53*s),clamp(y,81*s,h-19*s)};
    }
    void assign(const vector<POINT>& icons){
        for(int i=0;i<5;i++){
            int n=int(icons.size());
            if(i<n){
                POINT p=icons[i*n/min(5,n)];
                m[i].home=PointF(float(p.x),float(p.y));
            }else m[i].home=PointF(26*s,h*(i+1)/6.f);
        }
    }
    void plan(int id,PointF dest,double now,int role,double stay){
        auto& a=m[id];
        a.from=a.feet;a.dest=dest;
        float len=hypot(dest.X-a.from.X,dest.Y-a.from.Y);
        a.start=now;
        a.arrive=now+clamp(len/(s*(100+60*random())),.24f,3.8f);
        a.until=a.arrive+stay;
        a.activity=role;
        if(abs(dest.X-a.from.X)>3*s)a.face=dest.X>a.from.X?1:-1;
        a.mix=0;
        a.run=0;
    }
    // A bot that just lost a tug needs a longer nap. Rotate lookout duty
    // among the five, with the most energetic members ready first.
    void settle(double now,bool escaped,bool first=false){
        born=last=now;
        if(!first)captain=(captain+1)%5;
        for(int i=0;i<5;i++){
            Member& a=m[i];
            a.feet=a.home;
            a.zoom=0;
            a.energy=first?.7f+random()*.29f:max(.08f,a.energy-(escaped?.48f:.28f));
            float side=(a.home.X>w*.5f?-1.f:1.f);
            PointF ledge=fit(a.home.X+side*s*(53+random()*64),a.home.Y+s*(24+random()*19));
            int role=i==captain?1:(a.energy<.38f?2:((i+captain)%2?4:2));
            if(role==2)a.energy=min(.46f,a.energy);
            a.emerge=now+.20*i+(first?.05:.7);
            plan(i,ledge,a.emerge,role,role==2?4.6:2.6+random()*2);
        }
    }
    void choose(int i,double now){
        auto& a=m[i];
        if(a.energy<.38f){
            PointF bed=fit(a.home.X+(a.home.X>w*.5f?-57:57)*s,a.home.Y+29*s);
            plan(i,bed,now,2,4.5+random()*1.7);
            return;
        }
        // Send two awake neighbors to the same meeting point. They face
        // each other and keep chatting until the slower walker arrives.
        if(random()<.52f){
            int other=-1;
            float best=550*s;
            for(int j=0;j<5;j++){
                const auto& b=m[j];
                if(i==j||now<b.arrive+.6||b.activity==2||b.activity==3||b.energy<.34f)continue;
                float d=hypot(b.feet.X-a.feet.X,b.feet.Y-a.feet.Y);
                if(d<best){best=d;other=j;}
            }
            if(other>=0){
                auto& b=m[other];
                float x=clamp((a.feet.X+b.feet.X)*.5f,90*s,w-90*s);
                float y=(a.feet.Y+b.feet.Y)*.5f;
                int dir=a.feet.X<=b.feet.X?1:-1;
                plan(i,{x-dir*31*s,y},now,3,3);
                plan(other,{x+dir*31*s,y},now,3,3);
                a.face=dir;b.face=-dir;
                a.until=b.until=max(a.arrive,b.arrive)+2.4;
                ++visits;return;
            }
        }
        float side=a.home.X>w*.5f?-1.f:1.f;
        PointF dest=fit(a.home.X+side*s*(56+random()*215),a.home.Y+s*(random()*170-70));
        int next=i==captain?1:(random()<.45f?4:1);
        plan(i,dest,now,next,2.1+2.7*random());
    }
    void advance(double now){
        float dt=clamp(float(now-last),0.f,.25f);last=now;
        for(int i=0;i<5;i++){
            auto& a=m[i];
            if(now<a.start)continue;
            if(now>=a.until)choose(i,now);
            float progress=clamp(float((now-a.start)/(a.arrive-a.start)),0.f,1.f);
            float walk=smooth(progress);
            a.run=4*walk*(1-walk);
            float d=hypot(a.dest.X-a.from.X,a.dest.Y-a.from.Y);
            a.steps=walk*d/(s*5.4f);
            float px=a.from.X+walk*(a.dest.X-a.from.X);
            float py=a.from.Y+walk*(a.dest.Y-a.from.Y);
            a.feet=PointF(px,py-s*a.run*(min(30.f,d/s*.12f)+4*abs(sin(a.steps))));
            a.zoom=.68f*smooth(float((now-a.emerge)/.33));
            a.mix=smooth(float(now-a.arrive)*3.f)*smooth(float(a.until-now)*3.f);
            bool sleeping=now>=a.arrive && a.activity==2;
            a.energy=clamp(a.energy+dt*(sleeping?.16f:a.run>.1f?-.087f:a.activity==4?-.058f:-.018f),0.f,1.f);
        }
    }
    bool ready(double now)const{
        if(now-born<3.6)return false;
        int awake=0;
        for(const auto& a:m)if(a.energy>.36f)awake++;
        return awake>=3;
    }
    void draw(Graphics& g,double now)const{
        for(int i=0;i<5;i++){
            const auto& a=m[i];
            if(a.zoom>.01f)resident(g,a.feet.X,a.feet.Y,a.zoom*s,a.face,i,a.steps,a.run,
                float(fmod(now+3*i,300.)),a.activity,a.mix);
        }
    }
};
}
