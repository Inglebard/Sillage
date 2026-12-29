// Sillage - render.h
// Neon wireframe renderer for OpenGL ES 2.
//
// Lines and filled faces are all quads in one vertex buffer, submitted back to front (painter's
// algorithm), so a neon frame is a single draw call with no depth buffer. The scene is drawn at
// 720x480, then blurred at a quarter of that size for the glow, then sent through a CRT shader.
#pragma once
#include "core.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengles2.h>
static struct {
  int pal = 0, glow = 1, crt = 1, snd = 1, inv = 0, perf = 0, vox = 0;
} opt;
static void voxFlush();
static void voxInit();
const int W = 720, H = 480, MQ = 16000;

// Vertex: position in 720x480 pixels, side (-1..1, used to soften line edges, 0 for fills), colour.
struct Vtx {
  f32 x, y, s;
  u32 c;
};
static Vtx vb[MQ * 4];
static int nq = 0, peakQ = 0;

// Pack 0xRRGGBB and an opacity into the byte order OpenGL expects.
static inline u32 rgb(u32 c, double a = 1) {
  u32 A = a <= 0 ? 0 : a >= 1 ? 255 : (u32)(a * 255);
  return (c >> 16 & 255) | (c & 0xff00) | (c & 255) << 16 | A << 24;
}

// Same colour, darker.
static inline u32 shade(u32 c, double k) {
  return rgb((u32)((c >> 16 & 255) * k) << 16 | (u32)((c >> 8 & 255) * k) << 8 | (u32)((c & 255) * k));
}
static f32 CX = 360, CY = 195;
const f32 F = 420, NEAR = .3f;
static struct {
  double x, y, z;
  Mat m;
} cam;

// Soft-edged line, w pixels wide.
static inline void line(f32 x1, f32 y1, f32 x2, f32 y2, u32 c, f32 w = 1) {
  if (nq >= MQ) return;
  f32 dx = x2 - x1, dy = y2 - y1, l = sqrtf(dx * dx + dy * dy);
  if (l < .01f) {
    dx = 1;
    dy = 0;
    l = 1;
    x2 += .8f;
  }
  w = (w * .5f + .65f) / l;
  f32 nx = -dy * w, ny = dx * w;
  Vtx* o = vb + nq++ * 4;
  o[0] = {x1 + nx, y1 + ny, 1, c};
  o[1] = {x1 - nx, y1 - ny, -1, c};
  o[2] = {x2 + nx, y2 + ny, 1, c};
  o[3] = {x2 - nx, y2 - ny, -1, c};
}

// Filled quad, corners in perimeter order.
static inline void quad(f32 a, f32 b, f32 c, f32 d, f32 e, f32 f, f32 g, f32 h, u32 col) {
  if (nq >= MQ) return;
  Vtx* o = vb + nq++ * 4;
  o[0] = {a, b, 0, col};
  o[1] = {c, d, 0, col};
  o[2] = {g, h, 0, col};
  o[3] = {e, f, 0, col};
}

// Filled rectangle.
static void rect(f32 x, f32 y, f32 w, f32 h, u32 c) { quad(x, y, x + w, y, x + w, y + h, x, y + h, c); }
static f32 tx, ty, tz;

// World position to camera space, left in tx,ty,tz.
static inline void tc(double x, double y, double z) {
  const double* m = cam.m.m;
  x -= cam.x;
  y -= cam.y;
  z -= cam.z;
  tx = x * m[0] + y * m[1] + z * m[2];
  ty = x * m[3] + y * m[4] + z * m[5];
  tz = x * m[6] + y * m[7] + z * m[8];
}

// Camera-space line, clipped against the near plane.
static inline void lineC(f32 ax, f32 ay, f32 az, f32 bx, f32 by, f32 bz, u32 c, f32 w = 1) {
  if (az < NEAR) {
    if (bz < NEAR) return;
    f32 t = (NEAR - az) / (bz - az);
    ax += (bx - ax) * t;
    ay += (by - ay) * t;
    az = NEAR;
  } else if (bz < NEAR) {
    f32 t = (NEAR - bz) / (az - bz);
    bx += (ax - bx) * t;
    by += (ay - by) * t;
    bz = NEAR;
  }
  if ((ax > az && bx > bz) || (ax < -az && bx < -bz)) return;
  f32 p = F / az, q = F / bz;
  line(CX + ax * p, CY - ay * p, CX + bx * q, CY - by * q, c, w);
}

