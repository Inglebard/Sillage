// Sillage - core.h
// Maths, seeded random numbers and all procedural generation: names, ships, stations, stars,
// planets, terrain, flora, fauna and the economy.
//
// Nothing in this file draws, plays a sound or reads input. Every world is a pure function of
// integer seeds, so the galaxy is never stored: the same coordinates always give the same system.
// Changing the ORDER of the random calls changes every world, so treat it as a file format.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <functional>
#include <algorithm>
typedef std::string str;
typedef uint32_t u32;
typedef float f32;
template <class T>
using vec = std::vector<T>;
const double PI = 3.14159265358979323846, TAU = PI * 2;
// Shorter min/max on doubles: std::min refuses mixed types.
static inline double mn(double a, double b) { return a < b ? a : b; }
static inline double mx(double a, double b) { return a > b ? a : b; }

// Clamp v between a and b.
static inline double clampd(double v, double a, double b) { return v < a ? a : v > b ? b : v; }
// Linear interpolation.
static inline double lerp_(double a, double b, double t) { return a + (b - a) * t; }
// Floor to int.
static inline int fl(double v) { return (int)floor(v); }
// Vector length in 2D and 3D.
static inline double hyp(double a, double b) { return sqrt(a * a + b * b); }
static inline double hyp(double a, double b, double c) { return sqrt(a * a + b * b + c * c); }

// Mix three integers into 32 random-looking bits. Everything procedural starts here.
static inline u32 hash_(u32 a, u32 b, u32 c) {
  u32 h = a * 374761393u ^ b * 668265263u ^ c * 1274126177u;
  h = (h ^ h >> 13) * 1103515245u;
  h = (h ^ h >> 16) * 2246822519u;
  return h ^ h >> 14;
}

// Small seeded generator (mulberry32). r() is in [0,1), r.i(n) in [0,n), r.r(a,b) in [a,b),
// r.p(array) picks one.
struct Rng {
  u32 s;
  explicit Rng(u32 q) : s(q) {}
  double operator()() {
    s += 0x6D2B79F5u;
    u32 t = (s ^ s >> 15) * (1 | s);
    t = (t + (t ^ t >> 7) * (61 | t)) ^ t;
    return (t ^ t >> 14) / 4294967296.0;
  }
  int i(int n) { return fl((*this)() * n); }
  double r(double a, double b) { return a + (*this)() * (b - a); }
  template <class T, size_t N>
  T p(const T (&a)[N]) {
    return a[i(N)];
  }
};

// Smooth 2D value noise in [0,1).
static double nz(double x, double z, u32 s) {
  int i = fl(x), j = fl(z);
  double u = x - i, v = z - j;
  u = u * u * (3 - 2 * u);
  v = v * v * (3 - 2 * v);
  double a = hash_(i, j, s), b = hash_(i + 1, j, s), c = hash_(i, j + 1, s), d = hash_(i + 1, j + 1, s);
  return ((a + (b - a) * u) * (1 - v) + (c + (d - c) * u) * v) / 4294967296.0;
}

