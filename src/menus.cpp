// menus.cpp - title screen, campus map, settings, shared widgets.
#include "game.h"
#include <cmath>

void DrawHeader(const std::string& title, const std::string& right) {
  DrawRectangle(0, 0, VW, 56, Color{8, 16, 14, 235}); DrawRectangle(0, 56, VW, 3, Pal::GreenDim);
  Text(title, 24, 14, 30, Pal::Green);
  if (!right.empty()) TextR(right, VW - 24, 20, 20, Pal::Dim);
}

void OpenSoundtrack() {
#ifndef __EMSCRIPTEN__
  if (!In::Scripted()) OpenURL(kSoundtrackUrl);   // in the browser build the page itself carries the link
#endif
}

int PauseMenu::Update() {
  if (!open) return -1;
  if (In::Back()) { open = false; Audio::Play(Sfx::Back); return -2; }
  if (In::Pressed(KEY_UP) || In::Pressed(KEY_W)) { sel = (sel + (int)items.size() - 1) % (int)items.size(); Audio::Play(Sfx::Blip); }
  if (In::Pressed(KEY_DOWN) || In::Pressed(KEY_S)) { sel = (sel + 1) % (int)items.size(); Audio::Play(Sfx::Blip); }
  float h = 110 + items.size() * 58.0f, y0 = (VH - h) / 2 + 80;
  for (int i = 0; i < (int)items.size(); i++) {
    Rectangle r{VW / 2 - 190.0f, y0 + i * 58.0f, 380, 48};
    if (Hover(r)) { if (In::Moved()) sel = i; if (In::Click()) { In::EatClick(); open = false; Audio::Play(Sfx::Select); return i; } }
  }
  if (In::Accept()) { In::EatKeys(); open = false; Audio::Play(Sfx::Select); return sel; }
  return -1;
}
void PauseMenu::Draw() const {
  if (!open) return;
  DrawRectangle(0, 0, VW, VH, Color{0, 0, 0, 170});
  float h = 110 + items.size() * 58.0f, y = (VH - h) / 2;
  Panel(Rectangle{VW / 2 - 230.0f, y, 460, h}, Pal::Panel, Pal::Green);
  TextC(title, VW / 2.0f, y + 24, 30, Pal::Green);
  for (int i = 0; i < (int)items.size(); i++) {
    Rectangle r{VW / 2 - 190.0f, y + 80 + i * 58.0f, 380, 48};
    bool s = i == sel;
    DrawRectangleRounded(r, 0.25f, 6, s ? Mix(Pal::PanelHi, Pal::Green, 0.3f) : Pal::PanelHi);
    DrawRectangleRoundedLinesEx(r, 0.25f, 6, 2, s ? Pal::Green : Pal::Line);
    TextC(items[i], VW / 2.0f, r.y + 14, 20, Pal::Text);
  }
}

// ------------------------------------------------------------------ error --
struct ErrorScene : Scene {
  std::string msg; explicit ErrorScene(std::string m) : msg(std::move(m)) {}
  void Update(float) override { if (In::Back() || In::Accept()) App::Quit(); }
  void Draw() override {
    ClearBackground(Pal::Bg); TextC("Something is wrong with the data files", VW / 2.0f, 200, 30, Pal::Red);
    TextBox(msg, Rectangle{140, 280, 1000, 300}, 20, Pal::Text, true); KeyHint("Press ENTER to quit");
  }
};
Scene* MakeError(const std::string& msg) { return new ErrorScene(msg); }