// World-space line.
static inline void line3(double ax, double ay, double az, double bx, double by, double bz, u32 c, f32 w = 1) {
  tc(ax, ay, az);
  f32 x = tx, y = ty, z = tz;
  tc(bx, by, bz);
  lineC(x, y, z, tx, ty, tz, c, w);
}
static f32 pi_[192], po[256];

// Fill the convex camera-space polygon stored in pi_, clipped against the near plane.
static void fillC(int n, u32 c) {
  int m = 0;
  for (int i = 0; i < n; i++) {
    int a = i * 3, b = (i + 1) % n * 3;
    f32 az = pi_[a + 2], bz = pi_[b + 2];
    if (az >= NEAR) {
      po[m++] = CX + pi_[a] * F / az;
      po[m++] = CY - pi_[a + 1] * F / az;
    }
    if ((az >= NEAR) != (bz >= NEAR)) {
      f32 t = (NEAR - az) / (bz - az);
      po[m++] = CX + (pi_[a] + (pi_[b] - pi_[a]) * t) * F / NEAR;
      po[m++] = CY - (pi_[a + 1] + (pi_[b + 1] - pi_[a + 1]) * t) * F / NEAR;
    }
  }
  for (int i = 2; i < m - 2; i += 4) {
    int e = std::min(i + 4, m - 2);
    quad(po[0], po[1], po[i], po[i + 1], po[i + 2], po[i + 3], po[e], po[e + 1], c);
  }
}
static f32 mv[600];
static uint8_t vis[64];
static int ord_[64];
static f32 dep[64];

// Draw a convex-part model with hidden lines removed: parts sorted by depth, back faces skipped,
// visible faces filled dark.
static void drawModel(const Model& M, double x, double y, double z, const Mat& m, double s, u32 col,
                      double fillK = .07, f32 w = 1) {
  tc(x, y, z);
  f32 R = M.r * s, ox = tx, oy = ty, oz = tz;
  if (oz < -R) return;
  if (fabsf(ox) > oz * .95f + R * 1.6f) return;
  f32 px = R * F / std::max(oz, 1.f);
  if (px < 2.2f) {
    if (oz > 1) {
      f32 X = CX + ox * F / oz, Y = CY - oy * F / oz;
      line(X - 1.5f, Y, X + 1.5f, Y, rgb(col), 1.4f);
    }
    return;
  }
  int n = M.parts.size();
  const Mat& k = cam.m;
  u32 c = rgb(col, clampd(px / 12, .35, 1)), fc = shade(col, fillK);
  f32 q[9];
  for (int a = 0; a < 3; a++)
    for (int b = 0; b < 3; b++)
      q[a * 3 + b] = (m[a * 3] * k[b * 3] + m[a * 3 + 1] * k[b * 3 + 1] + m[a * 3 + 2] * k[b * 3 + 2]) * s;
  for (int i = 0; i < n; i++) {
    const f32* g = M.parts[i].c;
    f32 X = ox + g[0] * q[0] + g[1] * q[3] + g[2] * q[6], Y = oy + g[0] * q[1] + g[1] * q[4] + g[2] * q[7],
        Z = oz + g[0] * q[2] + g[1] * q[5] + g[2] * q[8], d = X * X + Y * Y + Z * Z;
    int j = i;
    while (j && dep[j - 1] < d) {
      dep[j] = dep[j - 1];
      ord_[j] = ord_[j - 1];
      j--;
    }
    dep[j] = d;
    ord_[j] = i;
  }
  for (int o = 0; o < n; o++) {
    const Part& p = M.parts[ord_[o]];
    const auto& v = p.v;
    for (size_t i = 0; i < v.size(); i += 3) {
      mv[i] = ox + v[i] * q[0] + v[i + 1] * q[3] + v[i + 2] * q[6];
      mv[i + 1] = oy + v[i] * q[1] + v[i + 1] * q[4] + v[i + 2] * q[7];
      mv[i + 2] = oz + v[i] * q[2] + v[i + 1] * q[5] + v[i + 2] * q[8];
    }
    for (size_t i = 0; i < p.f.size(); i++) {
      const Face& f = p.f[i];
      int a = f.i[0] * 3, b = f.i[1] * 3, d = f.i[2] * 3;
      f32 ux = mv[b] - mv[a], uy = mv[b + 1] - mv[a + 1], uz = mv[b + 2] - mv[a + 2], wx = mv[d] - mv[a],
          wy = mv[d + 1] - mv[a + 1], wz = mv[d + 2] - mv[a + 2];
      vis[i] =
          (uy * wz - uz * wy) * mv[a] + (uz * wx - ux * wz) * mv[a + 1] + (ux * wy - uy * wx) * mv[a + 2] < 0;
      if (vis[i]) {
        for (int e = 0; e < f.n; e++) memcpy(pi_ + e * 3, mv + f.i[e] * 3, 12);
        fillC(f.n, fc);
      }
    }
    for (const Edge& e : p.e)
      if (vis[e.f] || vis[e.g]) {
        f32 *a = mv + e.a * 3, *b = mv + e.b * 3;
        lineC(a[0], a[1], a[2], b[0], b[1], b[2], c, w);
      }
  }
}

