#define NOMINMAX
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600   // Enable GetTickCount64 (Vista+)
#endif

#include <graphics.h>
#include <windows.h>
#include <conio.h>
#include <tchar.h>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <cmath>

using std::vector;

// -------- Window & Game --------
const int WIN_W = 600, WIN_H = 800;
const int THORN_H = 22, BOARD_W = 100, BOARD_H = 16, PLAYER_R = 15;
const int TARGET_LEVEL = 100;

const int INIT_HP = 5;
const int INIT_LIVES = 3;
const int MAX_LIVES = 6;

// -------- Physics --------
const double DT = 1.0 / 60.0;
const double GRAVITY = 1400.0;
const double JUMP_VEL = -760.0;
const double MAX_FALL = 1100.0;
const double MAX_VX = 380.0;
const double MOVE_ACCEL = 1800.0;
const double FRICTION = 0.84;
const double SURF_FRI = 0.92;

// -------- Timing --------
static inline unsigned long long now_ms() {
    return (unsigned long long) GetTickCount64();
}

// -------- Entities --------
struct Board {
    int x, y;
    int type;            // 0 = safe, 1 = harmful
    bool hasHeart;
    bool heartTaken;
    bool hasLife;
    bool lifeTaken;
    bool hasDemon;       // demon face overlay
    float phase;
};
struct Player {
    double x, y;
    double vx, vy;
    int hp;
    bool onBoard;
    bool dmgCooldown;
    int dmgTimer;
};
struct Star { float x, y, v, tw; };

enum GameState { MENU_TITLE, MENU_READY, RUNNING, MENU_FALL, MENU_GAMEOVER, MENU_WIN };

// -------- Globals --------
vector<Board> boards;
vector<Star>  stars;
Player player{};
int livesLeft = INIT_LIVES;
int levelCount = 0;
int tickCounter = 0;
int shakeFrames = 0;
int menuSelected = 0;
GameState state_ = MENU_TITLE;

int rng(int a, int b) { return a + rand() % (b - a + 1); }

// -------- Visual Helpers --------
void drawGradientBG() {
    for (int y = 0; y < WIN_H; ++y) {
        int r = 10 + (int)(120.0 * y / WIN_H);
        int g = 10 + (int)(60.0 * y / WIN_H);
        int b = 25 + (int)(140.0 * y / WIN_H);
        setlinecolor(RGB(r, g, b));
        line(0, y, WIN_W, y);
    }
}
void initStars() {
    stars.clear();
    for (int i = 0; i < 90; i++) {
        Star s; s.x = (float)rng(0, WIN_W - 1);
        s.y = (float)rng(0, WIN_H - 1);
        s.v = 0.3f + (rand() % 100) / 100.0f;
        s.tw = (float)rng(30, 140);
        stars.push_back(s);
    }
}
void updateAndDrawStars(int dy) {
    for (auto& s : stars) {
        s.y -= s.v + dy * 0.02f;
        if (s.y < 0) { s.y += WIN_H; s.x = (float)rng(0, WIN_W - 1); }
        int pulse = (int)((sin((tickCounter % 360) / s.tw) * 0.5 + 0.5) * 200);
        int c = 150 + pulse / 5;
        putpixel((int)s.x, (int)s.y, RGB(c, c, c));
    }
}
void drawThorns(int ox, int oy) {
    int wave = (int)(2.5 * sin(tickCounter * 0.1));
    int h = THORN_H + wave;
    setlinecolor(RGB(230, 60, 60));
    for (int i = 0; i < WIN_W / 16; i++) {
        int x0 = i * 16 + ox;
        int x1 = x0 + 8;
        int x2 = x0 + 16;
        line(x0, oy + 0, x1, oy + h);
        line(x1, oy + h, x2, oy + 0);
    }
    setlinecolor(RGB(255, 110, 110));
    for (int i = 0; i < WIN_W / 16; i++) {
        int x0 = i * 16 + ox + 2;
        int x1 = x0 + 8;
        int x2 = x0 + 16;
        line(x0, oy + 2, x1, oy + h - 2);
        line(x1, oy + h - 2, x2, oy + 2);
    }
}

