// engine.h - window, input, text, UI widgets, effects, audio, scene stack.
#pragma once
#include "raylib.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <string>
#include <vector>

constexpr int VW = 1280;   // virtual canvas size; everything is drawn in these units
constexpr int VH = 720;

// ---- Palette -------------------------------------------------------------
namespace Pal {
const Color Bg{9, 16, 14, 255};
const Color Panel{18, 30, 27, 255};
const Color PanelHi{28, 46, 40, 255};
const Color Line{52, 86, 72, 255};
const Color Green{96, 226, 122, 255};
const Color GreenDim{44, 120, 70, 255};
const Color Text{226, 240, 232, 255};
const Color Dim{138, 164, 150, 255};
const Color Gold{255, 205, 70, 255};
const Color Red{240, 84, 84, 255};
const Color Blue{96, 170, 255, 255};
const Color Purple{176, 120, 255, 255};
const Color Sticky{255, 232, 110, 255};
const Color Ink{24, 28, 26, 255};
}

Color Fade2(Color c, float a);            // alpha 0..1
Color Mix(Color a, Color b, float t);
float Clamp01(float v);
float EaseOut(float t);
float Rand01();
int RandInt(int lo, int hi);              // inclusive
void SeedRng(unsigned s);
template <class T> void Shuffle(std::vector<T>& v) {
  for (int i = (int)v.size() - 1; i > 0; --i) { int j = RandInt(0, i); std::swap(v[i], v[j]); }
}

// ---- Input (wraps raylib so scripted test runs can drive the game) --------
namespace In {
bool Pressed(int key);
bool Down(int key);
Vector2 Mouse();          // in canvas units
bool Click();             // left button pressed this frame
bool MouseDown();
bool MouseReleased();
float Wheel();
int PopChar();            // next typed character, 0 if none
bool Accept();            // Enter or Space
bool Back();              // Escape
bool Cmd(const char* name);   // scripted test hook, false in normal play
bool AnyKeyRepeat(int key);   // pressed, or auto-repeat while held
void Capture(bool on);    // relative-mouse mode (Fitts range)
Vector2 Delta();          // mouse movement this frame, canvas units
bool Moved();             // mouse moved or clicked this frame (so hover should take over from the keyboard)
bool Scripted();
void EatClick();        // stop the current click reaching later widgets this frame
void EatKeys();
}

// ---- Text ------------------------------------------------------------------
float TextW(const std::string& s, float size);
void Text(const std::string& s, float x, float y, float size, Color c);
void TextC(const std::string& s, float cx, float y, float size, Color c);
void TextR(const std::string& s, float rx, float y, float size, Color c);
std::vector<std::string> Wrap(const std::string& s, float maxW, float size);
float TextBox(const std::string& s, Rectangle r, float size, Color c, bool center = false, int maxChars = -1);
float TextBoxH(const std::string& s, float w, float size);
std::string Fmt(const char* fmt, ...);
std::string Ascii(const std::string& utf8);   // map smart punctuation to ASCII

// ---- UI --------------------------------------------------------------------
void Panel(Rectangle r, Color fill = Pal::Panel, Color border = Pal::Line, float round = 0.08f);
bool Hover(Rectangle r);
bool Button(Rectangle r, const std::string& label, float size = 20, Color accent = Pal::Green, bool enabled = true, int hotkey = 0);
void Bar(Rectangle r, float frac, Color fill, Color back = Color{0, 0, 0, 120});
void Stars(float cx, float y, int n, float size = 14);
void StarShape(float cx, float cy, float r, Color c);
void KeyHint(const std::string& s);       // bottom-centre helper line
void ScissorOn(Rectangle r);
void ScissorOff();

// ---- Effects ---------------------------------------------------------------
namespace Fx {
void Shake(float amount);
void Flash(Color c, float secs = 0.25f);
void Burst(Vector2 p, Color c, int n = 18, float speed = 260);
void FloatText(const std::string& s, Vector2 p, Color c, float size = 30);
void Toast(const std::string& who, const std::string& text);   // Jensen pops up, non-blocking
void Update(float dt);
void Draw();          // particles + floating text
void DrawOverlay();   // flash + toast
Vector2 Offset();
void Clear();
}

// ---- Audio (all synthesized at startup) -------------------------------------
enum class Sfx { Blip, Select, Back, Correct, Wrong, Hit, BigHit, Hurt, Win, Lose, Talk, Pop, Fanfare, Tick, Whoosh, Star, Drop, COUNT };
namespace Audio {
void Init();
void Shutdown();
void Play(Sfx s, float pitch = 1.0f, float vol = 1.0f);
void Update();
void Apply();   // re-read volume / hum settings from the save
}

// ---- Scenes ------------------------------------------------------------------
struct Scene {
  virtual ~Scene() = default;
  virtual void Update(float dt) = 0;
  virtual void Draw() = 0;
  virtual void OnResume() {}
  virtual bool WantsCursorHidden() { return false; }
};
namespace App {
int Run(int argc, char** argv, std::function<Scene*()> first);
void Push(Scene* s);
void Pop();
void Replace(Scene* s);
void PopTo(int depth);     // pop until stack size == depth
int Depth();
void Quit();
double Time();
float Scale();
}