// Draw the first n numbers of a segment list (plants), turned by a and scaled by s.
static void drawSeg(const vec<f32>& g, int n, double x, double y, double z, double a, double s,
                    u32 c) {  // the basis is rotated once, so each point costs a single matrix product
  const double* m = cam.m.m;
  f32 co = cos(a) * s, si = sin(a) * s, S = s;
  tc(x, y, z);
  f32 ox = tx, oy = ty, oz = tz;
  f32 q[9] = {(f32)(co * m[0] - si * m[2]),
              (f32)(co * m[3] - si * m[5]),
              (f32)(co * m[6] - si * m[8]),
              (f32)(S * m[1]),
              (f32)(S * m[4]),
              (f32)(S * m[7]),
              (f32)(si * m[0] + co * m[2]),
              (f32)(si * m[3] + co * m[5]),
              (f32)(si * m[6] + co * m[8])};
  for (int i = 0; i < n; i += 6) {
    const f32* p = &g[i];
    lineC(ox + p[0] * q[0] + p[1] * q[3] + p[2] * q[6], oy + p[0] * q[1] + p[1] * q[4] + p[2] * q[7],
          oz + p[0] * q[2] + p[1] * q[5] + p[2] * q[8], ox + p[3] * q[0] + p[4] * q[3] + p[5] * q[6],
          oy + p[3] * q[1] + p[4] * q[4] + p[5] * q[7], oz + p[3] * q[2] + p[4] * q[5] + p[5] * q[8], c);
  }
}

// Visible disc of a sphere, filled and outlined.
static void horizon(double bx, double by, double bz, double R, u32 fill, u32 col, f32 w) {
  static f32 cir[144];
  tc(bx, by, bz);
  double d2 = (double)tx * tx + (double)ty * ty + (double)tz * tz, d = sqrt(d2);
  if (d <= R * 1.001) return;
  double k = 1 - R * R / d2, r = R * sqrt(k), cx = tx * k, cy = ty * k, cz = tz * k, nx = tx / d, ny = ty / d,
         n_ = tz / d, ux = ny, uy = -nx, l = hyp(ux, uy);
  if (l < .01) {
    ux = 1;
    uy = 0;
    l = 1;
  }
  ux /= l;
  uy /= l;
  double vx = -n_ * uy, vy = n_ * ux, vz = nx * uy - ny * ux;
  int N = r * F / d > 40 ? 48 : 20;
  for (int i = 0; i < N; i++) {
    double a = (double)i / N * TAU, c = cos(a) * r, s = sin(a) * r;
    cir[i * 3] = pi_[i * 3] = cx + ux * c + vx * s;
    cir[i * 3 + 1] = pi_[i * 3 + 1] = cy + uy * c + vy * s;
    cir[i * 3 + 2] = pi_[i * 3 + 2] = cz + vz * s;
  }
  if (fill) fillC(N, fill);
  if (col)
    for (int i = 0; i < N; i++) {
      int a = i * 3, b = (i + 1) % N * 3;
      lineC(cir[a], cir[a + 1], cir[a + 2], cir[b], cir[b + 1], cir[b + 2], col, w);
    }
}