// 3x3 basis: right (0-2), up (3-5), forward (6-8).
struct Mat {
  double m[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
  double& operator[](int i) { return m[i]; }
  double operator[](int i) const { return m[i]; }
};

// Rotate two axes of a basis (given by their offsets) towards each other.
static void rotAx(Mat& m, int a, int b, double t) {
  double c = cos(t), s = sin(t);
  for (int k = 0; k < 3; k++) {
    double p = m[a + k], q = m[b + k];
    m[a + k] = p * c + q * s;
    m[b + k] = q * c - p * s;
  }
}
// Local rotations, in radians.
static void yaw(Mat& m, double t) { rotAx(m, 6, 0, t); }
static void pitch(Mat& m, double t) { rotAx(m, 6, 3, t); }
static void roll(Mat& m, double t) { rotAx(m, 0, 3, t); }

// Remove the drift that builds up after many small rotations.
static void ortho(Mat& m) {
  double l = hyp(m[6], m[7], m[8]);
  m[6] /= l;
  m[7] /= l;
  m[8] /= l;
  double d = m[3] * m[6] + m[4] * m[7] + m[5] * m[8];
  m[3] -= d * m[6];
  m[4] -= d * m[7];
  m[5] -= d * m[8];
  l = hyp(m[3], m[4], m[5]);
  m[3] /= l;
  m[4] /= l;
  m[5] /= l;
  m[0] = m[4] * m[8] - m[5] * m[7];
  m[1] = m[5] * m[6] - m[3] * m[8];
  m[2] = m[3] * m[7] - m[4] * m[6];
}

// Build a basis looking along a direction.
static void lookM(Mat& m, double x, double y, double z) {
  double l = hyp(x, y, z);
  if (l == 0) l = 1;
  m[6] = x / l;
  m[7] = y / l;
  m[8] = z / l;
  m[3] = 0;
  m[4] = 1;
  m[5] = 0;
  if (fabs(m[7]) > .98) {
    m[4] = 0;
    m[5] = 1;
  }
  ortho(m);
}

// Build a level basis from a heading and a pitch.
static void yawM(Mat& m, double a, double p = 0) {
  m = Mat();
  yaw(m, a);
  if (p) pitch(m, p);
}
struct V3 {
  double x = 0, y = 0, z = 0;
};
static V3 L;

// Express a world direction in a local basis. The result is left in the global L.
static void toLocal(const Mat& m, double x, double y, double z) {
  L.x = x * m[0] + y * m[1] + z * m[2];
  L.y = x * m[3] + y * m[4] + z * m[5];
  L.z = x * m[6] + y * m[7] + z * m[8];
}

// --- Names
static const char* SY[] = {"VA",  "KE",  "LO",  "RI",  "SU",  "MO",  "TA",  "NE",  "XI",
                           "OR",  "AL",  "DU",  "HE",  "ZA",  "IS",  "EN",  "BRA", "THO",
                           "QUI", "SER", "PHA", "LYR", "ONN", "ESK", "UMB", "CAL"};

// Pronounceable name of n or n+1 syllables.
static str mkName(Rng& r, int n = 2) {
  str s;
  for (int i = 0; i < n + r.i(2); i++) s += r.p(SY);
  return s;
}
static const char* RO[] = {"I", "II", "III", "IV", "V", "VI", "VII", "VIII"};

// --- Convex solids: every ship, station and rock is a list of these parts
struct Face {
  int n;
  uint8_t i[8];
};

// Edge between vertices a and b, shared by faces f and g. It is hidden when both face away.
struct Edge {
  uint8_t a, b, f, g;
};

// One convex solid: vertices, faces, edges and centre.
struct Part {
  vec<f32> v;
  vec<Face> f;
  vec<Edge> e;
  f32 c[3];
};

// A list of convex parts and a bounding radius.
struct Model {
  vec<Part> parts;
  double r = 1;
};

// Build a solid: make every face point outwards and find the two faces of each edge.
static Part part(vec<double> v, vec<Face> F) {
  Part P;
  int n = v.size() / 3;
  double cx = 0, cy = 0, cz = 0;
  for (int i = 0; i < n; i++) {
    cx += v[i * 3];
    cy += v[i * 3 + 1];
    cz += v[i * 3 + 2];
  }
  cx /= n;
  cy /= n;
  cz /= n;
  std::map<int, int> E;
  for (size_t q = 0; q < F.size(); q++) {
    Face& f = F[q];
    int a = f.i[0] * 3, b = f.i[1] * 3, c = f.i[2] * 3;
    double ux = v[b] - v[a], uy = v[b + 1] - v[a + 1], uz = v[b + 2] - v[a + 2], wx = v[c] - v[a],
           wy = v[c + 1] - v[a + 1], wz = v[c + 2] - v[a + 2];
    if ((uy * wz - uz * wy) * (v[a] - cx) + (uz * wx - ux * wz) * (v[a + 1] - cy) +
            (ux * wy - uy * wx) * (v[a + 2] - cz) <
        0)
      std::reverse(f.i, f.i + f.n);
    for (int i = 0; i < f.n; i++) {
      int s = f.i[i], t = f.i[(i + 1) % f.n], k = std::min(s, t) * 256 + std::max(s, t);
      auto it = E.find(k);
      if (it != E.end()) P.e[it->second].g = q;
      else {
        E[k] = P.e.size();
        P.e.push_back({(uint8_t)s, (uint8_t)t, (uint8_t)q, (uint8_t)q});
      }
    }
  }
  for (double d : v) P.v.push_back(d);
  P.f = F;
  P.c[0] = cx;
  P.c[1] = cy;
  P.c[2] = cz;
  return P;
}

// Solid with 8 corners: back face first, then front face.
static Part hexa(const vec<double>& v) {
  return part(v, {{4, {0, 1, 2, 3}},
                  {4, {4, 5, 6, 7}},
                  {4, {0, 1, 5, 4}},
                  {4, {1, 2, 6, 5}},
                  {4, {2, 3, 7, 6}},
                  {4, {3, 0, 4, 7}}});
}

// Box centred on x,y,z whose front face can be tapered by tw and th.
static Part box(double x, double y, double z, double w, double h, double d, double tw = 1, double th = 1) {
  double a = w / 2, b = h / 2, c = d / 2, A = a * tw, B = b * th;
  return hexa({x - a, y - b, z - c, x + a, y - b, z - c, x + a, y + b, z - c, x - a, y + b, z - c,
               x - A, y - B, z + c, x + A, y - B, z + c, x + A, y + B, z + c, x - A, y + B, z + c});
}

// Prism or truncated cone with n sides, from z0 to z1.
static Part prism(int n, double r1, double r2, double z0, double z1, double ox = 0, double oy = 0,
                  double sy = 1) {
  vec<double> v;
  vec<Face> f(2);
  f[0].n = f[1].n = n;
  for (int q = 0; q < 2; q++)
    for (int i = 0; i < n; i++) {
      double a = (i + .5) / n * TAU, r = q ? r2 : r1;
      v.push_back(ox + cos(a) * r);
      v.push_back(oy + sin(a) * r * sy);
      v.push_back(q ? z1 : z0);
    }
  for (int i = 0; i < n; i++) {
    f[0].i[i] = i;
    f[1].i[i] = n + i;
    f.push_back({4, {(uint8_t)i, (uint8_t)((i + 1) % n), (uint8_t)(n + (i + 1) % n), (uint8_t)(n + i)}});
  }
  return part(v, f);
}

// Tapered wing. s is -1 (left) or +1 (right).
static Part wing(double s, double x0, double x1, double z0, double l0, double z1, double l1, double y0,
                 double y1, double t) {
  return hexa({s * x0,     y0 - t,  z0 - l0, s * x1,     y1 - t / 3, z1 - l1, s * x1,  y1 - t / 3,
               z1 + l1,    s * x0,  y0 - t,  z0 + l0,    s * x0,     y0 + t,  z0 - l0, s * x1,
               y1 + t / 3, z1 - l1, s * x1,  y1 + t / 3, z1 + l1,    s * x0,  y0 + t,  z0 + l0});
}

// Random ship: nose along +z.
static Model genShip(u32 seed) {
  Rng r(seed);
  Model M;
  auto& P = M.parts;
  int n = 3 + r.i(4);
  double w = r.r(1, 2), sy = r.r(.4, .8), l = r.r(3, 5.5);
  {
    double q = w * r.r(.8, 1.2);
    P.push_back(prism(n, w, q, -l * .6, l * .2, 0, 0, sy));
    q = w * r.r(.1, .35);
    P.push_back(prism(n, w, q, l * .2, l, 0, 0, sy));
  }
  for (int k = 0; k < 1 + r.i(2); k++) {
    double x = w * r.r(2, 4), z = r.r(-l * .5, l * .1), y = r.r(-1, 1.4);
    for (int s = -1; s < 2; s += 2) {
      double q = r.r(1.2, 1.8);
      P.push_back(wing(s, w * .7, x, -l * .1 - k, q, z, .35, 0, y, .16));
    }
  }
  for (int s = -1; s < 2; s += 2) P.push_back(prism(4, .5, .34, -l * .85, -l * .3, s * w * .75, 0));
  if (r() < .5) P.push_back(box(0, w * sy, -l * .2, w * .6, w * .6, l * .5, .5, .4));
  M.r = l * 1.2;
  return M;
}

// Random ring station turning around its z axis.
static Model genStation(Rng& r) {
  Model M;
  auto& P = M.parts;
  int n = 9 + r.i(4);
  double R = r.r(26, 34), h = r.r(3, 6);
  bool gap = r() < .4;
  for (int i = 0; i < n; i++) {
    if (gap && i % 3 == 2) continue;
    double a = (double)i / n * TAU, b = (i + 1.) / n * TAU, q = R - r.r(4, 8);
    vec<double> v;
    for (int z = -1; z < 2; z += 2) {
      double t[4] = {a, b, b, a}, k[4] = {q, q, R, R};
      for (int e = 0; e < 4; e++) {
        v.push_back(cos(t[e]) * k[e]);
        v.push_back(sin(t[e]) * k[e]);
        v.push_back(z * h);
      }
    }
    P.push_back(hexa(v));
  }
  P.push_back(prism(6, 8, 8, -14, 12));
  P.push_back(prism(6, 8, 4, 12, 24));
  P.push_back(prism(6, 3, 7, -26, -14));
  for (int i = 0; i < 3; i++) {
    double a = i / 3. * TAU + .2, c = cos(a), s = sin(a), q = 1.3;
    vec<double> v;
    for (double k : {6., R - 5}) {
      double U[4] = {-q, q, q, -q}, Z[4] = {-q, -q, q, q};
      for (int e = 0; e < 4; e++) {
        v.push_back(c * k - s * U[e]);
        v.push_back(s * k + c * U[e]);
        v.push_back(Z[e]);
      }
    }
    P.push_back(hexa(v));
  }
  for (int i = 0; i < 2 + r.i(3); i++) {
    double x = r.r(-3, 3), y = r.r(-3, 3), w = r.r(6, 14), e = r.r(6, 14);
    P.push_back(box(x, y, -34 - i * 9, w, e, 7));
  }
  P.push_back(box(0, 0, 34, .6, .6, 22));
  M.r = 50;
  return M;
}

// Irregular asteroid of radius 1.
static Model genRock(u32 seed) {
  Rng r(seed);
  vec<double> v;
  vec<Face> f;
  for (int j = 0; j < 3; j++)
    for (int i = 0; i < 6; i++) {
      double a = (i + j * .5) / 6 * TAU, p = (j + 1) / 4. * PI, q = r.r(.75, 1.1);
      v.push_back(cos(a) * sin(p) * q);
      v.push_back(cos(p) * q);
      v.push_back(sin(a) * sin(p) * q);
    }
  for (double d : {0., 1., 0., 0., -1., 0.}) v.push_back(d);
  auto T = [&](int a, int b, int c) { f.push_back({3, {(uint8_t)a, (uint8_t)b, (uint8_t)c}}); };
  for (int i = 0; i < 6; i++) {
    int k = (i + 1) % 6;
    T(18, i, k);
    T(19, 12 + i, 12 + k);
    for (int j = 0; j < 2; j++) {
      int a = j * 6 + i, b = j * 6 + k;
      T(a, b, a + 6);
      T(b, b + 6, a + 6);
    }
  }
  Model M;
  M.parts.push_back(part(v, f));
  return M;
}
static Model ROCK[4], MONO, WRECK, PLAYER, CAN, BEAC;
static Mat UPM;

// Build the models that never change.
static void initModels() {
  for (int i = 0; i < 4; i++) ROCK[i] = genRock(i + 1);
  MONO.parts = {prism(3, 2.6, 1.1, 0, 17), prism(3, 4, 4, -2, 1)};
  MONO.r = 20;
  WRECK = genShip(4242);
  if (WRECK.parts.size() > 4) WRECK.parts.resize(4);
  PLAYER = genShip(907);
  CAN.parts = {prism(6, 1.2, 1.2, -1.6, 1.6)};
  CAN.r = 2;
  BEAC.parts = {prism(4, 2.2, 1.4, 0, 2), box(0, 0, 7, .4, .4, 10), prism(8, .3, 2.4, 11, 12.4)};
  BEAC.r = 14;
  double u[9] = {1, 0, 0, 0, 0, -1, 0, 1, 0};
  memcpy(UPM.m, u, sizeof u);
}

// --- Galaxy: at most one star per grid cell, computed on demand
const int CELL = 4;

// Star class: letter, translation key, colour.
struct Cls {
  const char *k, *n;
  u32 c;
};
static const Cls CLS[] = {{"M", "STAR.M", 0xff6a4a}, {"K", "STAR.K", 0xffa04a}, {"G", "STAR.G", 0xffe27a},
                          {"F", "STAR.F", 0xf4f7ff}, {"B", "STAR.B", 0x7ab8ff}, {"N", "STAR.N", 0xc58aff}};
static const char* ECO[] = {"ECO.FARM", "ECO.MINE", "ECO.INDUSTRY", "ECO.SCIENCE", "ECO.NONE"};

// What the star map needs to know about a system.
struct Star {
  int cx = 0, cz = 0;
  double x = 0, z = 0, y = 0;
  u32 seed = 0;
  str name;
  int cls = 0, np = 0, eco = 0;
  double danger = 0;
  bool ok = false;
};
static std::unordered_map<int64_t, Star> stars;

// Forget cached stars when there are too many. Never call it while holding a Star pointer.
static void trimStars() {
  if (stars.size() > 6000) stars.clear();
}

// Star in a galaxy cell, or null. The pointer stays valid until trimStars().
static const Star* starAt(int cx, int cz) {
  int64_t k = (int64_t)cx * 1048576 + cz;
  auto it = stars.find(k);
  if (it != stars.end()) return it->second.ok ? &it->second : nullptr;
  Star& s = stars[k];
  u32 h = hash_(cx, cz, 34);
  if (h % 100 >= 56) return nullptr;
  Rng r(h);
  s.ok = true;
  s.cx = cx;
  s.cz = cz;
  s.x = (cx + r()) * CELL;
  s.z = (cz + r()) * CELL;
  s.y = r.r(-3, 3);
  s.seed = h;
  s.name = mkName(r);
  const int c[] = {0, 0, 0, 1, 1, 2, 2, 3, 4, 5};
  s.cls = r.p(c);
  s.np = 2 + r.i(5);
  s.eco = r.i(5);
  s.danger = r();
  if (s.eco == 4) s.danger = .5 + s.danger / 2;
  return &s;
}

// Planet type: name key, ground and plant colours, relief, water level, plant and animal density,
// weather, danger.
struct PType {
  const char* n;
  u32 c, c2;
  double amp, water, flora, fauna;
  const char* w;
  double hz;
};
static const PType PT[] = {{"PLANET.OCEAN", 0x2fc8ff, 0x4dffb0, 60, 22, .16, .8, "WEATHER.RAIN", .35},
                           {"PLANET.LUSH", 0x46ff7a, 0xff6ad5, 55, 8, .34, 1, "WEATHER.POLLEN", .3},
                           {"PLANET.DESERT", 0xffb23e, 0x6affd8, 48, -99, .07, .5, "WEATHER.SAND", .6},
                           {"PLANET.ICE", 0xbfe8ff, 0x7aa2ff, 70, -99, .08, .4, "WEATHER.SNOW", .8},
                           {"PLANET.VOLCANO", 0xff5a36, 0xffd34a, 85, 6, .05, .25, "WEATHER.ASH", 1},
                           {"PLANET.ROCK", 0xb9a6ff, 0x8affea, 75, -99, .04, 0, "", .5},
                           {"PLANET.TOXIC", 0xd8ff3e, 0xff4ac0, 50, 12, .24, .7, "WEATHER.SPORES", 1.1},
                           {"PLANET.GAS", 0xff9ad0, 0, 0, 0, 0, 0, "", 0}};
const int LA = 16, LO = 32;
static f32 sph[(LA + 1) * LO * 3];

// Unit sphere grid shared by all planets.
static void initSph() {
  for (int j = 0; j <= LA; j++)
    for (int i = 0; i < LO; i++) {
      double a = (double)j / LA * PI, b = (double)i / LO * TAU;
      int k = (j * LO + i) * 3;
      sph[k] = sin(a) * cos(b);
      sph[k + 1] = cos(a);
      sph[k + 2] = sin(a) * sin(b);
    }
}
enum Kind { kSTAR, kPLANET, kSTATION, kBELT, kSHIP };
static const char* KN[] = {"KIND.STAR", "KIND.PLANET", "KIND.STATION", "KIND.BELT", "KIND.SHIP"};

// Anything that can be targeted. R is set for round bodies, rad for the others.
struct Obj {
  Kind kind;
  str name;
  double x = 0, y = 0, z = 0, R = 0, rad = 0;
  u32 col = 0;
  virtual ~Obj() {}
};

// A planet. g holds the land noise on the sphere grid.
struct Planet : Obj {
  int i = 0, type = 0, style = 0;
  u32 col2 = 0, seed = 0;
  bool land = false, ring = false;
  f32 g[(LA + 1) * LO];
  Planet() { kind = kPLANET; }
};
struct Station : Obj {
  Model model;
  Mat m;
  Station() { kind = kSTATION; }
};

// An asteroid; s is its radius and drops to 0 when destroyed.
struct Rock {
  double x, y, z, s;
  int mod;
  Mat m;
  double w, hp, rich, hitT = 0;
};
struct Belt : Obj {
  vec<Rock> rocks;
  Belt() { kind = kBELT; }
};

// A star system: the star itself plus everything around it.
struct System : Obj {
  Star st;
  vec<std::unique_ptr<Planet>> planets;
  std::unique_ptr<Station> station;
  std::unique_ptr<Belt> belt;
  System() { kind = kSTAR; }
};

// Generate a whole system from its star. The order of the random calls matters.
static std::unique_ptr<System> genSystem(const Star& st) {
  auto U = std::make_unique<System>();
  System& S = *U;
  Rng r(st.seed ^ 0x5a5a);
  S.st = st;
  S.name = st.name;
  S.col = CLS[st.cls].c;
  S.R = r.r(1500, 2400);
  double a = r() * TAU;
  for (int i = 0; i < st.np; i++) {
    a += r.r(1, 2.6);
    double o = 11000 + i * r.r(8500, 11500);
    const int A[] = {4, 5, 2, 5}, B[] = {0, 1, 1, 2, 6, 5, 4}, C[] = {7, 7, 3, 3, 5};
    int type = i < 1 ? r.p(A) : i < 4 ? r.p(B) : r.p(C);
    const PType& t = PT[type];
    double R = type == 7 ? r.r(1100, 1500) : r.r(450, 800);
    auto q = std::make_unique<Planet>();
    Planet& p = *q;
    p.i = i;
    p.name = st.name + " " + RO[i];
    p.type = type;
    p.col = t.c;
    p.col2 = t.c2;
    p.R = R;
    p.x = cos(a) * o;
    p.y = r.r(-900, 900);
    p.z = sin(a) * o;
    p.seed = hash_(st.seed, i, 77);
    p.land = type != 7;
    p.ring = r() < (type == 7 ? .6 : .12);
    p.style = r.i(5);
    double f = 2.2;
    for (int k = 0; k < (LA + 1) * LO; k++) {
      double x = sph[k * 3], y = sph[k * 3 + 1], z = sph[k * 3 + 2];
      p.g[k] = type == 7 ? nz(y * 7 + 3, nz(x * 2 + 9, z * 2 + 9, p.seed) * .8, p.seed)
                         : nz(x * f + y * 1.7 + 9, z * f - y * 1.3 + 9, p.seed) * .7 +
                               nz(x * 5 + 20, z * 5 + y * 4 + 20, p.seed) * .3;
    }
    S.planets.push_back(std::move(q));
  }
  if (st.eco < 4) {
    Planet& p = *S.planets[std::min(1, st.np - 1)];
    double b = r() * TAU, d = p.R * 2 + 260;
    S.station = std::make_unique<Station>();
    Station& s = *S.station;
    s.name = mkName(r, 1);
    s.x = p.x + cos(b) * d;
    s.y = p.y + r.r(-80, 80);
    s.z = p.z + sin(b) * d;
    s.model = genStation(r);
    s.rad = 44;
  }
  if (r() < .7 || st.eco == 4) {
    int q = r.i(st.np);
    double b = r() * TAU, o = 16000 + q * 9000;
    S.belt = std::make_unique<Belt>();
    Belt& B = *S.belt;
    B.name = mkName(r, 1);
    B.x = cos(b) * o;
    B.y = r.r(-1500, 1500);
    B.z = sin(b) * o;
    B.rad = 700;
    for (int i = 0; i < 34; i++) {
      Rock k;
      k.x = B.x + r.r(-700, 700);
      k.y = B.y + r.r(-260, 260);
      k.z = B.z + r.r(-700, 700);
      k.s = r.r(9, 42);
      k.mod = r.i(4);
      k.w = r.r(-.3, .3);
      k.rich = r();
      k.hp = k.s * 2;
      B.rocks.push_back(k);
    }
  }
  return U;
}

// --- Terrain height field
static const Planet* hP = nullptr;

// Raw terrain height at a world position on planet hP.
static double height(double x, double z) {
  const Planet& p = *hP;
  u32 s = p.seed;
  double A = PT[p.type].amp, f = .0045,
         h = nz(x * f + 500, z * f + 500, s) * .68 + nz(x * f * 2.7 + 90, z * f * 2.7 + 90, s + 1) * .24 +
             nz(x * f * 8 + 40, z * f * 8 + 40, s + 2) * .08;
  switch (p.style) {
    case 1:
      h = 1 - fabs(h * 2 - 1);
      h *= h;
      break;
    case 2: {
      double q = h * 7, k = floor(q), t = q - k;
      t = t * t * t * (t * (t * 6 - 15) + 10);
      h = (k + t) / 7;
      break;
    }
    case 3: {
      int cx = fl(x / 160), cz = fl(z / 160);
      u32 o = hash_(cx, cz, s + 5);
      double dx = x - (cx + .5) * 160, dz = z - (cz + .5) * 160, R = 28 + (o & 31), d = hyp(dx, dz) / R;
      if (d < 1.35) h += d < 1 ? (d * d - 1) * .22 + .05 : .05 * (1.35 - d) / .35;
      break;
    }
    case 4: h = h * .45 + pow(nz(x * .013 + 7, z * .013 + 7, s + 3), 7) * 1.5;
  }
  h *= A;
  double w = PT[p.type].water;
  return h < w ? w : h;
}
const double CS = 14, CS2 = 56;

// Wrap-around cache of terrain heights; clear() when the planet changes.
struct HCache {
  int i[4096], j[4096];
  f32 h[4096];
  void clear() {
    for (int& q : i) q = 0x3fffffff;
  }
};
static HCache HC, HC2;

// Cached height at a grid point.
static inline f32 hAt(HCache& c, double cs, int i, int j) {
  int k = (i & 63) | (j & 63) << 6;
  if (c.i[k] != i || c.j[k] != j) {
    c.i[k] = i;
    c.j[k] = j;
    c.h[k] = height(i * cs, j * cs);
  }
  return c.h[k];
}

// Smooth ground height, interpolated on the 14 m grid.
static double groundRaw(double x, double z) {
  x /= CS;
  z /= CS;
  int i = fl(x), j = fl(z);
  double u = x - i, v = z - j;
  return lerp_(lerp_(hAt(HC, CS, i, j), hAt(HC, CS, i + 1, j), u),
               lerp_(hAt(HC, CS, i, j + 1), hAt(HC, CS, i + 1, j + 1), u), v);
}
static int* voxOn = nullptr;
const double VS = 2;

// Snap a height to the cube grid, keeping shores above the water.
static double voxTop(double h, double w) {
  if (h <= w) return w;
  double q = floor(h / VS + .5) * VS;
  return w > 0 ? mx(q, w + VS) : q;
}
// In voxel style the gameplay ground is the top of the cubes being drawn.
static double ground(double x, double z) {
  if (!voxOn || !*voxOn) return groundRaw(x, z);
  return voxTop(groundRaw((floor(x / VS) + .5) * VS, (floor(z / VS) + .5) * VS), PT[hP->type].water);
}
static struct {
  int sp;
  double x, z, y, s, a;
  int i, j;
} pk;
static std::unordered_set<int64_t> taken;
// Pack two grid coordinates in one key.
static int64_t pkey(int i, int j) { return (int64_t)i * 1048576 + j; }

// Tell if a grid cell holds a plant or crystal, and describe it in pk. Nothing is stored except
// harvested cells.
static bool plantAt(int i, int j) {
  const Planet& p = *hP;
  u32 h = hash_(i, j, p.seed ^ 99);
  if ((h & 1023) > PT[p.type].flora * 1023 + 26) return false;
  pk.x = (i + (h >> 13 & 15) / 16.) * CS;
  pk.z = (j + (h >> 17 & 15) / 16.) * CS;
  pk.sp = (h & 1023) < 26 ? 3 : (h >> 10) % 3;
  pk.y = ground(pk.x, pk.z);
  if (pk.y <= PT[p.type].water + .3) return false;
  pk.s = .7 + (h >> 21 & 15) / 15.;
  pk.a = (h >> 25) / 20.;
  pk.i = i;
  pk.j = j;
  return !(taken.size() && taken.count(pkey(i, j)));
}

// --- Species: one set per planet seed
enum SKind { sFLORA, sMINERAL, sFAUNA };
static const char* SKN[] = {"KIND.FLORA", "KIND.MINERAL", "KIND.FAUNA"};

// A plant, mineral or animal species. seg holds the line segments of plants.
struct Species {
  SKind kind = sFLORA;
  str name;
  vec<f32> seg;
  u32 col = 0;
  int val = 0, n = 0, nseg = 0, legs = 0, horn = 0;
  double s = 1, leg = 0, fat = 0, neck = 0, tail = 0, wing = 0, spd = 0;
  bool crest = false;
  str mood;
};
struct P3 {
  double x, y, z;
};

// Three plant species and one mineral for a planet.
static vec<Species> genFlora(const Planet& p) {
  Rng r(p.seed ^ 0xf10a);
  vec<Species> out;
  for (int n = 0; n < 3; n++) {
    Species S;
    auto& g = S.seg;
    auto seg = [&](P3 a, P3 b) {
      for (double d : {a.x, a.y, a.z, b.x, b.y, b.z}) g.push_back(d);
    };
    int k = r.i(5);
    double H = r.r(2, n ? 6 : 11), w = r.r(.5, 1);
    if (k == 0) {
      std::function<void(P3, P3, double, int)> br = [&](P3 o, P3 d, double l, int q) {
        P3 e{o.x + d.x * l, o.y + d.y * l, o.z + d.z * l};
        seg(o, e);
        if (q) {
          int m = 2 + r.i(2);
          for (int i = 0; i < m; i++) {
            double b = r() * TAU, s = r.r(.4, .9), x = d.x + cos(b) * s, y = d.y * .8 + .25,
                   z = d.z + sin(b) * s, h = hyp(x, y, z);
            br(e, {x / h, y / h, z / h}, l * .62, q - 1);
          }
        }
      };
      br({0, 0, 0}, {0, 1, 0}, H * .45, 3);
    } else if (k == 1) {
      int m = 5 + r.i(5);
      for (int q = 1; q <= 4; q++)
        for (int i = 0; i < m; i++) {
          double a = (double)i / m * TAU;
          auto f = [&](double t) {
            return P3{cos(a) * t * H * .6 * w, (t * 1.5 - t * t * 1.1) * H, sin(a) * t * H * .6 * w};
          };
          seg(f((q - 1) / 4.), f(q / 4.));
        }
    } else if (k == 2) {
      seg({0, 0, 0}, {0, H, 0});
      int m = 6;
      const double Q[] = {.15, 1, .55}, Q2[] = {1, .55, 0}, Y1[] = {-.1, 0, .22}, Y2[] = {0, .22, .32};
      for (int q = 0; q < 3; q++)
        for (int i = 0; i < m; i++) {
          double R = Q[q] * H * .45 * w, R2 = Q2[q] * H * .45 * w, y = H * (1 + Y1[q]), y2 = H * (1 + Y2[q]),
                 a = (double)i / m * TAU, b = (i + 1.) / m * TAU;
          seg({cos(a) * R, y, sin(a) * R}, {cos(a) * R2, y2, sin(a) * R2});
          seg({cos(a) * R, y, sin(a) * R}, {cos(b) * R, y, sin(b) * R});
        }
    } else if (k == 3) {
      int m = 3 + r.i(4);
      P3 pr{};
      for (int q = 0; q <= 14; q++) {
        double t = q / 14., a = t * m, R = (1 - t) * H * .16 + sin(t * 9) * .2;
        P3 e{cos(a) * R, t * H, sin(a) * R};
        if (q) seg(pr, e);
        if (q % 2 && q > 3) seg(e, {e.x + cos(a) * H * .22 * w, e.y + .3, e.z + sin(a) * H * .22 * w});
        pr = e;
      }
    } else {
      int m = 4 + r.i(3);
      for (int i = 0; i < m; i++) {
        double a = (double)i / m * TAU, R = H * .22 * w, h = H * r.r(.4, .8), x = cos(a) * R, z = sin(a) * R,
               q = H * .1;
        seg({x * .3, 0, z * .3}, {x, h, z});
        for (int e = 0; e < 4; e++) {
          double b = e / 4. * TAU, c = (e + 1) / 4. * TAU;
          P3 B{x + cos(b) * q, h + q, z + sin(b) * q};
          seg(B, {x + cos(c) * q, h + q, z + sin(c) * q});
          seg(B, {x, h + q * 2.4, z});
          seg(B, {x, h, z});
        }
      }
    }
    S.name = mkName(r, 2) + " ";
    static const char* E[] = {"SESSILIS", "ARBORA", "LUMINA", "SPINOSA", "TORTA", "GRACILIS"};
    S.name += r.p(E);
    S.col = n == 1 ? p.col : p.col2;
    S.val = r.i(4) * 20 + 40;
    S.n = n;
    out.push_back(S);
  }
  Species M;
  M.kind = sMINERAL;
  M.n = 3;
  Rng r2(p.seed ^ 3);
  auto& g = M.seg;
  auto seg = [&](P3 a, P3 b) {
    for (double d : {a.x, a.y, a.z, b.x, b.y, b.z}) g.push_back(d);
  };
  for (int q = 0; q < 4; q++) {
    double a = q * 1.7 + r2(), x = cos(a) * .7, z = sin(a) * .7, h = r2.r(1.4, 3.6), w = .42,
           tx = cos(a) * h * .35, tz = sin(a) * h * .35;
    for (int i = 0; i < 4; i++) {
      double b = i / 4. * TAU, c = (i + 1) / 4. * TAU;
      P3 A{x + cos(b) * w, 0, z + sin(b) * w}, B{x + tx + cos(b) * w, h, z + tz + sin(b) * w},
          D{x + tx + cos(c) * w, h, z + tz + sin(c) * w};
      seg(A, B);
      seg(B, D);
      seg(B, {x + tx * 1.4, h * 1.35, z + tz * 1.4});
    }
  }
  static const char* N[] = {"QUARTZ", "ORICHAL", "B\xC9RYL", "SPATH"};
  M.name = r.p(N);
  M.name += " ";
  M.name += mkName(r, 1);
  M.col = 0xffffff;
  M.val = 30;
  out.push_back(M);
  return out;
}

// Two walking species and one flying species for a planet, or none.
static vec<Species> genFauna(const Planet& p) {
  Rng r(p.seed ^ 0xfa0a);
  vec<Species> out;
  if (PT[p.type].fauna == 0) return out;
  for (int n = 0; n < 3; n++) {
    bool fly = n == 2;
    Species S;
    S.kind = sFAUNA;
    S.n = n;
    S.name = mkName(r, 1) + " ";
    static const char* E[] = {"VAGANS", "FEROX", "NOCTIS", "MITIS", "GIGAS", "VELOX"};
    S.name += r.p(E);
    S.s = n == 0 ? r.r(1.6, 4) : r.r(.5, 1.4);
    S.nseg = 4 + r.i(4);
    S.legs = fly ? 0 : 1 + r.i(4);
    S.leg = r.r(.6, 1.7);
    S.fat = r.r(.22, .55);
    S.neck = r.r(0, 1.1);
    S.tail = r.r(.3, 1.6);
    S.horn = r.i(4);
    S.wing = fly ? r.r(1, 2.2) : 0;
    S.crest = r() < .4;
    const char* M[] = {"MOOD.SHY", "MOOD.CALM", "MOOD.CURIOUS",
                       PT[p.type].hz > .5 ? "MOOD.HOSTILE" : "MOOD.CALM"};
    S.mood = r.p(M);
    S.spd = r.r(3, 8);
    S.col = r() < .5 ? p.col2 : 0xffffff;
    S.val = 120 + r.i(6) * 30;
    out.push_back(S);
  }
  return out;
}

// --- Economy
struct Good {
  const char* n;
  int p, e;
};
const int NG = 10;
static const Good GOODS[NG] = {{"GOOD.WATER", 12, 0},     {"GOOD.FOOD", 26, 0},   {"GOOD.BIOMASS", 44, 0},
                               {"GOOD.ORE", 52, 1},       {"GOOD.METAL", 92, 2},  {"GOOD.CRYSTAL", 140, 1},
                               {"GOOD.MEDICINE", 175, 3}, {"GOOD.PARTS", 230, 2}, {"GOOD.LUXURY", 360, 3},
                               {"GOOD.ARTIFACT", 900, -1}};

// Price of a good in a system.
static int price(const Star& st, int i) {
  const Good& g = GOODS[i];
  double k = hash_(st.seed, i, 5) / 4294967296.0, f = .85 + k * .35;
  if (g.e == st.eco) f *= .68;
  else if ((i == 2 && st.eco == 3) || (i == 3 && st.eco == 2) || (i < 2 && st.eco == 1) ||
           (i == 5 && st.eco == 3))
    f *= 1.42;
  return std::max(1, (int)floor(g.p * f + .5));
}

// Ship or suit upgrade: name key, label and cost of each level.
struct Upg {
  const char* n;
  const char* v[4];
  int c[4];
};
static const Upg UPG[5] = {{"UPG.LASER", {"12 MW", "20 MW", "31 MW", "46 MW"}, {0, 1400, 4200, 11000}},
                           {"UPG.SHIELD", {"60", "100", "150", "220"}, {0, 1200, 3800, 9500}},
                           {"UPG.HOLD", {"12 T", "24 T", "44 T", "80 T"}, {0, 900, 3000, 8000}},
                           {"UPG.JUMP", {"9", "13", "18", "26"}, {0, 1800, 5200, 13000}},
                           {"UPG.SUIT", {"SUIT.1", "SUIT.2", "SUIT.3", "SUIT.4"}, {0, 700, 2200, 6000}}};
static const int LAS[] = {12, 20, 31, 46}, SHD[] = {60, 100, 150, 220}, HOLD[] = {12, 24, 44, 80},
                 RNG_[] = {9, 13, 18, 26};
