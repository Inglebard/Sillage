// Sillage - vox.h
// Voxel style: the same game drawn with coloured cubes. Meshes live in GPU buffers and use a depth
// buffer; light and ambient occlusion are baked into the vertices; terrain comes in square chunks
// with three levels of detail.
#pragma once
#include "game.h"

// Mesh vertex: position and lit colour.
struct VV {
  f32 x, y, z;
  u32 c;
};
struct Mesh {
  GLuint b = 0;
  int n = 0;
};
typedef vec<VV> VBuf;
static bool vox() { return opt.vox; }
// Panel background colour of the current style.
static u32 bgc(double a = 1) { return rgb(vox() ? 0x1d2748 : 0x020604, a); }

// Release and upload GPU meshes. A mesh is limited to MQ quads by the shared 16-bit index buffer.
static void meshFree(Mesh& m) {
  if (m.b) qDeleteBuffers(1, &m.b);
  m = Mesh();
}
static void meshUp(Mesh& m, const VBuf& v) {
  meshFree(m);
  m.n = std::min<int>(v.size() / 4, MQ);
  if (!m.n) return;
  qGenBuffers(1, &m.b);
  qBindBuffer(GL_ARRAY_BUFFER, m.b);
  qBufferData(GL_ARRAY_BUFFER, m.n * 4 * sizeof(VV), v.data(), GL_STATIC_DRAW);
}

// Blend two colours.
static u32 mix_(u32 a, u32 b, double t) {
  int r = (a >> 16 & 255) * (1 - t) + (b >> 16 & 255) * t, g = (a >> 8 & 255) * (1 - t) + (b >> 8 & 255) * t,
      l = (a & 255) * (1 - t) + (b & 255) * t;
  return r << 16 | g << 8 | l;
}

// Multiply a colour by a light level.
static u32 lit(u32 c, double k) {
  int r = mn(255, (c >> 16 & 255) * k), g = mn(255, (c >> 8 & 255) * k), b = mn(255, (c & 255) * k);
  return rgb(r << 16 | g << 8 | b);
}
// Hash as a number in [0,1).
static double h01(int a, int b, int c) { return hash_(a, b, c) / 4294967296.0; }
// --- Draw queue: meshes and 2D batches are played back in call order
struct Cmd {
  int at;
  GLuint b;
  int n;
  f32 m[16];
  f32 fog[4], range[2], tint[4];
  bool clear, depth;
};
static vec<Cmd> cmds;
static f32 fogC[3] = {0, 0, 0}, fogA = 1e9f, fogB = 2e9f;
static f32 zn = .5f, zf = 900;

// Queue a mesh. clear resets the depth buffer first; flash blends towards fc; sy stretches it
// vertically.
static void drawMesh(const Mesh& M, double x, double y, double z, const Mat& m, double s, bool clear = false,
                     bool depth = true, double flash = 0, u32 fc = 0xffffff, double sy = 1) {
  if (!M.n) return;
  tc(x, y, z);
  const Mat& k = cam.m;
  f32 q[9];
  for (int a = 0; a < 3; a++)
    for (int b = 0; b < 3; b++)
      q[a * 3 + b] = (m[a * 3] * k[b * 3] + m[a * 3 + 1] * k[b * 3 + 1] + m[a * 3 + 2] * k[b * 3 + 2]) * s *
                     (a == 1 ? sy : 1);
  cmds.push_back({});
  Cmd& c = cmds.back();
  c.at = nq;
  c.b = M.b;
  c.n = M.n;
  c.clear = clear;
  c.depth = depth;
  f32 kx = CX / 360 - 1, ky = 1 - CY / 240, A = (zf + zn) / (zf - zn), B = -2 * zf * zn / (zf - zn);
  f32 col[4][3] = {{q[0], q[1], q[2]}, {q[3], q[4], q[5]}, {q[6], q[7], q[8]}, {tx, ty, tz}};
  for (int i = 0; i < 4; i++) {
    c.m[i * 4] = col[i][0] * F / 360 + kx * col[i][2];
    c.m[i * 4 + 1] = col[i][1] * F / 240 + ky * col[i][2];
    c.m[i * 4 + 2] = A * col[i][2] + (i == 3 ? B : 0);
    c.m[i * 4 + 3] = col[i][2];
  }
  for (int i = 0; i < 3; i++) c.fog[i] = fogC[i];
  c.fog[3] = 1;
  c.range[0] = fogA;
  c.range[1] = 1 / (fogB - fogA);
  c.tint[0] = (fc >> 16 & 255) / 255.f;
  c.tint[1] = (fc >> 8 & 255) / 255.f;
  c.tint[2] = (fc & 255) / 255.f;
  c.tint[3] = flash;
}
static struct {
  GLuint p;
  GLint m, fog, range, tint;
} pv;

// Compile the mesh shader.
static void voxInit() {
  Prog q = mkProg(
      "attribute vec3 p;attribute vec4 c;uniform mat4 m;uniform vec2 range;varying vec4 k;varying float "
      "f;void main(){k=c;gl_Position=m*vec4(p,1.);f=clamp((gl_Position.w-range.x)*range.y,0.,1.);}",
      "precision mediump float;varying vec4 k;varying float f;uniform vec4 fog;uniform vec4 tint;void "
      "main(){vec3 c=mix(k.rgb,tint.rgb,tint.a);c=mix(c,fog.rgb,f);gl_FragColor=vec4(c*k.a,k.a);}");
  pv = {q.p, qGetUniformLocation(q.p, "m"), qGetUniformLocation(q.p, "fog"),
        qGetUniformLocation(q.p, "range"), qGetUniformLocation(q.p, "tint")};
}
// Play the queue back, switching between 2D batches and meshes.
static void voxFlush() {  // called by flush() instead of the single neon batch
  qClear(GL_DEPTH_BUFFER_BIT);
  int at = 0;
  auto batch = [&](int to) {
    if (to <= at) return;
    qDisable(GL_DEPTH_TEST);
    qUseProgram(prog.p);
    qBindBuffer(GL_ARRAY_BUFFER, vbo);
    qVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 16, (void*)0);
    qVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, 16, (void*)12);
    qDrawElements(GL_TRIANGLES, (to - at) * 6, GL_UNSIGNED_SHORT, (void*)(intptr_t)(at * 12));
    at = to;
  };
  qDepthFunc(GL_LEQUAL);
  qFrontFace(GL_CW);
  bool on = false;
  for (auto& c : cmds) {
    if (c.at > at) {
      batch(c.at);
      on = false;
    }
    if (!on) {
      qUseProgram(pv.p);
      qEnable(GL_CULL_FACE);
      on = true;
    }
    if (c.clear) qClear(GL_DEPTH_BUFFER_BIT);
    if (c.depth) qEnable(GL_DEPTH_TEST);
    else qDisable(GL_DEPTH_TEST);
    qBindBuffer(GL_ARRAY_BUFFER, c.b);
    qVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 16, (void*)0);
    qVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, 16, (void*)12);
    qUniformMatrix4fv(pv.m, 1, GL_FALSE, c.m);
    qUniform4f(pv.fog, c.fog[0], c.fog[1], c.fog[2], 1);
    qUniform2f(pv.range, c.range[0], c.range[1]);
    qUniform4f(pv.tint, c.tint[0], c.tint[1], c.tint[2], c.tint[3]);
    qDrawElements(GL_TRIANGLES, c.n * 6, GL_UNSIGNED_SHORT, 0);
    if (c.at > at) on = false;
  }
  qDisable(GL_CULL_FACE);
  batch(nq);
  qDisable(GL_DEPTH_TEST);
  cmds.clear();
}
// --- Cube grid to mesh
struct Grid {
  int x, y, z;
  vec<u32> c;
  Grid(int a, int b, int d) : x(a), y(b), z(d), c(a * b * d, 0) {}
  u32 at(int i, int j, int k) const {
    return i < 0 || j < 0 || k < 0 || i >= x || j >= y || k >= z ? 0 : c[(k * y + j) * x + i];
  }
  void set(int i, int j, int k, u32 v) {
    if (i >= 0 && j >= 0 && k >= 0 && i < x && j < y && k < z) c[(k * y + j) * x + i] = v | 0x1000000;
  }
  void box(int a, int b, int d, int e, int f, int g, u32 v) {
    for (int k = d; k < g; k++)
      for (int j = b; j < f; j++)
        for (int i = a; i < e; i++) set(i, j, k, v);
  }
  void ball(double a, double b, double d, double rx, double ry, double rz, u32 v, double nz_ = 0) {
    for (int k = fl(d - rz); k <= d + rz; k++)
      for (int j = fl(b - ry); j <= b + ry; j++)
        for (int i = fl(a - rx); i <= a + rx; i++) {
          double X = (i + .5 - a) / rx, Y = (j + .5 - b) / ry, Z = (k + .5 - d) / rz;
          if (X * X + Y * Y + Z * Z < 1 - nz_ * h01(i, j, k)) set(i, j, k, v);
        }
  }
};
static const f32 LIGHT[6] = {.80f, .68f, 1.06f, .52f, .90f, .74f};  // +x -x +y -y +z -z