// Planet ring: the half behind the planet, then the half in front.
static void ring(const Planet& p, double d, bool back) {
  static f32 cs[49][2];
  static bool in = false;
  if (!in) {
    in = true;
    for (int i = 0; i < 49; i++) {
      cs[i][0] = cos(i / 48. * TAU);
      cs[i][1] = sin(i / 48. * TAU);
    }
  }
  for (int q = 0; q < 4; q++) {
    double R = p.R * (1.5 + q * .16);
    u32 c = rgb(q & 1 ? p.col : 0xffffff, .45);
    for (int i = 0; i < 48; i++) {
      double a = cs[i][0], b = cs[i][1], e = cs[i + 1][0], f = cs[i + 1][1], x = p.x + a * R, z = p.z + b * R,
             y = p.y + a * R * .25, D = hyp(x - cam.x, y - cam.y, z - cam.z);
      if ((D > d) == back) line3(x, y, z, p.x + e * R, p.y + e * R * .25, p.z + f * R, c);
    }
  }
}
static f32 gc[(LA + 1) * LO * 3];
static uint8_t gv[(LA + 1) * LO];

// Wireframe planet with bright land and dim sea. Detail depends on its size on screen.
static void drawPlanet(const Planet& p, double t) {
  tc(p.x, p.y, p.z);
  f32 ox = tx, oy = ty, oz = tz;
  double d = hyp(tx, ty, tz), px = p.R * F / d;
  if (oz < -p.R) return;
  if (px < 1.6) {
    if (oz > 0) {
      f32 X = CX + ox * F / oz, Y = CY - oy * F / oz;
      line(X - 1.6f, Y, X + 1.6f, Y, rgb(p.col), 2);
    }
    return;
  }
  if (p.ring && px > 4) ring(p, d, true);
  horizon(p.x, p.y, p.z, p.R, shade(p.col, .05), rgb(p.col, .95), 1.4f);
  if (px > 30) horizon(p.x, p.y, p.z, p.R * 1.05, 0, rgb(p.col, .28), 1);
  if (px > 7) {
    int st = px > 110 ? 1 : 2;
    const double* m = cam.m.m;
    double a = t * .012 + p.i;
    f32 ca = cos(a), sa = sin(a), R = p.R, vx = cam.x - p.x, vy = cam.y - p.y, vz = cam.z - p.z;
    for (int j = 0; j <= LA; j += st)
      for (int i = 0; i < LO; i += st) {
        int k = j * LO + i, q = k * 3;
        f32 X = sph[q] * ca + sph[q + 2] * sa, Y = sph[q + 1], Z = sph[q + 2] * ca - sph[q] * sa;
        gv[k] = X * vx + Y * vy + Z * vz > R;
        if (gv[k]) {
          gc[q] = ox + (X * m[0] + Y * m[1] + Z * m[2]) * R;
          gc[q + 1] = oy + (X * m[3] + Y * m[4] + Z * m[5]) * R;
          gc[q + 2] = oz + (X * m[6] + Y * m[7] + Z * m[8]) * R;
        }
      }
    u32 hi = rgb(p.col, .85), lo = rgb(p.col, .2);
    bool gas = p.type == 7;
    for (int j = st; j <= LA; j += st)
      for (int i = 0; i < LO; i += st) {
        int k = j * LO + i, q = k * 3, e = j * LO + (i + st) % LO, u = k - st * LO;
        if (!gv[k]) continue;
        if (j < LA && gv[e])
          lineC(gc[q], gc[q + 1], gc[q + 2], gc[e * 3], gc[e * 3 + 1], gc[e * 3 + 2],
                p.g[k] + p.g[e] > 1.04f ? hi : lo);
        if (gv[u] && !gas)
          lineC(gc[q], gc[q + 1], gc[q + 2], gc[u * 3], gc[u * 3 + 1], gc[u * 3 + 2],
                p.g[k] + p.g[u] > 1.04f ? hi : lo);
      }
  }
  if (p.ring && px > 4) ring(p, d, false);
}