// Fire at the bottom
void drawFire() {
    int baseY = WIN_H - 6;
    int layers = 5;
    for (int L = 0; L < layers; ++L) {
        int h = 24 + 10 * L;
        for (int x = 0; x < WIN_W; x += 8) {
            int jitter = (int)(3 * sin(0.05 * (x + tickCounter * (1 + L))));
            int top = baseY - h + jitter;
            COLORREF c = RGB(255, 120 + 20 * L, 40 + 8 * L);
            setlinecolor(c);
            for (int dx = 0; dx < 8; ++dx) line(x + dx, baseY, x + dx, top);
        }
    }
    for (int i = 0; i < 15; ++i) {
        int sx = rng(0, WIN_W - 1);
        int sy = WIN_H - rng(8, 80);
        putpixel(sx, sy, RGB(255, 230, 150));
    }
}

// Demon doodle on a board
void drawDemonOnBoard(int x, int y) {
    int cx = x + BOARD_W / 2;
    int cy = y + BOARD_H / 2 - 2;
    setfillcolor(RGB(40, 0, 0)); solidcircle(cx, cy, 7);
    setfillcolor(RGB(255, 40, 40)); solidcircle(cx - 3, cy - 1, 2); solidcircle(cx + 3, cy - 1, 2);
    setlinecolor(RGB(255, 120, 120));
    line(cx - 6, cy - 5, cx - 2, cy - 10);
    line(cx + 6, cy - 5, cx + 2, cy - 10);
    line(cx - 1, cy + 4, cx + 1, cy + 4);
}

void drawNeonBoard(int x, int y, bool harmful, bool demon) {
    COLORREF core = harmful ? RGB(240, 40, 40) : RGB(30, 210, 120);
    COLORREF glow = harmful ? RGB(255, 120, 120) : RGB(120, 255, 200);
    setfillcolor(core);
    solidrectangle(x, y, x + BOARD_W, y + BOARD_H);
    setlinecolor(glow);
    rectangle(x - 1, y - 1, x + BOARD_W + 1, y + BOARD_H + 1);
    setlinecolor(harmful ? RGB(255, 70, 70) : RGB(70, 255, 200));
    rectangle(x - 2, y - 2, x + BOARD_W + 2, y + BOARD_H + 2);
    if (demon) drawDemonOnBoard(x, y);
}

void giftHeart(int cx, int cy, float phase, bool taken) {
    if (taken) return;
    int bob = (int)(3.0 * sin(phase + tickCounter * 0.12));
    int x = cx - 10, y = cy + bob - 8;
    setfillcolor(RGB(255, 90, 120)); fillcircle(x + 7, y + 8, 6);
    fillcircle(x + 15, y + 8, 6);
    setfillcolor(RGB(255, 50, 90));
    for (int k = 0; k < 8; k++) { int yy = y + 8 + k; line(x + 4 + k, yy, x + 18 - k, yy); }
}
void giftLifeBall(int cx, int cy, float phase, bool taken) {
    if (taken) return;
    int bob = (int)(3.0 * sin(phase + tickCounter * 0.10));
    int r0 = 9, r1 = 13, r2 = 17;
    setfillcolor(RGB(255, 220, 120)); fillcircle(cx, cy + bob, r2);
    setfillcolor(RGB(255, 240, 180)); fillcircle(cx, cy + bob, r1);
    setfillcolor(RGB(255, 255, 220)); fillcircle(cx, cy + bob, r0);
    setfillcolor(WHITE); fillcircle(cx - 3, cy + bob - 4, 2);
}
void drawPlayerGlow(int cx, int cy) {
    setfillcolor(RGB(255, 200, 60)); fillcircle(cx, cy, PLAYER_R);
    setfillcolor(RGB(255, 220, 120)); fillcircle(cx, cy, PLAYER_R - 4);
    setfillcolor(RGB(255, 255, 180)); fillcircle(cx, cy, PLAYER_R - 8 < 2 ? 2 : PLAYER_R - 8);
}
void drawLivesIcons(int lives) {
    int sx = 10, sy = 8;
    for (int i = 0; i < lives; i++) {
        int x = sx + i * 20, y = sy;
        setfillcolor(RGB(255, 220, 120)); fillcircle(x + 8, y + 8, 6);
    }
}
void drawHPHearts(int hp) {
    int sx = 10, sy = 36;
    for (int i = 0; i < hp; i++) {
        int x = sx + i * 26, y = sy;
        setfillcolor(RGB(255, 90, 120)); fillcircle(x + 7, y + 8, 6);
        fillcircle(x + 15, y + 8, 6);
        setfillcolor(RGB(255, 50, 90));
        for (int k = 0; k < 8; k++) { int yy = y + 8 + k; line(x + 4 + k, yy, x + 18 - k, yy); }
    }
}
void drawHUD() {
    drawLivesIcons(livesLeft);
    drawHPHearts(std::max(player.hp, 0));
    TCHAR buf[64] = { 0 };
    setbkmode(TRANSPARENT);
    settextcolor(RGB(230, 240, 255));
    settextstyle(22, 0, _T("Consolas"));
    _stprintf_s(buf, _T("Level %d / %d"), levelCount, TARGET_LEVEL);
    outtextxy(WIN_W - 210, 8, buf);
}

