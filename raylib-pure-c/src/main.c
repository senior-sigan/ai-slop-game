#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"

static Game game = {0};

/* ------------------------------------------------------------------ */
/*  Helper: draw body text centered at (x, y) — uses Russo One        */
/* ------------------------------------------------------------------ */
static void DrawGameText(const Game* g, const char* text, float x, float y, float fontSize, Color color) {
  Font f = g->fontBodyLoaded ? g->fontBody : GetFontDefault();
  Vector2 size = MeasureTextEx(f, text, fontSize, 1);
  DrawTextEx(f, text, (Vector2) {x - size.x / 2.0f, y - size.y / 2.0f}, fontSize, 1, color);
}

/* ------------------------------------------------------------------ */
/*  Helper: draw title text centered at (x, y) — uses Press Start 2P  */
/* ------------------------------------------------------------------ */
static void DrawTitleText(const Game* g, const char* text, float x, float y, float fontSize, Color color) {
  Font f = g->fontTitleLoaded ? g->fontTitle : GetFontDefault();
  Vector2 size = MeasureTextEx(f, text, fontSize, 1);
  DrawTextEx(f, text, (Vector2) {x - size.x / 2.0f, y - size.y / 2.0f}, fontSize, 1, color);
}

/* ------------------------------------------------------------------ */
/*  Helper: draw a clickable button, returns true on click            */
/* ------------------------------------------------------------------ */
static bool DrawButton(const Game* g, const char* text, float cx, float cy, float fontSize, Color bgColor) {
  /* Auto-size button to fit text with padding */
  Font f = g->fontTitleLoaded ? g->fontTitle : GetFontDefault();
  Vector2 textSize = MeasureTextEx(f, text, fontSize, 1);
  float padX = 32.0f;
  float padY = 20.0f;
  float w = textSize.x + padX * 2;
  float h = textSize.y + padY * 2;

  Rectangle rect = {cx - w / 2.0f, cy - h / 2.0f, w, h};
  bool hover = CheckCollisionPointRec(GetMousePosition(), rect);

  unsigned char rr = (unsigned char) (bgColor.r + (hover ? 30 : 0));
  unsigned char gg = (unsigned char) (bgColor.g + (hover ? 30 : 0));
  unsigned char bb = (unsigned char) (bgColor.b + (hover ? 30 : 0));
  if (rr < bgColor.r) rr = 255;
  if (gg < bgColor.g) gg = 255;
  if (bb < bgColor.b) bb = 255;

  Color c = {rr, gg, bb, 255};
  /* Button glow */
  DrawRectangleRounded((Rectangle) {rect.x - 4, rect.y - 4, rect.width + 8, rect.height + 8}, 0.1f, 6,
                       (Color) {bgColor.r, bgColor.g, bgColor.b, 50});
  DrawRectangleRec(rect, c);
  DrawRectangleLinesEx(rect, 2.0f, WHITE);
  DrawTitleText(g, text, cx, cy, fontSize, WHITE);

  return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

/* ------------------------------------------------------------------ */
/*  Start the game (reset all state)                                  */
/* ------------------------------------------------------------------ */
static void StartGame(Game* g) {
  g->score = 0;
  g->combo = 0;
  g->lives = 3;
  g->gameTime = 0.0f;
  g->difficulty = 1.0f;
  g->spawnTimer = 0.0f;
  g->screenFlash = 0.0f;
  g->shakeTimer = 0.0f;
  g->shakeIntensity = 0.0f;

  for (int i = 0; i < MAX_REGAS; i++) g->regas[i].active = false;
  for (int i = 0; i < MAX_PARTICLES; i++) g->particles[i].active = false;
  for (int i = 0; i < MAX_FLOATING_TEXTS; i++) g->texts[i].active = false;

  g->screen = SCREEN_PLAYING;
}

/* ------------------------------------------------------------------ */
/*  UpdateGame – gameplay logic per frame                             */
/* ------------------------------------------------------------------ */
static void UpdateGame(Game* g, float dt) {
  /* 1. Advance time & difficulty */
  g->gameTime += dt;
  g->difficulty = 1.0f + g->gameTime / 15.0f;

  /* 2. Spawning */
  g->spawnTimer += dt;
  float interval = 2.0f - g->difficulty * 0.12f;
  if (interval < 0.4f) interval = 0.4f;

  if (g->spawnTimer >= interval) {
    SpawnRega(g);
    g->spawnTimer = 0.0f;

    if (g->difficulty > 3.0f && (float) GetRandomValue(0, 99) / 100.0f < 0.3f) {
      SpawnRega(g);
    }
    if (g->difficulty > 6.0f && (float) GetRandomValue(0, 99) / 100.0f < 0.2f) {
      SpawnRega(g);
    }
  }

  /* 3. Update regas */
  UpdateRegas(g, dt);

  /* 4. Check for missed regas */
  for (int i = 0; i < MAX_REGAS; i++) {
    if (g->regas[i].active && g->regas[i].missed) {
      g->lives--;
      g->combo = 0;
      g->screenFlash = 0.3f;

      float cx = g->regas[i].x + g->regas[i].w / 2.0f;
      float cy = g->regas[i].y + g->regas[i].h / 2.0f;
      SpawnParticles(g, cx, cy, RED, 20);
      SpawnFloatingText(g, cx, cy,
                        "\xD0\x9F\xD0\xA0\xD0\x9E\xD0\x9F"
                        "\xD0\xA3\xD0\xA9\xD0\x95\xD0\x9D\xD0\x90!",
                        RED); /* "ПРОПУЩЕНА!" */
      g->regas[i].active = false;

      if (g->lives <= 0) {
        g->screen = SCREEN_GAMEOVER;
        return;
      }
    }
  }

  /* 5. Mouse click */
  if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    int idx = CheckRegaClick(g, GetMouseX(), GetMouseY());
    if (idx >= 0) {
      KillRega(g, idx);
      g->combo++;
      int points = 10 * g->combo;
      g->score += points;

      float cx = g->regas[idx].x + g->regas[idx].w / 2.0f;
      float cy = g->regas[idx].y + g->regas[idx].h / 2.0f;
      Color regaColor = REGA_COLORS[g->regas[idx].colorIdx].bg;
      SpawnParticles(g, cx, cy, regaColor, 15);

      char buf[32];
      snprintf(buf, sizeof(buf), "+%d", points);
      SpawnFloatingText(g, cx, cy, buf, YELLOW);

      g->screenFlash = 0.15f;
      g->shakeTimer = 0.15f;
      g->shakeIntensity = 4.0f;
    } else {
      g->combo = 0;
    }
  }

  /* 6. Screen flash decay */
  if (g->screenFlash > 0.0f) {
    g->screenFlash -= dt * 2.0f;
    if (g->screenFlash < 0.0f) g->screenFlash = 0.0f;
  }

  /* 7. Shake decay */
  if (g->shakeTimer > 0.0f) {
    g->shakeTimer -= dt;
    if (g->shakeTimer < 0.0f) g->shakeTimer = 0.0f;
  }
}

