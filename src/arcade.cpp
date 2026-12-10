// arcade.cpp - (stub for the first build; replaced below)
#include "game.h"
#include "minigames.h"
namespace {
struct Missing : Scene {
  std::string id; std::function<void(float)> onDone;
  Missing(std::string i, std::function<void(float)> cb) : id(std::move(i)), onDone(std::move(cb)) {}
  void Update(float) override { if (In::Accept() || In::Back()) { if (onDone) onDone(-1); App::Pop(); } }
  void Draw() override { ClearBackground(Pal::Bg); TextC("Mini-game '" + id + "' is not available.", VW / 2.0f, 320, 30, Pal::Text); KeyHint("ENTER to go back"); }
};
}
Scene* MakeMissingMini(const std::string& id, std::function<void(float)> onDone) { return new Missing(id, std::move(onDone)); }
Scene* MakeFitts(std::function<void(float)> cb) { return new Missing("fitts", std::move(cb)); }
Scene* MakeHick(std::function<void(float)> cb) { return new Missing("hick", std::move(cb)); }
Scene* MakeDeadline(std::function<void(float)> cb) { return new Missing("deadline", std::move(cb)); }
Scene* MakeBugHunt(std::function<void(float)> cb) { return new Missing("bughunt", std::move(cb)); }
Scene* MakeCram() { return new Missing("cram", nullptr); }
Scene* MakeBacklog() { return new Missing("backlog", nullptr); }
Scene* MakeArcade() { return new Missing("arcade", nullptr); }