// The star and its rays.
static void drawSun(const System& S, double t) {
  tc(0, 0, 0);
  double d = hyp(tx, ty, tz), R = S.R;
  f32 X0 = tx, Y0 = ty, Z0 = tz;
  horizon(0, 0, 0, R, shade(S.col, .35), rgb(S.col), 2.5f);
  for (int k = 1; k < 4; k++)
    horizon(0, 0, 0, R * (1 + k * .07 + sin(t * .8 + k) * .02), 0, rgb(S.col, .5 / k), 1.2f);
  if (Z0 > 0) {
    f32 X = CX + X0 * F / Z0, Y = CY - Y0 * F / Z0;
    double r = mx(3, R * F / d);
    for (int i = 0; i < 20; i++) {
      double a = i / 20. * TAU + t * .03, l = r * (1.3 + .25 * sin(t * 1.3 + i * 2.4));
      line(X + cos(a) * r * 1.24, Y + sin(a) * r * 1.24, X + cos(a) * l * 1.18, Y + sin(a) * l * 1.18,
           rgb(S.col, .6));
    }
  }
}
static f32 bg[420 * 4];

// Fixed background stars, denser along a band.
static void initBg() {
  Rng r(7);
  for (int i = 0; i < 420; i++) {
    double z = r.r(-1, 1), t = r() * TAU, q = sqrt(1 - z * z);
    bool mw = r() < .45;
    bg[i * 4] = q * cos(t);
    bg[i * 4 + 1] = mw ? z * .16 : z;
    bg[i * 4 + 2] = q * sin(t);
    bg[i * 4 + 3] = r.r(.15, .9) * (mw ? .7 : 1);
  }
}

// Background stars. On a planet only those above the horizon are drawn.
static void drawStars(bool up) {
  const double* m = cam.m.m;
  for (int i = 0; i < 420 * 4; i += 4) {
    f32 x = bg[i], y = bg[i + 1], z = bg[i + 2];
    if (up && y < 0) continue;
    f32 Z = x * m[6] + y * m[7] + z * m[8];
    if (Z < .4f) continue;
    f32 X = CX + (x * m[0] + y * m[1] + z * m[2]) * F / Z, Y = CY - (x * m[3] + y * m[4] + z * m[5]) * F / Z;
    if (X > 0 && X < W && Y > 0 && Y < H)
      line(X, Y, X + .9f, Y, rgb(0xd8f0ff, bg[i + 3] * (up ? .6 : 1)), .5f);
  }
}
// --- Vector font. Strings are single-byte: Latin-1, plus extra letters in 0x80-0x9F (see lang.h)
static vec<f32> FONT[256];

// Decode the stroke font (4x6 grid) and compose accented capitals.
static void initFont() {
  static const struct {
    char c;
    const char* g;
  } G[] = {
#include "glyphs.inc"
  };
  for (auto& e : G) {
    auto& o = FONT[(uint8_t)e.c];
    const char* p = e.g;
    while (*p) {
      const char* q = p;
      while (*q && *q != ' ') q++;
      for (; p + 3 < q; p += 2)
        for (int k = 0; k < 4; k++) o.push_back(p[k] - '0');
      p = *q ? q + 1 : q;
    }
  }
  auto ac = [](const char* c, char b, std::initializer_list<double> a) {
    auto& o = FONT[(uint8_t)*c];
    o = FONT[(uint8_t)b];
    for (double d : a) o.push_back(d);
  };
  ac("\xC9", 'E', {2, -.8, 3, -2});
  ac("\xC8", 'E', {2, -.8, 1, -2});
  ac("\xCA", 'E', {1, -.9, 2, -2, 2, -2, 3, -.9});
  ac("\xCB", 'E', {1, -1.2, 1, -1.6, 3, -1.2, 3, -1.6});
  ac("\xC0", 'A', {2, -.8, 1, -2});
  ac("\xC2", 'A', {1, -.9, 2, -2, 2, -2, 3, -.9});
  ac("\xCE", 'I', {1, -.9, 2, -2, 2, -2, 3, -.9});
  ac("\xCF", 'I', {1, -1.2, 1, -1.6, 3, -1.2, 3, -1.6});
  ac("\xD4", 'O', {1, -.9, 2, -2, 2, -2, 3, -.9});
  ac("\xDB", 'U', {1, -.9, 2, -2, 2, -2, 3, -.9});
  ac("\xD9", 'U', {2, -.8, 1, -2});
  ac("\xC7", 'C', {2, 6, 1.6, 7.4});
}
// Width of a text in pixels at scale k.
static f32 tw(const str& s, f32 k = 1.7f) { return ((f32)s.size() * 5.6f - 1.6f) * k; }
static f32 text1(const str& s, f32 x, f32 y, u32 c, f32 k, f32 w) {
  for (char ch : s) {
    const auto& g = FONT[(uint8_t)ch];
    for (size_t q = 0; q < g.size(); q += 4)
      line(x + g[q] * k, y + g[q + 1] * k, x + g[q + 2] * k, y + g[q + 3] * k, c, w);
    x += 5.6f * k;
  }
  return x;
}
// Voxel style: bolder letters with a dark outline, readable over a bright sky.
static f32 text(const str& s, f32 x, f32 y, u32 c, f32 k = 1.7f, f32 w = .9f) {
  if (opt.vox) {
    u32 A = c >> 24;
    if (A >= 165) c |= 0xff000000u;
    text1(s, x + .6f, y + 1.1f, rgb(0x141b36, (c >> 24) / 255. * .95), k, w + 3.4f);
    w = mx(w, k * .72);
  }
  return text1(s, x, y, c, k, w);
}

