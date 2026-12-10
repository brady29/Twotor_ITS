// art.cpp - procedural art. No image files anywhere: it's all rectangles,
// circles and triangles drawn every frame.
#include "art.h"
#include "rlgl.h"
#include "engine.h"
#include <cmath>
#include <map>

void Tri(Vector2 a, Vector2 b, Vector2 c, Color col) {
  float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
  if (cross > 0) DrawTriangle(a, c, b, col); else DrawTriangle(a, b, c, col);
}
void DrawGlow(float x, float y, float r, Color c) {
  DrawCircleGradient((int)x, (int)y, r, Fade2(c, 0.35f), Fade2(c, 0.0f));
}
static void RR(float x, float y, float w, float h, float round, Color c) { DrawRectangleRounded(Rectangle{x, y, w, h}, round, 6, c); }
static void R(float x, float y, float w, float h, Color c) { DrawRectangleRec(Rectangle{x, y, w, h}, c); }

// ============================================================================
// People
// ============================================================================
const Look& LookFor(const std::string& id) {
  static const Color skinA{238, 205, 175, 255}, skinB{198, 150, 112, 255}, skinC{140, 98, 72, 255}, skinD{250, 222, 196, 255};
  static const std::map<std::string, Look> looks = {
      {"jensen", {skinA, Color{214, 216, 222, 255}, Color{26, 26, 30, 255}, Color{22, 22, 26, 255}, 1, X_GLASSES | X_JACKET}},
      {"intern", {skinB, Color{70, 46, 34, 255}, Color{70, 190, 110, 255}, Color{52, 60, 86, 255}, 0, X_LANYARD}},
      {"gail", {skinC, Color{30, 26, 26, 255}, Color{40, 58, 110, 255}, Color{28, 36, 60, 255}, 0, X_CAP}},
      {"norm", {skinD, Color{190, 190, 186, 255}, Color{196, 120, 52, 255}, Color{70, 82, 110, 255}, 5, X_MOUSTACHE}},
      {"sev", {skinB, Color{24, 22, 28, 255}, Color{196, 62, 62, 255}, Color{40, 40, 48, 255}, 0, X_GLASSES | X_CLIPBOARD}},
      {"wren", {skinD, Color{120, 78, 60, 255}, Color{150, 110, 190, 255}, Color{60, 60, 74, 255}, 6, X_LABCOAT | X_STICKIES | X_TIRED}},
      {"dex", {skinA, Color{40, 34, 40, 255}, Color{108, 84, 160, 255}, Color{34, 34, 40, 255}, 0, X_BEANIE | X_TIRED}},
      {"mira", {skinC, Color{52, 30, 24, 255}, Color{40, 150, 150, 255}, Color{36, 50, 56, 255}, 7, X_HEADSET}},
      {"pip", {skinA, Color{214, 120, 50, 255}, Color{240, 150, 60, 255}, Color{60, 70, 96, 255}, 6, X_LANYARD}},
      {"paige", {skinB, Color{36, 30, 40, 255}, Color{90, 140, 220, 255}, Color{44, 50, 70, 255}, 3, X_PAPERS}},
      {"iris", {skinD, Color{70, 200, 220, 255}, Color{60, 90, 120, 255}, Color{40, 46, 60, 255}, 2, X_LABCOAT | X_GLASSES}},
      {"cache", {skinA, Color{230, 200, 70, 255}, Color{220, 190, 60, 255}, Color{70, 64, 50, 255}, 4, 0}},
      {"hix", {skinC, Color{30, 30, 40, 255}, Color{70, 130, 230, 255}, Color{36, 40, 60, 255}, 4, X_HEADBAND}},
      {"fitz", {skinC, Color{30, 30, 40, 255}, Color{230, 96, 70, 255}, Color{36, 40, 60, 255}, 4, X_HEADBAND}},
      {"agent", {skinB, Color{30, 28, 30, 255}, Color{34, 38, 54, 255}, Color{28, 30, 42, 255}, 0, X_GLASSES | X_HEADSET}},
      {"tab", {skinB, Color{90, 40, 60, 255}, Color{40, 160, 140, 255}, Color{40, 44, 60, 255}, 2, X_KEYBOARD}},
  };
  auto it = looks.find(id);
  return it != looks.end() ? it->second : looks.at("intern");
}

