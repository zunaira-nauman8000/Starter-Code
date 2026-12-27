// Project Title: Rush Hour Taxi
// Student Name: Zunaira Nauman
// Roll Number: 260201087
// Course: Programming Fundamentals
// Section: A
#include <GL/glut.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

static const int GRID_N = 20;
static const int MARGIN_X = 20;
static const int CELL_SZ = 40;
static const int BOARD_H = GRID_N * CELL_SZ;
static const int HUD_H = 90;
static const int WIN_W = MARGIN_X * 2 + GRID_N * CELL_SZ;
static const int WIN_H = BOARD_H + HUD_H;

static const int MAX_CARS = 20;
static const int MAX_OBS = 18;
static const int MAX_PASS = 5;

enum ScreenState { SCREEN_MENU, SCREEN_NAME, SCREEN_PLAY, SCREEN_END };

struct Car {
    int r, c;
    int colorId; // 0=cyan, 1=blue, 2=green, 3=purple, 4=orange
    int dir;     // 0=up, 1=down, 2=left, 3=right
    bool active;
};

struct Obstacle {
    int r, c;
    int kind; // 0=tree, 1=box
    bool active;
};

struct Passenger {
    int r, c;
    int destR, destC;
    bool active;
};

static ScreenState screen = SCREEN_MENU;
static int menuChoice = 0;       // 0=Start, 1=Leaderboard
static int taxiColor = 0;        // 0=Yellow, 1=Red
static bool randomTaxi = false;
static char playerName[32] = "Player";
static int nameLen = 0;

static int board[GRID_N][GRID_N]; // 0=road, 1=building
static int taxiR = 0, taxiC = 0;
static int prevTaxiR = 0, prevTaxiC = 0;
static int taxiDir = 3; // 0=up, 1=down, 2=left, 3=right
static int score = 0;
static int dropsCount = 0;
static int overtakesCount = 0;
static int carCount = 6;
static int timeLeftSec = 180;
static int msAccum = 0;
static int trafficTick = 0;

static bool carrying = false;
static int carriedDestR = -1, carriedDestC = -1;
static bool autoMode = false;
static char statusMsg[96] = "Arrow keys: Drive | SPACE: Pick/Drop | A: Auto";
static int statusTimer = 12;

static Car cars[MAX_CARS];
static Obstacle obs[MAX_OBS];
static Passenger pax[MAX_PASS];

static char hsNames[5][32];
static int hsScores[5];

static float cellBottomY(int r) {
    return (float)(BOARD_H - (r + 1) * CELL_SZ);
}

static float cellLeftX(int c) {
    return (float)(MARGIN_X + c * CELL_SZ);
}

static void setStatus(const char* msg, int ticks = 10) {
    std::strncpy(statusMsg, msg, sizeof(statusMsg) - 1);
    statusMsg[sizeof(statusMsg) - 1] = '\0';
    statusTimer = ticks;
}

static void loadHighscores() {
    for (int i = 0; i < 5; i++) {
        std::strcpy(hsNames[i], "---");
        hsScores[i] = 0;
    }
    std::FILE* fp = std::fopen("highscores.txt", "r");
    if (!fp) return;
    for (int i = 0; i < 5; i++) {
        if (std::fscanf(fp, "%31s %d", hsNames[i], &hsScores[i]) != 2) break;
    }
    std::fclose(fp);
}

static void saveHighscore(const char* name, int sc) {
    loadHighscores();
    int pos = -1;
    for (int i = 0; i < 5; i++) {
        if (sc > hsScores[i]) { pos = i; break; }
    }
    if (pos == -1) return;
    for (int i = 4; i > pos; i--) {
        hsScores[i] = hsScores[i - 1];
        std::strcpy(hsNames[i], hsNames[i - 1]);
    }
    hsScores[pos] = sc;
    std::strncpy(hsNames[pos], name[0] ? name : "Player", 31);
    hsNames[pos][31] = '\0';

    std::FILE* fp = std::fopen("highscores.txt", "w");
    if (!fp) return;
    for (int i = 0; i < 5; i++) {
        std::fprintf(fp, "%s %d\n", hsNames[i], hsScores[i]);
    }
    std::fclose(fp);
}

