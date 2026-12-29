// Sillage - draw.h
// Everything on screen: neon scenes, dashboards, transitions, menus and terminal screens.
// Coordinates are always 720x480; the final pass scales them to the real display.
#pragma once
#include "vox.h"
// Palette colour by letter, with opacity.
static u32 C(char k, double a = 1) { return rgb(pc(k), a); }

// Ellipse outline.
static void circ(f32 x, f32 y, f32 rx, f32 ry, int n, u32 c, f32 w = 1) {
  f32 px = x + rx, py = y;
  for (int i = 1; i <= n; i++) {
    f32 a = i * (f32)TAU / n, X = x + cosf(a) * rx, Y = y + sinf(a) * ry;
    line(px, py, X, Y, c, w);
    px = X;
    py = Y;
  }
}

// Terminal window with cut corners.
static void panel(f32 x, f32 y, f32 w, f32 h, const str& t) {
  u32 b = bgc(.93), c = C('m', .75);
  quad(x + 8, y, x + w, y, x + w, y + h - 8, x, y + h, b);
  quad(x + 8, y, x + 8, y, x, y + 8, x, y + h, b);
  line(x + 8, y, x + w, y, c);
  line(x + w, y, x + w, y + h - 8, c);
  line(x + w, y + h - 8, x + w - 8, y + h, c);
  line(x + w - 8, y + h, x, y + h, c);
  line(x, y + h, x, y + 8, c);
  line(x, y + 8, x + 8, y, c);
  if (t.size()) {
    rect(x + 16, y - 6, tw(t) + 12, 13, bgc());
    text(t, x + 22, y - 5, C('h'));
  }
}

// Dashboard gauge; l is a translation key.
static void bar(f32 x, f32 y, f32 w, double v, u32 c, const char* l) {
  {
    str q = t_(l);
    text(q, x, y, C('m', .8), fit(q, 1.5f, 44));
  }
  f32 X = x + 48, s = w / 12;
  for (int i = 0; i < 12; i++) {
    if (v * 12 > i + .05) rect(X + i * s, y, s - 2.5f, 9, rgb(c, .85));
    else line(X + i * s, y + 8.5f, X + i * s + s - 2.5f, y + 8.5f, C('d', .8));
  }
}

// Background of a selected item.
static void sel(f32 x, f32 y, f32 w, f32 h) {
  rect(x, y, w, h, opt.vox ? rgb(0x3b63b4) : shade(P.m, .2));
  rect(x, y, 5, h, C('m'));
  line(x, y, x + w, y, C('m'));
  line(x, y + h, x + w, y + h, C('m'));
}

// Put the camera on the player, with screen shake.
static void setCam() {
  cam.x = pl.x;
  cam.y = pl.y;
  cam.z = pl.z;
  cam.m = pl.m;
  CX = 360;
  CY = 195;
  if (shake > 0) {
    CX += (rnd() - .5) * 14 * shake;
    CY += (rnd() - .5) * 14 * shake;
  }
}
static f32 dust[150];

// Specks around the camera that show speed.
static void drawDust(double vx, double vy, double vz, double B, u32 col, double al) {
  auto w = [B](double v, double p) {
    double q = fmod(v - p, B);
    if (q < 0) q += B;
    return q - B / 2 + p;
  };
  u32 c = rgb(col, al);
  for (int i = 0; i < 150; i += 3) {
    double x = w(dust[i], cam.x), y = w(dust[i + 1], cam.y), z = w(dust[i + 2], cam.z);
    line3(x, y, z, x + vx, y + vy, z + vz, c);
  }
}

// Explosion sparks.
static void drawParts() {
  for (auto& p : parts)
    if (p.l > 0)
      line3(p.x, p.y, p.z, p.x + p.vx * .05, p.y + p.vy * .05, p.z + p.vz * .05, rgb(p.c, p.l), 1.3f);
}

// Space view, far to near.
static void scene() {
  setCam();
  if (vox()) return voxScene();
  drawStars(false);
  struct It {
    double d;
    int t;
    void* p;
  };
  static vec<It> o;
  o.clear();
  o.push_back({dist3(S), -1, 0});
  for (auto& p : S.planets) o.push_back({dist3(*p), 0, p.get()});
  auto cmp = [](const It& a, const It& b) { return a.d > b.d; };
  std::sort(o.begin(), o.end(), cmp);
  for (auto& i : o) i.t < 0 ? drawSun(S, T) : drawPlanet(*(Planet*)i.p, T);
  o.clear();
  if (S.belt && dist3(*S.belt) < 4000)
    for (auto& k : S.belt->rocks)
      if (k.s > 0) o.push_back({dist3(k), 1, &k});
  for (auto& s : ships) o.push_back({dist3(*s), 0, s.get()});
  if (S.station) o.push_back({dist3(*S.station), 2, 0});
  for (auto& c : cans) o.push_back({dist3(c), 3, &c});
  std::sort(o.begin(), o.end(), cmp);
  for (auto& i : o) {
    if (i.t == 1) {
      auto& k = *(Rock*)i.p;
      drawModel(ROCK[k.mod], k.x, k.y, k.z, k.m, k.s,
                k.hitT > 0     ? 0xffffff
                : k.rich > .8  ? 0x9ae8ff
                : k.rich > .55 ? 0xffc58a
                               : 0xaab4c4);
    } else if (i.t == 0) {
      auto& k = *(Ship*)i.p;
      if (i.d < 6000) drawModel(k.model, k.x, k.y, k.z, k.m, 1.5, k.hitT > 0 ? 0xffffff : k.col);
    } else if (i.t == 2) {
      auto& k = *S.station;
      if (i.d < 20000) drawModel(k.model, k.x, k.y, k.z, k.m, 1, 0x8ff0ff, .05);
    } else {
      auto& k = *(Can*)i.p;
      drawModel(CAN, k.x, k.y, k.z, k.m, 1, 0xffe27a, .2);
    }
  }
  for (auto& s : ships)
    if (s->beam > 0)
      line3(s->x, s->y, s->z, pl.x + s->off - pl.m[3] * 3, pl.y - 3 + s->off, pl.z, rgb(0xff5a40), 2);
  drawParts();
  if (pl.cruise) {
    double k = mn(26, pl.v * .006 + 3);
    drawDust(-pl.m[6] * k, -pl.m[7] * k, -pl.m[8] * k, 200, 0xbfe8ff, .55);
  } else drawDust(pl.vx * -.014, pl.vy * -.014, pl.vz * -.014, 200, 0x9fc8d8, .4);
}

// Four corner brackets.
static void corners(f32 X, f32 Y, f32 s, f32 in, u32 c, f32 w) {
  for (int a = -1; a < 2; a += 2)
    for (int b = -1; b < 2; b += 2) {
      line(X + a * s, Y + b * s, X + a * in, Y + b * s, c, w);
      line(X + a * s, Y + b * s, X + a * s, Y + b * in, c, w);
    }
}

// Label on a world position, or an arrow at the edge when it is off screen.
static void marker(double x, double y, double z, const str& l, u32 col, const str& sub, bool big) {
  tc(x, y, z);
  f32 X = 0, Y = 0;
  if (tz > NEAR) {
    X = CX + tx * F / tz;
    Y = CY - ty * F / tz;
  }
  u32 c = rgb(col);
  if (tz <= NEAR || X < 24 || X > W - 24 || Y < 44 || Y > 352) {
    f32 a = atan2f(-ty, tx);
    X = 360 + cosf(a) * 150;
    Y = 195 + sinf(a) * 120;
    for (f32 e : {2.5f, -2.5f})
      line(X + cosf(a) * 12, Y + sinf(a) * 12, X + cosf(a + e) * 9, Y + sinf(a + e) * 9, c, 1.4f);
    if (big) textC(l, X, Y + 14, rgb(col, .8), 1.4f);
    return;
  }
  f32 s = big ? 13 : 7;
  corners(X, Y, s, s * .45f, c, 1.2f);
  text(l, X + s + 5, Y - 9, c, 1.5f);
  if (sub.size()) text(sub, X + s + 5, Y + 4, rgb(col, .75), 1.5f);
}

// Distances in space and on foot.
static str km(double d) {
  return d > 99999 ? num((int)floor(d / 1000 + .5)) + " MM"
         : d > 999 ? fix1(d / 1000) + " MM"
                   : num(fl(d)) + " KM";
}
static str m_(double d) { return num(fl(d)) + " M"; }