void DrawPerson(const Look& L, float x, float feetY, float s, int facing, float walkT, float t, bool talking) {
  bool walking = walkT > 0.001f;
  float sw = walking ? sinf(walkT * 12) : 0;
  float bob = walking ? fabsf(sw) * 1.5f * s : sinf(t * 2.2f) * 0.6f * s;
  DrawEllipse((int)x, (int)feetY, 15 * s, 5 * s, Color{0, 0, 0, 80});
  // legs
  float l1 = walking ? std::max(0.0f, sw) * 4 * s : 0, l2 = walking ? std::max(0.0f, -sw) * 4 * s : 0;
  R(x - 9 * s, feetY - 13 * s - l1, 7 * s, 13 * s, L.pants); R(x + 2 * s, feetY - 13 * s - l2, 7 * s, 13 * s, L.pants);
  R(x - 10 * s, feetY - 3 * s - l1, 9 * s, 3 * s, Color{20, 20, 24, 255}); R(x + 1 * s, feetY - 3 * s - l2, 9 * s, 3 * s, Color{20, 20, 24, 255});
  float by = feetY - 36 * s - bob;   // top of torso
  bool coat = (L.extras & X_LABCOAT) != 0, jacket = (L.extras & X_JACKET) != 0;
  Color body = coat ? Color{236, 238, 240, 255} : L.top;
  // arms
  float a1 = walking ? sw * 3 * s : 0;
  RR(x - 18 * s, by + 3 * s + a1, 6 * s, 17 * s, 0.6f, body); RR(x + 12 * s, by + 3 * s - a1, 6 * s, 17 * s, 0.6f, body);
  DrawCircle((int)(x - 15 * s), (int)(by + 21 * s + a1), 3 * s, L.skin); DrawCircle((int)(x + 15 * s), (int)(by + 21 * s - a1), 3 * s, L.skin);
  // torso
  RR(x - 13 * s, by, 26 * s, 25 * s, 0.35f, body);
  if (coat) { Tri(Vector2{x - 5 * s, by}, Vector2{x + 5 * s, by}, Vector2{x, by + 10 * s}, L.top); DrawLineEx(Vector2{x, by + 10 * s}, Vector2{x, by + 25 * s}, 1.2f * s, Color{180, 184, 190, 255}); }
  if (jacket) {
    Color hi{58, 58, 66, 255};
    Tri(Vector2{x - 9 * s, by}, Vector2{x - 1 * s, by + 13 * s}, Vector2{x - 12 * s, by + 10 * s}, hi);
    Tri(Vector2{x + 9 * s, by}, Vector2{x + 1 * s, by + 13 * s}, Vector2{x + 12 * s, by + 10 * s}, hi);
    Tri(Vector2{x - 4 * s, by}, Vector2{x + 4 * s, by}, Vector2{x, by + 9 * s}, Color{70, 70, 76, 255});
    DrawLineEx(Vector2{x, by + 11 * s}, Vector2{x, by + 25 * s}, 1.5f * s, Color{170, 170, 180, 255});
    DrawLineEx(Vector2{x - 13 * s, by + 2 * s}, Vector2{x - 6 * s, by + 1 * s}, 1.5f * s, Color{90, 90, 100, 255});
    R(x + 5 * s, by + 14 * s, 5 * s, 1.5f * s, Color{120, 120, 130, 255});
  }
  if (L.extras & X_LANYARD) { DrawLineEx(Vector2{x - 5 * s, by}, Vector2{x, by + 12 * s}, 1.2f * s, Color{30, 30, 40, 255}); DrawLineEx(Vector2{x + 5 * s, by}, Vector2{x, by + 12 * s}, 1.2f * s, Color{30, 30, 40, 255}); R(x - 3 * s, by + 12 * s, 6 * s, 7 * s, RAYWHITE); R(x - 2 * s, by + 13 * s, 4 * s, 2 * s, Pal::Green); }
  if (L.extras & X_STICKIES) { R(x - 11 * s, by + 5 * s, 6 * s, 6 * s, Pal::Sticky); R(x + 4 * s, by + 12 * s, 6 * s, 6 * s, Color{255, 150, 190, 255}); R(x - 4 * s, by + 16 * s, 6 * s, 6 * s, Color{150, 230, 160, 255}); }
  if (L.extras & X_CLIPBOARD) { R(x + 9 * s, by + 10 * s, 11 * s, 14 * s, Color{150, 110, 70, 255}); R(x + 10.5f * s, by + 12 * s, 8 * s, 11 * s, RAYWHITE); R(x + 12 * s, by + 9 * s, 5 * s, 2.5f * s, Color{170, 170, 180, 255}); }
  if (L.extras & X_PAPERS) { DrawRectanglePro(Rectangle{x - 12 * s, by + 18 * s, 11 * s, 14 * s}, Vector2{5 * s, 7 * s}, -12, RAYWHITE); DrawRectanglePro(Rectangle{x - 10 * s, by + 17 * s, 11 * s, 14 * s}, Vector2{5 * s, 7 * s}, 6, Color{225, 232, 240, 255}); }
  if (L.extras & X_KEYBOARD) { RR(x - 13 * s, by + 15 * s, 26 * s, 8 * s, 0.3f, Color{40, 44, 52, 255}); for (int i = 0; i < 6; i++) R(x - 11 * s + i * 4 * s, by + 17 * s, 3 * s, 2 * s, Color{200, 210, 220, 255}); for (int i = 0; i < 6; i++) R(x - 11 * s + i * 4 * s, by + 20 * s, 3 * s, 2 * s, Color{150, 160, 170, 255}); }
  // head
  float hx = x + facing * 1.0f * s, hy = by - 9 * s;
  R(x - 3 * s, by - 3 * s, 6 * s, 5 * s, Mix(L.skin, BLACK, 0.12f));
  DrawCircle((int)hx, (int)hy, 12.5f * s, L.skin);
  Vector2 hc{hx, hy};
  switch (L.hairStyle) {
    case 0: DrawCircleSector(hc, 13.2f * s, 180, 360, 16, L.hair); break;
    case 1: DrawCircleSector(hc, 13.6f * s, 170, 370, 16, L.hair); DrawCircleSector(Vector2{hx + 3 * s, hy - 3 * s}, 11 * s, 200, 350, 12, Mix(L.hair, WHITE, 0.3f)); break;
    case 2: DrawCircleSector(hc, 13.5f * s, 180, 360, 16, L.hair); R(hx - 13.5f * s, hy, 4.5f * s, 15 * s, L.hair); R(hx + 9 * s, hy, 4.5f * s, 15 * s, L.hair); break;
    case 3: DrawCircleSector(hc, 13.2f * s, 180, 360, 16, L.hair); DrawCircle((int)hx, (int)(hy - 14 * s), 5.5f * s, L.hair); break;
    case 4: DrawCircleSector(hc, 12.8f * s, 180, 360, 16, L.hair); for (int i = -2; i <= 2; i++) Tri(Vector2{hx + i * 5 * s - 3.5f * s, hy - 9 * s}, Vector2{hx + i * 5 * s + 3.5f * s, hy - 9 * s}, Vector2{hx + i * 5.5f * s, hy - 19 * s}, L.hair); break;
    case 5: DrawCircleSector(hc, 13.2f * s, 150, 215, 8, L.hair); DrawCircleSector(hc, 13.2f * s, 325, 390, 8, L.hair); break;
    case 6: for (int i = 0; i < 7; i++) { float a = PI + i * PI / 6; DrawCircle((int)(hx + cosf(a) * 11 * s), (int)(hy + sinf(a) * 10 * s - 1 * s), 5 * s, L.hair); } DrawCircle((int)hx, (int)(hy - 8 * s), 7 * s, L.hair); break;
    case 7: DrawCircleSector(hc, 13.2f * s, 180, 360, 16, L.hair); DrawCircle((int)(hx - facing * 13 * s - (facing == 0 ? 13 * s : 0)), (int)(hy + 2 * s), 5 * s, L.hair); break;
  }
  if (L.extras & X_CAP) { DrawCircleSector(hc, 13.6f * s, 180, 360, 16, Color{30, 44, 90, 255}); RR(hx - 14 * s + facing * 3 * s, hy - 3 * s, 28 * s, 4 * s, 0.5f, Color{20, 30, 64, 255}); R(hx - 3 * s, hy - 10 * s, 6 * s, 4 * s, Pal::Gold); }
  if (L.extras & X_BEANIE) { DrawCircleSector(hc, 13.8f * s, 180, 360, 16, Color{60, 60, 72, 255}); RR(hx - 14 * s, hy - 4 * s, 28 * s, 5 * s, 0.5f, Color{84, 84, 98, 255}); }
  if (L.extras & X_HEADBAND) R(hx - 12.5f * s, hy - 7 * s, 25 * s, 3.5f * s, RAYWHITE);
  // face
  float ex = hx + facing * 1.8f * s, ey = hy + 1.5f * s;
  bool blink = fmodf(t + L.hair.r * 0.01f, 3.4f) < 0.12f;
  Color eyeC{28, 24, 30, 255};
  for (int side = -1; side <= 1; side += 2) {
    if (blink) R(ex + side * 4.8f * s - 2 * s, ey, 4 * s, 1.2f * s, eyeC);
    else DrawCircle((int)(ex + side * 4.8f * s), (int)ey, 1.9f * s, eyeC);
    if (L.extras & X_TIRED) DrawLineEx(Vector2{ex + side * 4.8f * s - 2.5f * s, ey + 3.5f * s}, Vector2{ex + side * 4.8f * s + 2.5f * s, ey + 3.5f * s}, 1.0f * s, Fade2(Color{90, 60, 110, 255}, 0.7f));
  }
  if (L.extras & X_GLASSES) {
    Color g{30, 30, 36, 255};
    DrawRectangleLinesEx(Rectangle{ex - 8.6f * s, ey - 3.2f * s, 7.4f * s, 6.2f * s}, 1.2f * s, g);
    DrawRectangleLinesEx(Rectangle{ex + 1.2f * s, ey - 3.2f * s, 7.4f * s, 6.2f * s}, 1.2f * s, g);
    R(ex - 1.4f * s, ey - 1 * s, 2.8f * s, 1.2f * s, g);
  }
  if (L.extras & X_MOUSTACHE) RR(ex - 6 * s, ey + 4 * s, 12 * s, 3.4f * s, 0.8f, L.hair);
  float my = ey + 6.2f * s;
  if (talking) { float o = (0.5f + 0.5f * sinf(t * 18)) * 2.6f * s + 0.8f * s; DrawEllipse((int)ex, (int)my, 2.8f * s, o, Color{90, 40, 44, 255}); }
  else if (!(L.extras & X_MOUSTACHE)) R(ex - 2.5f * s, my, 5 * s, 1.2f * s, Color{120, 70, 66, 255});
  if (L.extras & X_HEADSET) { DrawRing(hc, 13 * s, 15 * s, 180, 360, 16, Color{40, 40, 48, 255}); RR(hx - 16 * s, hy - 3 * s, 5 * s, 9 * s, 0.5f, Color{40, 40, 48, 255}); DrawLineEx(Vector2{hx - 14 * s, hy + 5 * s}, Vector2{hx - 6 * s, hy + 9 * s}, 1.3f * s, Color{40, 40, 48, 255}); }
}

void DrawPortrait(const std::string& look, Rectangle f, float t, bool talking) {
  Panel(f, Color{14, 26, 22, 255}, Pal::Line, 0.1f);
  ScissorOn(Rectangle{f.x + 3, f.y + 3, f.width - 6, f.height - 6});
  if (look == "jensen") { // the spotlight follows him everywhere
    Tri(Vector2{f.x + f.width / 2, f.y - 30}, Vector2{f.x - 10, f.y + f.height}, Vector2{f.x + f.width + 10, f.y + f.height}, Color{255, 255, 220, 34});
    for (int i = 0; i < 5; i++) DrawCircle((int)(f.x + fmodf(t * 14 + i * 37, f.width + 40) - 20), (int)(f.y + f.height - 8 - (i % 2) * 8), 18, Color{200, 230, 220, 28});
  }
  float s = f.height / 44.0f;
  DrawPerson(LookFor(look), f.x + f.width / 2, f.y + f.height + 18 * s, s, 0, 0, t, talking);
  ScissorOff();
}

// ============================================================================
// Bosses ("Bad UI" monsters)
// ============================================================================
static void Eye(float x, float y, float r, float look, Color iris = Color{20, 20, 24, 255}) {
  DrawCircle((int)x, (int)y, r, RAYWHITE); DrawCircle((int)(x + look * r * 0.35f), (int)(y + r * 0.1f), r * 0.5f, iris);
}
static void Brow(float x, float y, float w, float slant, Color c) { DrawLineEx(Vector2{x - w, y - slant}, Vector2{x + w, y + slant}, 4, c); }

