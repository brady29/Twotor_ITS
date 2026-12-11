// engine.cpp - see engine.h
#include "engine.h"
#include "data.h"
#include "art.h"
#include "rlgl.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fstream>
#include <map>
#include <random>
#include <set>
#include <sstream>

// ============================================================================
// Small helpers
// ============================================================================
static std::mt19937 gRng{std::random_device{}()};
void SeedRng(unsigned s) { gRng.seed(s); }
float Rand01() { return std::uniform_real_distribution<float>(0.0f, 1.0f)(gRng); }
int RandInt(int lo, int hi) { if (hi <= lo) return lo; return std::uniform_int_distribution<int>(lo, hi)(gRng); }
float Clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
float EaseOut(float t) { t = Clamp01(t); return 1 - (1 - t) * (1 - t) * (1 - t); }
Color Fade2(Color c, float a) { c.a = (unsigned char)(c.a * Clamp01(a)); return c; }
Color Mix(Color a, Color b, float t) {
  t = Clamp01(t);
  return Color{(unsigned char)(a.r + (b.r - a.r) * t), (unsigned char)(a.g + (b.g - a.g) * t),
               (unsigned char)(a.b + (b.b - a.b) * t), (unsigned char)(a.a + (b.a - a.a) * t)};
}
std::string Fmt(const char* fmt, ...) {
  char buf[2048];
  va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
  return std::string(buf);
}
std::string Ascii(const std::string& in) {
  // The built-in font is ASCII-ish, so map common "smart" punctuation down.
  static const std::pair<const char*, const char*> map[] = {
      {"\xE2\x80\x98", "'"}, {"\xE2\x80\x99", "'"}, {"\xE2\x80\x9C", "\""}, {"\xE2\x80\x9D", "\""},
      {"\xE2\x80\x93", "-"}, {"\xE2\x80\x94", " - "}, {"\xE2\x80\xA6", "..."}, {"\xE2\x86\x92", "->"},
      {"\xE2\x89\x88", "~"}, {"\xE2\x89\xA5", ">="}, {"\xE2\x89\xA4", "<="}, {"\xC3\x97", "x"},
      {"\xC2\xB7", "-"}, {"\xE2\x88\x9E", "infinity"}, {"\xC2\xA0", " "}, {"\xE2\x82\xAC", "EUR "},
      {"\xC3\xA6", "ae"}, {"\xC3\xA9", "e"}, {"\xE2\x80\xA2", "-"}, {"\xE2\x88\x92", "-"}};
  std::string s = in;
  for (auto& m : map) {
    size_t pos = 0; std::string from = m.first;
    while ((pos = s.find(from, pos)) != std::string::npos) { s.replace(pos, from.size(), m.second); pos += strlen(m.second); }
  }
  std::string out;
  for (unsigned char c : s) out += (c < 128) ? (char)c : '?';
  return out;
}

// ============================================================================
// App state
// ============================================================================
static float gScale = 1; static Vector2 gOff{0, 0};
static double gTime = 0;
static bool gQuit = false;
static bool gScripted = false;
static float gFade = 0;
static std::vector<std::unique_ptr<Scene>> gStack;
struct SceneOp { int kind; Scene* s; int depth; };
static std::vector<SceneOp> gOps;

// ---- scripted input -------------------------------------------------------
struct ScriptCmd { std::string op; std::vector<std::string> args; std::string rest; };
static std::vector<ScriptCmd> gScript; static size_t gPc = 0; static int gWait = 0;
static std::set<int> sPressed; static std::map<int, int> sHold;
static Vector2 sMouse{640, 360}, sPrevMouse{640, 360}; static bool sClick = false, sMouseDown = false, sMouseRel = false;
static std::deque<int> sChars; static std::string sCmd; static std::string gShotDir = "shots"; static std::string gShotPending;
static bool gEatClick = false, gEatKeys = false; static bool gCaptured = false;