// Dashboard background.
static void cockpit() {
  if (vox()) {
    rect(0, 388, W, 92, bgc(.88));
    rect(0, 384, W, 4, rgb(0xff8a2e));
    rect(250, 372, 220, 108, bgc(.88));
    rect(250, 368, 220, 4, rgb(0xff8a2e));
    return;
  }
  u32 c = C('d', .9), k = C('m', .5);
  quad(0, 392, 250, 372, 470, 372, 720, 392, bgc());
  quad(0, 392, 720, 392, 720, 480, 0, 480, bgc());
  line(0, 392, 250, 372, k, 1.4f);
  line(250, 372, 470, 372, k, 1.4f);
  line(470, 372, 720, 392, k, 1.4f);
  line(0, 60, 34, 0, c);
  line(720, 60, 686, 0, c);
  line(0, 300, 26, 389, c);
  line(720, 300, 694, 389, c);
  line(252, 376, 238, 480, c);
  line(468, 376, 482, 480, c);
}

// Dot on the radar.
struct Blip {
  double x, y, z;
  u32 c;
  bool big;
};
static vec<Blip> bl;

// Top view plus an elevation strip on the right. rg sets the logarithmic range.
static void radar(double rg) {
  f32 x = 344, y = 428, r = 44;
  u32 c = C('d');
  circ(x, y, r, r, 24, C('m', .7));
  circ(x, y, r * .55f, r * .55f, 24, c);
  line(x, y, x - r * .72f, y - r * .7f, c);
  line(x, y, x + r * .72f, y - r * .7f, c);
  double sw = T * 1.6;
  line(x, y, x + cos(sw) * r, y + sin(sw) * r, C('m', .35));
  line(405, 388, 405, 468, C('m', .6));
  line(400, 428, 410, 428, c);
  for (auto& o : bl) {
    toLocal(pl.m, o.x - pl.x, o.y - pl.y, o.z - pl.z);
    double d = hyp(L.x, L.z), D = hyp(d, L.y);
    if (D > rg * 40) continue;
    double q = mn(1, log(1 + d / rg * 20) / 3.05) * r / (d ? d : 1);
    f32 X = x + L.x * q, Y = y - L.z * q, s = o.big ? 2.6f : 1.5f;
    rect(X - s, Y - s, s * 2, s * 2, rgb(o.c));
    f32 e = clampd(L.y / (D ? D : 1), -1, 1) * 36;
    line(407, 428 - e, o.big ? 418 : 413, 428 - e, rgb(o.c), 1.6f);
  }
}

// Last log lines.
static void msgsD() {
  int k = 0;
  for (size_t i = msgs.size(); i-- && k < 3; k++) {
    auto& m = msgs[i];
    text(m.t, 30, 356 - k * 17, C(m.c, mn(1, 6 - (T - m.at)) * (1 - k * .25)));
  }
}

// Contextual action.
static void prompt() {
  if (pl.act.empty()) return;
  f32 y = vox() ? 342 : 292;
  str s = "[" + lab(bX) + "] " + pl.act;
  f32 w = tw(s, 2) + 24;
  rect(360 - w / 2, y, w, 24, bgc(.85));
  line(360 - w / 2, y, 360 + w / 2, y, C('x', .7));
  line(360 - w / 2, y + 24, 360 + w / 2, y + 24, C('x', .7));
  textC(s, 360, y + 6, C('x'), 2);
}
static str danger() { return str(1 + fl(S.st.danger * 4), '!'); }

// Dashboard in space.
static void hudSpace() {
  Obj* e = echoHere();
  cockpit();
  text(S.name, 46, 14, C('h'), 2);
  text(t_(CLS[S.st.cls].n) + " / " + t_(ECO[S.st.eco]), 46, 33, C('m', .75), 1.5f);
  textR(fmt(G.cr) + " CR", 674, 14, C('w'), 2);
  textR(t_("HUD.DANGER", {danger()}), 674, 33, S.st.danger > .6 ? C('a') : C('m', .75), 1.5f);
  if (!pl.jump) {
    if (S.station && target != S.station.get())
      marker(S.station->x, S.station->y, S.station->z, onm(*S.station), P.m, "", false);
    if (e && e != target) marker(e->x, e->y, e->z, e->name, P.x, "", false);
  }
  bl.clear();
  for (auto& p : S.planets) bl.push_back({p->x, p->y, p->z, p->col, false});
  if (S.station) bl.push_back({S.station->x, S.station->y, S.station->z, P.x, false});
  if (S.belt && dist3(*S.belt) < 3000)
    for (auto& k : S.belt->rocks)
      if (k.s > 0) bl.push_back({k.x, k.y, k.z, 0x777f88, false});
  for (auto& c : cans) bl.push_back({c.x, c.y, c.z, 0xffe27a, false});
  for (auto& s : ships) bl.push_back({s->x, s->y, s->z, s->col, true});
  radar(dist3(S.belt ? *(Obj*)S.belt.get() : (Obj&)S) < 3000 || ships.size() ? 160 : 4000);
  if (target) {
    Ship* sh = target->kind == kSHIP ? (Ship*)target : nullptr;
    double d = mx(0, surfD(*target)), eta = pl.v > 5 ? d / pl.v : 0;
    bool hs = sh && sh->role == rPIRATE;
    u32 c = hs ? P.a : target == e ? P.x : P.w;
    marker(target->x, target->y, target->z, onm(*target), c,
           km(d) + (pl.cruise && eta < 999 ? " / " + num(ceil(eta)) + " S" : ""), true);
    text(t_("HUD.TARGET"), 492, 396, C('m', .7), 1.5f);
    {
      str q = onm(*target);
      text(q, 492, 411, rgb(c), fit(q, 1.7f, 140));
    };
    text(sh ? t_("HUD.HULL", {num(ceil(mx(0, sh->hp / sh->hm) * 100))})
         : target->kind == kPLANET
             ? t_(PT[((Planet*)target)->type].n) + (target == e ? " / " + t_("HUD.ECHO") : str())
             : t_(KN[target->kind]),
         492, 427, C('m', .9), 1.5f);
    text(km(d) + (hs ? "  " + t_("HUD.BOUNTY", {num(sh->bounty)}) : str()), 492, 442, C('h'));
  }
  text(t_("HUD.FUEL"), 492, 461, C('m', .8), 1.5f);
  for (int i = 0; i < 12; i++)
    if (G.fuel / 100 * 12 > i + .05) rect(532 + i * 8, 461, 5.5f, 9, G.fuel < 25 ? C('a') : C('w', .85));
    else line(532 + i * 8, 469.5f, 537.5f + i * 8, 469.5f, C('d'));
  text(pl.v < 10000 ? num(fl(pl.v)) : num(fl(pl.v / 1000)) + "K", 640, 396, C('h'), 2.6f);
  {
    str q = pl.cruise ? t_("HUD.CRUISE") : pl.boost ? t_("HUD.BOOST") : str("KM/S");
    text(q, 640, 418, pl.cruise || pl.boost ? C('x') : C('m', .7), fit(q, 1.5f, 72));
  };
  bar(24, 402, 136, pl.sh / SHD[G.up[1]], P.x, "BAR.SHIELD");
  bar(24, 418, 136, G.hull / 100, G.hull < 35 ? P.a : P.m, "BAR.HULL");
  bar(24, 434, 136, pl.thr, P.m, "BAR.THROTTLE");
  bar(24, 450, 136, mn(1, pl.heat), pl.over || pl.heat > .8 ? P.a : P.w, "BAR.HEAT");
  bar(24, 466, 136, pl.cap, P.x, "BAR.BOOST");
  text(t_("HUD.HOLD"), 212, 402, C('m', .7), 1.3f);
  text(num(cargoN()) + "/" + num(hold()), 214, 415, C('h'), 1.4f);
  u32 c = C('h', .9);
  f32 X = CX, Y = CY;
  line(X - 20, Y, X - 8, Y, c);
  line(X + 8, Y, X + 20, Y, c);
  line(X, Y + 8, X, Y + 16, c);
  line(X, Y, X + .5f, Y, c, 1.5f);
  line(X, Y, X + pl.tx * 34, Y - pl.ty * 34, C('m', .5));
  if (pl.beam > 0 && !vox()) {
    const u32 K[] = {0xff8a4a, 0xffe04a, 0x5affc8, 0xff5ad8};
    u32 b = rgb(K[G.up[0]]);
    line(170, 385, X - 2, Y + 2, b, 2.2f);
    line(550, 385, X + 2, Y + 2, b, 2.2f);
  }
  if (pl.jump > 0) {
    textC(t_("HUD.JUMP", {pl.jt.name}), 360, 110, C('x'), 2.4f);
    textC(num(ceil(pl.jump)), 360, 136, C('h'), 4, 1.6f);
  }
  prompt();
  msgsD();
}