// Turn a grid into quads: only exposed faces, with baked light and ambient occlusion.
static void gridMesh(const Grid& g, VBuf& o, double vs, double ox, double oy, double oz, double var = .07,
                     u32 seed = 1) {
  for (int k = 0; k < g.z; k++)
    for (int j = 0; j < g.y; j++)
      for (int i = 0; i < g.x; i++) {
        u32 c = g.at(i, j, k);
        if (!c) continue;
        double v = 1 + (h01(i + j * 57, k, seed) - .5) * 2 * var;
        int p[3] = {i, j, k};
        for (int f = 0; f < 6; f++) {
          int a = f / 2, s = f & 1 ? -1 : 1, u = (a + 1) % 3, w = (a + 2) % 3;
          if (s < 0) std::swap(u, w);
          int q[3] = {i, j, k};
          q[a] += s;
          if (g.at(q[0], q[1], q[2])) continue;
          for (int e = 0; e < 4; e++) {
            int du = e & 1, dw = e >> 1;
            int r[3] = {p[0], p[1], p[2]};
            if (s > 0) r[a]++;
            r[u] += du;
            r[w] += dw;
            auto O = [&](int x, int y) {
              int t[3] = {q[0], q[1], q[2]};
              t[u] += x;
              t[w] += y;
              return g.at(t[0], t[1], t[2]) ? 1 : 0;
            };
            int U = du ? 1 : -1, V = dw ? 1 : -1, A = O(U, 0), B = O(0, V), ao = A && B ? 3 : A + B + O(U, V);
            o.push_back({(f32)(ox + r[0] * vs), (f32)(oy + r[1] * vs), (f32)(oz + r[2] * vs),
                         lit(c & 0xffffff, LIGHT[f] * v * (1 - ao * .13))});
          }
        }
      }
}

// Grid to GPU mesh.
static Mesh mkMesh(const Grid& g, double vs, double ox, double oy, double oz, double var = .07) {
  VBuf v;
  gridMesh(g, v, vs, ox, oy, oz, var);
  Mesh m;
  meshUp(m, v);
  return m;
}
// Fill convex solids with cubes, so a ship keeps the same silhouette in both styles.
static Mesh voxelize(const Model& M, double vs, std::function<u32(int, double, double, double)> col) {
  double lo[3] = {1e9, 1e9, 1e9}, hi[3] = {-1e9, -1e9, -1e9};
  for (auto& p : M.parts)
    for (size_t i = 0; i < p.v.size(); i++) {
      lo[i % 3] = mn(lo[i % 3], p.v[i]);
      hi[i % 3] = mx(hi[i % 3], p.v[i]);
    }
  int n[3];
  for (int a = 0; a < 3; a++) {
    double c = (lo[a] + hi[a]) / 2;
    n[a] = std::min(90, 2 * (int)ceil((hi[a] - lo[a]) / 2 / vs) + 2);
    lo[a] = c - n[a] * vs / 2;
  }
  Grid g(n[0], n[1], n[2]);
  for (size_t q = 0; q < M.parts.size(); q++) {
    auto& p = M.parts[q];
    struct Pl {
      double x, y, z, d;
    };
    vec<Pl> pls;
    double a[3] = {1e9, 1e9, 1e9}, b[3] = {-1e9, -1e9, -1e9};
    for (size_t i = 0; i < p.v.size(); i++) {
      a[i % 3] = mn(a[i % 3], p.v[i]);
      b[i % 3] = mx(b[i % 3], p.v[i]);
    }
    for (auto& f : p.f) {
      const f32 *A = &p.v[f.i[0] * 3], *B = &p.v[f.i[1] * 3], *D = &p.v[f.i[2] * 3];
      double ux = B[0] - A[0], uy = B[1] - A[1], uz = B[2] - A[2], wx = D[0] - A[0], wy = D[1] - A[1],
             wz = D[2] - A[2], X = uy * wz - uz * wy, Y = uz * wx - ux * wz, Z = ux * wy - uy * wx,
             l = hyp(X, Y, Z);
      if (l < 1e-9) continue;
      X /= l;
      Y /= l;
      Z /= l;
      pls.push_back({X, Y, Z, X * A[0] + Y * A[1] + Z * A[2] + vs * .42});
    }
    int s[3], e[3];
    for (int t = 0; t < 3; t++) {
      s[t] = std::max(0, fl((a[t] - lo[t]) / vs) - 1);
      e[t] = std::min(n[t], fl((b[t] - lo[t]) / vs) + 2);
    }
    for (int k = s[2]; k < e[2]; k++)
      for (int j = s[1]; j < e[1]; j++)
        for (int i = s[0]; i < e[0]; i++) {
          double x = lo[0] + (i + .5) * vs, y = lo[1] + (j + .5) * vs, z = lo[2] + (k + .5) * vs;
          bool in = true;
          for (auto& P_ : pls)
            if (P_.x * x + P_.y * y + P_.z * z > P_.d) {
              in = false;
              break;
            }
          if (in) g.set(i, j, k, col(q, x, y, z));
        }
  }
  return mkMesh(g, vs, lo[0], lo[1], lo[2]);
}

// Cube version of a ship with a hull and an accent colour.
static Mesh shipMesh(const Model& M, u32 hull, u32 acc) {
  return voxelize(M, .36, [=](int q, double x, double y, double z) -> u32 {
    if (q == 1 && y > .25 && z < M.r * .42 && fabs(x) < .8) return 0x5fe0ff;
    if (q == 1 && z > M.r * .62) return acc;
    if (q == 0) return fl((z + 40) / .72) % 5 == 0 ? mix_(hull, 0x303848, .35) : hull;
    if (q > 1 && fabs(x) > 1.9) return fabs(x) > 2.8 ? acc : hull;
    return z < -M.r * .6 ? 0xffb040 : 0x59627c;
  });
}
static std::map<u32, Mesh> shipCache;

// Cached mesh of a ship.
static const Mesh& meshOfShip(Ship& s) {
  u32 k = 0;
  for (auto& p : s.model.parts)
    for (f32 v : p.v) k = k * 31 + (u32)(int)(v * 997);
  k = k * 3 + s.role;
  auto it = shipCache.find(k);
  if (it == shipCache.end())
    it = shipCache
             .emplace(k, shipMesh(s.model,
                                  s.role == rPIRATE   ? 0x4a3440
                                  : s.role == rPOLICE ? 0xe8f0ff
                                                      : 0xf0e4c0,
                                  s.role == rPIRATE   ? 0xff4a3d
                                  : s.role == rPOLICE ? 0x3f7dff
                                                      : 0xff9a2e))
             .first;
  return it->second;
}
static Mesh mPLAYER, mSTATION, mROCK[4][3], mCAN, mMONO, mBEAC, mECHO, mWRECK, mSUN, mSHADOW, mCUBE, mBODY,
    mLEG, mARM, mCLOUD, mDOME, mTITLE_;
static vec<Mesh> mPL;
static const System* voxS = nullptr;
static Mat I3;

// Hollow cube planet of R cubes, with an optional cloud layer (col gets a vector longer than 1.5).
static void sphereMesh(Mesh& m, int R, std::function<u32(double, double, double)> col) {
  int n = 2 * R + 4;
  Grid g(n, n, n);
  double c = n / 2.;
  for (int k = 0; k < n; k++)
    for (int j = 0; j < n; j++)
      for (int i = 0; i < n; i++) {
        double x = i + .5 - c, y = j + .5 - c, z = k + .5 - c, d = hyp(x, y, z);
        if (d < R && d > R - 2.6) g.set(i, j, k, col(x / d, y / d, z / d));
        else if (d >= R && d < R + 1.2) {
          u32 q = col(x / d * 2, y / d * 2, z / d * 2);
          if (q) g.set(i, j, k, q);
        }
      }
  m = mkMesh(g, 1. / R, -c / R, -c / R, -c / R, .05);
}