// Right-aligned and centred text.
static void textR(const str& s, f32 x, f32 y, u32 c, f32 k = 1.7f, f32 w = .9f) {
  text(s, x - tw(s, k), y, c, k, w);
}
static void textC(const str& s, f32 x, f32 y, u32 c, f32 k = 1.7f, f32 w = .9f) {
  text(s, x - tw(s, k) / 2, y, c, k, w);
}

// Split a text into lines of at most n letters.
static vec<str> wrap(const str& s, size_t n) {
  vec<str> o;
  size_t a = 0;
  while (a <= s.size()) {
    size_t e = s.find('\n', a);
    if (e == str::npos) e = s.size();
    str l;
    size_t p = a;
    while (p <= e) {
      size_t q = s.find(' ', p);
      if (q == str::npos || q > e) q = e;
      str w = s.substr(p, q - p);
      if ((l + " " + w).size() > n) {
        o.push_back(l);
        l = w;
      } else l = l.size() ? l + " " + w : w;
      p = q + 1;
    }
    o.push_back(l);
    a = e + 1;
  }
  return o;
}

// --- GPU. Entry points come from SDL, so the binary never links against a vendor driver
#define GLF(X)                                                                                               \
  X(CreateProgram)                                                                                           \
  X(CreateShader)                                                                                            \
  X(ShaderSource) X(CompileShader) X(GetShaderiv) X(GetShaderInfoLog) X(AttachShader) X(BindAttribLocation)  \
      X(LinkProgram) X(GetProgramiv) X(GetUniformLocation) X(GenTextures) X(BindTexture) X(TexImage2D)       \
          X(TexParameteri) X(GenFramebuffers) X(BindFramebuffer) X(FramebufferTexture2D)                     \
              X(CheckFramebufferStatus) X(GenBuffers) X(BindBuffer) X(BufferData) X(BufferSubData)           \
                  X(EnableVertexAttribArray) X(DisableVertexAttribArray) X(VertexAttribPointer)              \
                      X(DrawElements) X(DrawArrays) X(Viewport) X(ClearColor) X(Clear) X(Enable) X(Disable)  \
                          X(BlendFunc) X(UseProgram) X(ActiveTexture) X(Uniform1i) X(Uniform1f) X(Uniform2f) \
                              X(GetString) X(ReadPixels) X(GetError) X(DeleteBuffers) X(GenRenderbuffers)    \
                                  X(BindRenderbuffer) X(RenderbufferStorage) X(FramebufferRenderbuffer)      \
                                      X(DepthFunc) X(FrontFace) X(UniformMatrix4fv) X(Uniform4f)
#define X(n) static decltype(&gl##n) q##n;
GLF(X)
#undef X

