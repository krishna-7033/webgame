#include <SDL2/SDL.h>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

// ── Sound effects via Web Audio API (synthesized, no files needed) ──────────
#ifdef __EMSCRIPTEN__

EM_JS(void, snd_init, (), {
    if (window._sndCtx) return;
    window._sndCtx = new (window.AudioContext || window.webkitAudioContext)();
});

EM_JS(void, snd_shoot, (), {
    var ctx = window._sndCtx; if (!ctx) return;
    var o = ctx.createOscillator();
    var g = ctx.createGain();
    o.type = 'square';
    o.frequency.setValueAtTime(880, ctx.currentTime);
    o.frequency.exponentialRampToValueAtTime(440, ctx.currentTime + 0.1);
    g.gain.setValueAtTime(0.15, ctx.currentTime);
    g.gain.exponentialRampToValueAtTime(0.001, ctx.currentTime + 0.1);
    o.connect(g); g.connect(ctx.destination);
    o.start(ctx.currentTime); o.stop(ctx.currentTime + 0.1);
});

EM_JS(void, snd_explosion, (), {
    var ctx = window._sndCtx; if (!ctx) return;
    var buf = ctx.createBuffer(1, ctx.sampleRate * 0.3, ctx.sampleRate);
    var data = buf.getChannelData(0);
    for (var i = 0; i < data.length; i++) {
        data[i] = (Math.random() * 2 - 1) * (1 - i / data.length);
    }
    var src = ctx.createBufferSource();
    var g = ctx.createGain();
    src.buffer = buf;
    g.gain.setValueAtTime(0.2, ctx.currentTime);
    g.gain.exponentialRampToValueAtTime(0.001, ctx.currentTime + 0.3);
    src.connect(g); g.connect(ctx.destination);
    src.start(ctx.currentTime);
});

EM_JS(void, snd_player_hit, (), {
    var ctx = window._sndCtx; if (!ctx) return;
    var buf = ctx.createBuffer(1, ctx.sampleRate * 0.5, ctx.sampleRate);
    var data = buf.getChannelData(0);
    for (var i = 0; i < data.length; i++) {
        data[i] = (Math.random() * 2 - 1) * Math.pow(1 - i / data.length, 2);
    }
    var src = ctx.createBufferSource();
    var g = ctx.createGain();
    src.buffer = buf;
    g.gain.setValueAtTime(0.3, ctx.currentTime);
    g.gain.exponentialRampToValueAtTime(0.001, ctx.currentTime + 0.5);
    src.connect(g); g.connect(ctx.destination);
    src.start(ctx.currentTime);
});

EM_JS(void, snd_gameover, (), {
    var ctx = window._sndCtx; if (!ctx) return;
    var t = ctx.currentTime;
    for (var i = 0; i < 4; i++) {
        var o = ctx.createOscillator();
        var g = ctx.createGain();
        o.type = 'sawtooth';
        o.frequency.setValueAtTime(300 - i * 60, t + i * 0.2);
        g.gain.setValueAtTime(0.15, t + i * 0.2);
        g.gain.exponentialRampToValueAtTime(0.001, t + i * 0.2 + 0.2);
        o.connect(g); g.connect(ctx.destination);
        o.start(t + i * 0.2); o.stop(t + i * 0.2 + 0.2);
    }
});

EM_JS(void, snd_victory, (), {
    var ctx = window._sndCtx; if (!ctx) return;
    var notes = [523, 659, 784, 1047];
    var t = ctx.currentTime;
    for (var i = 0; i < 4; i++) {
        var o = ctx.createOscillator();
        var g = ctx.createGain();
        o.type = 'square';
        o.frequency.setValueAtTime(notes[i], t + i * 0.15);
        g.gain.setValueAtTime(0.12, t + i * 0.15);
        g.gain.exponentialRampToValueAtTime(0.001, t + i * 0.15 + 0.2);
        o.connect(g); g.connect(ctx.destination);
        o.start(t + i * 0.15); o.stop(t + i * 0.15 + 0.2);
    }
});

EM_JS(void, snd_levelup, (), {
    var ctx = window._sndCtx; if (!ctx) return;
    var t = ctx.currentTime;
    var o = ctx.createOscillator();
    var g = ctx.createGain();
    o.type = 'triangle';
    o.frequency.setValueAtTime(440, t);
    o.frequency.exponentialRampToValueAtTime(880, t + 0.15);
    g.gain.setValueAtTime(0.15, t);
    g.gain.exponentialRampToValueAtTime(0.001, t + 0.25);
    o.connect(g); g.connect(ctx.destination);
    o.start(t); o.stop(t + 0.25);
});