// -------- World Setup --------
void initBoards() {
    boards.clear();
    for (int i = 0; i < 7; i++) {
        Board b{};
        b.x = rng(0, WIN_W - BOARD_W);
        b.y = WIN_H - i * 120;
        b.type = (rand() % 5 == 0) ? 1 : 0;
        b.hasHeart = (rand() % 12 == 0);
        b.heartTaken = false;
        b.hasLife = (rand() % 40 == 0);
        b.lifeTaken = false;
        b.hasDemon = (rand() % 3 == 0);
        b.phase = (float)rng(0, 628) / 100.0f;
        boards.push_back(b);
    }
    // Center start board
    Board center{};
    center.x = (WIN_W - BOARD_W) / 2;
    center.y = WIN_H / 2;
    center.type = 0;
    center.hasHeart = false; center.heartTaken = false;
    center.hasLife = false;  center.lifeTaken = false;
    center.hasDemon = true;
    center.phase = (float)rng(0, 628) / 100.0f;
    boards.push_back(center);
}
void placePlayerOnBoard(int bx, int by) {
    player.x = bx + BOARD_W / 2;
    player.y = by - PLAYER_R;
    player.vx = 0.0; player.vy = 0.0;
    player.onBoard = true;
}
void placePlayerOnTopBoard() {
    int bestY = 9999, bestX = WIN_W / 2;
    for (auto& b : boards) {
        if (b.y < bestY && b.y > 60) { bestY = b.y; bestX = b.x + BOARD_W / 2; }
    }
    if (bestY == 9999) { bestY = WIN_H - 150; bestX = WIN_W / 2; }
    player.x = bestX;
    player.y = bestY - PLAYER_R;
    player.vx = 0.0; player.vy = 0.0;
    player.onBoard = true;
}
void resetAll() {
    initBoards();
    initStars();
    player.hp = INIT_HP;
    player.dmgCooldown = false; player.dmgTimer = 0;
    livesLeft = INIT_LIVES;
    levelCount = 0; tickCounter = 0; shakeFrames = 0;
    state_ = MENU_READY; menuSelected = 0;
    int cx = (WIN_W - BOARD_W) / 2;
    int cy = WIN_H / 2;
    placePlayerOnBoard(cx, cy);    // paused on middle board
}
void resetPlayerAfterFall() {
    placePlayerOnTopBoard();
    player.dmgCooldown = false; player.dmgTimer = 0;
    state_ = RUNNING;
}

// -------- Damage & Shake --------
void doDamageCooldown() {
    if (player.dmgCooldown) { player.dmgTimer--; if (player.dmgTimer <= 0) player.dmgCooldown = false; }
}
void takeDamageOnce() {
    if (!player.dmgCooldown) {
        player.hp -= 1;
        player.dmgCooldown = true;
        player.dmgTimer = 24;
        shakeFrames = 10;
        if (player.hp <= 0) { state_ = MENU_GAMEOVER; }
    }
}

