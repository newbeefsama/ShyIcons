#pragma once

// Coordinates in the local, right-facing pose. Keep the rope hand stationary
// while the pelvis and shoulders counterbalance its pull.
inline void actor(Graphics& g, float x, float y, float scale, int face, int id,
                  float stride, float run, float pull, float aim, float tumble, float t,
                  float strain=0.f, float recoil=0.f) {
    if (scale < .01f) return;
    const ARGB colors[] = {0xffff5145, 0xff28cfbd, 0xffffb320,
                           0xffa981ff, 0xff4cabff, 0xffff6899};
    Color ink(255,20,19,30), milk(255,255,254,248), scarf(colors[id%6]);
    GraphicsState before = g.Save();
    g.TranslateTransform(x,y-32*scale);
    g.RotateTransform(tumble*57.29578f);
    g.ScaleTransform(face*scale,scale);
    g.TranslateTransform(0.f,32.f);
    float swing=sin(stride), beat=cos(stride);
    float brace=pull*(1-recoil);
    float drag=strain*(1-recoil);
    float step=run*(1-brace);
    float effort=sin(11*t+id)*brace + .65f*drag*sin(28*t+id);
    float hip=-3*brace-1.4f*effort-2*drag;
    float rise=-21+4*brace-3*step*abs(swing)+.8f*sin(t*5+id)+drag+effort;
    float neck=hip+8*step-8*brace-4*drag-7*recoil;
    float shoulder=rise-16+2*brace+recoil;
    // The rope passes the face on a high cast. Duck back to clear it.
    neck-=max(0.f,-aim)*6*(1-step)*(1-brace);
    PointF grip(19*cos(aim),-32+19*sin(aim));
    GraphicsPath body;
    auto limb=[&](PointF a,PointF b,PointF c) {
        body.StartFigure();
        body.AddLine(a,b); body.AddLine(b,c);
    };
    float heel=0;
    for (int d : {-1,1}) {
        // Plant the rear toe and dig the leading heel in. Only the knees
        // and hips flex during the tug, so neither foot swims in place.
        float kick=step*d*swing, lift=step*max(0.f,beat*d);
        float foot=d*(8*(1-step)+10*brace)+18*kick-5*lift;
        foot+=recoil*(d*8+5);
        float h=-2-10*lift-(d<0?2*brace:0.f)-recoil*(9+5*d);
        float knee=hip*.5f+foot*.45f+4+5*lift+brace*(d>0?1:3);
        limb({hip,rise},{knee,-12-6*lift+brace-10*recoil},{foot,h});
        body.AddLine(foot,h,foot+4+brace,h-.6f-d*2.5f*brace);
        if (d<0) heel=foot;
    }
    limb({hip,rise},{hip*.55f+neck*.45f,rise-9},{neck,shoulder});
    limb({neck,shoulder},{(neck+grip.X)*.5f-2,(shoulder+grip.Y)*.5f+6},grip);
    PointF off(neck-12-7*swing*step,shoulder+12+6*step*beat);
    off.X+=(grip.X-5-off.X)*brace;
    off.Y+=(grip.Y+3-off.Y)*brace;
    off.X+=(neck-21-off.X)*recoil;
    off.Y+=(shoulder-9-off.Y)*recoil;
    limb({neck,shoulder},{neck-9+13*brace-4*recoil,shoulder+11-10*recoil},off);
    auto stroke=[&](GraphicsPath& path,Color c,float w) {
        Pen pen(c,w);
        pen.SetLineJoin(LineJoinRound);
        pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
        g.DrawPath(&pen,&path);
    };
    auto oval=[&](Color c,float cx,float cy,float rx,float ry) {
        SolidBrush brush(c);
        g.FillEllipse(&brush,cx-rx,cy-ry,2*rx,2*ry);
    };
    if (drag>.1f) {
        // Two short, staggered skids break away from the back boot.
        for (int j=0;j<2;j++) {
            float phase=fmod(t*4.8f+id*.37f+j*.5f,1.f);
            float length=sin(phase*3.141593f)*drag;
            float sx=heel-3-18*phase, sy=-2.f-j*3.f*phase;
            BYTE a=static_cast<BYTE>(235*length);
            GraphicsPath skid;
            skid.AddLine(sx,sy,sx-12*length,sy-j*2*length);
            stroke(skid,Color(a,21,19,32),3.7f);
            stroke(skid,Color(a,255,242,196),1.6f);
        }
    }
    stroke(body,milk,8.2f);
    stroke(body,ink,4.7f);
    oval(ink,grip.X,grip.Y,3.8f,3.8f);
    oval(ink,off.X,off.Y,3.3f,3.3f);

    g.TranslateTransform(neck+1,shoulder-12);
    g.RotateTransform(aim*22+step*9-brace*7+effort*3-18*recoil);
    float wave=sin(17*t+id)*(3+drag*3)+9*recoil;
    GraphicsPath ties;
    ties.AddBezier(-10.f,-5.f,-17.f,-9.f,-19.f,wave-2,-26.f,wave-7);
    ties.StartFigure();
    ties.AddBezier(-11.f,-5.f,-16.f,1.f,-17.f,1-wave,-22.f,5-wave);
    stroke(ties,milk,7.2f); stroke(ties,ink,5.4f); stroke(ties,scarf,3.4f);
    oval(milk,0,0,15,15); oval(ink,0,0,13.4f,13.4f);
    oval(scarf,0,-4,11.8f,8.2f);
    oval(ink,.3f,2,12.7f,9.3f);
    oval(milk,.5f,7,9,4.6f);
    oval(scarf,-12,-5,3.5f,3.5f);
    if (drag>.16f) {
        float phase=fmod(t*2.7f+id*.31f,1.f);
        float r=3.5f*sqrtf(drag)*sin(phase*3.141593f);
        if (r>.45f) {
            float u=-9-14*phase,v=-11-9*phase+4*phase*phase;
            GraphicsPath drop;
            drop.AddBezier(u+1.6f*r,v+r,u-r,v+1.7f*r,u-2*r,v,u-r,v-r);
            drop.AddBezier(u-r,v-r,u,v-2*r,u+r,v-r,u+1.6f*r,v+r);
            drop.CloseFigure();
            SolidBrush blue(Color(255,60,208,255));
            stroke(drop,milk,2.f);
            g.FillPath(&blue,&drop);
        }
    }
    GraphicsPath eyes;
    bool dazed=abs(sin(tumble*.5f))>.12f || recoil>.18f;
    float blink=fmod(t+.41f*id,2.85f)<.09f ? .8f : 3.2f;
    for (int d : {-1,1}) {
        float u=3.4f+4.6f*d;
        if (recoil>.66f) {
            oval(milk,u,-1,3.6f,4.5f);
            oval(ink,u+.6f,-.5f,1.1f,1.5f);
        } else if (dazed) {
            eyes.StartFigure(); eyes.AddLine(u-2,-3.f,u+2,1.f);
            eyes.StartFigure(); eyes.AddLine(u-2,1.f,u+2,-3.f);
        } else if (drag>.55f) {
            eyes.StartFigure();
            eyes.AddLine(u+d*2,-3.5f,u-d*1.9f,-1.f);
            eyes.AddLine(u-d*1.9f,-1.f,u+d*2,1.5f);
        } else {
            oval(milk,u,-.8f,2.45f,blink);
            if (blink>1) oval(ink,u+.8f,-.5f,1.05f,1.75f);
            Pen brow(ink,2.2f);
            g.DrawLine(&brow,u-2*d,-2.8f,u+3*d,-5.3f);
        }
    }
    if (eyes.GetPointCount()) stroke(eyes,milk,1.75f);
    if (dazed) {
        oval(ink,2.6f,7.8f,4.4f,3.8f);
        oval(scarf,2.6f,9.4f,2.7f,1.45f);
    } else if (drag>.55f) {
        oval(ink,2,7.5f,5.5f,2.8f);
        oval(milk,2,7.1f,4.5f,1.3f);
    } else if (pull>.3f) {
        oval(ink,3,7.4f,3.1f,2.6f);
        oval(scarf,3,8.5f,1.9f,1.f);
    } else {
        Pen grin(ink,1.6f);
        g.DrawArc(&grin,-2.f,4.9f,8.5f,4.1f,5.f,155.f);
    }
    g.Restore(before);
}
