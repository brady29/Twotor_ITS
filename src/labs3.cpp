// labs3.cpp - more labs: Contrast Lab (L18), Slip Test (L16), Dark Pattern Spotter (L17).
#include "game.h"
#include "minigames.h"
#include <algorithm>
#include <cmath>

namespace {

void Blink3(const std::string& s, float y, float t) { TextC(s, VW / 2.0f, y, 20, fmodf(t, 1) < 0.6f ? Pal::Green : Pal::GreenDim); }
void Choice(Rectangle r, const std::string& label, Color accent, bool on = false) {
  bool hov = Hover(r); DrawRectangleRounded(r, 0.25f, 6, on ? Mix(Pal::PanelHi, accent, 0.4f) : (hov ? Pal::PanelHi : Pal::Panel));
  DrawRectangleRoundedLinesEx(r, 0.25f, 6, 2, hov || on ? accent : Pal::Line); TextC(label, r.x + r.width / 2, r.y + (r.height - 20) / 2, 20, Pal::Text);
}

// =============================================================================
// Contrast Lab
// =============================================================================
float Lin(float c) { c /= 255.0f; return c <= 0.03928f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f); }
float Lum(Color c) { return 0.2126f * Lin(c.r) + 0.7152f * Lin(c.g) + 0.0722f * Lin(c.b); }
float Ratio(Color a, Color b) { float la = Lum(a), lb = Lum(b); if (la < lb) std::swap(la, lb); return (la + 0.05f) / (lb + 0.05f); }
Color Grey(float g) { unsigned char v = (unsigned char)std::min(255.0f, std::max(0.0f, g)); return Color{v, v, v, 255}; }

struct Pair { Color fg, bg; const char* name; const char* note; };
const Pair kPairs[5] = {
    {{154, 154, 154, 255}, {200, 200, 200, 255}, "Grey text on a grey panel", "Never grey on grey: there is almost no lightness difference."},
    {{0, 0, 0, 255}, {255, 255, 255, 255}, "Black on white", "21:1 is the top of the scale: black on white."},
    {{222, 40, 40, 255}, {0, 134, 0, 255}, "Red on green", "Very different hues, almost the same lightness. Hue doesn't count, only lightness. (And red-green colour blindness affects 8% of men.)"},
    {{255, 255, 255, 255}, {26, 95, 208, 255}, "White on blue", "Plenty of lightness difference, so it passes."},
    {{255, 212, 0, 255}, {255, 255, 255, 255}, "Yellow on white", "A vivid colour, but nearly as light as white. It fails."}};