// ------------------------------------------------------------------ title --
struct TitleScene : Scene {
  int sel = 0; float t = 0;
  std::vector<std::string> Items() const {
    int due = (int)DueBacklog().size();
    return {"Start the Day  (campus map)", "Overtime  (endless mixed review)",
            Fmt("Bug Backlog  (%d open%s)", BacklogSize(), due ? Fmt(", %d due", due).c_str() : ""),
            "Mini-game Arcade", "Cram Sheet", "Settings", "Quit"};
  }
  void Go(int i) {
    switch (i) {
      case 0: App::Push(MakeMap()); break;
      case 1: App::Push(MakeBattle(BattleMode::Overtime, 0, nullptr)); break;
      case 2: App::Push(MakeBacklog()); break;
      case 3: App::Push(MakeArcade()); break;
      case 4: App::Push(MakeCram()); break;
      case 5: App::Push(MakeSettings()); break;
      case 6: App::Quit(); break;
    }
  }
  void Update(float dt) override {
    t += dt; auto items = Items(); int n = (int)items.size();
    if (In::Pressed(KEY_UP) || In::Pressed(KEY_W)) { sel = (sel + n - 1) % n; Audio::Play(Sfx::Blip); }
    if (In::Pressed(KEY_DOWN) || In::Pressed(KEY_S)) { sel = (sel + 1) % n; Audio::Play(Sfx::Blip); }
    for (int i = 0; i < n; i++) { Rectangle r{690, 250 + i * 58.0f, 500, 48}; if (Hover(r)) { if (In::Moved()) sel = i; if (In::Click()) { Audio::Play(Sfx::Select); Go(i); return; } } }
    if (In::Accept()) { Audio::Play(Sfx::Select); Go(sel); }
    if (In::Pressed(KEY_M) || (In::Click() && CheckCollisionPointRec(In::Mouse(), Rectangle{24, 128, 420, 34}))) { OpenSoundtrack(); Audio::Play(Sfx::Select); }
  }
  void Draw() override {
    DrawCampus(t);
    for (int i = 0; i < 5; i++) DrawBuilding(110 + i * 120.0f, 560, 100, 150 + (float)((i * 53) % 130), Color{50, 150, 120, 255}, t, i + 20);
    DrawRectangleGradientV(0, 520, VW, 200, Color{0, 0, 0, 0}, Color{4, 10, 8, 255});
    DrawBoss("keynote", 330, 560, 1.25f, t, 0, 1, 0);
    DrawProp(Prop{PropType::JacketStand, 560, 660}, t);
    // title
    float glow = 0.6f + 0.4f * sinf(t * 2);
    DrawGlow(940, 110, 300, Fade2(Pal::Green, glow));
    TextC("A DAY AT", 940, 44, 30, Pal::Text);
    TextC("NOVIDIA", 943, 83, 90, Color{0, 0, 0, 160}); TextC("NOVIDIA", 940, 80, 90, Pal::Green);
    TextC("the CIS*4300 Human-Computer Interaction study game", 940, 176, 16, Pal::Dim);
    DrawRectangle(700, 206, 480, 2, Pal::GreenDim);
    auto items = Items();
    for (int i = 0; i < (int)items.size(); i++) {
      Rectangle r{690, 250 + i * 58.0f, 500, 48}; bool s = i == sel;
      DrawRectangleRounded(r, 0.25f, 6, s ? Mix(Pal::PanelHi, Pal::Green, 0.3f) : Fade2(Pal::PanelHi, 0.92f));
      DrawRectangleRoundedLinesEx(r, 0.25f, 6, 2, s ? Pal::Green : Pal::Line);
      if (s) Tri(Vector2{r.x + 14, r.y + 14}, Vector2{r.x + 14, r.y + 34}, Vector2{r.x + 28, r.y + 24}, Pal::Green);
      Text(items[i], r.x + 42, r.y + 14, 20, s ? RAYWHITE : Pal::Text);
    }
    Panel(Rectangle{24, 24, 420, 96}, Color{8, 16, 14, 220}, Pal::Line);
    Text(RankTitle(save.xp), 40, 34, 20, Pal::Gold);
    Text(Fmt("%ld XP", save.xp), 40, 62, 16, Pal::Text); StarShape(160, 70, 9, Pal::Gold); Text(Fmt("%d / 36", TotalStars()), 176, 62, 16, Pal::Text);
    Text(save.examBest >= 0 ? Fmt("Best mock exam: %d / 60 MCQ", save.examBest) : std::string("Mock exam not attempted yet"), 40, 88, 16, Pal::Dim);
    { Rectangle sr{24, 128, 420, 34}; Panel(sr, Hover(sr) ? Pal::PanelHi : Color{8, 16, 14, 220}, Pal::Line, 0.3f);
#ifdef __EMSCRIPTEN__
      Text("Recommended soundtrack: link under the game", sr.x + 16, sr.y + 10, 14, Pal::Gold);
#else
      Text("[M]  Recommended soundtrack: open the Spotify playlist", sr.x + 16, sr.y + 10, 14, Pal::Gold);
#endif
    }
    KeyHint("Arrows / mouse to choose  -  ENTER to select  -  F11 fullscreen");
  }
};
Scene* MakeTitle() { return new TitleScene(); }

