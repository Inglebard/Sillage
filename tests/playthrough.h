// Sillage - playthrough.h
// Scripted playthrough used as the test suite; compiled in only with -DTESTS.
// It plays the whole game loop, checks the state after each step and saves screenshots to shots/.
static SDL_Window* tw_;
static void shot(const char* n) {
  draw();
  flush(T);
  static vec<uint8_t> b;
  b.resize(scrW * scrH * 4);
  qReadPixels(0, 0, scrW, scrH, GL_RGBA, GL_UNSIGNED_BYTE, b.data());
  str f = str("shots/") + n + ".ppm";
  FILE* o = fopen(f.c_str(), "wb");
  fprintf(o, "P6 %d %d 255\n", scrW, scrH);
  for (int y = scrH; y--;)
    for (int x = 0; x < scrW; x++) fwrite(&b[(y * scrW + x) * 4], 1, 3, o);
  fclose(o);
  SDL_GL_SwapWindow(tw_);
}
static void clr() {
  for (int i = 0; i < NB; i++) hit[i] = rep[i] = false;
}
static void press(int b) {
  hit[b] = rep[b] = true;
  update(.03);
  clr();
}
static void run(double s, std::function<void()> f = [] {}) {
  for (int i = 0; i < s * 30; i++) {
    f();
    update(1 / 30.);
    clr();
    if (i % 6 == 0) draw();
  }
}
#define CK(c)                                     \
  do {                                            \
    bool ok_ = (c);                               \
    printf("%s  %s\n", ok_ ? "ok " : "FAIL", #c); \
    if (!ok_) bad++;                              \
  } while (0)
#define S (*SS)
static int runTests(int argc, char**, SDL_Window* w) {
  tw_ = w;
  int bad = 0;
  mkdir("shots", 0755);
  rs = 12345;
  remove((confDir + "save.txt").c_str());
  checkSave();
  cal = 5;
  for (int i = 0; i < 5; i++) bn[i] = {'b', i, 1};
  drawCal();
  {
    flush(T);
    draw();
  }
  cal = 5;
  // setup wizard with a virtual gamepad (D-pad as a hat, triggers as axes)
  {
    int di = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 10, 1);
    js = SDL_JoystickOpen(di);
    CK(js != nullptr);
    calStart();
    auto st = [&](double s) {
      for (int i = 0; i < s * 50; i++) {
        SDL_JoystickUpdate();
        calStep(.02);
      }
    };
    const int order[4] = {3, 1, 0, 2};
    auto B = [&](int b) {
      SDL_JoystickSetVirtualButton(js, b, 1);
      st(.1);
      SDL_JoystickSetVirtualButton(js, b, 0);
      st(.3);
    };
    auto A = [&](int a, int v) {
      SDL_JoystickSetVirtualAxis(js, a, v);
      st(.1);
      SDL_JoystickSetVirtualAxis(js, a, 0);
      st(1.8);
    };
    auto Hh = [&](int h) {
      SDL_JoystickSetVirtualHat(js, 0, h);
      st(.1);
      SDL_JoystickSetVirtualHat(js, 0, 0);
      st(.3);
    };
    st(.3);
    for (int i = 0; i < 4; i++) B(order[i]);
    B(3);
    CK(cal == bL1);
    B(5);
    B(4);
    A(4, 32000);
    A(5, 32000);
    B(8);
    B(9);
    for (int h : {1, 4, 8, 2}) Hh(h);
    CK(cal == aLX);
    A(0, 32000);
    A(1, -32000);
    A(2, 32000);
    A(3, -32000);
    CK(cal == -1);
    CK(bn[bA].i == 3 && bn[bL2].t == 'a' && bn[bUP].t == 'h');
    SDL_JoystickSetVirtualButton(js, 3, 1);
    SDL_JoystickSetVirtualAxis(js, 1, -30000);
    SDL_JoystickUpdate();
    input(.02);
    CK(held[bA] && AX.ly > .8);
    SDL_JoystickSetVirtualButton(js, 3, 0);
    SDL_JoystickSetVirtualAxis(js, 1, 0);
    SDL_JoystickSetVirtualHat(js, 0, 4);
    SDL_JoystickUpdate();
    input(.02);
    CK(!held[bA] && held[bDN] && AX.ly < -.8);
    SDL_JoystickSetVirtualHat(js, 0, 0);
    SDL_JoystickUpdate();
    input(.02);
    {
      Mode m0 = mode;
      mode = mFOOT;
      Bind rx = bn[aRX], lx = bn[aLX];
      bn[aRX] = Bind();
      SDL_JoystickSetVirtualHat(js, 0, 2);
      SDL_JoystickSetVirtualAxis(js, 1, -30000);
      SDL_JoystickUpdate();
      input(.02);
      CK(AX.rx > .9 && AX.ly > .8 && AX.lx == 0);
      bn[aLX] = Bind();
      SDL_JoystickSetVirtualHat(js, 0, 1);
      SDL_JoystickSetVirtualAxis(js, 1, 0);
      SDL_JoystickUpdate();
      input(.02);
      CK(AX.ly == 1 && AX.rx == 0 && AX.ry == 0);
      bn[aRX] = rx;
      bn[aLX] = lx;
      mode = m0;
      SDL_JoystickSetVirtualHat(js, 0, 0);
      SDL_JoystickUpdate();
      input(.02);
    }
    Bind old0 = bn[bA];
    CK(loadPad() && same(old0, bn[bA]));
    calStart();
    {
      double u = 0;
      while (cal >= 0 && u < 400) {
        st(1);
        u++;
      }
      printf("wizard without any press: %.0f s\n", u);
    }
    CK(cal == -1);
    CK(bn[bA].t != 0);
    SDL_JoystickSetVirtualButton(js, 7, 1);
    calStart();
    st(200);
    CK(cal == -1 && bn[bA].t && bn[bDN].t);
    SDL_JoystickSetVirtualButton(js, 7, 0);
    SDL_JoystickUpdate();
    CK(bn[bDN].t != 0);
    cal = 9;
    calT = 2;
    for (int i = 0; i < 9; i++) bn[i].t = 'b';
    drawCal();
    flush(T);
    {
      vec<uint8_t> b(720 * 480 * 4);
      qReadPixels(0, 0, 720, 480, GL_RGBA, GL_UNSIGNED_BYTE, b.data());
      FILE* o = fopen("shots/cal.ppm", "wb");
      fprintf(o, "P6 720 480 255\n");
      for (int y = 480; y--;)
        for (int x = 0; x < 720; x++) fwrite(&b[(y * 720 + x) * 4], 1, 3, o);
      fclose(o);
    }
    cal = -1;
    SDL_JoystickClose(js);
    js = nullptr;
    SDL_JoystickDetachVirtual(di);
    opt = decltype(opt)();
    setPal();
    clr();
  }
  // languages: files found, first-start choice, fallback to English, extended letters
  CK(langs.size() == 3 && langs[2].code == "xx");
  CK(langAsk);
  for (auto& e : langs[0].t)
    if (!langs[1].t.count(e.first)) {
      printf("FAIL missing English key: %s\n", e.first.c_str());
      bad++;
    }
  mode = mTITLE;
  run(1);
  CK(mtab == 4);
  menuI = 2;
  run(.05);
  shot("lask");
  CK(t_("ACT.BUY") == langs[1].t["ACT.BUY"]);
  CK(t_("MENU.NEW").find('?') == str::npos);
  menuI = getenv("ENGLISH") ? 1 : 0;
  run(.05);
  press(bA);
  CK(!langAsk && mtab == 0);
  {
    int l = lg;
    initLang();
    CK(lg == l && !langAsk);
  }
  run(4);
  shot("title");
  menuI = 2;
  press(bA);
  shot("opt");
  press(bB);
  menuI = 0;
  press(bA);
  CK(mode == mSPACE && dlg);
  dlg->t = 99;
  shot("dlg");
  dlg.reset();
  run(.3);
  shot("space");
  CK(S.name == "XIALOR");
  CK(G.et.name == "XIALOR II");
  press(bR2);
  CK(pl.cruise);
  for (int i = 0; i < 25 && mode == mSPACE; i++)
    run(3, [] {
      held[bL2] = true;
      encT = 99;
      pl.thr = 1;
    });
  held[bL2] = false;
  CK(mode == mSURF);
  run(3);
  shot("surf");
  pl.y = ground(pl.x, pl.z) + 20;
  press(bX);
  run(3);
  CK(mode == mFOOT);
  dlg.reset();
  run(9);
  shot("foot");
  int n = 0;
  for (int i = -6; i <= 6 && n < 3; i++)
    for (int j = -6; j <= 6 && n < 3; j++)
      if (plantAt(fl(pl.x / CS) + i, fl(pl.z / CS) + j) && !isKnown(sf.flora[pk.sp])) {
        pl.x = pk.x - 9;
        pl.z = pk.z;
        sf.a = PI / 2;
        run(1.5, [] {
          G.o2 = 100;
          sf.pi = 0;
          held[bX] = true;
        });
        held[bX] = false;
        n = G.disc.size();
      }
  CK(n >= 2);
  shot("scan");
  int c0 = cargoN();
  run(2, [] { held[bA] = true; });
  held[bA] = false;
  CK(cargoN() > c0);
  sf.an.clear();
  for (int i = 0; i < 3; i++) {
    auto u = std::make_unique<Animal>();
    u->t = &sf.fauna[i];
    u->x = pl.x + sin(sf.a + (i - 1) * .45) * (12 + i * 2);
    u->z = pl.z + cos(sf.a + (i - 1) * .45) * (12 + i * 2);
    u->a = u->ta = sf.a + 2;
    u->w = 9;
    u->ph = i;
    u->alt = i == 2 ? 4 : 0;
    u->cd = 9;
    u->st = true;
    sf.an.push_back(std::move(u));
  }
  run(.2);
  shot("fauna");
  held[bX] = true;
  run(1.2);
  held[bX] = false;
  Poi& e = sf.pois[0];
  CK(e.k == pECHO);
  pl.x = e.x - 30;
  pl.z = e.z - 40;
  pl.y = ground(pl.x, pl.z) + 3;
  sf.a = atan2(30, 40);
  sf.pi = .15;
  run(.1);
  shot("echo");
  pl.x += 22;
  pl.z += 30;
  run(.1);
  press(bX);
  CK(G.echo == 1 && dlg);
  CK(G.et.name == "ENALONN I");
  dlg->t = 99;
  shot("echodlg");
  dlg.reset();
  for (auto& p : sf.pois) p.done = true;
  pl.x = sf.ship.x + 5;
  pl.z = sf.ship.z + 5;
  sf.an.clear();
  sf.look = Look();
  sf.lt = 9;
  run(.05);
  press(bX);
  run(2);
  CK(mode == mSURF);
  run(12, [] {
    if (mode == mSURF) pl.y += 3;
  });
  CK(mode == mSPACE);
  CK(target == S.station.get());
  for (int i = 0; i < 40 && dist3(*S.station) > 280; i++)
    run(1.5, [] {
      held[bL2] = true;
      encT = 99;
      pl.thr = .8;
      if (!pl.cruise && surfD(*target) > 400) hit[bR2] = true;
    });
  held[bL2] = false;
  CK(dist3(*S.station) < 280);
  shot("station");
  pl.v = 50;
  press(bX);
  run(3);
  CK(mode == mDOCK);
  shot("market");
  G.cr = 9000;
  tab = 1;
  menuI = 0;
  shot("shop");
  press(bA);
  CK(G.up[0] == 1);
  tab = 2;
  menuI = 0;
  shot("mis");
  press(bA);
  CK(G.mis.size() == 1);
  tab = 0;
  menuI = 2;
  press(bA);
  press(bX);
  press(bB);
  CK(mode == mSPACE);
  for (int i = 0; i < 2; i++)
    target = spawn(rPIRATE, {pl.x + pl.m[6] * 160, pl.y + pl.m[7] * 160, pl.z + pl.m[8] * 160}, 40);
  run(.6, [] { held[bL2] = held[bA] = true; });
  shot("combat");
  run(60, [] {
    held[bL2] = held[bA] = !pl.over;
    held[bL2] = true;
    pl.thr = .5;
    if (target->kind != kSHIP) {
      held[bA] = false;
      for (auto& s : ships)
        if (s->role == rPIRATE) target = s.get();
    }
  });
  held[bA] = held[bL2] = false;
  CK(G.kills >= 1);
  printf("before map: mode %d transition %d hull %.0f kills %d\n", mode, tr ? tr->k : -1, G.hull, G.kills);
  clearShips();
  target = home();
  if (mode != mSPACE || tr) {
    tr.reset();
    clearSurf();
    G.hull = 100;
    enter(true);
  }
  press(bSEL);
  CK(mode == mMAP);
  run(.5);
  shot("map");
  press(bX);
  shot("sys");
  press(bX);
  G.fuel = 100;
  G.up[3] = 3;
  {
    auto s = starAt(G.et.cx, G.et.cz);
    mp.x = s->x;
    mp.z = s->z;
  }
  run(.1);
  press(bA);
  CK(pl.jump > 0);
  run(5.2);
  shot("jump");
  run(4);
  CK(S.name == "ENALONN" && echoHere());
  shot("arrive");
  press(bST);
  CK(mode == mPAUSE);
  menuI = 2;
  press(bA);
  shot("codex");
  press(bB);
  press(bST);
  Game a = G;
  save();
  Game b;
  CK(loadSave(b) && b.cr == a.cr && b.disc.size() == a.disc.size() && b.et.name == a.et.name &&
     b.mis.size() == a.mis.size() && b.pois.size() == a.pois.size());
  for (int t = 0; t < 7; t++) {
    Planet& p = *S.planets[0];
    p.type = t;
    p.col = PT[t].c;
    p.col2 = PT[t].c2;
    p.style = t % 5;
    p.seed = 99 + t;
    enterSurf(&p);
    pl.y = ground(pl.x, pl.z) + 45;
    msgs.clear();
    run(2);
    char q[8];
    snprintf(q, 8, "p%d", t);
    shot(q);
  }
  auto bench = [&](const char* l) {
    Uint64 t0 = SDL_GetPerformanceCounter();
    for (int i = 0; i < 300; i++) {
      update(1 / 60.);
      draw();
    }
    printf("%s: %.3f ms/frame (CPU only), %d quads\n", l,
           (SDL_GetPerformanceCounter() - t0) * 1000. / SDL_GetPerformanceFrequency() / 300, nq);
  };
  bench("surface flight");
  land();
  dlg.reset();
  bench("on foot");
  // voxel style: same rules, other renderer
  opt.vox = 1;
  setPal();
  for (int t = getenv("SHORT") ? 2 : 0; t < (getenv("SHORT") ? 4 : 7); t++) {
    Planet& p = *S.planets[0];
    p.type = t;
    p.col = PT[t].c;
    p.col2 = PT[t].c2;
    p.style = t % 5;
    p.seed = 199 + t;
    sf.p = nullptr;
    enterSurf(&p);
    pl.y = ground(pl.x, pl.z) + 40;
    msgs.clear();
    run(1);
    for (int i = 0; i < (getenv("SHORT") ? 14 : 60); i++) {
      draw();
      flush(T);
    }
    run(2);
    for (int i = 0; i < 30; i++) {
      draw();
      flush(T);
    }
    char q[8];
    snprintf(q, 8, "v%d", t);
    shot(q);
    if (t == 1 || t == 2 || t == 6) {
      while (ground(pl.x, pl.z) <= PT[t].water + .4) pl.x += 6;
      land();
      dlg.reset();
      run(5);
      double bx = pl.x;
      for (int i = 0; i < 3; i++) {
        auto u = std::make_unique<Animal>();
        u->t = &sf.fauna[i];
        u->x = pl.x + sin(sf.a + (i - 1) * .5) * (11 + i * 2);
        u->z = pl.z + cos(sf.a + (i - 1) * .5) * (11 + i * 2);
        u->a = u->ta = sf.a + 2.4;
        u->w = 99;
        u->ph = i;
        u->alt = i == 2 ? 4 : 0;
        u->cd = 99;
        u->st = true;
        sf.an.insert(sf.an.begin(), std::move(u));
      }
      AX.ly = 1;
      run(.5);
      AX.ly = 0;
      held[bA] = t == 1;
      run(.3);
      for (int i = 0; i < 40; i++) {
        draw();
        flush(T);
      }
      snprintf(q, 8, "w%d", t);
      shot(q);
      held[bA] = false;
      AX.ly = 1;
      double z0 = pl.z, x0 = pl.x;
      run(6);
      AX.ly = 0;
      printf("voxel type %d: walked %.0f m, %d ground quads, %zu chunks\n", t, hyp(pl.x - x0, pl.z - z0),
             voxQ, chunks.size());
      CK(hyp(pl.x - x0, pl.z - z0) > 8);
      sf.hasShip = false;
      mode = mSURF;
    }
  }
  CK(qGetError() == 0);
  pl.y = 440;
  run(4);
  CK(mode == mSPACE);
  run(1);
  shot("vspace");
  if (S.station) {
    pl.x = S.station->x + 60;
    pl.y = S.station->y + 20;
    pl.z = S.station->z - 150;
    lookM(pl.m, -60, -20, 150);
    target = S.station.get();
    ships.clear();
    for (int i = 0; i < 3; i++) {
      auto s = spawn(i ? rCIVIL : rPIRATE, {pl.x + pl.m[6] * 70, pl.y, pl.z + pl.m[8] * 70}, 22);
      s->cd = 9;
    }
    run(.1);
    shot("vstation");
    clearShips();
    dock();
    shot("vdock");
    press(bB);
  }
  press(bSEL);
  run(.3);
  shot("vmap");
  press(bB);
  {
    auto& B = S.belt;
    if (!B)
      for (int i = 5; i < 60 && !B; i++)
        if (auto s = starAt(i, 3)) {
          auto g = genSystem(*s);
          if (g->belt) B = std::move(g->belt);
        }
    pl.x = B->x;
    pl.y = B->y;
    pl.z = B->z - 800;
    lookM(pl.m, 0, 0, 1);
    run(.1);
    shot("vbelt");
  }
  save();
  checkSave();
  mode = mTITLE;
  tt = 5;
  menuI = 0;
  shot("vtitle");
  opt.vox = 0;
  setPal();
  {
    Planet& p = *S.planets[0];
    enterSurf(&p);
    land();
    dlg.reset();
  }
  // death, rescue pod, back to title, resume
  G.suit = 0;
  suit(1);
  CK(mode == mDEAD);
  run(2.5);
  shot("dead");
  press(bA);
  CK(mode == mSPACE && G.hull == 100);
  press(bST);
  menuI = 4;
  press(bA);
  CK(mode == mTITLE && hasSave);
  run(4);
  press(bA);
  CK(mode == mSPACE);
  // stress: 20 minutes of random input
  int NS = getenv("SHORT") ? 300 : 36000, VO = getenv("SHORT") ? 400 : 40;
  for (int i = 0; i < NS; i++) {
    for (int k = 0; k < NB; k++) {
      if (rnd() < .04) held[k] = rnd() < .4;
      hit[k] = rnd() < (k == bST || k == bSEL ? .003 : .02);
      rep[k] = hit[k];
    }
    if (rnd() < .02) AX = {rnd() * 2 - 1, rnd() * 2 - 1, rnd() * 2 - 1, rnd() * 2 - 1};
    if (rnd() < .001) G.fuel = 100;
    if (i % 3000 == 0) {
      opt.vox = i / 3000 & 1;
      setPal();
    }
    if (opt.vox && i % VO == 0) {
      draw();
      flush(T);
    }
    if (rnd() < .0005 && mode == mSPACE && !tr && !dlg)
      trans(tENTRY, 2, [] {
        for (auto& p : S.planets)
          if (p->land) {
            enterSurf(p.get());
            break;
          }
      });
    update(1 / 30.);
    if (i % 10 == 0) draw();
    quitReq = false;
    wantCal = false;
  }
  CK(std::isfinite(pl.x) && std::isfinite(pl.v));
  CK(qGetError() == 0);
  printf("peak quads %d, %d failure(s)\n", peakQ, bad);
  return bad;
}