struct ContrastScene : MiniBase {
  enum Step { Intro, Dial, DialReveal, Predict, PredictFb, KbTry, KbReveal, Reader, Summary };
  int st = Intro; float stT = 0;
  int dk = 0; float g = 0; float dialPts = 0; bool dragging = false;
  int pi = 0, predRight = 0, predGuess = -1;
  int focus = -1, tabs = 0; float kbNote = 0;
  float playT[2] = {-1, -1};
  explicit ContrastScene(std::function<void(float)> cb) : MiniBase(std::move(cb)) {}
  void Go(int s) { st = s; stT = 0; In::EatKeys(); }
  bool Enter() const { return In::Pressed(KEY_ENTER) || In::Pressed(KEY_KP_ENTER) || In::Cmd("next"); }
  Color DialBg() const { return dk == 0 ? Color{255, 255, 255, 255} : Color{16, 20, 24, 255}; }
  float Limit() const {   // the grey closest to the background that still passes 4.5:1
    if (dk == 0) { for (int v = 255; v >= 0; v--) if (Ratio(Grey((float)v), DialBg()) >= 4.5f) return (float)v; return 0; }
    for (int v = 0; v <= 255; v++) if (Ratio(Grey((float)v), DialBg()) >= 4.5f) return (float)v; return 255;
  }
  Rectangle Slider() const { return Rectangle{340, 520, 600, 24}; }
  float Score() const { return 100.0f * (dialPts + predRight) / 7.0f; }
  void StartDial(int k) { dk = k; g = k == 0 ? 0.0f : 255.0f; Go(Dial); }
  void Update(float dt) override {
    t += dt; stT += dt; if (kbNote > 0) kbNote -= dt;
    if (PauseStep(st != Summary)) return;
    Vector2 m = In::Mouse();
    switch (st) {
      case Intro: if (stT > 0.3f && (Enter() || In::Pressed(KEY_SPACE) || In::Click())) { In::EatClick(); StartDial(0); } break;
      case Dial: {
        if (In::Down(KEY_RIGHT) || In::Down(KEY_D)) g += 90 * dt; if (In::Down(KEY_LEFT) || In::Down(KEY_A)) g -= 90 * dt;
        Rectangle s = Slider(); if (In::Click() && CheckCollisionPointRec(m, Rectangle{s.x - 10, s.y - 14, s.width + 20, s.height + 28})) dragging = true;
        if (dragging) { g = 255 * Clamp01((m.x - s.x) / s.width); if (!In::MouseDown()) dragging = false; }
        g = std::min(255.0f, std::max(0.0f, g));
        if (In::Cmd("next")) g = dk == 0 ? 150.0f : 110.0f;
        if (stT > 0.3f && Enter()) {
          float r = Ratio(Grey(g), DialBg()); float pts = r >= 4.5f ? (r <= 6.5f ? 1.0f : 0.5f) : 0.0f; dialPts += pts;
          Audio::Play(pts > 0 ? Sfx::Correct : Sfx::Wrong); dragging = false; Go(DialReveal);
        }
        break;
      }
      case DialReveal: if (stT > 0.4f && (Enter() || In::Pressed(KEY_SPACE))) { if (dk == 0) StartDial(1); else Go(Predict); } break;
      case Predict: {
        int guess = -1;
        if (In::Pressed(KEY_P) || In::Pressed(KEY_ONE) || (In::Click() && CheckCollisionPointRec(m, Rectangle{360, 520, 260, 60}))) guess = 1;
        if (In::Pressed(KEY_F) || In::Pressed(KEY_TWO) || (In::Click() && CheckCollisionPointRec(m, Rectangle{660, 520, 260, 60}))) guess = 0;
        if (In::Cmd("next")) guess = 1;
        if (guess >= 0 && stT > 0.2f) { predGuess = guess; bool pass = Ratio(kPairs[pi].fg, kPairs[pi].bg) >= 4.5f; if ((guess == 1) == pass) { predRight++; Audio::Play(Sfx::Correct); } else { Audio::Play(Sfx::Wrong); Fx::Shake(4); } Go(PredictFb); }
        break;
      }
      case PredictFb: if (stT > 0.3f && (Enter() || In::Pressed(KEY_SPACE) || In::Click())) { In::EatClick(); pi++; if (pi >= 5) { pi = 4; Go(KbTry); } else Go(Predict); } break;
      case KbTry:
        if (In::Pressed(KEY_TAB)) { bool back = In::Down(KEY_LEFT_SHIFT) || In::Down(KEY_RIGHT_SHIFT); focus = (focus + (back ? 4 : 1) + (focus < 0 && back ? 1 : 0)) % 5; tabs++; Audio::Play(Sfx::Tick); }
        if (focus >= 0 && Enter() && !In::Cmd("next")) { kbNote = 2.0f; Audio::Play(Sfx::Pop); }
        if (In::Pressed(KEY_G) || In::Cmd("next")) { Audio::Play(Sfx::Select); Go(KbReveal); }
        break;
      case KbReveal: if (stT > 0.5f && (Enter() || In::Pressed(KEY_SPACE))) Go(Reader); break;
      case Reader:
        for (int i = 0; i < 2; i++) if (In::Pressed(KEY_ONE + i) || (In::Click() && CheckCollisionPointRec(m, Rectangle{80 + i * 600.0f, 96, 520, 300}))) { playT[i] = 0; Audio::Play(Sfx::Pop); }
        for (int i = 0; i < 2; i++) if (playT[i] >= 0) playT[i] += dt;
        if (In::Cmd("next")) { playT[0] = playT[1] = 9; }
        if (playT[0] > 3 && playT[1] > 4.5f && stT > 0.5f && (Enter() || In::Pressed(KEY_SPACE))) { MiniFinish("contrast", Score(), 150); Audio::Play(Sfx::Win, 1.1f, 0.7f); Go(Summary); }
        break;
      default:
        if (In::Pressed(KEY_R)) { App::Replace(new ContrastScene(onDone)); return; }
        if (stT > 0.4f && (Enter() || In::Pressed(KEY_SPACE) || In::Back())) Leave(Score());
    }
  }
  void Sample(Rectangle r, Color fg, Color bg, const char* small) {
    DrawRectangleRounded(r, 0.06f, 6, bg); DrawRectangleRoundedLinesEx(r, 0.06f, 6, 2, Pal::Line);
    Text("Book a study room", r.x + 30, r.y + 26, 40, fg);
    TextBox(small, Rectangle{r.x + 30, r.y + 86, r.width - 60, 100}, 16, fg);
  }
  void DrawBookings(bool reveal) {
    Rectangle p{300, 150, 680, 330}; DrawRectangleRounded(p, 0.03f, 6, Color{236, 238, 236, 255});
    Text("My bookings", p.x + 24, p.y + 16, 30, Color{30, 36, 34, 255});
    Rectangle ctl[5]; ctl[0] = Rectangle{p.x + 380, p.y + 14, 270, 36};
    DrawRectangleRec(ctl[0], RAYWHITE); DrawRectangleLinesEx(ctl[0], 2, Color{150, 160, 156, 255}); Text("Search bookings", ctl[0].x + 10, ctl[0].y + 9, 16, Color{120, 128, 124, 255});
    const char* rows[3] = {"10:00 AM   Room 214   (2 people)", "2:00 PM    Room 108   (4 people)", "4:30 PM    Room 311   (1 person)"};
    Vector2 m = In::Mouse();
    for (int i = 0; i < 3; i++) {
      Rectangle r{p.x + 24, p.y + 70 + i * 62.0f, p.width - 48, 52}; bool hov = CheckCollisionPointRec(m, r);
      DrawRectangleRec(r, hov ? Color{222, 232, 226, 255} : RAYWHITE); DrawRectangleLinesEx(r, 1, Color{190, 198, 194, 255}); Text(rows[i], r.x + 14, r.y + 16, 20, Color{30, 36, 34, 255});
      ctl[1 + i] = Rectangle{r.x + r.width - 96, r.y + 9, 84, 34}; DrawRectangleRounded(ctl[1 + i], 0.3f, 4, Color{60, 120, 200, 255}); TextC("View", ctl[1 + i].x + 42, ctl[1 + i].y + 9, 16, RAYWHITE);
      if (hov) { Rectangle d{r.x + r.width - 196, r.y + 9, 90, 34}; DrawRectangleRounded(d, 0.3f, 4, Color{200, 50, 50, 255}); TextC("Delete", d.x + 45, d.y + 9, 16, RAYWHITE); if (reveal) Text("<- only exists while the mouse hovers", r.x + 100, r.y + 56, 12, Color{190, 40, 40, 255}); }
    }
    ctl[4] = Rectangle{p.x + 24, p.y + 268, 200, 42}; DrawRectangleRounded(ctl[4], 0.3f, 4, Color{40, 150, 90, 255}); TextC("New booking", ctl[4].x + 100, ctl[4].y + 12, 16, RAYWHITE);
    if (focus >= 0) DrawRectangleLinesEx(Rectangle{ctl[focus].x - 5, ctl[focus].y - 5, ctl[focus].width + 10, ctl[focus].height + 10}, 4, Color{255, 150, 0, 255});
  }
  void DrawPage(Rectangle r, int idx) {
    DrawRectangleRounded(r, 0.03f, 6, Color{240, 242, 240, 255}); DrawRectangleRoundedLinesEx(r, 0.03f, 6, 3, playT[idx] >= 0 ? Pal::Gold : Pal::Line);
    Text("Book a study room", r.x + 24, r.y + 18, 30, Color{24, 30, 28, 255});
    Rectangle img{r.x + 24, r.y + 66, 220, 130}; DrawRectangleRec(img, Color{206, 220, 232, 255}); DrawRectangleLinesEx(img, 2, Color{120, 140, 160, 255});
    for (int i = 0; i < 3; i++) DrawRectangleLinesEx(Rectangle{img.x + 16 + i * 66.0f, img.y + 20, 54, 40}, 2, Color{90, 110, 140, 255}); DrawRectangleLinesEx(Rectangle{img.x + 16, img.y + 72, 186, 40}, 2, Color{90, 110, 140, 255});
    TextBox("Rooms on the 2nd floor can be booked for up to two hours.", Rectangle{r.x + 264, r.y + 70, r.width - 290, 80}, 16, Color{40, 48, 44, 255});
    Text("read more", r.x + 264, r.y + 150, 16, Color{30, 90, 200, 255}); DrawLine((int)r.x + 264, (int)r.y + 168, (int)r.x + 346, (int)r.y + 168, Color{30, 90, 200, 255});
    Rectangle f{r.x + 24, r.y + 216, 300, 38}; DrawRectangleRec(f, RAYWHITE); DrawRectangleLinesEx(f, 2, Color{150, 160, 156, 255});
    Rectangle b{r.x + 340, r.y + 216, 120, 38}; DrawRectangleRounded(b, 0.3f, 4, Color{40, 150, 90, 255}); TextC("Book", b.x + 60, b.y + 10, 16, RAYWHITE);
    Text(Fmt("[%d] press to listen with a screen reader", idx + 1), r.x + 24, r.y + 268, 14, Color{90, 100, 96, 255});
  }
  void Draw() override {
    ClearBackground(Pal::Bg); DrawRectangleGradientV(0, 0, VW, VH, Color{10, 20, 22, 255}, Color{8, 14, 12, 255});
    const char* part = st <= DialReveal ? "1 of 4: find 4.5:1 by eye" : (st <= PredictFb ? "2 of 4: pass or fail?" : (st <= KbReveal ? "3 of 4: keyboard only" : (st == Reader ? "4 of 4: screen reader" : "")));
    DrawHeader("CONTRAST LAB", part);
    switch (st) {
      case Intro:
        Panel(Rectangle{170, 100, 940, 520}, Pal::Panel, Pal::Green, 0.04f);
        TextC("ACCESSIBILITY, HANDS ON", VW / 2.0f, 126, 30, Pal::Green);
        TextBox("WCAG says text needs a contrast of 4.5:1 or higher. 1:1 is no contrast at all; 21:1 is black on white. Can you tell where 4.5:1 is just by looking?", Rectangle{220, 190, 840, 200}, 20, Pal::Text, true);
        TextBox("First you set text colour by eye, with no numbers shown. Then you call pass or fail on colour pairs, try to use a page with the keyboard alone, and hear what a screen reader makes of two identical pages.", Rectangle{220, 300, 840, 200}, 20, Pal::Text, true);
        Blink3("ENTER to start", 560, t); break;
      case Dial: case DialReveal: {
        Color bg = DialBg(), fg = Grey(g);
        TextC(dk == 0 ? "Make the text as LIGHT as you dare while it still passes 4.5:1" : "Now a dark page: make the text as DARK as you dare while it still passes 4.5:1", VW / 2.0f, 80, 20, Pal::Gold);
        const char* body = "Rooms on the 2nd floor can be booked for up to two hours. Bring your student card. Food is fine, soup is untested.";
        if (st == Dial) {
          Sample(Rectangle{240, 130, 800, 330}, fg, bg, body);
          Rectangle s = Slider(); DrawRectangleGradientH((int)s.x, (int)s.y, (int)s.width, (int)s.height, BLACK, WHITE); DrawRectangleLinesEx(s, 2, Pal::Line);
          float kx = s.x + s.width * g / 255; DrawRectangle((int)kx - 5, (int)s.y - 8, 10, (int)s.height + 16, Pal::Gold);
          TextC("LEFT / RIGHT or drag the slider     no numbers until you lock it in     ENTER to lock in", VW / 2.0f, 574, 16, Pal::Dim);
        } else {
          float r = Ratio(fg, bg), lim = Limit(); bool pass = r >= 4.5f;
          Sample(Rectangle{80, 130, 540, 300}, fg, bg, body); Sample(Rectangle{660, 130, 540, 300}, Grey(lim), bg, body);
          TextC("YOUR CHOICE", 350, 444, 16, Pal::Gold); TextC("THE LIMIT", 930, 444, 16, Pal::Gold);
          TextC(Fmt("%.1f : 1", r), 350, 470, 40, pass ? Pal::Green : Pal::Red); TextC(pass ? "PASS" : "FAIL", 350, 520, 30, pass ? Pal::Green : Pal::Red);
          TextC(Fmt("%.1f : 1", Ratio(Grey(lim), bg)), 930, 470, 40, Pal::Text); TextC(Fmt("grey %d of 255", (int)lim), 930, 520, 16, Pal::Dim);
          TextC(pass ? (r <= 6.5f ? "Nicely judged: readable, and close to the edge." : "Safe. You could have gone a good deal closer.") : "Too faint. If it looks 'elegant and subtle', it probably fails.", VW / 2.0f, 580, 20, Pal::Text);
          Blink3("ENTER", 630, t);
        }
        break;
      }
      case Predict: case PredictFb: {
        const Pair& p = kPairs[pi]; float r = Ratio(p.fg, p.bg); bool pass = r >= 4.5f;
        TextC(Fmt("Pair %d of 5:  does this pass 4.5:1?", pi + 1), VW / 2.0f, 80, 20, Pal::Gold);
        Rectangle c{290, 130, 700, 300}; DrawRectangleRounded(c, 0.06f, 6, p.bg); DrawRectangleRoundedLinesEx(c, 0.06f, 6, 2, Pal::Line);
        Text("Book a study room", c.x + 30, c.y + 40, 40, p.fg); TextBox("Rooms on the 2nd floor can be booked for up to two hours. Bring your student card.", Rectangle{c.x + 30, c.y + 110, c.width - 60, 100}, 20, p.fg);
        TextC(p.name, VW / 2.0f, 448, 20, Pal::Text);
        if (st == Predict) { Choice(Rectangle{360, 520, 260, 60}, "[P]  Passes", Pal::Green); Choice(Rectangle{660, 520, 260, 60}, "[F]  Fails", Pal::Red); }
        else {
          bool ok = (predGuess == 1) == pass; Rectangle e{190, 490, 900, 150}; Panel(e, ok ? Color{14, 40, 26, 250} : Color{44, 18, 20, 250}, ok ? Pal::Green : Pal::Red, 0.06f);
          Text(Fmt("%s   It is %.1f : 1, so it %s.", ok ? "CORRECT." : "NOT QUITE.", r, pass ? "PASSES" : "FAILS"), e.x + 20, e.y + 14, 20, ok ? Pal::Green : Pal::Red);
          TextBox(p.note, Rectangle{e.x + 20, e.y + 50, e.width - 40, 90}, 20, Pal::Text); TextR("ENTER >", e.x + e.width - 16, e.y + e.height - 30, 16, Pal::Gold);
        }
        break;
      }
      case KbTry: case KbReveal:
        if (st == KbTry) {
          TextC("Cancel the 2:00 PM booking using ONLY the keyboard", VW / 2.0f, 80, 20, Pal::Gold);
          TextC("TAB moves the focus ring, ENTER activates it.   Press G when you give up.", VW / 2.0f, 112, 16, Pal::Dim);
          DrawBookings(false);
          if (kbNote > 0) TextC("That control doesn't delete anything.", VW / 2.0f, 500, 20, Pal::Red);
          if (tabs >= 6) TextC("You have been through every control on the page. Press G.", VW / 2.0f, 540, 20, Pal::Gold);
        } else {
          TextC("There was never a way to do it.", VW / 2.0f, 80, 20, Pal::Red);
          TextC("Move your mouse over a booking and look what appears.", VW / 2.0f, 112, 16, Pal::Dim);
          DrawBookings(true);
          TextBox("A Delete button that appears only on mouse hover does not exist for keyboard users: they tab through all the controls and never reach it. Operable means everything works with the keyboard alone.", Rectangle{190, 500, 900, 100}, 20, Pal::Text, true);
          Blink3("ENTER", 630, t);
        }
        break;
      case Reader: {
        TextC("Two pages. Same pixels. Listen to each one.", VW / 2.0f, 68, 20, Pal::Gold);
        const char* a[3] = {"heading level 1, Book a study room", "...", "Floor plan: study rooms on 2nd floor..., image"};
        const char* b[5] = {"IMG_2041.img, image", "...", "link, read more", "...", "edit text, blank"};
        for (int i = 0; i < 2; i++) {
          Rectangle r{80 + i * 600.0f, 96, 520, 300}; DrawPage(r, i);
          Rectangle tr{r.x, 408, 520, 190}; Panel(tr, Color{8, 12, 16, 255}, playT[i] >= 0 ? Pal::Gold : Pal::Line, 0.05f);
          Text("SCREEN READER SAYS:", tr.x + 16, tr.y + 10, 14, Pal::Dim);
          int n = i == 0 ? 3 : 5; const char** lines = i == 0 ? a : b;
          for (int k = 0; k < n; k++) if (playT[i] >= k * 0.8f) Text(Fmt("\"%s\"", lines[k]), tr.x + 16, tr.y + 36 + k * 28.0f, 20, i == 0 ? Pal::Green : Color{255, 170, 170, 255});
        }
        if (playT[0] > 3 && playT[1] > 4.5f) { TextC("Screen readers read the code, not the look. The left page has heading tags and alt text; the right one has neither, an unlabelled field and a 'read more' link.", VW / 2.0f, 614, 14, Pal::Text); Blink3("ENTER", 650, t); }
        else TextC("press 1 and 2 (or click a page)", VW / 2.0f, 630, 16, Pal::Dim);
        break;
      }
      default:
        Panel(Rectangle{150, 90, 980, 560}, Pal::Panel, Pal::Green, 0.04f);
        TextC("WHAT TO REMEMBER", VW / 2.0f, 112, 30, Pal::Green);
        Text(Fmt("Contrast by eye: %.1f / 2      Pass-or-fail calls: %d / 5", dialPts, predRight), 200, 162, 16, Pal::Gold);
        DrawFacts("contrast_takeaways", 200, 204, 880, 16);
        TextC(Fmt("Score %d        ENTER: done        R: run it again", (int)Score()), VW / 2.0f, 606, 20, Pal::Gold);
    }
    if (st != Summary) KeyHint("ESC to pause");
    pause.Draw();
  }
};

