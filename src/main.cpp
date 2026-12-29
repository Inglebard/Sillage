// Sillage - main.cpp
// Platform layer: window, raw joystick, button setup wizard, sound synthesis and main loop.
// This is the only file that would need rewriting for a system without SDL2.
#ifndef SILLAGE_VERSION
#define SILLAGE_VERSION "dev"
#endif
#include "draw.h"
#undef S
#include <csignal>
#include <sys/stat.h>
// --- Sound: everything is synthesised live, there are no audio files
struct Voice {
  int on = 0, ty;
  double ph, f0, f1, t, d, w;
  f32 v, lp;
};
static Voice vo[40];
static SDL_AudioDeviceID ad = 0;
static double SR = 44100;
static f32 vol_ = .55f, engV = 0, engF = 38, engC = 90, engVt = 0, engFt = 38, engCt = 90;
static double engP = 0;
static f32 engL = 0;
static u32 nsd = 77;
static double scale_[6] = {110, 131, 147, 165, 196, 220}, noteT = 0;
enum { wSIN, wSQ, wSAW, wTRI, wNOI };

// SDL audio callback: engine hum plus all voices, softly limited.
static void SDLCALL audioCb(void*, Uint8* out, int len) {
  int16_t* o = (int16_t*)out;
  int n = len / 4;
  static f32 mix[4096];
  if (n > 4096) n = 4096;
  memset(out, 0, len);
  const f32 iS = 1 / SR;
  for (int i = 0; i < n; i++) {
    engV += (engVt - engV) * .0002f;
    engF += (engFt - engF) * .0002f;
    engC += (engCt - engC) * .0002f;
    engP += engF * iS;
    if (engP >= 1) engP -= 1;
    f32 s = engP * 2 - 1;
    engL += (s - engL) * std::min(1.f, engC * 6.283f * iS);
    mix[i] = engL * engV;
  }
  for (auto& v : vo)
    if (v.on) {  // envelope and pitch slide are updated every 32 samples
      int i = 0;
      while (i < n) {
        int m = std::min(32, n - i);
        if (v.w > 0) {
          v.w -= m * iS;
          i += m;
          continue;
        }
        double u = v.t / v.d;
        if (u >= 1) {
          v.on = 0;
          break;
        }
        f32 g = v.v * powf(.0008f / v.v, u), f = v.f0 * pow(v.f1 / v.f0, u);
        for (int k = 0; k < m; k++) {
          f32 s;
          if (v.ty == wNOI) {
            nsd = nsd * 1664525u + 1013904223u;
            f32 q = (int32_t)nsd / 2147483648.f;
            v.lp += (q - v.lp) * std::min(1.f, f * 6.283f * iS);
            s = v.lp;
          } else {
            v.ph += f * iS;
            if (v.ph >= 1) v.ph -= 1;
            f32 p = v.ph;
            s = v.ty == wSIN   ? sinf(p * 6.2831853f)
                : v.ty == wSQ  ? (p < .5f ? 1 : -1)
                : v.ty == wSAW ? p * 2 - 1
                               : fabsf(p * 4 - 2) - 1;
          }
          mix[i + k] += s * g;
        }
        v.t += m * iS;
        i += m;
      }
    }
  for (int i = 0; i < n; i++) {
    f32 s = mix[i] * vol_ * 1.5f;
    s = s / (1 + fabsf(s) * .4f);
    int q = s * 28000;
    q = q > 32767 ? 32767 : q < -32768 ? -32768 : q;
    o[i * 2] = o[i * 2 + 1] = q;
  }
}

// Play a tone from f to g hertz for d seconds, after w seconds.
static void tone(double f, double g, double d, int ty = wSQ, double v = .08, double w = 0) {
  if (!ad) return;
  SDL_LockAudioDevice(ad);
  Voice* b = nullptr;
  for (auto& q : vo)
    if (!q.on) {
      b = &q;
      break;
    }
  if (!b) {
    b = vo;
    for (auto& q : vo)
      if (q.t / q.d > b->t / b->d) b = &q;
  }
  *b = Voice{1, ty, 0, f, mx(20, g), 0, d, w, (f32)v, 0};
  SDL_UnlockAudioDevice(ad);
}

