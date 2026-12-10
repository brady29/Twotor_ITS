// battle.cpp - the quiz battle. One class runs four modes:
//   Boss     - a level's Design Review: 3 hearts, streaks multiply damage
//   Overtime - endless mixed review, weighted toward the Bug Backlog
//   Backlog  - squash the bugs that are due
//   Exam     - Jensen's Keynote: 30 MCQs out of 60, then 2 self-marked short answers
// In every mode the explanation is shown after every answer before moving on.
#include "game.h"
#include <algorithm>
#include <cmath>
#include <deque>
#include <map>
#include <set>

namespace {
void Heart(float x, float y, float s, Color c) {
  DrawCircle((int)(x - 5 * s), (int)(y - 3 * s), 6.2f * s, c); DrawCircle((int)(x + 5 * s), (int)(y - 3 * s), 6.2f * s, c);
  Tri(Vector2{x - 10.6f * s, y}, Vector2{x + 10.6f * s, y}, Vector2{x, y + 12 * s}, c);
}
const char* kLectureNames[12] = {"", "L2-3 HCI basics", "L4-5 Needfinding", "L6 Analysis", "L7-8 Tasks & HTA", "L9-11 User testing",
                                 "L12 Perception", "L13 Memory", "L14-15 Hick/Fitts/deadlines", "L16 Errors", "L17 Heuristics & dark patterns", "L18 Accessibility"};

struct BattleScene : Scene {
  BattleMode mode; int level; const LevelDef* L; std::function<void(const BattleResult&)> onDone;
  std::vector<const Question*> queue; size_t qi = 0; std::deque<std::string> recent;
  const Question* q = nullptr; std::vector<int> order; int chosen = -1, sel = 0; bool wasRight = false, wasBug = false;
  enum Phase { Intro, Ask, Explain, Victory, Defeat, Summary, ShortWrite, ShortMark, ExamDone } phase = Intro;
  float t = 0, phaseT = 0, hp = 100, hpShown = 100; int hearts = 3, streak = 0, bestStreak = 0, correct = 0, wrong = 0, score = 0; long xp = 0;
  float hurt = 0, attack = -1, playerHurt = 0, bolt = -1, pendingDmg = 0, lastDmg = 0, tauntT = 0, examT = 0; std::string taunt;
  std::string bossStyle, bossName, room; int bossKills = 0, total = 0, toastGap = 2;
  std::map<int, std::pair<int, int>> tally; PauseMenu pause;
  std::vector<const ShortAnswer*> sa; int saIdx = 0; std::string typed; bool tick[3] = {false, false, false}; int mark = 0; bool markTouched = false; std::vector<int> saMarks; float saT = 0;
  int stars = 0; bool saved = false;

