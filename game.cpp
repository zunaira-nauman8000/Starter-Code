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