#pragma once
#include "actor.h"

// Draw in the same right-facing local coordinates as actor(). All props follow
// the moving hand or head, with the idle pose shared at both ends of a visit.
inline void resident(Graphics& g, float x, float y, float scale, int face, int id,
                     float stride, float run, float t, int activity, float amount) {
    if (scale < .01f) return;
    const float a=activity==0 ? 0.f : clamp(amount,0.f,1.f);
    const float walk=run*(1-a), phase=t+id*1.713f;
    const float idle=.41f+.08f*sin(phase*3)+walk*(.32f*sin(stride)-.23f);
    float aim=idle;
    switch(activity) {
        case 1: aim=-.54f+.08f*sin(phase*2); break;
        case 2: aim=.67f+.04f*sin(phase*3); break;
        case 3: aim=-.58f+.33f*sin(phase*10); break;
        case 4: aim=-.26f+.31f*sin(phase*9); break;
        case 5: aim=-.86f+.12f*sin(phase*15); break;
    }
    aim=idle+(aim-idle)*a;
    const PointF hand(19*cos(aim),-32+19*sin(aim));
    const float headX=1+8*walk-6*max(0.f,-aim)*(1-walk);
    const float headY=-49-3*walk*abs(sin(stride))+.8f*sin(t*5+id);
    const float headAngle=aim*22+walk*9;
    const Color ink(255,20,19,30), milk(255,255,254,248), gold(255,255,195,72);
    const auto saved=g.Save();
    g.TranslateTransform(x,y);
    g.ScaleTransform(scale*face,scale);
    auto stroke=[&](GraphicsPath& p,Color c,float width) {
        Pen pen(c,width);
        pen.SetLineJoin(LineJoinRound);
        pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
        g.DrawPath(&pen,&p);
    };
    auto oval=[&](Color c,float px,float py,float rx,float ry) {
        SolidBrush b(c);
        g.FillEllipse(&b,px-rx,py-ry,rx*2,ry*2);
    };
    auto line=[&](Color c,float w,float x0,float y0,float x1,float y1) {
        Pen pen(c,w);
        g.DrawLine(&pen,x0,y0,x1,y1);
    };
    const auto pose=g.Save();
    if (activity==2 && a>0) {
        // Roll onto the front arm. Whichever of the toe or wrist is lower
        // determines the ground contact throughout the transition.
        const float angle=a*1.53589f, si=sin(angle), co=cos(angle);
        float floorY=max(12*si+29.4f*co+4.1f,hand.X*si+(hand.Y+32)*co+3.8f);
        g.TranslateTransform(0.f,1.5f-floorY);
        g.RotateTransform(88*a);
        g.TranslateTransform(0.f,32.f);
    }
    actor(g,0,0,1,1,id,stride,walk,0,aim,0,t);
    if (activity==2 && a>.42f) {
        g.TranslateTransform(headX,headY);
        g.RotateTransform(headAngle);
        for (float u : {-1.2f,8.f}) {
            oval(ink,u,-.8f,2.95f,3.8f);
            Pen eyelid(milk,1.7f);
            g.DrawArc(&eyelid,u-2.6f,-2.f,5.2f,3.f,0.f,180.f);
        }
    }
    g.Restore(pose);
    if (a<.015f) { g.Restore(saved); return; }
    if (activity==1) {
        // A brass spyglass pivots at the eye, with a grip below the barrel.
        float tilt=.12f*sin(phase*2);
        float eyeX=headX+7.5f, eyeY=headY-2.4f;
        g.TranslateTransform(eyeX,eyeY);
        g.RotateTransform(tilt*57.29578f);
        g.ScaleTransform(a,a);
        float dx=hand.X-eyeX,dy=hand.Y-eyeY;
        line(ink,4,12,0,dx*cos(tilt)+dy*sin(tilt),dy*cos(tilt)-dx*sin(tilt));
        line(milk,12,1,0,32,0);
        line(ink,9,0,0,32,0);
        line(gold,5,4,0,30,0);
        line(ink,3,14,-4,14,4);
        line(milk,2,17,-1,30,-1);
        oval(milk,32,0,6.6f,9);
        oval(ink,32,0,5.2f,7.7f);
        oval(Color(255,61,203,238),33,0,2.7f,5.3f);
        oval(milk,33,-2,1.4f,1.9f);
    } else if (activity==2) {
        for (int j=0;j<2;j++) {
            float p=fmod(t*.56f+id*.16f+j*.5f,1.f);
            float size=a*(.53f+.65f*p)*min(1.f,min(p,1-p)*6);
            if (size<.07f) continue;
            auto mark=g.Save();
            g.TranslateTransform(26+9*p+2*sin(p*6),-34-34*p);
            g.ScaleTransform(face*size,size); // keep the letters readable
            g.RotateTransform(10*sin(phase*2+j));
            GraphicsPath z;
            z.AddLine(-4.f,-5.f,4.f,-5.f);
            z.AddLine(4.f,-5.f,-4.f,5.f);
            z.AddLine(-4.f,5.f,4.f,5.f);
            stroke(z,ink,5.4f); stroke(z,milk,2.7f);
            g.Restore(mark);
        }
    } else if (activity==3) {
        g.TranslateTransform(headX+26,headY-24+2*sin(phase*4));
        g.ScaleTransform(a,a);
        GraphicsPath bubble;
        bubble.AddArc(-17.f,-10.f,20.f,20.f,90.f,180.f);
        bubble.AddArc(-3.f,-10.f,20.f,20.f,270.f,180.f);
        bubble.AddLine(-2.f,10.f,-11.f,15.f);
        bubble.CloseFigure();
        SolidBrush white(milk);
        g.FillPath(&white,&bubble);
        stroke(bubble,ink,2.2f);
        for(int j=0;j<3;j++)
            oval(ink,8.f*(j-1),-3*max(0.f,sin(phase*8-j*1.6f)),2.35f,2.35f);
    } else if (activity==4) {
        g.TranslateTransform(hand.X,hand.Y);
        g.ScaleTransform(a,a);
        float spin=phase*9;
        float cx=17+4*cos(spin),cy=-16+7*sin(spin);
        float ry=4+4.5f*abs(cos(spin));
        GraphicsPath rope;
        rope.AddBezier(0.f,0.f,7.f,1.f,7.f,cy+ry,cx,cy+ry);
        rope.AddArc(cx-14,cy-ry,28.f,2*ry,90.f,360.f);
        stroke(rope,ink,4.2f); stroke(rope,gold,2.3f);
        oval(ink,cx,cy+ry,3,3); oval(gold,cx,cy+ry,1.8f,1.8f);
    } else if (activity==5) {
        g.TranslateTransform(headX+13,headY-30-3*abs(sin(phase*6)));
        g.RotateTransform(14.f);
        g.ScaleTransform(a,a);
        GraphicsPath surprise;
        surprise.AddLine(0.f,-10.f,0.f,1.f);
        stroke(surprise,milk,13); stroke(surprise,ink,10); stroke(surprise,gold,6);
        oval(milk,0,11,5.6f,5.6f); oval(ink,0,11,4.3f,4.3f); oval(gold,0,11,2.6f,2.6f);
    }
    g.Restore(saved);
}
