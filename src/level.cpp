// level.cpp - one "hour" of the day: Jensen cutscene, walk the room, talk to
// coworkers, play the mini-games, then enter the Design Review (boss battle).
#include "game.h"
#include <algorithm>
#include <cmath>

std::string DisplayName(const std::string& look) {
  if (look == "jensen") return "Jensen H  -  CEO, The Jacket's plus-one";
  if (look == "agent") return "Agent Permit  -  Department of Unlicensed Keynotes";
  return look;
}

void Dialogue::Start(const std::vector<Line>& ls, const std::string& name) { lines = ls; fallbackName = name; idx = 0; chars = 0; active = !ls.empty(); t = 0; }
bool Dialogue::Update(float dt) {
  if (!active) return false;
  t += dt;
  int len = (int)lines[idx].text.size(); int before = (int)chars;
  if (chars < len) { chars += dt * 75; if ((int)chars / 4 != before / 4) Audio::Play(Sfx::Talk, 0.9f + Rand01() * 0.3f, 0.5f); }
  if (In::Back()) { In::EatKeys(); active = false; return true; }
  if (In::Accept() || In::Click() || In::Pressed(KEY_E)) {
    In::EatKeys(); In::EatClick();
    if (chars < len) chars = (float)len;
    else { idx++; chars = 0; if (idx >= (int)lines.size()) { active = false; return true; } Audio::Play(Sfx::Blip); }
  }
  return false;
}
void Dialogue::Draw() const {
  if (!active) return;
  const Line& ln = lines[idx]; bool sticky = ln.who == "wren";
  Rectangle box{40, 496, 1200, 208};
  DrawRectangleRounded(Rectangle{box.x + 6, box.y + 8, box.width, box.height}, 0.08f, 6, Color{0, 0, 0, 120});
  Panel(box, sticky ? Pal::Sticky : Color{10, 20, 18, 248}, sticky ? Color{200, 170, 40, 255} : Pal::Green, 0.08f);
  if (sticky) Tri(Vector2{box.x + box.width - 40, box.y + box.height}, Vector2{box.x + box.width, box.y + box.height - 40}, Vector2{box.x + box.width - 40, box.y + box.height - 40}, Color{220, 196, 70, 255});
  bool typing = chars < (float)ln.text.size();
  DrawPortrait(ln.who, Rectangle{56, 512, 150, 176}, t, typing);
  std::string name = !fallbackName.empty() ? fallbackName : DisplayName(ln.who);
  Text(name, 226, 510, 20, sticky ? Color{120, 70, 20, 255} : Pal::Gold);
  TextR(Fmt("%d / %d", idx + 1, (int)lines.size()), box.x + box.width - 20, 512, 16, sticky ? Color{120, 100, 30, 255} : Pal::Dim);
  TextBox(ln.text, Rectangle{226, 544, 980, 150}, 20, sticky ? Pal::Ink : Pal::Text, false, (int)chars);
  if (!typing && fmodf(t, 0.8f) < 0.5f) TextR("ENTER >", box.x + box.width - 60, box.y + box.height - 30, 16, sticky ? Pal::Ink : Pal::Green);
}

namespace {
const float FLOOR_TOP = 262, FLOOR_BOT = 690, FLOOR_L = 50, FLOOR_R = 1230;
const Vector2 DOOR{1100, 250};

struct LevelScene : Scene {
  const LevelDef* L; enum Phase { Intro, Walk, Outro } phase = Intro;
  Dialogue dlg; PauseMenu pause, miniMenu;
  Vector2 pos{640, 650}; float walkT = 0; int facing = 0; float t = 0;
  bool hasTarget = false; Vector2 target{0, 0}; int pendingKind = -1, pendingIdx = -1; float stuck = 0;
  std::vector<Prop> props; int talkingTo = -1;
  unsigned miniDone = 0; int chain = -1; float lastMiniScore = 0; bool miniReturned = false;
  BattleResult boss; bool bossReturned = false; bool bossBeaten = false;
  float banner = 2.5f;

