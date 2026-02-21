#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "rlgl.h"

// ---------------------------------------------------------------------------
// Data arrays
// ---------------------------------------------------------------------------

const char* REGA_PHRASES[NUM_REGA_PHRASES] = {
    "РЕГА ОТКРЫТА!", "ЗАКРОЙ МЕНЯ!", "САНЯЯЯ!",   "ААААА!",       "БЛИНБ!",   "РЕГА!!!",  "ПОМОГИТЕ!",
    "ОНА ОТКРЫТА!",  "НЕ УСПЕЕШЬ!",  "Я РЕГА!",   "ЗАКРОЙ!",      "OPEN REG", "РЕГААА!",  "САНЯ ГДЕ?!",
    "АААААААА!",     "БЫСТРЕЕ!",     "РЕГА x999", "НЕ ЗАКРОЕШЬ!", "КАРАУЛ!",  "РЕГА LIVE"};

const RegaColorTheme REGA_COLORS[NUM_REGA_COLORS] = {
    {{0xDD, 0x22, 0x22, 0xFF}, {0xFF, 0x66, 0x44, 0xFF}, WHITE},
    {{0xFF, 0x66, 0x00, 0xFF}, {0xFF, 0xAA, 0x33, 0xFF}, WHITE},
    {{0xCC, 0x00, 0xFF, 0xFF}, {0xEE, 0x66, 0xFF, 0xFF}, WHITE},
    {{0xFF, 0x00, 0x66, 0xFF}, {0xFF, 0x44, 0x99, 0xFF}, WHITE},
    {{0xFF, 0x44, 0x00, 0xFF}, {0xFF, 0x77, 0x33, 0xFF}, {0xFF, 0xFF, 0xEE, 0xFF}},
};

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// Random float in [lo, hi]
static float RandF(float lo, float hi) {
  return lo + (float) rand() / (float) RAND_MAX * (hi - lo);
}

// Draw text helper: uses loaded font when available, plain DrawText otherwise.
// Returns measured width so callers can centre the string.
static int DrawGameText(const Game* g, const char* text, int x, int y, int fontSize, Color color) {
  if (g->fontBodyLoaded) {
    Vector2 size = MeasureTextEx(g->fontBody, text, (float) fontSize, 1);
    DrawTextEx(g->fontBody, text, (Vector2) {(float) x, (float) y}, (float) fontSize, 1, color);
    return (int) size.x;
  }
  DrawText(text, x, y, fontSize, color);
  return MeasureText(text, fontSize);
}

// Measure text helper (no drawing).
static int MeasureGameText(const Game* g, const char* text, int fontSize) {
  if (g->fontBodyLoaded) {
    Vector2 size = MeasureTextEx(g->fontBody, text, (float) fontSize, 1);
    return (int) size.x;
  }
  return MeasureText(text, fontSize);
}

// ---------------------------------------------------------------------------
// SpawnRega
// ---------------------------------------------------------------------------

void SpawnRega(Game* g) {
  // Find first inactive slot
  int slot = -1;
  for (int i = 0; i < MAX_REGAS; i++) {
    if (!g->regas[i].active) {
      slot = i;
      break;
    }
  }
  if (slot < 0) return;  // no free slot

  Rega* r = &g->regas[slot];

  r->w = RandF(120.0f, 200.0f);
  r->h = RandF(70.0f, 110.0f);

  float sw = (float) GetScreenWidth();
  float sh = (float) GetScreenHeight();

  float margin = 20.0f;
  float topMargin = 60.0f;

  r->x = RandF(margin, sw - r->w - margin);
  r->y = RandF(topMargin, sh - r->h - margin);

  float life = 3.0f + RandF(0.0f, 2.0f) - g->difficulty * 0.2f;
  if (life < 1.2f) life = 1.2f;
  r->life = life;
  r->maxLife = life;

  r->phraseIdx = rand() % NUM_REGA_PHRASES;
  r->colorIdx = rand() % NUM_REGA_COLORS;

  r->scale = 0.0f;
  r->rotation = RandF(-0.05f, 0.05f);
  r->shakeX = 0.0f;
  r->shakeY = 0.0f;
  r->dead = false;
  r->missed = false;
  r->closeAnim = 0.0f;
  r->active = true;
}

// ---------------------------------------------------------------------------
// UpdateRegas
// ---------------------------------------------------------------------------

void UpdateRegas(Game* g, float dt) {
  for (int i = 0; i < MAX_REGAS; i++) {
    Rega* r = &g->regas[i];
    if (!r->active) continue;

    if (r->dead) {
      // Closing animation
      r->closeAnim += dt * 5.0f;
      r->scale = 1.0f - r->closeAnim;
      if (r->scale < 0.0f) r->scale = 0.0f;
      if (r->closeAnim >= 1.0f) {
        r->active = false;
      }
      continue;
    }

    // Pop-in animation
    r->scale += dt * 6.0f;
    if (r->scale > 1.0f) r->scale = 1.0f;

    // Countdown
    r->life -= dt;

    // Urgency shake
    float urgency = 1.0f - (r->life / r->maxLife);
    if (urgency > 0.7f) {
      r->shakeX = RandF(-1.0f, 1.0f) * urgency * 8.0f;
      r->shakeY = RandF(-1.0f, 1.0f) * urgency * 8.0f;
    } else {
      r->shakeX = 0.0f;
      r->shakeY = 0.0f;
    }

    // Missed: timer ran out
    if (r->life <= 0.0f) {
      r->missed = true;
    }
  }
}

// ---------------------------------------------------------------------------
// DrawRegas
// ---------------------------------------------------------------------------

