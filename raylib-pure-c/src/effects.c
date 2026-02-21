#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"

// ---------------------------------------------------------------------------
// Background particles
// ---------------------------------------------------------------------------

void InitBgParticles(Game* g) {
  for (int i = 0; i < MAX_BG_PARTICLES; i++) {
    BgParticle* bp = &g->bgParticles[i];
    bp->x = (float) GetRandomValue(0, GetScreenWidth());
    bp->y = (float) GetRandomValue(0, GetScreenHeight());
    bp->size = 0.5f + (float) GetRandomValue(0, 2000) / 1000.0f;  // 0.5 - 2.5
    bp->speed = 0.1f + (float) GetRandomValue(0, 200) / 1000.0f;  // 0.1 - 0.3
    bp->alpha = 0.1f + (float) GetRandomValue(0, 300) / 1000.0f;  // 0.1 - 0.4
  }
}

// ---------------------------------------------------------------------------
// Explosion particles
// ---------------------------------------------------------------------------

void SpawnParticles(Game* g, float x, float y, Color color, int count) {
  int spawned = 0;
  for (int i = 0; i < MAX_PARTICLES && spawned < count; i++) {
    Particle* p = &g->particles[i];
    if (p->active) continue;

    p->active = true;
    p->x = x;
    p->y = y;
    // vx, vy in range -150 .. 150  (random -0.5..0.5 * 300)
    p->vx = ((float) GetRandomValue(-500, 500) / 1000.0f) * 300.0f;
    p->vy = ((float) GetRandomValue(-500, 500) / 1000.0f) * 300.0f;
    p->maxLife = 0.5f + (float) GetRandomValue(0, 500) / 1000.0f;  // 0.5 - 1.0
    p->life = p->maxLife;
    p->size = (float) GetRandomValue(2, 8);
    p->color = color;

    spawned++;
  }
}

// ---------------------------------------------------------------------------
// Floating text
// ---------------------------------------------------------------------------

void SpawnFloatingText(Game* g, float x, float y, const char* text, Color color) {
  for (int i = 0; i < MAX_FLOATING_TEXTS; i++) {
    FloatingText* ft = &g->texts[i];
    if (ft->active) continue;

    ft->active = true;
    ft->x = x;
    ft->y = y;
    ft->vy = -80.0f;
    ft->life = 1.0f;
    ft->color = color;
    snprintf(ft->text, sizeof(ft->text), "%s", text);
    break;
  }
}

// ---------------------------------------------------------------------------
// Update all three effect systems
// ---------------------------------------------------------------------------

void UpdateEffects(Game* g, float dt) {
  // --- Background particles: float upward, wrap at top ---
  for (int i = 0; i < MAX_BG_PARTICLES; i++) {
    BgParticle* bp = &g->bgParticles[i];
    bp->y -= bp->speed;
    if (bp->y < 0.0f) {
      bp->y = (float) GetScreenHeight();
      bp->x = (float) GetRandomValue(0, GetScreenWidth());
    }
  }

  // --- Explosion particles: velocity + gravity, fade out ---
  for (int i = 0; i < MAX_PARTICLES; i++) {
    Particle* p = &g->particles[i];
    if (!p->active) continue;

    p->x += p->vx * dt;
    p->y += p->vy * dt;
    p->vy += 400.0f * dt;  // gravity
    p->life -= dt;

    if (p->life <= 0.0f) {
      p->active = false;
    }
  }

  // --- Floating texts: rise upward, fade ---
  for (int i = 0; i < MAX_FLOATING_TEXTS; i++) {
    FloatingText* ft = &g->texts[i];
    if (!ft->active) continue;

    ft->y += ft->vy * dt;
    ft->life -= dt * 1.5f;

    if (ft->life <= 0.0f) {
      ft->active = false;
    }
  }
}

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------

void DrawBgParticles(const Game* g) {
  for (int i = 0; i < MAX_BG_PARTICLES; i++) {
    const BgParticle* bp = &g->bgParticles[i];
    unsigned char a = (unsigned char) (bp->alpha * 255.0f);
    Color c = (Color) {0xff, 0x33, 0x33, a};  // #ff3333
    DrawCircle((int) bp->x, (int) bp->y, bp->size, c);
  }
}

void DrawParticles(const Game* g) {
  for (int i = 0; i < MAX_PARTICLES; i++) {
    const Particle* p = &g->particles[i];
    if (!p->active) continue;

    float alpha = (p->maxLife > 0.0f) ? (p->life / p->maxLife) : 0.0f;
    if (alpha < 0.0f) alpha = 0.0f;

    Color c = p->color;
    c.a = (unsigned char) (alpha * 255.0f);

    DrawRectangle((int) (p->x - p->size * 0.5f), (int) (p->y - p->size * 0.5f), (int) p->size, (int) p->size, c);
  }
}

void DrawFloatingTexts(const Game* g) {
  for (int i = 0; i < MAX_FLOATING_TEXTS; i++) {
    const FloatingText* ft = &g->texts[i];
    if (!ft->active) continue;

    float alpha = ft->life;
    if (alpha < 0.0f) alpha = 0.0f;

    Color c = ft->color;
    c.a = (unsigned char) (alpha * 255.0f);

    float fontSize = 16.0f + (1.0f - ft->life) * 10.0f;

    if (g->fontBodyLoaded) {
      Vector2 size = MeasureTextEx(g->fontBody, ft->text, fontSize, 1);
      Vector2 pos = {ft->x - size.x * 0.5f, ft->y - size.y * 0.5f};
      DrawTextEx(g->fontBody, ft->text, pos, fontSize, 1, c);
    } else {
      int fs = (int) fontSize;
      int tw = MeasureText(ft->text, fs);
      DrawText(ft->text, (int) (ft->x - tw * 0.5f), (int) ft->y, fs, c);
    }
  }
}