// Voxel colours of a planet type: grass, dirt, rock, sand, water, sky, horizon.
struct Biome {
  u32 g, d, r, s, w, sky, hor;
};
static const Biome BI[8] = {{0x7fd06a, 0xc49a62, 0x98a2ad, 0xf4de9c, 0x3f9ff2, 0x3f9dff, 0xc4ebff},
                            {0x74cc48, 0x9a6b3f, 0x8f929c, 0xead68c, 0x36b8e6, 0x4eb0ff, 0xd8f3ff},
                            {0xf2c566, 0xd38c48, 0xb9683c, 0xf6d88e, 0x3fb0e0, 0xf08a48, 0xffe4b4},
                            {0xf2faff, 0xb6d6ee, 0x88abc9, 0xe2f1fb, 0x5aa8e0, 0x86bdf0, 0xeef8ff},
                            {0x625058, 0x40333b, 0x31282f, 0x75504a, 0xff7a1e, 0x4e1c30, 0xff945a},
                            {0xbba9dc, 0x8d7cb4, 0x6c5f92, 0xcabce6, 0x7a90ff, 0x2b2566, 0xa996e0},
                            {0xb9d63f, 0x7f8a30, 0x6d5b84, 0xdcd070, 0xc24fd4, 0x5fa45c, 0xeaf3a8},
                            {0xffb8d8, 0xe08ac0, 0xb070b0, 0xffd8c0, 0xff9ad0, 0x6a4080, 0xffc0e0}};

// Colour of a planet at a direction, or of its clouds.
static u32 planetCol(const Planet& p, double x, double y, double z) {
  double o = hyp(x, y, z);
  const Biome& b = BI[p.type];
  if (o > 1.5) {
    if (p.type == 7 || p.type == 5 || p.type == 4) return 0;
    x /= o;
    y /= o;
    z /= o;
    return nz(x * 3 + y * 2 + 30, z * 3 + 5, p.seed ^ 7) > .66 &&
                   nz(x * 7 + 9, z * 7 + y * 7 + 4, p.seed ^ 9) > .45
               ? 0xffffff
               : 0;
  }
  if (p.type == 7) {
    double v = nz(y * 7 + 3, nz(x * 2 + 9, z * 2 + 9, p.seed) * .8, p.seed);
    const u32 K[] = {0xffc9a0, 0xf09a90, 0xffe6c4, 0xd070a0, 0xf7b27a};
    return K[fl(v * 9.9) % 5];
  }
  double h = nz(x * 2.2 + y * 1.7 + 9, z * 2.2 - y * 1.3 + 9, p.seed) * .7 +
             nz(x * 5 + 20, z * 5 + y * 4 + 20, p.seed) * .3;
  if (fabs(y) > .88 && p.type != 4 && p.type != 2) return 0xf6fbff;
  double sea = PT[p.type].water > 0 ? .5 : .12;
  if (h < sea) return mix_(b.w, 0x10306a, clampd((sea - h) * 2, 0, .45));
  if (h < sea + .03) return b.s;
  if (h > .7) return b.r;
  return h > .6 ? mix_(b.g, b.d, .5) : b.g;
}

// Build the meshes of the current system once.
static void voxSystem() {
  if (voxS == SS.get()) return;
  voxS = SS.get();
  for (auto& m : mPL) meshFree(m);
  mPL.clear();
  for (auto& k : shipCache) meshFree(k.second);
  shipCache.clear();
  meshFree(mSTATION);
  meshFree(mSUN);
  for (auto& p : S.planets) {
    mPL.emplace_back();
    Planet* q = p.get();
    sphereMesh(mPL.back(), 17, [q](double x, double y, double z) { return planetCol(*q, x, y, z); });
  }
  u32 c = S.col;
  sphereMesh(mSUN, 13, [c](double x, double y, double z) -> u32 {
    double o = hyp(x, y, z);
    double v = nz(x * 4 + y * 3 + 20, z * 4 + y * 2 + 20, 5);
    if (o > 1.5) return v > .72 ? mix_(c, 0xffffff, .2) : 0;
    return mix_(c, 0xffffff, v > .6 ? .75 : v > .4 ? .45 : .2);
  });
  if (S.station)
    mSTATION = voxelize(S.station->model, 1.7, [](int q, double x, double y, double z) -> u32 {
      double r = hyp(x, y);
      if (r > 22 && fabs(z) < 1.2) return h01(fl(x), fl(y), 3) > .5 ? 0x7fe8ff : 0x35507a;
      if (r > 22) return 0xe9eef8;
      if (z < -28) return fl((z + 100) / 9) % 2 ? 0xff9a3c : 0x3f8fe0;
      if (r < 9) return fabs(z) < 3 ? 0xffd24a : 0xc4cde0;
      return 0x8b96b0;
    });
}
// --- Plants
struct Plant {
  VBuf v[3];
};
static vec<Plant> vfl;
static int vflOf = -1;

// Cube model of a plant species.
static Grid plantGrid(const Species& sp, u32 seed) {
  Rng r(hash_(seed, sp.n, 41));
  const u32 LEAF[] = {0x4fbf4a, 0x2f9e5a, 0xff8fc0, 0xffa63d, 0x8a6bff, 0x35c9b8, 0xf0564f, 0xc8e04a};
  u32 leaf = sp.kind == sMINERAL ? 0 : mix_(LEAF[r.i(8)], sp.col, .25), lf2 = mix_(leaf, 0xffffff, .22),
      wood = r() < .7 ? 0x8a5a36 : 0xd9cdb8;
  int k = sp.kind == sMINERAL ? 9 : sp.n == 0 ? r.i(3) : 3 + r.i(4);
  Grid g(17, 26, 17);
  double c = 8.5;
  if (k == 9) {
    const u32 K[] = {0x6fe8ff, 0xff7ae0, 0xffe25a, 0x9a7bff};
    u32 q = K[r.i(4)];
    for (int e = 0; e < 5; e++) {
      double a = e * 1.3 + r(), R = e ? 2.6 : 0, h = e ? r.r(4, 8) : r.r(9, 13), lx = cos(a) * .18 * (e > 0),
             lz = sin(a) * .18 * (e > 0);
      for (int y = 0; y < h; y++) {
        double w = y > h - 3 ? 1 : 1.7;
        g.ball(c + cos(a) * R + lx * y, y + .5, c + sin(a) * R + lz * y, w, 1, w,
               y % 3 == 0 ? mix_(q, 0xffffff, .5) : q);
      }
    }
    return g;
  }
  if (k == 0) {
    int h = 8 + r.i(5);
    g.box(7, 0, 7, 10, h, 10, wood);
    g.ball(c, h + 4, c, 6.8, 5.2, 6.8, leaf, .35);
    g.ball(c + 2, h + 7, c - 1, 4.4, 3.8, 4.4, lf2, .3);
  } else if (k == 1) {
    g.box(7, 0, 7, 10, 6, 10, wood);
    for (int t = 0; t < 4; t++)
      for (int y = 0; y < 5; y++) {
        double R = 7 - t * 1.5 - y * .95;
        if (R > .6)
          g.ball(c, 5 + t * 4.4 + y + .5, c, R, .95, R, y == 0 ? mix_(leaf, 0, .18) : t == 3 ? lf2 : leaf);
      }
  } else if (k == 2) {
    double x = c, z = c, a = r() * TAU;
    int h = 15 + r.i(4);
    for (int y = 0; y < h; y++) {
      x = c + cos(a) * y * y * .013;
      z = c + sin(a) * y * y * .013;
      g.ball(x, y + .5, z, 1.5, 1, 1.5, y % 3 ? wood : mix_(wood, 0, .25));
    }
    for (int e = 0; e < 7; e++) {
      double b = e / 7. * TAU;
      for (double t = 0; t < 8; t += .5)
        g.ball(x + cos(b) * t, h + 1.5 + t * .5 - t * t * .13, z + sin(b) * t, 1, .9, 1, e & 1 ? leaf : lf2);
    }
    g.ball(x, h, z, 1.8, 1.4, 1.8, 0xffb03a);
  } else if (k == 3) {
    g.box(7, 0, 7, 10, 7, 10, 0xf2ead8);
    g.ball(c, 7.5, c, 6.3, 4.4, 6.3, leaf);
    for (int j = 0; j < 8; j++)
      for (int i = 0; i < 17; i++)
        for (int q = 0; q < 17; q++)
          if (j < 7 && !(i > 6 && i < 10 && q > 6 && q < 10)) g.c[(q * g.y + j) * g.x + i] = 0;
    for (int e = 0; e < 9; e++) {
      double b = e * 2.4, t = 2 + e % 3 * 1.5;
      g.ball(c + cos(b) * t, 11.4 - t * .42, c + sin(b) * t, 1.1, 1, 1.1, 0xffffff);
    }
  } else if (k == 4) {
    g.ball(c, 3.4, c, 5.4, 3.9, 5.4, leaf, .35);
    for (int e = 0; e < 8; e++) {
      double b = e * 2.4;
      g.ball(c + cos(b) * 3.6, 5.6 + e % 2, c + sin(b) * 3.6, .95, .95, .95, e & 1 ? 0xffffff : 0xffe25a);
    }
  } else if (k == 5) {
    for (int e = 0; e < 3; e++) {
      double b = e * 2.1 + r(), h = 6 + r.i(6), x = c + cos(b) * 2.7 * (e > 0),
             z = c + sin(b) * 2.7 * (e > 0);
      for (int y = 0; y < h; y++) g.set(fl(x), y, fl(z), 0x4fae4c);
      for (int q = 0; q < 4; q++)
        g.ball(x + cos(q * PI / 2) * 1.4, h + .5, z + sin(q * PI / 2) * 1.4, 1.1, 1, 1.1, leaf);
      g.set(fl(x), h, fl(z), 0xffe25a);
    }
  } else {
    g.ball(c, 5.5, c, 2.3, 6, 2.3, leaf);
    g.box(3, 5, 7, 7, 7, 9, leaf);
    g.box(3, 5, 7, 5, 10, 9, lf2);
    g.box(10, 3, 7, 14, 5, 9, leaf);
    g.box(12, 3, 7, 14, 8, 9, lf2);
    g.ball(c, 12, c, 1.6, 1.3, 1.6, 0xff6aa0);
  }
  return g;
}

