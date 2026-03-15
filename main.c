#include "raylib.h"
#include "raymath.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

// ----- GRID -----
#define TILE_SIZE 32
#define MAP_WIDTH 40
#define MAP_HEIGHT 24

// ----- ENEMIES/WAVES -----
#define MAX_ENEMIES 256
#define MAX_WAYPOINTS 64

// ----- TOWERS -----
#define MAX_TOWERS 256

// ----- UI -----
#define NUM_BUTTONS 4

// ---------------- ENEMY ----------------
typedef struct Enemy {
    Texture2D *texture;
    Vector2 pos;
    float speed;
    int health;
    int maxHealth;
    int reward;

    int waypointIndex;
    int baseDamage;   // damage dealt to base on arrival

    // animation (3 frames in a row)
    int frameWidth, frameHeight;
    Rectangle frameRect;
    int currentFrame;
    float frameTime;

    bool active;
} Enemy;

// ---------------- WAVES ----------------
typedef enum {
    STAGE_YELLOW,
    STAGE_ORANGE,
    STAGE_RED,
    STAGE_BOSS,
    STAGE_BREAK
} WaveStage;

typedef struct {
    int waveNumber;

    WaveStage stage;
    int repeatIndex;          // 0..2 (3 times)

    int yellowLeft;
    int orangeLeft;

    bool bossSpawned;

    float timer;
    float spawnInterval;

    float breakTimer;
    float breakDuration;
} EnemyWave;

// ---------------- UI BUTTONS ----------------
typedef struct {
    Rectangle rect;
    Texture2D *texture;
    bool isHovered;
    bool isSelected;
    int reqCoins;
} IconButton;

// ---------------- TOWERS ----------------
typedef enum {
    TOWER_XBOW,
    TOWER_CANNON,
    TOWER_MORTAR,
    TOWER_TESLA
} TowerType;

typedef struct {
    TowerType type;
    Vector2 pos;           // top-left of tile
    float range;
    int damage;
    float fireRate;        // shots/sec
    float cooldown;        // time until next shot

    float splashRadius;    // mortar only
    int chainJumps;        // tesla only (2 means +2 = total 3 hits)
    float chainRange;      // tesla jump range
    float chainMultiplier; // tesla damage falloff per jump

    bool active;
} Tower;

// ---------------- GLOBALS ----------------
int selectedTile = -1; // -1 none, 0..3 button index
int coins = 300;
Vector2 mouse;

Texture2D baseTex, grassTex, pathTex, cornerTRTex, cornerTLTex, cornerBRTex, cornerBLTex;
Texture2D xbowTex, cannonTex, mortarTex, teslaTex;
Texture2D yellowSlimeTex, orangeSlimeTex, redSlimeTex, bossSlimeTex;

IconButton buttons[NUM_BUTTONS];
Enemy enemies[MAX_ENEMIES];
EnemyWave wave;

Tower towers[MAX_TOWERS];

// base (end of path)
int baseHealth    = 200;
int baseMaxHealth = 200;
bool gameOver     = false;

// map backup for restart
int gameMapBackup[MAP_HEIGHT][MAP_WIDTH];

// path
Vector2 waypoints[MAX_WAYPOINTS];
int waypointCount = 0;