/* ------------------------------------------------------------------ */
/*  DrawGame – render gameplay frame                                  */
/* ------------------------------------------------------------------ */
static void DrawGame(const Game* g) {
  float sw = (float) GetScreenWidth();
  float sh = (float) GetScreenHeight();

  /* Regas, particles, floating texts */
  DrawRegas(g);
  DrawParticles(g);
  DrawFloatingTexts(g);

  /* Screen flash overlay */
  if (g->screenFlash > 0.0f) {
    unsigned char a = (unsigned char) (g->screenFlash * 255.0f);
    if (a > 255) a = 255;
    Color flashColor = (g->lives > 0) ? (Color) {255, 255, 255, a} : (Color) {255, 0, 0, a};
    DrawRectangle(0, 0, (int) sw, (int) sh, flashColor);
  }

  /* HUD – Score (top center) */
  DrawTitleText(g,
                "\xD0\xA0\xD0\x95\xD0\x93\xD0\x98 "
                "\xD0\x97\xD0\x90\xD0\x9A\xD0\xA0\xD0\xAB\xD0\xA2\xD0\xAB",
                sw / 2.0f, 25.0f, 16, (Color) {200, 200, 200, 255}); /* "РЕГИ ЗАКРЫТЫ" */

  char scoreBuf[32];
  snprintf(scoreBuf, sizeof(scoreBuf), "%d", g->score);

  /* Score glow: outer → inner → main */
  DrawTitleText(g, scoreBuf, sw / 2.0f, 50.0f, 38, (Color) {255, 50, 50, 30});
  DrawTitleText(g, scoreBuf, sw / 2.0f, 50.0f, 35, (Color) {255, 50, 50, 80});
  DrawTitleText(g, scoreBuf, sw / 2.0f, 50.0f, 32, (Color) {255, 50, 50, 255});

  /* HUD – Lives (top right) as heart shapes */
  for (int i = 0; i < g->lives; i++) {
    float hx = sw - 30.0f - i * 34.0f;
    float hy = 25.0f;
    float r = 6.0f;
    /* Two circles for the top bumps */
    DrawCircle((int) (hx - r), (int) (hy - r * 0.2f), r, RED);
    DrawCircle((int) (hx + r), (int) (hy - r * 0.2f), r, RED);
    /* Triangle pointing down for the bottom */
    DrawTriangle((Vector2) {hx - r * 1.9f, hy + r * 0.1f}, (Vector2) {hx, hy + r * 2.2f},
                 (Vector2) {hx + r * 1.9f, hy + r * 0.1f}, RED);
    /* Glow behind */
    DrawCircle((int) (hx - r), (int) (hy - r * 0.2f), r + 3, (Color) {255, 0, 0, 40});
    DrawCircle((int) (hx + r), (int) (hy - r * 0.2f), r + 3, (Color) {255, 0, 0, 40});
  }

  /* HUD – Combo (top left) */
  if (g->combo > 1) {
    char comboBuf[32];
    snprintf(comboBuf, sizeof(comboBuf), "COMBO x%d", g->combo);
    DrawTitleText(g, comboBuf, 80.0f, 25.0f, 25, (Color) {255, 200, 0, 40}); /* combo glow */
    DrawTitleText(g, comboBuf, 80.0f, 25.0f, 22, YELLOW);
  }

  /* HUD – Difficulty / timer bar (bottom) */
  {
    float pct = 100.0f - (g->difficulty - 1.0f) * 8.0f;
    if (pct < 0.0f) pct = 0.0f;
    if (pct > 100.0f) pct = 100.0f;
    float barW = sw * (pct / 100.0f);
    DrawRectangle(0, (int) (sh - 8), (int) (barW + 4), 10, (Color) {220, 50, 50, 50}); /* glow */
    DrawRectangle(0, (int) (sh - 6), (int) barW, 6, (Color) {220, 50, 50, 200});
  }
}