static int KeyFromName(const std::string& n) {
  static const std::map<std::string, int> m = {
      {"ENTER", KEY_ENTER}, {"SPACE", KEY_SPACE}, {"ESC", KEY_ESCAPE}, {"UP", KEY_UP}, {"DOWN", KEY_DOWN},
      {"LEFT", KEY_LEFT}, {"RIGHT", KEY_RIGHT}, {"TAB", KEY_TAB}, {"BACKSPACE", KEY_BACKSPACE},
      {"SEMICOLON", KEY_SEMICOLON}, {"F1", KEY_F1}, {"PGDN", KEY_PAGE_DOWN}, {"PGUP", KEY_PAGE_UP}};
  auto it = m.find(n); if (it != m.end()) return it->second;
  if (n.size() == 1) { char c = n[0]; if (c >= 'a' && c <= 'z') c = (char)(c - 32); return (int)c; }
  return 0;
}
static void LoadScript(const std::string& path) {
  std::ifstream f(path); std::string line;
  while (std::getline(f, line)) {
    if (line.empty() || line[0] == '#') continue;
    std::istringstream ss(line); ScriptCmd c; ss >> c.op; std::string a;
    std::getline(ss, c.rest); if (!c.rest.empty() && c.rest[0] == ' ') c.rest.erase(0, 1);
    std::istringstream s2(c.rest); while (s2 >> a) c.args.push_back(a);
    gScript.push_back(c);
  }
  gScripted = true;
}
static void ScriptStep() {
  sPressed.clear(); sClick = false; sCmd.clear(); sMouseRel = false;
  if (sMouseDown) { sMouseDown = false; sMouseRel = true; }
  for (auto it = sHold.begin(); it != sHold.end();) { if (--it->second <= 0) it = sHold.erase(it); else ++it; }
  if (gWait > 0) { gWait--; return; }
  while (gPc < gScript.size()) {
    const ScriptCmd& c = gScript[gPc++];
    auto arg = [&](size_t i) { return i < c.args.size() ? c.args[i] : std::string(); };
    if (c.op == "wait") { gWait = std::max(0, atoi(arg(0).c_str()) - 1); return; }
    if (c.op == "key") { sPressed.insert(KeyFromName(arg(0))); return; }
    if (c.op == "hold") { sHold[KeyFromName(arg(0))] = atoi(arg(1).c_str()); gWait = atoi(arg(1).c_str()); return; }
    if (c.op == "move") { sMouse = Vector2{(float)atof(arg(0).c_str()), (float)atof(arg(1).c_str())}; continue; }
    if (c.op == "click") {
      if (c.args.size() >= 2) sMouse = Vector2{(float)atof(arg(0).c_str()), (float)atof(arg(1).c_str())};
      sClick = true; sMouseDown = true; return;
    }
    if (c.op == "type") { for (char ch : c.rest) sChars.push_back((int)ch); return; }
    if (c.op == "cmd") { sCmd = arg(0); return; }
    if (c.op == "shot") { gShotPending = arg(0); return; }
    if (c.op == "quit") { gQuit = true; return; }
  }
  if (gPc >= gScript.size()) gQuit = true;
}