// ------------------------------------------------------------ campus map --
static Vector2 NodePos(int id) {
  int i = id - 1, row = i / 4, col = i % 4; if (row == 1) col = 3 - col;
  return Vector2{120 + col * 215.0f, 250 + row * 175.0f};
}
struct MapScene : Scene {
  int sel = 1; float t = 0;
  int Recommended() const { for (auto& l : db.levels) if (save.stars.count(l.id) == 0 || save.stars.at(l.id) == 0) return l.id; return 12; }
  MapScene() { sel = Recommended(); }
  void OnResume() override { sel = Recommended(); save.Store(); }
  void Update(float dt) override {
    t += dt; int n = (int)db.levels.size();
    if (In::Back()) { Audio::Play(Sfx::Back); App::Pop(); return; }
    if (In::Pressed(KEY_RIGHT) || In::Pressed(KEY_DOWN) || In::Pressed(KEY_D) || In::Pressed(KEY_S)) { sel = sel % n + 1; Audio::Play(Sfx::Blip); }
    if (In::Pressed(KEY_LEFT) || In::Pressed(KEY_UP) || In::Pressed(KEY_A) || In::Pressed(KEY_W)) { sel = (sel + n - 2) % n + 1; Audio::Play(Sfx::Blip); }
    for (auto& l : db.levels) {
      Vector2 p = NodePos(l.id); Rectangle r{p.x - 70, p.y - 95, 140, 150};
      if (Hover(r)) { if (In::Click()) { if (sel == l.id) { Enter(); return; } sel = l.id; Audio::Play(Sfx::Blip); } }
    }
    if (In::Accept()) Enter();
  }
  void Enter() { Audio::Play(Sfx::Select); App::Push(MakeLevel(sel)); }
  void Draw() override {
    DrawCampus(t);
    // path
    for (int i = 1; i < (int)db.levels.size(); i++) {
      Vector2 a = NodePos(i), b = NodePos(i + 1);
      DrawLineEx(Vector2{a.x, a.y + 6}, Vector2{b.x, b.y + 6}, 14, Color{40, 60, 50, 255});
      DrawLineEx(Vector2{a.x, a.y + 6}, Vector2{b.x, b.y + 6}, 2, Fade2(Pal::Green, 0.35f));
    }
    int rec = Recommended();
    for (auto& l : db.levels) {
      Vector2 p = NodePos(l.id); bool s = l.id == sel; int st = save.stars.count(l.id) ? save.stars.at(l.id) : 0;
      Color glass = l.id == 12 ? Color{220, 180, 60, 255} : (l.doubleXp ? Color{90, 150, 230, 255} : Color{60, 190, 150, 255});
      if (s) DrawGlow(p.x, p.y - 30, 120, Pal::Green);
      DrawBuilding(p.x, p.y, 96, 62 + (float)((l.id * 29) % 24), glass, t, l.id);
      DrawRectangleRounded(Rectangle{p.x - 36, p.y - 118, 72, 24}, 0.5f, 6, s ? Pal::Green : Color{8, 16, 14, 230});
      TextC(l.hour, p.x, p.y - 114, 16, s ? Pal::Ink : Pal::Text);
      std::string nm = l.id == 12 ? "Jensen's Keynote" : l.name;
      TextC(nm, p.x, p.y + 12, 14, s ? RAYWHITE : Pal::Dim);
      Stars(p.x, p.y + 40, st, 8);
      if (l.doubleXp && l.id != 12) { DrawRectangleRounded(Rectangle{p.x + 30, p.y - 92, 46, 18}, 0.5f, 4, Pal::Blue); TextC("2x XP", p.x + 53, p.y - 89, 12, Pal::Ink); }
      if (l.id == rec) { float b = sinf(t * 5) * 4; DrawRectangleRounded(Rectangle{p.x - 76, p.y - 92 + b, 44, 18}, 0.5f, 4, Pal::Gold); TextC("NEXT", p.x - 54, p.y - 89 + b, 12, Pal::Ink); }
      if (s) DrawPerson(LookFor("intern"), p.x - 62, p.y + 8, 1.1f, 1, 0, t, false);
    }
    DrawHeader("CAMPUS MAP", Fmt("%s  -  %ld XP  -  %d/36 stars", RankTitle(save.xp), save.xp, TotalStars()));
    // info panel
    const LevelDef* L = db.Level(sel); if (!L) return;
    Rectangle ip{900, 76, 360, 600}; Panel(ip, Color{10, 20, 18, 240}, Pal::Green);
    Text(L->hour, ip.x + 20, ip.y + 16, 40, Pal::Green);
    TextR(L->lectures, ip.x + ip.width - 20, ip.y + 28, 20, Pal::Gold);
    float y = ip.y + 66; y += TextBox(L->name, Rectangle{ip.x + 20, y, ip.width - 40, 80}, 20, RAYWHITE) + 8;
    y += TextBox(L->topic, Rectangle{ip.x + 20, y, ip.width - 40, 200}, 16, Pal::Text) + 14;
    DrawRectangle((int)ip.x + 20, (int)y, (int)ip.width - 40, 2, Pal::Line); y += 12;
    Text(L->id == 12 ? "FINAL BOSS" : "DESIGN REVIEW BOSS", ip.x + 20, y, 12, Pal::Red); y += 18;
    Text(L->bossName, ip.x + 20, y, 20, Pal::Text); y += 28;
    y += TextBox(L->bossTagline, Rectangle{ip.x + 20, y, ip.width - 40, 100}, 14, Pal::Dim) + 10;
    int nq = (int)db.ForLevel(L->id).size();
    if (L->id != 12) { Text(Fmt("%d questions  -  %d mini-game%s", nq, (int)L->minigames.size(), L->minigames.size() == 1 ? "" : "s"), ip.x + 20, y, 14, Pal::Dim); y += 22; }
    if (L->doubleXp) { Text("Double XP (Lectures 12-18 are the exam's emphasis)", ip.x + 20, y, 12, Pal::Blue); y += 20; }
    int st = save.stars.count(L->id) ? save.stars.at(L->id) : 0; Stars(ip.x + 70, ip.y + ip.height - 120, st, 14);
    if (save.best.count(L->id)) Text(Fmt("Best: %d", save.best.at(L->id)), ip.x + 140, ip.y + ip.height - 130, 16, Pal::Text);
    if (sel == rec) Text("Recommended next", ip.x + 20, ip.y + ip.height - 92, 14, Pal::Gold);
    if (Button(Rectangle{ip.x + 20, ip.y + ip.height - 66, ip.width - 40, 48}, L->id == 12 ? "ENTER: Start the keynote" : "ENTER: Badge in", 20)) Enter();
    KeyHint("Arrows / click to pick an hour (all unlocked)  -  ENTER to go  -  ESC back");
  }
};
Scene* MakeMap() { return new MapScene(); }