// Play a sound effect.
static void sfx(Sfx s) {
  static double last[20];
  static bool in = false;
  if (!in) {
    in = true;
    for (double& l : last) l = -9;
  }
  if (T - last[s] < .03 && T >= last[s]) return;
  last[s] = T;
  switch (s) {
    case fTICK: tone(1300, 1200, .03, wSQ, .025); break;
    case fOK:
      tone(660, 660, .06);
      tone(990, 990, .09, wSQ, .07, .06);
      break;
    case fNO: tone(180, 120, .18); break;
    case fOPEN: tone(400, 900, .09, wSQ, .05); break;
    case fOFF: tone(700, 220, .2, wTRI, .12); break;
    case fGET: tone(880, 1320, .08, wTRI, .12); break;
    case fWIN: {
      const int n[] = {523, 659, 784, 1046};
      for (int i = 0; i < 4; i++) tone(n[i], n[i], .13, wSQ, .055, i * .07);
      break;
    }
    case fLASER: tone(1500, 260, .1, wSAW, .05); break;
    case fELASER: tone(700, 160, .16, wSAW, .05); break;
    case fHURT:
      tone(900, 60, .25, wNOI, .35);
      tone(140, 60, .2);
      break;
    case fBOOM:
      tone(1600, 60, 1.1, wNOI, .7);
      tone(110, 28, .8, wSIN, .35);
      break;
    case fALARM:
      for (int i = 0; i < 3; i++) tone(620, 420, .18, wSQ, .08, i * .22);
      break;
    case fCRUISE: tone(90, 520, 1.1, wSAW, .06); break;
    case fCHARGE: tone(60, 900, 4, wSAW, .05); break;
    case fSCAN: tone(1000, 2000, .8, wSIN, .06); break;
    case fMINE: tone(240, 300, .6, wSAW, .04); break;
    case fSTEP: tone(700, 60, .06, wNOI, .09);
  }
}

// Pick the musical scale of a star system.
static void seedAudio(u32 s) {
  Rng r(s);
  const double B[] = {49, 55, 61.7, 65.4}, K[] = {1, 1.2, 1.335, 1.5, 1.78, 2};
  double b = r.p(B);
  for (int i = 0; i < 6; i++) scale_[i] = b * K[i] * 2;
}
// Apply the sound setting.
static void setVol() { vol_ = opt.snd ? .55f : 0; }

// Engine hum and slow background notes.
static void amb() {
  if (!ad) return;
  bool f = mode == mSPACE || mode == mSURF;
  double v = pl.cruise ? 1 : clampd(pl.v / 320, 0, 1);
  engVt = f && !dlg ? .035 + v * .05 : 0;
  engFt = 38 + v * 50;
  engCt = 90 + v * 420;
  if (T > noteT || noteT - T > 9) {
    noteT = T + 1.6 + rnd() * 3;
    double n = scale_[fl(rnd() * 6)] * (rnd() < .3 ? 2 : 1);
    tone(n, n * .998, 4.5, wSIN, .07);
    tone(n * 1.004, n, 4, wTRI, .025);
  }
}

// --- Raw joystick: each command is bound to a button, an axis or a hat
struct Bind {
  char t = 0;
  int i = 0, d = 1;
};
enum { aLX = NB, aLY, aRX, aRY, NC };
static Bind bn[NC];
static SDL_Joystick* js = nullptr;
static f32 rest_[16];
static const char* CN[] = {"CAL.LX", "CAL.LY", "CAL.RX", "CAL.RY"};

// Raw axis value in -1..1.
static f32 axis(int i) {
  return js && i < SDL_JoystickNumAxes(js) ? SDL_JoystickGetAxis(js, i) / 32767.f : 0;
}

// Current value of a binding. Triggers resting at -1 are rescaled to 0..1.
static f32 rd(const Bind& b) {
  if (!js || !b.t) return 0;
  if (b.t == 'b') return SDL_JoystickGetButton(js, b.i);
  if (b.t == 'h') return SDL_JoystickGetHat(js, b.i) & b.d ? 1 : 0;
  f32 r = b.i < 16 ? rest_[b.i] : 0, v = axis(b.i);
  if (r < -.7f || r > .7f) return fabsf(v - r) / 2;
  return v * b.d;
}
static str padFile() { return confDir + "gamepad.txt"; }

// Save, load and default bindings.
static void savePad() {
  if (FILE* f = fopen(padFile().c_str(), "w")) {
    for (auto& b : bn) fprintf(f, "%c %d %d\n", b.t ? b.t : '-', b.i, b.d);
    fclose(f);
  }
}
static bool loadPad() {
  FILE* f = fopen(padFile().c_str(), "r");
  if (!f) return false;
  bool ok = true;
  for (auto& b : bn) {
    char c;
    if (fscanf(f, " %c %d %d", &c, &b.i, &b.d) != 3 || b.i < 0) {
      ok = false;
      break;
    }
    b.t = c == '-' ? 0 : c;
  }
  fclose(f);
  return ok;
}