void DrawRegas(const Game* g) {
  for (int i = 0; i < MAX_REGAS; i++) {
    const Rega* r = &g->regas[i];
    if (!r->active) continue;

    float s = r->scale;
    if (s <= 0.0f) continue;

    const RegaColorTheme* theme = &REGA_COLORS[r->colorIdx];

    float cx = r->x + r->w * 0.5f + r->shakeX;
    float cy = r->y + r->h * 0.5f + r->shakeY;

    rlPushMatrix();
    rlTranslatef(cx, cy, 0);
    rlRotatef(r->rotation * RAD2DEG, 0, 0, 1);
    rlScalef(s, s, 1);
    rlTranslatef(-r->w * 0.5f, -r->h * 0.5f, 0);

    // All drawing below uses local coords: (0,0) is top-left of the rega window

    // --- 1. Dynamic urgency glow ---
    {
      float urgency = r->dead ? 0.0f : 1.0f - (r->life / r->maxLife);
      float glowSize = 10.0f + urgency * 20.0f;
      for (int layer = 3; layer >= 1; layer--) {
        float expand = glowSize * (float) layer / 3.0f;
        unsigned char alpha = (unsigned char) (30.0f * urgency / (float) layer + 15.0f / (float) layer);
        DrawRectangleRounded((Rectangle) {-expand, -expand, r->w + expand * 2.0f, r->h + expand * 2.0f}, 0.08f, 6,
                             (Color) {theme->bg.r, theme->bg.g, theme->bg.b, alpha});
      }
    }

    // --- 2. Window body ---
    DrawRectangleRounded((Rectangle) {0, 0, r->w, r->h}, 0.08f, 6, theme->bg);

    // --- 3. Title bar ---
    {
      Color titleCol = theme->border;
      DrawRectangle(0, 0, (int) r->w, 24, titleCol);
      DrawRectangleRounded((Rectangle) {0, 0, r->w, 24.0f}, 0.25f, 4, titleCol);
    }

    // --- 4. Close button [X] ---
    {
      float btnSz = 16.0f;
      float btnX = r->w - btnSz - 4.0f;
      float btnY = 4.0f;
      DrawRectangle((int) btnX, (int) btnY, (int) btnSz, (int) btnSz, (Color) {0xDD, 0x22, 0x22, 0xFF});
      float pad = 3.0f;
      DrawLineEx((Vector2) {btnX + pad, btnY + pad}, (Vector2) {btnX + btnSz - pad, btnY + btnSz - pad}, 2.0f, WHITE);
      DrawLineEx((Vector2) {btnX + btnSz - pad, btnY + pad}, (Vector2) {btnX + pad, btnY + btnSz - pad}, 2.0f, WHITE);
    }

    // --- 5. "rega.exe" in title bar ---
    {
      int fontSize = 12;
      DrawGameText(g, "rega.exe", 6, 5, fontSize, WHITE);
    }

    // --- 6. Phrase text centred in body ---
    {
      int fontSize = 16;
      const char* phrase = REGA_PHRASES[r->phraseIdx];
      int tw = MeasureGameText(g, phrase, fontSize);
      float bodyTop = 24.0f;
      float bodyH = r->h - 24.0f - 6.0f;
      int tx = (int) ((r->w - (float) tw) * 0.5f);
      int ty = (int) (bodyTop + (bodyH - (float) fontSize) * 0.5f);
      DrawGameText(g, phrase, tx, ty, fontSize, theme->text);
    }

    // --- 7. Life bar at bottom ---
    {
      float barW = r->w - 8.0f;
      float barX = 4.0f;
      float barY = r->h - 6.0f - 3.0f;
      DrawRectangle((int) barX, (int) barY, (int) barW, 6, (Color) {30, 30, 30, 200});
      float pct = r->life / r->maxLife;
      if (pct < 0.0f) pct = 0.0f;
      Color barCol;
      if (pct > 0.5f)
        barCol = GREEN;
      else if (pct > 0.25f)
        barCol = YELLOW;
      else
        barCol = RED;
      DrawRectangle((int) barX, (int) barY, (int) (barW * pct), 6, barCol);
    }

    // --- 8. Flashing border when urgent ---
    {
      float urgency = 1.0f - (r->life / r->maxLife);
      if (urgency > 0.7f && sinf((float) GetTime() * 20.0f) > 0.0f) {
        DrawRectangleRoundedLines((Rectangle) {0, 0, r->w, r->h}, 0.08f, 6, WHITE);
      }
    }

    rlPopMatrix();
  }
}

// ---------------------------------------------------------------------------
// CheckRegaClick
// ---------------------------------------------------------------------------

int CheckRegaClick(Game* g, int mx, int my) {
  // Iterate from last to first (topmost drawn last)
  for (int i = MAX_REGAS - 1; i >= 0; i--) {
    Rega* r = &g->regas[i];
    if (!r->active || r->dead) continue;

    // Account for scale: bounds are centred
    float cx = r->x + r->w * 0.5f + r->shakeX;
    float cy = r->y + r->h * 0.5f + r->shakeY;
    float sw = r->w * r->scale;
    float sh = r->h * r->scale;
    float dx = cx - sw * 0.5f;
    float dy = cy - sh * 0.5f;

    if ((float) mx >= dx && (float) mx <= dx + sw && (float) my >= dy && (float) my <= dy + sh) {
      return i;
    }
  }
  return -1;
}

// ---------------------------------------------------------------------------
// KillRega
// ---------------------------------------------------------------------------

void KillRega(Game* g, int idx) {
  if (idx < 0 || idx >= MAX_REGAS) return;
  g->regas[idx].dead = true;
  g->regas[idx].closeAnim = 0.0f;
}
