// Sillage - lang.h
// Translations: one UTF-8 file per language, lang-xx.txt, next to the executable. Any file that
// matches is listed in the settings. French and English are also built in, in case the files are
// missing. Lookup order: chosen language, English, French, then the key itself.
#pragma once
#include "render.h"
#include <dirent.h>

// A language: file code, displayed name, texts by key.
struct Lang {
  str code, name;
  std::unordered_map<str, str> t;
};
static vec<Lang> langs;
static int lg = 0;
static bool langAsk = false;
static const char LANG_FR[] =
#include "lang_fr.inc"
    ;
static const char LANG_EN[] =
#include "lang_en.inc"
    ;
// Letters outside Latin-1 (Polish, Czech, Hungarian, Turkish, Romanian...) stored in slots 0x80-0x9F
static const struct {
  int up, lo;
  char base;
  const char* mk;
} EXT[] = {
    {0x104, 0x105, 'A', "o"}, {0x106, 0x107, 'C', "a"},  {0x118, 0x119, 'E', "o"},  {0x141, 0x142, 'L', "/"},
    {0x143, 0x144, 'N', "a"}, {0x15A, 0x15B, 'S', "a"},  {0x179, 0x17A, 'Z', "a"},  {0x17B, 0x17C, 'Z', "."},
    {0x10C, 0x10D, 'C', "v"}, {0x10E, 0x10F, 'D', "v"},  {0x11A, 0x11B, 'E', "v"},  {0x147, 0x148, 'N', "v"},
    {0x158, 0x159, 'R', "v"}, {0x160, 0x161, 'S', "v"},  {0x164, 0x165, 'T', "v"},  {0x16E, 0x16F, 'U', "r"},
    {0x17D, 0x17E, 'Z', "v"}, {0x150, 0x151, 'O', "\""}, {0x170, 0x171, 'U', "\""}, {0x11E, 0x11F, 'G', "u"},
    {0x130, 0x130, 'I', "."}, {0x15E, 0x15F, 'S', ","},  {0x102, 0x103, 'A', "u"},  {0x162, 0x163, 'T', ","},
    {0x218, 0x219, 'S', ","}, {0x21A, 0x21B, 'T', ","},  {0x152, 0x153, 'O', "e"},  {0x110, 0x111, 'D', "-"},
    {0x139, 0x13A, 'L', "a"}, {0x154, 0x155, 'R', "a"}};

// Compose a font slot from a base letter and an accent.
static void glyph(int slot, char base, char m) {
  auto& o = FONT[slot];
  o = FONT[(uint8_t)base];
  auto A = [&](std::initializer_list<double> a) {
    for (double d : a) o.push_back(d);
  };
  switch (m) {
    case 'a': A({2, -.8, 3, -2}); break;
    case 'g': A({2, -.8, 1, -2}); break;
    case '^': A({1, -.9, 2, -2, 2, -2, 3, -.9}); break;
    case 'v': A({1, -2, 2, -.9, 2, -.9, 3, -2}); break;
    case ':': A({1, -1.2, 1, -1.6, 3, -1.2, 3, -1.6}); break;
    case '~': A({.8, -1, 1.6, -1.6, 1.6, -1.6, 2.4, -1, 2.4, -1, 3.2, -1.6}); break;
    case 'r': A({2, -.7, 1.3, -1.3, 1.3, -1.3, 2, -2, 2, -2, 2.7, -1.3, 2.7, -1.3, 2, -.7}); break;
    case '.': A({2, -1.2, 2, -1.6}); break;
    case 'u': A({1, -2, 2, -1, 2, -1, 3, -2}); break;
    case '"': A({1.2, -.8, 2, -2, 2.6, -.8, 3.4, -2}); break;
    case ',': A({2, 6, 1.6, 7.4}); break;
    case 'o': A({3.4, 6, 2.8, 6.8, 2.8, 6.8, 3.6, 7.4}); break;
    case '/':
      A(base == 'O' ? std::initializer_list<double>{0, 6, 4, 0}
                    : std::initializer_list<double>{-.6, 3.8, 1.6, 2.4});
      break;
    case '-': A({-.6, 3, 1.6, 3}); break;
    case 'e': A({2, 0, 4.6, 0, 2, 3, 4, 3, 2, 6, 4.6, 6, 2, 0, 2, 6}); break;
  }
}