EM_JS(void, snd_alien_shoot, (), {
    var ctx = window._sndCtx; if (!ctx) return;
    var o = ctx.createOscillator();
    var g = ctx.createGain();
    o.type = 'sawtooth';
    o.frequency.setValueAtTime(200, ctx.currentTime);
    o.frequency.exponentialRampToValueAtTime(100, ctx.currentTime + 0.15);
    g.gain.setValueAtTime(0.08, ctx.currentTime);
    g.gain.exponentialRampToValueAtTime(0.001, ctx.currentTime + 0.15);
    o.connect(g); g.connect(ctx.destination);
    o.start(ctx.currentTime); o.stop(ctx.currentTime + 0.15);
});

#else
// Stubs for native builds (no sound)
static void snd_init() {}
static void snd_shoot() {}
static void snd_explosion() {}
static void snd_player_hit() {}
static void snd_gameover() {}
static void snd_victory() {}
static void snd_levelup() {}
static void snd_alien_shoot() {}
#endif

// ── Constants ───────────────────────────────────────────────────────────────
static const int SCREEN_W = 640;
static const int SCREEN_H = 480;
static const int PLAYER_W = 40;
static const int PLAYER_H = 20;
static const int PLAYER_SPEED = 5;
static const int BULLET_W = 4;
static const int BULLET_H = 10;
static const int BULLET_SPEED = 7;
static const int ALIEN_ROWS = 4;
static const int ALIEN_COLS = 8;
static const int ALIEN_W = 32;
static const int ALIEN_H = 24;
static const int ALIEN_PAD = 12;
static const int ALIEN_DROP = 16;
static const int ALIEN_BULLET_SPEED = 4;
static const int STAR_COUNT = 80;
static const int MAX_LIVES = 3;
static const int EXPLOSION_FRAMES = 20;

// ── Structs ─────────────────────────────────────────────────────────────────
struct Bullet {
    float x, y;
    bool active;
};

struct Alien {
    float x, y;
    bool alive;
    int type; // row-based type for colour
};

struct Explosion {
    float x, y;
    int timer;
    bool active;
};

struct Star {
    float x, y, speed;
    Uint8 brightness;
};

// ── Game State ──────────────────────────────────────────────────────────────
struct Game {
    SDL_Window *window;
    SDL_Renderer *renderer;
    bool running;

    // Player
    float playerX;
    float playerY;
    bool moveLeft, moveRight;
    int lives;
    int score;
    int level;
    bool gameOver;
    bool victory;
    int respawnTimer;

    // Bullets
    std::vector<Bullet> playerBullets;
    std::vector<Bullet> alienBullets;

    // Aliens
    Alien aliens[ALIEN_ROWS][ALIEN_COLS];
    float alienDirX;
    float alienSpeed;
    int alienMoveTimer;
    int alienShootTimer;
    int aliensAlive;

    // Effects
    std::vector<Explosion> explosions;
    Star stars[STAR_COUNT];

    // Frame counter
    Uint32 lastTick;
};

static Game game;
¸
// ── Forward declarations ────────────────────────────────────────────────────
void initAliens();
void resetPlayer();

// ── Helpers ─────────────────────────────────────────────────────────────────
static bool rectsOverlap(float ax, float ay, int aw, int ah,
                         float bx, float by, int bw, int bh) {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

static void spawnExplosion(float x, float y) {
    Explosion e;
    e.x = x;
    e.y = y;
    e.timer = EXPLOSION_FRAMES;
    e.active = true;
    game.explosions.push_back(e);
}

// ── Digit rendering (no SDL_ttf needed) ─────────────────────────────────────
// Each digit 0-9 is a 3x5 bitmap
static const uint16_t DIGIT_MAP[10] = {
    0x7B6F, // 0: 111 101 101 101 111
    0x2C97, // 1: 010 110 010 010 111
    0x73E7, // 2: 111 001 111 100 111
    0x73CF, // 3: 111 001 111 001 111
    0x5BC9, // 4: 101 101 111 001 001
    0x7E3F, // 5: 111 100 111 001 111
    0x7E7F, // 6: 111 100 111 101 111
    0x7249, // 7: 111 001 010 010 010
    0x7FFF & 0x7B7F, // 8: 111 101 111 101 111
    0x7BCF, // 9: 111 101 111 001 111
};

static void drawDigit(int digit, int ox, int oy, int scale) {
    if (digit < 0 || digit > 9) return;
    uint16_t bits = DIGIT_MAP[digit];
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 3; col++) {
            int bitIndex = (4 - row) * 3 + (2 - col);
            if (bits & (1 << bitIndex)) {
                SDL_Rect r = {ox + col * scale, oy + row * scale, scale, scale};
                SDL_RenderFillRect(game.renderer, &r);
            }
        }
    }
}

