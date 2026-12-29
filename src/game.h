// Sillage - game.h
// Game state and rules: flight, combat, map, stations, landing, walking, menus and saved games.
// Knows only abstract buttons (A B X Y L1 R1...) and axes; main.cpp fills them in.
#pragma once
#include "lang.h"

// Interface colours: main, dim, highlight, warning, alert, extra.
struct Pal {
  u32 m, d, h, w, a, x;
};
static const Pal PAL[3] = {{0x4dff9a, 0x1c7a48, 0xd4ffe6, 0xffc14a, 0xff4a3d, 0x4ad8ff},
                           {0xffb347, 0x80521a, 0xfff0d0, 0xffe95a, 0xff4a3d, 0x6affd0},
                           {0x5ad6ff, 0x1f5f80, 0xe2f8ff, 0xffc14a, 0xff4f6a, 0xc58aff}};
static Pal P = PAL[0];
static const Pal PVOX = {0xe6f0ff, 0x8494bc, 0xffffff, 0xffd24a, 0xff6a5e, 0x7cecff};
// Apply the palette of the current style.
static void setPal() { P = opt.vox ? PVOX : PAL[opt.pal]; }

// Palette colour from its letter.
static u32 pc(char k) {
  switch (k) {
    case 'd': return P.d;
    case 'h': return P.h;
    case 'w': return P.w;
    case 'a': return P.a;
    case 'x': return P.x;
  }
  return P.m;
}
// Abstract buttons.
enum Btn { bA, bB, bX, bY, bL1, bR1, bL2, bR2, bSEL, bST, bUP, bDN, bLF, bRT, NB };
static const char* BN[NB] = {"A",  "B",      "X",     "Y",      "L1",       "R1",       "L2",
                             "R2", "SELECT", "START", "BTN.UP", "BTN.DOWN", "BTN.LEFT", "BTN.RIGHT"};
static const char* KBN[NB] = {"KEY.SPACE", "KEY.SHIFT", "E",       "T", "A", "R", "G",
                              "F",         "M",         "KEY.ESC", "",  "",  "",  ""};
static bool held[NB], hit[NB], rep[NB];
static struct {
  double lx, ly, rx, ry;
} AX;
static bool kbd = false;
static bool hasRS = true;
// Label of a button for on-screen hints.
static str lab(int b) { return t_(kbd ? KBN[b] : BN[b]); }

// Sound effects, played by main.cpp.
enum Sfx {
  fTICK,
  fOK,
  fNO,
  fOPEN,
  fOFF,
  fGET,
  fWIN,
  fLASER,
  fELASER,
  fHURT,
  fBOOM,
  fALARM,
  fCRUISE,
  fCHARGE,
  fSCAN,
  fMINE,
  fSTEP
};
static void sfx(Sfx s);
static void seedAudio(u32 s);
static void setVol();
static u32 rs = 0x1234567;

// Fast unseeded random number for gameplay; generation always uses Rng.
static double rnd() {
  rs ^= rs << 13;
  rs ^= rs >> 17;
  rs ^= rs << 5;
  return rs / 4294967296.0;
}
// Current screen or activity.
enum Mode { mTITLE, mSPACE, mSURF, mFOOT, mDOCK, mMAP, mPAUSE, mDEAD };

// Contract. k: 0 delivery, 1 pirate hunt, 2 species survey. q is the goal, p the progress.
struct Mission {
  int k = 0, q = 0, p = 0, cx = 0, cz = 0, rw = 0;
  str to, d;
};

// Codex entry, with what is needed to generate the species again.
struct Disc {
  str n, p;
  int k = 0, ty = 0, i = 0, v = 0;
  u32 s = 0, c1 = 0, c2 = 0;
};

// Where the next story echo waits.
struct Echo {
  int cx = 0, cz = 0, p = 0;
  str name;
  bool ok = false;
};

// Everything that is saved.
struct Game {
  int cx = 0, cz = 0, cr = 600;
  double fuel = 70, hull = 100, suit = 100, o2 = 100;
  int cargo[NG] = {}, up[5] = {}, echo = 0, kills = 0, jumps = 0, t = 0, tut = 0;
  Echo et;
  vec<Disc> disc;
  vec<Mission> mis;
  std::map<u32, vec<int>> pois;
  str why;
};
static Game G;
static bool started = false;
static std::unique_ptr<System> SS;
#define S (*SS)
static Mode mode = mTITLE, back_ = mSPACE;
static double T = 0, shake = 0, encT = 30, hot = 0, tt = 0;
static int menuI = 0, tab = 0, mtab = 0;
static bool conf = false, quitReq = false, wantCal = false;

// Dialogue box; the game is paused while one is open.
struct Dlg {
  str title;
  vec<str> l;
  double t = 0;
};
static std::unique_ptr<Dlg> dlg;

// Log line at the bottom of the screen.
struct Msg {
  str t;
  char c;
  double at;
};
static vec<Msg> msgs;
// Transitions.
enum TK { tJUMP, tENTRY, tEXIT, tDOCK, tLAND, tBOARD };

// Running transition; fn is called once, in the middle.
struct Tr {
  TK k;
  double t, dur;
  std::function<void()> fn;
  bool done;
};
static std::unique_ptr<Tr> tr;
static struct {
  double x = 0, y = 0, z = 0, v = 0, vx = 0, vy = 0, vz = 0, thr = .4, heat = 0, sh = 60, cap = 1, cd = 0,
         hurt = 0, beam = 0, jump = 0, shT = 0, tx = 0, ty = 0, bd = 0;
  Mat m;
  bool cruise = false, boost = false, over = false;
  Star jt;
  str act;
} pl;
enum Role { rPIRATE, rPOLICE, rCIVIL };

// A ship other than the player's.
struct Ship : Obj {
  Role role;
  Mat m;
  double v = 30, t = 0, cd = 2, beam = 0, wx, wy, wz, hp = 90, hm = 90, dmg = 3, hitT = 0, off = 0;
  V3 home;
  int bounty = 0;
  bool angry = false;
  Model model;
  Ship() { kind = kSHIP; }
};
static void rebuildAt(double x, double z);
static vec<std::unique_ptr<Ship>> ships;

// Floating cargo canister.
struct Can {
  double x, y, z, t;
  Mat m;
  int n, g;
};
static vec<Can> cans;
static Obj* target = nullptr;
static struct Pt {
  double l = 0, x, y, z, vx, vy, vz;
  u32 c;
} parts[160];
static int ppi = 0;

// Add a log line. Repeated messages are ignored for a few seconds.
static void msg(const str& t, char c = 'm') {
  if (msgs.size() && msgs.back().t == t && T - msgs.back().at < 4) return;
  msgs.push_back({t, c, T});
  if (msgs.size() > 4) msgs.erase(msgs.begin());
}

// Open a dialogue box.
static void say(const str& t, const str& s) {
  dlg = std::make_unique<Dlg>();
  dlg->title = t;
  dlg->l = wrap(s, 50);
}
// Names are composed when displayed, so they follow the current language.
static str onm(const Obj& o) {
  switch (o.kind) {
    case kSTATION: return t_("NAME.STATION", {o.name});
    case kBELT: return t_("NAME.BELT", {o.name});
    case kSHIP: {
      Role r = ((const Ship&)o).role;
      return t_(r == rPIRATE ? "NAME.PIRATE" : r == rPOLICE ? "NAME.POLICE" : "NAME.TRADER", {o.name});
    }
    default: return o.name;
  }
}

// Description of a contract.
static str jobTxt(const Mission& m) {
  str q = std::to_string(m.q);
  return m.k == 0   ? t_("JOB.DELIVER", {q, m.to})
         : m.k == 1 ? t_(m.q > 1 ? "JOB.HUNT" : "JOB.HUNT1", {q})
                    : t_("JOB.SCAN", {q});
}

// Tons in the hold, deliveries included.
static int cargoN() {
  int n = 0;
  for (int c : G.cargo) n += c;
  for (auto& m : G.mis)
    if (m.k == 0) n += m.q;
  return n;
}
static int hold() { return HOLD[G.up[2]]; }
static str num(int n) { return std::to_string(n); }

// Number with spaces between thousands.
static str fmt(double v) {
  str s = num((int)floor(v + .5));
  for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert(i, " ");
  return s;
}
static str fix1(double v) {
  char b[24];
  snprintf(b, 24, "%.1f", v);
  return b;
}

// Add goods to the hold, as far as there is room.
static int give(int i, int n = 1) {
  n = std::min(n, hold() - cargoN());
  if (n <= 0) {
    msg(t_("MSG.HOLDFULL"), 'w');
    return 0;
  }
  G.cargo[i] += n;
  msg("+" + num(n) + " " + t_(GOODS[i].n), 'x');
  sfx(fGET);
  return n;
}

// Distance from the player.
static double dist3(double x, double y, double z) { return hyp(x - pl.x, y - pl.y, z - pl.z); }
template <class O>
static double dist3(const O& o) {
  return dist3(o.x, o.y, o.z);
}
// Distance from the player to a body's surface.
static double surfD(const Obj& o) { return dist3(o) - (o.R ? o.R : o.rad); }

// Planet of the current echo if it is in this system, else null.
static Planet* echoHere() {
  return G.echo < 5 && G.et.ok && G.et.cx == G.cx && G.et.cz == G.cz && G.et.p < (int)S.planets.size()
             ? S.planets[G.et.p].get()
             : nullptr;
}

// Best default target.
static Obj* home() {
  if (auto e = echoHere()) return e;
  if (S.station) return S.station.get();
  return S.planets[0].get();
}

static str confDir = "conf/";