// Fill the font slots of every extra letter.
static void langFont() {
  const struct {
    uint8_t c;
    char b, m;
  } L1[] = {{0xC1, 'A', 'a'}, {0xC3, 'A', '~'}, {0xC4, 'A', ':'}, {0xC5, 'A', 'r'}, {0xC6, 'A', 'e'},
            {0xCC, 'I', 'g'}, {0xCD, 'I', 'a'}, {0xD0, 'D', '-'}, {0xD1, 'N', '~'}, {0xD2, 'O', 'g'},
            {0xD3, 'O', 'a'}, {0xD5, 'O', '~'}, {0xD6, 'O', ':'}, {0xD8, 'O', '/'}, {0xDA, 'U', 'a'},
            {0xDC, 'U', ':'}, {0xDD, 'Y', 'a'}};
  for (auto& g : L1) glyph(g.c, g.b, g.m);
  FONT[0xA1] = {2, 0, 2, 1, 2, 2, 2, 6};
  FONT[0xBF] = {2, 0, 2, 1, 2, 2, 2, 3, 2, 3, 0, 4, 0, 4, 0, 5, 0, 5, 1, 6, 1, 6, 3, 6, 3, 6, 4, 5};
  FONT[0xAB] = {2, 1, 0, 3, 0, 3, 2, 5, 4, 1, 2, 3, 2, 3, 4, 5};
  FONT[0xBB] = {0, 1, 2, 3, 2, 3, 0, 5, 2, 1, 4, 3, 4, 3, 2, 5};
  FONT[0xDE] = {0, 0, 0, 6, 0, 1, 3, 1, 3, 1, 4, 2, 4, 2, 4, 3, 4, 3, 3, 4, 3, 4, 0, 4};
  int n = 0;
  for (auto& e : EXT) glyph(0x80 + n++, e.base, e.mk[0]);
}

// UTF-8 to the single-byte capitals of the vector font. bad counts the letters that have no glyph.
static str conv(const str& s, int* bad = nullptr) {
  str o;
  for (size_t i = 0; i < s.size();) {
    uint8_t c = s[i];
    int cp = c, n = 1;
    if (c >= 0xF0) {
      cp = c & 7;
      n = 4;
    } else if (c >= 0xE0) {
      cp = c & 15;
      n = 3;
    } else if (c >= 0xC0) {
      cp = c & 31;
      n = 2;
    }
    for (int k = 1; k < n && i + k < s.size(); k++) cp = cp << 6 | (s[i + k] & 63);
    i += n;
    if (cp < 0x80) {
      o += cp == '`' ? '\'' : (char)toupper(cp);
      continue;
    }
    if (cp == 0xDF) {
      o += "SS";
      continue;
    }
    if (cp == 0xA0 || cp == 0x202F || cp == 0x2009) {
      o += ' ';
      continue;
    }
    if (cp == 0x2019 || cp == 0x2018) {
      o += '\'';
      continue;
    }
    if (cp == 0x201C || cp == 0x201D || cp == 0x201E) {
      o += '"';
      continue;
    }
    if (cp == 0x2013 || cp == 0x2014) {
      o += '-';
      continue;
    }
    if (cp == 0x2026) {
      o += "...";
      continue;
    }
    if (cp == 0x131) {
      o += 'I';
      continue;
    }
    if (cp >= 0xE0 && cp <= 0xFE && cp != 0xF7) cp -= 0x20;
    if (cp < 0x100 && FONT[cp].size()) {
      o += (char)cp;
      continue;
    }
    int k = 0;
    bool ok = false;
    for (auto& e : EXT) {
      if (e.up == cp || e.lo == cp) {
        o += (char)(0x80 + k);
        ok = true;
        break;
      }
      k++;
    }
    if (!ok) {
      o += '?';
      if (bad) ++*bad;
    }
  }
  return o;
}