static bool isRoad(int r, int c) {
    return r >= 0 && r < GRID_N && c >= 0 && c < GRID_N && board[r][c] == 0;
}

static bool hasObstacle(int r, int c) {
    for (int i = 0; i < MAX_OBS; i++) {
        if (obs[i].active && obs[i].r == r && obs[i].c == c) return true;
    }
    return false;
}

static int carAt(int r, int c) {
    for (int i = 0; i < MAX_CARS; i++) {
        if (cars[i].active && cars[i].r == r && cars[i].c == c) return i;
    }
    return -1;
}

static int paxAt(int r, int c) {
    for (int i = 0; i < MAX_PASS; i++) {
        if (pax[i].active && pax[i].r == r && pax[i].c == c) return i;
    }
    return -1;
}

static bool isCorner(int r, int c) {
    return (r == 0 || r == GRID_N - 1) && (c == 0 || c == GRID_N - 1);
}

static void generateBoard() {
    for (int r = 0; r < GRID_N; r++) {
        for (int c = 0; c < GRID_N; c++) {
            board[r][c] = 0;
        }
    }
    // Keep every 3rd row/col and all corners open so the board stays connected
    int targetBuildings = (GRID_N * GRID_N * 35) / 100;
    int placed = 0;
    int guard = 0;
    while (placed < targetBuildings && guard < 4000) {
        guard++;
        int r = std::rand() % GRID_N;
        int c = std::rand() % GRID_N;
        if (isCorner(r, c)) continue;
        if (r % 3 == 0 || c % 3 == 0) continue;
        if (board[r][c] == 0) {
            board[r][c] = 1;
            placed++;
        }
    }
}

static void spawnCar(int idx) {
    for (int tries = 0; tries < 300; tries++) {
        int r = std::rand() % GRID_N;
        int c = std::rand() % GRID_N;
        if (!isRoad(r, c) || (r == taxiR && c == taxiC)) continue;
        if (std::abs(r - taxiR) + std::abs(c - taxiC) < 3) continue;
        if (hasObstacle(r, c) || carAt(r, c) != -1 || paxAt(r, c) != -1) continue;
        cars[idx].r = r;
        cars[idx].c = c;
        cars[idx].colorId = std::rand() % 5; // never red or yellow
        cars[idx].dir = std::rand() % 4;
        cars[idx].active = true;
        return;
    }
}

static void spawnPassenger(int idx) {
    for (int tries = 0; tries < 300; tries++) {
        int r = std::rand() % GRID_N;
        int c = std::rand() % GRID_N;
        int dr = std::rand() % GRID_N;
        int dc = std::rand() % GRID_N;
        if (!isRoad(r, c) || !isRoad(dr, dc)) continue;
        if (r == dr && c == dc) continue;
        if (std::abs(r - dr) + std::abs(c - dc) < 5) continue;
        if (hasObstacle(r, c) || hasObstacle(dr, dc)) continue;
        if (carAt(r, c) != -1 || paxAt(r, c) != -1) continue;
        if (r == taxiR && c == taxiC) continue;
        pax[idx].r = r;
        pax[idx].c = c;
        pax[idx].destR = dr;
        pax[idx].destC = dc;
        pax[idx].active = true;
        return;
    }
}

static void ensurePassengerCount() {
    int active = 0;
    for (int i = 0; i < MAX_PASS; i++) if (pax[i].active) active++;
    int target = carrying ? 3 : 4;
    while (active < target) {
        int slot = -1;
        for (int i = 0; i < MAX_PASS; i++) {
            if (!pax[i].active) { slot = i; break; }
        }
        if (slot == -1) break;
        spawnPassenger(slot);
        active++;
    }
}