void DrawBoss(const std::string& style, float cx, float cy, float s, float t, float hurt, float hp, float attack) {
  auto C = [&](Color c) { return Mix(c, WHITE, hurt * 0.75f); };
  cx -= attack * 70; cy += sinf(t * 2.0f) * 6 * s;
  if (hurt > 0) cx += sinf(t * 90) * 6 * hurt;
  DrawEllipse((int)cx, (int)(cy + 92 * s), 80 * s, 12 * s, Color{0, 0, 0, 90});
  if (style == "wyrm") {
    R(cx - 140 * s, cy + 60 * s, 80 * s, 40 * s, Color{40, 52, 48, 255}); R(cx + 60 * s, cy + 60 * s, 80 * s, 40 * s, Color{40, 52, 48, 255});
    R(cx - 60 * s, cy + 70 * s, 120 * s, 30 * s, Color{4, 8, 8, 255});
    for (int i = 9; i >= 0; i--) {
      float u = i / 9.0f; float px = cx + (u - 0.2f) * 110 * s - 30 * s + sinf(t * 2.5f + i * 0.7f) * 10 * s, py = cy + 70 * s - sinf(u * PI * 0.9f + 0.3f) * 130 * s;
      float r = (30 - i * 1.6f) * s; if (i == 0) r = 38 * s;
      DrawCircle((int)px, (int)py, r, C(i % 2 ? Color{38, 150, 140, 255} : Color{30, 120, 120, 255}));
      if (i == 0) {
        Tri(Vector2{px - 24 * s, py - 26 * s}, Vector2{px - 10 * s, py - 30 * s}, Vector2{px - 28 * s, py - 54 * s}, C(Color{230, 220, 180, 255}));
        Tri(Vector2{px + 24 * s, py - 26 * s}, Vector2{px + 10 * s, py - 30 * s}, Vector2{px + 28 * s, py - 54 * s}, C(Color{230, 220, 180, 255}));
        Eye(px - 14 * s, py - 6 * s, 9 * s, -1); Eye(px + 14 * s, py - 6 * s, 9 * s, -1);
        Brow(px - 14 * s, py - 18 * s, 9 * s, 4 * s, BLACK); Brow(px + 14 * s, py - 18 * s, 9 * s, -4 * s, BLACK);
        RR(px - 16 * s, py + 12 * s, 32 * s, 12 * s, 0.5f, Color{60, 14, 20, 255});
        for (int k = 0; k < 4; k++) Tri(Vector2{px - 14 * s + k * 8 * s, py + 12 * s}, Vector2{px - 8 * s + k * 8 * s, py + 12 * s}, Vector2{px - 11 * s + k * 8 * s, py + 19 * s}, RAYWHITE);
      }
    }
  } else if (style == "lurker") {
    float a = 0.55f + 0.2f * sinf(t * 1.7f);
    DrawEllipse((int)cx, (int)(cy + 30 * s), 95 * s, 70 * s, C(Fade2(Color{60, 40, 110, 255}, a)));
    DrawEllipse((int)cx, (int)(cy + 10 * s), 70 * s, 55 * s, C(Fade2(Color{84, 56, 150, 255}, a)));
    Tri(Vector2{cx - 26 * s, cy - 44 * s}, Vector2{cx + 26 * s, cy - 44 * s}, Vector2{cx, cy - 92 * s}, C(Color{150, 120, 220, 255}));
    DrawLineEx(Vector2{cx - 120 * s, cy - 44 * s}, Vector2{cx + 120 * s, cy - 44 * s}, 2, Fade2(Pal::Blue, 0.6f));
    Text("aware", cx + 60 * s, cy - 62 * s, 12, Fade2(Pal::Blue, 0.8f)); Text("unaware", cx + 60 * s, cy - 40 * s, 12, Fade2(Pal::Blue, 0.8f));
    for (int i = 0; i < 6; i++) { float ex = cx + (i - 2.5f) * 24 * s, ey = cy + 10 * s + ((i * 37) % 30 - 15) * s; float g = 0.5f + 0.5f * sinf(t * 3 + i * 1.9f); DrawCircle((int)ex, (int)ey, 6 * s, Fade2(Color{255, 240, 120, 255}, g)); DrawCircle((int)ex, (int)ey, 2.5f * s, BLACK); }
    for (int i = 0; i < 5; i++) { float bx = cx + (i - 2) * 36 * s; DrawLineBezier(Vector2{bx, cy + 80 * s}, Vector2{bx + sinf(t * 2 + i) * 16 * s, cy + 118 * s}, 7 * s, C(Fade2(Color{60, 40, 110, 255}, a))); }
  } else if (style == "cluster") {
    Color cols[4] = {Pal::Sticky, Color{255, 150, 190, 255}, Color{150, 230, 160, 255}, Color{140, 200, 255, 255}};
    for (int i = 0; i < 22; i++) {
      float a = i * 2.399f, rad = (20 + (i * 53) % 70) * s; float px = cx + cosf(a + t * 0.3f) * rad, py = cy + 5 * s + sinf(a + t * 0.3f) * rad * 0.8f;
      DrawRectanglePro(Rectangle{px, py, 38 * s, 38 * s}, Vector2{19 * s, 19 * s}, sinf(t + i) * 12 + i * 31.0f, C(cols[i % 4]));
    }
    R(cx - 44 * s, cy - 34 * s, 36 * s, 36 * s, C(Pal::Sticky)); R(cx + 8 * s, cy - 34 * s, 36 * s, 36 * s, C(Pal::Sticky));
    DrawCircle((int)(cx - 26 * s), (int)(cy - 14 * s), 7 * s, BLACK); DrawCircle((int)(cx + 26 * s), (int)(cy - 14 * s), 7 * s, BLACK);
    Brow(cx - 26 * s, cy - 30 * s, 14 * s, 5 * s, BLACK); Brow(cx + 26 * s, cy - 30 * s, 14 * s, -5 * s, BLACK);
    R(cx - 30 * s, cy + 16 * s, 60 * s, 26 * s, C(Color{255, 150, 190, 255}));
    for (int k = 0; k < 5; k++) Tri(Vector2{cx - 28 * s + k * 12 * s, cy + 16 * s}, Vector2{cx - 16 * s + k * 12 * s, cy + 16 * s}, Vector2{cx - 22 * s + k * 12 * s, cy + 30 * s}, Pal::Ink);
  } else if (style == "tangle") {
    Vector2 n[9]; n[0] = Vector2{cx, cy - 70 * s};
    for (int i = 1; i < 9; i++) n[i] = Vector2{cx + ((i - 1) % 4 - 1.5f) * 56 * s + sinf(t * 2 + i) * 5 * s, cy + (i > 4 ? 60 : 0) * s + cosf(t * 1.6f + i * 2) * 5 * s};
    for (int i = 1; i < 9; i++) { int j = (i * 5) % 9; DrawLineBezier(n[i], n[j], 3 * s, C(Color{255, 140, 60, 255})); DrawLineBezier(n[0], n[i], 2 * s, C(Color{200, 100, 40, 255})); }
    for (int i = 1; i < 9; i++) { RR(n[i].x - 20 * s, n[i].y - 12 * s, 40 * s, 24 * s, 0.3f, C(Color{60, 44, 34, 255})); DrawRectangleRoundedLinesEx(Rectangle{n[i].x - 20 * s, n[i].y - 12 * s, 40 * s, 24 * s}, 0.3f, 4, 2, C(Color{255, 160, 80, 255})); TextC(Fmt("%d.%d", (i * 7) % 5, (i * 3) % 4), n[i].x, n[i].y - 6 * s, 12 * s, C(Color{255, 200, 150, 255})); }
    RR(n[0].x - 46 * s, n[0].y - 26 * s, 92 * s, 52 * s, 0.3f, C(Color{120, 60, 30, 255}));
    Eye(n[0].x - 18 * s, n[0].y - 2 * s, 10 * s, -1); Eye(n[0].x + 18 * s, n[0].y - 2 * s, 10 * s, -1);
    Brow(n[0].x - 18 * s, n[0].y - 16 * s, 11 * s, 5 * s, BLACK); Brow(n[0].x + 18 * s, n[0].y - 16 * s, 11 * s, -5 * s, BLACK);
    R(n[0].x - 12 * s, n[0].y + 14 * s, 24 * s, 4 * s, BLACK);
  } else if (style == "ogre") {
    DrawEllipse((int)cx, (int)(cy + 36 * s), 78 * s, 60 * s, C(Color{96, 130, 70, 255}));
    RR(cx - 50 * s, cy + 50 * s, 100 * s, 36 * s, 0.4f, C(Color{110, 80, 50, 255}));
    for (int h = -1; h <= 1; h += 2) {
      float hx = cx + h * 40 * s, hy = cy - 36 * s + sinf(t * 2.4f + h) * 4 * s;
      DrawCircle((int)hx, (int)hy, 36 * s, C(Color{120, 160, 84, 255}));
      Eye(hx - 12 * s, hy - 6 * s, 8 * s, -1); Eye(hx + 12 * s, hy - 6 * s, 8 * s, -1);
      R(hx - 14 * s, hy + 12 * s, 28 * s, 5 * s, Color{40, 20, 20, 255});
      Tri(Vector2{hx - 12 * s, hy + 12 * s}, Vector2{hx - 6 * s, hy + 12 * s}, Vector2{hx - 9 * s, hy + 3 * s}, RAYWHITE); Tri(Vector2{hx + 12 * s, hy + 12 * s}, Vector2{hx + 6 * s, hy + 12 * s}, Vector2{hx + 9 * s, hy + 3 * s}, RAYWHITE);
      TextC(h < 0 ? "A" : "B", hx, hy - 34 * s, 22 * s, C(Pal::Gold));
    }
    TextC("A then B. Always.", cx, cy + 58 * s, 12 * s, RAYWHITE);
  } else if (style == "phantom") {
    float a = 0.35f + 0.25f * sinf(t * 2.3f);
    for (int i = 4; i >= 1; i--) DrawCircle((int)cx, (int)cy, (40 + i * 22) * s, C(Fade2(Color{120, 90, 220, 255}, a * 0.25f)));
    DrawEllipse((int)cx, (int)cy, 74 * s, 48 * s, C(Fade2(RAYWHITE, 0.6f + a * 0.4f)));
    float lx = sinf(t * 1.3f) * 18 * s;
    DrawCircle((int)(cx + lx), (int)cy, 30 * s, C(Color{70, 200, 220, 255})); DrawCircle((int)(cx + lx), (int)cy, 14 * s, BLACK); DrawCircle((int)(cx + lx - 6 * s), (int)(cy - 8 * s), 5 * s, RAYWHITE);
    for (int i = 0; i < 6; i++) { float bx = cx + (i - 2.5f) * 26 * s; DrawLineBezier(Vector2{bx, cy + 40 * s}, Vector2{bx + sinf(t * 3 + i) * 12 * s, cy + 92 * s}, 6 * s, C(Fade2(Color{150, 120, 240, 255}, a + 0.2f))); }
  } else if (style == "wraith") {
    Color cloak = C(Color{50, 60, 90, 255});
    Tri(Vector2{cx, cy - 96 * s}, Vector2{cx - 78 * s, cy + 70 * s}, Vector2{cx + 78 * s, cy + 70 * s}, cloak);
    for (int i = 0; i < 6; i++) Tri(Vector2{cx - 78 * s + i * 26 * s, cy + 70 * s}, Vector2{cx - 52 * s + i * 26 * s, cy + 70 * s}, Vector2{cx - 65 * s + i * 26 * s + sinf(t * 3 + i) * 5 * s, cy + 96 * s}, cloak);
    DrawCircle((int)cx, (int)(cy - 36 * s), 40 * s, cloak); DrawCircle((int)cx, (int)(cy - 30 * s), 30 * s, Color{8, 10, 16, 255});
    RR(cx - 24 * s, cy - 38 * s, 48 * s, 16 * s, 0.3f, C(RAYWHITE));
    if (fmodf(t, 1.0f) < 0.5f) R(cx - 20 * s, cy - 35 * s, 2 * s, 10 * s, BLACK);
    Text("recall?", cx - 16 * s, cy - 35 * s, 10 * s, Color{170, 170, 180, 255});
    for (int i = 0; i < 4; i++) TextC("?", cx + cosf(t + i * 1.6f) * 92 * s, cy - 30 * s + sinf(t * 1.3f + i * 1.6f) * 50 * s, 26 * s, C(Fade2(Pal::Blue, 0.7f)));
  } else if (style == "fiend") {
    float k = 0.62f; float jx = sinf(t * 7) * 10 * s, jy = cosf(t * 9) * 6 * s; cx += jx; cy += jy + 20 * s;
    DrawLineBezier(Vector2{cx + 20 * s * k, cy + 50 * s * k}, Vector2{cx + 80 * s * k, cy + 20 * s * k + sinf(t * 5) * 10 * s}, 5 * s * k, C(Color{200, 50, 50, 255}));
    Tri(Vector2{cx + 80 * s * k, cy + 8 * s * k}, Vector2{cx + 96 * s * k, cy + 20 * s * k}, Vector2{cx + 78 * s * k, cy + 30 * s * k}, C(Color{200, 50, 50, 255}));
    DrawEllipse((int)cx, (int)(cy + 40 * s * k), 34 * s * k, 44 * s * k, C(Color{220, 60, 60, 255}));
    for (int r = 4; r >= 1; r--) DrawCircle((int)cx, (int)(cy - 40 * s * k), r * 13 * s * k, r % 2 ? C(RAYWHITE) : C(Color{220, 60, 60, 255}));
    DrawCircle((int)cx, (int)(cy - 40 * s * k), 6 * s * k, C(Pal::Gold));
    Tri(Vector2{cx - 40 * s * k, cy - 76 * s * k}, Vector2{cx - 22 * s * k, cy - 82 * s * k}, Vector2{cx - 46 * s * k, cy - 112 * s * k}, C(Color{120, 20, 30, 255}));
    Tri(Vector2{cx + 40 * s * k, cy - 76 * s * k}, Vector2{cx + 22 * s * k, cy - 82 * s * k}, Vector2{cx + 46 * s * k, cy - 112 * s * k}, C(Color{120, 20, 30, 255}));
    Eye(cx - 12 * s * k, cy + 22 * s * k, 8 * s * k, -1); Eye(cx + 12 * s * k, cy + 22 * s * k, 8 * s * k, -1);
    Text(Fmt("W = %d px", 4 + (int)(hp * 0)), cx - 30 * s, cy + 86 * s * k, 12 * s, Pal::Dim);
  } else if (style == "modal") {
    float w = 190 * s, h = 150 * s; float x = cx - w / 2, y = cy - h / 2;
    R(x + 30 * s, y + h, 16 * s, 28 * s, C(Color{90, 96, 110, 255})); R(x + w - 46 * s, y + h, 16 * s, 28 * s, C(Color{90, 96, 110, 255}));
    RR(x + 8 * s, y + 8 * s, w, h, 0.06f, Color{0, 0, 0, 90});
    RR(x, y, w, h, 0.06f, C(Color{226, 228, 236, 255})); R(x, y, w, 26 * s, C(Color{60, 90, 200, 255}));
    Text("Error", x + 8 * s, y + 6 * s, 14 * s, RAYWHITE); R(x + w - 24 * s, y + 4 * s, 18 * s, 18 * s, C(Pal::Red)); TextC("x", x + w - 15 * s, y + 5 * s, 14 * s, RAYWHITE);
    Eye(cx - 32 * s, y + 62 * s, 16 * s, -1); Eye(cx + 32 * s, y + 62 * s, 16 * s, -1);
    Brow(cx - 32 * s, y + 40 * s, 18 * s, 7 * s, BLACK); Brow(cx + 32 * s, y + 40 * s, 18 * s, -7 * s, BLACK);
    for (int i = 0; i < 3; i++) { RR(x + 14 * s + i * 56 * s, y + h - 44 * s + (i == 1 ? sinf(t * 6) * 3 * s : 0), 50 * s, 26 * s, 0.3f, C(Color{250, 250, 255, 255})); DrawRectangleRoundedLinesEx(Rectangle{x + 14 * s + i * 56 * s, y + h - 44 * s, 50 * s, 26 * s}, 0.3f, 4, 2, Color{90, 96, 110, 255}); TextC("OK", x + 39 * s + i * 56 * s, y + h - 38 * s, 14 * s, Pal::Ink); }
  } else if (style == "darklord") {
    Color cloak = C(Color{30, 22, 44, 255});
    Tri(Vector2{cx, cy - 100 * s}, Vector2{cx - 90 * s, cy + 90 * s}, Vector2{cx + 90 * s, cy + 90 * s}, cloak);
    DrawCircle((int)cx, (int)(cy - 44 * s), 42 * s, cloak); DrawCircle((int)cx, (int)(cy - 38 * s), 31 * s, Color{6, 4, 10, 255});
    for (int sd = -1; sd <= 1; sd += 2) { float ex = cx + sd * 13 * s, ey = cy - 42 * s; DrawRectangleLinesEx(Rectangle{ex - 8 * s, ey - 8 * s, 16 * s, 16 * s}, 2, C(Pal::Purple)); DrawLineEx(Vector2{ex - 5 * s, ey}, Vector2{ex - 1 * s, ey + 5 * s}, 3, C(Pal::Purple)); DrawLineEx(Vector2{ex - 1 * s, ey + 5 * s}, Vector2{ex + 6 * s, ey - 5 * s}, 3, C(Pal::Purple)); }
    float pulse = 1 + 0.05f * sinf(t * 5);
    RR(cx - 70 * s * pulse, cy + 8 * s, 140 * s * pulse, 44 * s * pulse, 0.4f, C(Pal::Gold)); TextC("ACCEPT ALL", cx, cy + 20 * s, 18 * s, Pal::Ink);
    TextC("no thanks", cx, cy + 62 * s, 9 * s, Color{70, 66, 84, 255});
    Tri(Vector2{cx - 60 * s, cy - 70 * s}, Vector2{cx - 44 * s, cy - 78 * s}, Vector2{cx - 74 * s, cy - 112 * s}, cloak); Tri(Vector2{cx + 60 * s, cy - 70 * s}, Vector2{cx + 44 * s, cy - 78 * s}, Vector2{cx + 74 * s, cy - 112 * s}, cloak);
  } else if (style == "ghost") {
    // The more damage you deal, the more contrast it gets (you are fixing it).
    float fix = 1 - hp; unsigned char bg = 118; unsigned char fg = (unsigned char)(bg + 14 + fix * 120);
    RR(cx - 100 * s, cy - 100 * s, 200 * s, 196 * s, 0.1f, Color{bg, bg, bg, 255});
    Color g = C(Color{fg, fg, fg, 255});
    DrawCircle((int)cx, (int)(cy - 20 * s), 58 * s, g); R(cx - 58 * s, cy - 20 * s, 116 * s, 80 * s, g);
    for (int i = 0; i < 4; i++) DrawCircle((int)(cx - 43.5f * s + i * 29 * s), (int)(cy + 60 * s + sinf(t * 4 + i) * 3 * s), 14.5f * s, g);
    Color e{(unsigned char)(bg - 10 - fix * 80), (unsigned char)(bg - 10 - fix * 80), (unsigned char)(bg - 10 - fix * 80), 255};
    DrawEllipse((int)(cx - 20 * s), (int)(cy - 22 * s), 9 * s, 13 * s, e); DrawEllipse((int)(cx + 20 * s), (int)(cy - 22 * s), 9 * s, 13 * s, e);
    DrawEllipse((int)cx, (int)(cy + 14 * s), 12 * s, 9 * s, e);
    float L1 = powf(fg / 255.0f, 2.2f), L2 = powf(bg / 255.0f, 2.2f);
    TextC(Fmt("contrast %.1f:1", (L1 + 0.05f) / (L2 + 0.05f)), cx, cy + 80 * s, 12 * s, Color{(unsigned char)(bg + 30), (unsigned char)(bg + 30), (unsigned char)(bg + 30), 255});
  } else { // keynote: Jensen on stage
    Tri(Vector2{cx + 40 * s, cy - 220 * s}, Vector2{cx - 90 * s, cy + 96 * s}, Vector2{cx + 90 * s, cy + 96 * s}, Color{255, 255, 220, 40});
    DrawEllipse((int)cx, (int)(cy + 94 * s), 92 * s, 16 * s, Color{255, 255, 220, 50});
    for (int i = 0; i < 8; i++) DrawCircle((int)(cx - 150 * s + fmodf(t * 26 + i * 47, 300 * s)), (int)(cy + 88 * s - (i % 3) * 9 * s), (22 + (i % 3) * 8) * s, Color{210, 235, 225, 26});
    Look L = LookFor("jensen"); if (hurt > 0) { L.top = Mix(L.top, WHITE, hurt * 0.7f); L.skin = Mix(L.skin, WHITE, hurt * 0.5f); }
    DrawPerson(L, cx, cy + 92 * s, 3.1f * s, -1, 0, t, fmodf(t, 3.0f) < 1.6f);
  }
}