static void drawNumber(int number, int ox, int oy, int scale) {
    if (number == 0) {
        drawDigit(0, ox, oy, scale);
        return;
    }
    // Count digits
    int temp = number;
    int numDigits = 0;
    while (temp > 0) { numDigits++; temp /= 10; }

    int x = ox + (numDigits - 1) * (4 * scale);
    temp = number;
    while (temp > 0) {
        drawDigit(temp % 10, x, oy, scale);
        temp /= 10;
        x -= 4 * scale;
    }
}

// Simple text labels using pixel art
static void drawChar(char c, int ox, int oy, int scale) {
    // Minimal 3x5 font for letters S, C, O, R, E, L, I, V, W, N, G, A, M
    // We'll just draw rectangles for simple HUD labels
    // For simplicity, use drawDigit-style bitmaps for a few key chars
    struct CharDef { char ch; uint16_t bits; };
    static const CharDef chars[] = {
        {'S', 0x7C3F}, {'C', 0x7C9F}, {'O', 0x7B6F}, {'R', 0x7EBB},
        {'E', 0x7E3F & 0x7C9F}, {'L', 0x4927}, {'I', 0x7497},
        {'V', 0x5B52}, {'W', 0x5BFF}, {'N', 0x7DAD},
        {'G', 0x7CBF}, {'A', 0x7BED}, {'M', 0x7FED},
        {'P', 0x7EBA & 0x7EB9}, {'T', 0x7248}, {'D', 0x6B6E},
        {'Y', 0x5A48}, {'U', 0x5B6F}, {'X', 0x5A5A},
        {' ', 0x0000},
    };
    uint16_t bits = 0;
    for (auto &cd : chars) {
        if (cd.ch == c) { bits = cd.bits; break; }
    }
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 3; col++) {
            int bitIndex = (4 - row) * 3 + (2 - col);
            if (bits & (1 << bitIndex)) {
                SDL_Rect r = {ox + col * scale, oy + row * scale, scale, scale};
                SDL_RenderFillRect(game.renderer, &r);
            }
        }
    }
}

static void drawText(const char *text, int ox, int oy, int scale) {
    int x = ox;
    for (int i = 0; text[i]; i++) {
        char c = text[i];
        if (c >= 'a' && c <= 'z') c -= 32; // to upper
        drawChar(c, x, oy, scale);
        x += 4 * scale;
    }
}

// ── Init ────────────────────────────────────────────────────────────────────
void initStars() {
    for (int i = 0; i < STAR_COUNT; i++) {
        game.stars[i].x = (float)(rand() % SCREEN_W);
        game.stars[i].y = (float)(rand() % SCREEN_H);
        game.stars[i].speed = 0.2f + (rand() % 100) / 100.0f;
        game.stars[i].brightness = (Uint8)(100 + rand() % 156);
    }
}

void initAliens() {
    game.aliensAlive = 0;
    float startX = 60.0f;
    float startY = 50.0f;
    for (int r = 0; r < ALIEN_ROWS; r++) {
        for (int c = 0; c < ALIEN_COLS; c++) {
            game.aliens[r][c].x = startX + c * (ALIEN_W + ALIEN_PAD);
            game.aliens[r][c].y = startY + r * (ALIEN_H + ALIEN_PAD);
            game.aliens[r][c].alive = true;
            game.aliens[r][c].type = r;
            game.aliensAlive++;
        }
    }
    game.alienDirX = 1.0f;
    game.alienSpeed = 1.0f + game.level * 0.3f;
    game.alienMoveTimer = 0;
    game.alienShootTimer = 0;
}