// 0 grass, 1 path, 3/4/5/6 corners, 9 decoration
// 10..13 towers stored in map (cannon=10, xbow=11, mortar=12, tesla=13)
int gameMap[MAP_HEIGHT][MAP_WIDTH] = {
    {9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9},
    {9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9},
    {1,1, 1,1, 1,1, 1,1, 1,5, 0,0, 0,0, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9},
    {1,1, 1,1, 1,1, 1,1, 1,1, 0,0, 0,0, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9},
    {0,0, 0,0, 0,0, 0,0, 1,1, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9},
    {0,0, 0,0, 0,0, 0,0, 1,1, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9},
    {9,9, 9,9, 9,9, 0,0, 1,1, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9},
    {9,9, 9,9, 9,9, 0,0, 1,1, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9},
    {9,9, 9,9, 9,9, 0,0, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,5, 0,0, 0,0, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9},
    {9,9, 9,9, 9,9, 0,0, 4,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 0,0, 0,0, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9},
    {9,9, 9,9, 9,9, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 1,1, 0,0, 0,0, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9},
    {9,9, 9,9, 9,9, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 1,1, 0,0, 0,0, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9},
    {9,9, 9,9, 9,9, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 1,1, 0,0, 0,0, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9},
    {9,9, 9,9, 9,9, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 1,1, 0,0, 0,0, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9},
    {9,9, 9,9, 9,9, 0,0, 0,0, 6,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0},
    {9,9, 9,9, 9,9, 0,0, 0,0, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,3, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0},
    {9,9, 9,9, 9,9, 0,0, 0,0, 1,1, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0},
    {9,9, 9,9, 9,9, 0,0, 0,0, 1,1, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0},
    {9,9, 9,9, 9,9, 0,0, 0,0, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1},
    {9,9, 9,9, 9,9, 0,0, 0,0, 4,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1, 1,1},
    {9,9, 9,9, 9,9, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0},
    {9,9, 9,9, 9,9, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0},
    {9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9},
    {9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9, 9,9}
};

// ---------------- HELPERS ----------------
static bool InBounds(int x, int y) {
    return x >= 0 && x < MAP_WIDTH && y >= 0 && y < MAP_HEIGHT;
}

static Vector2 TileTopLeft(int gx, int gy) {
    return (Vector2){ (float)(gx * TILE_SIZE), (float)(gy * TILE_SIZE) };
}

static Vector2 EnemyCenter(const Enemy *e) {
    return (Vector2){ e->pos.x + TILE_SIZE * 0.5f, e->pos.y + TILE_SIZE * 0.5f };
}

static Vector2 TowerCenter(const Tower *t) {
    return (Vector2){ t->pos.x + TILE_SIZE * 0.5f, t->pos.y + TILE_SIZE * 0.5f };
}

// ---------------- PATH ----------------
// Adjust these grid points to match your path.
static void BuildPath(void) {
    waypointCount = 0;

    Vector2 p[] = {
        {0, 2}, {9, 2}, {9, 9}, {22, 9}, {22, 15}, {11, 15}, {11, 19}, {39, 19}
    };

    int count = (int)(sizeof(p)/sizeof(p[0]));
    for (int i = 0; i < count && waypointCount < MAX_WAYPOINTS; i++) {
        waypoints[waypointCount++] = (Vector2){ p[i].x * TILE_SIZE, p[i].y * TILE_SIZE };
    }
}

// ---------------- ENEMY ANIM ----------------
// assumes 3 frames across, 1 row (same height)
static void InitEnemyAnim(Enemy *e) {
    e->frameWidth  = e->texture->width / 3;
    e->frameHeight = e->texture->height;
    e->frameRect   = (Rectangle){ 0, 0, (float)e->frameWidth, (float)e->frameHeight };
    e->currentFrame = 0;
    e->frameTime = 0.0f;
}

static void UpdateEnemyAnim(Enemy *e) {
    const float updateTime = 0.15f;
    e->frameTime += GetFrameTime();
    if (e->frameTime >= updateTime) {
        e->frameTime -= updateTime;
        e->currentFrame = (e->currentFrame + 1) % 3;
        e->frameRect.x = (float)(e->currentFrame * e->frameWidth);
    }
}

// ---------------- ENEMY MOVE ----------------
static void UpdateEnemyMovement(Enemy *e) {
    if (!e->active) return;

    if (e->waypointIndex >= waypointCount) {
        // enemy reached the base — deal damage
        baseHealth -= e->baseDamage;
        if (baseHealth <= 0) {
            baseHealth = 0;
            gameOver   = true;
        }
        e->active = false;
        return;
    }

    Vector2 target = waypoints[e->waypointIndex];
    Vector2 dir = Vector2Subtract(target, e->pos);
    float dist = Vector2Length(dir);

    if (dist < 2.0f) {
        e->waypointIndex++;
        return;
    }

    dir = Vector2Scale(dir, 1.0f / dist); // normalize
    e->pos = Vector2Add(e->pos, Vector2Scale(dir, e->speed * GetFrameTime()));
}