namespace In {
bool Scripted() { return gScripted; }
bool Pressed(int key) { if (gEatKeys) return false; return gScripted ? sPressed.count(key) > 0 : IsKeyPressed(key); }
bool Down(int key) { return gScripted ? (sHold.count(key) > 0 || sPressed.count(key) > 0) : IsKeyDown(key); }
bool AnyKeyRepeat(int key) { if (gScripted) return sPressed.count(key) > 0; return IsKeyPressed(key) || IsKeyPressedRepeat(key); }
Vector2 Mouse() {
  if (gScripted) return sMouse;
  Vector2 m = GetMousePosition();
  return Vector2{(m.x - gOff.x) / gScale, (m.y - gOff.y) / gScale};
}
bool Click() { if (gEatClick) return false; return gScripted ? sClick : IsMouseButtonPressed(MOUSE_BUTTON_LEFT); }
bool MouseDown() { return gScripted ? sMouseDown : IsMouseButtonDown(MOUSE_BUTTON_LEFT); }
bool MouseReleased() { return gScripted ? sMouseRel : IsMouseButtonReleased(MOUSE_BUTTON_LEFT); }
float Wheel() { return gScripted ? 0.0f : GetMouseWheelMove(); }
int PopChar() {
  if (gScripted) { if (sChars.empty()) return 0; int c = sChars.front(); sChars.pop_front(); return c; }
  return GetCharPressed();
}
bool Accept() { return Pressed(KEY_ENTER) || Pressed(KEY_SPACE) || Pressed(KEY_KP_ENTER); }
bool Back() { return Pressed(KEY_ESCAPE); }
bool Cmd(const char* name) { return gScripted && sCmd == name; }
bool Moved() { Vector2 d = Delta(); return fabsf(d.x) + fabsf(d.y) > 0.01f || Click(); }
void EatClick() { gEatClick = true; }
void EatKeys() { gEatKeys = true; }
void Capture(bool on) {
  if (on == gCaptured) return;
  gCaptured = on;
  if (gScripted) return;
  if (on) DisableCursor(); else EnableCursor();
}
Vector2 Delta() {
  if (gScripted) return Vector2{sMouse.x - sPrevMouse.x, sMouse.y - sPrevMouse.y};
  Vector2 d = GetMouseDelta();
  return Vector2{d.x / gScale, d.y / gScale};
}
}

// ============================================================================
// Text
// ============================================================================
static Font gFont;
static float Spacing(float size) { return size / 10.0f; }
float TextW(const std::string& s, float size) { return MeasureTextEx(gFont, s.c_str(), size, Spacing(size)).x; }
void Text(const std::string& s, float x, float y, float size, Color c) {
  DrawTextEx(gFont, s.c_str(), Vector2{(float)(int)x, (float)(int)y}, size, Spacing(size), c);
}
void TextC(const std::string& s, float cx, float y, float size, Color c) { Text(s, cx - TextW(s, size) / 2, y, size, c); }
void TextR(const std::string& s, float rx, float y, float size, Color c) { Text(s, rx - TextW(s, size), y, size, c); }
std::vector<std::string> Wrap(const std::string& s, float maxW, float size) {
  std::vector<std::string> lines; std::string line, word;
  auto flushWord = [&]() {
    if (word.empty()) return;
    std::string trial = line.empty() ? word : line + " " + word;
    if (!line.empty() && TextW(trial, size) > maxW) { lines.push_back(line); line = word; }
    else line = trial;
    word.clear();
  };
  for (char ch : s) {
    if (ch == ' ') flushWord();
    else if (ch == '\n') { flushWord(); lines.push_back(line); line.clear(); }
    else word += ch;
  }
  flushWord();
  if (!line.empty() || lines.empty()) lines.push_back(line);
  return lines;
}
static float LineH(float size) { return size * 1.3f; }
float TextBoxH(const std::string& s, float w, float size) { return Wrap(s, w, size).size() * LineH(size); }
float TextBox(const std::string& s, Rectangle r, float size, Color c, bool center, int maxChars) {
  auto lines = Wrap(s, r.width, size);
  float y = r.y; int used = 0;
  for (auto& l : lines) {
    std::string d = l;
    if (maxChars >= 0) {
      int left = maxChars - used;
      if (left <= 0) d.clear(); else if ((int)d.size() > left) d = d.substr(0, left);
      used += (int)l.size() + 1;
    }
    if (!d.empty()) { if (center) Text(d, r.x + (r.width - TextW(l, size)) / 2, y, size, c); else Text(d, r.x, y, size, c); }
    y += LineH(size);
  }
  return y - r.y;
}