// Write the game to a temporary file, then rename it, so a power cut cannot corrupt it.
static void save() {
  if (!started) return;
  str f = confDir + "save.txt", t = f + ".tmp";
  FILE* o = fopen(t.c_str(), "w");
  if (!o) {
    fprintf(stderr, "cannot save: %s\n", t.c_str());
    return;
  }
  fprintf(o, "SILLAGE 1\n%d %d %d %.4f %.4f %.4f %.4f %d %d %d %d %d\n", G.cx, G.cz, G.cr, G.fuel, G.hull,
          G.suit, G.o2, G.echo, G.kills, G.jumps, G.t, G.tut);
  for (int c : G.cargo) fprintf(o, "%d ", c);
  for (int c : G.up) fprintf(o, "%d ", c);
  fprintf(o, "\n%d %d %d %d %s\n%zu\n", G.et.ok, G.et.cx, G.et.cz, G.et.p, G.et.name.c_str(), G.disc.size());
  for (auto& d : G.disc)
    fprintf(o, "%d %d %d %d %u %u %u\n%s\n%s\n", d.k, d.ty, d.i, d.v, d.s, d.c1, d.c2, d.n.c_str(),
            d.p.c_str());
  fprintf(o, "%zu\n", G.mis.size());
  for (auto& m : G.mis)
    fprintf(o, "%d %d %d %d %d %d\n%s\n%s\n", m.k, m.q, m.p, m.cx, m.cz, m.rw,
            m.to.size() ? m.to.c_str() : "-", "-");
  fprintf(o, "%zu\n", G.pois.size());
  for (auto& p : G.pois) {
    fprintf(o, "%u %zu", p.first, p.second.size());
    for (int i : p.second) fprintf(o, " %d", i);
    fputc('\n', o);
  }
  fprintf(o, "FIN\n");
  bool ok = fflush(o) == 0 && !ferror(o);
  fclose(o);
  if (ok) rename(t.c_str(), f.c_str());
}