static void DrawEnemy(const Enemy *e) {
    if (!e->active) return;

    Rectangle dst = { e->pos.x, e->pos.y, (float)TILE_SIZE, (float)TILE_SIZE };
    DrawTexturePro(*e->texture, e->frameRect, dst, (Vector2){0,0}, 0.0f, WHITE);

    // tiny HP bar
    float hpPct = (e->maxHealth > 0) ? ((float)e->health / (float)e->maxHealth) : 0;
    if (hpPct < 0) hpPct = 0;
    int barW = TILE_SIZE;
    int barH = 4;
    DrawRectangle((int)e->pos.x, (int)e->pos.y - 6, barW, barH, (Color){60,60,60,255});
    DrawRectangle((int)e->pos.x, (int)e->pos.y - 6, (int)(barW * hpPct), barH, GREEN);
}

// ---------------- ENEMY POOL ----------------
static int FindFreeEnemySlot(void) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active) return i;
    }
    return -1;
}

static void DealDamageToEnemy(int idx, int dmg) {
    if (idx < 0) return;
    if (!enemies[idx].active) return;

    enemies[idx].health -= dmg;
    if (enemies[idx].health <= 0) {
        enemies[idx].active = false;
        coins += enemies[idx].reward;
    }
}

static void SpawnEnemy(Texture2D *tex) {
    int idx = FindFreeEnemySlot();
    if (idx == -1) return;

    Enemy *e = &enemies[idx];
    e->active = true;
    e->texture = tex;
    e->pos = waypoints[0];
    e->waypointIndex = 1;

    // defaults (yellow)
    e->speed = 60.0f;
    e->health = 100;
    e->reward = 10;
    e->baseDamage = 10;

    // orange
    if (tex == &orangeSlimeTex) {
        e->speed = 70.0f;
        e->health = 120;
        e->reward = 12;
        e->baseDamage = 15;
    }

    // red mini boss
    if (tex == &redSlimeTex) {
        e->speed = 45.0f;
        e->health = 400;
        e->reward = 50;
        e->baseDamage = 40;
    }

    // boss
    if (tex == &bossSlimeTex) {
        e->speed = 35.0f;
        e->health = 1500;
        e->reward = 250;
        e->baseDamage = 100;
    }

    e->maxHealth = e->health;

    InitEnemyAnim(e);
}

// ---------------- WAVES ----------------
static void StartWave(EnemyWave *w) {
    w->waveNumber++;

    w->stage = STAGE_YELLOW;
    w->repeatIndex = 0;

    w->yellowLeft = 20;
    w->orangeLeft = 10;

    w->bossSpawned = false;
    w->timer = 0.0f;

    // spawn interval: faster as waves increase (clamped)
    w->spawnInterval = 0.30f - w->waveNumber * 0.01f;
    if (w->spawnInterval < 0.12f) w->spawnInterval = 0.12f;

    w->breakDuration = 1.5f;
    w->breakTimer = 0.0f;
}

static void UpdateWave(EnemyWave *w) {
    float dt = GetFrameTime();
    w->timer += dt;

    if (w->stage == STAGE_BREAK) {
        w->breakTimer += dt;
        if (w->breakTimer >= w->breakDuration) {
            StartWave(w);
        }
        return;
    }

    if (w->timer < w->spawnInterval) return;
    w->timer -= w->spawnInterval;

    if (w->stage == STAGE_YELLOW) {
        SpawnEnemy(&yellowSlimeTex);
        w->yellowLeft--;
        if (w->yellowLeft <= 0) w->stage = STAGE_ORANGE;
        return;
    }

    if (w->stage == STAGE_ORANGE) {
        SpawnEnemy(&orangeSlimeTex);
        w->orangeLeft--;
        if (w->orangeLeft <= 0) w->stage = STAGE_RED;
        return;
    }

    if (w->stage == STAGE_RED) {
        // single red, not simultaneous
        SpawnEnemy(&redSlimeTex);
        w->repeatIndex++;

        if (w->repeatIndex < 3) {
            w->yellowLeft = 20;
            w->orangeLeft = 10;
            w->stage = STAGE_YELLOW;
        } else {
            w->stage = STAGE_BOSS;
        }
        return;
    }

    if (w->stage == STAGE_BOSS) {
        if (!w->bossSpawned) {
            SpawnEnemy(&bossSlimeTex);
            w->bossSpawned = true;

            // immediately go to break; next wave starts after break time
            w->stage = STAGE_BREAK;
            w->breakTimer = 0.0f;
        }
        return;
    }
}