// ============================================================================
// Rooms and props
// ============================================================================
static void Leds(float x, float y, int cols, int rows, float t, int seed) {
  for (int r = 0; r < rows; r++) for (int c = 0; c < cols; c++) {
    float ph = sinf(t * (2 + (seed + r * 7 + c * 3) % 5) + (float)(seed * 13 + r * 31 + c * 17));
    Color col = ((seed + r + c) % 7 == 0) ? Pal::Gold : Pal::Green;
    R(x + c * 7, y + r * 9, 4, 3, ph > 0.2f ? col : Color{20, 50, 34, 255});
  }
}
Rectangle PropBox(const Prop& p) {
  switch (p.type) {
    case PropType::Desk: return Rectangle{p.x - 62, p.y - 26, 124, 30};
    case PropType::Rack: return Rectangle{p.x - 32, p.y - 22, 64, 26};
    case PropType::Plant: return Rectangle{p.x - 16, p.y - 14, 32, 18};
    case PropType::Table: return Rectangle{p.x - 56, p.y - 28, 112, 34};
    case PropType::Couch: return Rectangle{p.x - 66, p.y - 26, 132, 30};
    case PropType::Bench: return Rectangle{p.x - 92, p.y - 26, 184, 30};
    case PropType::Turnstile: return Rectangle{p.x - 44, p.y - 16, 88, 20};
    case PropType::JacketStand: return Rectangle{p.x - 34, p.y - 18, 68, 24};
    case PropType::Board: return Rectangle{p.x - 60, p.y - 12, 120, 16};
    case PropType::Screen: return Rectangle{p.x - 54, p.y - 12, 108, 16};
    default: return Rectangle{p.x - 26, p.y - 20, 52, 24};
  }
}
void DrawProp(const Prop& p, float t, bool hl) {
  float x = p.x, y = p.y;
  DrawEllipse((int)x, (int)y, PropBox(p).width * 0.55f, 8, Color{0, 0, 0, 70});
  switch (p.type) {
    case PropType::Desk:
      R(x - 56, y - 30, 6, 30, Color{50, 58, 60, 255}); R(x + 50, y - 30, 6, 30, Color{50, 58, 60, 255});
      RR(x - 62, y - 42, 124, 14, 0.3f, Color{206, 196, 170, 255});
      R(x - 4, y - 54, 8, 12, Color{40, 44, 48, 255}); RR(x - 30, y - 88, 60, 36, 0.1f, Color{26, 30, 34, 255});
      R(x - 26, y - 84, 52, 28, Color{16, 60, 40, 255}); for (int i = 0; i < 4; i++) R(x - 22, y - 80 + i * 6, 20 + ((i * 13 + (int)(t * 2)) % 24), 2, Pal::Green);
      RR(x + 34, y - 50, 22, 8, 0.4f, Color{60, 64, 70, 255});
      break;
    case PropType::Rack:
      RR(x - 32, y - 132, 64, 132, 0.06f, Color{22, 26, 30, 255}); DrawRectangleRoundedLinesEx(Rectangle{x - 32, y - 132, 64, 132}, 0.06f, 4, 2, Color{60, 70, 76, 255});
      for (int i = 0; i < 6; i++) { R(x - 26, y - 124 + i * 20, 52, 15, Color{34, 40, 46, 255}); Leds(x - 22, y - 120 + i * 20, 6, 1, t, i + (int)x); }
      DrawGlow(x, y - 70, 70, Pal::Green);
      break;
    case PropType::Plant:
      RR(x - 13, y - 22, 26, 22, 0.2f, Color{170, 96, 60, 255});
      for (int i = 0; i < 6; i++) { float a = -PI / 2 + (i - 2.5f) * 0.45f + sinf(t + i) * 0.04f; DrawLineEx(Vector2{x, y - 22}, Vector2{x + cosf(a) * 42, y - 22 + sinf(a) * 46}, 7, i % 2 ? Color{50, 150, 80, 255} : Color{70, 180, 96, 255}); }
      break;
    case PropType::Table:
      R(x - 5, y - 30, 10, 30, Color{60, 66, 70, 255}); DrawEllipse((int)x, (int)(y - 32), 60, 18, Color{222, 214, 196, 255}); DrawEllipse((int)x, (int)(y - 34), 56, 15, Color{240, 234, 218, 255});
      R(x - 30, y - 42, 14, 12, Pal::Sticky); R(x - 6, y - 40, 14, 12, Color{255, 150, 190, 255}); R(x + 18, y - 44, 18, 12, RAYWHITE);
      break;
    case PropType::Couch:
      RR(x - 66, y - 54, 132, 34, 0.4f, Color{40, 110, 86, 255}); RR(x - 66, y - 32, 132, 30, 0.4f, Color{52, 140, 104, 255});
      RR(x - 72, y - 40, 16, 40, 0.5f, Color{40, 110, 86, 255}); RR(x + 56, y - 40, 16, 40, 0.5f, Color{40, 110, 86, 255});
      break;
    case PropType::Kiosk:
      R(x - 6, y - 50, 12, 50, Color{70, 76, 84, 255}); RR(x - 26, y - 104, 52, 60, 0.1f, Color{30, 34, 40, 255}); R(x - 21, y - 99, 42, 44, Color{250, 240, 210, 255});
      TextC("SOUP?", x, y - 92, 10, Color{200, 80, 40, 255}); RR(x - 14, y - 76, 28, 12, 0.4f, Pal::Red); TextC("ERR", x, y - 74, 8, RAYWHITE);
      break;
    case PropType::Turnstile:
      RR(x - 44, y - 44, 16, 44, 0.3f, Color{120, 130, 140, 255}); RR(x + 28, y - 44, 16, 44, 0.3f, Color{120, 130, 140, 255});
      R(x - 28, y - 34, 56, 6, Color{200, 206, 214, 255}); DrawCircle((int)(x - 36), (int)(y - 38), 4, fmodf(t, 2) < 1 ? Pal::Green : Pal::GreenDim);
      break;
    case PropType::Coffee:
      RR(x - 24, y - 70, 48, 70, 0.1f, Color{60, 50, 46, 255}); R(x - 16, y - 60, 32, 18, Color{20, 20, 24, 255}); R(x - 8, y - 30, 16, 14, RAYWHITE);
      for (int i = 0; i < 3; i++) DrawCircle((int)(x - 6 + i * 6 + sinf(t * 2 + i) * 2), (int)(y - 40 - fmodf(t * 14 + i * 7, 22)), 3, Color{255, 255, 255, 60});
      Text("DRIP", x - 12, y - 56, 8, Pal::Gold);
      break;
    case PropType::JacketStand: {
      // The jacket has its own badge, its own velvet rope and a higher clearance than you.
      R(x - 2, y - 96, 4, 96, Color{150, 130, 90, 255}); R(x - 16, y - 4, 32, 4, Color{150, 130, 90, 255}); R(x - 18, y - 90, 36, 3, Color{150, 130, 90, 255});
      Tri(Vector2{x - 20, y - 88}, Vector2{x + 20, y - 88}, Vector2{x, y - 96}, Color{26, 26, 30, 255});
      RR(x - 22, y - 88, 44, 52, 0.25f, Color{26, 26, 30, 255}); Tri(Vector2{x - 10, y - 88}, Vector2{x - 1, y - 68}, Vector2{x - 16, y - 72}, Color{58, 58, 66, 255}); Tri(Vector2{x + 10, y - 88}, Vector2{x + 1, y - 68}, Vector2{x + 16, y - 72}, Color{58, 58, 66, 255});
      DrawLineEx(Vector2{x, y - 70}, Vector2{x, y - 38}, 2, Color{170, 170, 180, 255}); RR(x - 28, y - 84, 8, 40, 0.6f, Color{26, 26, 30, 255}); RR(x + 20, y - 84, 8, 40, 0.6f, Color{26, 26, 30, 255});
      R(x + 6, y - 66, 12, 15, RAYWHITE); R(x + 8, y - 63, 8, 3, Pal::Gold); Text("L9", x + 8, y - 58, 6, Pal::Ink);
      for (int sd = -1; sd <= 1; sd += 2) { R(x + sd * 40 - 2, y - 30, 4, 30, Pal::Gold); DrawCircle((int)(x + sd * 40), (int)(y - 32), 4, Pal::Gold); }
      DrawLineBezier(Vector2{x - 40, y - 28}, Vector2{x + 40, y - 28}, 3, Color{170, 30, 50, 255});
      DrawGlow(x, y - 60, 60, Pal::Gold);
      break; }
    case PropType::Crate:
      RR(x - 24, y - 40, 48, 40, 0.1f, Color{150, 116, 76, 255}); DrawRectangleLinesEx(Rectangle{x - 24, y - 40, 48, 40}, 3, Color{110, 82, 52, 255}); Text("GPU", x - 12, y - 26, 10, Color{80, 56, 34, 255});
      break;
    case PropType::Bench:
      R(x - 86, y - 34, 6, 34, Color{60, 66, 72, 255}); R(x + 80, y - 34, 6, 34, Color{60, 66, 72, 255}); RR(x - 92, y - 44, 184, 12, 0.3f, Color{180, 190, 196, 255});
      RR(x - 70, y - 72, 44, 28, 0.1f, Color{30, 36, 40, 255}); for (int i = 0; i < 40; i++) DrawPixel((int)(x - 68 + i), (int)(y - 58 + sinf(t * 6 + i * 0.5f) * 8), Pal::Green);
      RR(x + 10, y - 60, 30, 16, 0.2f, Color{70, 110, 160, 255}); R(x + 50, y - 64, 6, 20, Pal::Gold);
      break;
    case PropType::Podium:
      Tri(Vector2{x - 22, y - 60}, Vector2{x + 22, y - 60}, Vector2{x + 16, y}, Color{70, 60, 54, 255}); Tri(Vector2{x - 22, y - 60}, Vector2{x - 16, y}, Vector2{x + 16, y}, Color{70, 60, 54, 255}); R(x - 26, y - 66, 52, 8, Color{96, 82, 72, 255});
      DrawLineEx(Vector2{x, y - 66}, Vector2{x + 8, y - 84}, 2, Color{30, 30, 34, 255}); DrawCircle((int)(x + 8), (int)(y - 86), 4, Color{30, 30, 34, 255});
      break;
    case PropType::Cooler:
      RR(x - 16, y - 50, 32, 50, 0.15f, Color{220, 226, 232, 255}); RR(x - 13, y - 86, 26, 38, 0.4f, Color{120, 190, 240, 180}); R(x - 4, y - 36, 8, 6, Pal::Blue);
      break;
    case PropType::Board:
      R(x - 56, y - 20, 4, 20, Color{90, 96, 104, 255}); R(x + 52, y - 20, 4, 20, Color{90, 96, 104, 255});
      RR(x - 62, y - 104, 124, 86, 0.05f, Color{240, 244, 246, 255}); DrawRectangleRoundedLinesEx(Rectangle{x - 62, y - 104, 124, 86}, 0.05f, 4, 3, Color{120, 128, 136, 255});
      DrawRectangleLinesEx(Rectangle{x - 14, y - 98, 28, 14}, 2, Pal::Blue); DrawRectangleLinesEx(Rectangle{x - 50, y - 66, 26, 14}, 2, Pal::Red); DrawRectangleLinesEx(Rectangle{x - 12, y - 66, 26, 14}, 2, Pal::Red); DrawRectangleLinesEx(Rectangle{x + 26, y - 66, 26, 14}, 2, Pal::Red);
      DrawLine((int)x, (int)(y - 84), (int)(x - 37), (int)(y - 66), Pal::Ink); DrawLine((int)x, (int)(y - 84), (int)x, (int)(y - 66), Pal::Ink); DrawLine((int)x, (int)(y - 84), (int)(x + 39), (int)(y - 66), Pal::Ink);
      Text("plan 0: 1 > 2 > 3", x - 54, y - 40, 8, Color{40, 120, 70, 255});
      break;
    case PropType::Screen:
      R(x - 4, y - 30, 8, 30, Color{60, 64, 70, 255}); R(x - 22, y - 4, 44, 4, Color{60, 64, 70, 255});
      RR(x - 56, y - 104, 112, 76, 0.05f, Color{16, 18, 22, 255});
      { Color bars[6] = {RAYWHITE, Pal::Gold, Color{60, 220, 220, 255}, Pal::Green, Color{220, 80, 220, 255}, Pal::Red}; for (int i = 0; i < 6; i++) R(x - 50 + i * 16.7f, y - 98, 16.7f, 64, Fade2(bars[i], 0.75f + 0.25f * sinf(t * 2 + i))); }
      DrawGlow(x, y - 66, 90, Pal::Blue);
      break;
    case PropType::Cabinet:
      RR(x - 28, y - 104, 56, 104, 0.1f, hl ? Color{60, 44, 110, 255} : Color{44, 34, 84, 255}); DrawRectangleRoundedLinesEx(Rectangle{x - 28, y - 104, 56, 104}, 0.1f, 4, 2, hl ? Pal::Gold : Pal::Purple);
      R(x - 21, y - 94, 42, 34, Color{12, 16, 24, 255}); for (int i = 0; i < 3; i++) R(x - 17 + i * 13, y - 74 - fabsf(sinf(t * 3 + i)) * 12, 9, 9, i == 0 ? Pal::Green : (i == 1 ? Pal::Gold : Pal::Red));
      RR(x - 26, y - 56, 52, 12, 0.3f, Color{70, 56, 130, 255}); DrawCircle((int)(x - 12), (int)(y - 52), 4, Pal::Red); DrawCircle((int)(x + 4), (int)(y - 50), 3, Pal::Gold); DrawCircle((int)(x + 14), (int)(y - 50), 3, Pal::Green);
      TextC("MINI", x, y - 36, 10, Pal::Gold); TextC("GAMES", x, y - 24, 10, Pal::Gold);
      DrawGlow(x, y - 70, 80, Pal::Purple);
      break;
  }
}

