#pragma once
#include "encounter.h"
#include "actor.h"
#include "lasso.h"
#include "colony.h"

namespace raid {
struct Pose {
    float x,y,scale,run,aim,pull,turn,cast,back,drag,kick;
    int face;
    PointF grip;
};
struct Scene {
    float w,h,s;
    int wave=0;
    double sampled=0;
    PointF center;
    PointF homes[5]{},origins[5]{},sites[5]{};
    int captain=0;
    int facing[5]{};

    Scene(int width,int height,float zoom):w(float(width)),h(float(height)),s(zoom){}

    void reset(const Colony& locals){
        captain=locals.captain;
        for(int i=0;i<5;i++){
            homes[i]=locals.m[i].home;
            origins[i]=locals.m[i].feet;
        }
    }

    // Near a corner the group fans out into the usable screen instead of
    // piling five characters on the same clamped pixel.
    void layout(float x,float y,float dt,bool init){
        float rx=min(238*s,w*.245f), ry=min(168*s,h*.22f);
        float left=46*s,right=w-46*s,top=88*s,bottom=h-20*s;
        float start=-.68f+.16f*(wave%4);
        constexpr float tau=6.2831853f;
        PointF ring[80];
        int n=0;
        for(int j=0;j<80;j++){
            float a=start+j*tau/80.f;
            PointF q(x+rx*cos(a),y+32*s+ry*sin(a));
            if(q.X>=left&&q.X<=right&&q.Y>=top&&q.Y<=bottom)ring[n++]=q;
        }
        for(int i=0;i<5;i++){
            PointF to=n>=5?ring[(2*i+1)*n/10]:PointF(w*.5f,h*(i+1)/6.f);
            if(n<36){
                float k=(i%2)?.80f:1.13f;
                to.X=clamp(x+(to.X-x)*k,left,right);
                to.Y=clamp(y+(to.Y-y)*k,top,bottom);
            }
            float f=init?1.f:1.f-exp(-dt*13.f);
            sites[i].X+=(to.X-sites[i].X)*f;
            sites[i].Y+=(to.Y-sites[i].Y)*f;
        }
    }
    void render(Graphics& g,const Encounter& e,double now,Cursor p){
        if(!e.visible())return;
        using P=Phase;
        bool init=wave!=e.count;
        float dt=init?0.f:float(now-sampled);
        wave=e.count; sampled=now;
        float t=float(now-e.started);
        bool out=e.phase==P::Retreat;
        bool held=e.phase==P::Tug;
        float after=out?float(now-e.freed):0;
        float age=held||out?float(now-e.caught):0;
        Cursor endpoint=out?e.release:p;
        PointF target(float(endpoint.x),float(endpoint.y));
        if(init)center=target;
        if(e.phase==P::Chase || init){
            float follow=1-exp(-dt*14.f);
            center.X+=(target.X-center.X)*follow;
            center.Y+=(target.Y-center.Y)*follow;
            layout(center.X,center.Y,dt,init);
            for(int i=0;i<5;i++)
                if(init || abs(target.X-sites[i].X)>30*s)facing[i]=target.X>=sites[i].X?1:-1;
        }
        // Once the nooses close the boots stay put. Only the pull from the
        // real pointer makes the bandits slide, and they recoil on release.
        float tension=smooth(age/.18f)*(1-smooth(after/.26f));
        float skid=(held||out)?(.07f+.21f*e.strain)*smooth(age/.19f):0.f;
        float strain=e.strain*(1-smooth(after/.18f));
        Pose poses[5]{};
        for(int i=0;i<5;i++){
            Pose& a=poses[i];
            float u=t-.05f*i;
            float v=after-.033f*i;
            float pop=(.68f+.32f*smooth(u/.32f))*(1-smooth((v-1.66f)/.30f));
            float enter=smooth((u-.22f)/1.44f),leave=smooth((v-.52f)/1.18f);
            float path=enter*(1-leave);
            a.run=4*path*(1-path);
            a.scale=s*pop;
            float spring=v>0?sin(6.2831853f*min(1.f,v/.92f))*exp(-v*2.9f):0.f;
            float toss=e.escaped?1.f:.35f;
            a.kick=toss*smooth(v/.085f)*(1-smooth((v-.14f)/.38f));
            float X=sites[i].X,Y=sites[i].Y;
            if(held||out){
                X+=(endpoint.x-e.contact.x)*skid;
                Y+=(endpoint.y-e.contact.y)*skid;
                X+=(X-target.X)*.44f*spring*toss;
                Y+=(Y-target.Y)*.30f*spring*toss-s*35*a.kick;
            }
            X=clamp(X,s*32,w-s*32);Y=clamp(Y,s*72,h-s*12);
            auto origin=out?homes[i]:origins[i];
            a.x=origin.X+(X-origin.X)*path;
            a.y=origin.Y+(Y-origin.Y)*path;
            float bounce=sin(u*10.f);
            a.y+=s*(32*pop*leave-a.run*((leave>0?68:32)+bounce*bounce*9));
            a.face=leave>0?(homes[i].X>=X?1:-1):facing[i];
            a.aim=clamp(atan2(target.Y-a.y+32*s,abs(target.X-a.x)),-1.12f,1.12f);
            a.pull=tension;
            a.turn=a.face*(leave*6.2831853f-.38f*a.kick);
            a.cast=clamp((u-2.20f)/.56f,-1.f,1.f);
            a.back=clamp(after/(e.escaped?.37f:.48f),0.f,1.f);
            a.drag=strain;
            float dx=a.face*19*cos(a.aim),dy=19*sin(a.aim);
            a.grip=PointF(a.x+s*(dx*cos(a.turn)-dy*sin(a.turn)),
                          a.y+s*(-32+dx*sin(a.turn)+dy*cos(a.turn)));
        }
        // All cords go behind all bodies, including during crossed throws.
        for(int i=0;i<5;i++){
            auto& a=poses[i];
            if(a.cast>-1 && a.back<1)
                lasso(g,a.grip,target,s,i,a.cast,a.pull,a.back,t,a.drag,e.escaped);
        }
        for(int i=0;i<5;i++){
            auto& a=poses[i];
            if(i==captain && t<.44f){
                resident(g,a.x,a.y,a.scale,a.face,i,t*19+i,a.run,t,5,smooth(t/.095f)*smooth((.44f-t)/.17f));
            }else if(a.scale>.01f)
                actor(g,a.x,a.y,a.scale,a.face,i,t*19+i,a.run,a.pull,
                      a.aim,a.turn,t,a.drag,a.kick);
        }
    }
};
}