// ---------------- BASE ----------------
static void DrawBase(void) {
    // base sits on the last waypoint tile
    Vector2 basePos = waypoints[waypointCount - 1];
    int bx = (int)basePos.x;
    int by = (int)basePos.y;

    // draw a distinct coloured tile so the player can see the base
    DrawRectangle(bx, by, TILE_SIZE, TILE_SIZE, (Color){180, 60, 60, 255});
    DrawRectangleLinesEx((Rectangle){(float)bx,(float)by,(float)TILE_SIZE,(float)TILE_SIZE}, 2, MAROON);
    DrawText("BASE", bx + 2, by + 9, 10, WHITE);

    // health bar below the tile
    float pct  = (baseMaxHealth > 0) ? ((float)baseHealth / (float)baseMaxHealth) : 0.0f;
    int barW   = TILE_SIZE;
    int barH   = 5;
    int barX   = bx;
    int barY   = by + TILE_SIZE + 2;
    DrawRectangle(barX, barY, barW, barH, (Color){60,60,60,255});
    DrawRectangle(barX, barY, (int)(barW * pct), barH, RED);
    DrawText(TextFormat("%d/%d", baseHealth, baseMaxHealth), barX, barY + barH + 1, 10, MAROON);
}

// ---------------- GAME OVER / RESTART ----------------
static void ResetGame(void) {
    memcpy(gameMap, gameMapBackup, sizeof(gameMap));

    for (int i = 0; i < MAX_ENEMIES; i++) enemies[i].active = false;
    for (int i = 0; i < MAX_TOWERS; i++) towers[i].active  = false;

    wave.waveNumber = 0;
    StartWave(&wave);

    coins        = 300;
    selectedTile = -1;
    baseHealth   = baseMaxHealth;
    gameOver     = false;
    for (int i = 0; i < NUM_BUTTONS; i++) buttons[i].isSelected = false;
}

static void DrawGameOver(void) {
    int sw = MAP_WIDTH  * TILE_SIZE;
    int sh = MAP_HEIGHT * TILE_SIZE;

    // dim overlay
    DrawRectangle(0, 0, sw, sh, (Color){0,0,0,160});

    // panel
    int pw = 360, ph = 200;
    int px = (sw - pw) / 2;
    int py = (sh - ph) / 2;
    DrawRectangle(px, py, pw, ph, (Color){40,10,10,240});
    DrawRectangleLinesEx((Rectangle){(float)px,(float)py,(float)pw,(float)ph}, 3, RED);

    DrawText("GAME OVER", px + 80, py + 30, 40, RED);
    DrawText("Your base was destroyed!", px + 30, py + 80, 18, LIGHTGRAY);

    // restart button
    Rectangle btn = {(float)(px + pw/2 - 80), (float)(py + 130), 160, 45};
    Vector2 m     = GetMousePosition();
    bool hovered  = CheckCollisionPointRec(m, btn);
    DrawRectangleRec(btn, hovered ? (Color){200,50,50,255} : (Color){140,30,30,255});
    DrawRectangleLinesEx(btn, 2, RED);
    DrawText("RESTART", (int)btn.x + 32, (int)btn.y + 12, 22, WHITE);

    if (hovered && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        ResetGame();
    }

    DrawText("Press R to restart", px + 80, py + 180, 16, GRAY);
    if (IsKeyPressed(KEY_R)) ResetGame();
}

// ---------------- TOWERS ----------------
static Tower MakeTower(TowerType t, Vector2 pos) {
    Tower tw = {0};
    tw.type = t;
    tw.pos = pos;
    tw.active = true;
    tw.cooldown = 0.0f;

    switch (t) {
        case TOWER_MORTAR:
            tw.range = 170;
            tw.damage = 180;
            tw.fireRate = 0.35f;   // very slow
            tw.splashRadius = 55;
            break;

        case TOWER_CANNON:
            tw.range = 140;
            tw.damage = 55;        // low
            tw.fireRate = 1.6f;    // medium-fast
            break;

        case TOWER_XBOW:
            tw.range = 130;
            tw.damage = 10;        // very low
            tw.fireRate = 7.0f;    // extremely fast
            break;

        case TOWER_TESLA:
            tw.range = 150;
            tw.damage = 85;        // more than cannon
            tw.fireRate = 1.1f;    // slower than cannon, faster than mortar
            tw.chainJumps = 2;     // up to 2 extra enemies
            tw.chainRange = 95;
            tw.chainMultiplier = 0.75f;
            break;
    }
    return tw;
}