static void initGame() {
    generateBoard();
    taxiR = 0;
    taxiC = 0;
    prevTaxiR = 0;
    prevTaxiC = 0;
    taxiDir = 3;
    score = 0;
    dropsCount = 0;
    overtakesCount = 0;
    carCount = 6;
    timeLeftSec = 180;
    msAccum = 0;
    trafficTick = 0;
    carrying = false;
    carriedDestR = -1;
    carriedDestC = -1;
    autoMode = false;
    setStatus("Drive to a stick figure and press SPACE to pick up.", 16);

    for (int i = 0; i < MAX_CARS; i++) cars[i].active = false;
    for (int i = 0; i < MAX_OBS; i++) obs[i].active = false;
    for (int i = 0; i < MAX_PASS; i++) pax[i].active = false;

    int obsPlaced = 0;
    int guard = 0;
    while (obsPlaced < 12 && guard < 3000) {
        guard++;
        int r = std::rand() % GRID_N;
        int c = std::rand() % GRID_N;
        if (!isRoad(r, c) || isCorner(r, c) || hasObstacle(r, c)) continue;
        if (r <= 1 && c <= 1) continue;
        obs[obsPlaced].r = r;
        obs[obsPlaced].c = c;
        obs[obsPlaced].kind = obsPlaced % 2;
        obs[obsPlaced].active = true;
        obsPlaced++;
    }

    for (int i = 0; i < carCount; i++) spawnCar(i);
    ensurePassengerCount();
}

static void applyObstacleHit() {
    int pen = (taxiColor == 1) ? 2 : 4; // Red=-2, Yellow=-4
    score -= pen;
    char buf[80];
    std::snprintf(buf, sizeof(buf), "Hit obstacle! -%d pts", pen);
    setStatus(buf, 8);
}

static void applyCarHit() {
    int pen = (taxiColor == 1) ? 3 : 2; // Red=-3, Yellow=-2
    score -= pen;
    char buf[80];
    std::snprintf(buf, sizeof(buf), "Hit another car! -%d pts", pen);
    setStatus(buf, 8);
}

static void moveTaxi(int dr, int dc) {
    if (dr < 0) taxiDir = 0;
    else if (dr > 0) taxiDir = 1;
    else if (dc < 0) taxiDir = 2;
    else if (dc > 0) taxiDir = 3;

    int nr = taxiR + dr;
    int nc = taxiC + dc;
    if (!isRoad(nr, nc)) return;

    if (carAt(nr, nc) != -1) {
        applyCarHit();
        return;
    }
    if (hasObstacle(nr, nc)) {
        applyObstacleHit();
        return;
    }
    int pi = paxAt(nr, nc);
    if (pi != -1) {
        score -= 5;
        pax[pi].active = false;
        ensurePassengerCount();
        setStatus("Hit a passenger! -5 pts", 10);
        return;
    }

    if (carrying) {
        for (int i = 0; i < carCount; i++) {
            if (!cars[i].active) continue;
            int manhattan = std::abs(cars[i].r - nr) + std::abs(cars[i].c - nc);
            if (manhattan == 1 && (cars[i].r != prevTaxiR || cars[i].c != prevTaxiC)) {
                score += 1;
                overtakesCount++;
                setStatus("Overtake bonus! +1 pt", 6);
                break;
            }
        }
    }

    prevTaxiR = taxiR;
    prevTaxiC = taxiC;
    taxiR = nr;
    taxiC = nc;
}

static void interactSpace() {
    if (!carrying) {
        for (int i = 0; i < MAX_PASS; i++) {
            if (!pax[i].active) continue;
            int dist = std::abs(pax[i].r - taxiR) + std::abs(pax[i].c - taxiC);
            if (dist <= 1) {
                carrying = true;
                carriedDestR = pax[i].destR;
                carriedDestC = pax[i].destC;
                pax[i].active = false;
                ensurePassengerCount();
                setStatus("Passenger picked up! Drive to the GREEN cell and press SPACE.", 16);
                return;
            }
        }
        setStatus("Get next to a passenger (distance <= 1) to pick up.", 8);
    } else {
        if (taxiR == carriedDestR && taxiC == carriedDestC) {
            carrying = false;
            score += 10;
            dropsCount++;
            ensurePassengerCount();

            if (dropsCount % 2 == 0 && carCount < MAX_CARS) {
                spawnCar(carCount);
                carCount++;
                setStatus("Dropped! +10 pts (Traffic increased by 1 car)", 14);
            } else {
                setStatus("Passenger dropped! +10 pts", 10);
            }
        } else {
            setStatus("Cannot drop here — reach the GREEN destination first.", 8);
        }
    }
}

