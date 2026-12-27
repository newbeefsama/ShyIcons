// Standalone C++17 simulation. No Win32 calls, real clock or real cursor.
#include "../bandits/encounter.h"
#include <climits>
#include <iomanip>
#include <cstdlib>
#include <iostream>

namespace {
using namespace raid;
int checks=0, cases=0;
const char* scenario="";
int hz=0;
float dpi=0;

void check(bool result,const char* expr,int line) {
    ++checks;
    if(result)return;
    std::cerr<<"FAIL line "<<line<<" ["<<scenario<<" "<<hz<<"Hz "<<dpi
             <<"x] "<<expr<<"\n";
    std::exit(1);
}
#define CHECK(expr) check(bool(expr),#expr,__LINE__)

struct Simulation {
    Encounter event;
    Options options;
    Cursor cursor{700,460};
    double now=0;
    const double dt=1.0/hz;
    int drags=0;

    explicit Simulation(const char* label,int force=Options{}.force) {
        ++cases;
        scenario=label;
        options.force=force;
        event.previous=cursor;
        step(0,0,true,0);
    }

    void step(int dx=0,int dy=0,bool safe=true,double seconds=-1) {
        double delta=seconds==-1?dt:seconds;
        now+=delta;
        Cursor raw{cursor.x+dx,cursor.y+dy};
        Phase before=event.phase;
        Cursor out=event.tick(now,raw,dpi,safe,options);
        if(!safe||options.paused||!options.force||before!=Phase::Tug||
           event.phase!=Phase::Tug) CHECK(same(out,raw));
        if(!same(out,raw)) ++drags;
        auto axis=[&](int input,int actual) {
            if(std::abs(input)<=1) CHECK(actual==input);
            if(input!=0) CHECK(input*actual>0);
            CHECK(std::abs(actual)<=std::abs(input));
            CHECK(4*std::abs(actual)>=std::abs(input));
            CHECK(std::abs(input-actual)<=Encounter::maxCorrection);
        };
        axis(dx,out.x-cursor.x);
        axis(dy,out.y-cursor.y);
        CHECK(event.strain>=0 && event.strain<=1);
        // Simulate the OS accepting the proposal and reading the cursor back.
        event.previous=cursor=out;
    }