void resetPlayer() {
    game.playerX = SCREEN_W / 2.0f - PLAYER_W / 2.0f;
    game.playerY = SCREEN_H - 50.0f;
    game.respawnTimer = 60;
}

void initGame() {
    game.lives = MAX_LIVES;
    game.score = 0;
    game.level = 1;
    game.gameOver = false;
    game.victory = false;
    game.moveLeft = false;
    game.moveRight = false;
    game.playerBullets.clear();
    game.alienBullets.clear();
    game.explosions.clear();

    resetPlayer();
    initAliens();
    initStars();
    game.lastTick = SDL_GetTicks();
}

// ── Drawing helpers ─────────────────────────────────────────────────────────
static void drawPlayer() {
    if (game.respawnTimer > 0 && (game.respawnTimer / 4) % 2 == 0) return;

    SDL_Renderer *r = game.renderer;
    float px = game.playerX;
    float py = game.playerY;

    // Ship body
    SDL_SetRenderDrawColor(r, 0, 200, 255, 255);
    SDL_Rect body = {(int)px, (int)py + 6, PLAYER_W, PLAYER_H - 6};
    SDL_RenderFillRect(r, &body);

    // Cockpit
    SDL_SetRenderDrawColor(r, 100, 255, 255, 255);
    SDL_Rect cockpit = {(int)px + PLAYER_W / 2 - 4, (int)py, 8, 10};
    SDL_RenderFillRect(r, &cockpit);

    // Wings
    SDL_SetRenderDrawColor(r, 0, 150, 220, 255);
    SDL_Rect lwing = {(int)px - 4, (int)py + 12, 6, 8};
    SDL_Rect rwing = {(int)px + PLAYER_W - 2, (int)py + 12, 6, 8};
    SDL_RenderFillRect(r, &lwing);
    SDL_RenderFillRect(r, &rwing);

    // Engine glow
    SDL_SetRenderDrawColor(r, 255, 150, 0, 255);
    SDL_Rect eng1 = {(int)px + 8, (int)py + PLAYER_H, 4, 3 + rand() % 4};
    SDL_Rect eng2 = {(int)px + PLAYER_W - 12, (int)py + PLAYER_H, 4, 3 + rand() % 4};
    SDL_RenderFillRect(r, &eng1);
    SDL_RenderFillRect(r, &eng2);
}

static void drawAlien(const Alien &a) {
    SDL_Renderer *r = game.renderer;
    // Colour based on type/row
    switch (a.type) {
        case 0: SDL_SetRenderDrawColor(r, 255, 60, 60, 255); break;
        case 1: SDL_SetRenderDrawColor(r, 255, 180, 0, 255); break;
        case 2: SDL_SetRenderDrawColor(r, 60, 255, 60, 255); break;
        default: SDL_SetRenderDrawColor(r, 180, 60, 255, 255); break;
    }

    // Body
    SDL_Rect body = {(int)a.x + 4, (int)a.y + 4, ALIEN_W - 8, ALIEN_H - 8};
    SDL_RenderFillRect(r, &body);

    // Top
    SDL_Rect top = {(int)a.x + 8, (int)a.y, ALIEN_W - 16, 6};
    SDL_RenderFillRect(r, &top);

    // Eyes
    SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
    SDL_Rect eye1 = {(int)a.x + 8, (int)a.y + 8, 4, 4};
    SDL_Rect eye2 = {(int)a.x + ALIEN_W - 12, (int)a.y + 8, 4, 4};
    SDL_RenderFillRect(r, &eye1);
    SDL_RenderFillRect(r, &eye2);

    // Legs/tentacles
    SDL_SetRenderDrawColor(r, 200, 200, 200, 255);
    int legOffset = (SDL_GetTicks() / 200) % 2 == 0 ? 0 : 2;
    SDL_Rect leg1 = {(int)a.x + 4, (int)a.y + ALIEN_H - 4 + legOffset, 4, 4};
    SDL_Rect leg2 = {(int)a.x + ALIEN_W - 8, (int)a.y + ALIEN_H - 4 - legOffset, 4, 4};
    SDL_RenderFillRect(r, &leg1);
    SDL_RenderFillRect(r, &leg2);
}