std::vector<Prop> RoomProps(const std::string& room) {
  using P = PropType;
  std::vector<Prop> v;
  auto add = [&](P t, float x, float y) { v.push_back(Prop{t, x, y}); };
  if (room == "lobby") { add(P::Turnstile, 520, 330); add(P::Turnstile, 760, 330); add(P::JacketStand, 470, 620); add(P::Plant, 110, 330); add(P::Plant, 1170, 640); add(P::Couch, 900, 620); add(P::Coffee, 1150, 440); }
  else if (room == "research") { add(P::Couch, 480, 330); add(P::Table, 470, 440); add(P::Plant, 110, 330); add(P::Desk, 820, 330); add(P::Cooler, 1160, 520); add(P::Plant, 1170, 660); add(P::Board, 930, 640); }
  else if (room == "warroom") { add(P::Table, 640, 400); add(P::Board, 480, 310); add(P::Board, 800, 310); add(P::Crate, 1150, 560); add(P::Plant, 110, 330); add(P::Coffee, 1150, 430); add(P::Table, 380, 620); }
  else if (room == "whiteboard") { add(P::Board, 540, 320); add(P::Board, 720, 320); add(P::Table, 640, 430); add(P::Plant, 1170, 640); add(P::Desk, 400, 640); add(P::Crate, 110, 340); add(P::Cooler, 1160, 480); }
  else if (room == "cafeteria") { add(P::Kiosk, 640, 330); add(P::Table, 470, 440); add(P::Table, 820, 440); add(P::Coffee, 110, 340); add(P::Plant, 1170, 640); add(P::Couch, 900, 650); add(P::Table, 380, 640); }
  else if (room == "display") { add(P::Screen, 520, 330); add(P::Screen, 680, 330); add(P::Screen, 840, 330); add(P::Bench, 640, 440); add(P::Rack, 110, 380); add(P::Plant, 1170, 640); add(P::Desk, 400, 650); }
  else if (room == "memory") { add(P::Rack, 500, 340); add(P::Rack, 600, 340); add(P::Rack, 700, 340); add(P::Rack, 800, 340); add(P::Crate, 110, 340); add(P::Crate, 1160, 540); add(P::Desk, 400, 650); add(P::Plant, 1170, 660); }
  else if (room == "speed") { add(P::Bench, 640, 330); add(P::Screen, 480, 440); add(P::Screen, 800, 440); add(P::Rack, 110, 380); add(P::Cooler, 1160, 520); add(P::Crate, 400, 650); add(P::Plant, 1170, 660); }
  else if (room == "incident") { add(P::Table, 640, 400); add(P::Board, 640, 310); add(P::Rack, 110, 380); add(P::Coffee, 1150, 480); add(P::Desk, 400, 650); add(P::Plant, 1170, 660); add(P::Crate, 900, 650); }
  else if (room == "ethics") { add(P::Podium, 640, 320); add(P::Couch, 480, 440); add(P::Couch, 800, 440); add(P::Plant, 110, 330); add(P::Plant, 1170, 660); add(P::JacketStand, 400, 640); add(P::Cooler, 1160, 500); }
  else if (room == "access") { add(P::Desk, 560, 330); add(P::Desk, 740, 330); add(P::Table, 640, 440); add(P::Plant, 110, 330); add(P::Screen, 1150, 500); add(P::Couch, 400, 650); add(P::Plant, 1170, 660); }
  add(P::Cabinet, 150, 580);
  return v;
}

