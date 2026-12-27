// Standalone C++17 model tests. Synthetic icons, cursor samples and time only.
#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#include <cmath>
#include <algorithm>
#include <vector>
#include <cstdlib>
#include <iostream>
using namespace std;
using namespace Gdiplus;
#include "../bandits/colony.h"

namespace {
using namespace raid;
struct Screen { int w,h,hz,icons; float scale; };
long long frames=0;
int trials=0,raids=0,chats=0,escapes=0;
double simulated=0;
struct World {
    Screen screen;
    Colony colony;
    Encounter event;
    Options options;
    Cursor cursor;
    double now=0,dt;
    int actions=0,walkers=0,recovered=0,partners=0;
    const char* name;
    void require(bool valid,const char* expr,int line) const {
        if(valid)return;
        cerr<<"FAIL "<<name<<" line "<<line<<" "<<screen.w<<"x"<<screen.h
            <<" @"<<screen.hz<<"Hz scale "<<screen.scale<<" rest "<<options.rest
            <<" t="<<now<<" wave="<<event.count<<" "<<expr<<'\n';
        exit(1);
    }
#define CHECK(expr) require(bool(expr),#expr,__LINE__)
    World(Screen sc,const char* label,int rest=12):
        screen(sc),colony(sc.w,sc.h,sc.scale,157u+sc.w+rest),
        cursor{sc.w/2,sc.h/2},dt(1./sc.hz),name(label) {
        ++trials;
        vector<POINT> icons;
        for(int i=0;i<sc.icons;++i)
            icons.push_back({i%3==2 ? sc.w-28 : 28,24+i*(sc.h-48)/max(1,sc.icons-1)});
        colony.assign(icons);
        colony.settle(now,false,true);
        options.rest=rest;
        event.previous=cursor;
    }
    void patrol() {
        float prior[5];
        for(int i=0;i<5;++i)prior[i]=colony.m[i].energy;
        colony.advance(now);
        for(int i=0;i<5;++i) {
            const auto& m=colony.m[i];
            CHECK(isfinite(m.feet.X)&&isfinite(m.feet.Y)&&isfinite(m.steps));
            CHECK(m.feet.X>=0&&m.feet.X<=screen.w);
            CHECK(m.feet.Y>=-35*screen.scale&&m.feet.Y<=screen.h);
            CHECK(m.energy>=0&&m.energy<=1&&m.run>=0&&m.run<=1);
            CHECK(m.zoom>=0&&m.zoom<=1&&m.mix>=0&&m.mix<=1);
            CHECK(m.start<m.arrive&&m.arrive<m.until&&m.until>now&&m.until-now<15);
            CHECK(m.activity>=0&&m.activity<=4&&abs(m.face)==1);
            if(m.run>.2f)walkers|=1<<i;
            if(m.mix<.7f)continue;
            actions|=1<<m.activity;
            CHECK(abs(m.feet.X-m.dest.X)<.01f&&abs(m.feet.Y-m.dest.Y)<.01f);
            if(m.activity==2 && m.energy>prior[i])recovered|=1<<i;
            if(m.activity==3)for(int j=0;j<i;++j) {
                const auto& b=colony.m[j];
                if(b.activity==3&&b.mix>.7f&&m.until==b.until&&m.face==-b.face
                   &&abs(m.feet.Y-b.feet.Y)<.01f&&(b.feet.X-m.feet.X)*m.face>0)
                    partners|=(1<<i)|(1<<j);
            }
        }
    }
    void step(int dx=0,bool safe=true) {
        now+=dt;
        simulated+=dt;
        ++frames;
        bool wasVisible=event.visible();
        if(!wasVisible)patrol();
        bool assembled=colony.ready(now);
        Cursor raw{cursor.x+dx,cursor.y};
        Cursor out=event.tick(now,raw,screen.scale,safe,options,assembled);
        if(!safe||!dx||event.phase!=Phase::Tug)CHECK(same(out,raw));
        event.previous=cursor=out;
        if(wasVisible&&!event.visible()) {
            int leader=colony.captain;
            colony.settle(now,event.escaped);
            CHECK(colony.captain==(leader+1)%5&&!colony.ready(now));
            if(event.escaped)++escapes;
        }
        if(!wasVisible&&event.visible()) {
            ++raids;
            CHECK(safe&&assembled&&event.phase==Phase::Chase);
            CHECK(now-event.quietFrom>=options.rest);
        }
        if(!safe) {
            CHECK(!event.visible()&&event.ready<0&&event.wake==0);
            CHECK(event.strain==0&&event.travel==0&&event.rush==0);
        }
    }
    void until(Phase phase,double timeout) {
        double end=now+timeout;
        while(event.phase!=phase&&now<end)step();
        CHECK(event.phase==phase);
    }
    void longRun() {
        // A still pointer should eventually attract visitors without nudges.
        // Alternate undisturbed encounters with synthetic quick escapes.
        Cursor initial=cursor;
        int stationary=0;
        for(int frame=0;frame<screen.hz*1800;++frame) {
            bool wasVisible=event.visible();
            int flick=event.phase==Phase::Tug&&event.count%2==0
                     ? (cursor.x>initial.x ? -1 : 1)*int(120*screen.scale) : 0;
            step(flick);
            if(flick)CHECK(event.phase==Phase::Retreat&&event.escaped);
            if(!wasVisible&&event.visible()&&event.count>1) {
                CHECK(now-event.quietFrom>=options.rest+24.);
                ++stationary;
            }
            if(event.visible())CHECK(now-event.started<8.);
            else if(event.count)CHECK(now-event.quietFrom<options.rest+36.);
            else CHECK(now<10.);
        }
        CHECK(stationary>=25);
        CHECK((actions&30)==30&&walkers==31&&recovered==31);
        CHECK(colony.visits>0&&partners!=0);
        chats+=colony.visits;
    }
    void wakeup() {
        until(Phase::Tug,10);
        step(int(120*screen.scale));
        CHECK(event.escaped);
        until(Phase::Quiet,3);
        double home=now;
        // Discard all movement before rest expires, including the boundary frame.
        for(int i=0;now-home<options.rest;i++) {
            step(i%2?-20:20);
            CHECK(!event.visible()&&event.wake==0);
        }
        while(!colony.ready(now)&&now-home<options.rest+8.)step();
        CHECK(colony.ready(now)&&!event.visible());
        int threshold=int(ceil(14*screen.scale));
        step(threshold-1);
        CHECK(!event.visible());
        step(1);
        CHECK(event.count==2&&event.phase==Phase::Chase);
    }
    void refocus(Phase lost) {
        until(lost,14);
        if(lost==Phase::Tug)step(7);
        for(int i=0;i<screen.hz*2;++i)step(i%2?7:-7,false);
        for(int i=0;i<screen.hz/2;++i) {
            step();
            CHECK(!event.visible());
        }
        until(Phase::Chase,options.rest+36.);
        CHECK(event.count==(lost==Phase::Quiet ? 1 : 2));
    }
};
}

int main() {
    const Screen cases[]={{800,600,30,0,.72f},{1366,768,60,2,1.f},
                          {1920,1080,120,5,1.25f},{3840,2160,144,14,2.f}};
    for(auto sc:cases) {
        for(int rest:{6,12,24}) {
            World(sc,"stationary",rest).longRun();
            World(sc,"fresh wake",rest).wakeup();
        }
        for(auto p:{Phase::Quiet,Phase::Chase,Phase::Tug,Phase::Retreat})
            World(sc,"focus").refocus(p);
    }
    cout<<"PASS "<<trials<<" simulations, "<<frames<<" frames, "<<simulated
        <<" simulated seconds, "<<raids<<" raids, "<<escapes<<" escapes, "
        <<chats<<" chat plans in long runs\n";
}