static void drawExplosion(const Explosion &e) {
    int t = EXPLOSION_FRAMES - e.timer;
    int maxR = 16 + t;
    for (int i = 0; i < 8; i++) {
        float angle = (float)i * 0.785f + t * 0.1f;
        float dist = (float)t * 1.5f;
        int px = (int)(e.x + cosf(angle) * dist);
        int py = (int)(e.y + sinf(angle) * dist);
        int size = 4 - t / 6;
        if (size < 1) size = 1;

        Uint8 red = (Uint8)(255 - t * 8);
        Uint8 green = (Uint8)(200 - t * 10);
        if (green > 250) green = 0;
        SDL_SetRenderDrawColor(game.renderer, red, green, 0, (Uint8)(255 - t * 12));

        SDL_Rect r = {px - size / 2, py - size / 2, size, size};
        SDL_RenderFillRect(game.renderer, &r);
    }
}

static void drawHUD() {
    // Score
    SDL_SetRenderDrawColor(game.renderer, 255, 255, 255, 255);
    drawText("SCORE", 10, 10, 2);
    SDL_SetRenderDrawColor(game.renderer, 0, 255, 200, 255);
    drawNumber(game.score, 10, 24, 2);

    // Lives
    SDL_SetRenderDrawColor(game.renderer, 255, 255, 255, 255);
    drawText("LIVES", SCREEN_W - 120, 10, 2);
    for (int i = 0; i < game.lives; i++) {
        SDL_SetRenderDrawColor(game.renderer, 0, 200, 255, 255);
        SDL_Rect lifeIcon = {SCREEN_W - 120 + i * 20, 24, 12, 10};
        SDL_RenderFillRect(game.renderer, &lifeIcon);
    }

    // Level
    SDL_SetRenderDrawColor(game.renderer, 255, 255, 100, 255);
    drawText("LVL", SCREEN_W / 2 - 30, 10, 2);
    drawNumber(game.level, SCREEN_W / 2 + 10, 10, 2);
}

// ── Update ──────────────────────────────────────────────────────────────────
static void handleInput(SDL_Event &e) {
    if (e.type == SDL_KEYDOWN) {
        switch (e.key.keysym.sym) {
            case SDLK_LEFT:  case SDLK_a: game.moveLeft = true; break;
            case SDLK_RIGHT: case SDLK_d: game.moveRight = true; break;
            case SDLK_SPACE: {
                if (game.gameOver || game.victory) {
                    initGame();
                } else if (game.respawnTimer <= 0) {
                    Bullet b;
                    b.x = game.playerX + PLAYER_W / 2.0f - BULLET_W / 2.0f;
                    b.y = game.playerY - BULLET_H;
                    b.active = true;
                    game.playerBullets.push_back(b);
                    snd_shoot();
                }
                break;
            }
            default: break;
        }
    } else if (e.type == SDL_KEYUP) {
        switch (e.key.keysym.sym) {
            case SDLK_LEFT:  case SDLK_a: game.moveLeft = false; break;
            case SDLK_RIGHT: case SDLK_d: game.moveRight = false; break;
            default: break;
        }
    }
}