static int FindNearestEnemyInRange(Vector2 from, float range) {
    int best = -1;
    float bestDist = 1e9f;

    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active) continue;
        float d = Vector2Distance(from, EnemyCenter(&enemies[i]));
        if (d <= range && d < bestDist) {
            bestDist = d;
            best = i;
        }
    }
    return best;
}

static void MortarSplash(Vector2 hitPos, int dmg, float radius) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active) continue;
        float d = Vector2Distance(hitPos, EnemyCenter(&enemies[i]));
        if (d <= radius) {
            // falloff: 50%..100%
            float factor = 1.0f - (d / radius);
            int finalDmg = (int)(dmg * (0.5f + 0.5f * factor));
            DealDamageToEnemy(i, finalDmg);
        }
    }
}

static int FindClosestEnemyNear(Vector2 from, float range, bool used[MAX_ENEMIES]) {
    int best = -1;
    float bestDist = 1e9f;

    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (used[i]) continue;
        if (!enemies[i].active) continue;

        float d = Vector2Distance(from, EnemyCenter(&enemies[i]));
        if (d <= range && d < bestDist) {
            bestDist = d;
            best = i;
        }
    }
    return best;
}

static void TeslaChain(Vector2 start, int baseDamage, int jumps, float jumpRange, float mult) {
    bool used[MAX_ENEMIES] = {0};
    Vector2 currentPos = start;
    int dmg = baseDamage;

    for (int step = 0; step <= jumps; step++) { // total hits = jumps+1
        int target = FindClosestEnemyNear(currentPos, jumpRange, used);
        if (target == -1) break;

        used[target] = true;
        DealDamageToEnemy(target, dmg);

        currentPos = EnemyCenter(&enemies[target]);
        dmg = (int)(dmg * mult);
        if (dmg < 1) dmg = 1;
    }
}

static void UpdateTowers(void) {
    float dt = GetFrameTime();

    for (int i = 0; i < MAX_TOWERS; i++) {
        if (!towers[i].active) continue;

        towers[i].cooldown -= dt;
        if (towers[i].cooldown > 0) continue;

        Vector2 tc = TowerCenter(&towers[i]);
        int target = FindNearestEnemyInRange(tc, towers[i].range);
        if (target == -1) continue;

        towers[i].cooldown = 1.0f / towers[i].fireRate;

        if (towers[i].type == TOWER_MORTAR) {
            Vector2 hit = EnemyCenter(&enemies[target]);
            MortarSplash(hit, towers[i].damage, towers[i].splashRadius);
        } else if (towers[i].type == TOWER_TESLA) {
            Vector2 start = EnemyCenter(&enemies[target]);
            TeslaChain(start, towers[i].damage, towers[i].chainJumps, towers[i].chainRange, towers[i].chainMultiplier);
        } else {
            DealDamageToEnemy(target, towers[i].damage);
        }
    }
}