// Fetch every OpenGL function through SDL.
static bool loadGL() {
#define X(n)                                             \
  q##n = (decltype(q##n))SDL_GL_GetProcAddress("gl" #n); \
  if (!q##n) {                                           \
    fprintf(stderr, "missing function: gl" #n "\n");     \
    return false;                                        \
  }
  GLF(X)
#undef X
  return true;
}

// Shader program and its uniforms.
struct Prog {
  GLuint p;
  GLint t, b, d, crt, tm;
};

// Texture that can be drawn into.
struct Fbo {
  GLuint t, f;
  int w, h;
};
static Prog prog, pBlur, pOut;
static Fbo FB[4];
static GLuint vbo, ibo, qb;
static int scrW = 720, scrH = 480;
static bool glBad = false;

// Compile and link a shader program.
static Prog mkProg(const char* v, const char* f) {
  GLuint p = qCreateProgram();
  for (int i = 0; i < 2; i++) {
    GLuint o = qCreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
    const char* s = i ? f : v;
    qShaderSource(o, 1, &s, 0);
    qCompileShader(o);
    GLint ok = 0;
    qGetShaderiv(o, GL_COMPILE_STATUS, &ok);
    if (!ok) {
      char b[600] = "";
      qGetShaderInfoLog(o, 600, 0, b);
      fprintf(stderr, "shader: %s\n", b);
      glBad = true;
    }
    qAttachShader(p, o);
  }
  qBindAttribLocation(p, 0, "p");
  qBindAttribLocation(p, 1, "c");
  qLinkProgram(p);
  GLint ok = 0;
  qGetProgramiv(p, GL_LINK_STATUS, &ok);
  if (!ok) {
    fprintf(stderr, "cannot link shader\n");
    glBad = true;
  }
  return {p,
          qGetUniformLocation(p, "t"),
          qGetUniformLocation(p, "b"),
          qGetUniformLocation(p, "d"),
          qGetUniformLocation(p, "crt"),
          qGetUniformLocation(p, "tm")};
}

// Create a render target.
static Fbo mkFbo(int w, int h) {
  Fbo f{0, 0, w, h};
  qGenTextures(1, &f.t);
  qGenFramebuffers(1, &f.f);
  qBindTexture(GL_TEXTURE_2D, f.t);
  qTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
  qTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  qTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  qTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  qTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  qBindFramebuffer(GL_FRAMEBUFFER, f.f);
  qFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, f.t, 0);
  if (qCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
    fprintf(stderr, "framebuffer %dx%d refused\n", w, h);
    glBad = true;
  }
  return f;
}
#define HP \
  "#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n"

// Create shaders, buffers and render targets. Returns false if the driver refuses something.
static bool glInit() {
  prog = mkProg(
      "attribute vec3 p;attribute vec4 c;varying vec4 k;varying float s;void "
      "main(){k=c;s=p.z;gl_Position=vec4(p.x/360.-1.,1.-p.y/240.,0.,1.);}",
      "precision mediump float;varying vec4 k;varying float s;void main(){float "
      "a=k.a*min(1.,(1.-abs(s))*1.7);gl_FragColor=vec4(k.rgb*a,a);}");
  const char* V = "attribute vec2 p;varying vec2 v;void main(){v=p*.5+.5;gl_Position=vec4(p,0.,1.);}";
  pBlur = mkProg(V, HP
                 "varying vec2 v;uniform sampler2D t;uniform vec2 d;void main(){vec3 "
                 "c=texture2D(t,v).rgb*.26;c+=(texture2D(t,v+d*1.4).rgb+texture2D(t,v-d*1.4).rgb)*.23;c+=("
                 "texture2D(t,v+d*3.3).rgb+texture2D(t,v-d*3.3).rgb)*.14;gl_FragColor=vec4(c,1.);}");
  pOut =
      mkProg(V, HP
             "varying vec2 v;uniform sampler2D t;uniform sampler2D b;uniform float crt;uniform float "
             "tm;uniform vec2 d;void main(){vec2 q=v*2.-1.;q*=1.+crt*.022*dot(q.yx,q.yx);vec2 u=q*.5+.5;vec3 "
             "c=texture2D(t,u).rgb+texture2D(b,u).rgb*d.x;if(crt>.5){c*=.88+.12*sin(u.y*1508.);c*=1.-.144*"
             "dot(q,q);c+=vec3(.004,.012,.008)*(1.+sin(u.y*9.-tm*2.));vec2 "
             "e=step(vec2(0.),u)*step(u,vec2(1.));c*=e.x*e.y;}gl_FragColor=vec4(c,1.);}");
  qGenBuffers(1, &vbo);
  qGenBuffers(1, &ibo);
  qGenBuffers(1, &qb);
  static uint16_t ix[MQ * 6];
  for (int i = 0; i < MQ; i++) {
    int v = i * 4;
    uint16_t* o = ix + i * 6;
    o[0] = v;
    o[1] = v + 1;
    o[2] = v + 2;
    o[3] = v + 2;
    o[4] = v + 1;
    o[5] = v + 3;
  }
  qBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
  qBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof ix, ix, GL_STATIC_DRAW);
  static const f32 Q[] = {-1, -1, 1, -1, -1, 1, 1, 1};
  qBindBuffer(GL_ARRAY_BUFFER, qb);
  qBufferData(GL_ARRAY_BUFFER, sizeof Q, Q, GL_STATIC_DRAW);
  FB[0] = mkFbo(W, H);
  {
    GLuint rb;
    qGenRenderbuffers(1, &rb);
    qBindRenderbuffer(GL_RENDERBUFFER, rb);
    const char* ex = (const char*)qGetString(GL_EXTENSIONS);
    bool d24 = ex && strstr(ex, "GL_OES_depth24");
    qRenderbufferStorage(GL_RENDERBUFFER, d24 ? 0x81A6 : GL_DEPTH_COMPONENT16, W, H);
    qFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rb);
    if (qCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
      qRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, W, H);
      if (qCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) glBad = true;
    }
    voxInit();
  }
  FB[1] = mkFbo(180, 120);
  FB[2] = mkFbo(180, 120);
  FB[3] = mkFbo(360, 240);
  qDisable(GL_DEPTH_TEST);
  qDisable(GL_CULL_FACE);
  qDisable(GL_DITHER);
  return !glBad;
}