// --- Planet surface
const int GN = 48;
static f32 VX[GN * GN], VY[GN * GN], VZ[GN * GN], VH[GN * GN], XX[GN * GN], YY[GN * GN];
static int16_t heads[GN * GN], nxt[64];

// Moving object to draw at the right moment among terrain cells.
struct Dyn {
  int t;
  const void* o;
};
static Dyn dyn[64];
static int ndyn = 0;
static void drawDyn(const Dyn& d);

// Neon terrain around the camera, far cells first. Each cell draws only its far edges, so nothing is
// drawn twice.
static void terrain(double cs_, int R, HCache& cache, int inner, bool objs) {
  Planet& p = *sf.p;
  const double* M = cam.m.m;
  f32 m[9];
  for (int i = 0; i < 9; i++) m[i] = M[i];
  f32 cs = cs_;
  int ci = fl(cam.x / cs_), cj = fl(cam.z / cs_), N = 2 * R + 2;
  f32 w = PT[p.type].water;
  const f32 MX = 760;
  for (int j = 0; j < N; j++)
    for (int i = 0; i < N; i++) {
      int k = j * N + i, I = ci + i - R, J = cj + j - R;
      f32 h = hAt(cache, cs_, I, J);
      if (h <= w) h = w + sinf(T * 1.3 + I * 1.1 + J * .7) * .35f;
      f32 x = I * cs_ - cam.x, y = h - cam.y, z = J * cs_ - cam.z, Z = x * m[6] + y * m[7] + z * m[8];
      VH[k] = h;
      VX[k] = x * m[0] + y * m[1] + z * m[2];
      VY[k] = x * m[3] + y * m[4] + z * m[5];
      VZ[k] = Z;
      if (Z > NEAR) {
        f32 q = F / Z;
        XX[k] = CX + VX[k] * q;
        YY[k] = CY - VY[k] * q;
      }
    }
  for (int a = R; a >= 0; a--)
    for (int sa = a ? -1 : 1; sa < 2; sa += 2)
      for (int b = R; b >= 0; b--)
        for (int sb = b ? -1 : 1; sb < 2; sb += 2) {
          if (a < inner && b < inner) continue;
          int i = R + a * sa, j = R + b * sb, A = j * N + i, B = A + 1, D = A + N, E = D + 1;
          f32 za = VZ[A], zb = VZ[B], zd = VZ[D], ze = VZ[E];
          if (za < NEAR && zb < NEAR && zd < NEAR && ze < NEAR) continue;
          bool cl = za < NEAR || zb < NEAR || zd < NEAR || ze < NEAR;
          f32 dd = sqrtf(a * a + b * b) * cs, f = clampd(1 - dd / MX, 0, 1);
          if (!cl) {
            f32 x0 = XX[A], x1 = XX[B], x2 = XX[D], x3 = XX[E];
            if ((x0 < 0 && x1 < 0 && x2 < 0 && x3 < 0) || (x0 > W && x1 > W && x2 > W && x3 > W) ||
                (YY[A] > H && YY[B] > H && YY[D] > H && YY[E] > H))
              continue;
          }
          bool wet = VH[A] < w + .6f && VH[E] < w + .6f && w > 0;
          f32 sl = (VH[A] - VH[B]) / cs + (VH[A] - VH[D]) / cs;
          u32 col = wet ? 0x3aa8ff : p.col,
              fc = shade(col, (wet ? .1 : clampd(.075 + sl * .05, .02, .17)) * f),
              lc = rgb(col, f * f * (wet ? .4 : .8) * (cs > 20 ? .8 : 1));
          if (cl) {
            int v[4] = {A, B, E, D};
            for (int q = 0; q < 4; q++) {
              int k = v[q];
              pi_[q * 3] = VX[k];
              pi_[q * 3 + 1] = VY[k];
              pi_[q * 3 + 2] = VZ[k];
            }
            fillC(4, fc);
            auto l = [&](int q, int r) { lineC(VX[q], VY[q], VZ[q], VX[r], VY[r], VZ[r], lc); };
            if (sa > 0) l(B, E);
            if (sa < 0 || a == 0) l(A, D);
            if (sb > 0) l(D, E);
            if (sb < 0 || b == 0) l(A, B);
          } else {
            quad(XX[A], YY[A], XX[B], YY[B], XX[E], YY[E], XX[D], YY[D], fc);
            auto l = [&](int q, int r) { line(XX[q], YY[q], XX[r], YY[r], lc); };
            if (sa > 0) l(B, E);
            if (sa < 0 || a == 0) l(A, D);
            if (sb > 0) l(D, E);
            if (sb < 0 || b == 0) l(A, B);
          }
          if (objs) {
            if (dd < 270 && plantAt(ci + i - R, cj + j - R)) {
              const Species& t = sf.flora[pk.sp];
              int n = t.seg.size();
              f32 lod = dd < 70 ? n : dd < 140 ? n * .55f : n * .25f;
              bool lk = sf.look.t && !sf.look.an && sf.look.i == pk.i && sf.look.j == pk.j;
              drawSeg(t.seg, (int)(lod / 6) * 6, pk.x, pk.y, pk.z, pk.a, pk.s,
                      rgb(lk ? 0xffffff : t.col,
                          f * (1 - dd / 330) * (lk && sf.mine > 0 ? .5 + .5 * sin(T * 50) : 1)));
            }
            for (int o = heads[A]; o >= 0; o = nxt[o]) drawDyn(dyn[o]);
          }
        }
}

// Wireframe animal, animated from its species numbers.
static void drawAnimal(const Animal& a) {
  const Species& t = *a.t;
  f32 s = t.s, si = sin(a.a), co = cos(a.a), fat = t.fat;
  double ph = a.ph * a.sp * 1.3 + a.ph;
  int n = t.nseg;
  u32 c = rgb(sf.look.an == &a ? 0xffffff : t.col, .95);
  double bb = t.wing ? 0 : (t.legs ? t.leg : 0) + t.fat * .6;
  auto l = [&](f32 x, f32 y, f32 z, f32 X, f32 Y, f32 Z) {
    line3(a.x + (x * co + z * si) * s, a.y + y * s, a.z + (z * co - x * si) * s, a.x + (X * co + Z * si) * s,
          a.y + Y * s, a.z + (Z * co - X * si) * s, c);
  };
  double px = 0, py = 0, pz = 0, pr = 0;
  for (int i = 0; i <= n; i++) {
    double u = (double)i / n, z = (u - .5) * 2, r = fat * (sin(u * PI) * .8 + .25),
           x = sin(ph * 1.5 + u * 4) * .07, y = bb + sin(u * PI) * .12 + sin(ph * 2 + u * 3) * .03;
    if (i)
      for (int k = 0; k < 4; k++) {
        double A = k / 4. * TAU + .78, B = A + TAU / 4;
        l(px + cos(A) * pr, py + sin(A) * pr, pz, x + cos(A) * r, y + sin(A) * r, z);
        if (i < n) l(x + cos(A) * r, y + sin(A) * r, z, x + cos(B) * r, y + sin(B) * r, z);
      }
    if (t.crest && i < n) l(x, y + r * .7, z, x, y + r + .35 * sin(u * PI), z - .1);
    px = x;
    py = y;
    pz = z;
    pr = r;
  }
  double hy = bb + t.neck, hz = 1.35 + t.neck * .3, h = .2;
  l(0, bb, 1, 0, hy, hz - .1);
  for (int k = 0; k < 4; k++) {
    double A = k / 4. * TAU, B = A + TAU / 4;
    l(cos(A) * h, hy + sin(A) * h, hz, cos(B) * h, hy + sin(B) * h, hz);
    l(cos(A) * h, hy + sin(A) * h, hz, 0, hy - .06, hz + .42);
  }
  for (int k = 0; k < t.horn; k++)
    for (int q = -1; q < 2; q += 2)
      l(q * .1, hy + .15, hz - k * .08, q * (.22 + k * .12), hy + .55 - k * .1, hz - .25 - k * .15);
  double w = sin(ph * 1.8) * .3;
  l(0, bb, -1, w * .5, bb + .1, -1 - t.tail * .5);
  l(w * .5, bb + .1, -1 - t.tail * .5, w, bb + .3, -1 - t.tail);
  for (int i = 0; i < t.legs; i++) {
    double z = t.legs == 1 ? 0 : ((double)i / (t.legs - 1) - .5) * 1.3;
    for (int q = -1; q < 2; q += 2) {
      double f = ph * 3 + i * 2.1 + (q > 0 ? PI : 0), sw = a.sp ? sin(f) * .32 : 0,
             up = a.sp ? mx(0, cos(f)) * .2 : 0, kx = q * (fat + .32), ky = bb * .72 + up;
      l(q * fat * .5, bb, z, kx, ky, z + sw * .5);
      l(kx, ky, z + sw * .5, q * (fat + .26), up, z + sw);
    }
  }
  if (t.wing) {
    double f = sin(ph * 3) * .6, g = t.wing;
    for (int q = -1; q < 2; q += 2) {
      l(0, bb + .1, .5, q * g, bb + f, .1);
      l(q * g, bb + f, .1, 0, bb + .1, -.5);
      l(q * g, bb + f, .1, q * g * 1.6, bb + f * 2.1, -.5);
      l(q * g * 1.6, bb + f * 2.1, -.5, q * g * .6, bb + f * .4, -.35);
    }
  }
}

