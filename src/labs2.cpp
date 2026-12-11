// labs2.cpp - experience-it-yourself labs: Memory Lab (L13) and Perception Lab (L12).
#include "game.h"
#include "minigames.h"
#include <algorithm>
#include <cctype>
#include <cmath>

namespace {

// ---- small shared helpers ---------------------------------------------------
struct TypeBox {
  std::string s;
  void Update(size_t max = 90) {
    int c; while ((c = In::PopChar()) != 0) if (c >= 32 && c < 127 && s.size() < max) s += (char)c;
    if (In::AnyKeyRepeat(KEY_BACKSPACE) && !s.empty()) s.pop_back();
  }
  void Draw(Rectangle r, float t) const {
    DrawRectangleRounded(r, 0.15f, 6, Color{8, 14, 12, 255}); DrawRectangleRoundedLinesEx(r, 0.15f, 6, 2, Pal::Gold);
    std::string shown = s + (fmodf(t, 1) < 0.55f ? "_" : " ");
    float size = TextW(shown, 30) > r.width - 30 ? 20.0f : 30.0f;
    Text(shown, r.x + 16, r.y + (r.height - size) / 2, size, Pal::Text);
  }
};
std::vector<std::string> Tokens(const std::string& in) {
  std::vector<std::string> out; std::string cur;
  for (char ch : in) { if (isalnum((unsigned char)ch)) cur += (char)toupper((unsigned char)ch); else if (!cur.empty()) { out.push_back(cur); cur.clear(); } }
  if (!cur.empty()) out.push_back(cur);
  return out;
}
std::string Squash(const std::string& in) { std::string o; for (char ch : in) if (isalnum((unsigned char)ch)) o += (char)toupper((unsigned char)ch); return o; }
int TokenMatches(const std::string& got, const std::string& want) {
  auto a = Tokens(got), b = Tokens(want); int n = 0; for (size_t i = 0; i < a.size() && i < b.size(); i++) if (a[i] == b[i]) n++; return n;
}
int CharMatches(const std::string& got, const std::string& want) {
  std::string a = Squash(got), b = Squash(want); int n = 0; for (size_t i = 0; i < a.size() && i < b.size(); i++) if (a[i] == b[i]) n++; return n;
}
void CompareBars(float y, const std::string& la, int a, const std::string& lb, int b, int max) {
  Text(la, 240, y, 20, Pal::Text); Bar(Rectangle{610, y + 2, 310, 20}, max ? (float)a / max : 0, Pal::Red); Text(Fmt("%d / %d", a, max), 940, y, 20, Pal::Text);
  Text(lb, 240, y + 44, 20, Pal::Text); Bar(Rectangle{610, y + 46, 310, 20}, max ? (float)b / max : 0, Pal::Green); Text(Fmt("%d / %d", b, max), 940, y + 44, 20, Pal::Text);
}
void Blink(const std::string& s, float y, float t) { TextC(s, VW / 2.0f, y, 20, fmodf(t, 1) < 0.6f ? Pal::Green : Pal::GreenDim); }

// =============================================================================
// Memory Lab
// =============================================================================
struct MemoryScene : MiniBase {
  enum Step { Intro, NumAShow, NumAType, NumBShow, NumBType, NumRes, LetAShow, LetAType, LetBShow, LetBType, LetRes,
              RowAShow, RowAType, RowBShow, RowBMath, RowBType, RowRes, WordIntro, WordStream, WordRecall, WordRecog, WordRes, Summary };
  int st = Intro; float stT = 0; TypeBox box;
  std::string numA, numB = "1 3 5 7 9 11 13", letA, letB = "THE CAT RAN UP THE TREE", rowA, rowB;
  int numAS = 0, numBS = 0, letAS = 0, letBS = 0, rowAS = 0, rowBS = 0; bool mathRight = false;
  std::vector<std::string> words; int recallHits = 0; bool recallLure = false;
  struct Probe { std::string w; int kind; int answer; };   // kind 0 = was shown, 1 = new, 2 = the lure
  std::vector<Probe> probes; int pi = 0;