static void stepTraffic() {
    static const int drList[4] = {-1, 1, 0, 0};
    static const int dcList[4] = {0, 0, -1, 1};
    for (int i = 0; i < carCount; i++) {
        if (!cars[i].active) continue;
        int d = cars[i].dir;
        int nr = cars[i].r + drList[d];
        int nc = cars[i].c + dcList[d];
        bool blocked = !isRoad(nr, nc) || hasObstacle(nr, nc) ||
                       carAt(nr, nc) != -1 || paxAt(nr, nc) != -1 ||
                       (nr == taxiR && nc == taxiC);
        if (blocked) {
            int order[4];
            int start = std::rand() % 4;
            for (int k = 0; k < 4; k++) order[k] = (start + k) % 4;
            bool moved = false;
            for (int k = 0; k < 4; k++) {
                int nd = order[k];
                int tr = cars[i].r + drList[nd];
                int tc = cars[i].c + dcList[nd];
                if (isRoad(tr, tc) && !hasObstacle(tr, tc) &&
                    carAt(tr, tc) == -1 && paxAt(tr, tc) == -1 &&
                    !(tr == taxiR && tc == taxiC)) {
                    cars[i].dir = nd;
                    cars[i].r = tr;
                    cars[i].c = tc;
                    moved = true;
                    break;
                }
            }
            if (!moved) cars[i].dir = (d + 1) % 4;
        } else {
            cars[i].r = nr;
            cars[i].c = nc;
        }
    }
}

static bool isSafeStep(int r, int c) {
    return isRoad(r, c) && !hasObstacle(r, c) && carAt(r, c) == -1 && paxAt(r, c) == -1;
}

static void stepAutoMode() {
    if (!autoMode || screen != SCREEN_PLAY) return;

    int tr = taxiR, tc = taxiC;
    if (carrying) {
        tr = carriedDestR;
        tc = carriedDestC;
    } else {
        int best = -1, bestD = 999999;
        for (int i = 0; i < MAX_PASS; i++) {
            if (!pax[i].active) continue;
            int d = std::abs(pax[i].r - taxiR) + std::abs(pax[i].c - taxiC);
            if (d < bestD) { bestD = d; best = i; }
        }
        if (best != -1) { tr = pax[best].r; tc = pax[best].c; }
    }

    if (!carrying && std::abs(tr - taxiR) + std::abs(tc - taxiC) <= 1) {
        interactSpace();
        return;
    }
    if (carrying && taxiR == tr && taxiC == tc) {
        interactSpace();
        return;
    }

    static const int drList[4] = {-1, 1, 0, 0};
    static const int dcList[4] = {0, 0, -1, 1};
    int bestDir = -1;
    int bestScore = 999999;

    for (int d = 0; d < 4; d++) {
        int nr = taxiR + drList[d];
        int nc = taxiC + dcList[d];
        if (!isSafeStep(nr, nc)) continue;
        int dist = std::abs(tr - nr) + std::abs(tc - nc);
        int penalty = (nr == prevTaxiR && nc == prevTaxiC) ? 3 : 0;
        if (dist + penalty < bestScore) {
            bestScore = dist + penalty;
            bestDir = d;
        }
    }

    if (bestDir != -1) moveTaxi(drList[bestDir], dcList[bestDir]);
}

static void drawText(float x, float y, const char* s, void* font = GLUT_BITMAP_HELVETICA_18) {
    glRasterPos2f(x, y);
    for (int i = 0; s[i]; i++) glutBitmapCharacter(font, s[i]);
}

static void drawRect(float x1, float y1, float x2, float y2) {
    glBegin(GL_QUADS);
    glVertex2f(x1, y1); glVertex2f(x2, y1);
    glVertex2f(x2, y2); glVertex2f(x1, y2);
    glEnd();
}

static void drawRectOutline(float x1, float y1, float x2, float y2) {
    glBegin(GL_LINE_LOOP);
    glVertex2f(x1, y1); glVertex2f(x2, y1);
    glVertex2f(x2, y2); glVertex2f(x1, y2);
    glEnd();
}