// --------------------------------------------------------------- settings --
struct SettingsScene : Scene {
  int sel = 0; bool confirmReset = false;
  void Update(float) override {
    if (In::Back()) { save.Store(); Audio::Play(Sfx::Back); App::Pop(); return; }
    if (In::Pressed(KEY_UP)) { sel = (sel + 3) % 4; confirmReset = false; Audio::Play(Sfx::Blip); }
    if (In::Pressed(KEY_DOWN)) { sel = (sel + 1) % 4; confirmReset = false; Audio::Play(Sfx::Blip); }
    int d = (In::Pressed(KEY_RIGHT) ? 1 : 0) - (In::Pressed(KEY_LEFT) ? 1 : 0);
    if (sel == 0 && d) { save.volume = Clamp01(save.volume + d * 0.1f); Audio::Apply(); Audio::Play(Sfx::Correct); }
    bool go = In::Accept();
    for (int i = 0; i < 4; i++) if (Hover(Row(i)) && In::Click()) { sel = i; go = true; if (i == 0) { save.volume = Clamp01((In::Mouse().x - (Row(0).x + 300)) / 300.0f); Audio::Apply(); Audio::Play(Sfx::Correct); go = false; } }
    if (go) {
      if (sel == 1) { OpenSoundtrack(); Audio::Play(Sfx::Select); }
      if (sel == 2 && !In::Scripted()) {
#ifndef __EMSCRIPTEN__
        ToggleBorderlessWindowed();
#endif
      }
      if (sel == 3) { if (confirmReset) { save.Reset(); confirmReset = false; Audio::Play(Sfx::BigHit); } else { confirmReset = true; Audio::Play(Sfx::Wrong); } }
    }
  }
  static Rectangle Row(int i) { return Rectangle{280, 180 + i * 90.0f, 720, 70}; }
  void Draw() override {
    ClearBackground(Pal::Bg); DrawHeader("SETTINGS");
    const char* names[4] = {"Volume", "Soundtrack", "Fullscreen (F11)", "Reset all progress"};
    for (int i = 0; i < 4; i++) {
      Rectangle r = Row(i); Panel(r, i == sel ? Pal::PanelHi : Pal::Panel, i == sel ? Pal::Green : Pal::Line);
      Text(names[i], r.x + 24, r.y + 24, 20, Pal::Text);
      if (i == 0) { Bar(Rectangle{r.x + 300, r.y + 22, 300, 26}, save.volume, Pal::Green); Text(Fmt("%d%%", (int)(save.volume * 100 + 0.5f)), r.x + 620, r.y + 24, 20, Pal::Text); }
      #ifdef __EMSCRIPTEN__
      if (i == 1) Text("recommended playlist: use the link under the game", r.x + 300, r.y + 26, 14, Pal::Dim);
#else
      if (i == 1) Text("ENTER: open the recommended Spotify playlist", r.x + 300, r.y + 26, 14, Pal::Dim);
#endif
      if (i == 2) Text("toggle", r.x + 300, r.y + 24, 20, Pal::Dim);
      if (i == 3) Text(confirmReset ? "Press ENTER again to erase stars, XP and backlog" : "erases stars, XP, high scores and the Bug Backlog", r.x + 300, r.y + 26, 14, confirmReset ? Pal::Red : Pal::Dim);
    }
    TextC(Fmt("Data folder: %s", db.root.c_str()), VW / 2.0f, 580, 14, Pal::Dim);
    TextC("Questions and dialogue live in data/*.json - edit them and restart, no recompile needed.", VW / 2.0f, 604, 14, Pal::Dim);
    KeyHint("UP/DOWN choose  -  LEFT/RIGHT or ENTER change  -  ESC back");
  }
};
Scene* MakeSettings() { return new SettingsScene(); }