// ============================================================================
// UI
// ============================================================================
void Panel(Rectangle r, Color fill, Color border, float round) {
  DrawRectangleRounded(r, round, 6, fill);
  if (border.a > 0) DrawRectangleRoundedLinesEx(r, round, 6, 2, border);
}
bool Hover(Rectangle r) { return CheckCollisionPointRec(In::Mouse(), r); }
bool Button(Rectangle r, const std::string& label, float size, Color accent, bool enabled, int hotkey) {
  bool hov = enabled && Hover(r);
  Color fill = enabled ? (hov ? Mix(Pal::PanelHi, accent, 0.28f) : Pal::PanelHi) : Color{22, 28, 26, 255};
  Color border = enabled ? (hov ? accent : Mix(Pal::Line, accent, 0.35f)) : Color{40, 48, 44, 255};
  Rectangle rr = r; if (hov && In::MouseDown()) { rr.y += 2; }
  DrawRectangleRounded(Rectangle{r.x, r.y + 4, r.width, r.height}, 0.25f, 6, Color{0, 0, 0, 90});
  DrawRectangleRounded(rr, 0.25f, 6, fill);
  DrawRectangleRoundedLinesEx(rr, 0.25f, 6, 2, border);
  float sz = size; while (sz > 12 && TextW(label, sz) > r.width - 16) sz -= 2;
  TextC(label, rr.x + rr.width / 2, rr.y + (rr.height - sz) / 2, sz, enabled ? Pal::Text : Pal::Dim);
  bool fire = enabled && ((hov && In::Click()) || (hotkey && In::Pressed(hotkey)));
  if (fire) { Audio::Play(Sfx::Select); In::EatClick(); }
  return fire;
}
void Bar(Rectangle r, float frac, Color fill, Color back) {
  DrawRectangleRounded(r, 0.5f, 6, back);
  frac = Clamp01(frac);
  if (frac > 0.005f) DrawRectangleRounded(Rectangle{r.x + 2, r.y + 2, (r.width - 4) * frac, r.height - 4}, 0.5f, 6, fill);
  DrawRectangleRoundedLinesEx(r, 0.5f, 6, 2, Color{255, 255, 255, 60});
}
void StarShape(float cx, float cy, float r, Color c) {
  Vector2 pts[10];
  for (int i = 0; i < 10; i++) {
    float a = -PI / 2 + i * PI / 5; float rr = (i % 2 == 0) ? r : r * 0.45f;
    pts[i] = Vector2{cx + cosf(a) * rr, cy + sinf(a) * rr};
  }
  for (int i = 0; i < 10; i++) DrawTriangle(Vector2{cx, cy}, pts[(i + 1) % 10], pts[i], c);
}
void Stars(float cx, float y, int n, float size) {
  for (int i = 0; i < 3; i++) StarShape(cx + (i - 1) * size * 2.4f, y, size, i < n ? Pal::Gold : Color{60, 70, 66, 255});
}
void KeyHint(const std::string& s) { TextC(s, VW / 2.0f, VH - 26, 16, Pal::Dim); }
void ScissorOn(Rectangle r) {
  BeginScissorMode((int)(gOff.x + r.x * gScale), (int)(gOff.y + r.y * gScale), (int)(r.width * gScale), (int)(r.height * gScale));
}
void ScissorOff() { EndScissorMode(); }

