// game.h - scene factories and shared game-level helpers.
#pragma once
#include "engine.h"
#include "data.h"
#include "art.h"
#include <functional>
#include <string>
#include <vector>

struct BattleResult {
  bool finished = false, won = false;
  int correct = 0, wrong = 0, heartsLeft = 0, score = 0, bestStreak = 0; long xp = 0;
};
enum class BattleMode { Boss, Overtime, Backlog, Exam };

Scene* MakeTitle();
Scene* MakeMap();
Scene* MakeSettings();
Scene* MakeError(const std::string& msg);
Scene* MakeLevel(int levelId);
Scene* MakeBattle(BattleMode mode, int level, std::function<void(const BattleResult&)> onDone);
Scene* MakeMini(const std::string& id, std::function<void(float)> onDone);   // score 0..100, <0 if quit
Scene* MakeCram();
Scene* MakeBacklog();
Scene* MakeArcade();

// Dialogue box used by cutscenes and NPC chats.
struct Dialogue {
  std::vector<Line> lines; std::string fallbackName; int idx = 0; float chars = 0; bool active = false; float t = 0;
  void Start(const std::vector<Line>& ls, const std::string& name = "");
  bool Update(float dt);      // true on the frame the dialogue finishes
  void Draw() const;
};
std::string DisplayName(const std::string& look);

// Tiny pause menu shared by scenes. Returns index of the chosen entry or -1.
struct PauseMenu {
  bool open = false; int sel = 0; std::string title; std::vector<std::string> items;
  void Open(const std::string& t, const std::vector<std::string>& its) { open = true; sel = 0; title = t; items = its; }
  int Update();   // -1 nothing, -2 closed with Esc
  void Draw() const;
};
void DrawHeader(const std::string& title, const std::string& right = "");

// Recommended background music while you study (opened in the browser on request).
constexpr const char* kSoundtrackUrl = "https://open.spotify.com/playlist/37i9dQZF1DX1SBMQfWoBV6";
void OpenSoundtrack();