static void drawCircle(float cx, float cy, float rad) {
    glBegin(GL_POLYGON);
    for (int i = 0; i < 18; i++) {
        float a = (2.0f * 3.1415926f * i) / 18.0f;
        glVertex2f(cx + std::cos(a) * rad, cy + std::sin(a) * rad);
    }
    glEnd();
}

static void setCarRGB(int colorId, float& cr, float& cg, float& cb) {
    if (colorId == 0) { cr = 0.08f; cg = 0.78f; cb = 0.88f; }
    else if (colorId == 1) { cr = 0.20f; cg = 0.42f; cb = 0.92f; }
    else if (colorId == 2) { cr = 0.16f; cg = 0.72f; cb = 0.36f; }
    else if (colorId == 3) { cr = 0.64f; cg = 0.28f; cb = 0.84f; }
    else { cr = 0.92f; cg = 0.50f; cb = 0.16f; }
}

static void drawCarShape(int r, int c, int dir, float cr, float cg, float cb, bool isTaxi) {
    float x = cellLeftX(c);
    float y = cellBottomY(r);

    // Shadow
    glColor3f(0.62f, 0.64f, 0.68f);
    drawRect(x + 7, y + 5, x + CELL_SZ - 5, y + CELL_SZ - 9);

    // Wheels
    glColor3f(0.10f, 0.10f, 0.12f);
    if (dir == 0 || dir == 1) {
        drawRect(x + 6, y + 10, x + 10, y + 18);
        drawRect(x + CELL_SZ - 10, y + 10, x + CELL_SZ - 6, y + 18);
        drawRect(x + 6, y + CELL_SZ - 18, x + 10, y + CELL_SZ - 10);
        drawRect(x + CELL_SZ - 10, y + CELL_SZ - 18, x + CELL_SZ - 6, y + CELL_SZ - 10);
    } else {
        drawRect(x + 10, y + 6, x + 18, y + 10);
        drawRect(x + 10, y + CELL_SZ - 10, x + 18, y + CELL_SZ - 6);
        drawRect(x + CELL_SZ - 18, y + 6, x + CELL_SZ - 10, y + 10);
        drawRect(x + CELL_SZ - 18, y + CELL_SZ - 10, x + CELL_SZ - 10, y + CELL_SZ - 6);
    }

    // Body
    glColor3f(cr, cg, cb);
    drawRect(x + 8, y + 8, x + CELL_SZ - 8, y + CELL_SZ - 8);

    // Cabin / roof
    glColor3f(0.20f, 0.25f, 0.32f);
    drawRect(x + 13, y + 13, x + CELL_SZ - 13, y + CELL_SZ - 13);

    // Taxi roof sign & headlights
    if (isTaxi) {
        glColor3f(1.0f, 1.0f, 1.0f);
        drawRect(x + 16, y + 17, x + CELL_SZ - 16, y + CELL_SZ - 17);
        glColor3f(1.0f, 0.96f, 0.75f);
        if (dir == 0) { drawCircle(x + 12, y + CELL_SZ - 9, 2.5f); drawCircle(x + CELL_SZ - 12, y + CELL_SZ - 9, 2.5f); }
        else if (dir == 1) { drawCircle(x + 12, y + 9, 2.5f); drawCircle(x + CELL_SZ - 12, y + 9, 2.5f); }
        else if (dir == 2) { drawCircle(x + 9, y + 12, 2.5f); drawCircle(x + 9, y + CELL_SZ - 12, 2.5f); }
        else { drawCircle(x + CELL_SZ - 9, y + 12, 2.5f); drawCircle(x + CELL_SZ - 9, y + CELL_SZ - 12, 2.5f); }
    }
}