// Halve the resolution of a grid.
static Grid half(const Grid& g) {
  Grid o((g.x + 1) / 2, (g.y + 1) / 2, (g.z + 1) / 2);
  for (int k = 0; k < o.z; k++)
    for (int j = 0; j < o.y; j++)
      for (int i = 0; i < o.x; i++) {
        int n = 0;
        u32 c = 0;
        for (int e = 0; e < 8; e++) {
          u32 q = g.at(i * 2 + (e & 1), j * 2 + (e >> 1 & 1), k * 2 + (e >> 2));
          if (q) {
            n++;
            c = q;
          }
        }
        if (n >= 2) o.set(i, j, k, c & 0xffffff);
      }
  return o;
}
// --- Chunked terrain
const double CH = 64;

// Square piece of terrain at one level of detail.
struct Chunk {
  int lod = -1;
  Mesh m;
  f32 lo = 0, hi = 0;
};
static std::unordered_map<int64_t, Chunk> chunks;
static int voxR = 7;
static vec<std::pair<int, int>> spir;
static double rawG(double x, double z) { return groundRaw(x, z); }
static VBuf cb;
static struct {
  int i0, j0, n;
  f32 h[12 * 12];
} hg;

// Ground height from the small grid prepared by buildChunk().
static double gh(double x, double z) {
  x /= CS;
  z /= CS;
  int i = fl(x), j = fl(z);
  double u = x - i, v = z - j;
  int a = i - hg.i0, b = j - hg.j0;
  auto* h = hg.h;
  int n = hg.n;
  return lerp_(lerp_(h[b * n + a], h[b * n + a + 1], u), lerp_(h[(b + 1) * n + a], h[(b + 1) * n + a + 1], u),
               v);
}

// Build a terrain chunk with its plants. Borders hang lower to hide gaps between levels.
static void buildChunk(int cx, int cz, int lod, Chunk& c) {
  const Planet& p = *sf.p;
  const Biome& B = BI[p.type];
  double vs = 2 << lod;
  int N = CH / vs;
  double X = cx * CH, Z = cz * CH, w = PT[p.type].water, amp = PT[p.type].amp;
  cb.clear();
  hg.i0 = fl((X - vs * 1.5) / CS);
  hg.j0 = fl((Z - vs * 1.5) / CS);
  hg.n = fl((CH + vs * 3) / CS) + 3;
  for (int j = 0; j < hg.n; j++)
    for (int i = 0; i < hg.n; i++) hg.h[j * hg.n + i] = height((hg.i0 + i) * CS, (hg.j0 + j) * CS);
  static f32 q[34 * 34];
  int M = N + 2;
  f32 lo = 1e9, hi = -1e9;
  for (int j = 0; j < M; j++)
    for (int i = 0; i < M; i++) {
      f32 v = voxTop(gh(X + (i - .5) * vs, Z + (j - .5) * vs), w);
      q[j * M + i] = v;
      lo = std::min(lo, v);
      hi = std::max(hi, v);
    }
  c.lo = lo - 8;
  c.hi = hi + 34;
  auto put = [&](f32 x0, f32 y0, f32 z0, f32 ux, f32 uy, f32 uz, f32 vx, f32 vy, f32 vz, const u32* k) {
    cb.push_back({x0, y0, z0, k[0]});
    cb.push_back({x0 + ux, y0 + uy, z0 + uz, k[1]});
    cb.push_back({x0 + vx, y0 + vy, z0 + vz, k[2]});
    cb.push_back({x0 + ux + vx, y0 + uy + vy, z0 + uz + vz, k[3]});
  };
  for (int j = 0; j < N; j++)
    for (int i = 0; i < N; i++) {
      int o = (j + 1) * M + i + 1;
      f32 h = q[o];
      int gi = fl(X / vs) + i, gj = fl(Z / vs) + j;
      f32 x = i * vs, z = j * vs;
      double rnd_ = h01(gi, gj, p.seed) * .12 - .06;
      bool wet = w > 0 && h <= w + .1;
      f32 dx = q[o + 1] - q[o - 1], dz_ = q[o + M] - q[o - M];
      double sl = mx(fabs(dx), fabs(dz_)) / (2 * vs);
      u32 top = wet                                                               ? B.w
                : h < w + 4.1 && w > 0                                            ? B.s
                : sl > .95                                                        ? B.r
                : (p.type < 2 && h > amp * .78)                                   ? 0xf8fcff
                : nz(gi * vs * .012 + 50, gj * vs * .012 + 50, p.seed ^ 21) > .62 ? mix_(B.g, B.d, .3)
                                                                                  : B.g;
      {
        f32 y = wet ? h - .5f : h;
        u32 k[4];
        for (int e = 0; e < 4; e++) {
          int U = e & 1 ? 1 : -1, V = e & 2 ? M : -M;
          int A = q[o + U] > h + .1, D = q[o + V] > h + .1, Q = q[o + U + V] > h + .1,
              ao = A && D ? 3 : A + D + Q;
          double fo = wet && (q[o + U] > h + .1 || q[o + V] > h + .1 || q[o + U + V] > h + .1) && p.type != 4
                          ? 1.22
                          : 1;
          k[e] = lit(top, (LIGHT[2] + rnd_) * (wet ? fo : 1 - ao * .13));
        }  // u=z, v=x: swapped to keep faces pointing outwards
        u32 k2[4] = {k[0], k[2], k[1], k[3]};
        put(x, y, z, 0, 0, vs, vs, 0, 0, k2);
      }
      static const int DX[4] = {1, -1, 0, 0}, DZ[4] = {0, 0, 1, -1};
      static const int LF[4] = {0, 1, 4, 5};
      for (int f = 0; f < 4; f++) {
        f32 nh = q[o + DX[f] + DZ[f] * M];
        bool edge =
            (f == 0 && i == N - 1) || (f == 1 && i == 0) || (f == 2 && j == N - 1) || (f == 3 && j == 0);
        f32 bot = nh;
        if (edge && lod) bot -= 6;
        if (edge && !lod) bot -= 3;
        if (bot >= h - .05f) continue;
        f32 y1 = wet ? h - .5f : h, y0;
        int b = 0;
        while (y1 > bot + .05f && b < 4) {
          y0 = b == 3 ? bot : std::max(bot, (b == 0 ? h - (f32)mn(2, vs) : y1 - (f32)vs));
          u32 c0 = wet                         ? B.w
                   : b == 0                    ? mix_(top, B.d, .25)
                   : sl > .95 || h > amp * .78 ? B.r
                   : h - y0 > 7                ? B.r
                                               : B.d;
          double l = LIGHT[LF[f]] * (1 + (h01(gi + b * 7, gj + f, p.seed) - .5) * .14);
          u32 kt = lit(c0, l), kb = lit(c0, l * (y0 <= nh + .1 ? .76 : 1));
          f32 hh = y1 - y0;
          if (f == 0) {
            u32 k[4] = {kb, kt, kb, kt};
            put(x + vs, y0, z, 0, hh, 0, 0, 0, vs, k);
          } else if (f == 1) {
            u32 k[4] = {kb, kb, kt, kt};
            put(x, y0, z, 0, 0, vs, 0, hh, 0, k);
          } else if (f == 2) {
            u32 k[4] = {kb, kb, kt, kt};
            put(x, y0, z + vs, vs, 0, 0, 0, hh, 0, k);
          } else {
            u32 k[4] = {kb, kt, kb, kt};
            put(x, y0, z, 0, hh, 0, vs, 0, 0, k);
          }
          y1 = y0;
          b++;
        }
      }
      if (!lod && !wet && top == B.g && PT[p.type].flora > .06) {
        u32 r = hash_(gi, gj, p.seed ^ 77);
        if (r % 100 < 9) {
          f32 a = .35f + (r >> 8 & 3) * .3f, t = .5f + (r >> 10 & 3) * .22f, gx = x + a,
              gz = z + (r >> 12 & 3) * .3f + .3f, ww = .32f;
          u32 col = (r >> 14 & 15) == 0 ? ((r >> 18 & 1) ? 0xff7ab0 : 0xffe25a)
                                        : mix_(B.g, (r >> 18 & 1) ? 0xffffff : 0x205020, .22);
          u32 kt = lit(col, 1.08), kb = lit(col, .8);
          u32 a0[4] = {kb, kt, kb, kt}, a1[4] = {kb, kb, kt, kt}, tt_[4] = {kt, kt, kt, kt};
          put(gx + ww, h, gz, 0, t, 0, 0, 0, ww, a0);
          put(gx, h, gz, 0, 0, ww, 0, t, 0, a1);
          put(gx, h, gz + ww, ww, 0, 0, 0, t, 0, a1);
          put(gx, h, gz, 0, t, 0, ww, 0, 0, a0);
          put(gx, h + t, gz, 0, 0, ww, ww, 0, 0, tt_);
        }
      }
    }
  // plants of this chunk, turned by quarter turns
  int i0 = fl(X / CS) - 1, j0 = fl(Z / CS) - 1, n = fl(CH / CS) + 3;
  for (int j = 0; j < n; j++)
    for (int i = 0; i < n; i++)
      if (plantAt(i0 + i, j0 + j) && pk.x >= X && pk.x < X + CH && pk.z >= Z && pk.z < Z + CH) {
        auto& P_ = vfl[pk.sp].v[lod];
        if (lod == 2 && pk.sp) continue;
        if (cb.size() / 4 + P_.size() / 4 > MQ - 10) break;
        f32 s = pk.s * (pk.sp == 0 ? 1.35 : pk.sp == 3 ? .8 : .75), x = pk.x - X, z = pk.z - Z;
        int r = (hash_(pk.i, pk.j, 5) >> 4) & 3;
        static const int R[4][4] = {{1, 0, 0, 1}, {0, 1, -1, 0}, {-1, 0, 0, -1}, {0, -1, 1, 0}};
        auto& m = R[r];
        for (auto& v : P_)
          cb.push_back({x + s * (v.x * m[0] + v.z * m[1]), (f32)pk.y + s * v.y,
                        z + s * (v.x * m[2] + v.z * m[3]), v.c});
      }
  meshUp(c.m, cb);
  c.lod = lod;
}

