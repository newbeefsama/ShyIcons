#pragma once

// Coordinates in device pixels. All ropes share a clear opening around the cursor.
inline void lasso(Graphics& g, PointF hand, PointF target, float scale, int id,
                  float cast, float tension, float retract, float t,
                  float strain = 0.f, bool escaped = false) {
    if (scale <= 0 || cast <= -1.f || retract >= 1.f) return;
    constexpr float pi = 3.14159265f;
    auto smooth = [](float a) {
        a = std::clamp(a, 0.f, 1.f);
        return a * a * (3.f - 2.f * a);
    };
    const float s = scale;
    float strength = smooth((cast + 1.f) * 4.f) * (1.f - smooth(retract));
    if (strength < .01f) return;
    const float flight = smooth(cast);
    const float back = smooth(retract);
    const float wind = std::min(cast, 0.f) * 4.f * pi + id * .6f;
    const float wave = t * 10.f + id * 1.7f;
    const bool broken = escaped && retract > 0.f;
    const float load = smooth(strain) * smooth((flight - .8f) * 5.f) * (1.f - back);
    const float base = std::clamp(tension, 0.f, 1.f) * flight * (1.f - back);
    const float tight = base + (1.f - base) * load;
    const float dx = target.X - hand.X, dy = target.Y - hand.Y;
    float cx = hand.X + (dx * flight + s * (1.f - flight) * 30.f * cosf(wind)) * (1.f - back);
    float cy = hand.Y + (dy * flight + s * (1.f - flight) * (10.f * sinf(wind) - 42.f)
               - s * (58.f * sinf(pi * flight) + 35.f * sinf(pi * back))) * (1.f - back);
    const float angle = atan2f(hand.Y - cy, hand.X - cx);
    const float co = cosf(angle), si = sinf(angle);
    const float radius = s * strength * (22.f + 10.f * sinf(pi * flight)
                                         - tight * 6.f - load * 1.8f);
    const float flat = 1.f - .58f * (1.f - flight) - .4f * back;
    PointF knot(cx + radius * co, cy + radius * flat * si);
    float lx = knot.X - hand.X, ly = knot.Y - hand.Y;
    float length = sqrtf(lx * lx + ly * ly);
    const float slack = (1.f - tight) * std::min(length * .20f, 38.f * s);
    const float snap = sinf(pi * back) * 32.f * s;
    // Dragging draws out the slack and sends a small transverse wave along the cord.
    const float tremor = load * std::min(length * .022f, 3.2f * s);
    const float wiggle = (slack * .44f + snap + .75f * s) * sinf(wave + back * 14.f)
                         + tremor * sinf(2.6f * wave);
    PointF c1(hand.X + lx * .31f - si * wiggle, hand.Y + ly * .31f + co * wiggle + slack);
    const float trail = wiggle + tremor * sinf(2.6f * wave - 1.6f);
    PointF c2(hand.X + lx * .73f + si * trail, hand.Y + ly * .73f - co * trail + slack + snap);

    GraphicsPath path;
    path.AddBezier(hand, c1, c2, knot);
    // At impact the loops overlap. Show just the short wrap at each knot
    // except for one continuous loop to keep the middle legible.
    const float join = smooth((flight - .8f) * 5.f) * (broken ? 1.f : 1.f - smooth(back * 6.f));
    const float split = broken ? smooth(retract * 5.f) : 0.f;
    const float sweep = (id == 0 ? 360.f : 360.f - 317.f * join) * (1.f - split);
    if (sweep > .5f) {
        path.StartFigure();
        path.AddArc(cx - radius, cy - radius * flat, radius * 2.f, radius * 2.f * flat,
                    angle * 180.f / pi - sweep * .5f, sweep);
    }
    if (broken) {
        // The loop tears open and two loose ends whip back with the knot.
        float tail = split * strength * s;
        float flick = 5.f * sinf(18.f * retract + id * 1.4f);
        for (int k = -1; k <= 1; k += 2) {
            float along = 12.f + k * 2.f, across = 4.3f * k + flick;
            path.StartFigure();
            path.AddBezier(knot,
                PointF(knot.X - 4.f * co * tail, knot.Y - 4.f * si * tail),
                PointF(knot.X - (7.f * co - si * flick) * tail,
                       knot.Y - (7.f * si + co * flick) * tail),
                PointF(knot.X - (along * co + across * si) * tail,
                       knot.Y - (along * si - across * co) * tail));
        }
    }
    BYTE alpha = static_cast<BYTE>(255.f * strength);
    Pen edge(Color(alpha, 44, 28, 23), 4.4f * s);
    Pen cord(Color(alpha, 255, BYTE(195 - 55 * load), BYTE(72 - 29 * load)), 2.45f * s);
    Pen twist(Color(alpha, 255, 242, BYTE(165 + 61 * load)), 1.55f * s);
    REAL dash[] = {1.7f, 3.7f};
    twist.SetDashPattern(dash, 2);
    if (load > .01f) twist.SetDashOffset(1.7f * load * sinf(wave * 1.8f));
    edge.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
    cord.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
    g.DrawPath(&edge, &path);
    g.DrawPath(&cord, &path);
    g.DrawPath(&twist, &path);
    SolidBrush seam(Color(alpha, 66, 37, 22)), gold(Color(alpha, 255, 225, 123));
    g.FillEllipse(&seam, knot.X - 3.6f*s, knot.Y - 3.6f*s, 7.2f*s, 7.2f*s);
    g.FillEllipse(&gold, knot.X - 2.f*s, knot.Y - 2.f*s, 4.f*s, 4.f*s);

    // One pair of short streaks per bandit, outside the cursor's clear opening.
    // Use individual directions even when several bandits pull from the same side.
    if (broken && retract < .78f) {
        const float u = retract / .78f;
        const float travel = u * (2.f - u);
        const float flash = smooth(u * 9.f) * (1.f - smooth((u - .25f) / .75f));
        const BYTE a = BYTE(255 * flash);
        Pen rim(Color(a, 65, 36, 23), 4.1f * s);
        Pen spark(Color(a, 255, 238, 127), 2.2f * s);
        rim.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
        spark.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
        for (int j = 0; j < 2; ++j) {
            const float theta = id * 2.39996f + .46f * j - .35f;
            const float ax = cosf(theta), ay = sinf(theta);
            const float d = (18.f + (31.f - 11.f * j) * travel) * s;
            const float h = (13.f - 6.f * j) * flash * s;
            PointF p(target.X + ax * d, target.Y + ay * d + 6.f * s * u * u);
            PointF q(p.X + ax * h, p.Y + ay * h);
            g.DrawLine(&rim, p, q);
            g.DrawLine(&spark, p, q);
        }
    }
}