struct RoomStyle { Color wall, wall2, floorA, floorB; const char* sign; };
static RoomStyle StyleFor(const std::string& room) {
  if (room == "lobby") return {Color{26, 54, 50, 255}, Color{18, 40, 38, 255}, Color{44, 60, 58, 255}, Color{38, 52, 50, 255}, "NOVIDIA  -  RECEPTION"};
  if (room == "research") return {Color{40, 44, 70, 255}, Color{30, 32, 54, 255}, Color{70, 62, 56, 255}, Color{62, 54, 50, 255}, "USER RESEARCH LAB"};
  if (room == "warroom") return {Color{70, 60, 34, 255}, Color{52, 44, 26, 255}, Color{58, 54, 48, 255}, Color{50, 46, 42, 255}, "STICKY-NOTE WAR ROOM"};
  if (room == "whiteboard") return {Color{52, 62, 72, 255}, Color{40, 48, 56, 255}, Color{60, 66, 70, 255}, Color{52, 58, 62, 255}, "WHITEBOARD ROOM"};
  if (room == "cafeteria") return {Color{74, 52, 40, 255}, Color{56, 38, 30, 255}, Color{80, 74, 64, 255}, Color{70, 64, 56, 255}, "CAFETERIA  -  TODAY: SOUP (UNTESTED)"};
  if (room == "display") return {Color{20, 26, 48, 255}, Color{14, 18, 36, 255}, Color{30, 34, 46, 255}, Color{26, 30, 40, 255}, "DISPLAY LAB"};
  if (room == "memory") return {Color{22, 40, 36, 255}, Color{14, 28, 26, 255}, Color{32, 42, 42, 255}, Color{28, 36, 36, 255}, "MEMORY LEAK BAY"};
  if (room == "speed") return {Color{56, 30, 30, 255}, Color{40, 22, 22, 255}, Color{50, 44, 44, 255}, Color{44, 38, 38, 255}, "SPEED LAB"};
  if (room == "incident") return {Color{60, 40, 24, 255}, Color{44, 30, 18, 255}, Color{52, 48, 44, 255}, Color{46, 42, 38, 255}, "INCIDENT REVIEW"};
  if (room == "ethics") return {Color{44, 30, 60, 255}, Color{32, 22, 46, 255}, Color{54, 48, 60, 255}, Color{48, 42, 54, 255}, "ETHICS COUNCIL"};
  return {Color{24, 54, 60, 255}, Color{18, 40, 46, 255}, Color{46, 60, 62, 255}, Color{40, 52, 54, 255}, "ACCESSIBILITY AUDIT"};
}