// -------- Init & Drawing --------
void initGame() {
    srand((unsigned)time(0));
    initgraph(WIN_W, WIN_H);
    setbkcolor(BLACK);
    cleardevice();
    resetAll();
    BeginBatchDraw();
}
void drawBoardsAndGifts() {
    for (auto& b : boards) {
        drawNeonBoard(b.x, b.y, b.type == 1, b.hasDemon);
        if (b.hasHeart)   giftHeart(b.x + BOARD_W / 2, b.y - 10, b.phase, b.heartTaken);
        if (b.hasLife)    giftLifeBall(b.x + BOARD_W / 2, b.y - 18, b.phase, b.lifeTaken);
    }
}

// -------- Physics & Logic (NO AUTO-BOUNCE) --------
void updatePhysicsAndCollisions(bool allowScroll) {
    static bool lastJump = false; // preserve across frames for edge detection

    bool left = (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0;
    bool right = (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0;
    bool jumpDown = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
    bool jumpPressed = jumpDown && !lastJump;

    double ax = 0.0;
    if (left)  ax -= MOVE_ACCEL;
    if (right) ax += MOVE_ACCEL;
    player.vx += ax * DT;

    if (!left && !right) player.vx *= FRICTION;
    if (player.vx > MAX_VX)  player.vx = MAX_VX;
    if (player.vx < -MAX_VX) player.vx = -MAX_VX;

    // integrate (keep previous bottom for proper landing test)
    double prevY = player.y;
    player.vy += GRAVITY * DT;
    if (player.vy > MAX_FALL) player.vy = MAX_FALL;

    player.x += player.vx * DT;
    player.y += player.vy * DT;

    if (player.x < PLAYER_R) { player.x = PLAYER_R;                 player.vx = 0; }
    if (player.x > WIN_W - PLAYER_R) { player.x = WIN_W - PLAYER_R;         player.vx = 0; }

    player.onBoard = false;

    // landing: only when crossing board top from above
    if (player.vy >= 0) {
        for (auto& b : boards) {
            bool withinX = (player.x >= b.x) && (player.x <= b.x + BOARD_W);
            bool wasAbove = (prevY + PLAYER_R) <= b.y;                 // previous bottom above top
            bool nowBelow = (player.y + PLAYER_R) >= b.y;              // current bottom at/under top
            bool withinTop = (player.y + PLAYER_R) <= (b.y + BOARD_H);  // still inside board slab
            if (withinX && wasAbove && nowBelow && withinTop) {
                // snap to surface, stop vertical motion (no auto-bounce)
                player.y = b.y - PLAYER_R;
                player.vy = 0.0;
                player.vx *= SURF_FRI;
                player.onBoard = true;

                if (b.type == 1) takeDamageOnce();
                if (b.hasHeart && !b.heartTaken) { player.hp += 1; b.heartTaken = true; }
                if (b.hasLife && !b.lifeTaken) { if (livesLeft < MAX_LIVES) livesLeft++; b.lifeTaken = true; }
            }
        }
    }

    // jump ONLY on key-press edge while on a board
    if (player.onBoard && jumpPressed) {
        player.vy = JUMP_VEL;
        player.onBoard = false;
    }

    // spikes & dmg cooldown
    if (player.y - PLAYER_R <= THORN_H) takeDamageOnce();
    doDamageCooldown();

    // scrolling world
    const int scroll = 180;
    const double dy = (allowScroll ? scroll : 0) * DT;
    for (auto& b : boards) {
        b.y -= (int)dy;
        b.phase += 0.03f;
        if (allowScroll && b.y + BOARD_H < 0) {
            b.y = WIN_H;
            b.x = rng(0, WIN_W - BOARD_W);
            b.type = (rand() % 5 == 0) ? 1 : 0;
            b.hasHeart = (rand() % 12 == 0);
            b.heartTaken = false;
            b.hasLife = (rand() % 40 == 0);
            b.lifeTaken = false;
            b.hasDemon = (rand() % 3 == 0);
            b.phase = (float)rng(0, 628) / 100.0f;
            levelCount++;
            if (levelCount >= TARGET_LEVEL) state_ = MENU_WIN;
        }
    }

    // Important: if the world scrolls while player is standing on a board,
    // move the player the same amount so they stay 'glued' to the platform.
    if (allowScroll && player.onBoard) {
        player.y -= dy; // keep the player on the board during scrolling
    }

    // fell off-screen
    if (player.y - PLAYER_R > WIN_H) {
        livesLeft--;
        state_ = (livesLeft > 0) ? MENU_FALL : MENU_GAMEOVER;
    }

    lastJump = jumpDown;
}

// -------- UI Screens --------
void drawMenuOverlay(const TCHAR* title, const TCHAR* subtitle) {
    setfillcolor(RGB(0, 0, 0)); setlinecolor(RGB(0, 0, 0));
    solidrectangle(0, 0, WIN_W, WIN_H);
    setbkmode(TRANSPARENT);

    settextcolor(RGB(255, 240, 180)); settextstyle(56, 0, _T("Bahnschrift"));
    outtextxy(WIN_W / 2 - 200, WIN_H / 2 - 120, title);

    settextcolor(RGB(220, 230, 255)); settextstyle(24, 0, _T("Consolas"));
    outtextxy(WIN_W / 2 - 200, WIN_H / 2 - 70, subtitle);

    int bx = WIN_W / 2 - 160, by = WIN_H / 2 + 10, bw = 140, bh = 48, gap = 40;
    for (int i = 0; i < 2; i++) {
        bool sel = (menuSelected == i);
        COLORREF c1 = sel ? RGB(60, 200, 255) : RGB(120, 140, 160);
        COLORREF c2 = sel ? RGB(160, 230, 255) : RGB(180, 190, 200);
        setlinecolor(c2);
        rectangle(bx + i * (bw + gap) - 2, by - 2, bx + i * (bw + gap) + bw + 2, by + bh + 2);
        setfillcolor(c1);
        solidrectangle(bx + i * (bw + gap), by, bx + i * (bw + gap) + bw, by + bh);

        settextcolor(RGB(10, 20, 30)); settextstyle(24, 0, _T("Consolas"));
        if (i == 0) outtextxy(bx + 28 + i * (bw + gap), by + 10, _T("RESTART"));
        else        outtextxy(bx + 45 + i * (bw + gap), by + 10, _T("EXIT"));
    }

    settextcolor(RGB(200, 210, 230)); settextstyle(18, 0, _T("Consolas"));
    outtextxy(WIN_W / 2 - 190, by + bh + 30, _T("Use \x2190/\x2192 to select, Enter to confirm"));
}

// Title screen
void drawTitleScreen() {
    drawGradientBG();
    updateAndDrawStars(2);
    drawFire();

    setbkmode(TRANSPARENT);
    settextcolor(RGB(255, 240, 200)); settextstyle(64, 0, _T("Bahnschrift"));
    outtextxy(WIN_W / 2 - 220, 140, _T("HELL PLUNGE"));

    settextcolor(RGB(240, 110, 110)); settextstyle(28, 0, _T("Consolas"));
    outtextxy(WIN_W / 2 - 190, 220, _T("Demons on the bars. Fire at your feet."));

    int bx = WIN_W / 2 - 210, by = 320, bw = 180, bh = 56, gap = 60;
    for (int i = 0; i < 2; i++) {
        bool sel = (menuSelected == i);
        COLORREF c1 = sel ? RGB(255, 180, 80) : RGB(120, 140, 160);
        COLORREF c2 = sel ? RGB(255, 220, 160) : RGB(180, 190, 200);
        setlinecolor(c2);
        rectangle(bx + i * (bw + gap) - 2, by - 2, bx + i * (bw + gap) + bw + 2, by + bh + 2);
        setfillcolor(c1);
        solidrectangle(bx + i * (bw + gap), by, bx + i * (bw + gap) + bw, by + bh);

        settextcolor(RGB(20, 20, 30)); settextstyle(28, 0, _T("Consolas"));
        if (i == 0) outtextxy(bx + 46 + i * (bw + gap), by + 12, _T("START"));
        else        outtextxy(bx + 54 + i * (bw + gap), by + 12, _T("EXIT"));
    }

    settextcolor(RGB(220, 230, 255)); settextstyle(20, 0, _T("Consolas"));
    outtextxy(60, 420, _T("Controls:  \x2190/\x2192 move    Space=Jump    Esc=Quit"));
    outtextxy(60, 450, _T("Goal: Reach Level 100. Avoid spikes. Grab hearts & lives."));
    outtextxy(60, 480, _T("Tip: You start on the middle platform paused—press Space/Enter."));
}

void handleTitleInput() {
    if (GetAsyncKeyState(VK_LEFT) & 0x8000) menuSelected = 0;
    if (GetAsyncKeyState(VK_RIGHT) & 0x8000) menuSelected = 1;

    if (GetAsyncKeyState(VK_RETURN) & 0x8000) {
        if (menuSelected == 0) {
            resetAll(); // goes to MENU_READY
        }
        else {
            EndBatchDraw(); closegraph(); exit(0);
        }
        Sleep(180);
    }
}

// -------- Main Loop --------
int main() {
    initGame();

    unsigned long long prev_ms = now_ms();
    double accumulator = 0.0;

    while (true) {
        unsigned long long cur_ms = now_ms();
        double frame = (cur_ms - prev_ms) / 1000.0;
        prev_ms = cur_ms;
        if (frame > 0.25) frame = 0.25;
        accumulator += frame;

        while (accumulator >= DT) {
            tickCounter++;

            if (state_ == MENU_TITLE) {
                // no physics
            }
            else if (state_ == MENU_READY) {
                if ((GetAsyncKeyState(VK_SPACE) & 0x8000) || (GetAsyncKeyState(VK_RETURN) & 0x8000)) {
                    state_ = RUNNING;
                }
                updatePhysicsAndCollisions(false); // stand still; no scroll
            }
            else if (state_ == RUNNING) {
                updatePhysicsAndCollisions(true);
            }
            else if (state_ == MENU_FALL) {
                if (GetAsyncKeyState(VK_LEFT) & 0x8000) menuSelected = 0;
                if (GetAsyncKeyState(VK_RIGHT) & 0x8000) menuSelected = 1;
                if (GetAsyncKeyState(VK_RETURN) & 0x8000) {
                    if (menuSelected == 0) resetPlayerAfterFall();
                    else { EndBatchDraw(); closegraph(); return 0; }
                }
            }
            else if (state_ == MENU_GAMEOVER || state_ == MENU_WIN) {
                if (GetAsyncKeyState(VK_LEFT) & 0x8000) menuSelected = 0;
                if (GetAsyncKeyState(VK_RIGHT) & 0x8000) menuSelected = 1;
                if (GetAsyncKeyState(VK_RETURN) & 0x8000) {
                    if (menuSelected == 0) resetAll();
                    else { EndBatchDraw(); closegraph(); return 0; }
                }
            }

            accumulator -= DT;
        }

        // Render
        cleardevice();
        drawGradientBG();
        updateAndDrawStars(3);
        drawFire();
        drawThorns(0, 0);
        drawBoardsAndGifts();

        if (!(player.dmgCooldown && (tickCounter / 3) % 2 == 0)) {
            drawPlayerGlow((int)player.x, (int)player.y);
        }

        drawHUD();

        if (state_ == MENU_TITLE) {
            drawTitleScreen();
            handleTitleInput();
        }
        else if (state_ == MENU_FALL) {
            TCHAR t[64] = { 0 }, sub[64] = { 0 };
            _stprintf_s(t, _T("You Fell!"));
            _stprintf_s(sub, _T("Lives left: %d"), livesLeft);
            drawMenuOverlay(t, sub);
        }
        else if (state_ == MENU_GAMEOVER) {
            drawMenuOverlay(_T("GAME OVER"), _T("All lives lost"));
        }
        else if (state_ == MENU_WIN) {
            drawMenuOverlay(_T("YOU WIN!"), _T("Level 100 reached"));
        }
        else if (state_ == MENU_READY) {
            setbkmode(TRANSPARENT);
            settextcolor(RGB(255, 240, 200)); settextstyle(30, 0, _T("Consolas"));
            outtextxy(WIN_W / 2 - 180, WIN_H / 2 - 120, _T("Press Space or Enter to Begin"));
            rectangle((WIN_W - BOARD_W) / 2 - 4, WIN_H / 2 - 4,
                (WIN_W + BOARD_W) / 2 + 4, WIN_H / 2 + BOARD_H + 4);
        }

        FlushBatchDraw();

        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) break;
        Sleep(1);
    }

    EndBatchDraw();
    closegraph();
    return 0;
}