// Drop all the terrain.
static void clearChunks() {
  for (auto& k : chunks) meshFree(k.second.m);
  chunks.clear();
}

// Rebuild the chunk at a position, after a harvest.
static void rebuildAt(double x, double z) {
  if (!vox()) return;
  auto it = chunks.find(pkey(fl(x / CH), fl(z / CH)));
  if (it != chunks.end()) it->second.lod = -1;
}

// Level of detail for a distance, with some slack to avoid flickering.
static int wantLod(double d, int cur) {
  double k = .62 + .38 * (voxR - 5) / 4., a = (cur == 0 ? 104 : 90) * k,
         b = (cur >= 0 && cur <= 1 ? 236 : 214) * k;
  return d < a ? 0 : d < b ? 1 : 2;
}
static int voxQ = 0;

// Draw the terrain and build missing chunks within a time budget in milliseconds.
static void drawChunks(double budgetMs) {
  if (spir.empty())
    for (int j = -12; j <= 12; j++)
      for (int i = -12; i <= 12; i++) spir.push_back({i, j});
  static bool sorted = false;
  if (!sorted) {
    sorted = true;
    std::sort(spir.begin(), spir.end(), [](auto& a, auto& b) {
      return a.first * a.first + a.second * a.second < b.first * b.first + b.second * b.second;
    });
  }
  int cx = fl(cam.x / CH), cz = fl(cam.z / CH);
  Uint64 t0 = SDL_GetPerformanceCounter(), fq = SDL_GetPerformanceFrequency();
  bool stop = false;
  voxQ = 0;
  for (auto& s : spir) {
    if (s.first * s.first + s.second * s.second > voxR * voxR) break;
    int i = cx + s.first, j = cz + s.second;
    double X = (i + .5) * CH, Z = (j + .5) * CH, d = mx(0, hyp(X - cam.x, Z - cam.z) - CH * .35);
    Chunk& c = chunks[pkey(i, j)];
    int L_ = wantLod(d, c.lod);
    if (c.lod != L_ && !stop) {
      buildChunk(i, j, L_, c);
      if ((SDL_GetPerformanceCounter() - t0) * 1000. / fq > budgetMs) stop = true;
    }
    if (!c.m.n) continue;
    double my = (c.lo + c.hi) / 2, R = hyp(CH * .71, (c.hi - c.lo) / 2);
    tc(X, my, Z);
    if (tz < -R || fabs(tx) > tz * .86 + R * 1.32 || fabs(ty) > tz * .7 + R * 1.25) continue;
    voxQ += c.m.n;
    drawMesh(c.m, i * CH, 0, j * CH, I3, 1);
  }
  for (auto it = chunks.begin(); it != chunks.end();) {
    int i = fl((double)it->first / 1048576 + .5), j = it->first - (int64_t)i * 1048576;
    int a = i - cx, b = j - cz;
    if (a * a + b * b > (voxR + 2) * (voxR + 2)) {
      meshFree(it->second.m);
      it = chunks.erase(it);
    } else ++it;
  }
}
// --- Creatures: body and head in one mesh, legs and wings animated apart
struct VAn {
  Mesh body, leg, wing;
};
static vec<VAn> van;