// Read one line without its line ending.
static bool rdl(FILE* f, str& s) {
  char b[400];
  if (!fgets(b, 400, f)) return false;
  s = b;
  while (s.size() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
  return true;
}

// Read and check a saved game. Returns false if anything looks wrong.
static bool loadSave(Game& g) {
  FILE* f = fopen((confDir + "save.txt").c_str(), "r");
  if (!f) return false;
  str s;
  bool ok = false;
  size_t n = 0;
  g = Game();
  do {
    if (!rdl(f, s) || s != "SILLAGE 1") break;
    if (fscanf(f, "%d %d %d %lf %lf %lf %lf %d %d %d %d %d", &g.cx, &g.cz, &g.cr, &g.fuel, &g.hull, &g.suit,
               &g.o2, &g.echo, &g.kills, &g.jumps, &g.t, &g.tut) != 12)
      break;
    bool bad = false;
    for (int& c : g.cargo) bad |= fscanf(f, "%d", &c) != 1;
    for (int& c : g.up) {
      bad |= fscanf(f, "%d", &c) != 1;
      c = std::max(0, std::min(3, c));
    }
    int e;
    if (bad || fscanf(f, "%d %d %d %d ", &e, &g.et.cx, &g.et.cz, &g.et.p) != 4) break;
    g.et.ok = e;
    rdl(f, g.et.name);
    if (fscanf(f, "%zu", &n) != 1 || n > 100000) break;
    for (size_t i = 0; i < n && !bad; i++) {
      Disc d;
      bad |= fscanf(f, "%d %d %d %d %u %u %u ", &d.k, &d.ty, &d.i, &d.v, &d.s, &d.c1, &d.c2) != 7 ||
             d.ty < 0 || d.ty > 7 || d.i < 0 || d.i > 3 || d.k < 0 || d.k > 2;
      bad |= !rdl(f, d.n) || !rdl(f, d.p);
      g.disc.push_back(d);
    }
    if (bad || fscanf(f, "%zu", &n) != 1 || n > 50) break;
    for (size_t i = 0; i < n && !bad; i++) {
      Mission m;
      bad |= fscanf(f, "%d %d %d %d %d %d ", &m.k, &m.q, &m.p, &m.cx, &m.cz, &m.rw) != 6;
      bad |= !rdl(f, m.to) || !rdl(f, m.d);
      g.mis.push_back(m);
    }
    if (bad || fscanf(f, "%zu", &n) != 1 || n > 100000) break;
    for (size_t i = 0; i < n && !bad; i++) {
      u32 k;
      size_t c;
      bad |= fscanf(f, "%u %zu", &k, &c) != 2 || c > 20;
      for (size_t j = 0; j < c && !bad; j++) {
        int v;
        bad |= fscanf(f, "%d", &v) != 1;
        g.pois[k].push_back(v);
      }
    }
    char e_[8] = "";
    ok = !bad && fscanf(f, "%7s", e_) == 1 && !strcmp(e_, "FIN") && starAt(g.cx, g.cz) && g.echo >= 0 &&
         g.echo <= 5;
  } while (0);
  fclose(f);
  return ok;
}
// Versions before 0.5 used French file names: rename them once.
static void renameOldFiles() {
  const char* N[][2] = {{"partie.txt", "save.txt"},
                        {"reglages.txt", "settings.txt"},
                        {"langue.txt", "language.txt"},
                        {"manette.txt", "gamepad.txt"}};
  for (auto& n : N) {
    str a = confDir + n[0], b = confDir + n[1];
    if (FILE* f = fopen(b.c_str(), "r")) fclose(f);
    else rename(a.c_str(), b.c_str());
  }
}
static bool hasSave = false;

// Refresh hasSave.
static void checkSave() {
  Game g;
  hasSave = loadSave(g);
}
static void saveOpt() {
  if (FILE* f = fopen((confDir + "settings.txt").c_str(), "w")) {
    fprintf(f, "%d %d %d %d %d %d %d\n", opt.pal, opt.glow, opt.crt, opt.snd, opt.inv, opt.perf, opt.vox);
    fclose(f);
  }
}
static void loadOpt() {
  if (FILE* f = fopen((confDir + "settings.txt").c_str(), "r")) {
    if (fscanf(f, "%d %d %d %d %d %d %d", &opt.pal, &opt.glow, &opt.crt, &opt.snd, &opt.inv, &opt.perf,
               &opt.vox) < 6 ||
        opt.pal < 0 || opt.pal > 2)
      opt.pal = 0;
    fclose(f);
  }
  opt.vox = opt.vox == 1;
  setPal();
}

// Find a calm starting system with a lush planet.
static bool findStart(int o[3]) {
  for (int r = 0; r < 40; r++)
    for (int i = -r; i <= r; i++)
      for (int j = -r; j <= r; j++) {
        if (std::max(abs(i), abs(j)) != r) continue;
        auto s = starAt(i, j);
        if (!s || s->eco > 3 || s->np < 4 || s->danger > .4) continue;
        auto g = genSystem(*s);
        for (auto& p : g->planets)
          if (p->type == 1) {
            o[0] = i;
            o[1] = j;
            o[2] = p->i;
            return true;
          }
      }
  return false;
}

// Pick the next echo a few jumps away.
static Echo nextEcho(int cx, int cz, int n) {
  Rng r(hash_(cx, cz, n));
  for (int k = 0; k < 4000; k++) {
    double a = r() * TAU, d = 2.5 + n * .8 + k * .004;
    int i = fl(cx + cos(a) * d + .5), j = fl(cz + sin(a) * d + .5);
    if (i == cx && j == cz) continue;
    auto s = starAt(i, j);
    if (!s) continue;
    auto g = genSystem(*s);
    for (auto& p : g->planets)
      if (p->land && p->type != 4) return {i, j, p->i, p->name, true};
  }
  return {};
}

// Create a ship at distance R from o. Pirates get tougher with kills and danger.
static Ship* spawn(Role role, V3 o, double R) {
  auto u = std::make_unique<Ship>();
  Ship& s = *u;
  double a = rnd() * TAU;
  s.role = role;
  s.x = o.x + cos(a) * R;
  s.y = o.y + (rnd() - .5) * R * .5;
  s.z = o.z + sin(a) * R;
  s.col = role == rPIRATE ? 0xff4a3d : role == rPOLICE ? 0x7ab8ff : 0xffe27a;
  s.t = rnd() * 9;
  s.home = o;
  s.wx = o.x;
  s.wy = o.y;
  s.wz = o.z;
  s.rad = 9;
  double lv = mn(3, G.kills / 8. + S.st.danger * 1.5);
  s.model = genShip(hash_(S.st.seed, role == rPIRATE ? fl(rnd() * 5) : fl(rnd() * 4) + 9, 1));
  s.hp = s.hm = role == rPIRATE ? 34 + lv * 28 : 90;
  s.dmg = 3 + lv * 2;
  s.bounty = fl(120 + lv * 130 + .5);
  Rng r((u32)(rnd() * 1e9));
  s.name = mkName(r, 1);
  ships.push_back(std::move(u));
  return ships.back().get();
}

// Place the player outside the station.
static void atStat() {
  auto& s = *S.station;
  pl.x = s.x + 90;
  pl.y = s.y + 25;
  pl.z = s.z + 190;
  Obj* t = echoHere();
  if (!t) t = S.planets[0].get();
  lookM(pl.m, t->x - pl.x, t->y - pl.y, t->z - pl.z);
}
static void clearShips() {
  for (auto& s : ships)
    if (target == s.get()) target = nullptr;
  ships.clear();
  cans.clear();
}

// Load the current system and place the player.
static void enter(bool atS) {
  target = nullptr;
  clearShips();
  trimStars();
  SS = genSystem(*starAt(G.cx, G.cz));
  pl.cruise = false;
  pl.thr = .35;
  pl.v = pl.vx = pl.vy = pl.vz = 0;
  pl.sh = SHD[G.up[1]];
  pl.heat = 0;
  pl.jump = 0;
  encT = 25 + rnd() * 20;
  taken.clear();
  if (atS && S.station) atStat();
  else {
    auto& p = *S.planets[0];
    double a = atan2(p.z, p.x) + .5;
    pl.x = cos(a) * S.R * 2.6;
    pl.z = sin(a) * S.R * 2.6;
    pl.y = 200;
    lookM(pl.m, p.x - pl.x, -pl.y, p.z - pl.z);
  }
  if (S.station)
    for (int i = 0; i < 3; i++)
      spawn(i == 2 ? rPOLICE : rCIVIL, {S.station->x, S.station->y, S.station->z}, 300);
  target = home();
  mode = mSPACE;
  seedAudio(S.st.seed);
  hot = 0;
}

// Start from scratch.
static void newGame() {
  int s[3] = {0, 0, 0};
  findStart(s);
  G = Game();
  started = true;
  G.cx = s[0];
  G.cz = s[1];
  G.et = {s[0], s[1], s[2], genSystem(*starAt(s[0], s[1]))->planets[s[2]]->name, true};
  enter(true);
  say(t_("STORY.INTRO.T"), t_("STORY.INTRO", {G.et.name, lab(bL2), lab(bR2)}));
}

// Burst of n particles.
static void boom(double x, double y, double z, u32 c, int n = 26, double v = 30) {
  for (int i = 0; i < n; i++) {
    Pt& p = parts[ppi = (ppi + 1) % 160];
    p = {.5 + rnd(), x, y, z, (rnd() - .5) * v * 2, (rnd() - .5) * v * 2, (rnd() - .5) * v * 2, c};
  }
}

// Start a transition.
static void trans(TK k, double d, std::function<void()> f) { tr.reset(new Tr{k, 0, d, f, false}); }

// Everything that can be targeted, most useful first.
static vec<Obj*> targets(bool withShips = true) {
  vec<Obj*> a;
  if (withShips)
    for (auto& s : ships)
      if (s->role == rPIRATE) a.push_back(s.get());
  Obj* e = echoHere();
  if (e) a.push_back(e);
  if (S.station) a.push_back(S.station.get());
  for (auto& p : S.planets)
    if (p.get() != e) a.push_back(p.get());
  if (S.belt) a.push_back(S.belt.get());
  a.push_back(&S);
  if (withShips)
    for (auto& s : ships)
      if (s->role != rPIRATE && dist3(*s) < 2500) a.push_back(s.get());
  return a;
}

// Destroy the ship or the pilot.
static void die(const str& why) {
  if (mode == mDEAD) return;
  boom(pl.x, pl.y, pl.z, 0xffb040, 60, 40);
  sfx(fBOOM);
  mode = mDEAD;
  hot = 0;
  dlg.reset();
  tr.reset();
  pl.jump = 0;
  G.why = why;
}

// Damage the shield, then the hull.
static void hurt(double d) {
  pl.hurt = 1;
  pl.shT = 4;
  shake = mx(shake, .6);
  sfx(fHURT);
  if (pl.sh > 0) {
    pl.sh -= d;
    if (pl.sh < 0) {
      G.hull += pl.sh * .8;
      pl.sh = 0;
      msg(t_("MSG.SHIELDDOWN"), 'a');
    }
  } else G.hull -= d * .8;
  if (G.hull <= 0) die(t_("DEAD.HULL"));
}
static void clearSurf();

// Reload the last save with half the cargo.
static void revive() {
  Game g;
  clearSurf();
  if (loadSave(g)) G = g;
  else {
    newGame();
    dlg.reset();
  }
  G.hull = 100;
  G.fuel = mx(G.fuel, 40);
  G.o2 = G.suit = 100;
  for (int& c : G.cargo) c >>= 1;
  enter(true);
  msg(t_("MSG.RESCUED"), 'w');
}

// Star of the current system. sdist and jumpCost are in light years and fuel units.
static const Star& here() {
  static Star s;
  s = *starAt(G.cx, G.cz);
  return s;
}
static double sdist(const Star& a, const Star& b) { return hyp(a.x - b.x, a.z - b.z); }
static double jumpCost(const Star& s) { return 8 + sdist(s, here()) / RNG_[G.up[3]] * 32; }

// --- Flight
static V3 AV;

// Direction to a target that goes around the star and planets in the way.
static void avoid(Obj* o) {
  double x = o->x - pl.x, y = o->y - pl.y, z = o->z - pl.z, D = hyp(x, y, z);
  if (D == 0) D = 1;
  double ux = x / D, uy = y / D, uz = z / D, bt = 1e12;
  for (int i = -1; i < (int)S.planets.size(); i++) {
    Obj* b = i < 0 ? (Obj*)&S : S.planets[i].get();
    if (b == o) continue;
    double X = b->x - pl.x, Y = b->y - pl.y, Z = b->z - pl.z, t = X * ux + Y * uy + Z * uz;
    if (t < 0 || t > D || t > bt) continue;
    double px = ux * t - X, py = uy * t - Y, pz = uz * t - Z, q = hyp(px, py, pz);
    if (q > b->R * 1.5) continue;
    if (q < 1) {
      px = 0;
      py = 1;
      pz = 0;
      q = 1;
    }
    bt = t;
    double k = b->R * 1.8 / q;
    x = X + px * k;
    y = Y + py * k;
    z = Z + pz * k;
  }
  AV = {x, y, z};
}

// Shared flight controls. surf adds automatic levelling. Returns true while boosting.
static bool fly(double dt, bool surf) {
  double k = surf ? .8 : 1, ax = AX.lx, ay = AX.ly * (opt.inv ? -1 : 1);
  if (held[bL2] && target && !surf) {
    avoid(target);
    toLocal(pl.m, AV.x, AV.y, AV.z);
    ax = clampd(atan2(L.x, L.z) * 2.5, -1.4, 1.4);
    ay = clampd(atan2(L.y, hyp(L.x, L.z)) * 2.5, -1.4, 1.4);
  }
  pl.tx = lerp_(pl.tx, ax, mn(1, dt * 7));
  pl.ty = lerp_(pl.ty, ay, mn(1, dt * 7));
  yaw(pl.m, pl.tx * 1.15 * k * dt);
  pitch(pl.m, pl.ty * k * dt);
  double r = -AX.rx * 1.8;
  if (surf) r += pl.m[1] * 2.2 - pl.tx * .5;
  roll(pl.m, -r * dt);
  ortho(pl.m);
  pl.thr = clampd(pl.thr + (AX.ry + held[bR1] - held[bL1]) * dt * .7, 0, 1);
  bool b = held[bB] && pl.cap > .02 && !pl.cruise;
  pl.cap = clampd(pl.cap + (b ? -.3 : .11) * dt, 0, 1);
  pl.boost = b;
  return b;
}

// Engage or cut the cruise drive.
static void toggleCruise() {
  if (pl.cruise) {
    pl.cruise = false;
    msg(t_("MSG.CRUISEOFF"));
    sfx(fOFF);
    return;
  }
  for (auto& s : ships)
    if (s->role == rPIRATE && dist3(*s) < 2200) {
      msg(t_("MSG.CRUISENO"), 'a');
      sfx(fNO);
      return;
    }
  pl.cruise = true;
  pl.v = mx(pl.v, 100);
  msg(t_("MSG.CRUISEON"));
  sfx(fCRUISE);
}

// Move the player back outside a body.
static void pushOut(Obj& b, double k) {
  double q = b.R * (1 + k) / dist3(b);
  pl.x = b.x + (pl.x - b.x) * q;
  pl.y = b.y + (pl.y - b.y) * q;
  pl.z = b.z + (pl.z - b.z) * q;
  pl.v *= .5;
}

// Distance to an object if it is under the crosshair, else 0. The cone is generous on purpose.
static double aim(double x, double y, double z, double rad, double rg = 1000) {
  toLocal(pl.m, x - pl.x, y - pl.y, z - pl.z);
  return L.z > 0 && L.z < rg && hyp(L.x, L.y) < rad + L.z * .022 ? L.z : 0;
}

// Fire the laser: instant hit on the nearest ship or rock under the crosshair.
static void shoot() {
  Ship* b = nullptr;
  Rock* k = nullptr;
  double bd = 1e9;
  for (auto& s : ships) {
    double d = aim(s->x, s->y, s->z, s->rad * 1.3);
    if (d && d < bd) {
      bd = d;
      b = s.get();
    }
  }
  if (S.belt)
    for (auto& q : S.belt->rocks)
      if (q.s > 0) {
        double d = aim(q.x, q.y, q.z, q.s, 600);
        if (d && d < bd) {
          bd = d;
          k = &q;
          b = nullptr;
        }
      }
  if (!b && !k) return;
  double dm = LAS[G.up[0]] * .5;
  if (k) {
    k->hp -= dm;
    k->hitT = .1;
    boom(k->x, k->y, k->z, 0xffffff, 3, 14);
    if (k->hp <= 0) {
      sfx(fBOOM);
      boom(k->x, k->y, k->z, 0xcfd8ff, 22, 18);
      int n = 1 + fl(k->s / 16);
      for (int i = 0; i < n; i++)
        cans.push_back({k->x + i * 6 - 6, k->y + i * 3, k->z, 60, Mat(), 1,
                        k->rich > .8    ? 5
                        : k->rich > .55 ? 4
                                        : 3});
      k->s = 0;
    }
    return;
  }
  b->hp -= dm;
  b->hitT = .1;
  boom(b->x, b->y, b->z, 0xffd080, 3, 20);
  if (b->role != rPIRATE && !b->angry) {
    b->angry = true;
    msg(t_("MSG.ALLY"), 'a');
    for (auto& s : ships)
      if (s->role == rPOLICE) s->angry = true;
  }
  if (b->hp <= 0) {
    sfx(fBOOM);
    boom(b->x, b->y, b->z, b->col, 46, 34);
    int n = 1 + fl(rnd() * 2);
    const int g[] = {4, 6, 7, 8};
    for (int i = 0; i < n; i++) {
      int q = 1 + fl(rnd() * 2), h = g[fl(rnd() * 4)];
      cans.push_back({b->x + i * 6 - 6, b->y + i * 3, b->z, 60, Mat(), q, h});
    }
    bool pir = b->role == rPIRATE;
    int bo = b->bounty;
    bool was = target == b;
    for (size_t i = 0; i < ships.size(); i++)
      if (ships[i].get() == b) {
        ships.erase(ships.begin() + i);
        break;
      }
    if (was) {
      target = nullptr;
      for (auto& s : ships)
        if (s->role == rPIRATE) {
          target = s.get();
          break;
        }
      if (!target) target = home();
    }
    if (pir) {
      G.kills++;
      G.cr += bo;
      msg(t_("MSG.BOUNTY", {num(bo)}), 'x');
      for (auto& m : G.mis)
        if (m.k == 1 && m.p < m.q) m.p++;
    }
  }
}

// Move the other ships and let hostile ones attack.
static void npcs(double dt) {
  for (size_t i = ships.size(); i--;) {
    Ship& s = *ships[i];
    s.t += dt;
    s.cd -= dt;
    s.beam -= dt;
    s.hitT -= dt;
    bool foe = s.role == rPIRATE || s.angry;
    double d = dist3(s), x, y, z;
    if ((foe && d > 7000) || (s.role == rPIRATE && pl.cruise && d > 4000)) {
      if (target == &s) target = home();
      ships.erase(ships.begin() + i);
      continue;
    }
    if (foe) {
      bool flee = fmod(s.t, 13) > 9.5 || d < 45;
      x = pl.x - s.x;
      y = pl.y - s.y;
      z = pl.z - s.z;
      if (flee) {
        x = -x + sin(s.t * 2) * 200;
        y = -y + cos(s.t * 1.7) * 200;
        z = -z;
      }
      s.v = lerp_(s.v, flee ? 120 : clampd(d * .4, 35, 95), dt);
    } else {
      if (hyp(s.wx - s.x, s.wy - s.y, s.wz - s.z) < 50 || s.t > 40) {
        s.t = 0;
        double a = rnd() * TAU, R = 120 + rnd() * 420;
        s.wx = s.home.x + cos(a) * R;
        s.wy = s.home.y + (rnd() - .5) * 160;
        s.wz = s.home.z + sin(a) * R;
      }
      x = s.wx - s.x;
      y = s.wy - s.y;
      z = s.wz - s.z;
      s.v = lerp_(s.v, 28, dt);
    }
    toLocal(s.m, x, y, z);
    double q = foe ? 1.05 : .5, a = atan2(L.x, L.z), b = atan2(L.y, hyp(L.x, L.z));
    yaw(s.m, clampd(a * 2, -q, q) * dt);
    pitch(s.m, clampd(b * 2, -q, q) * dt);
    roll(s.m, clampd(a, -1, 1) * dt * .8);
    ortho(s.m);
    s.x += s.m[6] * s.v * dt;
    s.y += s.m[7] * s.v * dt;
    s.z += s.m[8] * s.v * dt;
    if (foe && s.cd < 0 && d < 620 && fabs(a) < .14 && fabs(b) < .14) {
      s.cd = .55 + rnd() * .7;
      s.beam = .12;
      bool h = rnd() < clampd(.85 - pl.v / 420 - (fabs(pl.tx) + fabs(pl.ty)) * .2, .15, .8);
      s.off = h ? 0 : 14;
      sfx(fELASER);
      if (h) {
        hurt(s.dmg);
        if (mode == mDEAD) return;
      }
    }
  }
}
static void openMap();
static void dock();
static void enterSurf(Planet* p);

// One step in space.
static void upSpace(double dt) {
  bool boost = fly(dt, false);
  if (hit[bY]) {
    auto a = targets();
    auto it = std::find(a.begin(), a.end(), target);
    size_t i = it == a.end() ? 0 : (it - a.begin() + 1) % a.size();
    target = a[i];
    sfx(fTICK);
  }
  if (hit[bR2]) toggleCruise();
  if (hit[bSEL]) return openMap();
  double near = surfD(S);
  Obj* nb = &S;
  for (auto& p : S.planets) {
    double d = surfD(*p);
    if (d < near) {
      near = d;
      nb = p.get();
    }
  }
  double lim = near * .5;
  if (S.station) lim = mn(lim, mx(0, dist3(*S.station) - 200) * .6);
  if (S.belt) lim = mn(lim, mx(0, dist3(*S.belt) - 500) * .8);
  double want = pl.thr * 130 + (boost ? 190 : 0);
  if (pl.cruise) want = clampd(lim, 150, 15000) * mx(.15, pl.thr);
  pl.v = lerp_(pl.v, want, mn(1, dt * (pl.cruise ? (want < pl.v ? 5 : 1.3) : 1.8)));
  double g = mn(1, dt * (pl.cruise ? 8 : 2.6));
  pl.vx = lerp_(pl.vx, pl.m[6] * pl.v, g);
  pl.vy = lerp_(pl.vy, pl.m[7] * pl.v, g);
  pl.vz = lerp_(pl.vz, pl.m[8] * pl.v, g);
  pl.x += pl.vx * dt;
  pl.y += pl.vy * dt;
  pl.z += pl.vz * dt;
  if (pl.cruise && target) {
    double D = target->R                  ? target->R * (target == &S ? .45 : .34)
               : target->kind == kSTATION ? 320
               : target->kind == kBELT    ? 150
                                          : 300;
    if (surfD(*target) < D) {
      pl.cruise = false;
      pl.v = mn(pl.v, 120);
      pl.vx = pl.m[6] * pl.v;
      pl.vy = pl.m[7] * pl.v;
      pl.vz = pl.m[8] * pl.v;
      pl.thr = .6;
      msg(t_("MSG.ARRIVED", {onm(*target)}));
      sfx(fOFF);
    }
  }
  pl.act = "";
  bool star = nb == &S;
  Planet* np = star ? nullptr : (Planet*)nb;
  if (near < nb->R * .45) {
    if (star || np->type == 7) {
      if (G.fuel < 100) {
        G.fuel = mn(100, G.fuel + dt * 7);
        msg(t_("MSG.SCOOP"), 'x');
      }
      if (star) {
        pl.heat += dt * .22 * (1 - near / (nb->R * .45)) * 2;
        if (pl.heat > 1.15) hurt(dt * 30);
      }
      if (near < nb->R * .06) {
        hurt(dt * 40);
        pushOut(*nb, .07);
      }
      if (mode == mDEAD) return;
    } else if (near < nb->R * .14 && !tr) {
      pl.cruise = false;
      trans(tENTRY, 2.6, [np] { enterSurf(np); });
    }
  }
  if (S.station) {
    auto& s = *S.station;
    double d = dist3(s);
    roll(s.m, dt * .12);
    if (d < 270) {
      pl.act = t_("ACT.DOCK");
      if (hit[bX] && !tr) {
        if (pl.v > 150) msg(t_("MSG.TOOFAST"), 'w');
        else trans(tDOCK, 2, dock);
      }
    }
    if (d < 42) {
      hurt(12);
      if (mode == mDEAD) return;
      double k = 60 / mx(d, .1);
      pl.x = s.x + (pl.x - s.x) * k;
      pl.y = s.y + (pl.y - s.y) * k;
      pl.z = s.z + (pl.z - s.z) * k;
      pl.thr = pl.v = pl.vx = pl.vy = pl.vz = 0;
    }
  }
  pl.cd -= dt;
  pl.beam -= dt;
  pl.heat = mx(0, pl.heat - dt * .24);
  if (pl.over && pl.heat < .35) pl.over = false;
  if (held[bA] && pl.cd < 0 && !pl.cruise && !pl.over) {
    pl.cd = .17;
    pl.beam = .09;
    pl.heat += .062;
    sfx(fLASER);
    if (pl.heat > 1) {
      pl.over = true;
      msg(t_("MSG.OVERHEAT"), 'w');
    }
    shoot();
  }
  pl.shT -= dt;
  if (pl.shT < 0) pl.sh = mn(SHD[G.up[1]], pl.sh + dt * (5 + G.up[1] * 2));
  if (S.belt && dist3(*S.belt) < 2500)
    for (auto& k : S.belt->rocks) {
      if (k.s <= 0) continue;
      yaw(k.m, k.w * dt);
      pitch(k.m, k.w * .6 * dt);
      k.hitT -= dt;
      double d = dist3(k);
      if (d < k.s + 4) {
        hurt(mn(25, pl.v * .15));
        if (mode == mDEAD) return;
        double q = (k.s + 7) / mx(d, .1);
        pl.x = k.x + (pl.x - k.x) * q;
        pl.y = k.y + (pl.y - k.y) * q;
        pl.z = k.z + (pl.z - k.z) * q;
        pl.v *= .2;
        pl.vx *= -.3;
        pl.vy *= -.3;
        pl.vz *= -.3;
      }
    }
  for (size_t i = cans.size(); i--;) {
    Can& c = cans[i];
    c.t -= dt;
    yaw(c.m, dt);
    pitch(c.m, dt * .7);
    double d = dist3(c);
    if (d < 70) {
      double k = mn(1, dt * 3);
      c.x = lerp_(c.x, pl.x, k);
      c.y = lerp_(c.y, pl.y, k);
      c.z = lerp_(c.z, pl.z, k);
    }
    if (d < 14) {
      give(c.g, c.n);
      cans.erase(cans.begin() + i);
    } else if (c.t < 0) cans.erase(cans.begin() + i);
  }
  npcs(dt);
  if (mode == mDEAD) return;
  if (pl.cruise && !pl.jump && !tr) {
    encT -= dt;
    if (encT < 0) {
      encT = 45 + rnd() * 50;
      if (rnd() < .25 + S.st.danger * .6 && near > 2500) {
        pl.cruise = false;
        pl.v = 90;
        pl.thr = .7;
        int n = 1 + (rnd() < S.st.danger * .7 && G.kills > 2) + (G.kills > 12 && S.st.danger > .6);
        for (int i = 0; i < n; i++)
          target = spawn(rPIRATE, {pl.x + pl.m[6] * 500, pl.y + pl.m[7] * 500, pl.z + pl.m[8] * 500}, 160);
        msg(t_(n > 1 ? "MSG.AMBUSH" : "MSG.AMBUSH1", {num(n)}), 'a');
        sfx(fALARM);
        shake = 1;
      }
    }
  }
  if (pl.jump > 0) {
    pl.jump -= dt;
    if (pl.jump <= 0) {
      pl.jump = 0;
      pl.cruise = false;
      Star j = pl.jt;
      trans(tJUMP, 4.2, [j] {
        G.fuel -= jumpCost(j);
        G.cx = j.cx;
        G.cz = j.cz;
        G.jumps++;
        enter(false);
        save();
        msg(t_("MSG.SYSTEM", {S.name, t_(CLS[S.st.cls].n)}));
      });
    }
  }
}

// --- Star map
static struct {
  double x, z, et = 0;
  Star sel;
  bool has = false, sys = false;
  str err;
} mp;

// Move the menu cursor among n items.
static void menuMove(int n) {
  if (n < 1) {
    menuI = 0;
    return;
  }
  if (rep[bUP]) {
    menuI = (menuI + n - 1) % n;
    sfx(fTICK);
  }
  if (rep[bDN]) {
    menuI = (menuI + 1) % n;
    sfx(fTICK);
  }
  menuI = std::min(menuI, n - 1);
}

// Open the map on the current system or the next echo.
static void openMap() {
  back_ = mode;
  mode = mMAP;
  trimStars();
  Star h = here();
  mp.sys = false;
  mp.x = h.x;
  mp.z = h.z;
  mp.sel = h;
  mp.has = true;
  if (G.echo < 5 && G.et.ok) {
    auto e = starAt(G.et.cx, G.et.cz);
    if (e && e->seed != h.seed && sdist(*e, h) < 30) {
      mp.x = e->x;
      mp.z = e->z;
    }
  }
  menuI = 0;
  sfx(fOPEN);
}

// One step of the star map and system view.
static void upMap(double dt) {
  if (hit[bB] || hit[bSEL] || hit[bST]) {
    mode = back_;
    sfx(fOFF);
    return;
  }
  if (hit[bX]) {
    mp.sys = !mp.sys;
    menuI = 0;
    sfx(fTICK);
  }
  if (mp.sys) {
    auto a = targets(false);
    menuMove(a.size());
    if (hit[bA]) {
      target = a[menuI];
      mode = back_;
      msg(t_("MSG.TARGET", {onm(*target)}));
      sfx(fOK);
    }
    return;
  }
  double sp = dt * 20;
  mp.x += AX.lx * sp;
  mp.z -= AX.ly * sp;
  const Star* b = nullptr;
  double bd = 9;
  int ci = fl(mp.x / CELL), cj = fl(mp.z / CELL);
  for (int i = -2; i <= 2; i++)
    for (int j = -2; j <= 2; j++)
      if (auto s = starAt(ci + i, cj + j)) {
        double d = hyp(s->x - mp.x, s->z - mp.z);
        if (d < bd) {
          bd = d;
          b = s;
        }
      }
  if ((b != nullptr) != mp.has || (b && b->seed != mp.sel.seed)) {
    mp.has = b;
    if (b) mp.sel = *b;
    sfx(fTICK);
  }
  if (b && !AX.lx && !AX.ly) {
    mp.x = lerp_(mp.x, b->x, mn(1, dt * 8));
    mp.z = lerp_(mp.z, b->z, mn(1, dt * 8));
  }
  if (hit[bY] && G.et.ok && G.echo < 5) {
    auto e = starAt(G.et.cx, G.et.cz);
    mp.x = e->x;
    mp.z = e->z;
  }
  if (hit[bA] && b) {
    Star h = here(), t = *b;
    auto bad = [](const char* e) {
      mp.err = e;
      mp.et = T;
      sfx(fNO);
    };
    if (t.seed == h.seed) {
      mp.sys = true;
      menuI = 0;
    } else if (back_ != mSPACE) bad("MAP.NOTSPACE");
    else if (sdist(t, h) > RNG_[G.up[3]]) bad("MAP.TOOFAR");
    else if (jumpCost(t) > G.fuel) bad("MAP.NOFUEL");
    else {
      pl.jt = t;
      pl.jump = 4;
      mode = mSPACE;
      msg(t_("MSG.CHARGING", {t.name}), 'x');
      sfx(fCHARGE);
    }
  }
}

// --- Station
static vec<Mission> offers;

// Enter the station: pay finished contracts and offer new ones.
static void dock() {
  mode = mDOCK;
  tab = 0;
  menuI = 0;
  pl.cruise = false;
  pl.jump = 0;
  pl.sh = SHD[G.up[1]];
  for (size_t i = ships.size(); i--;)
    if (ships[i]->role == rPIRATE) {
      if (target == ships[i].get()) target = home();
      ships.erase(ships.begin() + i);
    }
  G.t++;
  Rng r(hash_(S.st.seed, G.t, 8));
  offers.clear();
  for (int i = 0; i < 4; i++) {
    const int K[] = {0, 0, 1, 2};
    Mission m;
    m.k = r.p(K);
    if (m.k == 0) {
      const Star* s = nullptr;
      for (int q = 0; q < 80 && !s; q++) {
        int a = r.i(7) - 3, b = r.i(7) - 3;
        auto c = starAt(G.cx + a, G.cz + b);
        if (c && c->eco < 4 && c->seed != S.st.seed) s = c;
      }
      if (!s) continue;
      m.q = 3 + r.i(6);
      double d = sdist(*s, here());
      m.cx = s->cx;
      m.cz = s->cz;
      m.to = s->name;
      m.rw = fl(m.q * 28 + d * 38 + r() * 120 + .5);
    } else if (m.k == 1) {
      m.q = 1 + r.i(3);
      m.rw = m.q * 260 + r.i(150);
    } else {
      m.q = 2 + r.i(4);
      m.rw = m.q * 130 + r.i(120);
    }
    offers.push_back(m);
  }
  for (size_t i = G.mis.size(); i--;) {
    Mission m = G.mis[i];
    if (m.k == 0 ? m.cx == G.cx && m.cz == G.cz : m.p >= m.q) {
      G.mis.erase(G.mis.begin() + i);
      G.cr += m.rw;
      msg(t_("MSG.JOBDONE", {num(m.rw)}), 'x');
      sfx(fWIN);
    }
  }
  save();
}
struct Row {
  str n, s;
  int c;
};

// Workshop rows: upgrades, repair, refuel. A cost of -1 means nothing to buy.
static vec<Row> shopRows() {
  vec<Row> o;
  for (int i = 0; i < 5; i++) {
    int l = G.up[i];
    auto V = [&](int q) {
      str u = UPG[i].v[q];
      return i == 3 ? u + " " + t_("UNIT.LY") : t_(u);
    };
    o.push_back({t_(UPG[i].n), V(l) + (l < 3 ? " > " + V(l + 1) : str()), l < 3 ? UPG[i].c[l + 1] : -1});
  }
  int r = ceil((100 - G.hull) * 4), f = ceil((100 - G.fuel) * 1.5);
  o.push_back({t_("SHOP.REPAIR"), num(ceil(G.hull)) + "%", r ? r : -1});
  o.push_back({t_("SHOP.REFUEL"), num(ceil(G.fuel)) + "%", f ? f : -1});
  return o;
}

// One step of the station screens.
static void upDock() {
  if (hit[bL1] || rep[bLF]) {
    tab = (tab + 2) % 3;
    menuI = 0;
    sfx(fTICK);
  }
  if (hit[bR1] || rep[bRT]) {
    tab = (tab + 1) % 3;
    menuI = 0;
    sfx(fTICK);
  }
  auto poor = [] {
    msg(t_("MSG.NOCREDITS"), 'w');
    sfx(fNO);
  };
  if (hit[bB] || hit[bST]) {
    save();
    mode = mSPACE;
    atStat();
    pl.thr = .4;
    pl.v = 40;
    pl.vx = pl.vy = pl.vz = 0;
    target = echoHere();
    if (!target) target = S.planets[0].get();
    msg(t_("MSG.BYE"));
    sfx(fOFF);
    return;
  }
  if (tab == 0) {
    menuMove(NG);
    int p = price(S.st, menuI), e = GOODS[menuI].e;
    if (rep[bA]) {
      if (e < 0) {
        msg(t_("MSG.NOTSOLD"), 'w');
        sfx(fNO);
      } else if (G.cr < p) poor();
      else if (cargoN() >= hold()) {
        msg(t_("MSG.HOLDFULL"), 'w');
        sfx(fNO);
      } else {
        G.cr -= p;
        G.cargo[menuI]++;
        sfx(fOK);
      }
    }
    if (rep[bX]) {
      if (G.cargo[menuI] > 0) {
        G.cargo[menuI]--;
        G.cr += e < 0 ? p : fl(p * .94);
        sfx(fGET);
      } else sfx(fNO);
    }
  } else if (tab == 1) {
    auto r = shopRows();
    menuMove(r.size());
    if (hit[bA]) {
      auto& o = r[menuI];
      if (o.c < 0) sfx(fNO);
      else if (G.cr < o.c) poor();
      else {
        G.cr -= o.c;
        if (menuI < 5) {
          G.up[menuI]++;
          if (menuI == 1) pl.sh = SHD[G.up[1]];
        } else if (menuI == 5) G.hull = 100;
        else G.fuel = 100;
        sfx(fWIN);
      }
    }
  } else {
    int n = offers.size() + G.mis.size();
    menuMove(n);
    if (hit[bA] && menuI < (int)offers.size()) {
      Mission m = offers[menuI];
      if (G.mis.size() >= 4) {
        msg(t_("MSG.JOBMAX"), 'w');
        sfx(fNO);
      } else if (m.k == 0 && cargoN() + m.q > hold()) {
        msg(t_("MSG.NOROOM"), 'w');
        sfx(fNO);
      } else {
        G.mis.push_back(m);
        offers.erase(offers.begin() + menuI);
        sfx(fOK);
      }
    }
  }
}

// --- Planet surface
struct Animal {
  const Species* t;
  double x, z, y = 0, a = 0, w = 0, ph = 0, fear = 0, alt = 0, cd = 0, ta = 0, sp = 0;
  bool st = false;
};
enum PK { pECHO, pWRECK, pMONO, pBEAC };
static const char* PKN[] = {"POI.ECHO", "POI.WRECK", "POI.MONOLITH", "POI.BEACON"};

// Point of interest on the surface.
struct Poi {
  int i;
  PK k;
  double x, z, y;
  bool done;
};

// What the pilot is looking at.
struct Look {
  const Species* t = nullptr;
  Animal* an = nullptr;
  double x, y, z;
  int i = 0, j = 0;
};

// The parked ship.
struct Landed {
  double x, y, z, a;
  Mat m;
};
static struct {
  Planet* p = nullptr;
  vec<Species> flora, fauna;
  vec<std::unique_ptr<Animal>> an;
  vec<Poi> pois;
  Landed ship;
  bool hasShip = false;
  double vy = 0, a = 0, pi = 0, scan = 0, mine = 0, walk = 0, lt = 0, alt = 0;
  bool beam = false;
  Look look;
} sf;
static void clearSurf() {
  sf.p = nullptr;
  hP = nullptr;
  sf.an.clear();
  sf.look = Look();
  sf.hasShip = false;
}

// Prepare a planet surface and start flying over it.
static void enterSurf(Planet* p) {
  hP = p;
  sf.p = p;
  HC.clear();
  HC2.clear();
  sf.look = Look();
  sf.an.clear();
  sf.flora = genFlora(*p);
  sf.fauna = genFauna(*p);
  taken.clear();
  Rng r(p->seed ^ 0xb0);
  bool e = echoHere() == p;
  auto& ds = G.pois[p->seed];
  sf.pois.clear();
  for (int i = 0; i < 6; i++) {
    double a = i == 0 ? r.r(-.4, .4) : r() * TAU, d = i == 0 ? 420 : r.r(260, 1100), x = sin(a) * d,
           z = cos(a) * d;
    const PK K[] = {pWRECK, pWRECK, pMONO, pBEAC};
    PK k = i == 0 && e ? pECHO : r.p(K);
    sf.pois.push_back({k == pECHO ? 99 : i, k, x, z, mx(ground(x, z), 0),
                       k != pECHO && std::find(ds.begin(), ds.end(), i) != ds.end()});
  }
  target = nullptr;
  clearShips();
  pl.x = 0;
  pl.z = -60;
  pl.y = height(0, -60) + 130;
  yawM(pl.m, 0, -.12);
  pl.v = 60;
  pl.thr = .45;
  pl.cruise = false;
  for (auto& q : parts) q.l = 0;
  sf.hasShip = false;
  mode = mSURF;
  msg(t_("MSG.PLANET", {p->name, t_(PT[p->type].n)}));
  if (e) msg(t_("MSG.ECHONEAR"), 'x');
  else msg(t_("MSG.LANDHINT", {lab(bX)}));
}

// Go back to space, facing the target.
static void leave() {
  Planet* p = sf.p;
  Obj* e = echoHere();
  target = e && e != p ? e : S.station ? (Obj*)S.station.get() : &S;
  double q = p->R * 1.42, x = target->x - p->x, z = target->z - p->z, l = hyp(x, z);
  if (l == 0) l = 1;
  x /= l;
  z /= l;
  l = hyp(x, .25, z);
  pl.x = p->x + x / l * q;
  pl.y = p->y + .25 / l * q;
  pl.z = p->z + z / l * q;
  lookM(pl.m, x, .2, z);
  pl.v = 90;
  pl.vx = pl.vy = pl.vz = 0;
  mode = mSPACE;
  clearSurf();
  save();
  msg(t_("MSG.ORBIT", {p->name}));
}

// Damage the suit.
static void suit(double d, bool q = false) {
  G.suit -= d;
  pl.hurt = 1;
  if (!q) sfx(fHURT);
  if (G.suit <= 0) die(t_("DEAD.SUIT"));
}

// Spawn, move and remove animals.
static void fauna(double dt) {
  Planet& p = *sf.p;
  if (sf.fauna.empty()) return;
  bool foot = mode == mFOOT;
  double w = PT[p.type].water;
  if (sf.an.size() < 8 && rnd() < dt * 2 * PT[p.type].fauna) {
    double a = rnd() * TAU, d = foot ? 50 + rnd() * 80 : 140 + rnd() * 90, x = pl.x + sin(a) * d,
           z = pl.z + cos(a) * d;
    const Species* t = &sf.fauna[fl(rnd() * 3)];
    if (ground(x, z) > w + .3 || t->wing) {
      auto u = std::make_unique<Animal>();
      u->t = t;
      u->x = x;
      u->z = z;
      u->a = u->ta = rnd() * TAU;
      u->ph = rnd() * 9;
      u->alt = t->wing ? 9 + rnd() * 14 : 0;
      sf.an.push_back(std::move(u));
    }
  }
  for (size_t i = sf.an.size(); i--;) {
    Animal& a = *sf.an[i];
    const Species& t = *a.t;
    double dx = pl.x - a.x, dz = pl.z - a.z, d = hyp(dx, dz);
    if (d > 280) {
      if (sf.look.an == &a) sf.look = Look();
      sf.an.erase(sf.an.begin() + i);
      continue;
    }
    a.ph += dt;
    a.w -= dt;
    a.fear -= dt;
    a.cd -= dt;
    double sp = t.spd * .35;
    if (a.w < 0) {
      a.w = 2 + rnd() * 4;
      a.ta = a.a + (rnd() - .5) * 2.4;
      a.st = rnd() < .35 && !t.wing;
    }
    if (foot) {
      double to = atan2(dx, dz);
      if (a.fear > 0 || (t.mood == "MOOD.SHY" && d < 22)) {
        a.ta = to + PI;
        sp = t.spd * 1.6;
        a.st = false;
      } else if (t.mood == "MOOD.CURIOUS" && d < 60 && d > 9) {
        a.ta = to;
        a.st = false;
      } else if (t.mood == "MOOD.HOSTILE" && d < 48) {
        a.ta = to;
        sp = t.spd * 1.15;
        a.st = false;
        if (d < 5 && a.cd < 0 && fabs(a.y - pl.y) < 8) {
          a.cd = 1.3;
          msg(t_("MSG.ATTACK", {t.name, lab(bA)}), 'a');
          suit(9);
          if (mode == mDEAD) return;
        }
      } else if (d < 7) a.st = true;
    }
    double da = fmod(fmod(a.ta - a.a + PI, TAU) + TAU, TAU) - PI;
    a.a += clampd(da, -2.4 * dt, 2.4 * dt);
    if (a.st) sp = 0;
    a.sp = sp;
    double nx = a.x + sin(a.a) * sp * dt, n_ = a.z + cos(a.a) * sp * dt;
    if (!t.wing && ground(nx, n_) <= w + .2) a.ta = a.a + PI;
    else {
      a.x = nx;
      a.z = n_;
    }
    a.y = ground(a.x, a.z) + a.alt + (t.wing ? sin(a.ph * .7) * 2 : 0);
  }
}

// Park the ship and step out.
static void land() {
  double x = pl.x, z = pl.z, a = atan2(pl.m[6], pl.m[8]);
  sf.ship = {x, ground(x, z) + 2.2, z, a, Mat()};
  sf.hasShip = true;
  yawM(sf.ship.m, a);
  sf.a = a;
  sf.pi = 0;
  pl.x = x + cos(a) * 13 + sin(a) * 4;
  pl.z = z - sin(a) * 13 + cos(a) * 4;
  pl.y = ground(pl.x, pl.z) + 2.3;
  sf.vy = 0;
  mode = mFOOT;
  sf.look = Look();
  pl.act = "";
  save();
  sfx(fOFF);
  msg(t_(PT[sf.p->type].hz > .7 ? "MSG.AIRBAD" : "MSG.AIROK"), 'w');
  if (!G.tut) {
    G.tut = 1;
    say(t_("STORY.FOOT.T"), t_("STORY.FOOT", {lab(bX), lab(bA), lab(bB)}));
  }
}

// One step of flight over a planet.
static void upSurf(double dt) {
  bool boost = fly(dt, true);
  double w = 8 + pl.thr * 85 + (boost ? 110 : 0);
  pl.v = lerp_(pl.v, w, mn(1, dt * 1.6));
  if (hit[bSEL]) return openMap();
  pl.x += pl.m[6] * pl.v * dt;
  pl.z += pl.m[8] * pl.v * dt;
  pl.y += pl.m[7] * pl.v * dt;
  double g = ground(pl.x, pl.z) + 4, alt = pl.y - g;
  sf.alt = alt;
  if (alt < 0) {
    if (pl.m[7] < -.35 && pl.v > 70) {
      hurt(14);
      if (mode == mDEAD) return;
      msg(t_("MSG.IMPACT"), 'a');
    }
    pl.y = g;
    if (pl.m[7] < 0) pitch(pl.m, mn(1.2, -pl.m[7] * 3 + .3) * dt * 3);
  } else if (alt < 14 && pl.m[7] < 0) pitch(pl.m, -pl.m[7] * dt * 2);
  pl.shT -= dt;
  if (pl.shT < 0) pl.sh = mn(SHD[G.up[1]], pl.sh + dt * 6);
  if (pl.y > 430 && !tr) return trans(tEXIT, 2, leave);
  pl.act = alt < 45 ? t_("ACT.LAND") : str();
  if (hit[bX]) {
    if (alt < 45 && !tr) {
      if (ground(pl.x, pl.z) <= PT[sf.p->type].water + .4) msg(t_("MSG.LIQUID"), 'w');
      else trans(tLAND, 1.5, land);
    } else msg(t_("MSG.TOOHIGH"), 'w');
  }
  fauna(dt);
}

// True if a species is already in the codex.
static bool isKnown(const Species& t) {
  for (auto& d : G.disc)
    if (d.n == t.name) return true;
  return false;
}

// Add a species to the codex and pay for it.
static void discover(const Species& t) {
  Planet& p = *sf.p;
  Disc d;
  d.n = t.name;
  d.k = t.kind;
  d.p = p.name;
  d.s = p.seed;
  d.ty = p.type;
  d.i = t.n;
  d.v = t.val;
  d.c1 = p.col;
  d.c2 = p.col2;
  G.disc.push_back(d);
  G.cr += t.val;
  msg(t_("MSG.NEWSPECIES", {t.name, num(t.val)}), 'x');
  sfx(fWIN);
  for (auto& m : G.mis)
    if (m.k == 2 && m.p < m.q) m.p++;
}

// Search a wreck, touch a monolith, listen to an echo.
static void usePoi(Poi& o) {
  Planet& p = *sf.p;
  Rng r(hash_(p.seed, o.i, 4));
  o.done = true;
  G.pois[p.seed].push_back(o.i);
  sfx(fWIN);
  if (o.k == pECHO) {
    str s = t_("STORY.ECHO" + num(++G.echo));
    if (G.echo < 5) {
      G.et = nextEcho(G.cx, G.cz, G.echo);
      double d = sdist(*starAt(G.et.cx, G.et.cz), here());
      G.cr += 500;
      s += "\n" + t_("STORY.NEXT", {G.et.name, fix1(d)});
    } else {
      G.cr += 10000;
      s += "\n" + t_("STORY.END");
    }
    say(t_("STORY.ECHO.T", {num(G.echo)}), s);
  } else if (o.k == pMONO) {
    G.fuel = mn(100, G.fuel + 35);
    say(t_("POI.MONOLITH"), t_("STORY.MONOLITH"));
  } else {
    int c = 150 + r.i(350);
    G.cr += c;
    str s = t_("STORY.LORE" + num(1 + r.i(5)));
    s += "\n+" + num(c) + " CR.";
    if (o.k == pWRECK && r() < .6 && cargoN() < hold()) {
      const int K[] = {7, 9, 6, 4};
      int g = r.p(K);
      G.cargo[g]++;
      s += " +1 " + t_(GOODS[g].n) + ".";
    }
    say(t_(PKN[o.k]), s);
  }
  save();
}

// Find the animal or plant in front of the pilot.
static void pick() {
  Look b;
  double bs = 0;
  const Mat& f = pl.m;
  auto tst = [&](double x, double y, double z, double r) -> bool {
    double dx = x - pl.x, dy = y - pl.y, dz = z - pl.z, d = hyp(dx, dy, dz);
    if (d > 42 || d < .5) return false;
    double c = (dx * f[6] + dy * f[7] + dz * f[8]) / d, m = c - .93 + mn(.06, r / d * .1);
    if (m > bs) {
      bs = m;
      return true;
    }
    return false;
  };
  for (auto& u : sf.an) {
    Animal& a = *u;
    if (tst(a.x, a.y + a.t->s * .8, a.z, a.t->s)) {
      b = Look();
      b.t = a.t;
      b.an = &a;
      b.x = a.x;
      b.y = a.y;
      b.z = a.z;
    }
  }
  int ci = fl(pl.x / CS), cj = fl(pl.z / CS);
  for (int i = -3; i <= 3; i++)
    for (int j = -3; j <= 3; j++)
      if (plantAt(ci + i, cj + j) && tst(pk.x, pk.y + 2.2, pk.z, 2)) {
        b = Look();
        b.t = &sf.flora[pk.sp];
        b.x = pk.x;
        b.y = pk.y;
        b.z = pk.z;
        b.i = pk.i;
        b.j = pk.j;
      }
  if (!b.t || !sf.look.t || b.i != sf.look.i || b.j != sf.look.j || b.an != sf.look.an) sf.mine = 0;
  sf.look = b;
}

// One step on foot.
static void upFoot(double dt) {
  double mvx = kbd ? AX.rx : AX.lx, mz = kbd ? AX.ry : AX.ly, lx = kbd ? AX.lx : AX.rx,
         ly = (kbd ? AX.ly : AX.ry) * (opt.inv ? -1 : 1);
  sf.a += lx * 2.1 * dt;
  sf.pi = clampd(sf.pi + ly * 1.4 * dt, -1.2, 1.2);
  if (hit[bSEL]) return openMap();
  double sp = 11 * (held[bR2] ? 1.7 : 1), s = sin(sf.a), c = cos(sf.a), l = mx(1, hyp(mvx, mz)),
         wx = (s * mz + c * mvx) / l * sp * dt, wz = (c * mz - s * mvx) / l * sp * dt,
         g1 = ground(pl.x + wx, pl.z + wz);
  if (g1 - (pl.y - 2.3) < (opt.vox ? 4.3 : hyp(wx, wz) * 2.2 + .4)) {
    pl.x += wx;
    pl.z += wz;
  }
  double gy = ground(pl.x, pl.z) + 2.3;
  if (opt.vox) {
    static double sy = 0;
    if (pl.y < gy && sf.vy <= 0 && gy - pl.y < 4.5) {
      pl.y = mn(gy, pl.y + dt * 22);
      sf.vy = 0;
      gy = pl.y;
    }
    (void)sy;
  }
  bool air = pl.y > gy + (opt.vox ? 2.2 : .15);
  if (!air && hyp(mvx, mz) > .2) {
    double o = sf.walk;
    sf.walk += dt * sp * .55;
    if (floor(o) != floor(sf.walk)) sfx(fSTEP);
  }
  if (held[bB] && pl.cap > .02) {
    sf.vy = mn(9, sf.vy + 30 * dt);
    pl.cap -= dt * .4;
  } else {
    sf.vy -= 16 * dt;
    pl.cap = mn(1, pl.cap + dt * (air ? .05 : .45));
  }
  pl.y += sf.vy * dt;
  if (pl.y < gy) {
    if (sf.vy < -17) {
      msg(t_("MSG.FALL"), 'a');
      suit(-sf.vy * 1.2);
      if (mode == mDEAD) return;
    }
    pl.y = gy;
    sf.vy = mx(0, sf.vy);
  }
  yawM(pl.m, sf.a, sf.pi);
  const double SU[] = {1, .7, .45, .25};
  double hz = .35 + PT[sf.p->type].hz * SU[G.up[4]] * .8, sd = hyp(sf.ship.x - pl.x, sf.ship.z - pl.z);
  if (sd < 18) {
    G.o2 = mn(100, G.o2 + dt * 40);
    G.suit = mn(100, G.suit + dt * 20);
  } else G.o2 = mx(0, G.o2 - hz * dt);
  if (G.o2 <= 0) {
    suit(dt * 7, true);
    if (mode == mDEAD) return;
  } else if (G.o2 < 25) msg(t_("MSG.O2LOW"), 'a');
  sf.lt -= dt;
  if (sf.lt < 0) {
    sf.lt = .12;
    pick();
  }
  pl.act = "";
  Poi* poi = nullptr;
  for (auto& p : sf.pois)
    if (!p.done && hyp(p.x - pl.x, p.z - pl.z) < mn(16, sd + 2)) poi = &p;
  if (poi) {
    pl.act = poi->k == pECHO ? t_("ACT.LISTEN") : t_("ACT.SEARCH", {t_(PKN[poi->k])});
    if (hit[bX]) return usePoi(*poi);
  } else if (sd < 17 && !(sf.look.t && sf.look.an)) {
    pl.act = t_("ACT.BOARD");
    if (hit[bX])
      return trans(tBOARD, .9, [] {
        mode = mSURF;
        pl.x = sf.ship.x;
        pl.z = sf.ship.z;
        pl.y = sf.ship.y + 14;
        yawM(pl.m, sf.ship.a, .15);
        pl.v = 20;
        pl.thr = .3;
        sf.hasShip = false;
        sf.look = Look();
        save();
        sfx(fCRUISE);
      });
  } else if (sf.look.t) {
    bool kn = isKnown(*sf.look.t);
    pl.act = kn ? str() : t_("ACT.SCAN");
    if (!kn && held[bX]) {
      sf.scan += dt;
      if (sf.scan > .9) {
        discover(*sf.look.t);
        sf.scan = 0;
      } else if (hit[bX]) sfx(fSCAN);
    } else sf.scan = 0;
  } else sf.scan = 0;
  sf.beam = false;
  if (held[bA]) {
    sf.beam = true;
    if (!hot) {
      hot = 1;
      sfx(fMINE);
    }
    Look& k = sf.look;
    if (k.t) {
      if (k.an) {
        k.an->fear = 5;
        sf.mine = 0;
      } else {
        sf.mine += dt;
        if (sf.mine > .75) {
          sf.mine = 0;
          taken.insert(pkey(k.i, k.j));
          rebuildAt(k.x, k.z);
          boom(k.x, k.y + 2, k.z, k.t->col, 20, 7);
          give(k.t->kind == sMINERAL ? (rnd() < .4 ? 5 : 3) : 2, 1);
          sf.look = Look();
          sf.lt = 0;
        }
      }
    }
  } else {
    sf.mine = 0;
    hot = 0;
  }
  fauna(dt);
}

// --- Menus
struct Opt {
  str n, v;
};

// Settings rows with their current values. Keep the order in sync with upOpts().
static vec<Opt> OPTS() {
  auto o = [](int b) { return t_(b ? "VAL.YES" : "VAL.NO"); };
  const char* N[] = {"VAL.GREEN", "VAL.AMBER", "VAL.CYAN"};
  return {{t_("OPT.LANG"), langs[lg].name},
          {t_("OPT.STYLE"), t_(opt.vox ? "VAL.VOXEL" : "VAL.NEON")},
          {t_("OPT.PHOSPHOR"), t_(N[opt.pal])},
          {t_("OPT.GLOW"), o(opt.glow)},
          {t_("OPT.CRT"), o(opt.crt)},
          {t_("OPT.SOUND"), o(opt.snd)},
          {t_("OPT.INVERT"), o(opt.inv)},
          {t_("OPT.PERF"), o(opt.perf)},
          {t_("OPT.BUTTONS"), ">"}};
}
static void saveLang() {
  if (FILE* f = fopen((confDir + "language.txt").c_str(), "w")) {
    fprintf(f, "%s\n", langs[lg].code.c_str());
    fclose(f);
  }
}

// Load the languages and the saved choice, or guess from the system on first start.
static void initLang() {
  loadLangs();
  lg = 0;
  langAsk = true;
  char b[40] = "";
  if (FILE* f = fopen((confDir + "language.txt").c_str(), "r")) {
    if (fscanf(f, "%39s", b) == 1) {
      int i = langIdx(b);
      if (i >= 0) {
        lg = i;
        langAsk = false;
      }
    }
    fclose(f);
  }
  if (langAsk)
    for (const char* v : {"LC_ALL", "LANG"})
      if (const char* e = getenv(v)) {
        int i = strlen(e) > 1 ? langIdx(str(e).substr(0, 2)) : -1;
        if (i >= 0) {
          lg = i;
          break;
        }
      }
}

// One step of the settings menu.
static void upOpts() {
  menuMove(9);
  if (hit[bA] || (menuI < 8 && (rep[bLF] || rep[bRT]))) {
    int L_ = langs.size();
    switch (menuI) {
      case 0:
        lg = (lg + (rep[bLF] && !hit[bA] ? L_ - 1 : 1)) % L_;
        saveLang();
        break;
      case 1:
        opt.vox ^= 1;
        setPal();
        break;
      case 2:
        opt.pal = (opt.pal + 1) % 3;
        setPal();
        break;
      case 3: opt.glow ^= 1; break;
      case 4: opt.crt ^= 1; break;
      case 5:
        opt.snd ^= 1;
        setVol();
        break;
      case 6: opt.inv ^= 1; break;
      case 7: opt.perf ^= 1; break;
      case 8: wantCal = true;
    }
    saveOpt();
    sfx(fOK);
  }
}
static vec<str> MENU() {
  return {t_("PAUSE.RESUME"), t_("PAUSE.LOG"), t_("PAUSE.CODEX", {num(G.disc.size())}), t_("MENU.SETTINGS"),
          t_("PAUSE.TOTITLE")};
}

// One step of the pause menu.
static void upPause() {
  if (hit[bST]) {
    mode = back_;
    return;
  }
  if (hit[bB]) {
    if (mtab) {
      menuI = mtab;
      mtab = 0;
    } else mode = back_;
    sfx(fOFF);
    return;
  }
  if (mtab == 0) {
    menuMove(5);
    if (hit[bA]) {
      sfx(fOK);
      if (menuI == 0) mode = back_;
      else if (menuI == 4) {
        save();
        checkSave();
        mode = mTITLE;
        tt = 0;
        menuI = 0;
        mtab = 0;
        clearSurf();
      } else {
        mtab = menuI;
        menuI = 0;
      }
    }
  } else if (mtab == 2) menuMove(std::max<int>(1, G.disc.size()));
  else if (mtab == 3) upOpts();
}
enum { iCONT, iNEW, iSTYLE, iSET, iQUIT };

// Title menu entries.
static vec<int> TM() {
  vec<int> v;
  if (hasSave) v.push_back(iCONT);
  for (int i : {iNEW, iSTYLE, iSET, iQUIT}) v.push_back(i);
  return v;
}

// Label of a title menu entry.
static str tmTxt(int i) {
  switch (i) {
    case iCONT: return t_("MENU.CONTINUE");
    case iNEW: return t_(conf ? "MENU.ERASE" : "MENU.NEW");
    case iSTYLE: return t_("MENU.STYLE", {t_(opt.vox ? "VAL.VOXEL" : "VAL.NEON")});
    case iSET: return t_("MENU.SETTINGS");
  }
  return t_("MENU.QUIT");
}

// One step of the title screen and first-start language choice.
static void upTitle(double dt) {
  tt += dt;
  if (langAsk && mtab != 4) {
    mtab = 4;
    menuI = lg;
    tt = mx(tt, 3.2);
  }
  if (mtab == 4) {
    menuMove(langs.size());
    if (menuI != lg) lg = menuI;
    if (hit[bA] || hit[bST]) {
      langAsk = false;
      saveLang();
      mtab = 0;
      menuI = 0;
      sfx(fOK);
    }
    return;
  }
  if (mtab == 3) {
    if (hit[bB] || hit[bST]) {
      mtab = 0;
      menuI = 0;
    } else upOpts();
    return;
  }
  auto m = TM();
  if (tt < 3.2) {
    if (hit[bA] || hit[bST]) tt = 3.2;
    return;
  }
  menuMove(m.size());
  if (rep[bUP] || rep[bDN]) conf = false;
  if (hit[bA] || hit[bST]) {
    sfx(fOK);
    switch (m[menuI]) {
      case iCONT: {
        Game g;
        if (loadSave(g)) {
          G = g;
          started = true;
          enter(true);
          msg(t_("MSG.RESUMED", {S.name}));
        } else checkSave();
        break;
      }
      case iSET:
        mtab = 3;
        menuI = 0;
        break;
      case iQUIT: quitReq = true; break;
      case iSTYLE:
        opt.vox ^= 1;
        setPal();
        saveOpt();
        break;
      default:
        if (hasSave && !conf) {
          conf = true;
          return;
        }
        newGame();
        conf = false;
    }
  }
}

// Advance the whole game by dt seconds.
static void update(double dt) {
  T += dt;
  shake = mx(0, shake - dt * 2);
  pl.hurt = mx(0, pl.hurt - dt * 2);
  while (msgs.size() && T - msgs[0].at > 6) msgs.erase(msgs.begin());
  for (auto& p : parts)
    if (p.l > 0) {
      p.l -= dt;
      p.x += p.vx * dt;
      p.y += p.vy * dt;
      p.z += p.vz * dt;
    }

  // Autosave: PortMaster's Select+Start hotkey kills the process without warning.
  static double lastSave = 0;
  if (mode == mTITLE || mode == mDEAD) lastSave = T;
  else if (T - lastSave > 45 && !tr) {
    lastSave = T;
    save();
  }
  if (mode == mTITLE) return upTitle(dt);
  if (mode == mDEAD) {
    hot += dt;
    if (hot > 2 && (hit[bA] || hit[bST])) revive();
    return;
  }
  if (dlg) {
    dlg->t += dt;
    double n = 0;
    for (auto& s : dlg->l) n += s.size();
    if (hit[bA] || hit[bX] || hit[bST] || hit[bB]) {
      if (dlg->t * 55 < n) dlg->t = n;
      else dlg.reset();
      sfx(fTICK);
    }
    return;
  }
  if (tr) {
    tr->t += dt;
    if (!tr->done && tr->t > tr->dur * .6) {
      tr->done = true;
      auto f = tr->fn;
      f();
      if (mode == mDEAD) return;
    }
    if (tr && tr->t > tr->dur) tr.reset();
    if (tr && !tr->done) {
      if (tr->k == tLAND) pl.y = mx(ground(pl.x, pl.z) + 4, pl.y - dt * 26);
      if (tr->k == tEXIT) pl.y += dt * 90;
    }
    return;
  }
  if (hit[bST] && mode != mDOCK && mode != mMAP && mode != mPAUSE) {
    back_ = mode;
    mode = mPAUSE;
    mtab = 0;
    menuI = 0;
    sfx(fOPEN);
    save();
    return;
  }
  switch (mode) {
    case mSPACE: upSpace(dt); break;
    case mSURF: upSurf(dt); break;
    case mFOOT: upFoot(dt); break;
    case mDOCK: upDock(); break;
    case mMAP: upMap(dt); break;
    case mPAUSE: upPause(); break;
    default:;
  }
}