static void update() {
    if (game.gameOver || game.victory) return;

    // Respawn timer
    if (game.respawnTimer > 0) {
        game.respawnTimer--;
    }

    // Move player
    if (game.moveLeft)  game.playerX -= PLAYER_SPEED;
    if (game.moveRight) game.playerX += PLAYER_SPEED;
    if (game.playerX < 0) game.playerX = 0;
    if (game.playerX > SCREEN_W - PLAYER_W) game.playerX = SCREEN_W - PLAYER_W;

    // Move player bullets
    for (auto &b : game.playerBullets) {
        if (!b.active) continue;
        b.y -= BULLET_SPEED;
        if (b.y < -BULLET_H) b.active = false;
    }

    // Move alien bullets
    for (auto &b : game.alienBullets) {
        if (!b.active) continue;
        b.y += ALIEN_BULLET_SPEED;
        if (b.y > SCREEN_H) b.active = false;
    }

    // Move aliens
    game.alienMoveTimer++;
    int moveInterval = 3;
    if (game.alienMoveTimer >= moveInterval) {
        game.alienMoveTimer = 0;

        bool shouldDrop = false;
        for (int r = 0; r < ALIEN_ROWS; r++) {
            for (int c = 0; c < ALIEN_COLS; c++) {
                if (!game.aliens[r][c].alive) continue;
                float nx = game.aliens[r][c].x + game.alienDirX * game.alienSpeed;
                if (nx < 0 || nx + ALIEN_W > SCREEN_W) {
                    shouldDrop = true;
                }
            }
        }

        if (shouldDrop) {
            game.alienDirX = -game.alienDirX;
            for (int r = 0; r < ALIEN_ROWS; r++) {
                for (int c = 0; c < ALIEN_COLS; c++) {
                    game.aliens[r][c].y += ALIEN_DROP;
                    // Check if aliens reached player
                    if (game.aliens[r][c].alive &&
                        game.aliens[r][c].y + ALIEN_H >= game.playerY) {
                        game.gameOver = true;
                        snd_gameover();
                    }
                }
            }
        } else {
            for (int r = 0; r < ALIEN_ROWS; r++) {
                for (int c = 0; c < ALIEN_COLS; c++) {
                    game.aliens[r][c].x += game.alienDirX * game.alienSpeed;
                }
            }
        }
    }

    // Alien shooting
    game.alienShootTimer++;
    int shootInterval = 40 - game.level * 3;
    if (shootInterval < 15) shootInterval = 15;
    if (game.alienShootTimer >= shootInterval) {
        game.alienShootTimer = 0;
        // Find alive aliens in bottom row of each column
        std::vector<Alien *> shooters;
        for (int c = 0; c < ALIEN_COLS; c++) {
            for (int r = ALIEN_ROWS - 1; r >= 0; r--) {
                if (game.aliens[r][c].alive) {
                    shooters.push_back(&game.aliens[r][c]);
                    break;
                }
            }
        }
        if (!shooters.empty()) {
            Alien *shooter = shooters[rand() % shooters.size()];
            Bullet b;
            b.x = shooter->x + ALIEN_W / 2.0f - BULLET_W / 2.0f;
            b.y = shooter->y + ALIEN_H;
            b.active = true;
            game.alienBullets.push_back(b);
            snd_alien_shoot();
        }
    }

    // Collision: player bullets vs aliens
    for (auto &b : game.playerBullets) {
        if (!b.active) continue;
        for (int r = 0; r < ALIEN_ROWS; r++) {
            for (int c = 0; c < ALIEN_COLS; c++) {
                Alien &a = game.aliens[r][c];
                if (!a.alive) continue;
                if (rectsOverlap(b.x, b.y, BULLET_W, BULLET_H,
                                 a.x, a.y, ALIEN_W, ALIEN_H)) {
                    b.active = false;
                    a.alive = false;
                    game.aliensAlive--;
                    game.score += (ALIEN_ROWS - r) * 10;
                    spawnExplosion(a.x + ALIEN_W / 2, a.y + ALIEN_H / 2);
                    snd_explosion();

                    // Speed up remaining aliens
                    game.alienSpeed = (1.0f + game.level * 0.3f) *
                        (1.0f + (float)(ALIEN_ROWS * ALIEN_COLS - game.aliensAlive) /
                        (ALIEN_ROWS * ALIEN_COLS) * 2.0f);
                }
            }
        }
    }

    // Collision: alien bullets vs player
    if (game.respawnTimer <= 0) {
        for (auto &b : game.alienBullets) {
            if (!b.active) continue;
            if (rectsOverlap(b.x, b.y, BULLET_W, BULLET_H,
                             game.playerX, game.playerY, PLAYER_W, PLAYER_H)) {
                b.active = false;
                game.lives--;
                spawnExplosion(game.playerX + PLAYER_W / 2,
                               game.playerY + PLAYER_H / 2);
                snd_player_hit();
                if (game.lives <= 0) {
                    game.gameOver = true;
                    snd_gameover();
                } else {
                    resetPlayer();
                }
            }
        }
    }

    // Check victory (all aliens dead)
    if (game.aliensAlive <= 0) {
        game.level++;
        if (game.level > 10) {
            game.victory = true;
            snd_victory();
        } else {
            game.alienBullets.clear();
            initAliens();
            snd_levelup();
        }
    }

    // Update explosions
    for (auto &e : game.explosions) {
        if (!e.active) continue;
        e.timer--;
        if (e.timer <= 0) e.active = false;
    }

    // Update stars
    for (int i = 0; i < STAR_COUNT; i++) {
        game.stars[i].y += game.stars[i].speed;
        if (game.stars[i].y > SCREEN_H) {
            game.stars[i].y = 0;
            game.stars[i].x = (float)(rand() % SCREEN_W);
        }
    }

    // Cleanup dead bullets
    auto removeInactive = [](std::vector<Bullet> &v) {
        v.erase(std::remove_if(v.begin(), v.end(),
            [](const Bullet &b) { return !b.active; }), v.end());
    };
    removeInactive(game.playerBullets);
    removeInactive(game.alienBullets);

    game.explosions.erase(
        std::remove_if(game.explosions.begin(), game.explosions.end(),
            [](const Explosion &e) { return !e.active; }),
        game.explosions.end());
}