// Wreck, monolith, beacon or echo.
static void drawPoi(const Poi& o) {
  if (o.k == pWRECK) {
    Mat m;
    yaw(m, o.x);
    pitch(m, -.3);
    roll(m, .5);
    drawModel(WRECK, o.x, o.y + 1.5, o.z, m, 2.2, o.done ? 0x777777 : 0xffb27a);
  } else
    drawModel(o.k == pMONO ? MONO : BEAC, o.x, o.y, o.z, UPM, o.k == pECHO ? 1.5 : 1,
              o.done         ? 0x667066
              : o.k == pECHO ? P.x
                             : 0xffffff);
  if (o.k == pECHO && !o.done)
    for (int i = 0; i < 3; i++) {
      double r = fmod(T * .5 + i / 3., 1), R = r * 26;
      for (int k = 0; k < 16; k++) {
        double a = k / 16. * TAU, b = (k + 1) / 16. * TAU;
        line3(o.x + cos(a) * R, o.y + 19 + r * 5, o.z + sin(a) * R, o.x + cos(b) * R, o.y + 19 + r * 5,
              o.z + sin(b) * R, C('x', 1 - r));
      }
    }
}
static void drawDyn(const Dyn& d) {
  if (d.t == 0) drawAnimal(*(const Animal*)d.o);
  else if (d.t == 1) drawPoi(*(const Poi*)d.o);
  else {
    auto& s = *(const Landed*)d.o;
    drawModel(PLAYER, s.x, s.y, s.z, s.m, 1.7, P.m, .08);
  }
}

// Planet view: sky, sun, horizon, two terrain rings, weather.
static void surface() {
  setCam();
  if (vox()) return voxSurface();
  Planet& p = *sf.p;
  if (mode == mFOOT) CY += sin(sf.walk * PI) * 2;
  drawStars(true);
  double sx = sin(.7), sz = cos(.7), bx = cam.x + sx * 9000, by = cam.y + 1700, bz = cam.z + sz * 9000;
  horizon(bx, by, bz, 900, shade(S.col, .25), rgb(S.col, .9), 2);
  for (int k = 1; k < 7; k++) {
    double y = by - 900 + k * k * 24 + 60, q = sqrt(mx(0, 900 * 900 - (y - by) * (y - by)));
    line3(bx - sz * q, y, bz + sx * q, bx + sz * q, y, bz - sx * q, rgb(S.col, .75 - k * .08), 2.4 - k * .2);
  }
  Planet& mo = *S.planets[(p.i + 1) % S.planets.size()];
  if (&mo != &p)
    horizon(cam.x - 6000, cam.y + 3600, cam.z + 5200, 700, shade(mo.col, .05), rgb(mo.col, .5), 1.2f);
  for (int e = 0; e < 6; e++) {
    double y = cam.y - 130 + e * e * 60;
    u32 c = rgb(p.col, .42 - e * .065);
    for (int i = 0; i < 28; i++) {
      double a = i / 28. * TAU, b = (i + 1) / 28. * TAU;
      line3(cam.x + cos(a) * 5000, y, cam.z + sin(a) * 5000, cam.x + cos(b) * 5000, y, cam.z + sin(b) * 5000,
            c);
    }
  }
  for (int i = 0; i < 8; i++) {
    double a = i / 8. * TAU;
    tc(cam.x + cos(a) * 30000, cam.y - 60, cam.z + sin(a) * 30000);
    pi_[i * 3] = tx;
    pi_[i * 3 + 1] = ty;
    pi_[i * 3 + 2] = tz;
  }
  fillC(8, shade(p.col, .018));
  ndyn = 0;
  const int R = 21, N = 2 * R + 2;
  int ci = fl(cam.x / CS), cj = fl(cam.z / CS);
  memset(heads, -1, sizeof heads);
  auto add = [&](int t, const void* o, double x, double z) {
    int i = fl(x / CS) - ci + R, j = fl(z / CS) - cj + R;
    if (i < 0 || j < 0 || i > 2 * R || j > 2 * R || ndyn > 63) return;
    dyn[ndyn] = {t, o};
    nxt[ndyn] = heads[j * N + i];
    heads[j * N + i] = ndyn++;
  };
  for (auto& a : sf.an) add(0, a.get(), a->x, a->z);
  for (auto& o : sf.pois) add(1, &o, o.x, o.z);
  if (sf.hasShip) add(2, &sf.ship, sf.ship.x, sf.ship.z);
  terrain(CS2, 14, HC2, 5, false);
  terrain(CS, R, HC, 0, true);
  drawParts();
  struct We {
    f32 a, b, c;
    u32 k;
    f32 al;
    double vy, vx;
  };
  static const We WE[] = {{1, -7, 0, 0x6ac8ff, .4f, -90, 0},    {.3f, .3f, .1f, 0, .7f, 3, 0},
                          {6, -.4f, 1, 0xffc56a, .35f, -2, 60}, {.3f, -.5f, .2f, 0xffffff, .8f, -9, 0},
                          {.5f, .6f, .2f, 0xff8a5a, .7f, 3, 0}, {0, 0, 0, 0, 0, 0, 0},
                          {.3f, .4f, .3f, 0xe8ff6a, .7f, 3, 0}};
  const We& q = WE[p.type];
  if (q.al > 0) {
    double dy = fmod(T * q.vy, 200), dx = fmod(T * q.vx, 200), cx = cam.x - dx, cy = cam.y - dy;
    auto f = [](double a, double b) {
      double r = fmod(a - b, 70);
      if (r < 0) r += 70;
      return r - 35;
    };
    u32 c = rgb(q.k ? q.k : p.col2, q.al);
    for (int i = 0; i < 150; i += 3) {
      double X = cam.x + f(dust[i], cx), Y = cam.y + f(dust[i + 1], cy), Z = cam.z + f(dust[i + 2], cam.z);
      line3(X, Y, Z, X + q.a * .35, Y + q.b * .35, Z + q.c * .35, c);
    }
  }
}
// Angle wrapped to -PI..PI.
static double angd(double a) { return fmod(fmod(a + PI, TAU) + TAU, TAU) - PI; }