  BattleScene(BattleMode m, int lvl, std::function<void(const BattleResult&)> cb) : mode(m), level(lvl), L(db.Level(lvl)), onDone(std::move(cb)) {
    BeginSession();
    room = L ? L->room : "memory";
    if (mode == BattleMode::Boss) {
      bossStyle = L->bossStyle; bossName = L->bossName;
      auto all = db.ForLevel(level); queue = PickForLevel(level, 12);
      std::set<std::string> have; for (auto* x : queue) have.insert(x->id);
      Shuffle(all); for (auto* x : all) if (!have.count(x->id)) queue.push_back(x);
      int added = 0;
      for (auto* b : DueBacklog()) { if (added >= 3) break; if (have.count(b->id)) continue; size_t at = (size_t)RandInt(1, std::min<int>(7, (int)queue.size())); queue.insert(queue.begin() + at, b); have.insert(b->id); added++; }
    } else if (mode == BattleMode::Backlog) {
      bossStyle = "modal"; bossName = "The Bug Backlog"; queue = DueBacklog();
      if (queue.empty()) for (auto& kv : save.backlog) if (auto* x = db.Find(kv.first)) queue.push_back(x);
      Shuffle(queue); total = (int)queue.size();
    } else if (mode == BattleMode::Exam) {
      bossStyle = "keynote"; bossName = "Jensen's Keynote"; room = "keynote"; BuildExam(); total = (int)queue.size();
      auto pool = db.shortAnswers; std::vector<const ShortAnswer*> ptrs; for (auto& s : db.shortAnswers) ptrs.push_back(&s);
      Shuffle(ptrs); for (size_t i = 0; i < ptrs.size() && i < 2; i++) sa.push_back(ptrs[i]);
    } else NewOvertimeBoss();
    phase = Intro; phaseT = 0;
    if (mode == BattleMode::Exam) Audio::Play(Sfx::Fanfare); else Audio::Play(Sfx::Whoosh);
  }
  void BuildExam() {
    // 30 questions weighted to Lectures 12-18: 21 from levels 6-11, 9 from levels 1-5.
    auto take = [&](std::vector<int> lv, int n) {
      Shuffle(lv); std::map<int, std::vector<const Question*>> pools; for (int l : lv) { pools[l] = db.ForLevel(l); Shuffle(pools[l]); }
      int got = 0, guard = 0;
      while (got < n && guard++ < 1000) for (int l : lv) { if (got >= n) break; auto& p = pools[l]; if (p.empty()) continue; queue.push_back(p.back()); p.pop_back(); got++; }
    };
    take({6, 7, 8, 9, 10, 11}, 21); take({1, 2, 3, 4, 5}, 9); Shuffle(queue);
  }
  void NewOvertimeBoss() {
    static const char* styles[] = {"wyrm", "lurker", "cluster", "tangle", "ogre", "phantom", "wraith", "fiend", "modal", "darklord", "ghost"};
    int i = RandInt(0, 10); bossStyle = styles[i]; const LevelDef* d = db.Level(i + 1); bossName = d ? d->bossName : "Overtime Ticket"; room = d ? d->room : "memory";
    hp = hpShown = 100;
  }
  const Question* PickOvertime() {
    auto isRecent = [&](const Question* x) { return std::find(recent.begin(), recent.end(), x->id) != recent.end(); };
    float r = Rand01();
    auto due = DueBacklog(); due.erase(std::remove_if(due.begin(), due.end(), isRecent), due.end());
    if (!due.empty() && r < 0.55f) return due[0];
    if (r < 0.70f) { std::vector<const Question*> bl; for (auto& kv : save.backlog) if (auto* x = db.Find(kv.first)) if (!isRecent(x)) bl.push_back(x); if (!bl.empty()) return bl[RandInt(0, (int)bl.size() - 1)]; }
    std::vector<const Question*> pool; std::vector<float> w; float sum = 0;
    for (auto& x : db.questions) {
      if (isRecent(&x)) continue; auto it = save.q.find(x.id);
      float wt = 1.0f; if (it == save.q.end() || it->second.seen == 0) wt += 1.5f; else wt += 2.0f * (1.0f - (float)it->second.right / it->second.seen);
      if (x.level >= 6) wt += 0.5f;
      pool.push_back(&x); w.push_back(wt); sum += wt;
    }
    if (pool.empty()) return &db.questions[RandInt(0, (int)db.questions.size() - 1)];
    float pick = Rand01() * sum; for (size_t i = 0; i < pool.size(); i++) { pick -= w[i]; if (pick <= 0) return pool[i]; }
    return pool.back();
  }
  void NextQuestion() {
    if (mode == BattleMode::Overtime) q = PickOvertime();
    else {
      if (qi >= queue.size()) { if (mode == BattleMode::Boss) { queue = db.ForLevel(level); Shuffle(queue); qi = 0; } else return; }
      q = queue[qi++];
    }
    recent.push_back(q->id); if (recent.size() > 14) recent.pop_front();
    order.clear(); for (int i = 0; i < (int)q->options.size(); i++) order.push_back(i);
    if (q->shuffle) Shuffle(order);
    chosen = -1; sel = 0; phase = Ask; phaseT = 0;
    wasBug = save.backlog.count(q->id) > 0;
  }
  bool DoubleXp() const { return q && db.Level(q->level) && db.Level(q->level)->doubleXp; }
  void Answer(int i) {
    chosen = i; wasRight = order[i] == q->answer;
    RecordAnswer(*q, wasRight);
    tally[q->level].second++; if (wasRight) tally[q->level].first++;
    float progress = total > 0 ? 100.0f / total : 0;
    if (wasRight) {
      streak++; bestStreak = std::max(bestStreak, streak); correct++;
      float mult = 1.0f + 0.25f * std::min(streak - 1, 4); int pts = (int)(100 * mult);
      score += pts; xp += pts * (DoubleXp() ? 2 : 1);
      pendingDmg = mode == BattleMode::Boss ? 5.8f * mult : (mode == BattleMode::Overtime ? 22 * mult : progress);
      lastDmg = pendingDmg; bolt = 0.22f; Audio::Play(Sfx::Correct, 1.0f + 0.04f * std::min(streak, 6));
    } else {
      streak = 0; wrong++; attack = 0; Audio::Play(Sfx::Wrong);
      if (mode == BattleMode::Boss) hearts--;
      if (mode == BattleMode::Backlog || mode == BattleMode::Exam) hp = std::max(0.0f, hp - progress);
      if (L && !L->taunts.empty() && mode != BattleMode::Overtime) { taunt = L->taunts[RandInt(0, (int)L->taunts.size() - 1)]; tauntT = 3.5f; }
    }
    phase = Explain; phaseT = 0;
  }
  void Continue() {
    if (mode == BattleMode::Boss) {
      if (hp <= 0.5f) { Enter(Victory); return; }
      if (hearts <= 0) { Enter(Defeat); return; }
    } else if (mode == BattleMode::Overtime) {
      if (hp <= 0.5f) { bossKills++; Fx::Burst(Vector2{980, 130}, Pal::Gold, 40, 420); Audio::Play(Sfx::Win, 1.2f, 0.7f); xp += 150; NewOvertimeBoss(); }
    } else if (qi >= queue.size()) {
      if (mode == BattleMode::Exam && !sa.empty()) { saIdx = 0; StartShort(); return; }
      Enter(mode == BattleMode::Exam ? ExamDone : Summary); return;
    }
    if (mode != BattleMode::Exam && --toastGap <= 0 && !db.interruptions.empty() && Rand01() < 0.45f) {
      toastGap = 3;
      std::string line = db.interruptions[RandInt(0, (int)db.interruptions.size() - 1)];
      if (streak == 3) line = "Three in a row! That's a 3x... I want to say 'core'?";
      if (streak == 5) line = "Five in a row. The jacket just slow-clapped. I didn't know it could do that.";
      Fx::Toast("jensen", line);
    }
    NextQuestion();
  }
  void StartShort() { typed.clear(); tick[0] = tick[1] = tick[2] = false; mark = 0; markTouched = false; saT = 0; phase = ShortWrite; phaseT = 0; }
  int McqMarks() const { return correct * 2; }
  int SaTotal() const { int s = 0; for (int m : saMarks) s += m; return s; }
  int Projected() const { float saPart = saMarks.empty() ? 0 : (float)SaTotal() / (8.0f * saMarks.size()) * 40.0f; return (int)(McqMarks() + saPart + 0.5f); }
  void Enter(Phase p) {
    phase = p; phaseT = 0;
    if (saved) return;
    if (p == Victory) {
      stars = std::max(1, hearts); Audio::Play(Sfx::Win); Fx::Burst(Vector2{980, 130}, Pal::Gold, 60, 520); Fx::Burst(Vector2{980, 130}, Pal::Green, 40, 380); Fx::Shake(14);
      xp += 300 * (L && L->doubleXp ? 2 : 1);
      save.stars[level] = std::max(save.stars[level], stars); save.best[level] = std::max(save.best[level], score);
    } else if (p == Defeat) { Audio::Play(Sfx::Lose); }
    else if (p == Summary) {
      Audio::Play(Sfx::Win, 1.0f, 0.7f);
      if (mode == BattleMode::Overtime) { save.overtimeBestStreak = std::max(save.overtimeBestStreak, bestStreak); save.overtimeBestScore = std::max(save.overtimeBestScore, score); }
    } else if (p == ExamDone) {
      Audio::Play(Sfx::Fanfare); int pr = Projected();
      stars = pr >= 85 ? 3 : (pr >= 70 ? 2 : (pr >= 50 ? 1 : 0)); xp += 1000;
      save.examBest = std::max(save.examBest, McqMarks()); save.examBestShort = std::max(save.examBestShort, SaTotal()); save.examRuns++;
      save.stars[12] = std::max(save.stars[12], stars); save.best[12] = std::max(save.best[12], pr);
    }
    if (p == Victory || p == Defeat || p == Summary || p == ExamDone) { save.xp += xp; saved = true; save.Store(); }
  }
  void Finish(bool won) {
    BattleResult r; r.finished = true; r.won = won; r.correct = correct; r.wrong = wrong; r.heartsLeft = hearts; r.score = score; r.bestStreak = bestStreak; r.xp = xp;
    if (!saved) { save.xp += xp; saved = true; save.Store(); }
    if (onDone) onDone(r);
    App::Pop();
  }
  // ---- layout ----
  Rectangle OptRect(int i) const { int n = (int)order.size(); float h = (240.0f - (n - 1) * 5) / n; return Rectangle{40, 346 + i * (h + 5), 1200, h}; }