/* ------------------------------------------------------------------ */
/*  Start screen                                                      */
/* ------------------------------------------------------------------ */
static void DrawStartScreen(Game* g) {
  float sw = (float) GetScreenWidth();
  float sh = (float) GetScreenHeight();

  /* Pulsing title */
  float pulse = 1.0f + 0.05f * sinf((float) GetTime() * 3.0f);
  float titleSize = 48.0f * pulse;

  /* Glow layers: outer → inner → main */
  DrawTitleText(g,
                "\xD0\x97\xD0\x90\xD0\x9A\xD0\xA0\xD0\x9E\xD0\x99 "
                "\xD0\xA0\xD0\x95\xD0\x93\xD0\xA3!",
                sw / 2.0f, sh * 0.22f, titleSize + 6, (Color) {255, 50, 50, 30}); /* outer glow */
  DrawTitleText(g,
                "\xD0\x97\xD0\x90\xD0\x9A\xD0\xA0\xD0\x9E\xD0\x99 "
                "\xD0\xA0\xD0\x95\xD0\x93\xD0\xA3!",
                sw / 2.0f, sh * 0.22f, titleSize + 3, (Color) {255, 50, 50, 60}); /* inner glow */
  DrawTitleText(g,
                "\xD0\x97\xD0\x90\xD0\x9A\xD0\xA0\xD0\x9E\xD0\x99 "
                "\xD0\xA0\xD0\x95\xD0\x93\xD0\xA3!",
                sw / 2.0f, sh * 0.22f, titleSize, RED); /* "ЗАКРОЙ РЕГУ!" */

  /* Subtitle */
  DrawGameText(g,
               "\xD0\xA0\xD0\xB5\xD0\xB3\xD0\xB8 "
               "\xD0\xBE\xD1\x82\xD0\xBA\xD1\x80\xD1\x8B\xD0\xB2"
               "\xD0\xB0\xD1\x8E\xD1\x82\xD1\x81\xD1\x8F!",
               sw / 2.0f, sh * 0.35f, 18, (Color) {200, 200, 200, 255}); /* "Реги открываются!" */
  DrawGameText(g,
               "\xD0\x9A\xD0\xBB\xD0\xB8\xD0\xBA\xD0\xB0\xD0\xB9 "
               "\xD0\xBF\xD0\xBE \xD0\xBD\xD0\xB8\xD0\xBC, "
               "\xD1\x87\xD1\x82\xD0\xBE\xD0\xB1\xD1\x8B "
               "\xD0\xB7\xD0\xB0\xD0\xBA\xD1\x80\xD1\x8B\xD1\x82\xD1\x8C!",
               sw / 2.0f, sh * 0.40f, 16, (Color) {180, 180, 180, 255});
  /* "Кликай по ним, чтобы закрыть!" */
  DrawGameText(g,
               "\xD0\x9D\xD0\xB5 \xD0\xB4\xD0\xB0\xD0\xB9 "
               "\xD1\x80\xD0\xB5\xD0\xB3\xD0\xB0\xD0\xBC "
               "\xD0\xB7\xD0\xB0\xD0\xBF\xD0\xBE\xD0\xBB\xD0\xBD"
               "\xD0\xB8\xD1\x82\xD1\x8C "
               "\xD1\x8D\xD0\xBA\xD1\x80\xD0\xB0\xD0\xBD!",
               sw / 2.0f, sh * 0.45f, 16, (Color) {180, 180, 180, 255});
  /* "Не дай регам заполнить экран!" */

  /* Instructions */
  DrawGameText(g,
               "\xD0\x9A\xD0\x9B\xD0\x98\xD0\x9A = "
               "\xD0\x97\xD0\x90\xD0\x9A\xD0\xA0\xD0\xAB\xD0\xA2\xD0\xAC "
               "\xD0\xA0\xD0\x95\xD0\x93\xD0\xA3",
               sw / 2.0f, sh * 0.55f, 14, (Color) {150, 150, 150, 255});
  /* "КЛИК = ЗАКРЫТЬ РЕГУ" */
  DrawGameText(g,
               "\xD0\x9F\xD0\xA0\xD0\x9E\xD0\x9F\xD0\xA3\xD0\xA1"
               "\xD0\xA2\xD0\x98\xD0\x9B = "
               "\xD0\x9F\xD0\x9E\xD0\xA2\xD0\x95\xD0\xA0\xD0\xAF\xD0\x9B "
               "\xD0\x96\xD0\x98\xD0\x97\xD0\x9D\xD0\xAC",
               sw / 2.0f, sh * 0.60f, 14, (Color) {150, 150, 150, 255});
  /* "ПРОПУСТИЛ = ПОТЕРЯЛ ЖИЗНЬ" */
  DrawGameText(g,
               "\xD0\x9A\xD0\x9E\xD0\x9C\xD0\x91\xD0\x9E = "
               "\xD0\x91\xD0\x9E\xD0\x9B\xD0\xAC\xD0\xA8\xD0\x95 "
               "\xD0\x9E\xD0\xA7\xD0\x9A\xD0\x9E\xD0\x92",
               sw / 2.0f, sh * 0.65f, 14, (Color) {150, 150, 150, 255});
  /* "КОМБО = БОЛЬШЕ ОЧКОВ" */

  /* Button */
  if (DrawButton(g,
                 "\xD0\x97\xD0\x90\xD0\x9A\xD0\xA0\xD0\xAB\xD0\x92"
                 "\xD0\x90\xD0\xA2\xD0\xAC!", /* "ЗАКРЫВАТЬ!" */
                 sw / 2.0f, sh * 0.78f, 16, (Color) {200, 30, 30, 255})) {
    StartGame(g);
  }
}