  explicit MemoryScene(std::function<void(float)> cb) : MiniBase(std::move(cb)) {
    std::vector<int> pool; for (int i = 2; i <= 19; i++) pool.push_back(i); Shuffle(pool);
    for (int i = 0; i < 7; i++) numA += (i ? " " : "") + std::to_string(pool[i]);
    std::string l = Squash(letB); std::vector<char> cs(l.begin(), l.end()); Shuffle(cs);
    for (size_t i = 0; i < cs.size(); i++) { if (i && i % 3 == 0) letA += ' '; letA += cs[i]; }
    for (int i = 0; i < 6; i++) { rowA += (i ? " " : "") + std::to_string(RandInt(1, 9)); rowB += (i ? " " : "") + std::to_string(RandInt(1, 9)); }
    auto it = db.texts.find("memory_words"); if (it != db.texts.end()) words = it->second;
    if (words.size() < 6) words = {"bed", "rest", "tired", "doze", "dream", "pillow", "night", "blanket", "yawn", "snore", "nap", "awake"};
    for (auto& w : words) w = Squash(w);
    std::vector<std::string> old = words; Shuffle(old);
    for (int i = 0; i < 4 && i < (int)old.size(); i++) probes.push_back(Probe{old[i], 0, -1});
    for (const char* n : {"CHAIR", "RIVER", "PENCIL"}) probes.push_back(Probe{n, 1, -1});
    Shuffle(probes); probes.insert(probes.begin() + RandInt(3, (int)probes.size()), Probe{"SLEEP", 2, -1});
  }
  void Go(int s) { st = s; stT = 0; box.s.clear(); In::EatKeys(); }
  bool Enter() const { return In::Pressed(KEY_ENTER) || In::Pressed(KEY_KP_ENTER) || In::Cmd("next"); }
  static float ShowSecs(int s) { return s == LetAShow || s == LetBShow ? 7.0f : (s == RowAShow || s == RowBShow ? 3.5f : 5.0f); }
  void Update(float dt) override {
    t += dt; stT += dt;
    if (PauseStep(st != Summary)) return;
    switch (st) {
      case Intro: case NumRes: case LetRes: case RowRes: case WordIntro: case WordRes:
        if (stT > 0.3f && (Enter() || In::Pressed(KEY_SPACE) || In::Click())) { In::EatClick(); if (st == WordRes) { MiniFinish("memory", 100, 150); Audio::Play(Sfx::Win, 1.1f, 0.7f); } Go(st + 1); Audio::Play(Sfx::Select); }
        break;
      case NumAShow: case NumBShow: case LetAShow: case LetBShow: case RowAShow: case RowBShow:
        if (stT >= ShowSecs(st) || In::Cmd("next")) { Go(st + 1); Audio::Play(Sfx::Whoosh, 1.2f, 0.4f); }
        break;
      case NumAType: box.Update(); if (Enter()) { numAS = TokenMatches(box.s, numA); Go(st + 1); } break;
      case NumBType: box.Update(); if (Enter()) { numBS = TokenMatches(box.s, numB); Go(st + 1); } break;
      case LetAType: box.Update(); if (Enter()) { letAS = CharMatches(box.s, letA); Go(st + 1); } break;
      case LetBType: box.Update(); if (Enter()) { letBS = CharMatches(box.s, letB); Go(st + 1); } break;
      case RowAType: box.Update(); if (Enter()) { rowAS = CharMatches(box.s, rowA); Go(st + 1); } break;
      case RowBMath: box.Update(8); if (Enter()) { mathRight = Squash(box.s) == "43"; Go(st + 1); } break;
      case RowBType: box.Update(); if (Enter()) { rowBS = CharMatches(box.s, rowB); Go(st + 1); } break;
      case WordStream: if (stT >= words.size() * 1.0f + 0.4f || In::Cmd("next")) Go(st + 1); break;
      case WordRecall:
        box.Update(200);
        if (Enter() || stT > 45) {
          auto got = Tokens(box.s); std::vector<std::string> seen;
          for (auto& g : got) { if (g == "SLEEP") recallLure = true; if (std::find(words.begin(), words.end(), g) != words.end() && std::find(seen.begin(), seen.end(), g) == seen.end()) seen.push_back(g); }
          recallHits = (int)seen.size(); Go(st + 1);
        }
        break;
      case WordRecog: {
        int ans = -1;
        if (In::Pressed(KEY_Y) || In::Pressed(KEY_LEFT) || (In::Click() && CheckCollisionPointRec(In::Mouse(), Rectangle{380, 430, 240, 70}))) ans = 1;
        if (In::Pressed(KEY_N) || In::Pressed(KEY_RIGHT) || (In::Click() && CheckCollisionPointRec(In::Mouse(), Rectangle{660, 430, 240, 70}))) ans = 0;
        if (In::Cmd("next")) ans = 1;
        if (ans >= 0 && stT > 0.2f) { probes[pi].answer = ans; pi++; stT = 0; Audio::Play(Sfx::Tick); if (pi >= (int)probes.size()) Go(st + 1); }
        break;
      }
      default:
        if (In::Pressed(KEY_R)) { App::Replace(new MemoryScene(onDone)); return; }
        if (stT > 0.4f && (Enter() || In::Pressed(KEY_SPACE) || In::Back())) Leave(100);
    }
  }
  void DrawShow(const std::string& title, const std::string& what) {
    TextC(title, VW / 2.0f, 150, 20, Pal::Gold);
    float size = TextW(what, 60) > 1100 ? 40.0f : 60.0f;
    TextC(what, VW / 2.0f, 300, size, RAYWHITE);
    Bar(Rectangle{440, 440, 400, 12}, 1 - stT / ShowSecs(st), Pal::Green);
    TextC("memorize it - it is about to disappear", VW / 2.0f, 470, 16, Pal::Dim);
  }
  void DrawType(const std::string& prompt, const std::string& sub) {
    TextC(prompt, VW / 2.0f, 180, 30, Pal::Gold); TextC(sub, VW / 2.0f, 230, 16, Pal::Dim);
    box.Draw(Rectangle{240, 300, 800, 70}, t); Blink("ENTER when done", 410, t);
  }
  void DrawResult(const std::string& title, const std::string& la, int a, const std::string& lb, int b, int max, const std::string& lesson) {
    Panel(Rectangle{190, 110, 900, 500}, Pal::Panel, Pal::Green, 0.04f);
    TextC(title, VW / 2.0f, 134, 30, Pal::Green); CompareBars(220, la, a, lb, b, max);
    TextBox(lesson, Rectangle{250, 340, 780, 200}, 20, Pal::Text, true); Blink("ENTER", 560, t);
  }
  void Draw() override {
    ClearBackground(Pal::Bg); DrawRectangleGradientV(0, 0, VW, VH, Color{10, 18, 26, 255}, Color{8, 14, 12, 255});
    const char* part = st <= NumRes ? "1 of 4: chunking numbers" : (st <= LetRes ? "2 of 4: chunking letters" : (st <= RowRes ? "3 of 4: interference" : (st <= WordRes ? "4 of 4: a word list" : "")));
    DrawHeader("MEMORY LAB", part);
    switch (st) {
      case Intro:
        Panel(Rectangle{170, 110, 940, 500}, Pal::Panel, Pal::Green, 0.04f);
        TextC("YOUR MEMORY, TESTED LIVE", VW / 2.0f, 138, 30, Pal::Green);
        TextBox("Working memory is small and volatile. Long-term memory is large and lossy. You are about to feel both, using the demos from the lecture.", Rectangle{220, 200, 840, 200}, 20, Pal::Text, true);
        TextBox("Things will flash on screen and disappear. Then you type back what you remember. Don't write anything down: the point is to catch your own memory failing.", Rectangle{220, 300, 840, 200}, 20, Pal::Text, true);
        TextC("First up: seven numbers. Separate them with spaces when you type.", VW / 2.0f, 440, 16, Pal::Gold);
        Blink("ENTER to start", 560, t); break;
      case NumAShow: DrawShow("Seven numbers", numA); break;
      case NumBShow: DrawShow("Seven more numbers", numB); break;
      case NumAType: case NumBType: DrawType("Type the seven numbers, in order", "separate them with spaces"); break;
      case NumRes:
        DrawResult("CHUNKING", "Unrelated numbers", numAS, "1 3 5 7 9 11 13", numBS, 7,
                   "The second row is 7 items if you treat them separately, and ONE chunk once you see 'odd numbers 1-13'. Chunking groups items into meaningful units, and each unit counts as one item in a working memory of about 4."); break;
      case LetAShow: DrawShow("Eighteen letters", letA); break;
      case LetBShow: DrawShow("Eighteen letters again", letB); break;
      case LetAType: case LetBType: DrawType("Type the letters, in order", "spaces don't matter"); break;
      case LetRes:
        DrawResult("SAME LETTERS, DIFFERENT CHUNKS", "Random order", letAS, "THE CAT RAN UP THE TREE", letBS, 18,
                   "Both rows were exactly the same 18 letters. As words they are a handful of chunks; at random they are 18 separate items. Interfaces chunk for you: auto-formatted phone and card numbers, autocomplete."); break;
      case RowAShow: DrawShow("Six digits", rowA); break;
      case RowBShow: DrawShow("Six more digits", rowB); break;
      case RowAType: case RowBType: DrawType("Type the six digits, in order", st == RowBType ? "...if they are still there" : "spaces don't matter"); break;
      case RowBMath: DrawType("Quick:  17 + 26 = ?", "answer first, then you get to type the digits"); break;
      case RowRes:
        DrawResult("INTERFERENCE", "Recalled right away", rowAS, "After doing 17 + 26", rowBS, 6,
                   std::string(mathRight ? "You got 43. " : "(17 + 26 = 43.) ") + "Doing a sum between seeing and recalling a row wipes the row out: working memory is volatile, and a task switch pushes old items out. So carry information for the user and help them recover from interruptions."); break;
      case WordIntro:
        Panel(Rectangle{190, 150, 900, 400}, Pal::Panel, Pal::Green, 0.04f);
        TextC("LAST ONE: A WORD LIST", VW / 2.0f, 180, 30, Pal::Green);
        TextBox(Fmt("%d words will appear one at a time. Just read them. Afterwards you will be asked what you remember, two different ways.", (int)words.size()), Rectangle{250, 260, 780, 200}, 20, Pal::Text, true);
        Blink("ENTER to start", 480, t); break;
      case WordStream: {
        int i = (int)(stT / 1.0f); if (i < (int)words.size() && fmodf(stT, 1.0f) < 0.85f) TextC(words[i], VW / 2.0f, 300, 60, RAYWHITE);
        Bar(Rectangle{440, 440, 400, 12}, stT / (words.size() * 1.0f), Pal::Green); break;
      }
      case WordRecall:
        TextC("RECALL: type every word you remember", VW / 2.0f, 160, 30, Pal::Gold); TextC("any order, separated by spaces", VW / 2.0f, 210, 16, Pal::Dim);
        box.Draw(Rectangle{140, 290, 1000, 70}, t); Bar(Rectangle{440, 400, 400, 10}, 1 - stT / 45, Pal::Green); Blink("ENTER when you can't think of any more", 440, t); break;
      case WordRecog: {
        TextC("RECOGNITION: was this word in the list?", VW / 2.0f, 160, 30, Pal::Gold);
        TextC(Fmt("%d / %d", pi + 1, (int)probes.size()), VW / 2.0f, 210, 16, Pal::Dim);
        TextC(probes[pi].w, VW / 2.0f, 290, 60, RAYWHITE);
        Rectangle y{380, 430, 240, 70}, n{660, 430, 240, 70};
        DrawRectangleRounded(y, 0.25f, 6, Hover(y) ? Color{30, 90, 50, 255} : Pal::PanelHi); DrawRectangleRoundedLinesEx(y, 0.25f, 6, 2, Pal::Green); TextC("[Y]  Yes, it was", y.x + 120, y.y + 24, 20, Pal::Text);
        DrawRectangleRounded(n, 0.25f, 6, Hover(n) ? Color{90, 34, 36, 255} : Pal::PanelHi); DrawRectangleRoundedLinesEx(n, 0.25f, 6, 2, Pal::Red); TextC("[N]  No, new word", n.x + 120, n.y + 24, 20, Pal::Text);
        break;
      }
      case WordRes: {
        Panel(Rectangle{150, 90, 980, 560}, Pal::Panel, Pal::Green, 0.04f);
        TextC("RECALL vs. RECOGNITION vs. A FALSE MEMORY", VW / 2.0f, 112, 30, Pal::Green);
        int recOk = 0, recN = 0; bool lureYes = false;
        for (auto& p : probes) { if (p.kind == 2) lureYes = p.answer == 1; else { recN++; if ((p.kind == 0) == (p.answer == 1)) recOk++; } }
        int n = (int)words.size();
        Text(Fmt("Recall (typed from nothing):  %d of %d words  =  %d%%", recallHits, n, n ? 100 * recallHits / n : 0), 220, 180, 20, Pal::Text); Bar(Rectangle{220, 210, 840, 14}, n ? (float)recallHits / n : 0, Pal::Red);
        Text(Fmt("Recognition (yes / no):  %d of %d right  =  %d%%", recOk, recN, recN ? 100 * recOk / recN : 0), 220, 250, 20, Pal::Text); Bar(Rectangle{220, 280, 840, 14}, recN ? (float)recOk / recN : 0, Pal::Green);
        TextBox("Recognition is easier than recall (though still imperfect). That is why interfaces should show options instead of making people remember them: recognition over recall.", Rectangle{220, 312, 840, 100}, 16, Pal::Dim);
        bool fell = lureYes || recallLure;
        Panel(Rectangle{220, 400, 840, 150}, fell ? Color{44, 30, 14, 255} : Color{14, 34, 24, 255}, Pal::Gold, 0.08f);
        Text("And the word SLEEP?", 240, 412, 20, Pal::Gold);
        TextBox(fell ? "You 'remembered' SLEEP. It was never on the list. Every word was ABOUT sleep, and long-term memory keeps the concept (the gist), not the details. Most people do exactly this."
                     : "You correctly rejected SLEEP, which was never on the list. Most people 'remember' seeing it, because every word was about sleep and long-term memory keeps concepts, not details.",
                Rectangle{240, 444, 800, 100}, 16, Pal::Text);
        Blink("ENTER", 600, t); break;
      }
      default:
        Panel(Rectangle{150, 90, 980, 560}, Pal::Panel, Pal::Green, 0.04f);
        TextC("WHAT YOUR MEMORY JUST DID", VW / 2.0f, 112, 30, Pal::Green);
        DrawFacts("memory_takeaways", 200, 176, 880, 16);
        TextC("ENTER: done        R: run it again", VW / 2.0f, 606, 20, Pal::Gold);
    }
    if (st != Summary) KeyHint("ESC to pause");
    pause.Draw();
  }
};

// =============================================================================
// Perception Lab
// =============================================================================
const char* kFlashWords[8] = {"Invalid code", "Too short", "Required", "Not found", "Expired", "Try again", "Bad format", "Taken"};
const char* kLawNames[6] = {"Proximity", "Similarity", "Continuity", "Closure", "Symmetry", "Figure / ground"};
const char* kLawWhy[6] = {
    "Proximity: we group items that are close together. The dots are identical; only the spacing makes rows. In a UI, spacing groups form fields and toolbar buttons.",
    "Similarity: we treat items that look alike as the same kind. Spacing is even, yet you see columns by colour. Lecture example: unread emails are bold, read ones aren't.",
    "Continuity: we see continuous forms, not segments. You see two lines crossing, not four pieces meeting. Lecture example: truncated messages seem to continue off screen.",
    "Closure: we complete open figures into wholes. There is no circle and no full square here, only pieces. Lecture example: a partly hidden key or icon reads as whole.",
    "Symmetry: we simplify scenes into symmetric shapes. The spacing is even, but the brackets still read as pairs.",
    "Figure/ground: we split a scene into foreground and background. Lecture example: the white active tab looks in front of the grey tabs."};

struct PerceptionScene : MiniBase {
  enum Step { Intro, PReady, PRun, PAsk, PRes, Ill, IllReveal, GAsk, GFeedback, Summary };
  struct PT { bool far; int corner, word; float flashAt; };
  int st = Intro; float stT = 0;
  std::vector<PT> trials; int ti = 0, nearRight = 0, farRight = 0, digitHits = 0, digitTotal = 0, curDigit = 1, slot = -1; bool digitDone = false;
  std::vector<int> opts; int picked = -1; float pickT = 0;
  int illPick = -1;
  std::vector<int> order; int gi = 0, gRight = 0, gPick = -1;