// Bindings from SDL's gamepad database, or a common layout.
static void defPad() {
  for (auto& b : bn) b = Bind();
  char* m = js ? SDL_GameControllerMappingForDeviceIndex(0) : nullptr;
  static const char* K[NC] = {
      "a",      "b",     "x",    "y",      "leftshoulder", "rightshoulder", "lefttrigger", "righttrigger",
      "back",   "start", "dpup", "dpdown", "dpleft",       "dpright",       "leftx",       "lefty",
      "rightx", "righty"};
  if (m) {
    str s = m;
    SDL_free(m);
    size_t p = 0;
    while (p < s.size()) {
      size_t e = s.find(',', p);
      if (e == str::npos) e = s.size();
      str q = s.substr(p, e - p);
      p = e + 1;
      size_t c = q.find(':');
      if (c == str::npos) continue;
      str k = q.substr(0, c), v = q.substr(c + 1);
      for (int i = 0; i < NC; i++)
        if (k == K[i] && v.size() > 1) {
          int d = 1;
          if (v[0] == '-') {
            d = -1;
            v = v.substr(1);
          } else if (v[0] == '+') v = v.substr(1);
          bn[i].t = v[0];
          bn[i].i = atoi(v.c_str() + 1);
          bn[i].d = d;
          if (v[0] == 'h') {
            size_t o = v.find('.');
            bn[i].d = o == str::npos ? 1 : atoi(v.c_str() + o + 1);
          }
          if (i == aLY || i == aRY) bn[i].d = -1;
        }
    }
  }
  if (!bn[bA].t || !bn[bB].t || !bn[bUP].t || !bn[bDN].t) {
    for (auto& b : bn) b = Bind();
    for (int i = 0; i < 10; i++) bn[i] = {'b', i, 1};
    const int hd[] = {1, 4, 8, 2};
    for (int i = 0; i < 4; i++) bn[bUP + i] = {'h', 0, hd[i]};
    int ax = js ? SDL_JoystickNumAxes(js) : 0;
    if (ax > 1) {
      bn[aLX] = {'a', 0, 1};
      bn[aLY] = {'a', 1, -1};
    }
    if (ax > 3) {
      bn[aRX] = {'a', 2, 1};
      bn[aRY] = {'a', 3, -1};
    }
  }
}

// Open the first gamepad. Without saved bindings, the setup wizard starts.
static void openPad() {
  if (js) return;
  if (SDL_NumJoysticks() > 0) {
    js = SDL_JoystickOpen(0);
    if (js) {
      fprintf(stderr, "gamepad: %s, %d buttons, %d axes, %d hats\n", SDL_JoystickName(js),
              SDL_JoystickNumButtons(js), SDL_JoystickNumAxes(js), SDL_JoystickNumHats(js));
      SDL_JoystickUpdate();
      for (int i = 0; i < 16; i++) rest_[i] = axis(i);
      if (!loadPad()) {
        defPad();
        wantCal = true;
      }
    }
  }
}
// Setup wizard: one press per command, moves on by itself after 8 seconds.
static int cal = -1;
static double calT = 0;
static bool calWait = true;
static str calMsg;
static double calLeft = 8;

// Start the setup wizard.
static void calStart() {
  if (!js) return;
  cal = 0;
  calLeft = 8;
  calT = 0;
  calWait = true;
  calMsg = "";
  for (auto& b : bn) b = Bind();
  for (int i = 0; i < 16; i++) rest_[i] = axis(i);
}
static bool same(const Bind& a, const Bind& b) { return a.t == b.t && a.i == b.i && a.d == b.d; }

// Find the button, hat or axis being used right now.
static bool detect(Bind& o) {
  for (int i = 0; i < SDL_JoystickNumButtons(js); i++)
    if (SDL_JoystickGetButton(js, i)) {
      o = {'b', i, 1};
      return true;
    }
  for (int i = 0; i < SDL_JoystickNumHats(js); i++) {
    int h = SDL_JoystickGetHat(js, i);
    if (h) {
      o = {'h', i, h & 1 ? 1 : h & 2 ? 2 : h & 4 ? 4 : 8};
      return true;
    }
  }
  for (int i = 0; i < std::min(16, SDL_JoystickNumAxes(js)); i++) {
    f32 v = axis(i) - rest_[i];
    if (fabsf(v) > .6f) {
      o = {'a', i, v > 0 ? 1 : -1};
      return true;
    }
  }
  return false;
}