// Build the animals of the current planet.
static void buildAnimals() {
  for (auto& a : van) {
    meshFree(a.body);
    meshFree(a.leg);
    meshFree(a.wing);
  }
  van.clear();
  for (auto& t : sf.fauna) {
    VAn v;
    Rng r(hash_(sf.p->seed, t.n, 63));
    const u32 K[] = {0xffa84a, 0x6ec6ff, 0xff7f9e, 0x8ee05a, 0xb58cff, 0xfff0d0, 0x5fd8c0, 0xf26a5a};
    u32 a = K[r.i(8)], b = mix_(a, 0xffffff, .6), d = mix_(a, 0x201828, .45);
    const double q = .14;
    int L_ = 12 + t.nseg, w = 6 + (int)(t.fat * 9);
    w += w & 1;
    int hh = 5 + (int)(t.fat * 8), nk = (int)(t.neck * 6), hd = 7;
    Grid g(16, 30, L_ + 16);
    int cx = 8, z0 = 5;
    g.ball(cx, 2 + hh / 2., z0 + L_ / 2., w / 2., hh / 2. + .6, L_ / 2. + .6, a);
    for (int k = 0; k < g.z; k++)
      for (int i = 0; i < 16; i++)
        for (int j = 0; j < 2 + hh / 3; j++)
          if (g.at(i, j, k)) g.set(i, j, k, b);
    for (int k = z0 + 1; k < z0 + L_; k += 3)
      for (int i = cx - 2; i < cx + 2; i++)
        for (int j = 29; j > hh / 2; j--)
          if (g.at(i, j, k)) {
            g.set(i, j, k, d);
            if (t.crest) g.set(i, j + 1, k, d);
            break;
          }
    int hy = 2 + hh / 2 + nk, hz = z0 + L_ - 2;
    for (int e = 0; e <= nk; e++) g.box(cx - 2, hh / 2 + e, hz - 1, cx + 2, hh / 2 + e + 2, hz + 2, a);
    g.box(cx - hd / 2 - 1, hy, hz, cx + hd / 2 + 1, hy + hd - 1, hz + hd - 1, a);
    g.box(cx - 2, hy, hz + hd - 1, cx + 2, hy + 3, hz + hd + 1, b);
    g.set(cx - 1, hy + 2, hz + hd, d);
    g.set(cx, hy + 2, hz + hd, d);
    for (int s : {-1, 1}) {
      int X = s < 0 ? cx - hd / 2 - 1 : cx + hd / 2;
      g.box(s < 0 ? cx - 3 : cx + 2, hy + 3, hz + hd - 2, s < 0 ? cx - 2 : cx + 3, hy + 5, hz + hd - 1,
            0x181828);
      g.set(s < 0 ? cx - 3 : cx + 2, hy + 4, hz + hd - 2, 0xffffff);
      if (t.horn)
        for (int e = 0; e <= t.horn; e++) g.set(X, hy + hd - 1 + e, hz + 2 - e / 2, 0xfff4d8);
      else g.box(X, hy + hd - 2, hz + 1, X + 1, hy + hd + 1, hz + 3, d);
    }
    int tl = (int)(t.tail * 3) + 1;
    for (int e = 0; e < tl && z0 - 1 - e >= 0; e++)
      g.box(cx - 1, 1 + hh / 2 + e / 2, z0 - 1 - e, cx + 1, 3 + hh / 2 + e / 2, z0 - e, e == tl - 1 ? b : a);
    v.body = mkMesh(g, q, -8 * q, -(2 + hh / 2.) * q, -(z0 + L_ / 2.) * q);
    Grid l(3, 12, 4);
    l.box(0, 2, 0, 3, 12, 3, a);
    l.box(0, 0, 0, 3, 2, 4, d);
    v.leg = mkMesh(l, q, -1.5 * q, -12 * q, -1.5 * q);
    if (t.wing) {
      Grid W_(16, 2, 9);
      for (int i = 0; i < 16; i++) W_.box(i, 0, i / 3, i + 1, 1, 9 - i / 4, i > 12 ? d : i % 4 == 3 ? b : a);
      v.wing = mkMesh(W_, q, 0, 0, -4.5 * q);
    }
    van.push_back(v);
  }
}

// Round shadow on the ground.
static void voxShadow(double x, double z, double r) {
  double g = ground(x, z);
  drawMesh(mSHADOW, x, g + .06, z, I3, r);
}

// Draw an animal, legs and wings moving.
static void voxAnimal(const Animal& a, bool shadow = true) {
  const Species& t = *a.t;
  if (t.n >= (int)van.size()) return;
  auto& v = van[t.n];
  double ll = t.wing ? 0 : 1.7 * (t.leg * .45 + .35), s = t.s * .95;
  Mat m;
  yaw(m, a.a);
  double ph = a.ph * (a.sp * 1.1 + 1), bob = a.sp ? fabs(sin(ph * 3)) * .12 : sin(a.ph * 2) * .03,
         fl_ = sf.look.an == &a ? .3 : 0;
  double fatY = .55;
  double by = a.y + (ll + fatY + bob) * s;
  if (shadow) voxShadow(a.x, a.z, s * .95);
  drawMesh(v.body, a.x, by, a.z, m, s, false, true, fl_);
  for (int i = 0; i < t.legs; i++) {
    double z = t.legs == 1 ? 0 : ((double)i / (t.legs - 1) - .5) * 1.7;
    for (int q = -1; q < 2; q += 2) {
      double w = a.sp ? sin(ph * 3 + i * 2.1 + (q > 0 ? PI : 0)) * .6 : 0, X = q * (t.fat * .55 + .18) * 1.15;
      Mat n = m;
      pitch(n, w);
      drawMesh(v.leg, a.x + (X * cos(a.a) + z * sin(a.a)) * s, by - .25 * s,
               a.z + (z * cos(a.a) - X * sin(a.a)) * s, n, s, false, true, fl_, 0xffffff, ll / 1.68 + .18);
    }
  }
  if (t.wing)
    for (int q = -1; q < 2; q += 2) {
      Mat n = m;
      if (q < 0) yaw(n, PI);
      roll(n, sin(ph * 3) * .65);
      drawMesh(v.wing, a.x + q * .3 * cos(a.a) * s, by + .2 * s, a.z - q * .3 * sin(a.a) * s, n,
               s * t.wing * .62, false, true, fl_);
    }
}
// --- The pilot
static void voxPilot(double x, double y, double z, double a, double walk, bool air, bool beam) {
  Mat m;
  yaw(m, a);
  double w = sin(walk * PI) * .75, ca = cos(a), sa = sin(a), bob = air ? 0 : fabs(sin(walk * PI)) * .1;
  voxShadow(x, z, .85);
  drawMesh(mBODY, x, y + .72 + bob, z, m, 1);
  for (int q = -1; q < 2; q += 2) {
    Mat n = m;
    pitch(n, air ? -.5 * q : w * q);
    drawMesh(mLEG, x + q * .26 * ca, y + .78 + bob, z - q * .26 * sa, n, 1);
    n = m;
    pitch(n, beam && q > 0 ? 1.45 : air ? 2.2 : -w * q * .9);
    drawMesh(mARM, x + q * .6 * ca, y + 1.52 + bob, z - q * .6 * sa, n, 1);
  }
}

// Build the meshes that never change.
static void voxStatic() {
  static bool ok = false;
  if (ok) return;
  ok = true;
  mPLAYER = shipMesh(PLAYER, 0xf4f6ff, 0xff8a2e);
  for (int i = 0; i < 4; i++)
    for (int k = 0; k < 3; k++) {
      u32 c = k == 2 ? 0x62e0ff : k == 1 ? 0xffa95a : 0xe8eef8;
      mROCK[i][k] = voxelize(ROCK[i], .2, [=](int, double x, double y, double z) -> u32 {
        double v = nz(x * 3 + 20, z * 3 + y * 4 + 20, i + 7);
        return v > .64 ? c : mix_(0x8b8299, 0x5d566e, v);
      });
    }
  mCAN = voxelize(CAN, .45,
                  [](int, double, double, double z) -> u32 { return fabs(z) > 1 ? 0x59627c : 0xffc83a; });
  mMONO = voxelize(MONO, .8, [](int q, double x, double y, double z) -> u32 {
    return q ? 0x6b6488 : h01(fl(z * 1.25), fl(x * 1.25), 3) > .86 ? 0x7ffbe8 : 0x3c3654;
  });
  auto bc = [](u32 e) {
    return [e](int q, double x, double y, double z) -> u32 {
      return q == 0 ? 0x7a839c : q == 1 ? (fl(z) & 1 ? 0xf4f6ff : 0xff5a4a) : e;
    };
  };
  mBEAC = voxelize(BEAC, .45, bc(0xffd24a));
  mECHO = voxelize(BEAC, .45, bc(0x5ff0ff));
  mWRECK = voxelize(WRECK, .4, [](int q, double x, double y, double z) -> u32 {
    double v = nz(x * 1.4 + 9, z * 1.4 + 9, 4);
    return v > .6 ? 0xb4623a : v > .4 ? 0x8a8f9e : 0x5a5f70;
  });
  {
    VBuf v;
    for (int e = 0; e < 8; e++) {
      f32 a0 = e * (f32)TAU / 8, a1 = a0 + (f32)TAU / 8;
      u32 k = rgb(0x101020, .3);
      v.push_back({0, 0, 0, k});
      v.push_back({sinf(a0), 0, cosf(a0), k});
      v.push_back({sinf(a1), 0, cosf(a1), k});
      v.push_back({sinf(a1), 0, cosf(a1), k});
    }
    for (size_t i = 0; i < v.size(); i += 4) std::swap(v[i + 1], v[i + 1]);
    meshUp(mSHADOW, v);
  }
  const u32 WH = 0xf4f6ff, OR = 0xff8a2e, GR = 0x59627c, VI = 0x2c3f78;
  {
    Grid g(12, 17, 11);
    g.box(2, 0, 3, 10, 8, 8, WH);
    g.box(2, 3, 7, 10, 4, 8, OR);
    g.box(4, 4, 7, 8, 7, 8, 0x5fe0ff);
    g.box(3, 1, 0, 9, 8, 3, GR);
    g.box(3, 0, 1, 5, 1, 3, OR);
    g.box(7, 0, 1, 9, 1, 3, OR);
    g.box(1, 8, 1, 11, 16, 10, WH);
    g.box(2, 10, 9, 10, 15, 10, VI);
    g.box(3, 13, 9, 5, 14, 10, 0xffffff);
    g.box(1, 9, 1, 11, 10, 10, OR);
    g.set(9, 16, 4, GR);
    g.box(9, 16, 4, 10, 17, 5, 0xff5a4a);
    mBODY = mkMesh(g, .125, -6 * .125, 0, -5.5 * .125, .03);
  }
  {
    Grid g(3, 7, 5);
    g.box(0, 2, 1, 3, 7, 4, WH);
    g.box(0, 0, 1, 3, 2, 5, GR);
    mLEG = mkMesh(g, .125, -1.5 * .125, -7 * .125, -2.5 * .125, .03);
  }
  {
    Grid g(3, 7, 3);
    g.box(0, 2, 0, 3, 7, 3, WH);
    g.box(0, 0, 0, 3, 2, 3, OR);
    mARM = mkMesh(g, .125, -1.5 * .125, -6.4 * .125, -1.5 * .125, .03);
  }
  {
    Grid g(32, 3, 32);
    for (int k = 0; k < 32; k++)
      for (int i = 0; i < 32; i++) {
        auto n = [&](double s) {
          double a = i / 32. * TAU, b = k / 32. * TAU;
          return nz(cos(a) * s + 30, sin(a) * s + cos(b) * s * 1.3 + 30, 5) * .6 +
                 nz(sin(b) * s + 30, cos(a + b) * s + 30, 6) * .4;
        };
        double v = n(1.6);
        if (v > .6) g.set(i, 0, k, 0xffffff);
        if (v > .66) g.set(i, 1, k, 0xffffff);
        if (v > .74) g.set(i, 2, k, 0xffffff);
      }
    mCLOUD = mkMesh(g, 1, 0, 0, 0, .02);
  }
  sphereMesh(mTITLE_, 20, [](double x, double y, double z) {
    static Planet p;
    p.type = 1;
    p.seed = 51;
    return planetCol(p, x, y, z);
  });
}