static void drawStickPerson(int r, int c) {
    float x = cellLeftX(c) + CELL_SZ * 0.5f;
    float y = cellBottomY(r) + CELL_SZ * 0.5f;
    glColor3f(0.95f, 0.85f, 0.20f);
    drawCircle(x, y, 13.0f);
    glColor3f(0.08f, 0.08f, 0.10f);
    drawCircle(x, y + 8.0f, 3.8f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex2f(x, y + 4.5f); glVertex2f(x, y - 5.0f);
    glVertex2f(x - 6.0f, y + 1.0f); glVertex2f(x + 6.0f, y + 1.0f);
    glVertex2f(x, y - 5.0f); glVertex2f(x - 5.0f, y - 12.0f);
    glVertex2f(x, y - 5.0f); glVertex2f(x + 5.0f, y - 12.0f);
    glEnd();
    glLineWidth(1.0f);
}

static void drawObstacle(const Obstacle& o) {
    float x = cellLeftX(o.c);
    float y = cellBottomY(o.r);
    if (o.kind == 0) {
        glColor3f(0.42f, 0.24f, 0.12f);
        drawRect(x + 17, y + 6, x + 23, y + 18);
        glColor3f(0.14f, 0.58f, 0.22f);
        drawCircle(x + 20, y + 23, 11.5f);
    } else {
        glColor3f(0.76f, 0.46f, 0.20f);
        drawRect(x + 8, y + 8, x + CELL_SZ - 8, y + CELL_SZ - 8);
        glColor3f(0.42f, 0.24f, 0.10f);
        drawRectOutline(x + 8, y + 8, x + CELL_SZ - 8, y + CELL_SZ - 8);
        glBegin(GL_LINES);
        glVertex2f(x + 8, y + 8); glVertex2f(x + CELL_SZ - 8, y + CELL_SZ - 8);
        glEnd();
    }
}
static void display() {
    glClearColor(0.10f, 0.12f, 0.16f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if (screen == SCREEN_MENU) {
        glColor3f(0.16f, 0.20f, 0.28f);
        drawRect(60, 140, WIN_W - 60, WIN_H - 90);

        glColor3f(1.0f, 0.85f, 0.15f);
        drawText(100, WIN_H - 155, "RUSH HOUR TAXI", GLUT_BITMAP_TIMES_ROMAN_24);

        glColor3f(0.88f, 0.92f, 0.98f);
        drawText(100, WIN_H - 225, menuChoice == 0 ? ">> Start Game" : "   Start Game");
        drawText(100, WIN_H - 265, menuChoice == 1 ? ">> Leaderboard (Top 5)" : "   Leaderboard (Top 5)");

        char taxiLine[96];
        std::snprintf(taxiLine, sizeof(taxiLine), "Taxi Color: %s   [Press T to toggle]",
                      taxiColor == 0 ? "YELLOW" : "RED");
        glColor3f(taxiColor == 0 ? 1.0f : 0.96f, taxiColor == 0 ? 0.86f : 0.30f, 0.20f);
        drawText(100, WIN_H - 335, taxiLine);

        char modeLine[96];
        std::snprintf(modeLine, sizeof(modeLine), "Color Assignment: %s   [Press R to toggle]",
                      randomTaxi ? "RANDOM" : "MANUAL");
        glColor3f(0.75f, 0.90f, 1.0f);
        drawText(100, WIN_H - 375, modeLine);

        if (menuChoice == 1) {
            glColor3f(1.0f, 1.0f, 1.0f);
            drawText(100, WIN_H - 445, "TOP 5 HIGH SCORES (highscores.txt)");
            for (int i = 0; i < 5; i++) {
                char row[96];
                std::snprintf(row, sizeof(row), "%d.  %-18s  %d", i + 1, hsNames[i], hsScores[i]);
                drawText(120, WIN_H - 490 - i * 40, row);
            }
        } else {
            glColor3f(0.78f, 0.82f, 0.88f);
            drawText(100, WIN_H - 455, "Rules: 3 min timer | 100+ pts to win | +10 drop | +1 overtake");
            drawText(100, WIN_H - 495, "Penalties: Person -5 | Red taxi: obs -2, car -3 | Yellow: obs -4, car -2");
        }

        glColor3f(0.65f, 0.72f, 0.80f);
        drawText(100, 185, "UP/DOWN: Select   ENTER: Continue   ESC: Quit");
    } else if (screen == SCREEN_NAME) {
        glColor3f(0.16f, 0.20f, 0.28f);
        drawRect(100, 300, WIN_W - 100, WIN_H - 220);

        glColor3f(1.0f, 0.85f, 0.15f);
        drawText(140, WIN_H - 290, "ENTER DRIVER NAME", GLUT_BITMAP_TIMES_ROMAN_24);

        glColor3f(0.08f, 0.10f, 0.14f);
        drawRect(140, WIN_H - 390, WIN_W - 140, WIN_H - 330);
        glColor3f(1.0f, 1.0f, 1.0f);
        drawText(160, WIN_H - 368, playerName[0] ? playerName : "_");

        glColor3f(0.78f, 0.84f, 0.92f);
        drawText(140, WIN_H - 445, "Type your name, BACKSPACE to fix, ENTER to start shift.");
    } else if (screen == SCREEN_PLAY) {
        // Top HUD
        glColor3f(0.12f, 0.15f, 0.21f);
        drawRect(0, BOARD_H, WIN_W, WIN_H);

        char line1[180];
        std::snprintf(line1, sizeof(line1),
                      "Driver: %s   Score: %d   Drops: %d   Time: %d:%02d   Cars: %d   Auto: %s [A]",
                      playerName, score, dropsCount, timeLeftSec / 60, timeLeftSec % 60,
                      carCount, autoMode ? "ON" : "OFF");
        glColor3f(1.0f, 1.0f, 1.0f);
        drawText(MARGIN_X, BOARD_H + 56, line1);

        char line2[180];
        std::snprintf(line2, sizeof(line2), "%s   |   Carrying: %s   |   Overtakes: %d",
                      statusMsg, carrying ? "YES (GREEN dest)" : "NO", overtakesCount);
        glColor3f(carrying ? 0.45f : 0.78f, carrying ? 0.95f : 0.85f, carrying ? 0.55f : 0.95f);
        drawText(MARGIN_X, BOARD_H + 22, line2);

        // 20x20 Board
        for (int r = 0; r < GRID_N; r++) {
            for (int c = 0; c < GRID_N; c++) {
                float x = cellLeftX(c);
                float y = cellBottomY(r);
                if (board[r][c] == 1) {
                    glColor3f(0.08f, 0.09f, 0.12f);
                    drawRect(x, y, x + CELL_SZ, y + CELL_SZ);
                    glColor3f(0.18f, 0.20f, 0.26f);
                    drawRectOutline(x + 3, y + 3, x + CELL_SZ - 3, y + CELL_SZ - 3);
                } else if (carrying && r == carriedDestR && c == carriedDestC) {
                    glColor3f(0.18f, 0.86f, 0.32f);
                    drawRect(x, y, x + CELL_SZ, y + CELL_SZ);
                    glColor3f(1.0f, 1.0f, 1.0f);
                    drawRectOutline(x + 2, y + 2, x + CELL_SZ - 2, y + CELL_SZ - 2);
                } else {
                    glColor3f(0.94f, 0.95f, 0.96f);
                    drawRect(x, y, x + CELL_SZ, y + CELL_SZ);
                    glColor3f(0.84f, 0.86f, 0.89f);
                    drawRectOutline(x, y, x + CELL_SZ, y + CELL_SZ);
                }
            }
        }

        for (int i = 0; i < MAX_OBS; i++) {
            if (obs[i].active) drawObstacle(obs[i]);
        }
        for (int i = 0; i < MAX_PASS; i++) {
            if (pax[i].active) drawStickPerson(pax[i].r, pax[i].c);
        }
        for (int i = 0; i < carCount; i++) {
            if (!cars[i].active) continue;
            float cr, cg, cb;
            setCarRGB(cars[i].colorId, cr, cg, cb);
            drawCarShape(cars[i].r, cars[i].c, cars[i].dir, cr, cg, cb, false);
        }

        if (taxiColor == 1) drawCarShape(taxiR, taxiC, taxiDir, 0.95f, 0.18f, 0.18f, true);
        else drawCarShape(taxiR, taxiC, taxiDir, 0.98f, 0.85f, 0.12f, true);
    } else {
        glColor3f(0.16f, 0.20f, 0.28f);
        drawRect(100, 260, WIN_W - 100, WIN_H - 200);

        bool won = score >= 100;
        glColor3f(won ? 0.30f : 0.96f, won ? 0.92f : 0.42f, 0.40f);
        drawText(140, WIN_H - 270, won ? "SHIFT COMPLETE — YOU WIN!" : "TIME UP — SHIFT OVER", GLUT_BITMAP_TIMES_ROMAN_24);

        char endBuf[140];
        std::snprintf(endBuf, sizeof(endBuf), "Driver: %s   Score: %d   Drops: %d   Overtakes: %d",
                      playerName, score, dropsCount, overtakesCount);
        glColor3f(1.0f, 1.0f, 1.0f);
        drawText(140, WIN_H - 340, endBuf);

        glColor3f(0.80f, 0.86f, 0.94f);
        drawText(140, WIN_H - 410, "Press R for Main Menu   |   ESC to Exit");
    }

    glutSwapBuffers();
}

static void keyboard(unsigned char key, int, int) {
    if (key == 27) std::exit(0);

    if (screen == SCREEN_MENU) {
        if (key == 't' || key == 'T') taxiColor = 1 - taxiColor;
        else if (key == 'r' || key == 'R') randomTaxi = !randomTaxi;
        else if (key == 13) {
            if (menuChoice == 1) loadHighscores();
            else { nameLen = 0; playerName[0] = '\0'; screen = SCREEN_NAME; }
        }
    } else if (screen == SCREEN_NAME) {
        if (key == 13) {
            if (nameLen == 0) std::strcpy(playerName, "Player");
            if (randomTaxi) taxiColor = std::rand() % 2;
            initGame();
            screen = SCREEN_PLAY;
        } else if (key == 8 || key == 127) {
            if (nameLen > 0) { nameLen--; playerName[nameLen] = '\0'; }
        } else if (key >= 32 && key < 127 && nameLen < 24) {
            playerName[nameLen++] = (char)key;
            playerName[nameLen] = '\0';
        }
    } else if (screen == SCREEN_PLAY) {
        if (key == ' ') interactSpace();
        else if (key == 'a' || key == 'A') {
            autoMode = !autoMode;
            setStatus(autoMode ? "AUTO mode ON" : "AUTO mode OFF", 6);
        }
    } else {
        if (key == 'r' || key == 'R') {
            loadHighscores();
            screen = SCREEN_MENU;
        }
    }
    glutPostRedisplay();
}

static void specialKeys(int key, int, int) {
    if (screen == SCREEN_MENU) {
        if (key == GLUT_KEY_UP || key == GLUT_KEY_DOWN) menuChoice = 1 - menuChoice;
    } else if (screen == SCREEN_PLAY && !autoMode) {
        if (key == GLUT_KEY_UP) moveTaxi(-1, 0);
        else if (key == GLUT_KEY_DOWN) moveTaxi(1, 0);
        else if (key == GLUT_KEY_LEFT) moveTaxi(0, -1);
        else if (key == GLUT_KEY_RIGHT) moveTaxi(0, 1);
    }
    glutPostRedisplay();
}

static void timerFunc(int val) {
    if (screen == SCREEN_PLAY) {
        msAccum += 200;
        if (msAccum >= 1000) {
            msAccum -= 1000;
            if (timeLeftSec > 0) timeLeftSec--;
        }
        trafficTick++;
        if (trafficTick % 2 == 0) stepTraffic();
        if (trafficTick % 3 == 0) stepAutoMode();
        if (statusTimer > 0) statusTimer--;
        if (statusTimer == 0) setStatus("Arrow keys: Drive | SPACE: Pick/Drop | A: Auto", 20);

        if (timeLeftSec <= 0) {
            saveHighscore(playerName, score);
            screen = SCREEN_END;
        }
        glutPostRedisplay();
    }
    glutTimerFunc(200, timerFunc, val);
}

int main(int argc, char** argv) {
    std::srand((unsigned int)std::time(nullptr));
    loadHighscores();
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WIN_W, WIN_H);
    glutCreateWindow("Rush Hour Taxi");
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WIN_W, 0, WIN_H);
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutTimerFunc(200, timerFunc, 0);
    glutMainLoop();
    return 0;
}