// Dashboard over a planet and on foot.
static void hudSurf() {
  Planet& p = *sf.p;
  bool foot = mode == mFOOT;
  if (!foot) cockpit();
  else {
    quad(0, 398, 720, 398, 720, 480, 0, 480, bgc(.9));
    line(0, 398, 720, 398, C('m', .5));
  }
  text(p.name, 46, 14, C('h'), 2);
  text(t_(PT[p.type].n) + " / " + t_(PT[p.type].w[0] ? PT[p.type].w : "WEATHER.CALM"), 46, 33, C('m', .75),
       1.5f);
  textR(fmt(G.cr) + " CR", 674, 14, C('w'), 2);
  double h = atan2(pl.m[6], pl.m[8]);
  for (int i = 0; i < 24; i++) {
    double d = angd(i / 24. * TAU - h);
    if (fabs(d) < .75) {
      f32 X = 360 + d * 190;
      line(X, 16, X, i % 6 ? 21 : 26, C('m', .8));
      if (i % 6 == 0) textC((t_("HUD.COMPASS") + "NESW").substr(i / 6, 1), X, 30, C('h'), 1.6f);
    }
  }
  bl.clear();
  const Poi* n = nullptr;
  double nd = 1e9;
  for (auto& o : sf.pois) {
    bl.push_back({o.x, o.y, o.z, o.done ? 0x556055 : P.x, !o.done});
    double d = hyp(o.x - pl.x, o.z - pl.z) - (o.k == pECHO ? 1e5 : 0);
    if (!o.done && d < nd) {
      nd = d;
      n = &o;
    }
  }
  for (auto& a : sf.an) bl.push_back({a->x, a->y, a->z, a->t->col, false});
  if (sf.hasShip) bl.push_back({sf.ship.x, sf.ship.y, sf.ship.z, P.m, true});
  radar(60);
  if (n)
    marker(n->x, n->y + 14, n->z, t_(PKN[n->k]), n->k == pECHO ? P.x : P.w, m_(hyp(n->x - pl.x, n->z - pl.z)),
           true);
  if (foot) {
    auto& s = sf.ship;
    double d = hyp(s.x - pl.x, s.z - pl.z);
    if (d > 20) marker(s.x, s.y + 5, s.z, t_("HUD.SHIP"), P.m, m_(d), false);
  }
  text(t_("HUD.HOLD"), 492, 461, C('m', .8), 1.5f);
  text(num(cargoN()) + "/" + num(hold()) + " T", 540, 461, C('h'), 1.5f);
  if (foot) {
    bar(24, 410, 136, G.o2 / 100, G.o2 < 25 ? P.a : P.x, "BAR.O2");
    bar(24, 428, 136, G.suit / 100, G.suit < 35 ? P.a : P.m, "BAR.SUIT");
    bar(24, 446, 136, pl.cap, P.w, "BAR.JET");
    auto& k = sf.look;
    if (k.t) {
      bool kn = isKnown(*k.t);
      text(t_(SKN[k.t->kind]), 492, 408, C('m', .7), 1.5f);
      text(kn ? k.t->name : t_("HUD.UNKNOWN"), 492, 423, C(kn ? 'h' : 'x'), 1.6f);
      text(k.an ? (kn ? t_(k.t->mood) : t_("HUD.BEHAVIOR")) : t_("HUD.HARVEST"), 492, 440, C('m', .8), 1.5f);
      double m = k.an ? 0 : sf.mine / .75;
      if (m > 0 || sf.scan > 0) {
        double v = m ? m : sf.scan / .9;
        line(330, 222, 390, 222, C('d'));
        line(330, 222, 330 + 60 * v, 222, C('x'), 4);
      }
      double y = k.y + (k.an ? k.t->s : 2);
      tc(k.an ? k.an->x : k.x, k.an ? k.an->y + k.t->s : y, k.an ? k.an->z : k.z);
      if (tz > NEAR) {
        if (vox())
          corners(CX + tx * F / tz, CY - ty * F / tz, clampd((k.an ? k.t->s : 2) * F / tz * .9, 12, 70),
                  clampd((k.an ? k.t->s : 2) * F / tz * .5, 7, 40), C('w'), 3);
        else line(CX + 7, CY, CX + tx * F / tz, CY - ty * F / tz, C('x', .3));
      }
    }
    u32 c = C('h', .85);
    for (int i = 0; i < 3; i++) {
      f32 a = i / 3. * TAU - PI / 2;
      line(CX + cosf(a) * 4, CY + sinf(a) * 4, CX + cosf(a) * 9, CY + sinf(a) * 9, c);
    }
    if (sf.beam && !vox())
      for (int i = 0; i < 3; i++) {
        f32 a = (rnd() - .5) * 5, b = (rnd() - .5) * 5;
        line(560 + i * 4, 398, CX + a, CY + b, rgb(i ? P.x : 0xffffff, .8), i ? 1 : 2);
      }
  } else {
    bar(24, 402, 136, pl.sh / SHD[G.up[1]], P.x, "BAR.SHIELD");
    bar(24, 418, 136, G.hull / 100, G.hull < 35 ? P.a : P.m, "BAR.HULL");
    bar(24, 434, 136, pl.thr, P.m, "BAR.THROTTLE");
    bar(24, 450, 136, pl.cap, P.x, "BAR.BOOST");
    text(t_("HUD.ALT"), 492, 396, C('m', .7), 1.5f);
    text(m_(mx(0, sf.alt)), 492, 411, C('h'), 2.4f);
    text(t_("HUD.ORBIT"), 492, 436, C('m', .7), 1.5f);
    text(num(fl(pl.v)), 640, 396, C('h'), 2.6f);
    text("M/S", 640, 418, C('m', .7), 1.5f);
    u32 c = C('h');
    line(CX - 26, CY, CX - 9, CY, c);
    line(CX + 9, CY, CX + 26, CY, c);
    line(CX - 4, CY + 4, CX, CY, c);
    line(CX + 4, CY + 4, CX, CY, c);
  }
  prompt();
  msgsD();
}

// Transition effects.
static void drawTr() {
  double u = tr->t / tr->dur, t = tr->t;
  if (tr->k == tJUMP) {
    if (u < .62) {
      rect(0, 0, W, H, rgb(0, mn(1, u * 8)));
      const int n = 7;
      f32 q[14];
      bool has = false;
      double ph = t * (6 + t * 5);
      int f0 = fl(ph);
      for (int k = 26; k >= 0; k--) {
        double z = (k - fmod(ph, 1)) * .55 + .25;
        if (z < .02) continue;
        double r = 250 / z, a = k * .14 + f0 * .14 + t * .5, cx = 360 + sin(t * 2 + z * .6) * 16 * z,
               cy = 240 + cos(t * 1.6 + z * .5) * 12 * z, al = clampd(1.2 - z / 13, 0, 1);
        f32 p[14];
        for (int i = 0; i < n; i++) {
          double b = a + (double)i / n * TAU;
          p[i * 2] = cx + cos(b) * r;
          p[i * 2 + 1] = cy + sin(b) * r;
        }
        const u32 K[] = {P.x, P.m, 0xff5ad8};
        for (int i = 0; i < n; i++) {
          int j = (i + 1) % n;
          line(p[i * 2], p[i * 2 + 1], p[j * 2], p[j * 2 + 1], rgb(K[(k + f0) % 3], al), 1.4f);
          if (has) line(p[i * 2], p[i * 2 + 1], q[i * 2], q[i * 2 + 1], rgb(P.x, al * .35));
        }
        memcpy(q, p, sizeof p);
        has = true;
      }
      textC(t_("FX.TRANSIT"), 360, 440, C('h', .8), 2);
    } else rect(0, 0, W, H, rgb(0xffffff, mx(0, 1 - (u - .6) * 6)));
  } else if (tr->k == tENTRY || tr->k == tEXIT) {
    double a = sin(mn(1, u) * PI);
    Rng r(fl(T * 30));
    for (int i = 0; i < 90 * a; i++) {
      double b = r() * TAU, q = r.r(60, 340), l = q + r.r(40, 160) * a;
      const u32 K[] = {0xff7a3a, 0xffd05a, 0xffffff, P.x};
      line(360 + cos(b) * q * 1.3, 205 + sin(b) * q, 360 + cos(b) * l * 1.3, 205 + sin(b) * l,
           rgb(r.p(K), a * .8), 1.4f);
    }
    double f = clampd(1 - fabs(u - .6) * 5, 0, 1);
    bool ex = tr->k == tEXIT;
    rect(0, 0, W, H, rgb(ex ? 0 : 0xffe0b0, f * (ex ? 1 : .9)));
    textC(t_(ex ? "FX.EXIT" : "FX.ENTRY"), 360, 90, C('w', a), 2.2f);
  } else {
    double f = clampd(1 - fabs(u - .6) * 2.6, 0, 1);
    f32 h = 240 * f;
    if (h > 0) {
      rect(0, 0, W, h, rgb(0x010302));
      rect(0, H - h, W, h, rgb(0x010302));
      line(0, h, W, h, C('m'), 1.5f);
      line(0, H - h, W, H - h, C('m'), 1.5f);
    }
    if (tr->k == tDOCK && u < .6) textC(t_("FX.DOCK"), 360, 110, C('x'), 2.2f);
  }
}
// --- Screens
struct Fk {
  int b;
  const char* k;
};

// Key hints at the bottom of the screen.
static void foot_(std::initializer_list<Fk> a) {
  str s;
  for (auto& e : a)
    s += (s.size() ? "  " : "") + (e.b < 0 ? str("[L1/R1] ") : "[" + lab(e.b) + "] ") + t_(e.k);
  text(s, 30, 456, C('m', .8), fit(s, 1.5f, 660));
}
static str br(int b) { return "[" + lab(b) + "] "; }

