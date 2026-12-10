// art.h - every sprite in the game is drawn here from raylib primitives.
#pragma once
#include "raylib.h"
#include <string>
#include <vector>

struct Look { Color skin, hair, top, pants; int hairStyle; unsigned extras; };
enum : unsigned { X_GLASSES = 1, X_JACKET = 2, X_CAP = 4, X_CLIPBOARD = 8, X_STICKIES = 16, X_BEANIE = 32, X_HEADSET = 64,
                  X_LABCOAT = 128, X_MOUSTACHE = 256, X_LANYARD = 512, X_PAPERS = 1024, X_HEADBAND = 2048, X_KEYBOARD = 4096, X_TIRED = 8192 };
const Look& LookFor(const std::string& id);
void Tri(Vector2 a, Vector2 b, Vector2 c, Color col);   // winding-safe triangle
void DrawPerson(const Look& L, float x, float feetY, float s, int facing, float walkT, float t, bool talking);
void DrawPortrait(const std::string& look, Rectangle frame, float t, bool talking);
void DrawBoss(const std::string& style, float cx, float cy, float s, float t, float hurt, float hp, float attack);

enum class PropType { Desk, Rack, Plant, Table, Couch, Kiosk, Turnstile, Coffee, JacketStand, Crate, Bench, Podium, Cooler, Board, Screen, Cabinet };
struct Prop { PropType type; float x, y; };     // (x, y) = centre of the base; y is also the draw-order key
std::vector<Prop> RoomProps(const std::string& room);
Rectangle PropBox(const Prop& p);               // collision footprint
void DrawProp(const Prop& p, float t, bool highlight = false);
void DrawRoom(const std::string& room, float t, bool doorOpen);
void DrawBattleBg(const std::string& room, int level, float t);
void DrawCampus(float t);
void DrawBuilding(float cx, float baseY, float w, float h, Color glass, float t, int seed);
void DrawGlow(float x, float y, float r, Color c);