// Parse a language file and add it, or override a built-in language.
static void addLang(const str& code, const str& txt, const char* src) {
  Lang* l = nullptr;
  for (auto& q : langs)
    if (q.code == code) l = &q;
  if (!l) {
    langs.emplace_back();
    l = &langs.back();
    l->code = code;
  }
  size_t p = txt.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;
  int n = 0, bad = 0;
  auto trim = [](str s) {
    size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
    return a == str::npos ? str() : s.substr(a, b - a + 1);
  };
  while (p < txt.size()) {
    size_t e = txt.find('\n', p);
    if (e == str::npos) e = txt.size();
    str s = trim(txt.substr(p, e - p));
    p = e + 1;
    if (s.empty() || s[0] == '#') continue;
    size_t q = s.find('=');
    if (q == str::npos) continue;
    str k = trim(s.substr(0, q)), v = conv(trim(s.substr(q + 1)), &bad);
    size_t z;
    while ((z = v.find("\\N")) != str::npos) v.replace(z, 2, "\n");
    if (v.empty()) continue;
    l->t[k] = v;
    n++;
  }
  if (l->t.count("LANGUAGE")) l->name = l->t["LANGUAGE"];
  if (l->name.empty()) l->name = conv(code);
  if (src)
    fprintf(stderr, "language: %s, %d texts%s\n", src, n, bad ? ", unknown characters shown as ?" : "");
}

// Text of a key in one language, or null.
static const str* look(const Lang& l, const str& k) {
  auto i = l.t.find(k);
  return i == l.t.end() ? nullptr : &i->second;
}

// Text of a key in a given language, with {0} {1}... replaced by a.
static str tin(int l, const str& k, std::initializer_list<str> a = {}) {
  const str* s = look(langs[l], k);
  for (int i : {1, 0})
    if (!s) s = look(langs[i], k);
  str o = s ? *s : k;
  int n = 0;
  for (auto& v : a) {
    str h = "{" + std::to_string(n++) + "}";
    size_t p = 0;
    while ((p = o.find(h, p)) != str::npos) {
      o.replace(p, 3, v);
      p += v.size();
    }
  }
  return o;
}
// Text of a key in the current language.
static str t_(const str& k, std::initializer_list<str> a = {}) { return tin(lg, k, a); }

// Index of a language code, or -1.
static int langIdx(const str& c) {
  for (size_t i = 0; i < langs.size(); i++)
    if (langs[i].code == c) return i;
  return -1;
}

// Load the built-in languages, then every lang-xx.txt in the current directory.
static void loadLangs() {
  langFont();
  langs.clear();
  addLang("fr", LANG_FR, nullptr);
  addLang("en", LANG_EN, nullptr);
  vec<str> f;
  if (DIR* d = opendir(".")) {
    while (auto* e = readdir(d)) {
      str n = e->d_name;
      if (n.size() > 9 && n.size() < 30 && n.compare(0, 5, "lang-") == 0 &&
          n.compare(n.size() - 4, 4, ".txt") == 0)
        f.push_back(n);
    }
    closedir(d);
  }
  std::sort(f.begin(), f.end());
  for (auto& n : f)
    if (FILE* o = fopen(n.c_str(), "rb")) {
      str s;
      char b[4096];
      size_t k;
      while ((k = fread(b, 1, 4096, o)) && s.size() < 400000) s.append(b, k);
      fclose(o);
      str c = n.substr(5, n.size() - 9);
      for (char& q : c) q = tolower(q);
      addLang(c, s, n.c_str());
      auto& l = langs[langIdx(c)];
      int miss = 0;
      for (auto& e : langs[1].t)
        if (!l.t.count(e.first)) miss++;
      if (miss) fprintf(stderr, "  %d texts not translated, shown in English\n", miss);
    }
}

// Text scale, reduced if needed so that s fits in w pixels.
static f32 fit(const str& s, f32 k, f32 w) {
  f32 q = tw(s, k);
  return q > w ? k * w / q : k;
}  // shrink a text that is too wide