// =============================================================================
// Slip Test
// =============================================================================
const char* kSubjects[8] = {"Jacket fitting rescheduled", "RE: RE: RE: lunch soup status", "Your GPU-hours statement", "Keynote fog machine invoice", "Parking spot B2 (the Jacket's)",
                            "Standup moved to the hallway", "Badge photo retake", "FW: who unveiled the chip?"};
struct SlipScene : MiniBase {
  enum Step { Intro, Home, Active, Flash, Mid, Summary };
  int st = Intro; float stT = 0; int trial = 0; float rowY = 300; int outcome = 0;   // 1 archived, 2 trashed, 3 too slow
  int ok[2] = {0, 0}, slips[2] = {0, 0}, slow[2] = {0, 0}; float timeSum[2] = {0, 0};
  static constexpr int PER = 8; static constexpr float LIMIT = 1.7f;
  explicit SlipScene(std::function<void(float)> cb) : MiniBase(std::move(cb)) {}
  int Layout() const { return trial < PER ? 0 : 1; }
  void Go(int s) { st = s; stT = 0; }
  Rectangle HomeBtn() const { return Rectangle{60, 592, 230, 64}; }
  Rectangle Row() const { return Rectangle{340, rowY, 880, 60}; }
  Rectangle Archive() const { Rectangle r = Row(); return Layout() == 0 ? Rectangle{r.x + r.width - 86, r.y + 14, 34, 32} : Rectangle{r.x + r.width - 140, r.y + 8, 124, 44}; }
  Rectangle Trash() const { Rectangle r = Row(); return Layout() == 0 ? Rectangle{r.x + r.width - 50, r.y + 14, 34, 32} : Rectangle{r.x + 12, r.y + 14, 70, 32}; }
  float Score() const { return std::max(40.0f, 100.0f - slips[1] * 12.0f - slips[0] * 3.0f - slow[1] * 3.0f); }
  void Result(int o) {
    outcome = o; int L = Layout();
    if (o == 1) { ok[L]++; timeSum[L] += stT; Audio::Play(Sfx::Correct, 1.2f, 0.5f); } else if (o == 2) { slips[L]++; Audio::Play(Sfx::Wrong); Fx::Shake(8); } else { slow[L]++; Audio::Play(Sfx::Wrong, 0.8f, 0.5f); }
    Go(Flash);
  }
  void Update(float dt) override {
    t += dt; stT += dt;
    if (PauseStep(st != Summary)) return;
    Vector2 m = In::Mouse();
    switch (st) {
      case Intro: case Mid: if (stT > 0.3f && (In::Accept() || In::Click() || In::Cmd("next"))) { In::EatClick(); Go(Home); } break;
      case Home: if ((In::Click() && CheckCollisionPointRec(m, HomeBtn())) || In::Cmd("next") || In::Cmd("wrong")) { rowY = (float)RandInt(120, 500); Go(Active); Audio::Play(Sfx::Whoosh, 1.3f, 0.4f); } break;
      case Active:
        if (In::Cmd("next")) { stT = 0.8f; Result(1); break; }
        if (In::Cmd("wrong")) { Result(2); break; }
        if (In::Click()) { if (CheckCollisionPointRec(m, Archive())) { Result(1); break; } if (CheckCollisionPointRec(m, Trash())) { Result(2); break; } }
        if (stT > LIMIT) Result(3);
        break;
      case Flash:
        if (stT > (outcome == 1 ? 0.45f : 1.1f)) {
          trial++;
          if (trial == PER) Go(Mid); else if (trial >= PER * 2) { trial = PER * 2 - 1; MiniFinish("slips", Score(), 120); Audio::Play(Sfx::Win, 1.1f, 0.7f); Go(Summary); } else Go(Home);
        }
        break;
      default:
        if (In::Pressed(KEY_R)) { App::Replace(new SlipScene(onDone)); return; }
        if (stT > 0.4f && (In::Accept() || In::Back() || In::Cmd("next"))) Leave(Score());
    }
  }
  void Icon(Rectangle r, bool trash, bool big) {
    Color c = trash ? Color{200, 60, 60, 255} : Color{50, 110, 190, 255};
    DrawRectangleRounded(r, 0.25f, 4, Hover(r) ? Mix(c, WHITE, 0.25f) : c);
    float ix = big ? r.x + 22 : r.x + r.width / 2, iy = r.y + r.height / 2;
    if (trash) { DrawRectangle((int)ix - 7, (int)iy - 5, 14, 13, RAYWHITE); DrawRectangle((int)ix - 9, (int)iy - 9, 18, 3, RAYWHITE); DrawRectangle((int)ix - 3, (int)iy - 12, 6, 3, RAYWHITE); }
    else { DrawRectangle((int)ix - 9, (int)iy - 9, 18, 6, RAYWHITE); DrawRectangleLinesEx(Rectangle{ix - 8, iy - 3, 16, 12}, 2, RAYWHITE); DrawRectangle((int)ix - 3, (int)iy + 1, 6, 2, RAYWHITE); }
    if (big && !trash) Text("Archive", r.x + 42, r.y + (r.height - 16) / 2, 16, RAYWHITE);
  }
  void Draw() override {
    ClearBackground(Pal::Bg); DrawRectangleGradientV(0, 0, VW, VH, Color{24, 14, 12, 255}, Color{8, 14, 12, 255});
    int L = Layout();
    DrawHeader("SLIP TEST", st == Intro || st == Summary ? "" : Fmt("%s    email %d / %d", L == 0 ? "layout A: cramped" : "layout B: spaced", trial % PER + 1, PER));
    if (st == Intro || st == Mid) {
      Panel(Rectangle{170, 110, 940, 500}, Pal::Panel, Pal::Green, 0.04f);
      TextC(st == Intro ? "INBOX ZERO, AT SPEED" : "SAME JOB, NEW LAYOUT", VW / 2.0f, 138, 30, Pal::Green);
      if (st == Intro) {
        TextBox("Jensen wants inbox zero before the keynote. For each email: click NEXT EMAIL, then ARCHIVE it (the blue button) before the timer runs out. Do not hit the red Trash.", Rectangle{220, 200, 840, 200}, 20, Pal::Text, true);
        TextBox("You know exactly what to do. Let's see whether your hand does it.", Rectangle{220, 320, 840, 100}, 20, Pal::Gold, true);
      } else {
        TextBox(Fmt("Layout A: %d archived, %d sent to the TRASH by accident, %d too slow.", ok[0], slips[0], slow[0]), Rectangle{220, 200, 840, 100}, 20, Pal::Text, true);
        TextBox("Now the designer has moved Trash away from Archive and made Archive bigger. Same eight emails' worth of work.", Rectangle{220, 300, 840, 200}, 20, Pal::Gold, true);
      }
      Blink3("ENTER or click to start", 560, t); pause.Draw(); return;
    }
    if (st == Summary) {
      Panel(Rectangle{150, 80, 980, 590}, Pal::Panel, Pal::Green, 0.04f);
      TextC("YOUR SLIPS", VW / 2.0f, 100, 30, Pal::Green);
      for (int i = 0; i < 2; i++) {
        float y = 158 + i * 64.0f; Text(i == 0 ? "A: Archive next to Trash" : "B: spaced, bigger Archive", 200, y, 20, Pal::Text);
        Text(Fmt("trashed by accident: %d", slips[i]), 520, y, 20, slips[i] ? Pal::Red : Pal::Green); Text(Fmt("too slow: %d", slow[i]), 820, y, 20, Pal::Dim);
        Text(ok[i] ? Fmt("average %d ms", (int)(1000 * timeSum[i] / ok[i])) : std::string("average -"), 960, y, 16, Pal::Dim); Bar(Rectangle{200, y + 30, 880, 8}, slips[i] / (float)PER, Pal::Red);
      }
      TextBox("You understood the task every time, so any Trash hit was a SLIP (a wrong action), not a mistake (wrong reasoning). Specifically a motor slip: the hand doesn't do what you intended. The fix was a better layout, not a smarter user.", Rectangle{200, 300, 880, 100}, 16, Pal::Text);
      DrawFacts("slip_takeaways", 200, 392, 880, 16);
      TextC(Fmt("Score %d        ENTER: done        R: run it again", (int)Score()), VW / 2.0f, 632, 20, Pal::Gold);
      return;
    }
    // inbox
    DrawRectangleRounded(Rectangle{320, 90, 920, 500}, 0.02f, 6, Color{232, 236, 234, 255}); Text("Inbox", 340, 98, 16, Color{90, 100, 96, 255});
    Rectangle hb = HomeBtn(); DrawRectangleRounded(hb, 0.25f, 6, st == Home ? (Hover(hb) ? Pal::Green : Pal::GreenDim) : Color{30, 38, 36, 255}); TextC("NEXT EMAIL", hb.x + hb.width / 2, hb.y + 22, 20, st == Home ? Pal::Ink : Pal::Dim);
    if (st == Home) TextC("click NEXT EMAIL", 780, 320, 20, Color{120, 130, 126, 255});
    if (st == Active || st == Flash) {
      Rectangle r = Row(); DrawRectangleRec(r, RAYWHITE); DrawRectangleLinesEx(r, 1, Color{180, 190, 186, 255});
      Text(kSubjects[trial % 8], r.x + (L == 1 ? 100 : 16), r.y + 20, 20, Color{30, 36, 34, 255});
      Icon(Archive(), false, L == 1); Icon(Trash(), true, false);
      if (st == Active) Bar(Rectangle{340, 600, 880, 14}, 1 - stT / LIMIT, stT > LIMIT * 0.7f ? Pal::Red : Pal::Gold);
      else {
        const char* msg = outcome == 1 ? "Archived." : (outcome == 2 ? "SLIP! That was Trash.  (An Undo would save you here.)" : "Too slow.");
        TextC(msg, 780, 614, 20, outcome == 1 ? Pal::Green : Pal::Red);
      }
    }
    Text(Fmt("Layout A  slips: %d", slips[0]), 60, 120, 16, slips[0] ? Pal::Red : Pal::Dim); if (trial >= PER) Text(Fmt("Layout B  slips: %d", slips[1]), 60, 146, 16, slips[1] ? Pal::Red : Pal::Dim);
    TextBox("Click NEXT EMAIL, then the blue Archive button. Fast.", Rectangle{60, 200, 230, 200}, 16, Pal::Dim);
    pause.Draw();
  }
};