void DrawRoom(const std::string& room, float t, bool doorOpen) {
  RoomStyle st = StyleFor(room);
  const float wallH = 236;
  // floor tiles
  for (int ty = 0; ty < 9; ty++) for (int tx = 0; tx < 20; tx++) R(tx * 64.0f, wallH + ty * 56.0f, 64, 56, ((tx + ty) % 2) ? st.floorA : st.floorB);
  // wall
  DrawRectangleGradientV(0, 0, VW, (int)wallH, st.wall2, st.wall);
  R(0, wallH - 10, VW, 10, Mix(st.wall2, BLACK, 0.4f));
  // glass panels with the green glow
  for (int i = 0; i < 6; i++) {
    float x = 40 + i * 208.0f; if (i == 5) break;
    if (x > 980) continue;
    RR(x, 70, 150, 120, 0.05f, Color{12, 30, 34, 255}); DrawRectangleGradientV((int)x + 4, 74, 142, 112, Color{26, 70, 66, 255}, Color{14, 40, 44, 255});
    DrawLineEx(Vector2{x + 20, 180}, Vector2{x + 70, 78}, 10, Color{255, 255, 255, 14}); R(x + 73, 70, 4, 120, Color{12, 30, 34, 255});
  }
  // LED strip along the top + sign
  float pulse = 0.6f + 0.4f * sinf(t * 2);
  R(0, 46, VW, 4, Fade2(Pal::Green, pulse)); DrawRectangleGradientV(0, 50, VW, 26, Fade2(Pal::Green, 0.18f * pulse), Fade2(Pal::Green, 0));
  RR(40, 8, TextW(st.sign, 20) + 28, 32, 0.3f, Color{8, 16, 14, 230}); Text(st.sign, 54, 14, 20, Pal::Green);
  // room-specific wall decor
  rlPushMatrix(); rlTranslatef(120, 0, 0);   // keep wall signs clear of the checklist panel
  if (room == "lobby") { RR(250, 96, 200, 70, 0.1f, Color{240, 240, 230, 255}); TextC("RESERVED PARKING", 350, 106, 12, Pal::Ink); TextC("THE JACKET", 350, 124, 20, Pal::Red); TextC("(violators will be keynoted)", 350, 148, 8, Pal::Ink); }
  rlPopMatrix();
  if (room == "warroom" || room == "research") { Color cols[4] = {Pal::Sticky, Color{255, 150, 190, 255}, Color{150, 230, 160, 255}, Color{140, 200, 255, 255}}; for (int i = 0; i < (room == "warroom" ? 60 : 14); i++) { float x = 60 + ((i * 97) % 880), y = 76 + ((i * 53) % 110); DrawRectanglePro(Rectangle{x, y, 20, 20}, Vector2{10, 10}, (float)((i * 29) % 24 - 12), cols[i % 4]); } }
  rlPushMatrix(); rlTranslatef(120, 0, 0);
  if (room == "whiteboard") { RR(250, 76, 420, 110, 0.03f, Color{240, 244, 246, 255}); for (int i = 0; i < 4; i++) { DrawRectangleLinesEx(Rectangle{280 + i * 96.0f, 110, 60, 30}, 2, Pal::Blue); if (i < 3) DrawLineEx(Vector2{340 + i * 96.0f, 125}, Vector2{376 + i * 96.0f, 125}, 2, Pal::Ink); } Text("screens = boxes, actions = arrows", 280, 156, 10, Pal::Ink); }
  if (room == "display") for (int i = 0; i < 4; i++) { RR(250 + i * 150.0f, 86, 130, 80, 0.05f, Color{8, 10, 14, 255}); DrawRectangleGradientH(256 + i * 150, 92, 118, 68, Color{(unsigned char)(60 + i * 50), 80, 200, 255}, Color{240, (unsigned char)(120 + i * 30), 80, 255}); }
  if (room == "ethics") { RR(300, 84, 300, 86, 0.05f, Color{20, 14, 30, 255}); TextC("HEURISTICS: 10", 450, 96, 16, Pal::Purple); TextC("SEVERITY: 0 - 4", 450, 120, 16, Pal::Gold); TextC("pre-ticked boxes: 0", 450, 146, 12, Pal::Dim); }
  if (room == "access") { RR(300, 84, 320, 86, 0.05f, RAYWHITE); TextC("P - O - U - R", 460, 98, 28, BLACK); TextC("contrast 21:1 (this sign)", 460, 138, 12, BLACK); }
  if (room == "speed") { RR(300, 84, 320, 86, 0.05f, Color{14, 10, 10, 255}); TextC("0.1 s   1 s   10 s", 460, 100, 24, Pal::Red); TextC("T = a + b log2(1 + D/W)", 460, 138, 14, Pal::Gold); }
  if (room == "memory") { RR(300, 84, 320, 86, 0.05f, Color{8, 18, 16, 255}); TextC("WORKING MEMORY: ~4 ITEMS", 460, 100, 16, Pal::Green); TextC("days since last leak: 0", 460, 134, 14, Pal::Red); }
  if (room == "incident") { RR(300, 84, 320, 86, 0.05f, Color{240, 236, 220, 255}); TextC("BLAMELESS POST-MORTEM", 460, 98, 16, Pal::Ink); TextC("blame the design", 460, 128, 14, Pal::Red); }
  if (room == "cafeteria") { RR(300, 84, 320, 86, 0.05f, Color{30, 26, 22, 255}); TextC("5 USERS FIND MOST PROBLEMS", 460, 98, 14, Pal::Gold); TextC("0 users have found the soup", 460, 130, 12, Pal::Dim); }
  rlPopMatrix();
  // boss door on the right of the wall
  float dx = 1100;
  RR(dx - 62, 74, 124, 158, 0.08f, Color{20, 12, 12, 255});
  Color dc = doorOpen ? Color{120, 30, 36, 255} : Color{70, 34, 36, 255};
  RR(dx - 54, 82, 108, 150, 0.06f, dc); R(dx - 2, 82, 4, 150, Color{20, 12, 12, 255});
  DrawGlow(dx, 150, 150, Pal::Red);
  RR(dx - 66, 48, 132, 24, 0.4f, Color{30, 10, 12, 255}); TextC("DESIGN REVIEW", dx, 53, 14, Fade2(Pal::Red, 0.7f + 0.3f * sinf(t * 4)));
  for (int i = 0; i < 2; i++) DrawCircle((int)(dx - 12 + i * 24), 160, 4, Pal::Gold);
}