// Station screens.
static void drawDock() {
  if (vox())
    for (int i = 0; i < 12; i++) rect(0, i * 40, W, 41, rgb(mix_(0x24346a, 0x161d40, i / 11.)));
  text("/ " + onm(*S.station), 30, 18, C('h'), 2.4f);
  text(S.name + "  " + t_(ECO[S.st.eco]), 30, 40, C('m', .8), 1.6f);
  textR(fmt(G.cr) + " CR", 690, 18, C('w'), 2.4f);
  textR(t_("HUD.HOLD") + " " + num(cargoN()) + "/" + num(hold()) + " T", 690, 40, C('m', .8), 1.6f);
  const str tb[] = {t_("TAB.MARKET"), t_("TAB.WORKSHOP"), t_("TAB.CONTRACTS")};
  for (int i = 0; i < 3; i++) {
    f32 x = 30 + i * 130;
    if (tab == i) {
      sel(x, 57, 120, 21);
      text(tb[i], x + 10, 62, C('h'), fit(tb[i], 1.9f, 106), 1.3f);
    } else {
      line(x, 78, x + 120, 78, C('d'));
      text(tb[i], x + 10, 62, C('m', .7), fit(tb[i], 1.9f, 106));
    }
  }
  f32 b0 = CX, b1 = CY;
  cam.x = cam.y = 0;
  cam.z = -150;
  cam.m = Mat();
  CX = 590;
  CY = 205;
  Mat m;
  yaw(m, .7);
  pitch(m, .4);
  roll(m, T * .25);
  if (vox()) {
    voxStatic();
    voxSystem();
    voxFog(1e9, 2e9, 0);
    drawMesh(mSTATION, 0, 0, 0, m, 1, true);
  } else drawModel(S.station->model, 0, 0, 0, m, 1, P.x, .05);
  CX = b0;
  CY = b1;
  auto hi = [](bool s, f32 y, f32 h) {
    if (s) {
      rect(30, y, 440, h, C('m', .16));
      text(">", 34, y + (h > 30 ? 9 : 7), C('h'), 1.8f);
    }
  };
  if (tab == 0) {
    u32 c0 = C('m', .65);
    text(t_("MARKET.GOODS"), 46, 86, c0, 1.5f);
    text(t_("MARKET.PRICE"), 236, 86, c0, 1.5f);
    text(t_("MARKET.TREND"), 306, 86, c0, 1.5f);
    text(t_("MARKET.OWNED"), 400, 86, c0, 1.5f);
    for (int i = 0; i < NG; i++) {
      f32 y = 110 + i * 31;
      bool s = menuI == i;
      int p = price(S.st, i);
      double r = (double)p / GOODS[i].p - 1;
      hi(s, y - 7, 26);
      u32 c = C(s ? 'h' : 'm');
      {
        str q = t_(GOODS[i].n);
        text(q, 50, y, c, fit(q, 1.8f, 176));
      };
      text(GOODS[i].e < 0 ? "-" : num(p), 236, y, c, 1.8f);
      int n = clampd(floor(r * 8 + .5), -4, 4);
      line(340, y - 2, 340, y + 12, C('d'));
      if (n) rect(n > 0 ? 340 : 340 + n * 8, y + 1, abs(n) * 8, 8, n > 0 ? C('w', .8) : C('x', .8));
      text(G.cargo[i] ? num(G.cargo[i]) : ".", 420, y, G.cargo[i] ? C('h') : C('d'), 1.8f);
    }
    text(t_("MARKET.LOW"), 496, 320, C('x', .8), 1.5f);
    text(t_("MARKET.HIGH"), 496, 338, C('w', .8), 1.5f);
    foot_({{bA, "ACT.BUY"}, {bX, "ACT.SELL"}, {-1, "ACT.TAB"}, {bB, "ACT.LAUNCH"}});
  } else if (tab == 1) {
    auto r = shopRows();
    for (size_t i = 0; i < r.size(); i++) {
      f32 y = 108 + i * 46;
      bool s = menuI == (int)i;
      hi(s, y - 9, 40);
      text(r[i].n, 50, y, C(s ? 'h' : 'm'), 1.8f);
      text(r[i].s, 50, y + 17, C('m', .7), 1.5f);
      textR(r[i].c < 0 ? t_("SHOP.MAX") : fmt(r[i].c) + " CR", 460, y + 4,
            r[i].c < 0      ? C('d')
            : G.cr < r[i].c ? C('a', .8)
                            : C('w'),
            1.8f);
    }
    foot_({{bA, "ACT.INSTALL"}, {-1, "ACT.TAB"}, {bB, "ACT.LAUNCH"}});
  } else {
    f32 y = 90;
    auto row = [&](const Mission& m, int i, bool act) {
      bool s = menuI == i;
      if (s) rect(30, y - 7, 440, 36, C('m', .16));
      {
        str q = jobTxt(m);
        text(q, 42, y, C(s ? 'h' : 'm'), fit(q, 1.7f, 420));
      };
      text((act && m.k ? num(m.p) + "/" + num(m.q) + "  " : str()) + t_("JOB.REWARD", {fmt(m.rw)}), 42,
           y + 16, C('w', .8), 1.5f);
      y += 38;
    };
    text(t_("JOB.OFFERS"), 30, y, C('m', .65), 1.5f);
    y += 20;
    if (offers.empty()) {
      text(t_("JOB.NOOFFERS"), 42, y, C('d'), 1.6f);
      y += 24;
    }
    for (size_t i = 0; i < offers.size(); i++) row(offers[i], i, false);
    y += 2;
    text(t_("JOB.ACTIVE"), 30, y, C('m', .65), 1.5f);
    y += 20;
    if (G.mis.empty()) text(t_("JOB.NOACTIVE"), 42, y, C('d'), 1.6f);
    for (size_t i = 0; i < G.mis.size(); i++) row(G.mis[i], offers.size() + i, true);
    if (y < 445) foot_({{bA, "ACT.ACCEPT"}, {-1, "ACT.TAB"}, {bB, "ACT.LAUNCH"}});
  }
  int k = 0;
  for (size_t i = msgs.size(); i-- && k < 2; k++)
    textR(msgs[i].t, 690, 372 + k * 17, C(msgs[i].c, 1 - k * .4), 1.5f);
}

