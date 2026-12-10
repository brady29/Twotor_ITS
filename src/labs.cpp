// labs.cpp - hands-on mini-games: Fitts Range, Hick Reaction, Deadline Dash, Heuristic Bug Hunt.
#include "game.h"
#include "minigames.h"
#include <algorithm>
#include <cmath>

namespace {

struct MiniBase : Scene {
  std::function<void(float)> onDone; PauseMenu pause; float t = 0;
  explicit MiniBase(std::function<void(float)> cb) : onDone(std::move(cb)) {}
  void Leave(float score) { if (onDone) onDone(score); App::Pop(); }
  // true when the scene should skip the rest of its update this frame
  bool PauseStep(bool canPause) {
    if (pause.open) { int r = pause.Update(); if (r == 1) Leave(-1); return true; }
    if (canPause && In::Back()) { pause.Open("PAUSED", {"Resume", "Quit mini-game"}); return true; }
    return false;
  }
};

float DrawFacts(const char* key, float x, float y, float w, float size) {
  auto it = db.texts.find(key); if (it == db.texts.end()) return y;
  for (auto& s : it->second) { DrawCircle((int)x + 4, (int)(y + size * 0.5f), 3, Pal::Green); y += TextBox(s, Rectangle{x + 16, y, w - 16, 300}, size, Pal::Text) + 8; }
  return y;
}
void DrawCursor(Vector2 p) {
  Tri(Vector2{p.x, p.y}, Vector2{p.x, p.y + 20}, Vector2{p.x + 14, p.y + 14}, BLACK);
  Tri(Vector2{p.x + 2, p.y + 4}, Vector2{p.x + 2, p.y + 16}, Vector2{p.x + 10, p.y + 13}, RAYWHITE);
}
// least-squares fit y = a + b*x; returns false if not enough spread
bool Fit(const std::vector<float>& xs, const std::vector<float>& ys, float& a, float& b) {
  int n = (int)xs.size(); if (n < 2) return false;
  float sx = 0, sy = 0, sxx = 0, sxy = 0; for (int i = 0; i < n; i++) { sx += xs[i]; sy += ys[i]; sxx += xs[i] * xs[i]; sxy += xs[i] * ys[i]; }
  float den = n * sxx - sx * sx; if (fabsf(den) < 1e-4f) return false;
  b = (n * sxy - sx * sy) / den; a = (sy - b * sx) / n; return true;
}

// =============================================================================
// Fitts Range
// =============================================================================
struct FTrial { float hx, hy, tx, ty, tw, th; bool edge; const char* title; const char* note; };
const FTrial kF[] = {
    {200, 290, 500, 290, 40, 40, false, "Baseline", "The lecture's example: D=300, W=40 gives ID = log2(8.5), about 3.1."},
    {120, 290, 720, 290, 40, 40, false, "Twice as far", "Doubling the distance adds about 1 to ID: D=600, W=40 gives ID = 4. Slower."},
    {120, 290, 720, 290, 80, 80, false, "Far, but bigger", "D=600, W=80: the same D/W ratio as the baseline, so ID is back to about 3.1. A larger far target compensates."},
    {360, 290, 510, 290, 20, 20, false, "Close, but tiny", "D=150, W=20: the ratio is 7.5 again, so the ID equals the baseline. The D/W ratio decides the time, not D or W alone."},
    {300, 290, 500, 290, 160, 160, false, "Big and close", "A very low ID. Making a large target even larger helps little; making a SMALL target larger helps a lot."},
    {300, 290, 870, 290, 20, 110, true, "Screen edge", "The cursor stops at the edge, so you cannot overshoot: effective W is infinite, D/W -> 0 and ID -> 0. Just throw the mouse at it."},
    {520, 340, 14, 14, 28, 28, true, "Screen corner", "A corner is an edge in two directions. That is why a corner X is the fastest target of all, even though it is small."},
    {440, 470, 440, 170, 300, 24, false, "Wide target, from below", "It LOOKS big, but you moved vertically, so W is its height (24), not its width (300). W is measured along the direction of movement."},
    {90, 170, 540, 170, 300, 24, false, "Same target, from the side", "Now you move horizontally, so W is the full 300: same target, much lower ID. Grow the dimension along the movement direction."},
    {90, 480, 790, 480, 16, 16, false, "Far and tiny", "The hardest shot here: one fast ballistic move, then slow corrections. Small targets need more corrections."},
};
const int kFN = (int)(sizeof(kF) / sizeof(kF[0]));

struct FittsScene : MiniBase {
  enum Phase { Intro, Home, Go, Result, Summary } phase = Intro;
  int ti = 0, misses = 0, missesThis = 0; float phaseT = 0, timer = 0, missFlash = 0; std::vector<float> times;
  Rectangle A{40, 96, 880, 580};
  explicit FittsScene(std::function<void(float)> cb) : MiniBase(std::move(cb)) {}
  bool WantsCursorHidden() override { return (phase == Home || phase == Go || phase == Result) && !pause.open && CheckCollisionPointRec(In::Mouse(), Rectangle{A.x - 40, A.y - 40, A.width + 80, A.height + 80}); }
  Vector2 Cur() const { Vector2 m = In::Mouse(); return Vector2{std::min(std::max(m.x, A.x), A.x + A.width - 1), std::min(std::max(m.y, A.y), A.y + A.height - 1)}; }
  Rectangle TRect(const FTrial& f) const { return Rectangle{A.x + f.tx - f.tw / 2, A.y + f.ty - f.th / 2, f.tw, f.th}; }
  static float Dist(const FTrial& f) { return hypotf(f.tx - f.hx, f.ty - f.hy); }
  static float Width(const FTrial& f) {   // extent of the target along the line of movement
    float dx = fabsf(f.tx - f.hx), dy = fabsf(f.ty - f.hy), d = hypotf(dx, dy); if (d < 1) return f.tw;
    float c = dx / d, s = dy / d; float a = c > 0.001f ? f.tw / c : 1e9f, b = s > 0.001f ? f.th / s : 1e9f; return std::min(a, b);
  }
  static float Id(const FTrial& f) { return f.edge ? 0.0f : log2f(1 + Dist(f) / Width(f)); }
  float Score() const { return std::max(40.0f, 100.0f - misses * 5.0f); }
  void Hit(float secs) {
    times.push_back(secs); phase = Result; phaseT = 0; Audio::Play(Sfx::Correct, 1.1f);
    Rectangle r = TRect(kF[ti]); Fx::Burst(Vector2{r.x + r.width / 2, r.y + r.height / 2}, Pal::Gold, 16);
  }
  void Next() {
    ti++; phaseT = 0;
    if (ti >= kFN) { phase = Summary; MiniFinish("fitts", Score(), 150); Audio::Play(Sfx::Win, 1.1f, 0.7f); } else phase = Home;
  }
  void Update(float dt) override {
    t += dt; phaseT += dt; if (missFlash > 0) missFlash -= dt * 3;
    if (PauseStep(phase != Summary)) return;
    Vector2 c = Cur();
    if (phase == Intro) { if (phaseT > 0.2f && (In::Accept() || In::Click() || In::Cmd("next"))) { In::EatClick(); phase = Home; phaseT = 0; Audio::Play(Sfx::Select); } }
    else if (phase == Home) {
      const FTrial& f = kF[ti]; Vector2 h{A.x + f.hx, A.y + f.hy};
      if ((In::Click() && hypotf(c.x - h.x, c.y - h.y) <= 20) || In::Cmd("next")) { phase = Go; phaseT = 0; timer = 0; missesThis = 0; Audio::Play(Sfx::Tick); }
    } else if (phase == Go) {
      timer += dt; const FTrial& f = kF[ti];
      if (In::Cmd("next")) { Hit(0.25f + 0.16f * Id(f) + Rand01() * 0.05f); return; }
      if (In::Click()) {
        if (CheckCollisionPointRec(c, TRect(f))) Hit(timer);
        else { misses++; missesThis++; missFlash = 1; Audio::Play(Sfx::Wrong, 1.2f, 0.6f); }
      }
    } else if (phase == Result) {
      if (phaseT > 0.25f && (In::Accept() || In::Click() || In::Cmd("next"))) { In::EatClick(); Next(); }
    } else {
      if (In::Pressed(KEY_R)) { times.clear(); ti = 0; misses = 0; phase = Home; phaseT = 0; return; }
      if (phaseT > 0.4f && (In::Accept() || In::Back() || In::Cmd("next"))) Leave(Score());
    }
  }
  void DrawPlot(Rectangle r) {
    Panel(r, Color{12, 22, 20, 255}, Pal::Line, 0.03f);
    float x0 = r.x + 62, y0 = r.y + r.height - 44, w = r.width - 86, h = r.height - 84;
    float maxMs = 600; for (float s : times) maxMs = std::max(maxMs, s * 1000 + 100);
    DrawLineEx(Vector2{x0, y0}, Vector2{x0 + w, y0}, 2, Pal::Dim); DrawLineEx(Vector2{x0, y0}, Vector2{x0, y0 - h}, 2, Pal::Dim);
    for (int i = 0; i <= 6; i++) { float x = x0 + w * i / 6.0f; DrawLine((int)x, (int)y0, (int)x, (int)y0 + 5, Pal::Dim); TextC(Fmt("%d", i), x, y0 + 8, 12, Pal::Dim); }
    TextC("index of difficulty  ID = log2(1 + D/W)  (bits)", x0 + w / 2, y0 + 24, 12, Pal::Dim);
    for (int i = 0; i <= 4; i++) { float ms = maxMs * i / 4.0f, y = y0 - h * i / 4.0f; DrawLine((int)x0 - 5, (int)y, (int)(x0 + w), (int)y, Fade2(Pal::Dim, 0.15f)); TextR(Fmt("%d", (int)ms), x0 - 8, y - 6, 12, Pal::Dim); }
    Text("ms", r.x + 14, r.y + 12, 12, Pal::Dim);
    std::vector<float> xs, ys; for (int i = 0; i < (int)times.size() && i < kFN; i++) if (!kF[i].edge) { xs.push_back(Id(kF[i])); ys.push_back(times[i] * 1000); }
    float a = 0, b = 0;
    if (Fit(xs, ys, a, b)) {
      DrawLineEx(Vector2{x0, y0 - h * Clamp01(a / maxMs)}, Vector2{x0 + w, y0 - h * Clamp01((a + b * 6) / maxMs)}, 2, Fade2(Pal::Green, 0.7f));
      Text(Fmt("your fit:  T = %d + %d * ID  ms", (int)a, (int)b), x0 + 10, r.y + 12, 14, Pal::Green);
    }
    for (int i = 0; i < (int)times.size() && i < kFN; i++) {
      float x = x0 + w * Clamp01(Id(kF[i]) / 6.0f), y = y0 - h * Clamp01(times[i] * 1000 / maxMs); Color col = kF[i].edge ? Pal::Gold : Pal::Blue;
      DrawCircle((int)x, (int)y, 9, col); TextC(Fmt("%d", i + 1), x, y - 6, 12, Pal::Ink);
    }
  }
  void Draw() override {
    ClearBackground(Pal::Bg);
    DrawHeader("FITTS RANGE", phase == Intro || phase == Summary ? "" : Fmt("Target %d / %d    misses %d", ti + 1, kFN, misses));
    if (phase == Intro) {
      Panel(Rectangle{170, 110, 940, 500}, Pal::Panel, Pal::Green, 0.04f);
      TextC("FITTS' LAW:  T = a + b * log2(1 + D/W)", VW / 2.0f, 138, 30, Pal::Green);
      float y = 196;
      y += TextBox("D is the distance to the target's centre. W is the target's width ALONG the direction you are moving. log2(1 + D/W) is the index of difficulty (ID).", Rectangle{220, y, 840, 200}, 20, Pal::Text, true) + 18;
      y += TextBox("Each round: click the green HOME dot, then hit the gold target as fast as you can. Watch the live ID readout, and notice which shots feel easy.", Rectangle{220, y, 840, 200}, 20, Pal::Text, true) + 18;
      y += TextBox("The dark box is a pretend screen: your cursor cannot leave it. Remember that when a target sits on its edge.", Rectangle{220, y, 840, 200}, 20, Pal::Gold, true) + 18;
      TextC("ENTER or click to start", VW / 2.0f, 560, 20, fmodf(t, 1) < 0.6f ? Pal::Green : Pal::GreenDim);
      return;
    }
    if (phase == Summary) {
      DrawPlot(Rectangle{40, 80, 640, 400});
      Panel(Rectangle{700, 80, 540, 590}, Pal::Panel, Pal::Green, 0.03f);
      Text("WHAT YOU JUST FELT", 722, 96, 20, Pal::Green);
      DrawFacts("fitts_takeaways", 722, 132, 500, 16);
      Panel(Rectangle{40, 496, 640, 174}, Pal::Panel, Pal::Line, 0.05f);
      Text("Gold dots are the edge and corner targets (ID -> 0).", 60, 512, 16, Pal::Gold);
      if (times.size() >= 9) {
        Text(Fmt("Wide target from below (W = 24):  %d ms", (int)(times[7] * 1000)), 60, 542, 16, Pal::Text);
        Text(Fmt("Same target from the side (W = 300):  %d ms", (int)(times[8] * 1000)), 60, 566, 16, Pal::Text);
        Text(Fmt("Baseline %d ms   vs   far-but-bigger %d ms  (same ID)", (int)(times[0] * 1000), (int)(times[2] * 1000)), 60, 590, 16, Pal::Text);
      }
      Text(Fmt("Misses: %d     Score: %d", misses, (int)Score()), 60, 626, 20, Pal::Green);
      KeyHint("ENTER: done     R: run it again");
      return;
    }
    const FTrial& f = kF[ti];
    // the pretend screen
    DrawRectangleRec(A, Color{6, 11, 10, 255});
    for (int gx = 0; gx <= 880; gx += 80) DrawLine((int)A.x + gx, (int)A.y, (int)A.x + gx, (int)(A.y + A.height), Color{16, 28, 25, 255});
    for (int gy = 0; gy <= 580; gy += 80) DrawLine((int)A.x, (int)A.y + gy, (int)(A.x + A.width), (int)A.y + gy, Color{16, 28, 25, 255});
    DrawRectangleLinesEx(Rectangle{A.x - 5, A.y - 5, A.width + 10, A.height + 10}, 5, missFlash > 0 ? Mix(Pal::Line, Pal::Red, missFlash) : Color{70, 96, 86, 255});
    Vector2 h{A.x + f.hx, A.y + f.hy}; Rectangle tr = TRect(f); Vector2 tc{tr.x + tr.width / 2, tr.y + tr.height / 2};
    // distance line
    float dl = hypotf(tc.x - h.x, tc.y - h.y);
    for (float s = 0; s < dl; s += 16) { Vector2 p{h.x + (tc.x - h.x) * s / dl, h.y + (tc.y - h.y) * s / dl}; DrawCircle((int)p.x, (int)p.y, 1.5f, Fade2(Pal::Dim, 0.6f)); }
    bool live = phase == Go;
    DrawRectangleRec(tr, live ? Pal::Gold : Fade2(Pal::Gold, phase == Result ? 0.5f : 0.25f)); DrawRectangleLinesEx(tr, 2, Pal::Gold);
    if (phase == Home) { DrawCircle((int)h.x, (int)h.y, 18 + sinf(t * 6) * 2, Pal::Green); TextC("HOME", h.x, h.y + 26, 14, Pal::Green); }
    else DrawCircleLines((int)h.x, (int)h.y, 16, Fade2(Pal::Green, 0.5f));
    if (phase == Result) TextC(Fmt("%d ms", (int)(times.back() * 1000)), tc.x < A.x + 80 ? tc.x + 70 : (tc.x > A.x + A.width - 90 ? tc.x - 90 : tc.x), tc.y < A.y + 80 ? tc.y + 40 : tc.y - tr.height / 2 - 34, 30, Pal::Gold);
    if (CheckCollisionPointRec(In::Mouse(), Rectangle{A.x - 40, A.y - 40, A.width + 80, A.height + 80}) || In::Scripted()) DrawCursor(Cur());
    // readout
    Rectangle rp{940, 96, 300, 580}; Panel(rp, Pal::Panel, Pal::Line, 0.05f);
    Text(Fmt("%d. %s", ti + 1, f.title), rp.x + 16, rp.y + 14, 20, Pal::Gold);
    float y = rp.y + 54;
    Text(Fmt("D = %d px", (int)(Dist(f) + 0.5f)), rp.x + 16, y, 20, Pal::Text); y += 30;
    if (f.edge) Text("W = infinite (edge)", rp.x + 16, y, 20, Pal::Gold); else Text(Fmt("W = %d px", (int)(Width(f) + 0.5f)), rp.x + 16, y, 20, Pal::Text);
    y += 26; Text("(along the movement)", rp.x + 16, y, 12, Pal::Dim); y += 26;
    Text("ID = log2(1 + D/W)", rp.x + 16, y, 16, Pal::Dim); y += 26;
    if (f.edge) Text("-> 0 bits", rp.x + 16, y, 40, Pal::Green); else Text(Fmt("%.2f bits", Id(f)), rp.x + 16, y, 40, Pal::Green);
    y += 56; DrawLine((int)rp.x + 16, (int)y, (int)(rp.x + rp.width - 16), (int)y, Pal::Line); y += 14;
    if (phase == Home) TextBox("Click the green HOME dot. The target is already showing: plan your shot.", Rectangle{rp.x + 16, y, rp.width - 32, 200}, 16, Pal::Text);
    else if (phase == Go) { Text(Fmt("%d ms", (int)(timer * 1000)), rp.x + 16, y, 30, Pal::Text); if (missesThis) Text(Fmt("missed x%d", missesThis), rp.x + 16, y + 40, 16, Pal::Red); }
    else {
      Text(Fmt("%d ms", (int)(times.back() * 1000)), rp.x + 16, y, 30, Pal::Gold); y += 46;
      y += TextBox(f.note, Rectangle{rp.x + 16, y, rp.width - 32, 300}, 16, Pal::Text) + 14;
      Text("ENTER or click >", rp.x + 16, rp.y + rp.height - 34, 16, fmodf(t, 1) < 0.6f ? Pal::Green : Pal::GreenDim);
    }
    // mini history
    float by = rp.y + rp.height - 76; if (phase != Result) { for (int i = 0; i < (int)times.size(); i++) { float bh = std::min(40.0f, times[i] * 30); DrawRectangle((int)(rp.x + 16 + i * 26), (int)(by + 40 - bh), 20, (int)bh, kF[i].edge ? Pal::Gold : Pal::Blue); } }
    pause.Draw();
  }
};

// =============================================================================
// Hick Reaction
// =============================================================================
struct HRound { int n, trials; bool biased; };
const HRound kH[] = {{1, 5, false}, {2, 6, false}, {4, 6, false}, {8, 8, false}, {8, 12, true}};
const int kHN = 5;
const int kKeys8[8] = {KEY_A, KEY_S, KEY_D, KEY_F, KEY_J, KEY_K, KEY_L, KEY_SEMICOLON};
const char* kLab8[8] = {"A", "S", "D", "F", "J", "K", "L", ";"};

struct HickScene : MiniBase {
  enum Phase { Intro, RoundIntro, Wait, Lit, Show, Summary } phase = Intro;
  int ri = 0, trial = 0, lit = -1, favored = 3, errors = 0; float phaseT = 0, delay = 1, rt = 0, lastRt = 0, msgT = 0; std::string msg;
  std::vector<float> rts[kHN]; std::vector<float> favRt, rareRt; bool lastWasFav = false;
  explicit HickScene(std::function<void(float)> cb) : MiniBase(std::move(cb)) {}
  // the slice of the 8 home-row keys used for n choices
  static int First(int n) { return n == 1 ? 4 : (n == 2 ? 3 : (n == 4 ? 2 : 0)); }
  int Key(int i) const { return kKeys8[First(kH[ri].n) + i]; }
  const char* Lab(int i) const { return kLab8[First(kH[ri].n) + i]; }
  static float Mean(const std::vector<float>& v) { if (v.empty()) return 0; float s = 0; for (float x : v) s += x; return s / v.size(); }
  float Score() const { return std::max(40.0f, 100.0f - errors * 4.0f); }
  void StartWait() { phase = Wait; phaseT = 0; delay = 0.7f + Rand01() * 0.9f; lit = -1; }
  void Record(float secs) {
    rts[ri].push_back(secs); lastRt = secs; if (kH[ri].biased) { if (lastWasFav) favRt.push_back(secs); else rareRt.push_back(secs); }
    Audio::Play(Sfx::Correct, 1.2f, 0.6f); phase = Show; phaseT = 0; trial++;
  }
  void Light() {
    const HRound& r = kH[ri];
    if (r.biased) { lastWasFav = Rand01() < 0.8f; if (lastWasFav) lit = favored; else { do { lit = RandInt(0, r.n - 1); } while (lit == favored); } }
    else lit = RandInt(0, r.n - 1);
    phase = Lit; phaseT = 0; rt = 0; Audio::Play(Sfx::Tick, 1.5f, 0.5f);
  }
  void Update(float dt) override {
    t += dt; phaseT += dt; if (msgT > 0) msgT -= dt;
    if (PauseStep(phase != Summary)) return;
    const HRound& r = kH[std::min(ri, kHN - 1)];
    if (phase == Intro) { if (phaseT > 0.2f && (In::Accept() || In::Click() || In::Cmd("next"))) { In::EatClick(); phase = RoundIntro; phaseT = 0; } }
    else if (phase == RoundIntro) { if (phaseT > 0.2f && (In::Accept() || In::Cmd("next"))) { In::EatKeys(); trial = 0; StartWait(); Audio::Play(Sfx::Select); } }
    else if (phase == Wait) {
      for (int i = 0; i < r.n; i++) if (In::Pressed(Key(i))) { msg = "Too early! Wait for the light."; msgT = 1.2f; Audio::Play(Sfx::Wrong, 1.3f, 0.5f); StartWait(); return; }
      if (phaseT >= delay || In::Cmd("next")) Light();
    } else if (phase == Lit) {
      rt += dt;
      if (In::Cmd("next")) { float base = 0.21f + 0.11f * log2f((float)r.n); if (r.biased) base = lastWasFav ? 0.36f : 0.62f; Record(base + Rand01() * 0.04f); return; }
      for (int i = 0; i < r.n; i++) if (In::Pressed(Key(i))) {
        if (i == lit) Record(rt); else { errors++; msg = "Wrong key - that one does not count."; msgT = 1.2f; Audio::Play(Sfx::Wrong); Fx::Shake(4); StartWait(); }
        return;
      }
      if (rt > 4) { msg = "Too slow - try again."; msgT = 1.2f; StartWait(); }
    } else if (phase == Show) {
      if (phaseT > 0.45f) {
        if (trial >= r.trials) { ri++; phaseT = 0; if (ri >= kHN) { ri = kHN - 1; phase = Summary; MiniFinish("hick", Score(), 150); Audio::Play(Sfx::Win, 1.1f, 0.7f); } else phase = RoundIntro; }
        else StartWait();
      }
    } else {
      if (In::Pressed(KEY_R)) { for (auto& v : rts) v.clear(); favRt.clear(); rareRt.clear(); ri = 0; errors = 0; phase = RoundIntro; phaseT = 0; return; }
      if (phaseT > 0.4f && (In::Accept() || In::Back() || In::Cmd("next"))) Leave(Score());
    }
  }
  void DrawKeys(float cy, bool showLit) {
    const HRound& r = kH[ri]; float kw = 92, gap = 14, total = r.n * kw + (r.n - 1) * gap + (r.n >= 2 ? 40 : 0), x = VW / 2.0f - total / 2;
    for (int i = 0; i < r.n; i++) {
      if (r.n >= 2 && i == r.n / 2) x += 40;   // gap between the two hands
      Rectangle k{x, cy, kw, kw}; bool on = showLit && i == lit; bool fav = r.biased && i == favored;
      DrawRectangleRounded(Rectangle{k.x, k.y + 6, k.width, k.height}, 0.2f, 6, Color{0, 0, 0, 120});
      DrawRectangleRounded(k, 0.2f, 6, on ? Pal::Gold : Color{34, 48, 44, 255});
      DrawRectangleRoundedLinesEx(k, 0.2f, 6, 3, on ? RAYWHITE : (fav ? Pal::Gold : Pal::Line));
      if (on) DrawGlow(k.x + kw / 2, k.y + kw / 2, 110, Fade2(Pal::Gold, 0.35f));
      TextC(Lab(i), k.x + kw / 2, k.y + 28, 40, on ? Pal::Ink : Pal::Text);
      if (fav) { StarShape(k.x + kw / 2, k.y - 16, 10, Pal::Gold); TextC("80%", k.x + kw / 2, k.y + kw + 10, 14, Pal::Gold); }
      x += kw + gap;
    }
  }
  void DrawPlot(Rectangle r) {
    Panel(r, Color{12, 22, 20, 255}, Pal::Line, 0.03f);
    float x0 = r.x + 62, y0 = r.y + r.height - 44, w = r.width - 96, h = r.height - 84;
    float m[4]; float maxMs = 500; for (int i = 0; i < 4; i++) { m[i] = Mean(rts[i]) * 1000; maxMs = std::max(maxMs, m[i] + 120); }
    float biased = Mean(rts[4]) * 1000; maxMs = std::max(maxMs, biased + 120);
    DrawLineEx(Vector2{x0, y0}, Vector2{x0 + w, y0}, 2, Pal::Dim); DrawLineEx(Vector2{x0, y0}, Vector2{x0, y0 - h}, 2, Pal::Dim);
    auto X = [&](float n) { return x0 + w * n / 9.0f; }; auto Y = [&](float ms) { return y0 - h * Clamp01(ms / maxMs); };
    for (int n = 1; n <= 8; n++) { DrawLine((int)X((float)n), (int)y0, (int)X((float)n), (int)y0 + 5, Pal::Dim); TextC(Fmt("%d", n), X((float)n), y0 + 8, 12, Pal::Dim); }
    TextC("number of choices (n)", x0 + w / 2, y0 + 24, 12, Pal::Dim);
    for (int i = 0; i <= 4; i++) { float ms = maxMs * i / 4.0f; DrawLine((int)x0 - 5, (int)Y(ms), (int)(x0 + w), (int)Y(ms), Fade2(Pal::Dim, 0.15f)); TextR(Fmt("%d", (int)ms), x0 - 8, Y(ms) - 6, 12, Pal::Dim); }
    Text("ms", r.x + 14, r.y + 12, 12, Pal::Dim);
    std::vector<float> xs, ys; const int ns[4] = {1, 2, 4, 8}; for (int i = 0; i < 4; i++) if (!rts[i].empty()) { xs.push_back(log2f((float)ns[i])); ys.push_back(m[i]); }
    float a = 0, b = 0;
    if (Fit(xs, ys, a, b)) {
      Vector2 prev{X(1), Y(a)}; for (float n = 1.25f; n <= 8.01f; n += 0.25f) { Vector2 p{X(n), Y(a + b * log2f(n))}; DrawLineEx(prev, p, 2, Fade2(Pal::Green, 0.7f)); prev = p; }
      Text(Fmt("your fit:  T = %d + %d * log2(n)  ms", (int)a, (int)b), x0 + 10, r.y + 12, 14, Pal::Green);
    }
    for (int i = 0; i < 4; i++) if (!rts[i].empty()) { DrawCircle((int)X((float)ns[i]), (int)Y(m[i]), 9, Pal::Blue); TextC(Fmt("%d", (int)m[i]), X((float)ns[i]), Y(m[i]) - 28, 14, Pal::Text); }
    if (!rts[4].empty()) {
      float bx = X(8.6f), by = Y(biased); DrawPoly(Vector2{bx, by}, 4, 11, 0, Pal::Gold); TextC(Fmt("%d", (int)biased), bx, by - 30, 14, Pal::Gold);
      for (float x = x0; x < bx; x += 12) DrawLine((int)x, (int)by, (int)x + 6, (int)by, Fade2(Pal::Gold, 0.5f));
    }
  }
  void Draw() override {
    ClearBackground(Pal::Bg);
    DrawHeader("HICK REACTION", phase == Intro || phase == Summary ? "" : Fmt("Round %d / %d    errors %d", ri + 1, kHN, errors));
    const HRound& r = kH[ri];
    if (phase == Intro) {
      Panel(Rectangle{170, 110, 940, 500}, Pal::Panel, Pal::Green, 0.04f);
      TextC("HICK-HYMAN LAW:  T = a + b * log2(n)", VW / 2.0f, 138, 30, Pal::Green);
      float y = 196;
      y += TextBox("n is the number of EQUALLY LIKELY options. A key lights up; press it as fast as you can. You will do it with 1, 2, 4 and 8 keys.", Rectangle{220, y, 840, 200}, 20, Pal::Text, true) + 18;
      y += TextBox("Prediction to test: more options take longer, but each DOUBLING adds about the same amount of time.", Rectangle{220, y, 840, 200}, 20, Pal::Text, true) + 18;
      y += TextBox("Then a final round with 8 keys where one key is 80% likely, to see what happens when options are not equally likely.", Rectangle{220, y, 840, 200}, 20, Pal::Gold, true) + 18;
      TextC("ENTER to start", VW / 2.0f, 560, 20, fmodf(t, 1) < 0.6f ? Pal::Green : Pal::GreenDim);
      return;
    }
    if (phase == Summary) {
      DrawPlot(Rectangle{40, 80, 640, 400});
      Panel(Rectangle{700, 80, 540, 590}, Pal::Panel, Pal::Green, 0.03f);
      Text("WHAT YOUR FINGERS FOUND", 722, 96, 20, Pal::Green);
      DrawFacts("hick_takeaways", 722, 132, 500, 16);
      Panel(Rectangle{40, 496, 640, 174}, Pal::Panel, Pal::Line, 0.05f);
      float m1 = Mean(rts[0]) * 1000, m2 = Mean(rts[1]) * 1000, m4 = Mean(rts[2]) * 1000, m8 = Mean(rts[3]) * 1000, mb = Mean(rts[4]) * 1000;
      Text(Fmt("1 -> 2 keys: +%d ms     2 -> 4: +%d ms     4 -> 8: +%d ms", (int)(m2 - m1), (int)(m4 - m2), (int)(m8 - m4)), 60, 510, 16, Pal::Text);
      Text("(each doubling should cost roughly the same)", 60, 532, 12, Pal::Dim);
      Text(Fmt("8 equal keys: %d ms     4 equal keys: %d ms", (int)m8, (int)m4), 60, 558, 16, Pal::Text);
      Text(Fmt("8 keys, one 80%% likely (gold diamond): %d ms", (int)mb), 60, 582, 16, Pal::Gold);
      Text(Fmt("   the expected key: %d ms      the surprise keys: %d ms", (int)(Mean(favRt) * 1000), (int)(Mean(rareRt) * 1000)), 60, 604, 14, Pal::Dim);
      Text(Fmt("Errors: %d     Score: %d", errors, (int)Score()), 60, 636, 20, Pal::Green);
      KeyHint("ENTER: done     R: run it again");
      return;
    }
    if (phase == RoundIntro) {
      TextC(r.biased ? "FINAL ROUND:  8 keys, NOT equally likely" : Fmt("%d %s", r.n, r.n == 1 ? "key  (simple reaction)" : "equally likely keys  (choice reaction)"), VW / 2.0f, 130, 30, r.biased ? Pal::Gold : Pal::Green);
      TextC(r.biased ? "The starred key lights up 80% of the time. Expect it." : "Rest your fingers on the keys shown. Press the one that lights up.", VW / 2.0f, 180, 20, Pal::Text);
      DrawKeys(300, false);
      TextC(Fmt("%d presses", r.trials), VW / 2.0f, 470, 16, Pal::Dim);
      TextC("ENTER when your fingers are ready", VW / 2.0f, 520, 20, fmodf(t, 1) < 0.6f ? Pal::Green : Pal::GreenDim);
    } else {
      TextC(Fmt("%d %s", r.n, r.biased ? "keys, one 80% likely" : (r.n == 1 ? "key" : "equally likely keys")), VW / 2.0f, 110, 20, r.biased ? Pal::Gold : Pal::Dim);
      Bar(Rectangle{440, 150, 400, 10}, (float)trial / r.trials, Pal::Green);
      DrawKeys(300, phase == Lit);
      if (phase == Show) TextC(Fmt("%d ms", (int)(lastRt * 1000)), VW / 2.0f, 210, 40, Pal::Green);
      else if (phase == Wait) TextC("wait for it...", VW / 2.0f, 220, 20, Pal::Dim);
      if (msgT > 0) TextC(msg, VW / 2.0f, 460, 20, Pal::Red);
      if (!rts[ri].empty()) TextC(Fmt("round average: %d ms", (int)(Mean(rts[ri]) * 1000)), VW / 2.0f, 520, 16, Pal::Dim);
      // running comparison with earlier rounds
      float y = 560; for (int i = 0; i < ri; i++) { TextC(Fmt("%d key%s: %d ms", kH[i].n, kH[i].n == 1 ? "" : "s", (int)(Mean(rts[i]) * 1000)), 250 + i * 260.0f, y, 16, Pal::Blue); }
    }
    KeyHint("ESC to pause");
    pause.Draw();
  }
};

// =============================================================================
// Deadline Dash
// =============================================================================
struct DeadlineScene : MiniBase {
  enum Phase { Intro, Ask, Explain, Summary } phase = Intro;
  std::vector<int> order; int qi = 0, right = 0, picked = -1; float phaseT = 0, sim = -0.7f; std::vector<int> missedIdx;
  explicit DeadlineScene(std::function<void(float)> cb) : MiniBase(std::move(cb)) { Build(); }
  void Build() {
    order.clear(); for (int i = 0; i < (int)db.deadlines.size(); i++) order.push_back(i);
    Shuffle(order); if (order.size() > 8) order.resize(8); qi = 0; right = 0; missedIdx.clear(); phase = Intro; phaseT = 0;
  }
  const DeadlineCase& Cur() const { return db.deadlines[order[qi]]; }
  static int AnswerIdx(const std::string& a) { if (a == "0.1") return 1; if (a == "1") return 2; if (a == "both") return 3; if (a == "10") return 4; return 0; }
  static const char* Opt(int i) { static const char* o[5] = {"No deadline missed", "0.1 s only", "1 s only", "Both 0.1 s and 1 s", "10 s"}; return o[i]; }
  Rectangle OptRect(int i) const { return Rectangle{660, 300 + i * 56.0f, 580, 48}; }
  float Score() const { return order.empty() ? 0 : 100.0f * right / order.size(); }
  float SimEnd() const { const DeadlineCase& c = Cur(); return std::max(c.done, c.hold) + 1.2f; }
  void Pick(int i) {
    picked = i; bool ok = i == AnswerIdx(Cur().answer); if (ok) { right++; Audio::Play(Sfx::Correct); } else { missedIdx.push_back(order[qi]); Audio::Play(Sfx::Wrong); Fx::Shake(5); }
    phase = Explain; phaseT = 0;
  }
  void Update(float dt) override {
    t += dt; phaseT += dt;
    if (PauseStep(phase != Summary)) return;
    if (phase == Intro) { if (phaseT > 0.2f && (In::Accept() || In::Click() || In::Cmd("next"))) { In::EatClick(); phase = Ask; phaseT = 0; sim = -0.7f; } return; }
    if (phase == Summary) {
      if (In::Pressed(KEY_R)) { Build(); return; }
      if (phaseT > 0.4f && (In::Accept() || In::Back() || In::Cmd("next"))) Leave(Score());
      return;
    }
    // simulation clock: real time for the first 1.3 s, then fast-forward
    sim += dt * (sim > 1.3f ? 6.0f : 1.0f); if (sim > SimEnd()) sim = SimEnd();
    if (In::Pressed(KEY_R) || (In::Click() && CheckCollisionPointRec(In::Mouse(), Rectangle{40, 96, 600, 440}))) sim = -0.7f;
    if (phase == Ask) {
      for (int i = 0; i < 5; i++) if (In::Pressed(KEY_ONE + i) || In::Pressed(KEY_KP_1 + i) || (In::Click() && CheckCollisionPointRec(In::Mouse(), OptRect(i)))) { Pick(i); return; }
      if (In::Cmd("right")) Pick(AnswerIdx(Cur().answer)); else if (In::Cmd("wrong")) Pick((AnswerIdx(Cur().answer) + 1) % 5);
    } else if (phase == Explain) {
      if (phaseT > 0.35f && (In::Accept() || In::Cmd("next") || (In::Click() && In::Mouse().x > 650))) {
        In::EatClick(); qi++; phaseT = 0; sim = -0.7f; picked = -1;
        if (qi >= (int)order.size()) { qi = (int)order.size() - 1; phase = Summary; MiniFinish("deadline", Score(), right * 20); Audio::Play(Sfx::Win, 1.1f, 0.7f); } else phase = Ask;
      }
    }
  }
  static float TimelineFrac(float s) {
    if (s <= 0) return 0; if (s <= 0.1f) return 0.22f * s / 0.1f; if (s <= 1) return 0.22f + 0.30f * (s - 0.1f) / 0.9f;
    if (s <= 10) return 0.52f + 0.36f * (s - 1) / 9.0f; return 0.88f + 0.12f * std::min(1.0f, (s - 10) / 25.0f);
  }
  void DrawSim() {
    const DeadlineCase& c = Cur(); Rectangle w{40, 96, 600, 440};
    Panel(w, Color{226, 230, 228, 255}, Color{90, 100, 96, 255}, 0.03f);
    DrawRectangleRounded(Rectangle{w.x, w.y, w.width, 34}, 0.3f, 6, Color{60, 70, 68, 255}); DrawRectangle((int)w.x, (int)w.y + 20, (int)w.width, 14, Color{60, 70, 68, 255});
    DrawCircle((int)w.x + 20, (int)w.y + 17, 6, Color{240, 100, 90, 255}); DrawCircle((int)w.x + 40, (int)w.y + 17, 6, Color{240, 200, 80, 255}); DrawCircle((int)w.x + 60, (int)w.y + 17, 6, Color{100, 200, 110, 255});
    Text("some app  (click here or press R to replay)", w.x + 84, w.y + 10, 14, Color{200, 210, 206, 255});
    bool clicked = sim >= 0, acked = c.ack >= 0 && sim >= c.ack, busy = c.busy >= 0 && sim >= c.busy && sim < c.done, done = sim >= c.done;
    Rectangle b{w.x + 200, w.y + 120, 200, 64}; if (acked && sim < c.ack + 0.25f) b.y += 4;
    DrawRectangleRounded(Rectangle{b.x, w.y + 126, b.width, b.height}, 0.3f, 6, Color{0, 0, 0, 60});
    DrawRectangleRounded(b, 0.3f, 6, acked ? Color{30, 110, 60, 255} : Color{60, 170, 96, 255});
    TextC(c.button, b.x + b.width / 2, b.y + 20, 20, RAYWHITE);
    if (acked && !done) TextC("(pressed)", b.x + b.width / 2, b.y + 72, 14, Color{30, 110, 60, 255});
    if (busy) { Vector2 sc{w.x + 300, w.y + 250}; for (int i = 0; i < 10; i++) { float a = t * 7 + i * 0.628f; DrawCircle((int)(sc.x + cosf(a) * 26), (int)(sc.y + sinf(a) * 26), 5, Fade2(Color{40, 60, 56, 255}, 0.15f + 0.085f * i)); } TextC("working...", sc.x, sc.y + 44, 16, Color{40, 60, 56, 255}); }
    if (done) { TextC("Done.", w.x + 300, w.y + 236, 30, Color{30, 110, 60, 255}); }
    if (clicked && !acked && !busy && !done) TextC("(nothing on screen has changed)", w.x + 300, w.y + 240, 16, Color{150, 90, 80, 255});
    if (c.hold > 0 && done) { float held = sim - c.done; Rectangle hb{w.x + 60, w.y + 300, 480, 22}; Bar(hb, Clamp01(held / c.hold), held > 10 ? Pal::Red : Color{60, 120, 200, 255}, Color{0, 0, 0, 40}); TextC(Fmt("holding one step in your head: %d s", (int)std::min(held, c.hold)), w.x + 300, hb.y + 30, 16, held > 10 ? Color{190, 50, 50, 255} : Color{40, 60, 56, 255}); float tx = hb.x + hb.width * (10.0f / c.hold); DrawLine((int)tx, (int)hb.y - 6, (int)tx, (int)(hb.y + 28), Color{190, 50, 50, 255}); }
    // pointer
    float k = Clamp01((sim + 0.7f) / 0.6f); Vector2 from{w.x + 500, w.y + 380}, to{b.x + 120, w.y + 160}; Vector2 p{from.x + (to.x - from.x) * EaseOut(k), from.y + (to.y - from.y) * EaseOut(k)};
    DrawCursor(p); if (sim >= 0 && sim < 0.2f) DrawCircleLines((int)p.x, (int)p.y, 8 + sim * 120, Color{40, 60, 56, 255});
    // timeline (log-like scale)
    Rectangle tl{w.x + 30, w.y + 384, w.width - 60, 12}; DrawRectangleRec(tl, Color{170, 178, 174, 255});
    const float marks[3] = {0.1f, 1, 10}; const char* ml[3] = {"0.1 s", "1 s", "10 s"};
    for (int i = 0; i < 3; i++) { float x = tl.x + tl.width * TimelineFrac(marks[i]); DrawRectangle((int)x - 1, (int)tl.y - 8, 3, 28, Color{190, 50, 50, 255}); TextC(ml[i], x, tl.y + 24, 14, Color{150, 40, 40, 255}); }
    Text("click", tl.x - 8, tl.y - 24, 12, Color{60, 70, 68, 255});
    if (sim > 0) DrawRectangle((int)tl.x, (int)tl.y, (int)(tl.width * TimelineFrac(std::min(sim, std::max(c.done, c.hold)))), 12, Color{60, 120, 200, 255});
    auto Tick = [&](float at, const char* label, Color col, float dy) { if (at >= 0 && sim >= at) { float x = tl.x + tl.width * TimelineFrac(at); DrawCircle((int)x, (int)tl.y + 6, 7, col); TextC(label, x, tl.y + dy, 12, col); } };
    Tick(c.ack, "pressed", Color{30, 110, 60, 255}, -22); Tick(c.busy, "busy", Color{90, 60, 160, 255}, -36); Tick(c.done, "done", Color{20, 40, 36, 255}, -50);
    if (sim > 1.3f && sim < SimEnd()) Text(">> fast-forward", w.x + w.width - 140, w.y + 44, 12, Color{90, 100, 96, 255});
  }
  void Draw() override {
    ClearBackground(Pal::Bg);
    DrawHeader("DEADLINE DASH", phase == Intro || phase == Summary ? "" : Fmt("Case %d / %d    correct %d", qi + 1, (int)order.size(), right));
    if (phase == Intro) {
      Panel(Rectangle{170, 100, 940, 520}, Pal::Panel, Pal::Green, 0.04f);
      TextC("THE 3 DEADLINES", VW / 2.0f, 124, 30, Pal::Green);
      DrawFacts("deadline_rules", 220, 180, 840, 20);
      TextC("Watch each button being clicked, then call which deadline the system missed.", VW / 2.0f, 520, 16, Pal::Gold);
      TextC("ENTER or click to start", VW / 2.0f, 570, 20, fmodf(t, 1) < 0.6f ? Pal::Green : Pal::GreenDim);
      return;
    }
    if (phase == Summary) {
      Panel(Rectangle{150, 90, 980, 580}, Pal::Panel, Pal::Green, 0.04f);
      TextC("SHIFT OVER", VW / 2.0f, 112, 40, Pal::Green);
      TextC(Fmt("%d of %d deadlines called correctly", right, (int)order.size()), VW / 2.0f, 168, 20, Pal::Text);
      int pct = (int)Score(); Stars(VW / 2.0f, 216, pct >= 90 ? 3 : (pct >= 70 ? 2 : (pct >= 50 ? 1 : 0)), 16);
      float y = DrawFacts("deadline_rules", 200, 262, 880, 16) + 10;
      if (!missedIdx.empty()) { Text("Worth another look:", 200, y, 16, Pal::Gold); y += 26; for (size_t i = 0; i < missedIdx.size() && y < 600; i++) { const DeadlineCase& c = db.deadlines[missedIdx[i]]; y += TextBox(Fmt("- %s  ->  %s", c.story.c_str(), Opt(AnswerIdx(c.answer))), Rectangle{200, y, 880, 80}, 14, Pal::Text) + 6; } }
      TextC("ENTER: done        R: play again", VW / 2.0f, 630, 20, Pal::Gold);
      return;
    }
    const DeadlineCase& c = Cur(); DrawSim();
    Panel(Rectangle{40, 548, 600, 124}, Pal::Panel, Pal::Line, 0.06f);
    TextBox(c.story, Rectangle{56, 560, 568, 110}, 16, Pal::Text);
    Text("Which deadline did the system miss?", 660, 100, 20, Pal::Gold);
    Text("0.1 s  acknowledge the action", 660, 140, 16, Pal::Dim); Text("1 s    finish, or show it is busy", 660, 164, 16, Pal::Dim); Text("10 s   longest step a user can hold in mind", 660, 188, 16, Pal::Dim);
    int ans = AnswerIdx(c.answer);
    for (int i = 0; i < 5; i++) {
      Rectangle r = OptRect(i); bool hov = phase == Ask && Hover(r); Color fill = hov ? Pal::PanelHi : Pal::Panel, border = hov ? Pal::Gold : Pal::Line;
      if (phase == Explain) { if (i == ans) { fill = Color{22, 78, 44, 255}; border = Pal::Green; } else if (i == picked) { fill = Color{96, 30, 34, 255}; border = Pal::Red; } }
      DrawRectangleRounded(r, 0.2f, 6, fill); DrawRectangleRoundedLinesEx(r, 0.2f, 6, 2, border);
      Text(Fmt("%d", i + 1), r.x + 16, r.y + 14, 20, Pal::Gold); Text(Opt(i), r.x + 52, r.y + 14, 20, Pal::Text);
    }
    if (phase == Explain) {
      bool ok = picked == ans; Rectangle e{660, 588, 580, 114}; e.y = 584;
      Panel(e, ok ? Color{14, 40, 26, 250} : Color{44, 18, 20, 250}, ok ? Pal::Green : Pal::Red, 0.08f);
      Text(ok ? "CORRECT" : "NOT QUITE", e.x + 14, e.y + 8, 16, ok ? Pal::Green : Pal::Red);
      TextBox(c.why, Rectangle{e.x + 14, e.y + 30, e.width - 28, 90}, 14, Pal::Text);
      TextR("ENTER >", e.x + e.width - 12, e.y + 8, 14, Pal::Gold);
    } else KeyHint("1-5 or click to answer   -   R replays the clip   -   ESC to pause");
    pause.Draw();
  }
};

// =============================================================================
// Heuristic Bug Hunt
// =============================================================================
struct BugHuntScene : MiniBase {
  enum Phase { Intro, Hunt, Write, Compare, Decoy, Summary } phase = Intro;
  std::vector<int> real; int decoy = -1;           // indices into db.bugs
  std::vector<char> found; std::vector<int> userH, userS; std::vector<float> pts;
  int cur = -1, selH = -1, selS = -1; bool asp[3] = {false, false, false}; float phaseT = 0, noteT = 0; std::string note; Vector2 notePos{0, 0};
  int falseAlarms = 0; bool decoyHit = false, hint = false;
  Rectangle form{40, 80, 600, 600};
  explicit BugHuntScene(std::function<void(float)> cb) : MiniBase(std::move(cb)) {
    for (int i = 0; i < (int)db.bugs.size(); i++) { if (db.bugs[i].severity == 0) { if (decoy < 0) decoy = i; } else real.push_back(i); }
    found.assign(real.size(), 0); userH.assign(real.size(), -1); userS.assign(real.size(), -1); pts.assign(real.size(), 0);
  }
  Rectangle Spot(const std::string& s) const {
    if (s == "banner") return Rectangle{form.x + 30, form.y + 60, form.width - 60, 44};
    if (s == "postal") return Rectangle{form.x + 60, form.y + 330, 300, 70};
    if (s == "help") return Rectangle{form.x + form.width - 96, form.y + 14, 76, 30};
    return Rectangle{0, 0, 0, 0};
  }
  int Remaining() const { int n = 0; for (char f : found) if (!f) n++; return n; }
  int RemainingAt(const std::string& spot) const { int n = 0; for (size_t i = 0; i < real.size(); i++) if (!found[i] && db.bugs[real[i]].spot == spot) n++; return n; }
  float Score() const { float s = 0; for (float p : pts) s += p; float max = real.size() * 100.0f; if (max <= 0) return 0; return std::max(0.0f, std::min(100.0f, 100.0f * s / max - falseAlarms * 3.0f - (decoyHit ? 5.0f : 0.0f))); }
  void StartWrite(int i) { cur = i; selH = -1; selS = -1; asp[0] = asp[1] = asp[2] = false; phase = Write; phaseT = 0; Audio::Play(Sfx::Pop); }
  void Submit() {
    const BugProblem& b = db.bugs[real[cur]]; userH[cur] = selH; userS[cur] = selS; found[cur] = 1;
    bool hOk = std::find(b.heuristics.begin(), b.heuristics.end(), selH + 1) != b.heuristics.end(); int d = abs(selS - b.severity);
    pts[cur] = (hOk ? 50.0f : 0.0f) + (d == 0 ? 50.0f : (d == 1 ? 25.0f : 0.0f));
    Audio::Play(pts[cur] >= 75 ? Sfx::Correct : Sfx::Wrong); phase = Compare; phaseT = 0;
  }
  void ClickForm(Vector2 m) {
    // most specific spot first
    for (size_t i = 0; i < real.size(); i++) if (!found[i] && CheckCollisionPointRec(m, Spot(db.bugs[real[i]].spot))) { StartWrite((int)i); return; }
    if (decoy >= 0 && CheckCollisionPointRec(m, Spot(db.bugs[decoy].spot))) { decoyHit = true; phase = Decoy; phaseT = 0; Audio::Play(Sfx::Wrong, 1.2f, 0.6f); return; }
    for (size_t i = 0; i < real.size(); i++) if (CheckCollisionPointRec(m, Spot(db.bugs[real[i]].spot))) { note = "Already written up."; noteT = 1.4f; notePos = m; return; }
    falseAlarms++; note = "Nothing planted there. Describe real problems; don't invent them."; noteT = 1.8f; notePos = m; Audio::Play(Sfx::Tick, 0.8f);
  }
  void AfterProblem() { if (Remaining() == 0) { phase = Summary; phaseT = 0; MiniFinish("bughunt", Score(), (long)Score() * 2); Audio::Play(Sfx::Win, 1.1f, 0.7f); } else { phase = Hunt; phaseT = 0; } }
  Rectangle HRect(int i) const { return Rectangle{660 + (i % 2) * 292.0f, 190 + (i / 2) * 44.0f, 286, 38}; }
  Rectangle ARect(int i) const { return Rectangle{660 + i * 194.0f, 452, 188, 40}; }
  Rectangle SRect(int i) const { return Rectangle{660 + i * 116.0f, 536, 110, 48}; }
  Rectangle SubmitRect() const { return Rectangle{940, 606, 300, 52}; }
  void Update(float dt) override {
    t += dt; phaseT += dt; if (noteT > 0) noteT -= dt;
    if (PauseStep(phase != Summary)) return;
    Vector2 m = In::Mouse();
    if (phase == Intro) { if (phaseT > 0.2f && (In::Accept() || In::Click() || In::Cmd("next"))) { In::EatClick(); phase = Hunt; phaseT = 0; } }
    else if (phase == Hunt) {
      if (In::Pressed(KEY_H)) hint = !hint;
      if (In::Cmd("right")) { for (size_t i = 0; i < real.size(); i++) if (!found[i]) { StartWrite((int)i); return; } }
      if (In::Cmd("wrong")) { decoyHit = true; phase = Decoy; phaseT = 0; return; }
      if (In::Click() && CheckCollisionPointRec(m, form)) ClickForm(m);
    } else if (phase == Write) {
      const int n = (int)db.heuristics.size();
      for (int i = 0; i < n && i < 10; i++) if (In::Click() && CheckCollisionPointRec(m, HRect(i))) { selH = i; Audio::Play(Sfx::Tick); }
      for (int i = 0; i < 3; i++) if (In::Click() && CheckCollisionPointRec(m, ARect(i))) { asp[i] = !asp[i]; Audio::Play(Sfx::Tick); }
      for (int i = 0; i < 5; i++) if ((In::Click() && CheckCollisionPointRec(m, SRect(i))) || In::Pressed(KEY_ZERO + i)) { selS = i; Audio::Play(Sfx::Tick); }
      if (In::Cmd("right")) { const BugProblem& b = db.bugs[real[cur]]; selH = b.heuristics.empty() ? 0 : b.heuristics[0] - 1; selS = b.severity; Submit(); return; }
      if (In::Cmd("wrong")) { selH = 7; selS = 1; Submit(); return; }
      if (selH >= 0 && selS >= 0 && (In::Accept() || (In::Click() && CheckCollisionPointRec(m, SubmitRect())))) { In::EatClick(); Submit(); }
    } else if (phase == Compare || phase == Decoy) {
      if (phaseT > 0.4f && (In::Accept() || In::Cmd("next") || (In::Click() && m.x > 650))) { In::EatClick(); if (phase == Decoy) { phase = Hunt; phaseT = 0; } else AfterProblem(); }
    } else {
      if (phaseT > 0.4f && (In::Accept() || In::Back() || In::Cmd("next"))) Leave(Score());
    }
  }
  void Field(float y, const char* label, const char* value) {
    Text(label, form.x + 60, form.y + y, 14, Color{70, 80, 76, 255});
    Rectangle r{form.x + 60, form.y + y + 20, 300, 36}; DrawRectangleRec(r, RAYWHITE); DrawRectangleLinesEx(r, 2, Color{150, 160, 156, 255});
    Text(value, r.x + 10, r.y + 9, 16, Color{30, 36, 34, 255});
  }
  void DrawForm() {
    DrawRectangleRounded(form, 0.03f, 6, Color{236, 238, 236, 255});
    DrawRectangle((int)form.x, (int)form.y, (int)form.width, 50, Color{24, 60, 44, 255});
    Text("novidia.example / sign-up", form.x + 20, form.y + 16, 16, Color{180, 230, 200, 255});
    Rectangle hp = Spot("help"); Text("Help", hp.x + 20, hp.y + 6, 16, Color{180, 230, 200, 255}); DrawLine((int)hp.x + 20, (int)hp.y + 24, (int)hp.x + 56, (int)hp.y + 24, Color{180, 230, 200, 255});
    Rectangle bn = Spot("banner"); DrawRectangleRec(bn, Color{250, 224, 224, 255}); DrawRectangleLinesEx(bn, 2, Color{200, 50, 50, 255});
    Text("Invalid input", bn.x + 14, bn.y + 12, 20, Color{190, 30, 30, 255});
    Text("Create your account", form.x + 60, form.y + 126, 30, Color{30, 36, 34, 255});
    Field(176, "Full name", "Maria Example"); Field(254, "Email", "maria@example.com"); Field(332, "Postal code", "N1G2W1x"); Field(410, "Password", "**********");
    Rectangle cb{form.x + 60, form.y + 500, 220, 50}; DrawRectangleRounded(cb, 0.25f, 6, Color{40, 150, 90, 255}); TextC("Create account", cb.x + cb.width / 2, cb.y + 15, 20, RAYWHITE);
    Text("(Maria just pressed this)", cb.x + 236, cb.y + 18, 14, Color{90, 100, 96, 255});
    // found markers / hints
    for (size_t i = 0; i < real.size(); i++) {
      Rectangle s = Spot(db.bugs[real[i]].spot);
      if (found[i]) { DrawRectangleLinesEx(Rectangle{s.x - 4, s.y - 4, s.width + 8, s.height + 8}, 3, Color{30, 140, 70, 255}); }
      else if (hint) DrawRectangleLinesEx(Rectangle{s.x - 4, s.y - 4, s.width + 8, s.height + 8}, 2, Fade2(Pal::Blue, 0.5f + 0.4f * sinf(t * 6)));
    }
    if (phase == Write || phase == Compare) { Rectangle s = Spot(db.bugs[real[cur]].spot); DrawRectangleLinesEx(Rectangle{s.x - 6, s.y - 6, s.width + 12, s.height + 12}, 4, Pal::Gold); }
    int atBanner = RemainingAt("banner"), doneBanner = 0; for (size_t i = 0; i < real.size(); i++) if (found[i] && db.bugs[real[i]].spot == "banner") doneBanner++;
    if (phase == Hunt && atBanner > 0 && doneBanner > 0) { Rectangle s = Spot("banner"); Text(Fmt("%d more problem here", atBanner), s.x + s.width - 190, s.y + 14, 14, Color{30, 100, 180, 255}); }
  }
  void Draw() override {
    ClearBackground(Pal::Bg);
    int nReal = (int)real.size();
    DrawHeader("HEURISTIC BUG HUNT", phase == Intro ? "" : Fmt("Problems written up: %d / %d", nReal - Remaining(), nReal));
    if (phase == Intro) {
      Panel(Rectangle{150, 90, 980, 560}, Pal::Panel, Pal::Green, 0.04f);
      TextC("HEURISTIC EVALUATION", VW / 2.0f, 112, 30, Pal::Green);
      float y = 166;
      y += TextBox("Maria filled in a sign-up form and pressed Create account. Something is wrong with her postal code, and this is what the page shows.", Rectangle{200, y, 880, 200}, 20, Pal::Text, true) + 16;
      y += TextBox(Fmt("Find the %d planted usability problems. Click the part of the page that has a problem, then write it up: which of Nielsen's heuristics it breaks, and its severity from 0 to 4.", nReal), Rectangle{200, y, 880, 200}, 20, Pal::Text, true) + 20;
      y = DrawFacts("bughunt_tips", 220, y, 840, 16);
      TextC("ENTER or click to start", VW / 2.0f, 606, 20, fmodf(t, 1) < 0.6f ? Pal::Green : Pal::GreenDim);
      return;
    }
    if (phase == Summary) {
      Panel(Rectangle{60, 76, 1160, 610}, Pal::Panel, Pal::Green, 0.03f);
      TextC("EVALUATION REPORT", VW / 2.0f, 90, 30, Pal::Green);
      TextC(Fmt("Score %d / 100      false alarms: %d%s", (int)Score(), falseAlarms, decoyHit ? "      (flagged the Help link)" : ""), VW / 2.0f, 130, 16, Pal::Text);
      float y = 164;
      for (int i = 0; i < nReal; i++) {
        const BugProblem& b = db.bugs[real[i]]; std::string hs; for (size_t k = 0; k < b.heuristics.size(); k++) { int h = b.heuristics[k]; hs += Fmt("%sH%d %s", k ? "  or  " : "", h, h >= 1 && h <= (int)db.heuristics.size() ? db.heuristics[h - 1].c_str() : ""); }
        Text(Fmt("%d. %s", i + 1, b.title.c_str()), 90, y, 20, Pal::Gold); TextR(Fmt("%d / 100", (int)pts[i]), 1190, y, 20, pts[i] >= 75 ? Pal::Green : Pal::Red); y += 28;
        Text(Fmt("Model: %s   -   severity %d", hs.c_str(), b.severity), 110, y, 14, Pal::Green); y += 20;
        std::string yours = Fmt("You:   H%d %s   -   severity %d", userH[i] + 1, userH[i] >= 0 && userH[i] < (int)db.heuristics.size() ? db.heuristics[userH[i]].c_str() : "?", userS[i]);
        Text(yours, 110, y, 14, Pal::Dim); y += 20;
        y += TextBox(b.reason + "  Fix: " + b.fix, Rectangle{110, y, 1080, 80}, 14, Pal::Text) + 12;
      }
      DrawLine(90, (int)y, 1190, (int)y, Pal::Line); y += 10;
      DrawFacts("bughunt_tips", 90, y, 1100, 14);
      KeyHint("ENTER: done");
      return;
    }
    DrawForm();
    Rectangle rp{650, 80, 600, 600};
    if (phase == Hunt) {
      Panel(rp, Pal::Panel, Pal::Line, 0.03f);
      Text("Click the part of the page that has a problem.", rp.x + 18, rp.y + 16, 20, Pal::Gold);
      float y = rp.y + 60;
      for (int i = 0; i < nReal; i++) {
        const BugProblem& b = db.bugs[real[i]];
        if (found[i]) { Text(Fmt("[x]  %s", b.title.c_str()), rp.x + 18, y, 16, Pal::Green); TextR(Fmt("%d / 100", (int)pts[i]), rp.x + rp.width - 18, y, 16, pts[i] >= 75 ? Pal::Green : Pal::Red); }
        else Text("[  ]  ??? (not found yet)", rp.x + 18, y, 16, Pal::Dim);
        y += 30;
      }
      y += 20; y = DrawFacts("bughunt_tips", rp.x + 18, y, rp.width - 36, 14);
      Text("H: toggle hint outlines     ESC: pause", rp.x + 18, rp.y + rp.height - 30, 14, Pal::Dim);
    } else if (phase == Decoy) {
      const BugProblem& b = db.bugs[decoy];
      Panel(rp, Color{44, 30, 14, 255}, Pal::Gold, 0.03f);
      Text("TRAP: " + b.title, rp.x + 18, rp.y + 16, 30, Pal::Gold);
      float y = rp.y + 70; y += TextBox(b.detail, Rectangle{rp.x + 18, y, rp.width - 36, 200}, 20, Pal::Text) + 16;
      y += TextBox(b.reason, Rectangle{rp.x + 18, y, rp.width - 36, 300}, 20, Pal::Text) + 16;
      Text("Severity 0 = not a problem.", rp.x + 18, y, 16, Pal::Dim);
      Text("ENTER >", rp.x + rp.width - 110, rp.y + rp.height - 36, 20, Pal::Gold);
    } else {
      const BugProblem& b = db.bugs[real[cur]];
      Panel(rp, Pal::Panel, Pal::Gold, 0.03f);
      Text("WRITE-UP", rp.x + 12, rp.y + 8, 14, Pal::Dim);
      Text(b.title, rp.x + 12, rp.y + 26, 20, Pal::Gold);
      TextBox(b.detail, Rectangle{rp.x + 12, rp.y + 52, rp.width - 24, 40}, 14, Pal::Text);
      Text("1. Which heuristic does it break?", rp.x + 12, rp.y + 90, 14, Pal::Green);
      bool cmp = phase == Compare;
      for (int i = 0; i < (int)db.heuristics.size() && i < 10; i++) {
        Rectangle r = HRect(i); bool model = cmp && std::find(b.heuristics.begin(), b.heuristics.end(), i + 1) != b.heuristics.end(); bool sel = selH == i;
        Color fill = sel ? Pal::PanelHi : Color{14, 24, 22, 255}, border = sel ? Pal::Gold : Pal::Line;
        if (cmp) { if (model) { fill = Color{22, 78, 44, 255}; border = Pal::Green; } else if (sel) { fill = Color{96, 30, 34, 255}; border = Pal::Red; } }
        else if (Hover(r)) border = Pal::Gold;
        DrawRectangleRounded(r, 0.2f, 4, fill); DrawRectangleRoundedLinesEx(r, 0.2f, 4, 2, border);
        std::string lab = Fmt("%d  %s", i + 1, db.heuristics[i].c_str()); float sz = TextW(lab, 14) > r.width - 14 ? 12.0f : 14.0f;
        if (TextW(lab, sz) > r.width - 14) TextBox(lab, Rectangle{r.x + 8, r.y + 4, r.width - 14, 40}, 12, Pal::Text); else Text(lab, r.x + 8, r.y + 12, sz, Pal::Text);
      }
      Text("2. Tick each aspect that is BAD here:", rp.x + 12, 428, 14, Pal::Green);
      const char* an[3] = {"Frequency", "Impact", "Persistence"}; const bool am[3] = {b.freq, b.impact, b.persist};
      for (int i = 0; i < 3; i++) {
        Rectangle r = ARect(i); Color border = asp[i] ? Pal::Gold : Pal::Line; if (cmp) border = am[i] ? Pal::Green : Pal::Line; else if (Hover(r)) border = Pal::Gold;
        DrawRectangleRounded(r, 0.2f, 4, cmp && am[i] ? Color{22, 78, 44, 255} : Color{14, 24, 22, 255}); DrawRectangleRoundedLinesEx(r, 0.2f, 4, 2, border);
        DrawRectangleLinesEx(Rectangle{r.x + 10, r.y + 11, 18, 18}, 2, Pal::Dim); if (asp[i]) DrawRectangle((int)r.x + 14, (int)r.y + 15, 10, 10, Pal::Gold);
        Text(an[i], r.x + 38, r.y + 12, 16, Pal::Text);
      }
      Text(cmp ? "3. Severity" : "3. Severity (0 none, 1 cosmetic, 2 minor, 3 major, 4 catastrophe)", rp.x + 12, 512, 14, Pal::Green);
      for (int i = 0; i < 5; i++) {
        Rectangle r = SRect(i); bool sel = selS == i; Color fill = sel ? Pal::PanelHi : Color{14, 24, 22, 255}, border = sel ? Pal::Gold : Pal::Line;
        if (cmp) { if (i == b.severity) { fill = Color{22, 78, 44, 255}; border = Pal::Green; } else if (sel) { fill = Color{96, 30, 34, 255}; border = Pal::Red; } } else if (Hover(r)) border = Pal::Gold;
        DrawRectangleRounded(r, 0.2f, 4, fill); DrawRectangleRoundedLinesEx(r, 0.2f, 4, 2, border); TextC(Fmt("%d", i), r.x + r.width / 2, r.y + 10, 30, Pal::Text);
      }
      if (!cmp) {
        int bad = asp[0] + asp[1] + asp[2]; if (bad > 0) Text(Fmt("rule of thumb: %d bad -> severity %d", bad, bad + 1), rp.x + 12, 596, 14, Pal::Dim);
        bool ready = selH >= 0 && selS >= 0; Rectangle sr = SubmitRect();
        DrawRectangleRounded(sr, 0.25f, 6, ready ? (Hover(sr) ? Pal::Green : Pal::GreenDim) : Color{30, 38, 36, 255}); TextC(ready ? "Submit write-up" : "pick a heuristic + severity", sr.x + sr.width / 2, sr.y + 16, ready ? 20.0f : 14.0f, ready ? Pal::Ink : Pal::Dim);
      } else {
        Rectangle e{rp.x + 8, 590, rp.width - 16, 86}; Panel(e, Color{14, 40, 26, 250}, Pal::Green, 0.08f);
        TextBox(Fmt("%d/100.  %s  FIX: %s", (int)pts[cur], b.reason.c_str(), b.fix.c_str()), Rectangle{e.x + 10, e.y + 6, e.width - 90, 80}, 12, Pal::Text);
        TextR("ENTER >", e.x + e.width - 10, e.y + e.height - 24, 14, Pal::Gold);
      }
    }
    if (noteT > 0) { float w = TextW(note, 14) + 20; float x = std::min(std::max(notePos.x - w / 2, 44.0f), 636 - w); DrawRectangleRounded(Rectangle{x, notePos.y - 40, w, 28}, 0.4f, 4, Color{20, 28, 26, 240}); Text(note, x + 10, notePos.y - 33, 14, Pal::Gold); }
    pause.Draw();
  }
};

}  // namespace

Scene* MakeFitts(std::function<void(float)> cb) { return new FittsScene(std::move(cb)); }
Scene* MakeHick(std::function<void(float)> cb) { return new HickScene(std::move(cb)); }
Scene* MakeDeadline(std::function<void(float)> cb) { return new DeadlineScene(std::move(cb)); }
Scene* MakeBugHunt(std::function<void(float)> cb) { return new BugHuntScene(std::move(cb)); }