    void idle(double length) {
        int frames=int(std::round(length*hz));
        for(int i=0;i<frames;++i) step();
    }
    void await(Phase target,double maxSeconds) {
        double end=now+maxSeconds;
        while(event.phase!=target && now<end) step();
        CHECK(event.phase==target);
    }
    void caught() {
        CHECK(!event.visible());
        await(Phase::Chase,.8);
        CHECK(event.visible() && event.count==1 && now>=.68 && now<=.68+dt+1e-8);
        await(Phase::Tug,3.1);
        CHECK(now-event.started>=2.96 && now-event.started<=2.96+dt+1e-8);
        CHECK(same(cursor,event.contact) && event.travel==0);
    }
};

void stationary() {
    Simulation s("stationary, timeout and return");
    Cursor initial=s.cursor;
    s.caught();
    s.await(Phase::Retreat,2.5);
    double age=s.now-s.event.caught;
    CHECK(age>=2.4-1e-6 && age<=2.4+s.dt+1e-6);
    CHECK(!s.event.escaped && same(initial,s.event.release));
    s.await(Phase::Quiet,2.2);
    CHECK(s.now-s.event.freed>=2.12 && s.now-s.event.freed<=2.12+s.dt+1e-8);
    CHECK(!s.event.visible() && same(initial,s.cursor) && !s.drags);
}

void precision() {
    Simulation s("one pixel, reversal, no drift",2);
    s.caught();
    s.idle(.25);
    for(int i=0;i<10;++i) {
        int sign=i%2==0?1:-1;
        s.step(sign*6,-sign*3);
        s.step(-sign,sign);
        s.step();
    }
    CHECK(s.event.phase==Phase::Tug && s.drags>0);
    Cursor last=s.cursor;
    s.idle(.3);
    CHECK(same(last,s.cursor));
    for(int n=-150;n<=150;++n) {
        float residue=n>0?-.49f:.49f, fresh=0;
        int correction=Encounter::dragAxis(n,.29f,residue,4);
        CHECK(correction==Encounter::dragAxis(n,.29f,fresh,4));
        CHECK(residue==fresh);
        CHECK(correction*n>=0 && std::abs(correction)<=std::min(4,3*std::abs(n)/4));
    }
    // Fractional corrections must accumulate until the next integer pixel.
    // In particular, rounding 3 * .18 on every frame exaggerates light drag.
    for(int dx:{-5,-3,-2,2,3,5}) for(float gain:{.18f,.46f,.64f}) {
        if(std::abs(dx)*gain>std::abs(dx)*3/4)continue; // per-sample safety limit
        float residue=0;
        int total=0;
        for(int i=1;i<=200;++i) {
            total+=Encounter::dragAxis(dx,gain,residue,4);
            CHECK(std::abs(total-i*dx*gain)<=1.0001f);
            CHECK(residue*dx>=0 && std::abs(residue)<1);
        }
    }
}

void escape(bool flick,int force) {
    Simulation s(flick?"quick flick":"slow continuous movement",force);
    s.caught();
    s.idle(.25);
    double start=s.now;
    int moved=0;
    for(int i=1;i<=2*hz && s.event.phase==Phase::Tug;++i) {
        int total=int(std::round(i*s.dt*(flick?1750:180)*dpi));
        int dx=total-moved;
        moved=total;
        s.step(flick && i%2 ? -dx : dx,0);
    }
    CHECK(s.event.phase==Phase::Retreat && s.event.escaped);
    CHECK(same(s.event.release,s.cursor));
    if(flick) {
        CHECK(s.event.rush>=Encounter::rushLimit && s.event.travel<Encounter::breakDistance && s.now-start<.105);
    } else {
        CHECK(s.event.rush<Encounter::rushLimit && s.event.travel>=Encounter::breakDistance);
        CHECK(std::abs((s.now-start)-Encounter::breakDistance/180.)<s.dt+.012);
    }
    if(!force) CHECK(!s.drags);
    s.step(8,-6);
    CHECK(s.event.phase==Phase::Retreat);
}

int strength(int force,int dx) {
    Simulation s("force levels",force);
    s.caught();
    s.idle(.3);
    int x=s.cursor.x;
    // Keep speed below the rush threshold even at 240 Hz and scale 1.
    for(int i=0;i<36;++i) s.step(dx);
    CHECK(s.event.phase==Phase::Tug);
    return 36*dx-(s.cursor.x-x);
}

// Physical samples rounded to whole pixels after scaling a logical trajectory.
// Measure both the entire encounter from first motion and a settled pull.
double reduction(int force,int speed,bool settled,bool vertical=false) {
    Simulation s("DPI-scaled sustained resistance",force);
    s.caught();
    if(settled)s.idle(.12);
    Cursor start=s.cursor;
    int total=0;
    for(int i=1;i<=int(280.*hz/speed);++i) {
        int next=int(std::round(i*s.dt*speed*dpi));
        if(vertical)s.step(0,total-next);
        else s.step(next-total);
        total=next;
        CHECK(s.event.phase==Phase::Tug);
    }
    double ratio=1.-gap(start,s.cursor)/total;
    auto stop=s.cursor;
    s.idle(.12);
    CHECK(same(stop,s.cursor));
    return ratio;
}

void measure() {
    std::cout<<std::fixed<<std::setprecision(1);
    for(int speed:{240,450,800}) {
        double ratios[4]{};
        for(int force=0;force<=3;++force) {
            double full=reduction(force,speed,false);
            double settled=reduction(force,speed,true);
            double vertical=reduction(force,speed,true,true);
            CHECK(std::abs(settled-vertical)<1e-6);
            CHECK(full<=settled+.01);
            if(force==0) CHECK(full==0&&settled==0);
            if(force==1) CHECK(full>=.16&&settled<=.24);
            if(force==2) CHECK(full>=.42&&settled<=.55);
            if(force==3) CHECK(full>=.58&&settled>=.595&&settled<=.68);
            ratios[force]=settled;
            if(force)CHECK(ratios[force]>ratios[force-1]);
        }
        std::cout<<hz<<"Hz "<<speed<<" logical px/s, 150% scaling, settled reduction:";
        for(double r:ratios)std::cout<<" "<<100*r<<"%";
        std::cout<<"\n";
    }
}

void safety() {
    for(int force:{-1,0,1,2,3,4}) {
        Simulation s("screen edge and tiny steps",force);
        s.caught();
        s.idle(.15);
        // Walk towards a screen edge, then reverse without a jump.
        s.cursor=s.event.previous=s.event.contact={10,10};
        s.step(-10,-10);
        CHECK(s.cursor.x>=0&&s.cursor.y>=0);
        if(force<1||force>3)CHECK(!s.drags);
        for(int j=0;j<20;++j) s.step(1,-1);
        Cursor stopped=s.cursor;
        s.idle(.45);
        CHECK(same(s.cursor,stopped));
        s.step(4,-4,false);
        CHECK(!s.event.visible());
    }
    Simulation s("extreme coordinate change",3);
    s.caught();
    s.event.previous={INT_MIN,INT_MAX};
    Cursor jump{INT_MAX,INT_MIN};
    CHECK(same(s.event.tick(s.now+s.dt,jump,dpi,true,s.options),jump));
    CHECK(s.event.escaped&&s.event.phase==Phase::Retreat);
    for(float scale:{0.f,-1.f,INFINITY,NAN}) {
        Simulation invalid("invalid scale",3);
        invalid.caught();
        Cursor pos{740,465};
        auto out=invalid.event.tick(invalid.now+invalid.dt,pos,scale,true,invalid.options);
        CHECK(same(pos,out)&&!invalid.event.visible());
    }
    // Keep moving below the escape threshold all the way to timeout.
    Simulation slow("moving timeout",3);
    slow.caught();
    int moved=0;
    for(int i=1;i<=hz*3&&slow.event.phase==Phase::Tug;++i) {
        int next=int(std::round(i*slow.dt*90*dpi));
        slow.step(next-moved);
        moved=next;
    }
    CHECK(slow.event.phase==Phase::Retreat&&!slow.event.escaped);
    CHECK(std::abs(slow.now-slow.event.caught-2.4)<=slow.dt+1e-6);
}

void interruption(Phase target,bool paused) {
    // Click, drag, menu, focus loss and leaving the desktop share safe=false.
    Simulation s(paused?"pause":"unsafe pointer context",2);
    s.await(target,7);
    if(target==Phase::Tug) {
        s.idle(.25);
        s.step(-7,4);
        CHECK(s.drags>0);
    }
    s.options.paused=paused;
    for(int i=0;i<hz;++i) s.step(7,3,paused);
    CHECK(!s.event.visible() && s.event.ready<0 && s.event.wake==0);
    CHECK(s.event.travel==0 && s.event.rush==0 && s.event.strain==0);
    CHECK(s.event.residualX==0 && s.event.residualY==0);
    s.options.paused=false;
    s.step(10,3);
    s.idle(.5);
    CHECK(!s.event.visible());
    if(target==Phase::Quiet) s.await(Phase::Chase,.3);
    else {
        s.idle(1);
        CHECK(!s.event.visible() && s.event.count==1);
    }
}

void cooldown(int rest) {
    Simulation s("cooldown, fresh movement, next raid");
    s.options.rest=rest;
    s.caught();
    s.step(int(120*dpi),0);
    CHECK(s.event.escaped);
    s.await(Phase::Quiet,2.2);
    double home=s.now;
    for(int i=0;i<rest*hz-1;++i) {
        s.step(i%2?7:-7);
        CHECK(!s.event.visible() && s.event.wake==0);
    }
    s.step(90,0,true,s.dt*1.5); // Straddles the boundary.
    CHECK(s.now-home>rest && !s.event.visible() && s.event.wake==0);
    s.idle(2);
    CHECK(!s.event.visible() && s.event.count==1);
    s.step(int(12*dpi));
    CHECK(!s.event.visible());
    s.step(int(4*dpi));
    CHECK(s.event.phase==Phase::Chase && s.event.count==2 && !s.event.escaped);
    s.await(Phase::Tug,3.1);
    CHECK(s.event.travel==0 && s.event.strain==0 && same(s.event.contact,s.cursor));
}

void discontinuities() {
    for(double dt:{.06,.15,-.005}) {
        Simulation s("long frame or backwards clock");
        s.caught();
        s.idle(.3);
        s.step(20,30,true,dt);
        if(dt==.06) CHECK(s.event.phase==Phase::Retreat && !s.event.escaped);
        else CHECK(!s.event.visible());
    }
}
}

int main() {
    CHECK(Options{}.force==2);
    for(int rate:{30,60,90,120,144,240}) for(float scale:{1.f,1.25f,1.5f,2.f}) {
        hz=rate;
        dpi=scale;
        stationary();
        precision();
        for(int force:{0,1,2,3}) for(bool fast:{false,true}) escape(fast,force);
        for(int dx:{2,3}) {
            int visual=strength(0,dx), light=strength(1,dx), firm=strength(2,dx), tug=strength(3,dx);
            CHECK(visual==0 && light>0 && firm>light && tug>=firm);
            if(dx>2)CHECK(tug>firm);
        }
        if(rate>=60&&rate<=144&&scale==1.5f)measure();
        safety();
        for(Phase phase:{Phase::Quiet,Phase::Chase,Phase::Tug,Phase::Retreat})
            for(bool pause:{false,true}) interruption(phase,pause);
        for(int rest:{6,12,24}) cooldown(rest);
        discontinuities();
    }
    std::cout<<"PASS: "<<cases<<" simulations, "<<checks<<" checks\n";
}