  void Update(float dt) override {
    t += dt; phaseT += dt;
    if (hurt > 0) hurt = std::max(0.0f, hurt - dt * 3); if (playerHurt > 0) playerHurt = std::max(0.0f, playerHurt - dt * 2.5f);
    if (tauntT > 0) tauntT -= dt;
    hpShown += (hp - hpShown) * std::min(1.0f, dt * 8);
    if (bolt >= 0) { bolt -= dt; if (bolt < 0) { hp = std::max(0.0f, hp - pendingDmg); hurt = 1; Fx::Shake(streak >= 3 ? 12.0f : 7.0f); Fx::Burst(Vector2{960, 130}, Pal::Green, 16 + streak * 3); Fx::FloatText(mode == BattleMode::Boss || mode == BattleMode::Overtime ? Fmt("-%d", (int)(lastDmg + 0.5f)) : "+2 marks", Vector2{960, 60}, Pal::Gold, 30); Audio::Play(streak >= 3 ? Sfx::BigHit : Sfx::Hit); } }
    if (attack >= 0) { float before = attack; attack += dt * 2.4f; if (before < 0.5f && attack >= 0.5f) { playerHurt = 1; Fx::Shake(10); Fx::Flash(Pal::Red, 0.3f); Audio::Play(Sfx::Hurt); if (mode == BattleMode::Boss) Fx::Burst(Vector2{40.0f + hearts * 34, 82}, Pal::Red, 14); } if (attack >= 1) attack = -1; }

    if (pause.open) {
      int r = pause.Update();
      if (mode == BattleMode::Boss) { if (r == 1) App::Replace(MakeBattle(mode, level, onDone)); if (r == 2) Finish(false); }
      else if (mode == BattleMode::Overtime || mode == BattleMode::Backlog) { if (r == 1) Enter(Summary); }
      else if (r == 1) Finish(false);
      return;
    }
    switch (phase) {
      case Intro: if (phaseT > 2.2f || (phaseT > 0.3f && (In::Accept() || In::Click()))) { In::EatClick(); In::EatKeys(); NextQuestion(); if (!q) Enter(Summary); } break;
      case Ask: {
        if (mode == BattleMode::Exam) examT += dt;
        if (In::Back()) {
          if (mode == BattleMode::Boss) pause.Open("PAUSED", {"Resume", "Retry this review", "Leave (back to the room)"});
          else if (mode == BattleMode::Overtime) pause.Open("OVERTIME", {"Keep working", "Clock out (see summary)"});
          else if (mode == BattleMode::Backlog) pause.Open("BUG BACKLOG", {"Keep squashing", "Stop (see summary)"});
          else pause.Open("KEYNOTE", {"Resume", "Walk off stage (abandon exam)"});
          break;
        }
        int n = (int)order.size(), pick = -1;
        if (In::Pressed(KEY_UP) || In::Pressed(KEY_W)) { sel = (sel + n - 1) % n; Audio::Play(Sfx::Tick); }
        if (In::Pressed(KEY_DOWN) || In::Pressed(KEY_S)) { sel = (sel + 1) % n; Audio::Play(Sfx::Tick); }
        for (int i = 0; i < n; i++) { if (In::Pressed(KEY_ONE + i) || In::Pressed(KEY_KP_1 + i)) pick = i; if (Hover(OptRect(i))) { if (In::Moved()) sel = i; if (In::Click()) pick = i; } }
        if (phaseT > 0.25f && In::Accept()) pick = sel;
        if (In::Cmd("right")) for (int i = 0; i < n; i++) if (order[i] == q->answer) pick = i;
        if (In::Cmd("wrong")) for (int i = 0; i < n; i++) if (order[i] != q->answer) pick = i;
        if (pick >= 0) { In::EatClick(); In::EatKeys(); Answer(pick); }
        break; }
      case Explain:
        if (mode == BattleMode::Exam) examT += dt;
        if (phaseT > 0.45f && bolt < 0 && attack < 0 && (In::Accept() || In::Click() || In::Cmd("next"))) { In::EatClick(); In::EatKeys(); Continue(); }
        break;
      case Victory: if (phaseT > 1.0f && (In::Accept() || In::Click())) Finish(true); break;
      case Defeat:
        if (phaseT > 0.6f) { if (In::Accept() || In::Pressed(KEY_R)) App::Replace(MakeBattle(mode, level, onDone)); else if (In::Back()) Finish(false); }
        break;
      case Summary: if (phaseT > 0.5f && (In::Accept() || In::Back() || In::Click())) Finish(true); break;
      case ShortWrite: UpdateWrite(dt); break;
      case ShortMark: UpdateMark(); break;
      case ExamDone: if (phaseT > 1.0f && (In::Accept() || In::Click())) Finish(true); break;
    }
  }
  void UpdateWrite(float dt) {
    saT += dt;
    bool ctrl = In::Down(KEY_LEFT_CONTROL) || In::Down(KEY_RIGHT_CONTROL);
    int c; while ((c = In::PopChar()) != 0) if (c >= 32 && c < 127 && typed.size() < 3000) typed += (char)c;
    if (In::AnyKeyRepeat(KEY_BACKSPACE) && !typed.empty()) typed.pop_back();
    if (ctrl && In::Pressed(KEY_V) && !In::Scripted()) { const char* clip = GetClipboardText(); if (clip) typed += Ascii(clip); }
    bool submit = (ctrl && (In::Pressed(KEY_ENTER) || In::Pressed(KEY_KP_ENTER))) || In::Cmd("submit") || In::Pressed(KEY_TAB);
    if (!ctrl && !submit && (In::Pressed(KEY_ENTER) || In::Pressed(KEY_KP_ENTER))) typed += '\n';
    if (Hover(Rectangle{1000, 656, 240, 48}) && In::Click()) submit = true;
    if (submit) { In::EatClick(); In::EatKeys(); Audio::Play(Sfx::Select); phase = ShortMark; phaseT = 0; }
  }
  void UpdateMark() {
    for (int i = 0; i < 3; i++) if (In::Pressed(KEY_ONE + i) || (Hover(Rectangle{60, 566 + i * 38.0f, 560, 32}) && In::Click())) { tick[i] = !tick[i]; Audio::Play(Sfx::Tick); if (!markTouched) mark = (int)((tick[0] + tick[1] + tick[2]) * 8 / 3.0f + 0.5f); }
    if (In::Pressed(KEY_LEFT) && mark > 0) { mark--; markTouched = true; Audio::Play(Sfx::Tick); }
    if (In::Pressed(KEY_RIGHT) && mark < 8) { mark++; markTouched = true; Audio::Play(Sfx::Tick); }
    for (int m = 0; m <= 8; m++) if (Hover(Rectangle{660 + m * 44.0f, 600, 38, 38}) && In::Click()) { mark = m; markTouched = true; Audio::Play(Sfx::Tick); }
    if (phaseT > 0.4f && (In::Accept() || In::Cmd("next") || (Hover(Rectangle{1040, 650, 200, 48}) && In::Click()))) {
      In::EatClick(); In::EatKeys(); saMarks.push_back(mark); saIdx++; Audio::Play(Sfx::Select);
      if (saIdx < (int)sa.size()) StartShort(); else Enter(ExamDone);
    }
  }