// Star map and system view.
static void drawMap() {
  Star h = here();
  if (vox())
    for (int i = 0; i < 12; i++) rect(0, i * 40, W, 41, rgb(mix_(0x141338, 0x2c2560, i / 11.)));
  text(mp.sys ? t_("MAP.SYSTEM", {S.name}) : t_("MAP.TITLE"), 30, 18, C('h'), 2.4f);
  if (mp.sys) {
    auto a = targets(false);
    Obj* e = echoHere();
    double M = 1;
    for (auto& p : S.planets) M = mx(M, hyp(p->x, p->z));
    auto X = [&](double x) { return (f32)(500 + x / M * 180); };
    auto Y = [&](double z) { return (f32)(220 + z / M * 100); };
    for (auto& p : S.planets) {
      double r = hyp(p->x, p->z) / M;
      circ(500, 220, r * 180, r * 100, 40, C('d', .7));
    }
    for (auto o : a) {
      f32 r = o == &S ? 9 : o->R ? 3 + o->R / 260 : 3;
      circ(X(o->x), Y(o->z), r, r, 10, rgb(o == &S ? S.col : o->col ? o->col : P.x), 1.3f);
    }
    if (menuI < (int)a.size()) {
      f32 x = X(a[menuI]->x), y = Y(a[menuI]->z);
      u32 c = C('h');
      line(x - 16, y, x - 10, y, c);
      line(x + 10, y, x + 16, y, c);
      line(x, y - 16, x, y - 10, c);
      line(x, y + 10, x, y + 16, c);
    }
    if (back_ == mSPACE) {
      f32 x = X(pl.x), y = Y(pl.z);
      line(x - 4, y + 4, x, y - 5, C('h'));
      line(x + 4, y + 4, x, y - 5, C('h'));
    }
    for (size_t i = 0; i < a.size(); i++) {
      f32 y = 68 + i * 37;
      auto o = a[i];
      bool s = menuI == (int)i;
      if (s) rect(24, y - 7, 270, 35, C('m', .16));
      text(onm(*o), 36, y, o == e ? C('x') : C(s ? 'h' : 'm'));
      text((o == e ? t_("HUD.ECHO") + " / " : str()) +
               t_(o->kind == kPLANET ? PT[((Planet*)o)->type].n : KN[o->kind]) +
               (back_ == mSPACE ? "  " + km(dist3(*o)) : ""),
           36, y + 15, C('m', .7), 1.5f);
    }
    foot_({{bA, "ACT.TARGET"}, {bX, "ACT.GALAXY"}, {bB, "ACT.CLOSE"}});
    return;
  }
  const f32 K = 13.5f;
  auto px = [&](double x) { return (f32)(360 + (x - mp.x) * K); };
  auto py = [&](double z, double y = 0) { return (f32)(225 - (z - mp.z) * K * .6 - y * 4); };
  double g0 = floor((mp.x - 28) / 8) * 8, g1 = floor((mp.z - 28) / 8) * 8;
  for (int i = 0; i < 8; i++) {
    f32 x = px(g0 + i * 8);
    line(x, 60, x, 400, C('d', .28));
    f32 y = py(g1 + i * 8);
    if (y > 60 && y < 400) line(20, y, 700, y, C('d', .28));
  }
  double R = RNG_[G.up[3]];
  for (int i = 1; i < 48; i += 2) {
    double a = i / 48. * TAU, b = (i + 1) / 48. * TAU;
    line(px(h.x + cos(a) * R), py(h.z + sin(a) * R), px(h.x + cos(b) * R), py(h.z + sin(b) * R), C('m', .8));
  }
  int ci = fl(mp.x / CELL), cj = fl(mp.z / CELL);
  bool e = G.echo < 5 && G.et.ok;
  for (int i = -8; i <= 8; i++)
    for (int j = -7; j <= 7; j++) {
      auto s = starAt(ci + i, cj + j);
      if (!s) continue;
      f32 x = px(s->x), y = py(s->z, s->y), y0 = py(s->z);
      if (x < 24 || x > 696 || y < 62 || y > 398) continue;
      bool in = sdist(*s, h) <= R;
      line(x, y0, x, y, C('d', .7));
      f32 r = s->cls > 3 ? 3.4f : 2.4f;
      rect(x - r, y - r, r * 2, r * 2, rgb(CLS[s->cls].c, in ? 1 : .45));
      if (s->eco < 4 && in) line(x - 4, y + 6, x + 4, y + 6, C('x', .7));
      if (s->seed == h.seed) circ(x, y, 9, 9, 4, C('h'));
      if (e && G.et.cx == s->cx && G.et.cz == s->cz) {
        f32 q = 8 + fmod(T * 14, 14);
        circ(x, y, q, q, 12, C('x', 1 - (q - 8) / 16), 1.3f);
        text(t_("HUD.ECHO"), x + 12, y - 14, C('x'), 1.6f);
      }
      for (auto& m : G.mis)
        if (m.k == 0 && m.cx == s->cx && m.cz == s->cz) text(t_("MAP.DELIVERY"), x + 10, y + 8, C('w'), 1.5f);
    }
  if (mp.has) {
    Star s = mp.sel;
    f32 x = px(s.x), y = py(s.z, s.y);
    bool same = s.seed == h.seed;
    line(px(h.x), py(h.z, h.y), x, y, C('m', .5));
    corners(x, y, 14, 7, C('h'), 1.3f);
    double d = sdist(s, h);
    panel(454, 292, 242, 144, s.name);
    f32 yy = 309;
    auto r = [&](const char* k, const str& v, char c) {
      str q = t_(k);
      if (v.empty()) text(q, 466, yy, C(c), fit(q, 1.5f, 220));
      else {
        text(q, 466, yy, C(c), fit(q, 1.5f, 78));
        text(v, 550, yy, C(c), fit(v, 1.5f, 140));
      }
      yy += 17;
    };
    r("MAP.STAR", t_(CLS[s.cls].n), 'm');
    r("MAP.PLANETS", num(s.np), 'm');
    r("MAP.ECONOMY", t_(ECO[s.eco]), 'm');
    r("MAP.DANGER", str(1 + fl(s.danger * 4), '!'), s.danger > .6 ? 'a' : 'm');
    r("MAP.DISTANCE", fix1(d) + " " + t_("UNIT.LY"), d > R ? 'a' : 'h');
    r("MAP.FUEL", same ? str("-") : num(ceil(jumpCost(s))) + " / " + num(fl(G.fuel)),
      !same && jumpCost(s) > G.fuel ? 'a' : 'h');
    if (same) r("MAP.HERE", "", 'x');
    else if (mp.et && T - mp.et < 2) r(mp.err.c_str(), "", 'a');
  }
  text(t_("MAP.RANGE", {num(R)}), 30, 42, C('m', .8), 1.5f);
  foot_({{bA, "ACT.JUMP"}, {bX, "ACT.SYSTEM"}, {bY, "ACT.ECHO"}, {bB, "ACT.CLOSE"}});
}

// Settings list.
static void drawOpts(f32 x, f32 y) {
  auto o = OPTS();
  for (size_t i = 0; i < o.size(); i++) {
    bool s = menuI == (int)i;
    f32 Y = y + i * 26;
    if (s) rect(x, Y - 7, 440, 25, C('m', .16));
    text(o[i].n, x + 12, Y, C(s ? 'h' : 'm'), fit(o[i].n, 1.8f, 300));
    textR(o[i].v, x + 430, Y, C('w'));
  }
}

// Pause menu, log, codex and settings.
static void drawPause() {
  rect(0, 0, W, H, vox() ? rgb(0x141b36, .72) : rgb(0x010302, .8));
  if (mtab == 0) {
    panel(210, 96, 300, 250, t_("PAUSE.TITLE"));
    auto M = MENU();
    for (size_t i = 0; i < M.size(); i++) {
      bool s = menuI == (int)i;
      f32 y = 128 + i * 40;
      if (s) sel(222, y - 9, 276, 32);
      text(M[i], 240, y, C(s ? 'h' : 'm'), 2.1f, s ? 1.4f : .9f);
    }
    textC(G.echo < 5 ? t_("PAUSE.ECHO", {num(G.echo + 1), G.et.name}) : t_("PAUSE.ALLECHOES"), 360, 370,
          C('x'));
  } else if (mtab == 1) {
    panel(60, 50, 600, 390, t_("PAUSE.LOG"));
    f32 y = 78;
    auto r = [&](const char* a_, const str& b, char c = 'h') {
      str a = t_(a_);
      text(a, 84, y, C('m', .75), fit(a, 1.7f, 206));
      text(b, 300, y, C(c));
      y += 23;
    };
    r("LOG.ECHOES", num(G.echo) + " / 5", 'x');
    if (G.echo < 5)
      r("LOG.NEXT",
        G.et.name + " (" + fix1(sdist(*starAt(G.et.cx, G.et.cz), here())) + " " + t_("UNIT.LY") + ")", 'x');
    r("LOG.CREDITS", fmt(G.cr), 'w');
    r("LOG.SPECIES", num(G.disc.size()));
    r("LOG.PIRATES", num(G.kills));
    r("LOG.JUMPS", num(G.jumps));
    y += 10;
    text(t_("LOG.CONTRACTS"), 84, y, C('m', .75));
    y += 22;
    if (G.mis.empty()) text(t_("LOG.NONE"), 84, y, C('d'));
    for (auto& m : G.mis) {
      text(jobTxt(m) + (m.k ? "  " + num(m.p) + "/" + num(m.q) : str()) +
               (m.k && m.p >= m.q ? "  " + t_("LOG.TOSTATION") : str()),
           84, y, C('h'), 1.6f);
      y += 20;
    }
    foot_({{bB, "ACT.BACK"}});
  } else if (mtab == 2) {
    panel(30, 46, 660, 394, t_("CODEX.TITLE"));
    int N = G.disc.size();
    if (!N) textC(t_("CODEX.EMPTY"), 360, 230, C('m'));
    else {
      int o = std::max(0, std::min(menuI - 5, N - 11));
      for (int i = 0; i < 11 && o + i < N; i++) {
        auto& d = G.disc[o + i];
        bool s = o + i == menuI;
        f32 y = 68 + i * 33;
        if (s) rect(42, y - 7, 290, 31, C('m', .16));
        text(d.n, 54, y, C(s ? 'h' : 'm'), 1.6f);
        text(t_(SKN[d.k]), 54, y + 13, C('m', .65), 1.4f);
      }
      auto& d = G.disc[menuI];
      static Species sp;
      static str who;
      if (who != d.n) {
        who = d.n;
        Planet p;
        p.seed = d.s;
        p.type = d.ty;
        p.col = d.c1;
        p.col2 = d.c2;
        auto v = d.k == sFAUNA ? genFauna(p) : genFlora(p);
        sp = d.i < (int)v.size() ? v[d.i] : Species();
      }
      f32 b0 = CX, b1 = CY;
      yawM(cam.m, 0, -.18);
      CX = 515;
      CY = 250;
      if (sp.kind == sFAUNA) {
        cam.x = 0;
        cam.y = sp.s * 1.6;
        cam.z = -sp.s * 5.6;
        Animal a;
        a.t = &sp;
        a.x = a.z = 0;
        a.a = T * .6;
        a.ph = fmod(T, 1000);
        a.sp = 2;
        drawAnimal(a);
      } else {
        double m = 1;
        for (size_t i = 0; i + 2 < sp.seg.size(); i += 3)
          m = mx(m, mx(sp.seg[i + 1], hyp(sp.seg[i], sp.seg[i + 2]) * 1.45));
        cam.x = 0;
        cam.y = m * .7;
        cam.z = -m * 2.3;
        drawSeg(sp.seg, sp.seg.size(), 0, 0, 0, T * .5, 1, rgb(sp.col));
      }
      CX = b0;
      CY = b1;
      text(d.n, 352, 70, C('h'), 2);
      text(t_("CODEX.ORIGIN", {d.p}), 352, 92, C('m'), 1.5f);
      text(t_("CODEX.REWARD", {num(d.v)}) + (sp.mood.size() ? "  " + t_(sp.mood) : str()), 352, 108, C('w'),
           1.5f);
    }
    foot_({{bB, "ACT.BACK"}});
  } else {
    panel(110, 90, 500, 262, t_("MENU.SETTINGS"));
    drawOpts(140, 116);
    foot_({{bA, "ACT.CHANGE"}, {bB, "ACT.BACK"}});
  }
}
static Planet TP;

