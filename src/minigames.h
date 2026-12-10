// minigames.h - the non-sorting mini-games (see arcade.cpp).
#pragma once
#include "engine.h"
#include <functional>
#include <string>
Scene* MakeFitts(std::function<void(float)> onDone);
Scene* MakeHick(std::function<void(float)> onDone);
Scene* MakeDeadline(std::function<void(float)> onDone);
Scene* MakeBugHunt(std::function<void(float)> onDone);
Scene* MakeMissingMini(const std::string& id, std::function<void(float)> onDone);
void MiniFinish(const std::string& id, float score, long xpGain);   // records best score + XP