// ── Render ──────────────────────────────────────────────────────────────────
static void render() {
    SDL_Renderer *r = game.renderer;

    // Background
    SDL_SetRenderDrawColor(r, 8, 8, 24, 255);
    SDL_RenderClear(r);

    // Stars
    for (int i = 0; i < STAR_COUNT; i++) {
        Uint8 bright = game.stars[i].brightness;
        SDL_SetRenderDrawColor(r, bright, bright, bright, 255);
        SDL_RenderDrawPoint(r, (int)game.stars[i].x, (int)game.stars[i].y);
    }

    // Aliens
    for (int row = 0; row < ALIEN_ROWS; row++) {
        for (int col = 0; col < ALIEN_COLS; col++) {
            if (game.aliens[row][col].alive) {
                drawAlien(game.aliens[row][col]);
            }
        }
    }

    // Player bullets
    SDL_SetRenderDrawColor(r, 0, 255, 200, 255);
    for (auto &b : game.playerBullets) {
        if (!b.active) continue;
        SDL_Rect br = {(int)b.x, (int)b.y, BULLET_W, BULLET_H};
        SDL_RenderFillRect(r, &br);
    }

    // Alien bullets
    SDL_SetRenderDrawColor(r, 255, 80, 80, 255);
    for (auto &b : game.alienBullets) {
        if (!b.active) continue;
        SDL_Rect br = {(int)b.x, (int)b.y, BULLET_W, BULLET_H};
        SDL_RenderFillRect(r, &br);
    }

    // Explosions
    for (auto &e : game.explosions) {
        if (e.active) drawExplosion(e);
    }

    // Player
    if (!game.gameOver) {
        drawPlayer();
    }

    // HUD
    drawHUD();

    // Game Over / Victory overlay
    if (game.gameOver) {
        SDL_SetRenderDrawColor(r, 255, 60, 60, 255);
        drawText("GAME OVER", SCREEN_W / 2 - 80, SCREEN_H / 2 - 20, 3);
        SDL_SetRenderDrawColor(r, 200, 200, 200, 255);
        drawText("SPACE TO PLAY", SCREEN_W / 2 - 100, SCREEN_H / 2 + 20, 2);
    }
    if (game.victory) {
        SDL_SetRenderDrawColor(r, 0, 255, 100, 255);
        drawText("YOU WIN", SCREEN_W / 2 - 60, SCREEN_H / 2 - 20, 3);
        SDL_SetRenderDrawColor(r, 200, 200, 200, 255);
        drawText("SPACE TO PLAY", SCREEN_W / 2 - 100, SCREEN_H / 2 + 20, 2);
    }

    SDL_RenderPresent(r);
}

// ── Main loop (called each frame by Emscripten or native loop) ──────────────
void mainLoop() {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) {
            game.running = false;
#ifdef __EMSCRIPTEN__
            emscripten_cancel_main_loop();
#endif
            return;
        }
        handleInput(e);
    }
    update();
    render();
}

#ifdef __EMSCRIPTEN__
extern "C" void emscripten_main_loop() {
    mainLoop();
}
#endif

// ── Entry point ─────────────────────────────────────────────────────────────
int main(int argc, char *argv[]) {
    SDL_Init(SDL_INIT_VIDEO);

    game.window = SDL_CreateWindow(
        "Space Invaders",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCREEN_W, SCREEN_H, SDL_WINDOW_SHOWN);

    game.renderer = SDL_CreateRenderer(
        game.window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    game.running = true;
    snd_init();
    initGame();

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(mainLoop, 60, 1);
#else
    while (game.running) {
        Uint32 frameStart = SDL_GetTicks();
        mainLoop();
        Uint32 frameTime = SDL_GetTicks() - frameStart;
        if (frameTime < 16) SDL_Delay(16 - frameTime);
    }
#endif

    SDL_DestroyRenderer(game.renderer);
    SDL_DestroyWindow(game.window);
    SDL_Quit();
    return 0;
}