// One step of the wizard.
static void calStep(double dt) {
  if (cal < 0) return;
  static int seen = -1;
  static double tot = 0;
  if (seen != cal) {
    seen = cal;
    tot = 0;
  }
  tot += dt;
  calT += dt;
  Bind b;
  bool d = detect(b), next = false;
  if (calWait) {
    if (!d && calT > .12) calWait = false;
    else if (d && calT > 1.2) {
      for (int i = 0; i < 16; i++) rest_[i] = axis(i);
      calT = 0;
    } /* read the rest position again if a trigger does not come back to it */
  } else if (d) {
    bool dup = false;
    for (int i = 0; i < cal; i++)
      if (same(bn[i], b)) dup = true;
    if (cal >= NB && b.t != 'a') {
      calMsg = "CAL.STICK";
      calWait = true;
      calT = 0;
    } else if (dup) {
      calMsg = "CAL.USED";
      calWait = true;
      calT = 0;
    } else {
      bn[cal] = b;
      sfx(fOK);
      next = true;
    }
  }
  calLeft = mx(0, 8 - tot);
  if (!next && tot > 8) next = true;  // never stuck, whatever the gamepad reports
  if (next) {
    cal++;
    int ax = SDL_JoystickNumAxes(js);
    if ((cal >= aLX && ax < 2) || (cal >= aRX && ax < 4))
      cal = NC; /* do not ask for sticks the device lacks */
    calT = 0;
    calWait = true;
    calMsg = "";
    if (cal >= NC) {
      bool ok = bn[bA].t && bn[bB].t && bn[bUP].t && bn[bDN].t;
      if (!ok) defPad();
      else savePad();
      cal = -1;
      seen = -1;
    }
  }
}

// Wizard screen.
static void drawCal() {
  nq = 0;
  cam.x = cam.y = cam.z = 0;
  cam.m = Mat();
  CX = 360;
  CY = 240;
  drawStars(false);
  textC(t_("CAL.TITLE"), 360, 60, C('h'), 2.6f, 1.4f);
  {
    str q = t_(cal < NB ? "CAL.PRESS" : "CAL.PUSH");
    if (langAsk) q += " / " + tin(lg == 0 ? 1 : 0, cal < NB ? "CAL.PRESS" : "CAL.PUSH");
    textC(q, 360, 130, C('m'), 2);
    q = t_(cal < NB ? BN[cal] : CN[cal - NB]);
    textC(q, 360, 170, C('w'), fit(q, cal < NB ? 6 : 3, 660), 2.2f);
    if (langAsk && cal >= bUP)
      textC(tin(lg == 0 ? 1 : 0, cal < NB ? BN[cal] : CN[cal - NB]), 360, cal < NB ? 224 : 204, C('w', .7),
            2);
  }
  if (cal >= bUP && cal <= bRT) textC(t_("CAL.DPAD"), 360, 246, C('m'), 1.8f);
  if (calMsg.size()) textC(t_(calMsg), 360, 262, C('a'), 1.8f);
  for (int i = 0; i < NC; i++) {
    f32 x = 110 + i * 28;
    rect(x, 310, 20, 10,
         i < cal    ? (bn[i].t ? C('m', .9) : C('d'))
         : i == cal ? C('w', .5 + .5 * sin(T * 8))
                    : C('d', .4));
  }
  textC(t_("CAL.WAIT", {num((int)ceil(calLeft))}), 360, 350, C('m', .7), 1.7f);
  textC(t_("CAL.LABEL"), 360, 376, C('m', .7), 1.7f);
}

// Apply the dead zone.
static f32 dz(f32 v) {
  f32 a = fabsf(v);
  if (a < .2f) return 0;
  a = std::min(1.f, (a - .2f) / .72f);
  return v < 0 ? -a : a;
}