// Sky gradient of a planet type.
static void skyDome(const Biome& b) {
  VBuf v;
  auto col = [&](double e) { return e < 0 ? rgb(b.hor) : rgb(mix_(b.hor, b.sky, mn(1, sqrt(e / 1.1)))); };
  const double E[] = {-1.57, -.02, .05, .14, .3, .6, 1.0, 1.57};
  for (int k = 0; k < 7; k++)
    for (int i = 0; i < 16; i++) {
      double a = i / 16. * TAU, c = (i + 1) / 16. * TAU;
      auto P_ = [&](double t, double e) {
        v.push_back({(f32)(cos(e) * sin(t)), (f32)sin(e), (f32)(cos(e) * cos(t)), col(e)});
      };
      P_(a, E[k]);
      P_(c, E[k]);
      P_(a, E[k + 1]);
      P_(c, E[k + 1]);
      size_t s = v.size() - 4;
      std::swap(v[s + 1], v[s + 2]);
    }
  meshUp(mDOME, v);
}
static const Planet* voxP = nullptr;
static u32 voxPs = 0;

// Build everything that belongs to the current planet once.
static void voxSurf() {
  if (voxP == sf.p && voxPs == sf.p->seed) return;
  voxP = sf.p;
  voxPs = sf.p->seed;
  clearChunks();
  vfl.clear();
  for (auto& s : sf.flora) {
    Plant p;
    Grid g = plantGrid(s, sf.p->seed);
    const double q = .42;
    gridMesh(g, p.v[0], q, -8.5 * q, 0, -8.5 * q, .08, s.n);
    Grid h = half(g);
    gridMesh(h, p.v[1], q * 2, -8.5 * q, 0, -8.5 * q, .05);
    h = half(h);
    gridMesh(h, p.v[2], q * 4, -8.5 * q, 0, -8.5 * q, .05);
    vfl.push_back(p);
  }
  buildAnimals();
  skyDome(BI[sf.p->type]);
}

// Square sprite facing the camera.
static void sq(double x, double y, double z, double r, u32 c) {
  tc(x, y, z);
  if (tz < NEAR) return;
  f32 X = CX + tx * F / tz, Y = CY - ty * F / tz, s = mx(1, r * F / tz);
  rect(X - s, Y - s, s * 2, s * 2, c);
}
static void voxParts() {
  for (auto& p : parts)
    if (p.l > 0) sq(p.x, p.y, p.z, .45 * mn(1, p.l * 2), rgb(p.c));
}

// Fog range and colour for the next meshes.
static void voxFog(double a, double b, u32 c) {
  fogA = a;
  fogB = b;
  for (int i = 0; i < 3; i++) fogC[i] = (c >> (16 - 8 * i) & 255) / 255.f;
}

// Space view, camera behind the ship.
static void voxScene() {
  voxStatic();
  voxSystem();
  voxFog(1e9, 2e9, 0);
  double bk = 23, up = 4.6;
  cam.x -= pl.m[6] * bk - pl.m[3] * up;
  cam.y -= pl.m[7] * bk - pl.m[4] * up;
  cam.z -= pl.m[8] * bk - pl.m[5] * up;
  for (int i = 0; i < 12; i++) rect(0, i * 40, W, 41, rgb(mix_(0x141338, 0x2c2560, fabs(i - 5) / 7.)));
  const double* m = cam.m.m;
  for (int i = 0; i < 420 * 4; i += 4) {
    f32 x = bg[i], y = bg[i + 1], z = bg[i + 2], Z = x * m[6] + y * m[7] + z * m[8];
    if (Z < .4f) continue;
    f32 X = CX + (x * m[0] + y * m[1] + z * m[2]) * F / Z, Y = CY - (x * m[3] + y * m[4] + z * m[5]) * F / Z,
        s = 1 + (i % 12 == 0) + (i % 52 == 0);
    const u32 K[] = {0xffffff, 0xffe9b0, 0xb8dcff, 0xffc4e0};
    rect(X, Y, s, s, rgb(K[i / 4 % 4], bg[i + 3]));
  }
  struct It {
    double d;
    int i;
  };
  vec<It> o;
  o.push_back({hyp(cam.x, cam.y, cam.z), -1});
  for (size_t i = 0; i < S.planets.size(); i++) {
    auto& p = *S.planets[i];
    o.push_back({hyp(p.x - cam.x, p.y - cam.y, p.z - cam.z), (int)i});
  }
  std::sort(o.begin(), o.end(), [](const It& a, const It& b) { return a.d > b.d; });
  for (auto& q : o) {
    double R = q.i < 0 ? S.R : S.planets[q.i]->R, x = 0, y = 0, z = 0;
    u32 c = S.col;
    if (q.i >= 0) {
      auto& p = *S.planets[q.i];
      x = p.x;
      y = p.y;
      z = p.z;
      c = BI[p.type].g;
    }
    double px = R * F / q.d;
    if (px < 3) {
      sq(x, y, z, mx(R, q.d * .0032), rgb(c));
      continue;
    }
    zn = mx(1, q.d - R * 1.3);
    zf = q.d + R * 1.3;
    Mat r;
    yaw(r, T * .012 + q.i);
    if (q.i < 0) {
      for (int k = 3; k; k--) {
        tc(0, 0, 0);
        if (tz > 0) {
          f32 X = CX + tx * F / tz, Y = CY - ty * F / tz, s = px * (1 + k * .16 + .02 * sin(T + k));
          rect(X - s, Y - s, s * 2, s * 2, rgb(S.col, .1));
        }
      }
      drawMesh(mSUN, 0, 0, 0, r, R, true);
    } else {
      auto& p = *S.planets[q.i];
      if (p.ring) ring(p, q.d, true);
      drawMesh(mPL[q.i], x, y, z, r, R, true);
      if (p.ring) ring(p, q.d, false);
    }
  }
  zn = 1;
  zf = 9000;
  bool cl = true;
  auto D = [&](const Mesh& M, double x, double y, double z, const Mat& m, double s, double r, u32 c,
               double fl_ = 0) {
    tc(x, y, z);
    if (tz < -r || fabs(tx) > tz + r * 1.6) return;
    double px = r * F / mx(tz, 1);
    if (px < 2) {
      if (tz > 1) sq(x, y, z, r * .8, rgb(c));
      return;
    }
    drawMesh(M, x, y, z, m, s, cl, true, fl_);
    cl = false;
  };
  if (S.belt && dist3(*S.belt) < 4000)
    for (auto& k : S.belt->rocks)
      if (k.s > 0)
        D(mROCK[k.mod][k.rich > .8    ? 2
                       : k.rich > .55 ? 1
                                      : 0],
          k.x, k.y, k.z, k.m, k.s, k.s, 0x8b8299, k.hitT > 0 ? .5 : 0);
  if (S.station && dist3(*S.station) < 20000)
    D(mSTATION, S.station->x, S.station->y, S.station->z, S.station->m, 1, 50, 0xe9eef8);
  for (auto& s : ships)
    if (dist3(*s) < 6000) D(meshOfShip(*s), s->x, s->y, s->z, s->m, 1.5, 9, s->col, s->hitT > 0 ? .6 : 0);
  for (auto& c : cans) D(mCAN, c.x, c.y, c.z, c.m, 1, 2, 0xffc83a);
  if (mode != mDEAD) {
    Mat s = pl.m;
    roll(s, pl.tx * .45);
    yaw(s, pl.tx * .16);
    pitch(s, pl.ty * .14);
    D(mPLAYER, pl.x, pl.y, pl.z, s, 1, 9, 0xffffff);
    double b = pl.cruise ? 3 : pl.boost ? 2 : .6 + pl.thr;
    for (int q = -1; q < 2; q += 2)
      for (int k = 0; k < 4; k++)
        sq(pl.x + s[0] * q * .95 - s[6] * (5 + k * b * .8), pl.y + s[1] * q * .95 - s[7] * (5 + k * b * .8),
           pl.z + s[2] * q * .95 - s[8] * (5 + k * b * .8), .42 - k * .09,
           rgb(k < 2       ? 0xfff0a0
               : pl.cruise ? 0x6fe8ff
                           : 0xff8a2e,
               .85 - k * .15));
  }
  zn = .5;
  zf = 900;
  for (auto& s : ships)
    if (s->beam > 0) line3(s->x, s->y, s->z, pl.x + s->off, pl.y + s->off, pl.z, rgb(0xff5a40), 5);
  if (pl.beam > 0) {
    const u32 K[] = {0xff8a4a, 0xffe04a, 0x5affc8, 0xff5ad8};
    for (int q = -1; q < 2; q += 2)
      line3(pl.x + pl.m[0] * q * 2.4, pl.y + pl.m[1] * q * 2.4, pl.z + pl.m[2] * q * 2.4,
            pl.x + pl.m[6] * 500, pl.y + pl.m[7] * 500, pl.z + pl.m[8] * 500, rgb(K[G.up[0]]), 5);
  }
  voxParts();
}

