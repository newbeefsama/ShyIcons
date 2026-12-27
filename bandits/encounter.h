#pragma once
#include <algorithm>
#include <cmath>

namespace raid {
struct Cursor { int x=0,y=0; };
inline bool same(Cursor a,Cursor b){return a.x==b.x && a.y==b.y;}
inline float gap(Cursor a,Cursor b){return float(std::hypot(double(a.x)-b.x,double(a.y)-b.y));}
inline float smooth(float u){u=std::clamp(u,0.f,1.f);return u*u*(3.f-2.f*u);}
struct Options {
    int rest=12;          // Seconds from the end of the retreat.
    int force=2;          // 0 visual, 1 light, 2 firm, 3 tug-of-war.
    bool paused=false;
};

enum class Phase { Quiet, Chase, Tug, Retreat };

// One input sample per frame. The response is a bounded reduction of the
// current displacement, never a spring that can move an idle pointer.
struct Encounter {
    static constexpr double castEnd=2.96, hold=2.4, homeAt=2.12;
    static constexpr float breakDistance=320.f, rushRate=1080.f, rushLimit=44.f;
    static constexpr int maxCorrection=24;
    Phase phase=Phase::Quiet;
    int count=0;
    double last=-1, ready=-1, started=0, caught=0, freed=0, quietFrom=-1000;
    Cursor previous, contact, release;
    bool escaped=false;
    float residualX=0,residualY=0, travel=0, rush=0, strain=0, wake=0;

    bool visible()const{return phase!=Phase::Quiet;}
    void cancel(double now){
        if(visible()) quietFrom=now;
        phase=Phase::Quiet;
        ready=-1; wake=0;
        residualX=residualY=travel=rush=strain=0;
    }
    void letGo(double now,Cursor p,bool broke){
        phase=Phase::Retreat;
        escaped=broke; release=p; freed=now;
        residualX=residualY=0;
    }
    static int dragAxis(int delta,float gain,float& residue,int cap){
        // Keep one-pixel precision, and never apply old drag after a reversal.
        if(delta==0||residue*delta<0)residue=0;
        if(delta>=-1&&delta<=1)return 0;
        // Even at maximum resistance each axis advances by at least 1/4
        // of the current movement, rounded up to a whole pixel.
        const auto magnitude=std::abs(static_cast<long long>(delta));
        int limit=std::min(cap,int(magnitude*3/4));
        float desired=delta*gain+residue;
        // Truncate toward zero. Rounding would leave a negative fraction
        // on positive input and the reversal guard would erase it.
        int whole=int(desired);
        int part=std::clamp(whole,-limit,limit);
        // Alternating 2/3 px samples are common at 144 Hz. Keep at most a
        // fractional pixel of unsatisfied drag, never a backlog of motion.
        residue=std::clamp(desired-part,-.99999f,.99999f);
        return part;
    }
    // Returns a proposed position. The platform rechecks the context before
    // applying it and records the actual result in previous.
    Cursor tick(double now,Cursor p,float scale,bool safe,const Options& options,bool assembled=true){
        double dt=last<0?0:now-last;
        last=now;
        Cursor from=previous;
        previous=p;
        if(!safe || options.paused || dt>.12 || dt<0 || !std::isfinite(dt)
            || !std::isfinite(scale) || scale<=0){
            cancel(now);return p;
        }
        if(phase==Phase::Quiet){
            if(ready<0){ready=now;return p;}
            if(now-quietFrom<options.rest){wake=0;return p;}
            // Movement during cooldown never queues a second attack.
            if(now-dt>=quietFrom+options.rest && !same(p,from))
                wake+=gap(p,from)/scale;
            bool patient=now-quietFrom>=options.rest+24.0;
            if(assembled && now-ready>=.68 && (count==0 || wake>=14.f || patient)){
                phase=Phase::Chase; started=now; escaped=false; ++count;
            }
            return p;
        }
        if(phase==Phase::Chase){
            if(now-started>=castEnd){
                phase=Phase::Tug; caught=now; contact=p;
                travel=rush=strain=residualX=residualY=0;
            }
            return p;
        }
        if(phase==Phase::Retreat){
            if(now-freed>=homeAt)cancel(now);
            return p;
        }
        const float age=float(now-caught);
        if(age>=hold || dt>.055){
            letGo(now,p,false);return p;
        }
        const float distance=gap(p,from)/scale;
        travel+=distance;
        // A short, fast flick counts even when the direction changes.
        rush=std::max(0.f,rush+distance-rushRate*float(dt));
        float load=std::min(1.f,std::max(gap(p,contact)/(scale*128.f),rush/rushLimit));
        strain+=(load-strain)*(1.f-std::exp(-float(dt)*24));
        if(travel>=breakDistance || rush>=rushLimit){
            letGo(now,p,true);return p;
        }
        if(options.force<1 || options.force>3 || same(p,from) || dt==0)return p;
        // Scale the safety cap by elapsed time and DPI. A fixed four-pixel
        // ceiling made all levels feel alike on fast high-DPI movement.
        float envelope=smooth(age/.055f)*smooth((float(hold)-age)/.16f);
        float gain=options.force==1 ? .18f+.054f*strain :
                   options.force==2 ? .46f+.07f*strain : .64f+.036f*strain;
        gain*=envelope;
        int cap=int(std::clamp(std::ceil(750.f*float(dt)*scale),2.f,float(maxCorrection)));
        int dx=dragAxis(p.x-from.x,gain,residualX,cap);
        int dy=dragAxis(p.y-from.y,gain,residualY,cap);
        return {p.x-dx,p.y-dy};
    }
};
}