// ---------------- TEXTURES + UI ----------------
static void LoadTextures(void) {
    grassTex = LoadTexture("asset/map/tile7.png");
    baseTex  = LoadTexture("asset/map/tile6.png");
    pathTex  = LoadTexture("asset/map/tile1.png");

    cornerTRTex = LoadTexture("asset/map/tile5.png");
    cornerTLTex = LoadTexture("asset/map/tile2.png");
    cornerBRTex = LoadTexture("asset/map/tile4.png");
    cornerBLTex = LoadTexture("asset/map/tile3.png");

    xbowTex   = LoadTexture("asset/tile/xbowtile.png");
    cannonTex = LoadTexture("asset/tile/canontile.png");
    mortarTex = LoadTexture("asset/tile/motortile.png");
    teslaTex  = LoadTexture("asset/tile/teslatile.png");

    yellowSlimeTex = LoadTexture("asset/enemy/yellow slime.png");
    orangeSlimeTex = LoadTexture("asset/enemy/orange slime.png");
    redSlimeTex    = LoadTexture("asset/enemy/red slime.png");
    bossSlimeTex   = LoadTexture("asset/enemy/boss slime.png");

    // buttons (same size you used)
    buttons[0] = (IconButton){ {40,  MAP_HEIGHT*TILE_SIZE - 64, 64, 64}, &xbowTex,   false, false, 100 };
    buttons[1] = (IconButton){ {114, MAP_HEIGHT*TILE_SIZE - 64, 64, 64}, &cannonTex, false, false, 150 };
    buttons[2] = (IconButton){ {188, MAP_HEIGHT*TILE_SIZE - 64, 64, 64}, &mortarTex, false, false, 200 };
    buttons[3] = (IconButton){ {256, MAP_HEIGHT*TILE_SIZE - 64, 64, 64}, &teslaTex,  false, false, 250 };
}

static void RenderMap(void) {
    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            int t = gameMap[y][x];
            Vector2 pos = TileTopLeft(x, y);

            switch (t) {
                case 0: DrawTextureV(baseTex, pos, WHITE); break;
                case 1: DrawTextureV(pathTex, pos, WHITE); break;
                case 3: DrawTextureV(cornerBRTex, pos, WHITE); break;
                case 4: DrawTextureV(cornerBLTex, pos, WHITE); break;
                case 5: DrawTextureV(cornerTRTex, pos, WHITE); break;
                case 6: DrawTextureV(cornerTLTex, pos, WHITE); break;
                case 9: DrawTextureV(grassTex, pos, WHITE); break;

                // towers stored in map:
                case 10: DrawTextureV(cannonTex, pos, WHITE); break;
                case 11: DrawTextureV(xbowTex,   pos, WHITE); break;
                case 12: DrawTextureV(mortarTex, pos, WHITE); break;
                case 13: DrawTextureV(teslaTex,  pos, WHITE); break;

                default: DrawTextureV(baseTex, pos, WHITE); break;
            }
        }
    }
}

static void UpdateButtons(void) {
    for (int i = 0; i < NUM_BUTTONS; i++) {
        buttons[i].isHovered = CheckCollisionPointRec(mouse, buttons[i].rect);
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        for (int i = 0; i < NUM_BUTTONS; i++) {
            if (buttons[i].isHovered) {
                selectedTile = i;
                for (int j = 0; j < NUM_BUTTONS; j++) buttons[j].isSelected = (j == i);
                break;
            }
        }
    }
}

static void DrawUI(void) {
    for (int i = 0; i < NUM_BUTTONS; i++) {
        Color tintIcon = buttons[i].isHovered && !buttons[i].isSelected ? (Color){180,180,180,255} : WHITE;
        if (buttons[i].isSelected) tintIcon = (Color){210,210,210,255};

        Rectangle src = {0,0,(float)buttons[i].texture->width,(float)buttons[i].texture->height};
        DrawTexturePro(*buttons[i].texture, src, buttons[i].rect, (Vector2){0,0}, 0.0f, tintIcon);

        Color border = buttons[i].isSelected ? YELLOW : DARKGRAY;
        DrawRectangleLinesEx(buttons[i].rect, 2, border);

        DrawText(TextFormat("%d", buttons[i].reqCoins),
                 (int)buttons[i].rect.x, (int)buttons[i].rect.y - 18, 16, BLACK);
    }

    DrawText(TextFormat("Coins: %d", coins), 10, 10, 20, BLACK);
    DrawText(TextFormat("Wave: %d", wave.waveNumber), 10, 34, 18, BLACK);
    DrawText("Waves are automatic (non-stop)", 10, 54, 18, BLACK);
}

static bool MouseOnUI(void) {
    for (int i = 0; i < NUM_BUTTONS; i++) {
        if (buttons[i].isHovered) return true;
    }
    return false;
}