// One blur pass from s to d.
static void pass(const Fbo& s, const Fbo& d, f32 dx, f32 dy) {
  qBindFramebuffer(GL_FRAMEBUFFER, d.f);
  qViewport(0, 0, d.w, d.h);
  qClear(GL_COLOR_BUFFER_BIT);
  qActiveTexture(GL_TEXTURE0);
  qBindTexture(GL_TEXTURE_2D, s.t);
  qUniform2f(pBlur.d, dx, dy);
  qDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

// Send the frame to the screen: scene, glow, then the CRT pass, letterboxed to 3:2.
static void flush(double t) {
  peakQ = std::max(peakQ, nq);
  qBindFramebuffer(GL_FRAMEBUFFER, FB[0].f);
  qViewport(0, 0, W, H);
  qClearColor(0, 0, 0, 1);
  qClear(GL_COLOR_BUFFER_BIT);
  qEnable(GL_BLEND);
  qBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  qUseProgram(prog.p);
  qBindBuffer(GL_ARRAY_BUFFER, vbo);
  qBufferData(GL_ARRAY_BUFFER, nq * 4 * sizeof(Vtx), vb, GL_STREAM_DRAW);
  qEnableVertexAttribArray(0);
  qEnableVertexAttribArray(1);
  qVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 16, (void*)0);
  qVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, 16, (void*)12);
  qBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
  if (opt.vox) voxFlush();
  else if (nq) qDrawElements(GL_TRIANGLES, nq * 6, GL_UNSIGNED_SHORT, 0);
  qDisable(GL_BLEND);
  qDisableVertexAttribArray(1);
  qBindBuffer(GL_ARRAY_BUFFER, qb);
  qVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);
  bool glow = opt.glow && !opt.vox;
  if (glow) {
    qUseProgram(pBlur.p);
    qUniform1i(pBlur.t, 0);
    pass(FB[0], FB[3], 1 / 900.f, 1 / 600.f);
    pass(FB[3], FB[1], 1 / 180.f, 0);
    pass(FB[1], FB[2], 0, 1 / 120.f);
  }
  int vw = scrW, vh = scrW * 2 / 3;
  if (vh > scrH) {
    vh = scrH;
    vw = vh * 3 / 2;
  }
  qBindFramebuffer(GL_FRAMEBUFFER, 0);
  qViewport(0, 0, scrW, scrH);
  qClear(GL_COLOR_BUFFER_BIT);
  qViewport((scrW - vw) / 2, (scrH - vh) / 2, vw, vh);
  qUseProgram(pOut.p);
  qActiveTexture(GL_TEXTURE1);
  qBindTexture(GL_TEXTURE_2D, FB[2].t);
  qActiveTexture(GL_TEXTURE0);
  qBindTexture(GL_TEXTURE_2D, FB[0].t);
  qUniform1i(pOut.t, 0);
  qUniform1i(pOut.b, 1);
  qUniform1f(pOut.crt, opt.crt && !opt.vox);
  qUniform1f(pOut.tm, fmod(t, 62.8318));
  qUniform2f(pOut.d, glow ? 1.25f : 0, 0);
  qDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}