  // ------------------------------------------------------------- drawing --
  void DrawArena() {
    DrawBattleBg(room, level, t);
    float px = 230, py = 232; float lunge = bolt >= 0 ? 24 : 0;
    Look me = LookFor("intern"); if (playerHurt > 0) { me.top = Mix(me.top, Pal::Red, playerHurt); me.skin = Mix(me.skin, Pal::Red, playerHurt * 0.5f); }
    DrawPerson(me, px + lunge + (playerHurt > 0 ? sinf(t * 80) * 5 * playerHurt : 0), py, 2.3f, 1, 0, t, false);
    float atk = attack >= 0 ? sinf(attack * PI) : 0; float frac = Clamp01(hpShown / 100.0f);
    float intro = phase == Intro ? (1 - EaseOut(phaseT / 0.7f)) * 500 : 0;
    bool dead = phase == Victory;
    if (mode == BattleMode::Exam) {
      DrawBoss("keynote", 600 + intro, 150, 0.62f, t, hurt, frac, atk * 0.5f);
      int slide = std::min((int)qi, total);
      TextC(Fmt("SLIDE %d / %d", slide, total), 980, 28, 30, Pal::Green);
      TextC(Fmt("MCQ score: %d / %d", McqMarks(), total * 2), 980, 70, 20, RAYWHITE);
      int sec = (int)examT; TextC(Fmt("%02d:%02d elapsed  (budget about 50:00)", sec / 60, sec % 60), 980, 104, 14, Pal::Dim);
      Bar(Rectangle{790, 130, 380, 18}, (float)slide / std::max(1, total), Pal::Green);
    } else if (!dead || phaseT < 0.5f) {
      float sc = dead ? 1 - phaseT * 2 : 0.98f;
      if (sc > 0.02f) DrawBoss(bossStyle, 980 + intro, 128, sc, t, hurt, frac, atk);
    }
    if (bolt >= 0) { float u = 1 - bolt / 0.22f; Vector2 a{px + 60, py - 70}, b{950, 130}; Vector2 p{a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u - sinf(u * PI) * 30}; DrawGlow(p.x, p.y, 40, Pal::Green); DrawCircleV(p, 10, Pal::Green); DrawCircleV(p, 5, RAYWHITE); }
    if (tauntT > 0 && mode != BattleMode::Exam) { float w = std::min(360.0f, TextW(taunt, 14) + 28); float h = TextBoxH(taunt, w - 24, 14) + 16; Rectangle r{760 - w, 70, w, h}; Panel(r, Color{250, 250, 250, 240}, Pal::Ink, 0.3f); Tri(Vector2{r.x + r.width - 2, r.y + 14}, Vector2{r.x + r.width + 18, r.y + 22}, Vector2{r.x + r.width - 2, r.y + 30}, Color{250, 250, 250, 240}); TextBox(taunt, Rectangle{r.x + 12, r.y + 9, w - 24, h}, 14, Pal::Ink); }
    if (tauntT > 0 && mode == BattleMode::Exam) { Rectangle r{300, 20, 250, 60}; Panel(r, Color{250, 250, 250, 240}, Pal::Ink, 0.3f); TextBox(taunt, Rectangle{r.x + 10, r.y + 8, 230, 50}, 14, Pal::Ink); }
    // HUD
    if (mode == BattleMode::Boss) { for (int i = 0; i < 3; i++) Heart(40.0f + i * 34, 78, 1.3f, i < hearts ? Pal::Red : Color{60, 40, 44, 255}); }
    std::string title = mode == BattleMode::Boss ? (L->hour + "  DESIGN REVIEW") : mode == BattleMode::Overtime ? "OVERTIME" : mode == BattleMode::Backlog ? "BUG BACKLOG" : "7:00  THE KEYNOTE";
    Text(title, 24, 12, 20, Pal::Green);
    if (streak >= 2) { float mult = 1.0f + 0.25f * std::min(streak - 1, 4); Text(Fmt("STREAK %d   damage x%.2g", streak, mult), 330, 12, 16, Pal::Gold); }
    Text(Fmt("Score %d", score), 24, 40, 14, Pal::Dim);
    if (mode == BattleMode::Overtime) Text(Fmt("Answered %d  -  correct %d  -  tickets closed %d", correct + wrong, correct, bossKills), 24, 60, 14, Pal::Dim);
    if (mode != BattleMode::Exam) {
      TextR(bossName, VW - 24, 10, 20, RAYWHITE);
      Bar(Rectangle{VW - 424.0f, 36, 400, 18}, frac, frac > 0.5f ? Pal::Red : Pal::Gold);
      if (mode == BattleMode::Backlog) TextR(Fmt("%d bug(s) left", std::max(0, total - (int)qi + (phase == Ask ? 1 : 0))), VW - 24, 58, 14, Pal::Dim);
    }
  }
  void Chip(float& x, float y, const std::string& s, Color c) { float w = TextW(s, 12) + 16; DrawRectangleRounded(Rectangle{x, y, w, 18}, 0.5f, 4, c); Text(s, x + 8, y + 3, 12, Pal::Ink); x += w + 8; }
  void DrawQuestion() {
    if (!q) return;
    Panel(Rectangle{40, 244, 1200, 96}, Color{12, 22, 20, 245}, Pal::Line, 0.08f);
    float cx = 54; Chip(cx, 250, q->lecture, Pal::Green);
    if (wasBug) Chip(cx, 250, "BUG BACKLOG", Pal::Red);
    if (DoubleXp()) Chip(cx, 250, "2x XP", Pal::Blue);
    if (q->uncertain) Chip(cx, 250, "answer key unconfirmed", Pal::Gold);
    if (mode != BattleMode::Overtime && mode != BattleMode::Boss) TextR(Fmt("%d / %d", (int)qi, total), 1226, 252, 14, Pal::Dim);
    float size = TextBoxH(q->prompt, 1170, 20) > 60 ? 18.0f : 20.0f;
    TextBox(q->prompt, Rectangle{56, 274, 1170, 64}, size, RAYWHITE);
    for (int i = 0; i < (int)order.size(); i++) {
      Rectangle r = OptRect(i); bool isAns = order[i] == q->answer; Color fill = Pal::PanelHi, border = Pal::Line, tc = Pal::Text;
      if (phase == Ask) { if (i == sel) { fill = Mix(Pal::PanelHi, Pal::Green, 0.25f); border = Pal::Green; tc = RAYWHITE; } }
      else { if (isAns) { fill = Color{28, 96, 54, 255}; border = Pal::Green; tc = RAYWHITE; } else if (i == chosen) { fill = Color{110, 34, 38, 255}; border = Pal::Red; tc = RAYWHITE; } else { fill = Color{20, 28, 26, 255}; tc = Pal::Dim; } }
      DrawRectangleRounded(r, 0.2f, 6, fill); DrawRectangleRoundedLinesEx(r, 0.2f, 6, 2, border);
      DrawRectangleRounded(Rectangle{r.x + 8, r.y + (r.height - 30) / 2, 30, 30}, 0.3f, 4, Color{0, 0, 0, 90}); TextC(Fmt("%d", i + 1), r.x + 23, r.y + (r.height - 20) / 2, 20, border);
      const std::string& s = q->options[order[i]]; float sz = 18; if (TextBoxH(s, 1130, sz) > r.height - 6) sz = 15;
      float th = TextBoxH(s, 1130, sz); TextBox(s, Rectangle{r.x + 50, r.y + (r.height - th) / 2 + 2, 1130, r.height}, sz, tc);
      if (phase != Ask && isAns) TextR("correct answer", r.x + r.width - 14, r.y + 4, 12, Pal::Green);
      if (phase != Ask && i == chosen && !isAns) TextR("your answer", r.x + r.width - 14, r.y + 4, 12, Color{255, 170, 170, 255});
    }
    Rectangle ep{40, 592, 1200, 122};
    if (phase == Explain) {
      Panel(ep, wasRight ? Color{14, 40, 26, 250} : Color{44, 18, 20, 250}, wasRight ? Pal::Green : Pal::Red, 0.08f);
      std::string head = wasRight ? (streak >= 3 ? "CORRECT!  Streak bonus!" : "CORRECT!") : "NOT QUITE.";
      Text(head, ep.x + 16, ep.y + 9, 20, wasRight ? Pal::Green : Pal::Red);
      float hx = ep.x + 28 + TextW(head, 20);
      if (!wasRight) Text(mode == BattleMode::Boss ? "You lose a heart. Filed in the Bug Backlog - it will come back next session." : "Filed in the Bug Backlog - it will come back next session.", hx, ep.y + 13, 14, Color{255, 170, 170, 255});
      else if (wasBug) Text(save.backlog.count(q->id) ? "Backlog bug: 1 of 2 correct answers. It returns once more in two sessions." : "Backlog bug closed!", hx, ep.y + 13, 14, Pal::Gold);
      std::string ex = (q->uncertain ? std::string("(answer key unconfirmed) ") : std::string()) + q->explanation;
      float sz = TextBoxH(ex, 1040, 16) > 84 ? 14.0f : 16.0f;
      TextBox(ex, Rectangle{ep.x + 16, ep.y + 36, 1040, 84}, sz, Pal::Text);
      if (!q->source.empty()) TextR(q->source, ep.x + ep.width - 14, ep.y + 10, 12, Pal::Dim);
      if (phaseT > 0.45f) { float b = fmodf(t, 0.9f) < 0.6f ? 1.0f : 0.5f; DrawRectangleRounded(Rectangle{ep.x + ep.width - 124, ep.y + ep.height - 44, 110, 34}, 0.4f, 4, Fade2(wasRight ? Pal::Green : Pal::Red, b)); TextC("ENTER >", ep.x + ep.width - 69, ep.y + ep.height - 36, 16, Pal::Ink); }
    } else if (phase == Ask) {
      TextC("Press 1-4 or click an answer   -   UP/DOWN + ENTER also works   -   ESC to pause", VW / 2.0f, 610, 14, Pal::Dim);
      if (mode == BattleMode::Boss) TextC("Correct = damage. Streaks multiply it. A wrong answer costs a heart. You always get the explanation.", VW / 2.0f, 636, 14, Fade2(Pal::Dim, 0.7f));
      if (mode == BattleMode::Overtime) TextC("Endless shift: no hearts, questions lean toward your Bug Backlog and weak spots.", VW / 2.0f, 636, 14, Fade2(Pal::Dim, 0.7f));
      if (mode == BattleMode::Exam) TextC("Mock exam: 2 marks each. Read every option - the real MCQs are similar but not identical to the quizzes.", VW / 2.0f, 636, 14, Fade2(Pal::Dim, 0.7f));
    }
  }
  void DrawTally(float x, float y, float w) {
    Text("By lecture", x, y, 16, Pal::Gold); y += 26;
    for (auto& kv : tally) {
      int lv = kv.first; if (lv < 1 || lv > 11) continue; float fr = kv.second.second ? (float)kv.second.first / kv.second.second : 0;
      Text(kLectureNames[lv], x, y, 14, Pal::Text); Bar(Rectangle{x + w - 190, y, 120, 14}, fr, fr >= 0.8f ? Pal::Green : (fr >= 0.5f ? Pal::Gold : Pal::Red));
      TextR(Fmt("%d/%d", kv.second.first, kv.second.second), x + w, y, 14, Pal::Text); y += 21;
    }
  }
  void DrawEndPanel() {
    DrawRectangle(0, 0, VW, VH, Color{0, 0, 0, 170});
    Rectangle p{250, 90, 780, 550}; Panel(p, Color{10, 20, 18, 250}, phase == Defeat ? Pal::Red : Pal::Green, 0.05f);
    float cx = p.x + p.width / 2;
    if (phase == Victory) {
      TextC("DESIGN REVIEW PASSED", cx, p.y + 24, 40, Pal::Green); TextC(bossName + " has been patched.", cx, p.y + 72, 20, Pal::Text);
      for (int i = 0; i < 3; i++) { float a = Clamp01((phaseT - 0.3f - i * 0.25f) / 0.25f); if (i < stars) StarShape(cx + (i - 1) * 90.0f, p.y + 150, 34 * EaseOut(a), Pal::Gold); else StarShape(cx + (i - 1) * 90.0f, p.y + 150, 34, Color{50, 60, 56, 255}); }
      TextC(Fmt("%d correct, %d missed   -   best streak %d   -   score %d", correct, wrong, bestStreak, score), cx, p.y + 206, 16, Pal::Text);
      TextC(Fmt("+%ld XP%s", xp, L && L->doubleXp ? "  (double XP hour)" : ""), cx, p.y + 232, 20, Pal::Gold);
      if (wrong) TextC(Fmt("%d question(s) filed in the Bug Backlog. They come back next session.", wrong), cx, p.y + 264, 14, Color{255, 170, 170, 255});
      DrawTally(p.x + 180, p.y + 300, 420);
      TextC("ENTER to continue", cx, p.y + p.height - 36, 20, fmodf(t, 1) < 0.6f ? Pal::Green : Pal::GreenDim);
    } else if (phase == Defeat) {
      TextC("REVIEW FAILED", cx, p.y + 30, 40, Pal::Red); TextC("The Bad UI shipped to production. It happens. Retry any time.", cx, p.y + 82, 16, Pal::Text);
      TextC(Fmt("%d correct, %d missed   -   +%ld XP anyway", correct, wrong, xp), cx, p.y + 120, 16, Pal::Text);
      TextC("Every miss is in your Bug Backlog and will resurface next session.", cx, p.y + 146, 14, Color{255, 170, 170, 255});
      DrawTally(p.x + 180, p.y + 200, 420);
      TextC("ENTER / R: retry        ESC: back to the room", cx, p.y + p.height - 36, 20, Pal::Gold);
    } else if (phase == Summary) {
      TextC(mode == BattleMode::Overtime ? "CLOCKED OUT" : "BACKLOG SESSION DONE", cx, p.y + 24, 40, Pal::Green);
      int n = correct + wrong; TextC(n ? Fmt("%d answered   -   %d correct (%d%%)   -   best streak %d", n, correct, correct * 100 / n, bestStreak) : std::string("Nothing answered this time."), cx, p.y + 80, 16, Pal::Text);
      TextC(Fmt("+%ld XP   -   Bug Backlog now holds %d question(s)", xp, BacklogSize()), cx, p.y + 108, 16, Pal::Gold);
      if (mode == BattleMode::Overtime) TextC(Fmt("Overtime records: best streak %d, best score %d", save.overtimeBestStreak, save.overtimeBestScore), cx, p.y + 134, 14, Pal::Dim);
      if (mode == BattleMode::Backlog && total == 0) TextC("Your backlog is empty. Miss something first (or don't).", cx, p.y + 134, 14, Pal::Dim);
      DrawTally(p.x + 180, p.y + 180, 420);
      TextC("ENTER to continue", cx, p.y + p.height - 36, 20, fmodf(t, 1) < 0.6f ? Pal::Green : Pal::GreenDim);
    }
  }
  void DrawWrite() {
    ClearBackground(Pal::Bg); const ShortAnswer* a = sa[saIdx];
    int sec = (int)saT; DrawHeader(Fmt("SHORT ANSWER %d of %d", saIdx + 1, (int)sa.size()), Fmt("8 marks  -  aim for about 12 min  -  %02d:%02d", sec / 60, sec % 60));
    float ph = TextBoxH(a->prompt, 1160, 18) + 44; Panel(Rectangle{40, 70, 1200, ph}, Pal::Panel, Pal::Gold, 0.05f);
    Text(a->lecture + "  " + a->title, 56, 78, 14, Pal::Gold); TextBox(a->prompt, Rectangle{56, 102, 1160, ph}, 18, RAYWHITE);
    float ty = 70 + ph + 10; Rectangle ta{40, ty, 1200, 640 - ty}; Panel(ta, Color{14, 22, 22, 255}, Pal::Line, 0.03f);
    std::string shown = typed + (fmodf(t, 1.0f) < 0.5f ? "_" : " ");
    auto lines = Wrap(shown, 1160, 18); int maxLines = (int)((ta.height - 20) / 23.4f); int first = std::max(0, (int)lines.size() - maxLines);
    for (int i = first; i < (int)lines.size(); i++) Text(lines[i], 56, ta.y + 12 + (i - first) * 23.4f, 18, Pal::Text);
    if (typed.empty()) Text("Type your answer here, as you would on paper...", 56, ta.y + 12, 18, Fade2(Pal::Dim, 0.6f));
    Text("Structure: name the concept  ->  apply it to THIS scenario  ->  give a concrete fix.", 40, 652, 16, Pal::Green);
    Text("ENTER = new line.  TAB or Ctrl+ENTER = submit and see the model answer.", 40, 678, 14, Pal::Dim);
    Rectangle b{1000, 656, 240, 48}; bool hov = Hover(b); DrawRectangleRounded(b, 0.25f, 6, hov ? Pal::Green : Pal::GreenDim); TextC("Submit  (TAB)", b.x + 120, b.y + 14, 20, Pal::Ink);
  }
  void DrawMark() {
    ClearBackground(Pal::Bg); const ShortAnswer* a = sa[saIdx];
    DrawHeader(Fmt("MARK YOUR ANSWER %d of %d", saIdx + 1, (int)sa.size()), a->lecture + "  " + a->title);
    Panel(Rectangle{40, 70, 480, 440}, Pal::Panel, Pal::Line, 0.03f); Text("YOUR ANSWER", 56, 80, 16, Pal::Blue);
    ScissorOn(Rectangle{44, 104, 472, 400}); TextBox(typed.empty() ? "(left blank)" : typed, Rectangle{56, 108, 448, 400}, 14, Pal::Text); ScissorOff();
    Panel(Rectangle{536, 70, 704, 440}, Pal::Panel, Pal::Green, 0.03f); Text("MODEL ANSWER (from the study guide)", 552, 80, 16, Pal::Green);
    float size = 15; for (int pass = 0; pass < 3; pass++) { float h = 0; for (auto& m : a->model) h += TextBoxH(m, 650, size) + 8; if (h <= 392) break; size -= 1.5f; }
    float y = 108; for (auto& m : a->model) { DrawCircle(560, (int)(y + size * 0.55f), 3, Pal::Green); y += TextBox(m, Rectangle{572, y, 650, 400}, size, Pal::Text) + 8; }
    Panel(Rectangle{40, 520, 1200, 190}, Pal::Panel, Pal::Gold, 0.04f);
    Text("RUBRIC  (press 1 / 2 / 3 or click)", 60, 532, 16, Pal::Gold);
    const char* rub[3] = {"Concept named (the lecture term, spelled out)", "Applied to this specific scenario or screen", "Concrete fix given"};
    for (int i = 0; i < 3; i++) { Rectangle r{60, 566 + i * 38.0f, 560, 32}; bool hov = Hover(r); DrawRectangleRounded(r, 0.3f, 4, hov ? Pal::PanelHi : Color{16, 26, 24, 255}); DrawRectangleLinesEx(Rectangle{r.x + 8, r.y + 6, 20, 20}, 2, tick[i] ? Pal::Green : Pal::Dim); if (tick[i]) { DrawLineEx(Vector2{r.x + 12, r.y + 16}, Vector2{r.x + 17, r.y + 22}, 3, Pal::Green); DrawLineEx(Vector2{r.x + 17, r.y + 22}, Vector2{r.x + 26, r.y + 8}, 3, Pal::Green); } Text(Fmt("%d  %s", i + 1, rub[i]), r.x + 40, r.y + 8, 16, Pal::Text); }
    Text("YOUR MARK out of 8  (LEFT / RIGHT or click)", 660, 566, 16, Pal::Gold);
    for (int m = 0; m <= 8; m++) { Rectangle r{660 + m * 44.0f, 600, 38, 38}; DrawRectangleRounded(r, 0.3f, 4, m == mark ? Pal::Gold : Pal::PanelHi); TextC(Fmt("%d", m), r.x + 19, r.y + 9, 20, m == mark ? Pal::Ink : Pal::Text); }
    if (!a->note.empty()) TextBox(a->note, Rectangle{660, 652, 360, 50}, 12, Pal::Dim);
    Rectangle b{1040, 650, 200, 48}; DrawRectangleRounded(b, 0.25f, 6, Hover(b) ? Pal::Green : Pal::GreenDim); TextC("Next  (ENTER)", b.x + 100, b.y + 14, 20, Pal::Ink);
  }
  void DrawExamDone() {
    DrawBattleBg("keynote", 12, t); DrawRectangle(0, 0, VW, VH, Color{0, 0, 0, 170});
    Rectangle p{170, 50, 940, 630}; Panel(p, Color{10, 20, 18, 250}, Pal::Gold, 0.04f); float cx = p.x + p.width / 2;
    TextC("KEYNOTE COMPLETE", cx, p.y + 20, 40, Pal::Gold);
    int pr = Projected();
    TextC(Fmt("Section A (MCQ): %d / %d", McqMarks(), total * 2), cx, p.y + 76, 30, Pal::Green);
    int sec = (int)examT; TextC(Fmt("%d of %d correct in %02d:%02d  (real exam: about 50 min for 30)", correct, total, sec / 60, sec % 60), cx, p.y + 112, 14, Pal::Dim);
    if (!saMarks.empty()) { TextC(Fmt("Section B (short answers, self-marked): %d / %d", SaTotal(), 8 * (int)saMarks.size()), cx, p.y + 142, 20, Pal::Blue); TextC("The real exam has 5 short answers worth 40 marks; your 2 are scaled up.", cx, p.y + 170, 12, Pal::Dim); }
    TextC(Fmt("Projected exam mark: %d / 100", pr), cx, p.y + 198, 30, RAYWHITE);
    for (int i = 0; i < 3; i++) StarShape(cx + (i - 1) * 70.0f, p.y + 268, 26, i < stars ? Pal::Gold : Color{50, 60, 56, 255});
    DrawTally(p.x + 60, p.y + 310, 420);
    float x = p.x + 520, y = p.y + 310; Text("Review first", x, y, 16, Pal::Gold); y += 26; int shown = 0;
    std::vector<std::pair<float, int>> weak; for (auto& kv : tally) if (kv.second.second) weak.push_back({(float)kv.second.first / kv.second.second, kv.first});
    std::sort(weak.begin(), weak.end());
    for (auto& w : weak) { if (w.first >= 0.999f || shown >= 4) break; int lv = w.second; if (lv < 1 || lv > 11) continue; Text(Fmt("- %s", kLectureNames[lv]), x, y, 14, Color{255, 170, 170, 255}); y += 21; shown++; }
    if (!shown) { Text("Nothing missed. The jacket is impressed.", x, y, 14, Pal::Green); y += 21; }
    y += 8; TextBox(Fmt("Misses are in the Bug Backlog (%d open). Squash them from the main menu, then do an Overtime shift tonight.", BacklogSize()), Rectangle{x, y, 360, 100}, 14, Pal::Text);
    Text(Fmt("+%ld XP", xp), p.x + 520, p.y + p.height - 110, 20, Pal::Gold);
    TextC("ENTER to take a bow", cx, p.y + p.height - 36, 20, fmodf(t, 1) < 0.6f ? Pal::Green : Pal::GreenDim);
  }
  void Draw() override {
    if (phase == ShortWrite) { DrawWrite(); pause.Draw(); return; }
    if (phase == ShortMark) { DrawMark(); return; }
    if (phase == ExamDone) { DrawExamDone(); return; }
    ClearBackground(Pal::Bg);
    DrawArena();
    if (phase == Intro) {
      DrawRectangle(0, 250, VW, VH - 250, Pal::Bg);
      float a = EaseOut(phaseT / 0.5f);
      TextC(mode == BattleMode::Boss ? "DESIGN REVIEW" : mode == BattleMode::Exam ? "FINAL BOSS" : mode == BattleMode::Overtime ? "OVERTIME SHIFT" : "SQUASH THE BACKLOG", VW / 2.0f, 330, 30, Fade2(Pal::Red, a));
      TextC(bossName, VW / 2.0f, 380, 60, Fade2(RAYWHITE, a));
      std::string sub = mode == BattleMode::Boss ? L->bossTagline : mode == BattleMode::Exam ? "30 MCQs out of 60, weighted to Lectures 12-18. Then 2 short answers." : mode == BattleMode::Overtime ? "Random questions from every lecture, weighted toward your Bug Backlog. ESC to clock out." : (total ? Fmt("%d question(s) you missed before. Get each right twice (spaced out) to close it.", total) : std::string("No bugs filed. Nothing to squash!"));
      TextBox(sub, Rectangle{240, 462, 800, 100}, 20, Fade2(Pal::Dim, a), true);
      if (mode == BattleMode::Boss && L->doubleXp) TextC("DOUBLE XP HOUR", VW / 2.0f, 540, 20, Pal::Blue);
      TextC("ENTER", VW / 2.0f, 640, 16, Pal::GreenDim);
    } else DrawQuestion();
    if (phase == Victory || phase == Defeat || phase == Summary) DrawEndPanel();
    pause.Draw();
  }
};
}  // namespace
Scene* MakeBattle(BattleMode mode, int level, std::function<void(const BattleResult&)> onDone) { return new BattleScene(mode, level, std::move(onDone)); }