// Planet view, camera behind the ship or the pilot.
static void voxSurface() {
  voxStatic();
  voxSystem();
  voxSurf();
  Planet& p = *sf.p;
  const Biome& b = BI[p.type];
  bool foot = mode == mFOOT || (mode == mDEAD && sf.hasShip);
  double bk = foot ? 13 : 23, up = foot ? 2.1 : 4.6;
  {
    double k = 1;
    for (double t = 1; t <= bk; t += 1.5) {
      double x = pl.x - pl.m[6] * t, z = pl.z - pl.m[8] * t, y = pl.y - pl.m[7] * t + up;
      if (y < ground(x, z) + .9) {
        k = mx(.12, (t - 1.5) / bk);
        break;
      }
    }
    static double ks = 1;
    ks = k < ks ? k : lerp_(ks, k, .08);
    cam.x -= pl.m[6] * bk * ks;
    cam.y += up - pl.m[7] * bk * ks;
    cam.z -= pl.m[8] * bk * ks;
    double g = ground(cam.x, cam.z) + .8;
    if (cam.y < g) cam.y = g;
  }
  zn = .5;
  zf = voxR * CH + 80;
  voxFog(1e9, 2e9, 0);
  drawMesh(mDOME, cam.x, cam.y, cam.z, I3, 100, false, false);
  // square sun and clouds
  double sx = sin(.7), sz = cos(.7);
  u32 sc = mix_(S.col, 0xffffff, .45);
  for (int k = 2; k >= 0; k--)
    sq(cam.x + sx * 900, cam.y + 420, cam.z + sz * 900, 70 + k * 26, rgb(sc, k ? .16 : 1));
  voxFog((voxR * CH) * .5, voxR * CH - 20, b.hor);
  if (p.type != 5)
    for (int i = -1; i < 1; i++)
      for (int j = -1; j < 1; j++) {
        const double Q = 26, L_ = 32 * Q;
        double ox = floor((cam.x - T * 3) / L_ + .5), oz = floor(cam.z / L_ + .5);
        drawMesh(mCLOUD, (ox + i) * L_ + T * 3, cam.y > 300 ? 235 : mx(235, cam.y + 120), (oz + j) * L_, I3,
                 Q, false, true,
                 p.type == 4   ? .7
                 : p.type == 2 ? .25
                               : 0,
                 p.type == 4 ? 0x402028 : 0xffd8a0, .45);
      }
  drawChunks(tr ? 14 : 3);
  for (auto& a : sf.an) voxAnimal(*a);
  for (auto& o : sf.pois) {
    double d = hyp(o.x - cam.x, o.z - cam.z);
    if (d > voxR * CH) continue;
    double y = ground(o.x, o.z);
    if (o.k == pWRECK) {
      Mat m;
      yaw(m, o.x);
      pitch(m, -.3);
      roll(m, .5);
      drawMesh(mWRECK, o.x, y + 1.5, o.z, m, 2.2, false, true, o.done ? .35 : 0, 0x808080);
    } else
      drawMesh(o.k == pMONO   ? mMONO
               : o.k == pECHO ? mECHO
                              : mBEAC,
               o.x, y, o.z, UPM, o.k == pECHO ? 1.5 : 1, false, true, o.done ? .4 : 0, 0x808080);
  }
  if (sf.hasShip) {
    voxShadow(sf.ship.x, sf.ship.z, 6);
    drawMesh(mPLAYER, sf.ship.x, ground(sf.ship.x, sf.ship.z) + 3, sf.ship.z, sf.ship.m, 1.35);
  }
  if (mode == mFOOT)
    voxPilot(pl.x, pl.y - 2.3, pl.z, sf.a, sf.walk, pl.y > ground(pl.x, pl.z) + 2.5, sf.beam);
  else if (!foot && mode != mDEAD) {
    Mat s = pl.m;
    roll(s, pl.tx * .45);
    pitch(s, pl.ty * .12);
    if (sf.alt < 120) voxShadow(pl.x, pl.z, 4.5);
    drawMesh(mPLAYER, pl.x, pl.y, pl.z, s, 1);
    double e = pl.boost ? 2 : .6 + pl.thr;
    for (int q = -1; q < 2; q += 2)
      for (int k = 0; k < 4; k++)
        sq(pl.x + s[0] * q * .95 - s[6] * (5 + k * e * .8), pl.y + s[1] * q * .95 - s[7] * (5 + k * e * .8),
           pl.z + s[2] * q * .95 - s[8] * (5 + k * e * .8), .42 - k * .09,
           rgb(k < 2 ? 0xfff0a0 : 0xff8a2e, .85 - k * .15));
  }
  for (auto& o : sf.pois)
    if (o.k == pECHO && !o.done)
      for (int k = 0; k < 5; k++) {
        double r = fmod(T * .4 + k / 5., 1);
        sq(o.x + sin(T * 2 + k * 1.3) * 3 * r, ground(o.x, o.z) + 20 + r * 16,
           o.z + cos(T * 2 + k * 1.3) * 3 * r, .8 * (1 - r) + .15, rgb(0x5ff0ff, 1 - r));
      }
  if (sf.beam && mode == mFOOT) {
    double hx = pl.x + cos(sf.a) * .6 + sin(sf.a) * .9, hz = pl.z - sin(sf.a) * .6 + cos(sf.a) * .9,
           hy = pl.y - .75, X = pl.x + pl.m[6] * 30, Y = pl.y + pl.m[7] * 30, Z = pl.z + pl.m[8] * 30;
    if (sf.look.t) {
      X = sf.look.an ? sf.look.an->x : sf.look.x;
      Z = sf.look.an ? sf.look.an->z : sf.look.z;
      Y = (sf.look.an ? sf.look.an->y : sf.look.y) + 1.5;
    }
    line3(hx, hy, hz, X, Y, Z, rgb(0x5ff0ff, .6), 7);
    line3(hx, hy, hz, X, Y, Z, rgb(0xffffff), 2.5);
    for (int k = 0; k < 4; k++)
      sq(X + rnd() * 2 - 1, Y + rnd() * 2 - 1, Z + rnd() * 2 - 1, .2, rgb(0xffffff));
  }
  voxParts();
}