// Prepare the planet of the title screen.
static void initTitle() {
  TP.col = 0x35e0c8;
  TP.R = 600;
  TP.x = 470;
  TP.y = -150;
  TP.z = 1080;
  TP.ring = true;
  TP.type = 0;
  for (int k = 0; k < (LA + 1) * LO; k++)
    TP.g[k] =
        nz(sph[k * 3] * 2.2 + sph[k * 3 + 1] * 1.7 + 9, sph[k * 3 + 2] * 2.2 - sph[k * 3 + 1] * 1.3 + 9, 51) *
            .7 +
        nz(sph[k * 3] * 5 + 20, sph[k * 3 + 2] * 5 + sph[k * 3 + 1] * 4 + 20, 5) * .3;
  Rng r(99);
  for (f32& d : dust) d = r() * 200;
}

// Title screen.
static void drawTitle() {
  cam.x = cam.y = cam.z = 0;
  yawM(cam.m, sin(T * .1) * .05);
  CX = 360;
  CY = 240;
  if (vox()) {
    voxStatic();
    for (int i = 0; i < 12; i++) rect(0, i * 40, W, 41, rgb(mix_(0x1b1a52, 0x6a4a9a, i / 11.)));
    for (int i = 0; i < 420 * 4; i += 4)
      if (bg[i + 2] > .3f)
        rect(360 + bg[i] / bg[i + 2] * F, 240 - bg[i + 1] / bg[i + 2] * F, 1 + i % 3, 1 + i % 3,
             rgb(0xffffff, bg[i + 3]));
  } else drawStars(false);
  double on = clampd((tt - 1.6) / 1.2, 0, 1);
  if (on > 0) {
    if (vox()) {
      voxFog(1e9, 2e9, 0);
      Mat r;
      yaw(r, T * .08);
      pitch(r, .25);
      zn = 100;
      zf = 3000;
      drawMesh(mTITLE_, 430, -110, 1120, r, 560, true);
      zn = .5;
      zf = 900;
    } else drawPlanet(TP, T * 5);
    Mat m;
    yawM(m, 2.3 + sin(T * .3) * .1, .1);
    roll(m, sin(T * .5) * .3);
    if (vox()) drawMesh(mPLAYER, 5 + sin(T * .4) * 2, -7 + cos(T * .5), 42, m, 1.5, true);
    else drawModel(PLAYER, 6 + sin(T * .4) * 2, -7 + cos(T * .5), 62, m, 1.5, P.w, .1, 1.2f);
    str s = "SILLAGE";
    f32 k = 11;
    for (int o = 4; o >= 0; o -= 4)
      for (int i = 0; i < s.size() * on && i < 7; i++)
        text(str(1, s[i]), 44 + i * k * 5.6f + o, 72 + o, o ? C('x', .25) : C('h'), k, o ? 1 : 2.6f);
    line(44, 152, 44 + 590 * on, 152, C('m'), 1.5f);
    text(t_("TITLE.TAG"), 46, 164, C('m'));
  }
  if (tt < 3.2) {
    double n = tt * 70;
    for (int i = 0; i < 6; i++) {
      str l = t_("BOOT." + num(i + 1));
      if (n > 0)
        text(l.substr(0, mn(n, l.size())), 44, 240 + i * 22, C(i == 5 ? 'w' : 'm', clampd(3.4 - tt, 0, 1)),
             1.9f);
      n -= l.size();
    }
  } else if (mtab == 4) {
    int n = langs.size(), v = std::min(n, 6), o = std::max(0, std::min(menuI - 3, n - v));
    panel(180, 232, 360, 56 + v * 32, "LANGUE / LANGUAGE");
    for (int i = 0; i < v; i++) {
      bool s = menuI == o + i;
      f32 y = 262 + i * 32;
      if (s) sel(200, y - 8, 320, 28);
      textC(langs[o + i].name, 360, y, C(s ? 'h' : 'm'), 2, s ? 1.4f : .9f);
    }
    textC("[" + lab(bA) + "] OK", 360, 262 + v * 32, C('x'), 1.6f);
  } else if (mtab == 3) {
    panel(110, 196, 500, 260, t_("MENU.SETTINGS"));
    drawOpts(140, 222);
  } else {
    auto M = TM();
    for (size_t i = 0; i < M.size(); i++) {
      f32 y = (M.size() > 4 ? 226 : 240) + i * 40;
      bool s = menuI == (int)i;
      str t = tmTxt(M[i]);
      if (s) sel(44, y - 9, tw(t, 2.1f) + 34, 32);
      text(t, 60, y, C(s ? 'h' : 'm'), 2.1f, s ? 1.5f : 1);
    }
    text(t_("TITLE.HINT", {lab(bA)}), 46, 446, C('m', .7), 1.5f);
    textR(t_("TITLE.VERSION", {SILLAGE_VERSION}), 690, 446, C('m', .7), 1.5f);
  }
}

// Dialogue box, typed letter by letter.
static void drawDlg() {
  auto& l = dlg->l;
  f32 h = l.size() * 21 + 62, y = mx(50, 190 - h / 2);
  panel(90, y, 540, h, dlg->title);
  double n = dlg->t * 55;
  for (size_t i = 0; i < l.size(); i++) {
    if (n > 0) text(l[i].substr(0, mn(n, l[i].size())), 112, y + 24 + i * 21, C('h'), 1.75f);
    n -= l[i].size();
  }
  if (n > 0 && fmod(T, 1) < .6) textR(br(bA) + t_("ACT.NEXT"), 612, y + h - 22, C('x'));
}
static double fps = 60, cpu = 0;

// Draw the current frame into the vertex buffer.
static void draw() {
  nq = 0;
  cmds.clear();
  if (mode == mTITLE) drawTitle();
  else {
    Mode v = mode == mMAP || mode == mPAUSE ? back_ : mode;
    if (mode == mDOCK) drawDock();
    else if (mode == mMAP) drawMap();
    else if (mode == mDEAD) {
      if (sf.p) surface();
      else scene();
      rect(0, 0, W, H, rgb(0x200000, mn(.7, hot * .4)));
      textC(t_("DEAD.TITLE"), 360, 180, C('a'), 5, 2);
      textC(G.why, 360, 226, C('w'), 2);
      if (hot > 2) textC(br(bA) + t_("ACT.RESCUE"), 360, 290, C('h'), 1.9f);
    } else {
      if (v == mSPACE) {
        scene();
        if (mode != mPAUSE) hudSpace();
      } else if (v == mSURF || v == mFOOT) {
        surface();
        if (mode != mPAUSE) hudSurf();
      }
      if (pl.hurt > 0 && mode != mPAUSE) {
        u32 c = C('a', pl.hurt);
        for (int i = 0; i < 4; i++) {
          f32 a = 3 + i * 3, b = 717 - i * 3, e = 477 - i * 3;
          line(a, a, b, a, c);
          line(a, e, b, e, c);
          line(a, a, a, e, c);
          line(b, a, b, e, c);
        }
      }
      if (mode == mPAUSE) drawPause();
    }
    if (tr) drawTr();
    if (dlg) drawDlg();
  }
  if (opt.perf) {
    char b[80];
    snprintf(b, 80, "%d %s  %.1f MS  %d QUADS", (int)(fps + .5), t_("UNIT.FPS").c_str(), cpu,
             nq + (vox() ? voxQ : 0));
    rect(220, 0, 280, 14, rgb(0, .8));
    textC(b, 360, 3, C('w'), 1.4f);
  }
}
