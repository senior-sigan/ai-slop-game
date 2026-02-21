#pragma once
#include <raylib.h>
#include <stdbool.h>

// Screen
#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 600

// Limits
#define MAX_REGAS 64
#define MAX_PARTICLES 512
#define MAX_FLOATING_TEXTS 32
#define MAX_BG_PARTICLES 50

// Data counts
#define NUM_REGA_PHRASES 20
#define NUM_REGA_COLORS 5

// Game screens
typedef enum { SCREEN_START, SCREEN_PLAYING, SCREEN_GAMEOVER } GameScreen;

// Rega color theme
typedef struct {
  Color bg;
  Color border;
  Color text;
} RegaColorTheme;

// Rega popup window
typedef struct {
  float x, y, w, h;
  float life, maxLife;
  int phraseIdx;
  int colorIdx;
  float scale;
  float rotation;
  float shakeX, shakeY;
  bool dead;
  bool missed;
  float closeAnim;
  bool active;
} Rega;

// Explosion particle
typedef struct {
  float x, y, vx, vy;
  float life, maxLife;
  float size;
  Color color;
  bool active;
} Particle;

// Floating score text
typedef struct {
  float x, y, vy;
  char text[32];
  Color color;
  float life;
  bool active;
} FloatingText;

// Background ambient particle
typedef struct {
  float x, y;
  float size, speed, alpha;
} BgParticle;

// Full game state
typedef struct {
  GameScreen screen;
  int score, combo, lives;
  float spawnTimer, difficulty, gameTime, screenFlash;
  float shakeTimer, shakeIntensity;

  Rega regas[MAX_REGAS];
  Particle particles[MAX_PARTICLES];
  FloatingText texts[MAX_FLOATING_TEXTS];
  BgParticle bgParticles[MAX_BG_PARTICLES];

  Font fontTitle;  // Press Start 2P — for titles, score, combo, buttons
  Font fontBody;   // Russo One — for body text, rega text, subtitles
  bool fontTitleLoaded;
  bool fontBodyLoaded;
} Game;

// --- Rega functions (rega.c) ---
void SpawnRega(Game* g);
void UpdateRegas(Game* g, float dt);
void DrawRegas(const Game* g);
int CheckRegaClick(Game* g, int mx, int my);  // returns index or -1, marks dead
void KillRega(Game* g, int idx);              // mark rega as dead (closing animation)

// --- Effects functions (effects.c) ---
void InitBgParticles(Game* g);
void SpawnParticles(Game* g, float x, float y, Color color, int count);
void SpawnFloatingText(Game* g, float x, float y, const char* text, Color color);
void UpdateEffects(Game* g, float dt);
void DrawBgParticles(const Game* g);
void DrawParticles(const Game* g);
void DrawFloatingTexts(const Game* g);

// --- Data arrays (defined in rega.c) ---
extern const char* REGA_PHRASES[NUM_REGA_PHRASES];
extern const RegaColorTheme REGA_COLORS[NUM_REGA_COLORS];