void DrawBattleBg(const std::string& room, int level, float t) {
  RoomStyle st = StyleFor(room);
  if (room == "keynote") {
    DrawRectangleGradientV(0, 0, VW, 250, Color{6, 6, 12, 255}, Color{16, 22, 30, 255});
    RR(760, 14, 440, 150, 0.04f, Color{10, 14, 12, 255}); DrawRectangleRoundedLinesEx(Rectangle{760, 14, 440, 150}, 0.04f, 4, 3, Pal::Green);
    R(0, 206, VW, 44, Color{28, 24, 34, 255}); R(0, 204, VW, 4, Pal::GreenDim);
    for (int i = 0; i < 26; i++) { float x = 30 + i * 48.0f + ((i * 7) % 5) * 3; DrawCircle((int)x, 246 + (i % 2) * 6, 15, Color{10, 10, 14, 255}); }
    return;
  }
  DrawRectangleGradientV(0, 0, VW, 170, Mix(st.wall2, BLACK, 0.45f), st.wall);
  R(0, 170, VW, 80, Mix(st.floorB, BLACK, 0.25f));
  for (int i = -8; i <= 8; i++) DrawLineEx(Vector2{640 + i * 60.0f, 170}, Vector2{640 + i * 170.0f, 250}, 2, Fade2(Pal::Green, 0.12f));
  for (int i = 0; i < 4; i++) DrawLineEx(Vector2{0, 170 + i * i * 9.0f}, Vector2{(float)VW, 170 + i * i * 9.0f}, 2, Fade2(Pal::Green, 0.10f));
  for (int i = 0; i < 9; i++) {
    float x = 30 + i * 150.0f; if (x > 300 && x < 480) continue;
    RR(x, 60, 70, 110, 0.06f, Color{12, 16, 18, 255}); Leds(x + 10, 72, 7, 9, t, i * 3 + level);
  }
  R(0, 46, VW, 3, Fade2(Pal::Green, 0.5f + 0.3f * sinf(t * 2)));
}

void DrawBuilding(float cx, float baseY, float w, float h, Color glass, float t, int seed) {
  RR(cx - w / 2, baseY - h, w, h, 0.06f, Mix(glass, BLACK, 0.55f));
  int cols = std::max(2, (int)(w / 16)), rows = std::max(2, (int)(h / 16));
  float cw = (w - 10) / cols, rh = (h - 10) / rows;
  for (int r = 0; r < rows; r++) for (int c = 0; c < cols; c++) {
    bool lit = ((seed * 31 + r * 17 + c * 7) % 5) != 0; float fl = 0.75f + 0.25f * sinf(t * 1.5f + seed + r + c);
    R(cx - w / 2 + 6 + c * cw, baseY - h + 6 + r * rh, cw - 3, rh - 3, lit ? Fade2(glass, fl) : Mix(glass, BLACK, 0.7f));
  }
  R(cx - w / 2, baseY - h - 3, w, 4, Pal::Green);
}
void DrawCampus(float t) {
  DrawRectangleGradientV(0, 0, VW, VH, Color{6, 14, 18, 255}, Color{10, 30, 24, 255});
  for (int i = 0; i < 60; i++) { float x = (float)((i * 211) % VW), y = (float)((i * 97) % 150); DrawPixel((int)x, (int)y, Fade2(RAYWHITE, 0.3f + 0.3f * sinf(t + i))); }
  for (int i = 0; i < 9; i++) DrawBuilding(60 + i * 150.0f, 150, 110, 50 + (float)((i * 37) % 60), Color{40, 110, 100, 255}, t, i);
  R(0, 150, VW, VH - 150, Color{14, 36, 28, 255});
  for (int i = 0; i < 40; i++) { float x = (float)((i * 173) % VW), y = 170 + (float)((i * 59) % 520); DrawCircle((int)x, (int)y, 3, Color{20, 50, 36, 255}); }
}