/* ------------------------------------------------------------------ */
/*  Game Over screen                                                  */
/* ------------------------------------------------------------------ */
static void DrawGameOverScreen(Game* g) {
  float sw = (float) GetScreenWidth();
  float sh = (float) GetScreenHeight();

  /* Title */
  DrawTitleText(g,
                "\xD0\xA0\xD0\x95\xD0\x93\xD0\x90 "
                "\xD0\x9E\xD0\xA2\xD0\x9A\xD0\xA0\xD0\xAB\xD0\xA2"
                "\xD0\x90!",
                sw / 2.0f, sh * 0.25f, 48, RED); /* "РЕГА ОТКРЫТА!" */

  /* Score */
  char buf[64];
  snprintf(buf, sizeof(buf),
           "\xD0\x97\xD0\x90\xD0\x9A\xD0\xA0\xD0\xAB\xD0\xA2\xD0\x9E "
           "\xD0\xA0\xD0\x95\xD0\x93: %d",
           game.score); /* "ЗАКРЫТО РЕГ: %d" */
  DrawTitleText(g, buf, sw / 2.0f, sh * 0.40f, 28, YELLOW);

  /* Subtitle */
  DrawGameText(g,
               "\xD0\xA1\xD0\x90\xD0\x9D\xD0\xAF "
               "\xD0\x9D\xD0\x90\xD0\x94\xD0\x9E "
               "\xD0\xA0\xD0\x95\xD0\x93\xD0\xA3 "
               "\xD0\x97\xD0\x90\xD0\x9A\xD0\xA0\xD0\xAB\xD0\xA2\xD0\xAC",
               sw / 2.0f, sh * 0.52f, 16, (Color) {120, 120, 120, 255});
  /* "САНЯ НАДО РЕГУ ЗАКРЫТЬ" */

  /* Button */
  if (DrawButton(g,
                 "\xD0\x95\xD0\xA9\xD0\x81 "
                 "\xD0\xA0\xD0\x90\xD0\x97!", /* "ЕЩЁ РАЗ!" */
                 sw / 2.0f, sh * 0.68f, 16, (Color) {200, 30, 30, 255})) {
    StartGame(g);
  }
}

