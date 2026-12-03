//#define NOMINMAX
//#include <graphics.h>
//#include <windows.h>
//#include <conio.h>
//#include <cmath>
//#include <vector>
//#include <ctime>
//#include <algorithm>
//
//constexpr int W = 600, H = 800, HUD_H = 72, PAD_H = 16, PAD_Y = H - 90, BRICK_GAP = 6, BRICK_H = 26, COLS = 6, MAX_ROWS = 10, R = 8, MAX_LEVEL = 5;
//constexpr double BASE_SPEED = 420.0, SPEED_RAMP = 40.0, PAD_ACCEL = 2400.0, PAD_FRICTION = 2800.0, PAD_MAX_V = 680.0;
//constexpr int MULTI_SECONDS = 10;
//
//#define C_ORANGE  RGB(247,148,29)
//#define C_BLACK   RGB(25,25,25)
//#define C_BLUE    RGB(31,92,180)
//#define C_GREEN   RGB(92,153,72)
//#define C_RED     RGB(200,60,60)
//#define C_SAND    RGB(232,220,200)
//#define C_GREY    RGB(170,170,180)
//
//struct Brick { int bx1, by1, bx2, by2; int hp; int type; COLORREF color; bool alive; };
//struct Drop { float x, y, vy; int type; bool alive; };
//struct Ball { double x, y, vx, vy; bool alive; bool isMain; };
//
//Brick bricks[MAX_ROWS][COLS];
//std::vector<Drop> drops;
//std::vector<Ball> balls;
//
//int level = 1, rows = 5;
//int padW = 120; double padX = (W - 120) / 2.0, padV = 0.0;
//int score = 0, lives = 3;
//bool launched = false, paused = false;
//
//int combo = 0, comboTarget = 8, oneUpTimer = 0;
//bool multiActive = false; DWORD multiEndMs = 0;
//double movePhase = 0.0;
//
//inline int brickW() { return (W - (COLS + 1) * BRICK_GAP) / COLS; }
//double clampd(double v, double lo, double hi) { return v < lo ? lo : (v > hi ? hi : v); }
//
//void textNaruto(int h, COLORREF color) { LOGFONT f{}; gettextstyle(&f); f.lfHeight = h; f.lfWeight = 700; wcscpy_s(f.lfFaceName, L"Segoe UI"); settextstyle(&f); settextcolor(color); setbkmode(TRANSPARENT); }
//
//void drawLeaf(int cx, int cy, float s) {
//    setlinecolor(C_BLACK); setfillcolor(C_ORANGE); solidcircle(cx, cy, (int)(18 * s));
//    setlinecolor(C_BLACK); setfillcolor(RGB(255, 240, 200)); solidcircle(cx, cy, (int)(14 * s));
//    setlinecolor(C_GREEN); arc(cx - (int)(10 * s), cy - (int)(10 * s), cx + (int)(10 * s), cy + (int)(10 * s), -0.6, 4.7);
//    line(cx + (int)(10 * s), cy, cx + (int)(22 * s), cy - (int)(6 * s));
//}
//
//void drawNarutoFace(int cx, int cy, float s) {
//    setfillcolor(RGB(255, 224, 170)); setlinecolor(C_BLACK);
//    solidroundrect(cx - (int)(50 * s), cy - (int)(40 * s), cx + (int)(50 * s), cy + (int)(40 * s), (int)(20 * s), (int)(20 * s));
//    setfillcolor(RGB(240, 240, 240)); setlinecolor(C_BLACK);
//    solidrectangle(cx - (int)(60 * s), cy - (int)(58 * s), cx + (int)(60 * s), cy - (int)(28 * s));
//    setfillcolor(C_BLUE); solidrectangle(cx - (int)(58 * s), cy - (int)(56 * s), cx + (int)(58 * s), cy - (int)(30 * s));
//    drawLeaf(cx, cy - (int)(43 * s), 0.7f * s);
//    setfillcolor(RGB(255, 200, 80)); setlinecolor(C_BLACK);
//    POINT hair1[] = { {cx - (int)(60 * s),cy - (int)(58 * s)},{cx - (int)(40 * s),cy - (int)(100 * s)},{cx - (int)(20 * s),cy - (int)(58 * s)} };
//    POINT hair2[] = { {cx - (int)(20 * s),cy - (int)(58 * s)},{cx,cy - (int)(98 * s)},{cx + (int)(20 * s),cy - (int)(58 * s)} };
//    POINT hair3[] = { {cx + (int)(20 * s),cy - (int)(58 * s)},{cx + (int)(40 * s),cy - (int)(100 * s)},{cx + (int)(60 * s),cy - (int)(58 * s)} };
//    solidpolygon(hair1, 3); solidpolygon(hair2, 3); solidpolygon(hair3, 3);
//    setfillcolor(C_BLACK); solidcircle(cx - (int)(20 * s), cy - (int)(10 * s), (int)(5 * s));
//    solidcircle(cx + (int)(20 * s), cy - (int)(10 * s), (int)(5 * s));
//    setlinecolor(C_BLACK); line(cx - (int)(30 * s), cy + (int)(5 * s), cx - (int)(8 * s), cy + (int)(0 * s));
//    line(cx - (int)(30 * s), cy + (int)(15 * s), cx - (int)(8 * s), cy + (int)(10 * s));
//    line(cx - (int)(30 * s), cy + (int)(25 * s), cx - (int)(8 * s), cy + (int)(20 * s));
//    line(cx + (int)(30 * s), cy + (int)(5 * s), cx + (int)(8 * s), cy + (int)(0 * s));
//    line(cx + (int)(30 * s), cy + (int)(15 * s), cx + (int)(8 * s), cy + (int)(10 * s));
//    line(cx + (int)(30 * s), cy + (int)(25 * s), cx + (int)(8 * s), cy + (int)(20 * s));
//    arc(cx - (int)(15 * s), cy + (int)(18 * s), cx + (int)(15 * s), cy + (int)(30 * s), 3.5, 5.9);
//}
//
//double currentBallSpeed() { return BASE_SPEED + (level - 1) * SPEED_RAMP; }
//
//void clearBalls() { balls.clear(); }
//void addBall(bool isMain, double sp) { Ball b; b.x = padX + padW / 2.0; b.y = PAD_Y - R - 1; b.vx = 0; b.vy = -sp; b.alive = true; b.isMain = isMain; balls.push_back(b); }
//void resetBallAndStick() { launched = false; clearBalls(); addBall(true, currentBallSpeed()); }
//
//void initBricks() {
//    int w = brickW(), y = HUD_H + 90;
//    COLORREF rowsC[5] = { C_ORANGE,C_BLUE,C_GREEN,C_RED,C_SAND };
//    srand(level * 1337);
//    for (int r = 0; r < rows; r++) {
//        int x = BRICK_GAP;
//        for (int c = 0; c < COLS; c++) {
//            int type = 0, hp = 1; COLORREF col = rowsC[r % 5];
//            if (level >= 3 && r < 2) { type = 1; hp = 2; col = RGB(255, 170, 70); }
//            if (level == 4 && r == 0) { type = 3; hp = 1; col = RGB(255, 210, 210); }
//            if (level == 5 && (rand() % 5 == 0)) { type = 2; hp = 999; col = C_GREY; }
//            bricks[r][c] = { x,y,x + w,y + BRICK_H,hp,type,col,true };
//            x += w + BRICK_GAP;
//        }
//        y += BRICK_H + BRICK_GAP;
//    }
//}
//
//void drawBG() {
//    if (level == 1) { setfillcolor(RGB(252, 240, 220)); }
//    if (level == 2) { setfillcolor(RGB(220, 235, 255)); }
//    if (level == 3) { setfillcolor(RGB(225, 248, 230)); }
//    if (level == 4) { setfillcolor(RGB(255, 228, 236)); }
//    if (level == 5) { setfillcolor(RGB(240, 240, 244)); }
//    solidrectangle(0, 0, W, H);
//    drawNarutoFace(W - 100, HUD_H - 10, 0.7f);
//}
//
//void drawHUD() {
//    setfillcolor(RGB(245, 245, 245)); solidrectangle(0, 0, W, HUD_H);
//    setlinecolor(RGB(210, 210, 210)); line(0, HUD_H, W, HUD_H);
//    drawLeaf(34, 36, 1.05f);
//    textNaruto(22, C_BLACK);
//    wchar_t buf[220]; swprintf_s(buf, L"Score:%d   Lives:%d   Level:%d", score, lives, level); outtextxy(64, 18, buf);
//    if (oneUpTimer > 0) { textNaruto(24, C_ORANGE); outtextxy(W - 135, 12, L"+1 LIFE"); }
//    if (multiActive) {
//        DWORD now = GetTickCount(); int remain = (int)std::max(0, int(multiEndMs > now ? (multiEndMs - now + 999) / 1000 : 0));
//        textNaruto(20, RGB(30, 90, 200)); wchar_t mb[64]; swprintf_s(mb, L"Shadow Clone: %ds", remain); outtextxy(W - 240, 44, mb);
//    }
//}
//
//bool ghostVisible() { return ((GetTickCount() / 500) % 2) == 0; }
//
//void brickRectNow(int r, int c, RECT& rc) {
//    Brick& b = bricks[r][c];
//    int x1 = b.bx1, x2 = b.bx2, y1 = b.by1, y2 = b.by2;
//    if (level >= 2 && (r % 2 == 0)) { double amp = 10 + 5 * level; double off = amp * std::sin(movePhase + r * 0.6); x1 += (int)off; x2 += (int)off; }
//    rc.left = x1; rc.right = x2; rc.top = y1; rc.bottom = y2;
//}
//
//void drawBricks() {
//    for (int r = 0; r < rows; r++) {
//        for (int c = 0; c < COLS; c++) {
//            auto& b = bricks[r][c]; if (!b.alive) continue;
//            if (b.type == 3 && !ghostVisible()) continue;
//            RECT rc; brickRectNow(r, c, rc);
//            setfillcolor(b.color); solidrectangle(rc.left, rc.top, rc.right, rc.bottom);
//            setlinecolor(C_BLACK); rectangle(rc.left, rc.top, rc.right, rc.bottom);
//            if (b.type == 2) { setlinecolor(RGB(90, 90, 100)); line(rc.left, rc.top, rc.right, rc.bottom); line(rc.right, rc.top, rc.left, rc.bottom); }
//        }
//    }
//}
//
//void drawPaddle() { setfillcolor(C_BLUE); solidrectangle((int)padX, PAD_Y, (int)(padX + padW), PAD_Y + PAD_H); }
//void drawBalls() { for (auto& b : balls) { if (!b.alive) continue; setfillcolor(b.isMain ? C_RED : RGB(255, 110, 110)); solidcircle((int)b.x, (int)b.y, R); } }
//
//void drawDrops() {
//    for (auto& d : drops) {
//        if (!d.alive) continue;
//        if (d.type == 0) {
//            setfillcolor(RGB(230, 50, 80)); solidcircle((int)d.x, (int)d.y, 7); solidcircle((int)d.x - 6, (int)d.y, 7);
//            POINT tri[3] = { {(int)d.x - 12,(int)d.y - 2},{(int)d.x + 12,(int)d.y - 2},{(int)d.x,(int)d.y + 12} }; solidpolygon(tri, 3);
//        }
//        else { setfillcolor(RGB(255, 170, 50)); solidcircle((int)d.x, (int)d.y, 9); setlinecolor(C_BLACK); circle((int)d.x, (int)d.y, 11); }
//    }
//}
//
//void spawnDrop(int cx, int cy) {
//    int r = rand() % 100;
//    if (r < 16) { Drop d{ (float)cx,(float)cy,(float)(120 + 10 * level),0,true }; drops.push_back(d); }
//    else if (r < 26) { Drop d{ (float)cx,(float)cy,(float)(120 + 10 * level),1,true }; drops.push_back(d); }
//}
//
//bool allCleared() { for (int r = 0; r < rows; r++)for (int c = 0; c < COLS; c++) if (bricks[r][c].alive) return false; return true; }
//
//void reflectFromPaddle(Ball& b) {
//    double center = padX + padW / 2.0; double t = (b.x - center) / (padW / 2.0); t = clampd(t, -1.0, 1.0);
//    double sp = currentBallSpeed(); b.vx = t * sp * 0.9; b.vy = -std::sqrt(std::max(0.2, sp * sp - b.vx * b.vx));
//}
//
//void stickToPaddleIfNotLaunched() { if (!launched) for (auto& b : balls) { b.x = padX + padW / 2.0; b.y = PAD_Y - R - 1; } }
//
//void handleInput(double dt) {
//    bool left = (GetAsyncKeyState(VK_LEFT) & 0x8000), right = (GetAsyncKeyState(VK_RIGHT) & 0x8000);
//    double a = 0.0; if (left) a -= PAD_ACCEL; if (right) a += PAD_ACCEL;
//    if (a == 0.0) { if (padV > 0) { padV = std::max(0.0, padV - PAD_FRICTION * dt); } else if (padV < 0) { padV = std::min(0.0, padV + PAD_FRICTION * dt); } }
//    else { padV += a * dt; padV = clampd(padV, -PAD_MAX_V, PAD_MAX_V); }
//    padX += padV * dt; if (padX < 0) { padX = 0; padV = 0; } if (padX + padW > W) { padX = W - padW; padV = 0; }
//    stickToPaddleIfNotLaunched();
//    if (!launched && (GetAsyncKeyState(VK_SPACE) & 0x8000)) { launched = true; reflectFromPaddle(balls[0]); }
//}
//
//void updateDrops(double dt) {
//    for (auto& d : drops) {
//        if (!d.alive) continue;
//        d.y += d.vy * dt; if (d.y > H + 24) d.alive = false;
//        if (d.y >= PAD_Y - 8 && d.y <= PAD_Y + PAD_H + 8 && d.x >= padX - 10 && d.x <= padX + padW + 10) {
//            if (d.type == 0) { lives = std::min(lives + 1, 9); oneUpTimer = 50; }
//            else { if (!multiActive) { multiActive = true; multiEndMs = GetTickCount() + MULTI_SECONDS * 1000; Ball clone = balls[0]; clone.isMain = false; clone.vx = -balls[0].vx; clone.vy = balls[0].vy; balls.push_back(clone); } else { multiEndMs = GetTickCount() + MULTI_SECONDS * 1000; } }
//            d.alive = false;
//        }
//    }
//    drops.erase(std::remove_if(drops.begin(), drops.end(), [](const Drop& k) {return !k.alive; }), drops.end());
//}
//
//void endMultiballIfExpired() {
//    if (multiActive && GetTickCount() >= multiEndMs) {
//        multiActive = false;
//        Ball mainBall; bool haveMain = false;
//        for (auto& b : balls) if (b.alive && b.isMain) { mainBall = b; haveMain = true; break; }
//        balls.clear();
//        if (haveMain) balls.push_back(mainBall);
//        else { lives--; resetBallAndStick(); }
//    }
//}
//
//void updateBalls(double dt) {
//    for (auto& b : balls) {
//        if (!b.alive) continue;
//        b.x += b.vx * dt; b.y += b.vy * dt;
//        if (b.x <= R) { b.x = R; b.vx = -b.vx; }
//        if (b.x >= W - R) { b.x = W - R; b.vx = -b.vx; }
//        if (b.y <= HUD_H + R) { b.y = HUD_H + R; b.vy = -b.vy; }
//        if (b.y + R >= PAD_Y && b.y - R <= PAD_Y + PAD_H && b.x >= padX - R && b.x <= padX + padW + R && b.vy > 0) { b.y = PAD_Y - R - 1; reflectFromPaddle(b); if (b.isMain) combo = 0; }
//        if (b.y >= H + R) {
//            if (multiActive && !b.isMain) { b.alive = false; continue; }
//            if (b.isMain) { lives--; combo = 0; resetBallAndStick(); return; }
//            b.alive = false;
//        }
//        for (int r = 0; r < rows; r++) for (int c = 0; c < COLS; c++) {
//            auto& br = bricks[r][c]; if (!br.alive) continue;
//            if (br.type == 3 && !ghostVisible()) continue;
//            RECT rc; brickRectNow(r, c, rc);
//            int nx = (int)clampd(b.x, rc.left, rc.right); int ny = (int)clampd(b.y, rc.top, rc.bottom);
//            int dx = (int)b.x - nx, dy = (int)b.y - ny;
//            if (dx * dx + dy * dy <= R * R) {
//                if (std::abs(dx) > std::abs(dy)) b.vx = -b.vx; else b.vy = -b.vy;
//                if (br.type != 2) { br.hp--; if (br.hp <= 0) { br.alive = false; score += 10; spawnDrop((rc.left + rc.right) / 2, (rc.top + rc.bottom) / 2); } else { br.color = RGB(255, 140, 60); } }
//                else { score += 1; }
//                if (b.isMain) { combo++; if (combo >= comboTarget) { lives = std::min(lives + 1, 9); combo = 0; oneUpTimer = 50; } }
//                return;
//            }
//        }
//    }
//    balls.erase(std::remove_if(balls.begin(), balls.end(), [](const Ball& k) {return !k.alive; }), balls.end());
//}
//
//void centerText(const wchar_t* t, int h, COLORREF col) { textNaruto(h, col); int tw = textwidth(t), th = textheight(t); outtextxy((W - tw) / 2, (H - th) / 2, t); }
//
//int runMenu() {
//    int sel = 0;
//    while (true) {
//        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) return 1;
//        setfillcolor(RGB(242, 242, 246)); solidrectangle(0, 0, W, H);
//        drawNarutoFace(W / 2, H / 2 - 130, 1.3f);
//        textNaruto(44, C_ORANGE); outtextxy(W / 2 - 160, H / 2 - 210, L"NARUTO BREAKOUT");
//        textNaruto(26, C_BLACK); outtextxy(W / 2 - 120, H / 2 - 70, L"START GAME");
//        outtextxy(W / 2 - 120, H / 2 - 30, L"EXIT GAME");
//        setlinecolor(C_BLACK);
//        if (sel == 0) rectangle(W / 2 - 130, H / 2 - 74, W / 2 + 130, H / 2 - 44);
//        else       rectangle(W / 2 - 130, H / 2 - 34, W / 2 + 130, H / 2 - 4);
//        FlushBatchDraw(); cleardevice();
//        if (GetAsyncKeyState(VK_UP) & 0x8000) { sel = 0; Sleep(150); }
//        if (GetAsyncKeyState(VK_DOWN) & 0x8000) { sel = 1; Sleep(150); }
//        if (GetAsyncKeyState(VK_RETURN) & 0x8000) { return sel; }
//        Sleep(10);
//    }
//}
//
//void drawFrame() { drawBG(); drawHUD(); drawBricks(); drawPaddle(); drawBalls(); drawDrops(); }
//
//int main() {
//    srand((unsigned)time(nullptr));
//    initgraph(W, H); BeginBatchDraw();
//    int menuChoice = runMenu(); if (menuChoice == 1) { EndBatchDraw(); closegraph(); return 0; }
//    level = 1; score = 0; lives = 3; movePhase = 0; initBricks(); resetBallAndStick();
//
//    DWORD prev = GetTickCount();
//    while (true) {
//        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) break;
//        if (GetAsyncKeyState('P') & 0x8000) { paused = !paused; Sleep(200); }
//        if (GetAsyncKeyState('R') & 0x8000) { level = 1; score = 0; lives = 3; movePhase = 0; initBricks(); resetBallAndStick(); }
//
//        DWORD now = GetTickCount(); double dt = std::min(0.033, (now - prev) / 1000.0); prev = now;
//        if (!paused) {
//            handleInput(dt);
//            if (launched) updateBalls(dt);
//            updateDrops(dt);
//            if (level >= 2) movePhase += dt * 2.0;
//            if (oneUpTimer > 0) oneUpTimer--;
//            if (multiActive) { if (GetTickCount() >= multiEndMs) endMultiballIfExpired(); }
//        }
//
//        if (allCleared()) {
//            level++; drawFrame(); centerText(L"WIN — Next Level [Space]", 36, C_ORANGE); FlushBatchDraw();
//            while (!(GetAsyncKeyState(VK_SPACE) & 0x8000)) Sleep(10);
//            if (level > MAX_LEVEL) { level = 1; score = 0; lives = 3; }
//            rows = 5 + std::min(level - 1, 5); padW = std::max(84, 120 - (level - 1) * 10); padV = 0; drops.clear(); combo = 0; oneUpTimer = 0; multiActive = false; movePhase = 0;
//            initBricks(); resetBallAndStick();
//        }
//        if (lives < 0) {
//            drawFrame(); centerText(L"LOSE — Restart [R]", 40, C_RED); FlushBatchDraw();
//            while (!(GetAsyncKeyState('R') & 0x8000) && !(GetAsyncKeyState(VK_ESCAPE) & 0x8000)) Sleep(10);
//            if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) break;
//            level = 1; score = 0; lives = 3; movePhase = 0; initBricks(); resetBallAndStick();
//        }
//
//        drawFrame();
//        FlushBatchDraw(); cleardevice(); Sleep(1);
//    }
//    EndBatchDraw(); closegraph(); return 0;
//}
