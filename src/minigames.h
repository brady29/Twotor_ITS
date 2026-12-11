// minigames.h - shared bits for the mini-games (sorting conveyor in minigames.cpp, labs in labs*.cpp).
#pragma once
#include "game.h"
#include <functional>
#include <string>
Scene* MakeFitts(std::function<void(float)> onDone);
Scene* MakeHick(std::function<void(float)> onDone);
Scene* MakeDeadline(std::function<void(float)> onDone);
Scene* MakeBugHunt(std::function<void(float)> onDone);
Scene* MakeMemoryLab(std::function<void(float)> onDone);
Scene* MakePerceptionLab(std::function<void(float)> onDone);
Scene* MakeContrastLab(std::function<void(float)> onDone);
Scene* MakeSlipTest(std::function<void(float)> onDone);
Scene* MakeDarkHunt(std::function<void(float)> onDone);
Scene* MakeMissingMini(const std::string& id, std::function<void(float)> onDone);
void MiniFinish(const std::string& id, float score, long xpGain);   // records best score + XP
float DrawFacts(const char* key, float x, float y, float w, float size);   // bullet list from minigames.json "texts"; returns next y

// Base for lab scenes: pause menu + leaving with a score.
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