// =============================================================================
// Dark Pattern Spotter
// =============================================================================
struct DSpot { Rectangle r; int limit; const char* title; const char* why; };
const char* kLimits[4] = {"Perception", "Memory", "Decisions", "Action"};
const DSpot kSpots[6] = {
    {{60, 302, 600, 40}, 2, "The priciest fare is already selected", "Decisions: pre-select or highlight the designer's choice. The expected option gets chosen fast. Lecture example: an airline that pre-selects pricier fares."},
    {{60, 214, 600, 40}, 0, "The cheapest fare is shown in weak grey", "Perception: make the user's option look weaker. Lecture example: a checkout with the paid plan bright and the alternative grey."},
    {{60, 356, 600, 112}, 1, "A wall of small fees", "Memory: overload with numbers. Nobody can hold six fees in a working memory of about 4. Lecture example: a delivery checkout that hides markups among many fees."},
    {{60, 474, 600, 26}, 1, "Silent renewal", "Memory: don't remind. Silent renewals rely on you forgetting."},
    {{60, 512, 600, 118}, 3, "Huge yellow button vs. a tiny 'No thanks' link", "Action: a large or bright target for the designer's choice, a tiny or weak one for the user's (Fitts' law, weaponized). Lecture example: a yellow button vs. a blue 'No thanks' link."},
    {{618, 138, 34, 32}, 3, "A fake X on the ad", "Action: fake signifiers. It looks like a close button, but it is part of the ad. Lecture example: fake X close buttons on ads."}};