// ============================================================================
// Effects
// ============================================================================
namespace Fx {
struct P { Vector2 p, v; Color c; float life, max, size; };
struct FT { std::string s; Vector2 p; Color c; float life, size; };
static std::vector<P> ps; static std::vector<FT> fts;
static float shake = 0; static Color flashC{0, 0, 0, 0}; static float flashT = 0, flashMax = 1;
static std::string toastWho, toastText; static float toastT = 0;
void Clear() { ps.clear(); fts.clear(); shake = 0; flashT = 0; }
void Shake(float a) { shake = std::max(shake, a); }
void Flash(Color c, float secs) { flashC = c; flashT = flashMax = secs; }
void Burst(Vector2 p, Color c, int n, float speed) {
  for (int i = 0; i < n; i++) {
    float a = Rand01() * 2 * PI, sp = speed * (0.3f + Rand01());
    ps.push_back(P{p, Vector2{cosf(a) * sp, sinf(a) * sp - 60}, c, 0.5f + Rand01() * 0.5f, 1.0f, 3 + Rand01() * 5});
    ps.back().max = ps.back().life;
  }
}
void FloatText(const std::string& s, Vector2 p, Color c, float size) { fts.push_back(FT{s, p, c, 1.2f, size}); }
void Toast(const std::string& who, const std::string& text) { toastWho = who; toastText = text; toastT = 5.0f; Audio::Play(Sfx::Pop, 0.8f, 0.6f); }
void Update(float dt) {
  shake = std::max(0.0f, shake - dt * 40);
  if (flashT > 0) flashT -= dt;
  if (toastT > 0) toastT -= dt;
  for (auto& p : ps) { p.life -= dt; p.v.y += 520 * dt; p.p.x += p.v.x * dt; p.p.y += p.v.y * dt; }
  ps.erase(std::remove_if(ps.begin(), ps.end(), [](const P& p) { return p.life <= 0; }), ps.end());
  for (auto& f : fts) { f.life -= dt; f.p.y -= 50 * dt; }
  fts.erase(std::remove_if(fts.begin(), fts.end(), [](const FT& f) { return f.life <= 0; }), fts.end());
}
Vector2 Offset() {
  if (shake <= 0.01f) return Vector2{0, 0};
  return Vector2{(Rand01() - 0.5f) * 2 * shake, (Rand01() - 0.5f) * 2 * shake};
}
void Draw() {
  for (auto& p : ps) { float a = p.life / p.max; DrawRectanglePro(Rectangle{p.p.x, p.p.y, p.size, p.size}, Vector2{p.size / 2, p.size / 2}, p.life * 400, Fade2(p.c, a)); }
  for (auto& f : fts) {
    float a = Clamp01(f.life / 0.5f);
    TextC(f.s, f.p.x + 2, f.p.y + 2, f.size, Fade2(BLACK, a * 0.7f)); TextC(f.s, f.p.x, f.p.y, f.size, Fade2(f.c, a));
  }
}
void DrawOverlay() {
  if (flashT > 0) DrawRectangle(-50, -50, VW + 100, VH + 100, Fade2(flashC, 0.45f * flashT / flashMax));
  if (toastT > 0) {
    float in = EaseOut(Clamp01((5.0f - toastT) / 0.3f)), out = Clamp01(toastT / 0.3f);
    float w = 470; float h = std::max(74.0f, TextBoxH(toastText, w - 100, 16) + 40);
    float x = VW - (w + 14) * in * out, y = 64;
    Panel(Rectangle{x, y, w, h}, Color{12, 20, 18, 240}, Pal::Green, 0.15f);
    ScissorOn(Rectangle{x + 6, y + 4, 76, h - 8});
    DrawPerson(LookFor(toastWho), x + 44, y + h + 52, 2.6f, 1, 0, (float)gTime, true);
    ScissorOff();
    Text("Jensen H", x + 90, y + 8, 16, Pal::Green);
    TextBox(toastText, Rectangle{x + 90, y + 30, w - 100, h}, 16, Pal::Text);
  }
}
}