/* ------------------------------------------------------------------ */
/*  Font loading with Cyrillic support                                */
/* ------------------------------------------------------------------ */
static void LoadGameFont(Game* g) {
  int codepoints[512];
  int cpCount = 0;
  /* ASCII 32-126 */
  for (int i = 32; i < 127; i++) codepoints[cpCount++] = i;
  /* Cyrillic block U+0400 - U+04FF */
  for (int i = 0x0400; i <= 0x04FF; i++) codepoints[cpCount++] = i;

  /* Press Start 2P — pixel title font */
  if (FileExists("src/fonts/PressStart2P-Regular.ttf")) {
    g->fontTitle = LoadFontEx("src/fonts/PressStart2P-Regular.ttf", 40, codepoints, cpCount);
  } else if (FileExists("fonts/PressStart2P-Regular.ttf")) {
    g->fontTitle = LoadFontEx("fonts/PressStart2P-Regular.ttf", 40, codepoints, cpCount);
  }
  if (g->fontTitle.glyphCount > 0) {
    SetTextureFilter(g->fontTitle.texture, TEXTURE_FILTER_POINT);
    g->fontTitleLoaded = true;
  }

  /* Russo One — body font, fall back to system font */
  if (FileExists("src/fonts/RussoOne-Regular.ttf")) {
    g->fontBody = LoadFontEx("src/fonts/RussoOne-Regular.ttf", 40, codepoints, cpCount);
  } else if (FileExists("fonts/RussoOne-Regular.ttf")) {
    g->fontBody = LoadFontEx("fonts/RussoOne-Regular.ttf", 40, codepoints, cpCount);
  } else if (FileExists("/System/Library/Fonts/Supplemental/Arial.ttf")) {
    g->fontBody = LoadFontEx("/System/Library/Fonts/Supplemental/Arial.ttf", 40, codepoints, cpCount);
  }
  if (g->fontBody.glyphCount > 0) {
    SetTextureFilter(g->fontBody.texture, TEXTURE_FILTER_BILINEAR);
    g->fontBodyLoaded = true;
  }
}

/* ------------------------------------------------------------------ */
/*  main                                                              */
/* ------------------------------------------------------------------ */
int main(void) {
  InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT,
             "\xD0\x97\xD0\x90\xD0\x9A\xD0\xA0\xD0\x9E\xD0\x99 "
             "\xD0\xA0\xD0\x95\xD0\x93\xD0\xA3!"); /* "ЗАКРОЙ РЕГУ!" */
  SetWindowState(FLAG_WINDOW_RESIZABLE);
  SetTargetFPS(60);

  LoadGameFont(&game);
  InitBgParticles(&game);
  game.screen = SCREEN_START;

  while (!WindowShouldClose()) {
    float dt = GetFrameTime();

    BeginDrawing();
    ClearBackground((Color) {10, 10, 15, 255});

    /* Background particles are always visible */
    DrawBgParticles(&game);
    UpdateEffects(&game, dt);

    /* Screen shake: wrap content in Camera2D if shaking */
    bool shaking = game.shakeTimer > 0.0f;
    if (shaking) {
      float ox = (float) GetRandomValue(-1, 1) * game.shakeIntensity;
      float oy = (float) GetRandomValue(-1, 1) * game.shakeIntensity;
      Camera2D cam = {0};
      cam.offset = (Vector2) {ox, oy};
      cam.target = (Vector2) {0, 0};
      cam.zoom = 1.0f;
      BeginMode2D(cam);
    }

    switch (game.screen) {
      case SCREEN_START:
        DrawStartScreen(&game);
        break;
      case SCREEN_PLAYING:
        UpdateGame(&game, dt);
        DrawGame(&game);
        break;
      case SCREEN_GAMEOVER:
        DrawGameOverScreen(&game);
        break;
    }

    if (shaking) {
      EndMode2D();
    }

    EndDrawing();

    /* Screenshot on Enter (must be after EndDrawing on macOS/Metal) */
    if (IsKeyPressed(KEY_ENTER)) {
      TakeScreenshot("screen.png");
    }
  }

  if (game.fontTitleLoaded) UnloadFont(game.fontTitle);
  if (game.fontBodyLoaded) UnloadFont(game.fontBody);
  CloseWindow();

  return 0;
}
