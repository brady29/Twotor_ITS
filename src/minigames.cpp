// minigames.cpp - the sorting conveyor (data-driven) and the mini-game dispatcher.
#include "game.h"
#include "minigames.h"
#include <algorithm>
#include <cmath>

void MiniFinish(const std::string& id, float score, long xpGain) {
  if (score >= 0) { save.mini[id] = std::max(save.mini.count(id) ? save.mini[id] : 0.0f, score); save.xp += xpGain; save.Store(); }
}

namespace {
struct SortScene : Scene {
  const SortRound* R; std::function<void(float)> onDone;
  std::vector<int> queue; std::vector<char> isRetry; size_t qi = 0;
  enum Phase { Intro, Play, Feedback, Done } phase = Intro;
  float t = 0, phaseT = 0; int firstTry = 0, total = 0, picked = -1, streak = 0; bool right = false; std::vector<int> missed;
  bool dragging = false; Vector2 dragOff{0, 0}, cardPos{640, 236}; float flash[10] = {0}; int flashKind[10] = {0};
  PauseMenu pause;

  SortScene(const SortRound* r, std::function<void(float)> cb) : R(r), onDone(std::move(cb)) { Build(); }
  void Build() {
    queue.clear(); isRetry.clear(); missed.clear(); qi = 0; firstTry = 0; streak = 0;
    std::vector<int> all; for (int i = 0; i < (int)R->items.size(); i++) all.push_back(i);
    Shuffle(all); int n = std::min((int)all.size(), R->maxItems);
    // make sure every bin shows up at least once when possible
    std::vector<int> pick(all.begin(), all.begin() + n), rest(all.begin() + n, all.end());
    for (int b = 0; b < (int)R->bins.size(); b++) {
      bool has = false; for (int i : pick) if (R->items[i].bin == b) has = true;
      if (has) continue;
      for (size_t k = 0; k < rest.size(); k++) if (R->items[rest[k]].bin == b) { pick[RandInt(0, n - 1)] = rest[k]; rest.erase(rest.begin() + k); break; }
    }
    Shuffle(pick); queue = pick; isRetry.assign(queue.size(), 0); total = (int)queue.size();
    phase = Intro; phaseT = 0;
  }
  const SortItem& Cur() const { return R->items[queue[qi]]; }
  // When the keys are the scale itself (severity 0-4), show the number with the name.
  std::string Name(int b) const { return R->keyStart == 1 ? R->bins[b] : Fmt("%d %s", b + R->keyStart, R->bins[b].c_str()); }
  bool Grid() const { return R->layout == "grid2x2" && R->bins.size() == 4; }
  Rectangle BinRect(int b) const {
    int n = (int)R->bins.size();
    if (Grid()) { int row = b / 2, col = b % 2; return Rectangle{250 + col * 500.0f, 452 + row * 118.0f, 490, 108}; }
    float w = (1200.0f - (n - 1) * 10) / n; return Rectangle{40 + b * (w + 10), 452, w, 226};
  }
  Rectangle CardRect() const { return Rectangle{cardPos.x - 390, cardPos.y - 58, 780, 116}; }
  void Pick(int b) {
    picked = b; right = b == Cur().bin; dragging = false;
    if (right) { if (!isRetry[qi]) firstTry++; streak++; Audio::Play(Sfx::Correct, 1.0f + 0.04f * std::min(streak, 6)); Fx::Burst(Vector2{BinRect(b).x + BinRect(b).width / 2, BinRect(b).y + 30}, Pal::Green, 14); }
    else {
      streak = 0; Audio::Play(Sfx::Wrong); Fx::Shake(6);
      if (!isRetry[qi]) { missed.push_back(queue[qi]); queue.push_back(queue[qi]); isRetry.push_back(1); }
    }
    flash[b] = 1; flashKind[b] = right ? 1 : 2; if (!right) { flash[Cur().bin] = 1; flashKind[Cur().bin] = 1; }
    phase = Feedback; phaseT = 0;
  }
  void Advance() {
    qi++; cardPos = Vector2{640, 236};
    if (qi >= queue.size()) { phase = Done; phaseT = 0; float sc = total ? 100.0f * firstTry / total : 0; MiniFinish(R->id, sc, firstTry * 20); Audio::Play(Sfx::Win, 1.1f, 0.7f); }
    else { phase = Play; phaseT = 0; Audio::Play(Sfx::Whoosh, 1.3f, 0.4f); }
  }
  void Update(float dt) override {
    t += dt; phaseT += dt; for (auto& f : flash) if (f > 0) f -= dt * 1.2f;
    if (pause.open) { int r = pause.Update(); if (r == 1) { if (onDone) onDone(-1); App::Pop(); } return; }
    if (phase != Done && In::Back()) { pause.Open("PAUSED", {"Resume", "Quit mini-game"}); return; }
    int n = (int)R->bins.size();
    if (phase == Intro) { if (phaseT > 0.2f && (In::Accept() || In::Click())) { In::EatClick(); phase = Play; phaseT = 0; Audio::Play(Sfx::Whoosh, 1.3f, 0.4f); } }
    else if (phase == Play) {
      float slide = EaseOut(phaseT / 0.3f); if (!dragging) cardPos.x = -400 + (640 + 400) * slide;
      if (phaseT < 0.15f) return;
      for (int b = 0; b < n; b++) if (In::Pressed(KEY_ZERO + R->keyStart + b) || In::Pressed(KEY_KP_0 + R->keyStart + b)) { Pick(b); return; }
      if (In::Cmd("right")) { Pick(Cur().bin); return; }
      if (In::Cmd("wrong")) { Pick((Cur().bin + 1) % n); return; }
      Vector2 m = In::Mouse();
      if (In::Click()) {
        for (int b = 0; b < n; b++) if (CheckCollisionPointRec(m, BinRect(b))) { Pick(b); return; }
        if (CheckCollisionPointRec(m, CardRect())) { dragging = true; dragOff = Vector2{cardPos.x - m.x, cardPos.y - m.y}; }
      }
      if (dragging) {
        cardPos = Vector2{m.x + dragOff.x, m.y + dragOff.y};
        if (In::MouseReleased() || !In::MouseDown()) { dragging = false; for (int b = 0; b < n; b++) if (CheckCollisionPointRec(m, BinRect(b))) { Pick(b); return; } cardPos = Vector2{640, 236}; }
      }
    } else if (phase == Feedback) {
      bool go = phaseT > 0.35f && (In::Accept() || In::Click() || In::Cmd("next"));
      for (int b = 0; b < n; b++) if (phaseT > 0.35f && In::Pressed(KEY_ZERO + R->keyStart + b)) go = true;
      if (right && phaseT > 1.6f) go = true;
      if (go) { In::EatClick(); In::EatKeys(); Advance(); }
    } else if (phase == Done) {
      if (In::Pressed(KEY_R)) { Build(); return; }
      if (phaseT > 0.5f && (In::Accept() || In::Back() || In::Click())) { if (onDone) onDone(total ? 100.0f * firstTry / total : 0); App::Pop(); }
    }
  }
  void Draw() override {
    ClearBackground(Pal::Bg);
    DrawRectangleGradientV(0, 0, VW, VH, Color{10, 20, 20, 255}, Color{8, 14, 12, 255});
    DrawHeader("SORTING CONVEYOR:  " + R->title, phase == Intro || phase == Done ? "" : Fmt("%d / %d   first-try %d", std::min((int)qi + 1, (int)queue.size()), (int)queue.size(), firstTry));
    int n = (int)R->bins.size();
    if (phase == Intro) {
      Panel(Rectangle{190, 130, 900, 460}, Pal::Panel, Pal::Green, 0.04f);
      TextC(R->title, VW / 2.0f, 156, 30, Pal::Green);
      float y = 210; y += TextBox(R->intro, Rectangle{240, y, 800, 200}, 20, Pal::Text, true) + 20;
      TextC("Bins:", VW / 2.0f, y, 16, Pal::Gold); y += 26;
      for (int b = 0; b < n; b++) { TextC(Fmt("[%d]  %s", b + R->keyStart, R->bins[b].c_str()), VW / 2.0f, y, 16, Pal::Text); y += 24; }
      TextC("Press the bin's number, click a bin, or drag the card into it.", VW / 2.0f, 524, 16, Pal::Dim);
      TextC("ENTER to start", VW / 2.0f, 552, 20, fmodf(t, 1) < 0.6f ? Pal::Green : Pal::GreenDim);
      return;
    }
    if (phase == Done) {
      Panel(Rectangle{150, 90, 980, 580}, Pal::Panel, Pal::Green, 0.04f);
      TextC("ROUND COMPLETE", VW / 2.0f, 112, 40, Pal::Green);
      int pct = total ? 100 * firstTry / total : 0;
      TextC(Fmt("%d of %d sorted correctly on the first try  (%d%%)", firstTry, total, pct), VW / 2.0f, 168, 20, Pal::Text);
      Stars(VW / 2.0f, 220, pct >= 90 ? 3 : (pct >= 70 ? 2 : (pct >= 50 ? 1 : 0)), 16);
      float y = 262;
      if (missed.empty()) TextC("Nothing missed. Clean belt.", VW / 2.0f, y, 20, Pal::Gold);
      else {
        Text("Worth another look:", 190, y, 16, Pal::Gold); y += 28;
        for (size_t i = 0; i < missed.size() && y < 590; i++) {
          const SortItem& it = R->items[missed[i]];
          y += TextBox(Fmt("- %s", it.text.c_str()), Rectangle{190, y, 900, 60}, 14, Pal::Text);
          y += TextBox(Fmt("   -> %s.  %s", Name(it.bin).c_str(), it.why.c_str()), Rectangle{190, y, 900, 60}, 14, Pal::Green) + 6;
        }
      }
      TextC("ENTER: continue        R: play again", VW / 2.0f, 630, 20, Pal::Gold);
      return;
    }
    // belt
    DrawRectangle(0, 300, VW, 26, Color{30, 36, 40, 255}); DrawRectangle(0, 296, VW, 4, Color{60, 70, 76, 255}); DrawRectangle(0, 326, VW, 4, Color{60, 70, 76, 255});
    for (int i = -1; i < 30; i++) { float x = i * 48 + fmodf(t * 90, 48.0f); Tri(Vector2{x, 304}, Vector2{x + 14, 313}, Vector2{x, 322}, Color{52, 62, 68, 255}); }
    // bins
    if (Grid()) {
      TextC("Need MET", 495, 428, 16, Pal::Gold); TextC("Need UNMET", 995, 428, 16, Pal::Gold);
      TextBox("User AWARE", Rectangle{60, 490, 180, 60}, 16, Pal::Gold, true); TextBox("User UNAWARE", Rectangle{60, 608, 180, 60}, 16, Pal::Gold, true);
    }
    Vector2 m = In::Mouse();
    for (int b = 0; b < n; b++) {
      Rectangle r = BinRect(b); bool hov = CheckCollisionPointRec(m, r) && phase == Play;
      Color border = hov ? Pal::Gold : Pal::Line, fill = Pal::Panel;
      if (flash[b] > 0) { Color fc = flashKind[b] == 1 ? Pal::Green : Pal::Red; fill = Mix(fill, fc, 0.5f * flash[b]); border = fc; }
      if (phase == Feedback && b == Cur().bin) border = Pal::Green;
      DrawRectangleRounded(r, 0.08f, 6, fill); DrawRectangleRoundedLinesEx(r, 0.08f, 6, 3, border);
      DrawRectangleRounded(Rectangle{r.x + 8, r.y + 8, 30, 30}, 0.3f, 4, Color{0, 0, 0, 100}); TextC(Fmt("%d", b + R->keyStart), r.x + 23, r.y + 13, 20, Pal::Gold);
      float sz = n >= 6 ? 14.0f : (n >= 4 ? 16.0f : 20.0f);
      if (Grid()) TextBox(R->bins[b], Rectangle{r.x + 48, r.y + 12, r.width - 60, r.height}, 20, Pal::Text);
      else TextBox(R->bins[b], Rectangle{r.x + 10, r.y + 52, r.width - 20, r.height - 60}, sz, Pal::Text, true);
    }
    // feedback strip
    if (phase == Feedback) {
      const SortItem& it = Cur(); Rectangle fr{40, 334, 1200, 88};
      Panel(fr, right ? Color{14, 40, 26, 250} : Color{44, 18, 20, 250}, right ? Pal::Green : Pal::Red, 0.1f);
      std::string head = right ? "CORRECT:  " + Name(it.bin) : "NOT QUITE - it belongs in:  " + Name(it.bin);
      Text(head, fr.x + 16, fr.y + 8, 20, right ? Pal::Green : Pal::Red);
      TextBox(it.why, Rectangle{fr.x + 16, fr.y + 34, 1030, 60}, 16, Pal::Text);
      if (phaseT > 0.35f) TextR(right ? "ENTER >" : "ENTER > (it will come back)", fr.x + fr.width - 16, fr.y + fr.height - 26, 14, Pal::Gold);
    } else TextC("Which bin?  Press its number, click it, or drag the card.", VW / 2.0f, 372, 16, Pal::Dim);
    // card
    Rectangle c = CardRect(); float tilt = dragging ? 0 : sinf(t * 3) * 0.0f; (void)tilt;
    DrawRectangleRounded(Rectangle{c.x + 6, c.y + 8, c.width, c.height}, 0.12f, 6, Color{0, 0, 0, 110});
    DrawRectangleRounded(c, 0.12f, 6, Color{244, 240, 226, 255}); DrawRectangleRoundedLinesEx(c, 0.12f, 6, 3, phase == Feedback ? (right ? Pal::Green : Pal::Red) : Pal::Gold);
    const std::string& s = Cur().text; float sz = TextBoxH(s, c.width - 40, 20) > 84 ? 16.0f : 20.0f; float th = TextBoxH(s, c.width - 40, sz);
    TextBox(s, Rectangle{c.x + 20, c.y + (c.height - th) / 2 + 2, c.width - 40, c.height}, sz, Pal::Ink, true);
    if (isRetry[qi]) { DrawRectangleRounded(Rectangle{c.x + 10, c.y - 12, 80, 20}, 0.5f, 4, Pal::Red); TextC("RETRY", c.x + 50, c.y - 9, 12, RAYWHITE); }
    pause.Draw();
  }
};
}  // namespace

Scene* MakeMini(const std::string& id, std::function<void(float)> onDone) {
  auto it = db.sorts.find(id);
  if (it != db.sorts.end()) return new SortScene(&it->second, std::move(onDone));
  if (id == "fitts") return MakeFitts(std::move(onDone));
  if (id == "hick") return MakeHick(std::move(onDone));
  if (id == "deadline") return MakeDeadline(std::move(onDone));
  if (id == "bughunt") return MakeBugHunt(std::move(onDone));
  if (id == "memory") return MakeMemoryLab(std::move(onDone));
  if (id == "perception") return MakePerceptionLab(std::move(onDone));
  if (id == "contrast") return MakeContrastLab(std::move(onDone));
  if (id == "slips") return MakeSlipTest(std::move(onDone));
  if (id == "darkhunt") return MakeDarkHunt(std::move(onDone));
  return MakeMissingMini(id, std::move(onDone));
}