  explicit LevelScene(int id) : L(db.Level(id)) {
    props = RoomProps(L->room);
    dlg.Start(L->intro);
    if (!dlg.active) AfterIntro();
    for (size_t i = 0; i < L->minigames.size(); i++) if (save.mini.count(L->minigames[i])) miniDone |= 1u << i;
    bossBeaten = save.stars.count(L->id) && save.stars[L->id] > 0;
  }
  bool IsFinal() const { return L->id == 12; }
  int Talked() const { return save.talked.count(L->id) ? save.talked[L->id] : 0; }
  void AfterIntro() {
    phase = Walk;
    if (IsFinal()) StartBoss();
  }
  void StartBoss() {
    bossReturned = false;
    App::Push(MakeBattle(IsFinal() ? BattleMode::Exam : BattleMode::Boss, L->id, [this](const BattleResult& r) { boss = r; bossReturned = true; }));
  }
  void StartMini(int i) {
    const std::string id = L->minigames[i]; miniReturned = false;
    App::Push(MakeMini(id, [this, i](float score) { lastMiniScore = score; miniReturned = true; if (score >= 0) miniDone |= 1u << i; }));
  }
  void OnResume() override {
    if (bossReturned) {
      bossReturned = false;
      if (boss.won) { bossBeaten = true; phase = Outro; dlg.Start(L->outro); if (!dlg.active) App::Pop(); }
      else if (IsFinal()) App::Pop();
      else { pos = Vector2{1100, 330}; }
      return;
    }
    if (miniReturned) {
      miniReturned = false;
      if (chain >= 0) { chain++; if (lastMiniScore >= 0 && chain < (int)L->minigames.size()) StartMini(chain); else chain = -1; }
    }
  }
  bool Blocked(Vector2 p) const {
    if (p.x < FLOOR_L || p.x > FLOOR_R || p.y < FLOOR_TOP || p.y > FLOOR_BOT) return true;
    Rectangle me{p.x - 13, p.y - 9, 26, 14};
    for (auto& pr : props) if (CheckCollisionRecs(me, PropBox(pr))) return true;
    for (auto& n : L->npcs) if (CheckCollisionRecs(me, Rectangle{n.x - 16, n.y - 10, 32, 16})) return true;
    return false;
  }
  // nearest thing the player can interact with: kind 0 = NPC, 1 = cabinet, 2 = door
  void Nearest(int& kind, int& idx) const {
    kind = -1; idx = -1; float best = 1e9f;
    for (int i = 0; i < (int)L->npcs.size(); i++) { float d = hypotf(pos.x - L->npcs[i].x, pos.y - L->npcs[i].y); if (d < 92 && d < best) { best = d; kind = 0; idx = i; } }
    for (auto& pr : props) if (pr.type == PropType::Cabinet && !L->minigames.empty()) { float d = hypotf(pos.x - pr.x, pos.y - pr.y); if (d < 100 && d < best) { best = d; kind = 1; idx = 0; } }
    if (fabsf(pos.x - DOOR.x) < 80 && pos.y < 312) { float d = 20; if (d < best) { kind = 2; idx = 0; } }
  }
  void Interact(int kind, int idx) {
    hasTarget = false; pendingKind = -1;
    if (kind == 0) {
      const NpcDef& n = L->npcs[idx]; std::vector<Line> ls; for (auto& s : n.lines) ls.push_back(Line{n.look, s});
      talkingTo = idx; dlg.Start(ls, n.name + "  -  " + n.role); Audio::Play(Sfx::Pop);
      facing = n.x > pos.x ? 1 : -1;
    } else if (kind == 1) {
      std::vector<std::string> items;
      if (L->minigames.size() > 1) items.push_back("Play all in order");
      for (size_t i = 0; i < L->minigames.size(); i++) {
        const std::string& id = L->minigames[i];
        items.push_back(db.MiniTitle(id) + (save.mini.count(id) ? Fmt("   (best %d%%)", (int)save.mini[id]) : ""));
      }
      items.push_back("Back");
      miniMenu.Open("MINI-GAMES", items);
    } else if (kind == 2) { Audio::Play(Sfx::Whoosh); StartBoss(); }
  }
  void Update(float dt) override {
    t += dt; if (banner > 0) banner -= dt;
    if (phase == Intro) { if (dlg.Update(dt)) AfterIntro(); return; }
    if (phase == Outro) { if (dlg.Update(dt)) { save.Store(); App::Pop(); } return; }
    if (IsFinal()) return;
    if (dlg.active) {
      if (dlg.Update(dt) && talkingTo >= 0) { save.talked[L->id] = Talked() | (1 << talkingTo); save.Store(); talkingTo = -1; }
      return;
    }
    if (miniMenu.open) {
      int r = miniMenu.Update();
      if (r >= 0) {
        int off = L->minigames.size() > 1 ? 1 : 0;
        if (off && r == 0) { chain = 0; StartMini(0); }
        else if (r - off < (int)L->minigames.size()) { chain = -1; StartMini(r - off); }
      }
      return;
    }
    if (pause.open) { int r = pause.Update(); if (r == 1) App::Pop(); return; }
    if (In::Back()) { pause.Open("PAUSED", {"Keep exploring", "Back to campus map"}); return; }

    // movement
    Vector2 mv{0, 0};
    if (In::Down(KEY_LEFT) || In::Down(KEY_A)) mv.x -= 1;
    if (In::Down(KEY_RIGHT) || In::Down(KEY_D)) mv.x += 1;
    if (In::Down(KEY_UP) || In::Down(KEY_W)) mv.y -= 1;
    if (In::Down(KEY_DOWN) || In::Down(KEY_S)) mv.y += 1;
    int nk, ni; Nearest(nk, ni);
    if (In::Click()) {
      Vector2 m = In::Mouse(); int ck = -1, ci = -1;
      for (int i = 0; i < (int)L->npcs.size(); i++) if (CheckCollisionPointRec(m, Rectangle{L->npcs[i].x - 30, L->npcs[i].y - 80, 60, 90})) { ck = 0; ci = i; }
      for (auto& pr : props) if (pr.type == PropType::Cabinet && CheckCollisionPointRec(m, Rectangle{pr.x - 34, pr.y - 110, 68, 116})) { ck = 1; ci = 0; }
      if (CheckCollisionPointRec(m, Rectangle{DOOR.x - 66, 48, 132, 190})) { ck = 2; ci = 0; }
      if (ck >= 0 && ck == nk && (ck != 0 || ci == ni)) { Interact(ck, ci); return; }
      pendingKind = ck; pendingIdx = ci; hasTarget = true; stuck = 0;
      target = m;
      if (ck == 0) target = Vector2{L->npcs[ci].x + (pos.x < L->npcs[ci].x ? -50.0f : 50.0f), L->npcs[ci].y + 14};
      if (ck == 1) target = Vector2{220, 600};
      if (ck == 2) target = Vector2{DOOR.x, 290};
      target.x = std::min(std::max(target.x, FLOOR_L + 4), FLOOR_R - 4); target.y = std::min(std::max(target.y, FLOOR_TOP + 4), FLOOR_BOT - 4);
    }
    if (mv.x != 0 || mv.y != 0) { hasTarget = false; pendingKind = -1; }
    else if (hasTarget) {
      float dx = target.x - pos.x, dy = target.y - pos.y, d = hypotf(dx, dy);
      if (d < 8) hasTarget = false; else { mv.x = dx / d; mv.y = dy / d; }
    }
    float len = hypotf(mv.x, mv.y);
    if (len > 0.01f) {
      mv.x /= len; mv.y /= len; float sp = 270 * dt; Vector2 before = pos;
      Vector2 nx{pos.x + mv.x * sp, pos.y}; if (!Blocked(nx)) pos = nx;
      Vector2 ny{pos.x, pos.y + mv.y * sp}; if (!Blocked(ny)) pos = ny;
      if (fabsf(mv.x) > 0.3f) facing = mv.x > 0 ? 1 : -1;
      walkT += dt;
      if (hasTarget && hypotf(pos.x - before.x, pos.y - before.y) < sp * 0.3f) { stuck += dt; if (stuck > 0.35f) hasTarget = false; }
    } else walkT = 0;
    Nearest(nk, ni);
    if (pendingKind >= 0 && pendingKind == nk && (nk != 0 || ni == pendingIdx)) { Interact(nk, ni); return; }
    if (!hasTarget) pendingKind = -1;
    if (nk >= 0 && (In::Pressed(KEY_E) || In::Accept())) Interact(nk, ni);
  }
  void Draw() override {
    if (IsFinal() || phase == Intro || phase == Outro) {
      if (IsFinal()) DrawBattleBg("keynote", 12, t); else DrawRoom(L->room, t, true);
      DrawRectangle(0, 0, VW, VH, Color{0, 0, 0, 150});
      DrawBoss("keynote", 640, 330, 1.35f, t, 0, 1, 0);
      if (phase == Intro) {
        float a = Clamp01(banner / 0.6f);
        DrawRectangleGradientV(0, 0, VW, 190, Fade2(BLACK, 0.85f), Fade2(BLACK, 0.0f));
        TextC(L->hour, VW / 2.0f, 40, 60, Fade2(Pal::Green, 0.4f + 0.6f * a)); TextC(L->name, VW / 2.0f, 104, 30, RAYWHITE);
        TextC(L->lectures + "  -  " + L->topic, VW / 2.0f, 144, 14, Pal::Dim);
      }
      dlg.Draw();
      if (dlg.active) Text("ESC skips the cutscene", 20, VH - 22, 12, Pal::Dim);
      return;
    }
    DrawRoom(L->room, t, true);
    int nk, ni; Nearest(nk, ni);
    struct D { float y; int kind, idx; };
    std::vector<D> ds;
    for (int i = 0; i < (int)props.size(); i++) ds.push_back(D{props[i].y, 0, i});
    for (int i = 0; i < (int)L->npcs.size(); i++) ds.push_back(D{L->npcs[i].y, 1, i});
    ds.push_back(D{pos.y, 2, 0});
    std::sort(ds.begin(), ds.end(), [](const D& a, const D& b) { return a.y < b.y; });
    for (auto& d : ds) {
      if (d.kind == 0) DrawProp(props[d.idx], t, props[d.idx].type == PropType::Cabinet && nk == 1);
      else if (d.kind == 1) {
        const NpcDef& n = L->npcs[d.idx]; bool talked = (Talked() >> d.idx) & 1;
        DrawPerson(LookFor(n.look), n.x, n.y, 1.5f, pos.x > n.x ? 1 : -1, 0, t + d.idx, talkingTo == d.idx);
        float w = TextW(n.name, 14) + 16; DrawRectangleRounded(Rectangle{n.x - w / 2, n.y - 108, w, 20}, 0.5f, 4, Color{0, 0, 0, 150}); TextC(n.name, n.x, n.y - 105, 14, RAYWHITE);
        float by = n.y - 132 + sinf(t * 4 + d.idx) * 3;
        if (!talked) { DrawCircle((int)n.x, (int)by, 12, Pal::Gold); TextC("!", n.x, by - 9, 20, Pal::Ink); }
        else { DrawCircle((int)n.x, (int)by, 10, Pal::GreenDim); DrawLineEx(Vector2{n.x - 5, by}, Vector2{n.x - 1, by + 4}, 3, RAYWHITE); DrawLineEx(Vector2{n.x - 1, by + 4}, Vector2{n.x + 6, by - 5}, 3, RAYWHITE); }
      } else DrawPerson(LookFor("intern"), pos.x, pos.y, 1.5f, facing, walkT, t, false);
    }
    if (hasTarget) DrawCircleLines((int)target.x, (int)target.y, 8 + sinf(t * 8) * 2, Fade2(Pal::Green, 0.7f));
    // interaction prompt
    if (nk >= 0 && !dlg.active && !miniMenu.open && !pause.open) {
      std::string s; Vector2 at{pos.x, pos.y - 110};
      if (nk == 0) { s = "[E] Talk to " + L->npcs[ni].name; at = Vector2{L->npcs[ni].x, L->npcs[ni].y - 164}; }
      if (nk == 1) { s = "[E] Play mini-games"; at = Vector2{150, 580 - 140}; }
      if (nk == 2) { s = "[E] Enter the Design Review: " + L->bossName; at = Vector2{DOOR.x - 60, 250}; }
      float w = TextW(s, 16) + 24; float x = std::min(std::max(at.x - w / 2, 8.0f), VW - w - 8);
      Panel(Rectangle{x, at.y, w, 30}, Color{8, 16, 14, 240}, Pal::Gold, 0.4f); Text(s, x + 12, at.y + 7, 16, Pal::Gold);
    }
    // checklist
    int rows = (int)L->npcs.size() + 2; Rectangle cp{16, 58, 330, 44 + rows * 22.0f};
    Panel(cp, Color{8, 16, 14, 215}, Pal::Line, 0.06f);
    Text(L->hour + "  " + L->name, cp.x + 12, cp.y + 8, 16, Pal::Green); TextR(L->lectures, cp.x + cp.width - 12, cp.y + 10, 14, Pal::Gold);
    float y = cp.y + 34;
    auto row = [&](bool done, const std::string& s) {
      DrawRectangleLinesEx(Rectangle{cp.x + 12, y + 1, 14, 14}, 2, done ? Pal::Green : Pal::Dim);
      if (done) { DrawLineEx(Vector2{cp.x + 15, y + 8}, Vector2{cp.x + 18, y + 12}, 2, Pal::Green); DrawLineEx(Vector2{cp.x + 18, y + 12}, Vector2{cp.x + 24, y + 3}, 2, Pal::Green); }
      Text(s, cp.x + 34, y, 14, done ? Pal::Dim : Pal::Text); y += 22;
    };
    for (int i = 0; i < (int)L->npcs.size(); i++) row((Talked() >> i) & 1, "Talk to " + L->npcs[i].name + " (" + L->npcs[i].role + ")");
    int nm = (int)L->minigames.size(), doneM = 0; for (int i = 0; i < nm; i++) if ((miniDone >> i) & 1) doneM++;
    row(doneM == nm, Fmt("Mini-games cabinet (%d/%d)", doneM, nm));
    row(bossBeaten, "Design Review: " + L->bossName);
    if (L->doubleXp) { DrawRectangleRounded(Rectangle{cp.x + cp.width + 8, cp.y, 96, 24}, 0.5f, 4, Pal::Blue); TextC("DOUBLE XP", cp.x + cp.width + 56, cp.y + 5, 14, Pal::Ink); }
    dlg.Draw(); miniMenu.Draw(); pause.Draw();
    if (!dlg.active && !miniMenu.open && !pause.open) KeyHint("WASD / arrows or click to walk  -  E to talk  -  everything is optional - the red door starts the Design Review");
  }
};
}  // namespace
Scene* MakeLevel(int levelId) { return new LevelScene(levelId); }