// Read the gamepad (or keyboard) into held, hit, rep and AX.
static void input(double dt) {
  static bool old[NB];
  static double rt[NB];
  bool n[NB] = {};
  const Uint8* k = SDL_GetKeyboardState(0);
  static const SDL_Scancode KS[NB] = {
      SDL_SCANCODE_SPACE, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_E,    SDL_SCANCODE_T,    SDL_SCANCODE_Q,
      SDL_SCANCODE_R,     SDL_SCANCODE_G,      SDL_SCANCODE_F,    SDL_SCANCODE_M,    SDL_SCANCODE_ESCAPE,
      SDL_SCANCODE_UP,    SDL_SCANCODE_DOWN,   SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT};
  bool kk = false; /* ignore the keyboard once a gamepad is open: helpers such as gptokeyb type keys */
  static const Uint8 none[SDL_NUM_SCANCODES] = {};
  if (js) k = none;
  for (int i = 0; i < NB; i++)
    if (k[KS[i]]) {
      n[i] = true;
      kk = true;
    }
  double lx = k[SDL_SCANCODE_RIGHT] - k[SDL_SCANCODE_LEFT], ly = k[SDL_SCANCODE_UP] - k[SDL_SCANCODE_DOWN],
         rx = k[SDL_SCANCODE_D] - k[SDL_SCANCODE_A], ry = k[SDL_SCANCODE_W] - k[SDL_SCANCODE_S];
  if (kk || rx || ry) kbd = true;
  if (js) {
    bool any = false;
    for (int i = 0; i < NB; i++)
      if (rd(bn[i]) > .45f) {
        n[i] = true;
        any = true;
      }
    f32 a = dz(rd(bn[aLX])), b = dz(rd(bn[aLY])), c = dz(rd(bn[aRX])), d = dz(rd(bn[aRY]));
    f32 px = (rd(bn[bRT]) > .45f) - (rd(bn[bLF]) > .45f), py = (rd(bn[bUP]) > .45f) - (rd(bn[bDN]) > .45f);
    if (any || a || b || c || d) kbd = false;
    hasRS = bn[aRX].t && bn[aRY].t;
    if (mode == mFOOT && !hasRS && !kbd) {  // walking without a right stick
      if (bn[aLX].t) {
        lx = a;
        ly = b;
        rx = px;
        ry = py;
      }  // one stick: walk with it, look with the D-pad
      else {
        lx = n[bR1] - n[bL1];
        ly = n[bL2] ? 0 : py;
        rx = px;
        ry = n[bL2] ? py : 0;
      }  // no stick: D-pad walks and turns, L1/R1 sidestep, L2 + up/down looks
      n[bUP] = n[bDN] = n[bLF] = n[bRT] = false;
    } else {
      if (a) lx = a;
      else if (px) lx = px;
      if (b) ly = b;
      else if (py) ly = py;
      if (c) rx = c;
      if (d) ry = d;
    }
  }
  AX = {lx, ly, rx, ry};
  if (ly > .5) n[bUP] = true;
  if (ly < -.5) n[bDN] = true;
  if (lx > .5) n[bRT] = true;
  if (lx < -.5) n[bLF] = true;
  static double qh = 0;
  if (n[bSEL] && n[bST]) {
    qh += dt;
    if (qh > .7) quitReq = true;
  } else qh = 0;
  for (int i = 0; i < NB; i++) {
    held[i] = n[i];
    hit[i] = n[i] && !old[i];
    rep[i] = hit[i];
    if (n[i]) {
      rt[i] += dt;
      if (rt[i] > .38) {
        rep[i] = true;
        rt[i] -= .09;
      }
    } else rt[i] = 0;
    old[i] = n[i];
  }
}
static volatile sig_atomic_t sig = 0;
// Leave cleanly, saving the game, when the system asks.
static void onSig(int) { sig = 1; }
#ifdef TESTS
#include "../tests/playthrough.h"
#endif