static void AddTowerObjectFromTile(int gx, int gy, int towerId) {
    int free = -1;
    for (int i = 0; i < MAX_TOWERS; i++) {
        if (!towers[i].active) { free = i; break; }
    }
    if (free == -1) return;

    TowerType tt = TOWER_XBOW;
    if (towerId == 10) tt = TOWER_CANNON;
    if (towerId == 11) tt = TOWER_XBOW;
    if (towerId == 12) tt = TOWER_MORTAR;
    if (towerId == 13) tt = TOWER_TESLA;

    towers[free] = MakeTower(tt, TileTopLeft(gx, gy));
}

static void HandlePlacement(void) {
    if (selectedTile < 0 || selectedTile >= NUM_BUTTONS) {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
        return;
    }

    if (MouseOnUI()) {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
        return;
    }

    int gx = (int)(mouse.x / TILE_SIZE);
    int gy = (int)(mouse.y / TILE_SIZE);

    if (!InBounds(gx, gy)) {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
        return;
    }

    SetMouseCursor(MOUSE_CURSOR_CROSSHAIR);

    Vector2 tilePos = TileTopLeft(gx, gy);

    bool canPlace = (gameMap[gy][gx] == 0) && (coins >= buttons[selectedTile].reqCoins);
    Color previewTint = canPlace ? Fade(GREEN, 0.35f) : Fade(RED, 0.35f);

    // preview
    DrawTextureV(*buttons[selectedTile].texture, tilePos, previewTint);
    DrawRectangleLines(gx*TILE_SIZE, gy*TILE_SIZE, TILE_SIZE, TILE_SIZE, canPlace ? GREEN : RED);

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && canPlace) {
        int towerId = 0;
        // mapping:
        // button 0 xbow -> 11
        // button 1 cannon -> 10
        // button 2 mortar -> 12
        // button 3 tesla -> 13
        if (selectedTile == 0) towerId = 11;
        if (selectedTile == 1) towerId = 10;
        if (selectedTile == 2) towerId = 12;
        if (selectedTile == 3) towerId = 13;

        gameMap[gy][gx] = towerId;
        coins -= buttons[selectedTile].reqCoins;

        AddTowerObjectFromTile(gx, gy, towerId);
    }
}

// ---------------- MAIN ----------------
int main(void) {
    InitWindow(MAP_WIDTH*TILE_SIZE, MAP_HEIGHT*TILE_SIZE, "Slime TD - Auto Waves + Tower Combat");
    SetTargetFPS(60);

    LoadTextures();
    BuildPath();

    // snapshot the untouched map so we can restore it on restart
    memcpy(gameMapBackup, gameMap, sizeof(gameMap));

    // init enemy pool
    for (int i = 0; i < MAX_ENEMIES; i++) enemies[i].active = false;

    // init tower pool
    for (int i = 0; i < MAX_TOWERS; i++) towers[i].active = false;

    // start waves automatically
    wave.waveNumber = 0;
    StartWave(&wave);

    while (!WindowShouldClose()) {
        mouse = GetMousePosition();

        if (!gameOver) {
            UpdateButtons();
            UpdateWave(&wave);

            // update enemies
            for (int i = 0; i < MAX_ENEMIES; i++) {
                if (!enemies[i].active) continue;
                UpdateEnemyMovement(&enemies[i]);
                UpdateEnemyAnim(&enemies[i]);
            }

            // towers attack
            UpdateTowers();
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);

        RenderMap();
        DrawBase();

        // draw enemies on top
        for (int i = 0; i < MAX_ENEMIES; i++) {
            DrawEnemy(&enemies[i]);
        }

        DrawUI();

        if (!gameOver) {
            HandlePlacement();
        } else {
            DrawGameOver();
        }

        EndDrawing();
    }

    // cleanup
    UnloadTexture(baseTex);
    UnloadTexture(grassTex);
    UnloadTexture(pathTex);
    UnloadTexture(cornerTRTex);
    UnloadTexture(cornerTLTex);
    UnloadTexture(cornerBRTex);
    UnloadTexture(cornerBLTex);

    UnloadTexture(xbowTex);
    UnloadTexture(cannonTex);
    UnloadTexture(mortarTex);
    UnloadTexture(teslaTex);

    UnloadTexture(yellowSlimeTex);
    UnloadTexture(orangeSlimeTex);
    UnloadTexture(redSlimeTex);
    UnloadTexture(bossSlimeTex);

    CloseWindow();
    return 0;
}