struct DarkHuntScene : MiniBase {
  enum Step { Intro, Hunt, Classify, Feedback, Summary };
  int st = Intro; float stT = 0, noteT = 0; Vector2 notePos{0, 0};
  bool found[6] = {false, false, false, false, false, false}; bool right[6] = {false, false, false, false, false, false};
  int cur = -1, pick = -1, falseAlarms = 0; bool hint = false;
  Rectangle page{40, 80, 640, 600};
  explicit DarkHuntScene(std::function<void(float)> cb) : MiniBase(std::move(cb)) {}
  void Go(int s) { st = s; stT = 0; In::EatKeys(); }
  int Left() const { int n = 0; for (bool f : found) if (!f) n++; return n; }
  int Right() const { int n = 0; for (bool r : right) if (r) n++; return n; }
  float Score() const { return std::max(0.0f, 100.0f * Right() / 6.0f - falseAlarms * 2.0f); }
  Rectangle LimRect(int i) const { return Rectangle{720 + (i % 2) * 260.0f, 330 + (i / 2) * 70.0f, 244, 58}; }
  void Update(float dt) override {
    t += dt; stT += dt; if (noteT > 0) noteT -= dt;
    if (PauseStep(st != Summary)) return;
    Vector2 m = In::Mouse();
    switch (st) {
      case Intro: if (stT > 0.3f && (In::Accept() || In::Click() || In::Cmd("next"))) { In::EatClick(); Go(Hunt); } break;
      case Hunt:
        if (In::Pressed(KEY_H)) hint = !hint;
        if (In::Cmd("right") || In::Cmd("wrong")) { for (int i = 0; i < 6; i++) if (!found[i]) { cur = i; Go(Classify); break; } break; }
        if (In::Click() && CheckCollisionPointRec(m, page)) {
          int hit = -1; for (int i = 5; i >= 0; i--) if (CheckCollisionPointRec(m, kSpots[i].r)) { hit = i; break; }
          if (hit >= 0 && !found[hit]) { cur = hit; Audio::Play(Sfx::Pop); Go(Classify); }
          else if (hit < 0) { falseAlarms++; noteT = 1.6f; notePos = m; Audio::Play(Sfx::Tick, 0.8f); }
        }
        break;
      case Classify: {
        int p = -1; for (int i = 0; i < 4; i++) if (In::Pressed(KEY_ONE + i) || In::Pressed(KEY_KP_1 + i) || (In::Click() && CheckCollisionPointRec(m, LimRect(i)))) p = i;
        if (In::Cmd("right")) p = kSpots[cur].limit; if (In::Cmd("wrong")) p = (kSpots[cur].limit + 1) % 4;
        if (p >= 0 && stT > 0.15f) { pick = p; found[cur] = true; right[cur] = p == kSpots[cur].limit; Audio::Play(right[cur] ? Sfx::Correct : Sfx::Wrong); if (!right[cur]) Fx::Shake(4); Go(Feedback); }
        break;
      }
      case Feedback:
        if (stT > 0.3f && (In::Accept() || In::Cmd("next") || (In::Click() && m.x > 690))) { In::EatClick(); if (Left() == 0) { MiniFinish("darkhunt", Score(), Right() * 25); Audio::Play(Sfx::Win, 1.1f, 0.7f); Go(Summary); } else Go(Hunt); }
        break;
      default:
        if (In::Pressed(KEY_R)) { App::Replace(new DarkHuntScene(onDone)); return; }
        if (stT > 0.4f && (In::Accept() || In::Back() || In::Cmd("next"))) Leave(Score());
    }
  }
  void DrawCheckout() {
    const Color ink{30, 36, 34, 255}, dim{120, 128, 124, 255};
    DrawRectangleRounded(page, 0.02f, 6, Color{244, 245, 243, 255}); DrawRectangle((int)page.x, (int)page.y, (int)page.width, 46, Color{30, 44, 80, 255});
    Text("JetJacket Air   -   checkout, step 3 of 3", page.x + 20, page.y + 14, 16, Color{210, 220, 245, 255});
    Rectangle ad{60, 134, 600, 40}; DrawRectangleRec(ad, Color{255, 236, 170, 255}); Text("LIMITED OFFER: upgrade to a seat with a view of the wing!", ad.x + 12, ad.y + 12, 16, Color{120, 80, 0, 255});
    DrawRectangleLinesEx(kSpots[5].r, 2, Color{120, 80, 0, 255}); TextC("x", kSpots[5].r.x + 17, kSpots[5].r.y + 5, 20, Color{120, 80, 0, 255});
    Text("Choose your fare", 60, 188, 16, ink);
    const char* fares[3] = {"Basic                                    $219", "Standard                                 $289", "Flex Plus  (most popular!)               $489"};
    for (int i = 0; i < 3; i++) {
      Rectangle r{60, 214 + i * 44.0f, 600, 40}; bool sel = i == 2;
      DrawRectangleRec(r, sel ? Color{214, 232, 255, 255} : RAYWHITE); DrawRectangleLinesEx(r, sel ? 3.0f : 1.0f, sel ? Color{30, 90, 200, 255} : Color{200, 204, 202, 255});
      DrawCircleLines((int)r.x + 20, (int)r.y + 20, 8, i == 0 ? Color{200, 204, 202, 255} : ink); if (sel) DrawCircle((int)r.x + 20, (int)r.y + 20, 5, Color{30, 90, 200, 255});
      Text(fares[i], r.x + 40, r.y + 11, i == 0 ? 14.0f : 20.0f, i == 0 ? Color{196, 200, 198, 255} : ink);
    }
    const char* fees[6] = {"Service fee  $4.99", "Regulatory response fee  $2.10", "Seat existence fee  $3.00", "Convenience fee  $1.75", "Processing fee  $2.49", "Platform fee  $3.25"};
    DrawRectangleRec(kSpots[2].r, RAYWHITE); DrawRectangleLinesEx(kSpots[2].r, 1, Color{200, 204, 202, 255});
    for (int i = 0; i < 6; i++) Text(fees[i], 76 + (i % 2) * 300.0f, 366 + (i / 2) * 24.0f, 14, dim);
    Text("Total  $506.58", 76, 442, 16, ink);
    Text("Flex Plus renews automatically every year. No reminder will be sent.", 64, 480, 12, Color{170, 176, 172, 255});
    Rectangle cta{60, 516, 600, 72}; DrawRectangleRounded(cta, 0.2f, 6, Color{255, 200, 0, 255}); TextC("YES! Continue with Flex Plus", cta.x + 300, cta.y + 22, 30, ink);
    Text("No thanks", 334, 606, 12, Color{60, 110, 210, 255});
    for (int i = 0; i < 6; i++) {
      Rectangle r = kSpots[i].r;
      if (found[i]) DrawRectangleLinesEx(Rectangle{r.x - 3, r.y - 3, r.width + 6, r.height + 6}, 3, right[i] ? Color{30, 150, 70, 255} : Color{210, 120, 20, 255});
      else if (hint) DrawRectangleLinesEx(Rectangle{r.x - 3, r.y - 3, r.width + 6, r.height + 6}, 2, Fade2(Pal::Purple, 0.5f + 0.4f * sinf(t * 6)));
    }
    if ((st == Classify || st == Feedback) && cur >= 0) { Rectangle r = kSpots[cur].r; DrawRectangleLinesEx(Rectangle{r.x - 6, r.y - 6, r.width + 12, r.height + 12}, 4, Pal::Purple); }
  }
  void Draw() override {
    ClearBackground(Pal::Bg); DrawRectangleGradientV(0, 0, VW, VH, Color{20, 12, 28, 255}, Color{8, 14, 12, 255});
    DrawHeader("DARK PATTERN SPOTTER", st == Intro ? "" : Fmt("Found %d / 6", 6 - Left()));
    if (st == Intro) {
      Panel(Rectangle{170, 110, 940, 500}, Pal::Panel, Pal::Purple, 0.04f);
      TextC("THIS CHECKOUT IS RIGGED", VW / 2.0f, 138, 30, Pal::Purple);
      TextBox("Dex (the designer with a past) built this checkout page back in his dark days. It uses six tricks to push you toward the expensive option.", Rectangle{220, 200, 840, 200}, 20, Pal::Text, true);
      TextBox("Click each trick you can find on the page, then say which human limit it exploits: perception, memory, decisions, or action.", Rectangle{220, 300, 840, 200}, 20, Pal::Text, true);
      Blink3("ENTER or click to start", 560, t); pause.Draw(); return;
    }
    if (st == Summary) {
      Panel(Rectangle{60, 76, 1160, 610}, Pal::Panel, Pal::Purple, 0.03f);
      TextC("SIX TRICKS, FOUR LIMITS", VW / 2.0f, 90, 30, Pal::Purple);
      float y = 138;
      for (int i = 0; i < 6; i++) { Text(Fmt("%s", kSpots[i].title), 90, y, 16, Pal::Text); TextR(kLimits[kSpots[i].limit], 1000, y, 16, Pal::Gold); TextR(right[i] ? "got it" : "missed", 1180, y, 16, right[i] ? Pal::Green : Pal::Red); y += 28; }
      DrawLine(90, (int)y + 6, 1190, (int)y + 6, Pal::Line); y += 20;
      DrawFacts("darkhunt_takeaways", 90, y, 1100, 16);
      TextC(Fmt("Score %d        ENTER: done        R: run it again", (int)Score()), VW / 2.0f, 648, 20, Pal::Gold);
      return;
    }
    DrawCheckout();
    Rectangle rp{700, 80, 540, 600}; Panel(rp, Pal::Panel, st == Hunt ? Pal::Line : Pal::Purple, 0.03f);
    if (st == Hunt) {
      Text("Click a trick on the page.", rp.x + 20, rp.y + 18, 20, Pal::Gold);
      float y = rp.y + 64;
      for (int i = 0; i < 6; i++) { if (found[i]) Text(Fmt("[x]  %s", kSpots[i].title), rp.x + 20, y, 14, right[i] ? Pal::Green : Color{230, 150, 60, 255}); else Text("[  ]  ???", rp.x + 20, y, 14, Pal::Dim); y += 26; }
      y += 16; TextBox("Dark patterns use knowledge of human limits against users, through deception, steering, or pressure, for money, engagement, or privacy.", Rectangle{rp.x + 20, y, rp.width - 40, 120}, 16, Pal::Dim);
      Text("H: toggle hint outlines     ESC: pause", rp.x + 20, rp.y + rp.height - 30, 14, Pal::Dim);
    } else {
      const DSpot& s = kSpots[cur];
      Text("YOU SPOTTED", rp.x + 20, rp.y + 16, 14, Pal::Dim); TextBox(s.title, Rectangle{rp.x + 20, rp.y + 40, rp.width - 40, 80}, 20, Pal::Gold);
      Text("Which limit does it exploit?", rp.x + 20, rp.y + 200, 16, Pal::Green);
      for (int i = 0; i < 4; i++) {
        Rectangle b = LimRect(i); Color fill = Pal::PanelHi, border = Hover(b) && st == Classify ? Pal::Gold : Pal::Line;
        if (st == Feedback) { if (i == s.limit) { fill = Color{22, 78, 44, 255}; border = Pal::Green; } else if (i == pick) { fill = Color{96, 30, 34, 255}; border = Pal::Red; } }
        DrawRectangleRounded(b, 0.25f, 6, fill); DrawRectangleRoundedLinesEx(b, 0.25f, 6, 2, border); Text(Fmt("%d", i + 1), b.x + 14, b.y + 19, 20, Pal::Gold); Text(kLimits[i], b.x + 46, b.y + 19, 20, Pal::Text);
      }
      if (st == Feedback) {
        bool ok = pick == s.limit; Rectangle e{rp.x + 12, 490, rp.width - 24, 176}; Panel(e, ok ? Color{14, 40, 26, 250} : Color{44, 18, 20, 250}, ok ? Pal::Green : Pal::Red, 0.06f);
        Text(ok ? "CORRECT" : "NOT QUITE", e.x + 14, e.y + 10, 16, ok ? Pal::Green : Pal::Red); TextBox(s.why, Rectangle{e.x + 14, e.y + 36, e.width - 28, 130}, 16, Pal::Text); TextR("ENTER >", e.x + e.width - 12, e.y + 10, 14, Pal::Gold);
      }
    }
    if (noteT > 0) { const char* n = "Nothing planted there."; float w = TextW(n, 14) + 20, x = std::min(std::max(notePos.x - w / 2, 44.0f), 676 - w); DrawRectangleRounded(Rectangle{x, notePos.y - 40, w, 28}, 0.4f, 4, Color{20, 28, 26, 240}); Text(n, x + 10, notePos.y - 33, 14, Pal::Gold); }
    pause.Draw();
  }
};

}  // namespace

Scene* MakeContrastLab(std::function<void(float)> cb) { return new ContrastScene(std::move(cb)); }
Scene* MakeSlipTest(std::function<void(float)> cb) { return new SlipScene(std::move(cb)); }
Scene* MakeDarkHunt(std::function<void(float)> cb) { return new DarkHuntScene(std::move(cb)); }