// Start SDL and OpenGL, then run the main loop.
int main(int argc, char** argv) {
  setvbuf(stderr, 0, _IOLBF, 0);
  signal(SIGTERM, onSig);
  signal(SIGINT, onSig);
  if (const char* e = getenv("SILLAGE_CONF")) confDir = str(e) + "/";
  mkdir(confDir.c_str(), 0755);
  SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER)) {
    fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
    return 1;
  }
  SDL_version sv;
  SDL_GetVersion(&sv);
  fprintf(stderr, "Sillage " SILLAGE_VERSION ", SDL %d.%d.%d, video %s\n", sv.major, sv.minor, sv.patch,
          SDL_GetCurrentVideoDriver());
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  SDL_DisplayMode dm{};
  if (SDL_GetCurrentDisplayMode(0, &dm) || dm.w <= 0) {
    dm.w = 720;
    dm.h = 480;
  }
  bool win = getenv("SILLAGE_WINDOW");
  if (win) {
    dm.w = 720;
    dm.h = 480;
  }
  SDL_Window* w =
      SDL_CreateWindow("Sillage", 0, 0, dm.w, dm.h,
                       SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | (win ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP));
  if (!w) w = SDL_CreateWindow("Sillage", 0, 0, dm.w, dm.h, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  if (!w) {
    fprintf(stderr, "window: %s\n", SDL_GetError());
    return 2;
  }
  SDL_GLContext c = SDL_GL_CreateContext(w);
  if (!c) {
    fprintf(stderr, "GLES 2 context: %s\n", SDL_GetError());
    return 3;
  }
  SDL_ShowCursor(SDL_DISABLE);
  bool vs = SDL_GL_SetSwapInterval(1) == 0;
  if (!loadGL()) return 4;
  SDL_GL_GetDrawableSize(w, &scrW, &scrH);
  if (scrW <= 0) {
    scrW = dm.w;
    scrH = dm.h;
  }
  fprintf(stderr, "%s / %s, %dx%d, vsync %d\n", (const char*)qGetString(GL_RENDERER),
          (const char*)qGetString(GL_VERSION), scrW, scrH, vs);
  renameOldFiles();
  initSph();
  initModels();
  initBg();
  initFont();
  initTitle();
  voxOn = &opt.vox;
  loadOpt();
  initLang();
  if (!glInit()) return 5;
  rs ^= (u32)SDL_GetPerformanceCounter() * 2654435761u;
  if (!rs) rs = 1;
  if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
    SDL_AudioSpec q{}, g{};
    q.freq = 44100;
    q.format = AUDIO_S16SYS;
    q.channels = 2;
    q.samples = 1024;
    q.callback = audioCb;
    ad = SDL_OpenAudioDevice(0, 0, &q, &g, 0);
    if (ad) {
      SR = g.freq;
      setVol();
      SDL_PauseAudioDevice(ad, 0);
    }
  }
  if (!ad) fprintf(stderr, "no sound: %s\n", SDL_GetError());
  openPad();
  checkSave();
#ifdef TESTS
  return runTests(argc, argv, w);
#endif
  Uint64 fq = SDL_GetPerformanceFrequency(), last = SDL_GetPerformanceCounter();
  while (!quitReq && !sig) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_QUIT) quitReq = true;
      if (e.type == SDL_JOYDEVICEADDED) openPad();
      if (e.type == SDL_JOYDEVICEREMOVED && js && e.jdevice.which == SDL_JoystickInstanceID(js)) {
        SDL_JoystickClose(js);
        js = nullptr;
      }
    }
    Uint64 now = SDL_GetPerformanceCounter();
    double dt = mn(.25, (double)(now - last) / fq);
    last = now;
    if (wantCal) {
      wantCal = false;
      calStart();
    }
    if (cal >= 0 && js) {
      T += dt;
      SDL_JoystickUpdate();
      calStep(dt);
      if (cal >= 0) drawCal();
      else {
        bool t[NB];
        (void)t;
        input(0);
        for (int i = 0; i < NB; i++) hit[i] = rep[i] = false;
      }
    } else {
      cal = -1;
      input(dt);
      update(mn(dt, .05));
      draw();
      amb();
    }
    Uint64 a = SDL_GetPerformanceCounter();
    cpu = lerp_(cpu, (double)(a - now) * 1000 / fq, .06);
    flush(T);
    SDL_GL_SwapWindow(w);
    fps = lerp_(fps, 1 / mx(dt, .001), .05);
    if (opt.vox) { /* adapt the view distance to the measured frame rate */
      static double lo = 0, hi = 0;
      if ((mode == mSURF || mode == mFOOT) && !tr) {
        if (fps < 42) lo += dt;
        else lo = 0;
        if (fps > 57) hi += dt;
        else hi = 0;
        if (lo > 1.5 && voxR > 5) {
          voxR--;
          lo = 0;
        }
        if (hi > 12 && voxR < 9) {
          voxR++;
          hi = 0;
        }
      }
    }
    if (!vs) {
      double el = (double)(SDL_GetPerformanceCounter() - now) * 1000 / fq;
      if (el < 16) SDL_Delay(16 - (int)el);
    }
  }
  save();
  if (ad) SDL_CloseAudioDevice(ad);
  if (js) SDL_JoystickClose(js);
  SDL_GL_DeleteContext(c);
  SDL_DestroyWindow(w);
  SDL_Quit();
  return 0;
}