// ============================================================================
// Audio
// ============================================================================
namespace Audio {
static const int SR = 22050;
static Sound sounds[(int)Sfx::COUNT]; static bool have[(int)Sfx::COUNT]; static Sound hum; static bool haveHum = false; static bool ready = false;
static void Tone(std::vector<float>& b, float t0, float dur, float f0, float f1, int type, float vol) {
  int s0 = (int)(t0 * SR), n = (int)(dur * SR);
  if ((int)b.size() < s0 + n) b.resize(s0 + n, 0.0f);
  float ph = 0; unsigned lf = 0xACE1u + (unsigned)(f0 * 7);
  for (int i = 0; i < n; i++) {
    float t = (float)i / n; float f = f0 + (f1 - f0) * t; ph += f / SR; if (ph > 1) ph -= 1;
    float v = 0;
    if (type == 0) v = sinf(ph * 2 * PI);
    else if (type == 1) v = ph < 0.5f ? 0.6f : -0.6f;
    else if (type == 2) v = (ph * 2 - 1) * 0.6f;
    else if (type == 3) v = fabsf(ph * 4 - 2) - 1;
    else { lf = lf * 1664525u + 1013904223u; v = ((lf >> 16) & 0x7fff) / 16384.0f - 1.0f; }
    float env = std::min(1.0f, i / (0.005f * SR)) * powf(1 - t, 1.5f);
    b[s0 + i] += v * env * vol;
  }
}
static Sound Make(const std::vector<float>& b) {
  std::vector<short> pcm(b.size());
  for (size_t i = 0; i < b.size(); i++) { float v = b[i]; v = v > 1 ? 1 : (v < -1 ? -1 : v); pcm[i] = (short)(v * 30000); }
  Wave w{}; w.frameCount = (unsigned)pcm.size(); w.sampleRate = SR; w.sampleSize = 16; w.channels = 1; w.data = pcm.data();
  return LoadSoundFromWave(w);
}
void Init() {
  InitAudioDevice();
  ready = IsAudioDeviceReady();
  if (!ready) return;
  auto def = [](Sfx s, const std::function<void(std::vector<float>&)>& fn) {
    std::vector<float> b; fn(b); sounds[(int)s] = Make(b); have[(int)s] = true;
  };
  def(Sfx::Blip, [](auto& b) { Tone(b, 0, 0.05f, 700, 700, 1, 0.25f); });
  def(Sfx::Select, [](auto& b) { Tone(b, 0, 0.06f, 660, 660, 1, 0.25f); Tone(b, 0.05f, 0.09f, 990, 990, 1, 0.25f); });
  def(Sfx::Back, [](auto& b) { Tone(b, 0, 0.06f, 500, 500, 1, 0.22f); Tone(b, 0.05f, 0.09f, 330, 330, 1, 0.22f); });
  def(Sfx::Correct, [](auto& b) { Tone(b, 0, 0.10f, 523, 523, 3, 0.4f); Tone(b, 0.08f, 0.10f, 659, 659, 3, 0.4f); Tone(b, 0.16f, 0.22f, 784, 784, 3, 0.45f); Tone(b, 0.16f, 0.22f, 1568, 1568, 0, 0.15f); });
  def(Sfx::Wrong, [](auto& b) { Tone(b, 0, 0.16f, 196, 170, 2, 0.4f); Tone(b, 0.14f, 0.30f, 147, 110, 2, 0.45f); });
  def(Sfx::Hit, [](auto& b) { Tone(b, 0, 0.12f, 0, 0, 4, 0.45f); Tone(b, 0, 0.16f, 180, 60, 0, 0.6f); });
  def(Sfx::BigHit, [](auto& b) { Tone(b, 0, 0.3f, 0, 0, 4, 0.5f); Tone(b, 0, 0.4f, 140, 40, 0, 0.7f); Tone(b, 0.05f, 0.25f, 300, 90, 2, 0.25f); });
  def(Sfx::Hurt, [](auto& b) { Tone(b, 0, 0.25f, 400, 120, 1, 0.3f); Tone(b, 0, 0.1f, 0, 0, 4, 0.3f); });
  def(Sfx::Win, [](auto& b) { float n[] = {523, 659, 784, 1047}; for (int i = 0; i < 4; i++) Tone(b, i * 0.11f, 0.16f, n[i], n[i], 3, 0.4f); Tone(b, 0.44f, 0.6f, 1047, 1047, 3, 0.35f); Tone(b, 0.44f, 0.6f, 784, 784, 3, 0.25f); Tone(b, 0.44f, 0.6f, 659, 659, 3, 0.25f); });
  def(Sfx::Lose, [](auto& b) { float n[] = {392, 370, 330, 262}; for (int i = 0; i < 4; i++) Tone(b, i * 0.18f, 0.26f, n[i], n[i], 2, 0.3f); });
  def(Sfx::Talk, [](auto& b) { Tone(b, 0, 0.035f, 420, 440, 3, 0.25f); });
  def(Sfx::Pop, [](auto& b) { Tone(b, 0, 0.08f, 300, 900, 0, 0.4f); });
  def(Sfx::Fanfare, [](auto& b) { float n[] = {392, 523, 659, 784, 659, 784, 1047}; float t = 0; for (int i = 0; i < 7; i++) { float d = (i == 6) ? 0.7f : 0.13f; Tone(b, t, d + 0.05f, n[i], n[i], 3, 0.38f); Tone(b, t, d + 0.05f, n[i] / 2, n[i] / 2, 1, 0.12f); t += d; } });
  def(Sfx::Tick, [](auto& b) { Tone(b, 0, 0.02f, 1200, 1200, 1, 0.2f); });
  def(Sfx::Whoosh, [](auto& b) { Tone(b, 0, 0.3f, 0, 0, 4, 0.2f); Tone(b, 0, 0.3f, 200, 900, 0, 0.12f); });
  def(Sfx::Star, [](auto& b) { Tone(b, 0, 0.25f, 1319, 1319, 0, 0.35f); Tone(b, 0.05f, 0.3f, 1976, 1976, 0, 0.25f); });
  def(Sfx::Drop, [](auto& b) { Tone(b, 0, 0.09f, 500, 250, 3, 0.4f); });
  { // server-rack hum: 4 s loop with whole numbers of cycles so it loops cleanly
    int n = SR * 4; std::vector<float> b(n);
    for (int i = 0; i < n; i++) {
      float t = (float)i / SR;
      float v = 0.5f * sinf(2 * PI * 55 * t) + 0.25f * sinf(2 * PI * 110 * t) + 0.10f * sinf(2 * PI * 165 * t) + 0.05f * sinf(2 * PI * 220.5f * t);
      b[i] = v * (0.75f + 0.25f * sinf(2 * PI * 0.5f * t)) * 0.5f;
    }
    hum = Make(b); haveHum = true;
  }
  Apply();
}
void Apply() { if (!ready) return; SetMasterVolume(save.volume); if (haveHum && !save.hum && IsSoundPlaying(hum)) StopSound(hum); }
void Play(Sfx s, float pitch, float vol) {
  if (!ready || !have[(int)s]) return;
  SetSoundPitch(sounds[(int)s], pitch); SetSoundVolume(sounds[(int)s], vol); PlaySound(sounds[(int)s]);
}
void Update() {
  if (!ready || !haveHum) return;
  if (save.hum && !IsSoundPlaying(hum)) { SetSoundVolume(hum, 0.35f); PlaySound(hum); }
}
void Shutdown() { if (ready) CloseAudioDevice(); }
}

