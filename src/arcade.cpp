// arcade.cpp - Mini-game Arcade, Cram Sheet and Bug Backlog screens.
#include "game.h"
#include "minigames.h"
#include <algorithm>
#include <set>

namespace {

struct Missing : Scene {
  std::string id; std::function<void(float)> onDone;
  Missing(std::string i, std::function<void(float)> cb) : id(std::move(i)), onDone(std::move(cb)) {}
  void Update(float) override { if (In::Accept() || In::Back()) { if (onDone) onDone(-1); App::Pop(); } }
  void Draw() override { ClearBackground(Pal::Bg); TextC("Mini-game '" + id + "' is not available.", VW / 2.0f, 320, 30, Pal::Text); KeyHint("ENTER to go back"); }
};

// ---- Arcade -------------------------------------------------------------------
struct ArcadeScene : Scene {
  struct Entry { std::string id, title, tag; bool lab; };
  std::vector<Entry> items; int sel = 0; float t = 0;
  ArcadeScene() {
    std::set<std::string> seen;
    for (auto& L : db.levels) for (auto& m : L.minigames) {
      if (seen.count(m)) continue; seen.insert(m);
      bool lab = !db.sorts.count(m);
      items.push_back(Entry{m, db.MiniTitle(m), L.hour + "  " + L.lectures, lab});
    }
    for (auto& id : db.sortOrder) if (!seen.count(id)) { seen.insert(id); items.push_back(Entry{id, db.MiniTitle(id), "extra", false}); }
  }
  static const int COLS = 3;
  Rectangle Card(int i) const { int c = i % COLS, r = i / COLS; return Rectangle{40 + c * 404.0f, 84 + r * 58.0f, 392, 50}; }
  void Play() { if (items.empty()) return; Audio::Play(Sfx::Select); App::Push(MakeMini(items[sel].id, nullptr)); }
  void Update(float dt) override {
    t += dt; int n = (int)items.size();
    if (In::Back()) { Audio::Play(Sfx::Back); App::Pop(); return; }
    if (n == 0) return;
    if (In::Pressed(KEY_RIGHT) || In::Pressed(KEY_D)) { sel = std::min(n - 1, sel + 1); Audio::Play(Sfx::Blip); }
    if (In::Pressed(KEY_LEFT) || In::Pressed(KEY_A)) { sel = std::max(0, sel - 1); Audio::Play(Sfx::Blip); }
    if (In::Pressed(KEY_DOWN) || In::Pressed(KEY_S)) { if (sel + COLS < n) sel += COLS; Audio::Play(Sfx::Blip); }
    if (In::Pressed(KEY_UP) || In::Pressed(KEY_W)) { if (sel - COLS >= 0) sel -= COLS; Audio::Play(Sfx::Blip); }
    for (int i = 0; i < n; i++) if (Hover(Card(i))) { if (In::Moved()) sel = i; if (In::Click()) { In::EatClick(); Play(); return; } }
    if (In::Accept()) Play();
  }
  void Draw() override {
    ClearBackground(Pal::Bg); DrawRectangleGradientV(0, 0, VW, VH, Color{14, 12, 28, 255}, Color{8, 14, 12, 255});
    DrawHeader("MINI-GAME ARCADE", Fmt("%d games", (int)items.size()));
    for (int i = 0; i < (int)items.size(); i++) {
      const Entry& e = items[i]; Rectangle r = Card(i); bool on = i == sel; Color acc = e.lab ? Pal::Purple : Pal::Green;
      DrawRectangleRounded(r, 0.2f, 6, on ? Mix(Pal::PanelHi, acc, 0.2f) : Pal::Panel); DrawRectangleRoundedLinesEx(r, 0.2f, 6, on ? 3.0f : 1.5f, on ? acc : Pal::Line);
      Text(e.title, r.x + 14, r.y + 7, 16, on ? RAYWHITE : Pal::Text); Text(e.tag + (e.lab ? "   LAB" : "   sorting"), r.x + 14, r.y + 29, 12, e.lab ? Pal::Purple : Pal::Dim);
      auto it = save.mini.find(e.id);
      if (it != save.mini.end()) { int pct = (int)(it->second + 0.5f); TextR(Fmt("best %d%%", pct), r.x + r.width - 14, r.y + 17, 14, pct >= 90 ? Pal::Gold : Pal::Green); }
      else TextR("new", r.x + r.width - 14, r.y + 17, 14, Pal::Dim);
    }
    KeyHint("Arrows / mouse to choose   -   ENTER to play   -   ESC back");
  }
};

// ---- Cram Sheet ---------------------------------------------------------------
struct CramScene : Scene {
  int sel = 0; float t = 0;
  Rectangle Row(int i) const { return Rectangle{30, 76 + i * 42.0f, 340, 38}; }
  void Update(float dt) override {
    t += dt; int n = (int)db.cram.size();
    if (In::Back()) { Audio::Play(Sfx::Back); App::Pop(); return; }
    if (n == 0) return;
    if (In::Pressed(KEY_DOWN) || In::Pressed(KEY_S) || In::Pressed(KEY_RIGHT) || In::Accept()) { sel = (sel + 1) % n; Audio::Play(Sfx::Blip); }
    if (In::Pressed(KEY_UP) || In::Pressed(KEY_W) || In::Pressed(KEY_LEFT)) { sel = (sel + n - 1) % n; Audio::Play(Sfx::Blip); }
    for (int i = 0; i < n; i++) if (Hover(Row(i)) && In::Click()) { sel = i; Audio::Play(Sfx::Blip); }
  }
  void Draw() override {
    ClearBackground(Pal::Bg); DrawRectangleGradientV(0, 0, VW, VH, Color{10, 20, 20, 255}, Color{8, 14, 12, 255});
    DrawHeader("CRAM SHEET", "lock this in");
    int n = (int)db.cram.size();
    if (n == 0) { TextC("data/cram.json is missing.", VW / 2.0f, 320, 20, Pal::Dim); KeyHint("ESC back"); return; }
    for (int i = 0; i < n; i++) {
      Rectangle r = Row(i); bool on = i == sel;
      DrawRectangleRounded(r, 0.25f, 6, on ? Mix(Pal::PanelHi, Pal::Green, 0.2f) : (Hover(r) ? Pal::PanelHi : Pal::Panel)); if (on) DrawRectangleRoundedLinesEx(r, 0.25f, 6, 2, Pal::Green);
      Text(db.cram[i].title, r.x + 12, r.y + 11, 16, on ? RAYWHITE : Pal::Text); TextR(db.cram[i].lecture, r.x + r.width - 10, r.y + 13, 12, Pal::Gold);
    }
    const CramSection& c = db.cram[sel]; Rectangle p{390, 76, 860, 600}; Panel(p, Pal::Panel, Pal::Green, 0.03f);
    Text(c.title, p.x + 24, p.y + 18, 30, Pal::Green); TextR(c.lecture, p.x + p.width - 24, p.y + 26, 20, Pal::Gold);
    DrawLine((int)p.x + 24, (int)p.y + 60, (int)(p.x + p.width - 24), (int)p.y + 60, Pal::Line);
    float total = 0; for (auto& f : c.facts) total += TextBoxH(f, p.width - 80, 20) + 16;
    float size = total > p.height - 100 ? 16.0f : 20.0f, y = p.y + 78;
    for (auto& f : c.facts) { DrawCircle((int)p.x + 34, (int)(y + size * 0.5f), 4, Pal::Gold); y += TextBox(f, Rectangle{p.x + 52, y, p.width - 80, 300}, size, Pal::Text) + 16; }
    KeyHint("Up / Down or click a topic   -   ESC back");
  }
};

// ---- Bug Backlog --------------------------------------------------------------
struct BacklogScene : Scene {
  struct Row { const Question* q; BacklogItem b; };
  std::vector<Row> rows; int due = 0; float scroll = 0, t = 0;
  BacklogScene() { Refresh(); }
  void Refresh() {
    rows.clear(); due = 0;
    for (auto& kv : save.backlog) if (const Question* q = db.Find(kv.first)) { rows.push_back(Row{q, kv.second}); if (kv.second.due <= save.session + 1) due++; }
    std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { if (a.b.due != b.b.due) return a.b.due < b.b.due; return a.q->id < b.q->id; });
  }
  void OnResume() override { Refresh(); }
  void Go() { if (rows.empty()) return; Audio::Play(Sfx::Select); App::Push(MakeBattle(BattleMode::Backlog, 0, nullptr)); }
  void Update(float dt) override {
    t += dt;
    if (In::Back()) { Audio::Play(Sfx::Back); App::Pop(); return; }
    float maxScroll = std::max(0.0f, rows.size() * 50.0f - 370.0f);
    scroll -= In::Wheel() * 50; if (In::Down(KEY_DOWN)) scroll += dt * 500; if (In::Down(KEY_UP)) scroll -= dt * 500;
    scroll = std::min(std::max(scroll, 0.0f), maxScroll);
    if (In::Accept()) Go();
  }
  void Draw() override {
    ClearBackground(Pal::Bg); DrawRectangleGradientV(0, 0, VW, VH, Color{24, 12, 14, 255}, Color{8, 14, 12, 255});
    DrawHeader("BUG BACKLOG", Fmt("%d open   -   %d due now", (int)rows.size(), due));
    Panel(Rectangle{40, 76, 1200, 96}, Pal::Panel, Pal::Line, 0.1f);
    TextBox("Every question you miss is filed here. It comes back in your next quiz session, and again two sessions later, until you have answered it correctly twice. Due bugs also sneak into boss fights and Overtime.", Rectangle{60, 88, 1160, 80}, 16, Pal::Text);
    if (rows.empty()) {
      TextC("Backlog empty. Nothing to squash.", VW / 2.0f, 330, 30, Pal::Green);
      TextC("Miss a question anywhere in the game and it will show up here.", VW / 2.0f, 380, 16, Pal::Dim);
      KeyHint("ESC back"); return;
    }
    Rectangle list{40, 184, 1200, 380}; Panel(list, Color{12, 20, 18, 255}, Pal::Line, 0.03f);
    ScissorOn(Rectangle{list.x, list.y + 4, list.width, list.height - 8});
    for (int i = 0; i < (int)rows.size(); i++) {
      float y = list.y + 8 + i * 50.0f - scroll; if (y < list.y - 50 || y > list.y + list.height) continue;
      const Row& r = rows[i]; bool isDue = r.b.due <= save.session + 1;
      DrawRectangleRounded(Rectangle{list.x + 8, y, list.width - 16, 44}, 0.2f, 4, Color{20, 30, 28, 255});
      DrawRectangleRounded(Rectangle{list.x + 16, y + 10, 64, 24}, 0.4f, 4, Fade2(Pal::Blue, 0.25f)); TextC(r.q->lecture, list.x + 48, y + 16, 12, Pal::Blue);
      std::string p = r.q->prompt; while (p.size() > 4 && TextW(p, 16) > 800) { p.resize(p.size() - 4); } if (p.size() < r.q->prompt.size()) p += "...";
      Text(p, list.x + 94, y + 13, 16, Pal::Text);
      TextR(Fmt("right %d/2", r.b.rights), list.x + list.width - 150, y + 14, 14, r.b.rights > 0 ? Pal::Green : Pal::Dim);
      int in = r.b.due - save.session;
      TextR(isDue ? "DUE NOW" : Fmt("in %d session%s", in, in == 1 ? "" : "s"), list.x + list.width - 24, y + 14, 14, isDue ? Pal::Red : Pal::Dim);
    }
    ScissorOff();
    Rectangle b{VW / 2.0f - 230, 584, 460, 60};
    if (Button(b, due > 0 ? Fmt("Squash %d due bug%s", due, due == 1 ? "" : "s") : "Nothing due - review them all anyway", 20, due > 0 ? Pal::Red : Pal::Green)) Go();
    KeyHint("ENTER: start the squash session   -   mouse wheel / arrows scroll   -   ESC back");
  }
};

}  // namespace

Scene* MakeMissingMini(const std::string& id, std::function<void(float)> onDone) { return new Missing(id, std::move(onDone)); }
Scene* MakeCram() { return new CramScene(); }
Scene* MakeBacklog() { return new BacklogScene(); }
Scene* MakeArcade() { return new ArcadeScene(); }