  explicit PerceptionScene(std::function<void(float)> cb) : MiniBase(std::move(cb)) {
    std::vector<int> w = {0, 1, 2, 3, 4, 5, 6, 7}; Shuffle(w);
    for (int i = 0; i < 8; i++) trials.push_back(PT{i % 2 == 1, RandInt(0, 3), w[i], 0.9f + Rand01() * 1.5f});
    Shuffle(trials); order = {0, 1, 2, 3, 4, 5}; Shuffle(order);
  }
  void Go(int s) { st = s; stT = 0; In::EatKeys(); }
  bool Enter() const { return In::Accept() || In::Cmd("next"); }
  void StartTrial() { slot = -1; picked = -1; Go(PReady); }
  void BuildOpts() {
    opts.clear(); opts.push_back(trials[ti].word);
    std::vector<int> o; for (int i = 0; i < 8; i++) if (i != trials[ti].word) o.push_back(i); Shuffle(o);
    for (int i = 0; i < 3; i++) opts.push_back(o[i]); Shuffle(opts);
  }
  Vector2 FlashPos(const PT& p) const {
    if (!p.far) return Vector2{640, 404};
    const Vector2 c[4] = {{170, 110}, {1110, 110}, {170, 640}, {1110, 640}}; return c[p.corner];
  }
  Rectangle OptRect(int i) const { return Rectangle{390, 250 + i * 58.0f, 500, 50}; }
  Rectangle LawRect(int i) const { return Rectangle{130 + (i % 3) * 346.0f, 470 + (i / 3) * 62.0f, 330, 52}; }
  float Score() const { return 60.0f * gRight / 6 + (illPick == 2 ? 20.0f : 0.0f) + 20.0f * nearRight / 4; }
  void Update(float dt) override {
    t += dt; stT += dt;
    if (PauseStep(st != Summary)) return;
    Vector2 m = In::Mouse();
    switch (st) {
      case Intro: if (stT > 0.3f && (Enter() || In::Click())) { In::EatClick(); StartTrial(); } break;
      case PReady: if (stT > 1.0f || In::Cmd("next")) Go(PRun); break;
      case PRun: {
        int s = (int)(stT / 0.85f);
        if (s != slot && s < 4) { slot = s; int d; do { d = RandInt(1, 4); } while (d == curDigit); curDigit = d; digitDone = false; digitTotal++; }
        for (int k = 1; k <= 4; k++) if (In::Pressed(KEY_ZERO + k) || In::Pressed(KEY_KP_0 + k)) { if (k == curDigit && !digitDone) { digitHits++; digitDone = true; Audio::Play(Sfx::Tick, 1.3f, 0.4f); } }
        if (stT >= 3.4f || In::Cmd("next")) { BuildOpts(); Go(PAsk); }
        break;
      }
      case PAsk:
        if (picked < 0) {
          int p = -1;
          for (int i = 0; i < 5; i++) if (In::Pressed(KEY_ONE + i) || In::Pressed(KEY_KP_1 + i) || (In::Click() && CheckCollisionPointRec(m, OptRect(i)))) p = i;
          if (In::Cmd("next")) p = trials[ti].far ? 4 : (int)(std::find(opts.begin(), opts.end(), trials[ti].word) - opts.begin());
          if (p >= 0 && stT > 0.15f) {
            picked = p; pickT = 0; bool ok = p < 4 && opts[p] == trials[ti].word;
            if (ok) { if (trials[ti].far) farRight++; else nearRight++; Audio::Play(Sfx::Correct, 1.1f, 0.6f); } else Audio::Play(Sfx::Wrong, 1.1f, 0.5f);
          }
        } else { pickT += dt; if (pickT > 0.9f) { ti++; if (ti >= (int)trials.size()) Go(PRes); else StartTrial(); } }
        break;
      case PRes: if (stT > 0.3f && (Enter() || In::Click())) { In::EatClick(); Go(Ill); } break;
      case Ill:
        for (int i = 0; i < 3; i++) if (In::Pressed(KEY_ONE + i) || (In::Click() && CheckCollisionPointRec(m, Rectangle{250 + i * 270.0f, 560, 250, 54}))) { illPick = i; Go(IllReveal); Audio::Play(illPick == 2 ? Sfx::Correct : Sfx::Pop); }
        if (In::Cmd("next")) { illPick = 0; Go(IllReveal); }
        break;
      case IllReveal: if (stT > 2.4f && (Enter() || In::Click())) { In::EatClick(); Go(GAsk); } break;
      case GAsk:
        for (int i = 0; i < 6; i++) if (In::Pressed(KEY_ONE + i) || In::Pressed(KEY_KP_1 + i) || (In::Click() && CheckCollisionPointRec(m, LawRect(i)))) {
          gPick = i; if (i == order[gi]) { gRight++; Audio::Play(Sfx::Correct); } else { Audio::Play(Sfx::Wrong); Fx::Shake(4); } Go(GFeedback);
        }
        if (In::Cmd("next")) { gPick = order[gi]; gRight++; Go(GFeedback); }
        break;
      case GFeedback:
        if (stT > 0.3f && (Enter() || In::Click())) { In::EatClick(); gi++; if (gi >= 6) { gi = 5; MiniFinish("perception", Score(), 150); Audio::Play(Sfx::Win, 1.1f, 0.7f); Go(Summary); } else Go(GAsk); }
        break;
      default:
        if (In::Pressed(KEY_R)) { App::Replace(new PerceptionScene(onDone)); return; }
        if (stT > 0.4f && (Enter() || In::Back())) Leave(Score());
    }
  }
  void DrawField() {
    Text("Verification digit", 520, 282, 14, Pal::Dim);
    Rectangle f{520, 304, 240, 76}; DrawRectangleRec(f, RAYWHITE); DrawRectangleLinesEx(f, 3, Pal::Gold);
    if (st == PRun) TextC(Fmt("%d", curDigit), 640, 314, 60, digitDone ? Color{30, 140, 70, 255} : Pal::Ink);
  }
  void DrawFigure(int law, Rectangle r) {
    DrawRectangleRounded(r, 0.04f, 6, Color{14, 20, 26, 255}); DrawRectangleRoundedLinesEx(r, 0.04f, 6, 2, Pal::Line);
    float cx = r.x + r.width / 2, cy = r.y + r.height / 2;
    if (law == 0) { for (int row = 0; row < 4; row++) for (int c = 0; c < 12; c++) DrawCircle((int)(cx - 165 + c * 30), (int)(cy - 96 + row * 64), 9, Pal::Blue); }
    else if (law == 1) { for (int row = 0; row < 5; row++) for (int c = 0; c < 8; c++) { float x = cx - 168 + c * 48, y = cy - 96 + row * 48; if (c % 2) DrawRectangle((int)x - 10, (int)y - 10, 20, 20, Pal::Gold); else DrawCircle((int)x, (int)y, 11, Pal::Blue); } }
    else if (law == 2) {
      Vector2 prev{0, 0};
      for (int i = 0; i <= 60; i++) { float u = i / 60.0f; Vector2 p{r.x + 60 + u * (r.width - 120), cy + sinf(u * 6.283f) * 90}; if (i) DrawLineEx(prev, p, 5, Pal::Blue); prev = p; }
      DrawLineEx(Vector2{r.x + 60, cy + 110}, Vector2{r.x + r.width - 60, cy - 110}, 5, Pal::Blue);
    } else if (law == 3) {
      for (int i = 0; i < 8; i++) DrawRing(Vector2{cx - 130, cy}, 74, 82, i * 45.0f + 6, i * 45.0f + 34, 12, Pal::Blue);
      DrawRectangleLinesEx(Rectangle{cx + 50, cy - 76, 152, 152}, 8, Pal::Gold); DrawRectangle((int)cx + 100, (int)cy - 100, 52, 200, Color{96, 108, 120, 255});
    } else if (law == 4) {
      const char* b[6] = {"[", "]", "{", "}", "[", "]"}; for (int i = 0; i < 6; i++) TextC(b[i], cx - 200 + i * 80.0f, cy - 50, 100, Pal::Blue);
    } else {
      Rectangle page{cx - 220, cy - 40, 440, 150}; DrawRectangleRec(page, RAYWHITE);
      for (int i = 0; i < 4; i++) { Rectangle tab{cx - 220 + i * 110.0f, cy - 90, 104, 50}; DrawRectangleRounded(tab, 0.3f, 4, i == 1 ? RAYWHITE : Color{130, 138, 144, 255}); if (i == 1) DrawRectangle((int)tab.x, (int)tab.y + 30, (int)tab.width, 24, RAYWHITE); TextC(Fmt("Tab %d", i + 1), tab.x + 52, tab.y + 14, 16, i == 1 ? Pal::Ink : Color{60, 66, 70, 255}); }
      for (int i = 0; i < 4; i++) DrawRectangle((int)cx - 190, (int)cy - 10 + i * 28, 300 - i * 40, 10, Color{200, 204, 208, 255});
    }
  }
  void Draw() override {
    ClearBackground(Pal::Bg); DrawRectangleGradientV(0, 0, VW, VH, Color{14, 12, 26, 255}, Color{8, 14, 12, 255});
    const char* part = st <= PRes ? "1 of 3: the edge of your vision" : (st <= IllReveal ? "2 of 3: the eye compares" : (st <= GFeedback ? "3 of 3: Gestalt" : ""));
    DrawHeader("PERCEPTION LAB", st >= PReady && st <= PAsk ? Fmt("%s    trial %d / %d", part, ti + 1, (int)trials.size()) : std::string(part));
    switch (st) {
      case Intro:
        Panel(Rectangle{170, 100, 940, 520}, Pal::Panel, Pal::Green, 0.04f);
        TextC("HOW MUCH DO YOU ACTUALLY SEE?", VW / 2.0f, 126, 30, Pal::Green);
        TextBox("You are filling in a form. A digit keeps changing inside the box in the middle of the screen: press that digit (1-4) each time it changes. Keep your eyes on the box.", Rectangle{220, 190, 840, 200}, 20, Pal::Text, true);
        TextBox("At some point a small red message will flash for a quarter of a second. Sometimes it is right under the box. Sometimes it is in a corner of the screen. Afterwards you say which message it was.", Rectangle{220, 300, 840, 200}, 20, Pal::Text, true);
        TextC("Don't hunt for the message. Do the digit task, like a real user would.", VW / 2.0f, 450, 16, Pal::Gold);
        Blink("ENTER to start", 560, t); break;
      case PReady: DrawField(); TextC("eyes on the box...", 640, 220, 20, Pal::Dim); break;
      case PRun: {
        DrawField(); const PT& p = trials[ti];
        if (stT >= p.flashAt && stT < p.flashAt + 0.25f) { Vector2 fp = FlashPos(p); TextC(kFlashWords[p.word], fp.x, fp.y, 16, Pal::Red); }
        TextC("press the digit you see (1-4)", 640, 220, 16, Pal::Dim); break;
      }
      case PAsk: {
        TextC("Which message flashed?", VW / 2.0f, 180, 30, Pal::Gold);
        for (int i = 0; i < 5; i++) {
          Rectangle r = OptRect(i); bool isAns = i < 4 && opts[i] == trials[ti].word; Color fill = Pal::Panel, border = Hover(r) && picked < 0 ? Pal::Gold : Pal::Line;
          if (picked >= 0) { if (isAns) { fill = Color{22, 78, 44, 255}; border = Pal::Green; } else if (i == picked) { fill = Color{96, 30, 34, 255}; border = Pal::Red; } }
          DrawRectangleRounded(r, 0.2f, 6, fill); DrawRectangleRoundedLinesEx(r, 0.2f, 6, 2, border);
          Text(Fmt("%d", i + 1), r.x + 16, r.y + 15, 20, Pal::Gold); Text(i < 4 ? kFlashWords[opts[i]] : "I didn't see a message", r.x + 52, r.y + 15, 20, Pal::Text);
        }
        if (picked >= 0) TextC(trials[ti].far ? "It flashed in a CORNER of the screen." : "It flashed right UNDER the box.", VW / 2.0f, 560, 20, trials[ti].far ? Pal::Red : Pal::Green);
        break;
      }
      case PRes:
        Panel(Rectangle{190, 110, 900, 500}, Pal::Panel, Pal::Green, 0.04f);
        TextC("THE SAME MESSAGE, TWO PLACES", VW / 2.0f, 134, 30, Pal::Green);
        CompareBars(220, "In a corner of the screen", farRight, "Right under the field", nearRight, 4);
        TextBox("Only about 1% of the visual field (the fovea) is sharp. The periphery is low resolution and mainly picks up motion. This is Maria and her postal code: an error shown far from the field may never be seen. Put the error message next to the field, where the user is looking.", Rectangle{250, 330, 780, 200}, 20, Pal::Text, true);
        TextC(Fmt("(digit task: %d of %d caught)", digitHits, digitTotal), VW / 2.0f, 520, 14, Pal::Dim); Blink("ENTER", 560, t); break;
      case Ill: case IllReveal: {
        float k = st == IllReveal ? Clamp01(stT / 2.0f) : 0; unsigned char l = (unsigned char)(30 + 98 * k), rr = (unsigned char)(226 - 98 * k);
        DrawRectangle(140, 120, 500, 400, Color{l, l, l, 255}); DrawRectangle(640, 120, 500, 400, Color{rr, rr, rr, 255});
        DrawRectangle(330, 260, 120, 120, Color{128, 128, 128, 255}); DrawRectangle(830, 260, 120, 120, Color{128, 128, 128, 255});
        if (st == Ill) {
          TextC("Which small square is LIGHTER?", VW / 2.0f, 84, 20, Pal::Gold);
          const char* o[3] = {"1  The left one", "2  The right one", "3  They are identical"};
          for (int i = 0; i < 3; i++) { Rectangle b{250 + i * 270.0f, 560, 250, 54}; DrawRectangleRounded(b, 0.25f, 6, Hover(b) ? Pal::PanelHi : Pal::Panel); DrawRectangleRoundedLinesEx(b, 0.25f, 6, 2, Hover(b) ? Pal::Gold : Pal::Line); TextC(o[i], b.x + 125, b.y + 17, 20, Pal::Text); }
        } else {
          TextC(illPick == 2 ? "Right: they are identical." : "They are identical. Watch the backgrounds meet.", VW / 2.0f, 84, 20, illPick == 2 ? Pal::Green : Pal::Gold);
          TextBox("The eye is not a camera. It compares instead of measuring: we are sensitive to differences (edges, contrast), not absolute brightness or colour. Comparisons depend on proximity, size and contrast, which is why misleading charts work.", Rectangle{190, 540, 900, 120}, 16, Pal::Text, true);
          if (stT > 2.4f) Blink("ENTER", 650, t);
        }
        break;
      }
      case GAsk: case GFeedback: {
        int law = order[gi];
        TextC(Fmt("Figure %d of 6:  which Gestalt law makes you see it this way?", gi + 1), VW / 2.0f, 74, 20, Pal::Gold);
        DrawFigure(law, Rectangle{340, 110, 600, 300});
        if (st == GAsk) {
          for (int i = 0; i < 6; i++) { Rectangle b = LawRect(i); DrawRectangleRounded(b, 0.25f, 6, Hover(b) ? Pal::PanelHi : Pal::Panel); DrawRectangleRoundedLinesEx(b, 0.25f, 6, 2, Hover(b) ? Pal::Gold : Pal::Line); Text(Fmt("%d", i + 1), b.x + 14, b.y + 16, 20, Pal::Gold); Text(kLawNames[i], b.x + 46, b.y + 16, 20, Pal::Text); }
        } else {
          bool ok = gPick == law; Rectangle e{130, 440, 1020, 190}; Panel(e, ok ? Color{14, 40, 26, 250} : Color{44, 18, 20, 250}, ok ? Pal::Green : Pal::Red, 0.06f);
          Text(ok ? Fmt("CORRECT:  %s", kLawNames[law]) : Fmt("NOT QUITE (you said %s).  It is:  %s", kLawNames[gPick], kLawNames[law]), e.x + 20, e.y + 14, 20, ok ? Pal::Green : Pal::Red);
          TextBox(kLawWhy[law], Rectangle{e.x + 20, e.y + 52, e.width - 40, 120}, 20, Pal::Text); TextR("ENTER >", e.x + e.width - 16, e.y + e.height - 30, 16, Pal::Gold);
        }
        break;
      }
      default:
        Panel(Rectangle{150, 90, 980, 560}, Pal::Panel, Pal::Green, 0.04f);
        TextC("WHAT YOUR EYES JUST DID", VW / 2.0f, 112, 30, Pal::Green);
        Text(Fmt("Corner messages read: %d / 4     Next-to-field messages read: %d / 4     Gestalt: %d / 6", farRight, nearRight, gRight), 200, 162, 16, Pal::Gold);
        DrawFacts("perception_takeaways", 200, 204, 880, 16);
        TextC(Fmt("Score %d        ENTER: done        R: run it again", (int)Score()), VW / 2.0f, 606, 20, Pal::Gold);
    }
    if (st != Summary) KeyHint("ESC to pause");
    pause.Draw();
  }
};

}  // namespace

Scene* MakeMemoryLab(std::function<void(float)> cb) { return new MemoryScene(std::move(cb)); }
Scene* MakePerceptionLab(std::function<void(float)> cb) { return new PerceptionScene(std::move(cb)); }