// ============================================================================
// Scene stack + main loop
// ============================================================================
namespace App {
void Push(Scene* s) { gOps.push_back(SceneOp{0, s, 0}); }
void Pop() { gOps.push_back(SceneOp{1, nullptr, 0}); }
void Replace(Scene* s) { gOps.push_back(SceneOp{2, s, 0}); }
void PopTo(int depth) { gOps.push_back(SceneOp{3, nullptr, depth}); }
int Depth() { return (int)gStack.size(); }
void Quit() {
#ifndef __EMSCRIPTEN__
  gQuit = true;
#endif
}
double Time() { return gTime; }
float Scale() { return gScale; }

static void ApplyOps() {
  if (gOps.empty()) return;
  auto ops = gOps; gOps.clear();
  for (auto& op : ops) {
    if (op.kind == 0) gStack.emplace_back(op.s);
    else if (op.kind == 1) { if (!gStack.empty()) gStack.pop_back(); if (!gStack.empty()) gStack.back()->OnResume(); }
    else if (op.kind == 2) { if (!gStack.empty()) gStack.pop_back(); gStack.emplace_back(op.s); }
    else if (op.kind == 3) { while ((int)gStack.size() > op.depth) gStack.pop_back(); if (!gStack.empty()) gStack.back()->OnResume(); }
  }
  gFade = 1.0f; Fx::Clear(); In::Capture(false);
}

static void Frame() {
  float dt = gScripted ? 1.0f / 60.0f : std::min(GetFrameTime(), 0.05f);
  gTime += dt;
  gEatClick = gEatKeys = false;
  if (gScripted) { sPrevMouse = sMouse; ScriptStep(); }
  float sw = (float)GetScreenWidth(), sh = (float)GetScreenHeight();
  gScale = std::min(sw / VW, sh / VH); if (gScale <= 0.01f) gScale = 1;
  gOff = Vector2{(sw - VW * gScale) / 2, (sh - VH * gScale) / 2};
#ifndef __EMSCRIPTEN__
  if (!gScripted && IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();
#endif

  if (!gStack.empty()) gStack.back()->Update(dt);
  if (!gScripted && !gStack.empty()) {
    static bool hidden = false; bool want = gStack.back()->WantsCursorHidden();
    if (want != hidden) {
      hidden = want;
#ifdef __EMSCRIPTEN__
      // raylib's HideCursor() also stops mouse-position updates in the browser, so only restyle the canvas.
      EM_ASM({ Module.canvas.style.cursor = $0 ? 'none' : 'default'; }, want ? 1 : 0);
#else
      if (want) HideCursor(); else ShowCursor();
#endif
    }
  }
  Fx::Update(dt); Audio::Update();
  if (gFade > 0) gFade -= dt * 5;

  BeginDrawing();
  ClearBackground(BLACK);
  Vector2 so = Fx::Offset();
  Camera2D cam{}; cam.offset = Vector2{gOff.x + so.x * gScale, gOff.y + so.y * gScale}; cam.zoom = gScale;
  BeginMode2D(cam);
  if (!gStack.empty()) gStack.back()->Draw();
  Fx::Draw(); Fx::DrawOverlay();
  if (gFade > 0) DrawRectangle(-50, -50, VW + 100, VH + 100, Fade2(BLACK, gFade));
  EndMode2D();
  if (gOff.x > 0.5f) { DrawRectangle(0, 0, (int)gOff.x, (int)sh, BLACK); DrawRectangle((int)(sw - gOff.x), 0, (int)gOff.x + 2, (int)sh, BLACK); }
  if (gOff.y > 0.5f) { DrawRectangle(0, 0, (int)sw, (int)gOff.y, BLACK); DrawRectangle(0, (int)(sh - gOff.y), (int)sw, (int)gOff.y + 2, BLACK); }
  if (!gShotPending.empty()) {
    rlDrawRenderBatchActive();
    int w = GetRenderWidth(), h = GetRenderHeight();
    unsigned char* px = rlReadScreenPixels(w, h);
    Image img{px, w, h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    std::string path = gShotDir + "/" + gShotPending + ".png";
    ExportImage(img, path.c_str()); RL_FREE(px);
    gShotPending.clear();
  }
  EndDrawing();
  ApplyOps();
}
int Run(int argc, char** argv, std::function<Scene*()> first) {
  std::string script; bool windowed = true;
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    if (a == "--script" && i + 1 < argc) script = argv[++i];
    else if (a == "--shots" && i + 1 < argc) gShotDir = argv[++i];
    else if (a == "--seed" && i + 1 < argc) SeedRng((unsigned)atoi(argv[++i]));
  }
  (void)windowed;
  if (!script.empty()) LoadScript(script);
  SetTraceLogLevel(LOG_WARNING);
#ifdef __EMSCRIPTEN__
  unsigned flags = 0;   // the page scales the canvas
#else
  unsigned flags = FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT;
#endif
  if (!gScripted) flags |= FLAG_MSAA_4X_HINT;
  SetConfigFlags(flags);
  InitWindow(VW, VH, "A Day at Novidia - CIS*4300 HCI study game");
  if (!IsWindowReady()) { fprintf(stderr, "Could not open a window (is a display / OpenGL 3.3 available?)\n"); return 1; }
#ifndef __EMSCRIPTEN__
  SetWindowMinSize(640, 360);
#endif
  SetExitKey(KEY_NULL);
#ifndef __EMSCRIPTEN__
  SetTargetFPS(60);   // in the browser requestAnimationFrame paces the loop
#endif
  gFont = GetFontDefault();
  SetTextureFilter(gFont.texture, TEXTURE_FILTER_BILINEAR);
  Audio::Init();
  gStack.emplace_back(first());

#ifdef __EMSCRIPTEN__
  emscripten_set_main_loop(Frame, 0, 1);   // the browser drives the loop; never returns
#else
  while (!gQuit && !WindowShouldClose()) Frame();
#endif
  gStack.clear();
  save.Store();
  Audio::Shutdown();
  CloseWindow();
  return 0;
}
}
