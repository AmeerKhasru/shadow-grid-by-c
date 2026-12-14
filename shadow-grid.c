#include <stdio.h>
#include <stdlib.h>

#define ROWS 10
#define COLS 20
#define MAX_LEVELS 2
#define MAX_ENEMIES 4
#define VISION_RADIUS 3
#define HIGHSCORE_FILE "highscore.txt"

typedef enum {
    DIR_NONE = 0,
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT
} Direction;

typedef struct {
    int x;
    int y;
    int dx; // Horizontal patrol step (-1, 0, 1)
    int dy; // Vertical patrol step (-1, 0, 1)
    int active;
} Enemy;

// Load persistent high score from file
int loadHighScore(void) {
    FILE *fp = fopen(HIGHSCORE_FILE, "r");
    int best = 0;
    if (fp != NULL) {
        if (fscanf(fp, "%d", &best) != 1) {
            best = 0;
        }
        fclose(fp);
    }
    return best;
}

// Save updated high score to file
void saveHighScore(int score) {
    FILE *fp = fopen(HIGHSCORE_FILE, "w");
    if (fp != NULL) {
        fprintf(fp, "%d\n", score);
        fclose(fp);
    }
}

// Count total gems on current map
int countGems(char map[ROWS][COLS]) {
    int count = 0;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (map[r][c] == '*') {
                count++;
            }
        }
    }
    return count;
}

// Reveal tiles within Manhattan vision radius around player
void updateVisibility(int px, int py, int visible[ROWS][COLS]) {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int dist = abs(r - py) + abs(c - px);
            if (dist <= VISION_RADIUS) {
                visible[r][c] = 1;
            }
        }
    }
}

// Copy level layout and spawn patrol enemies
void loadLevel(int levelIndex, char map[ROWS][COLS], int *px, int *py,
               Enemy enemies[MAX_ENEMIES], int *enemyCount, int visible[ROWS][COLS]) {
    const char *levels[MAX_LEVELS][ROWS] = {
        {
            "####################",
            "#...*....#...^..*..#",
            "#..###...#...###...#",
            "#........#.........#",
            "#..*...#####...*...#",
            "#......^...........#",
            "#...###.....###....#",
            "#..*..#...^...#..E.#",
            "#.....#.......#....#",
            "####################"
        },
        {
            "####################",
            "#.*.....###.....*..#",
            "#..###...^...###...#",
            "#....#.......#.....#",
            "#..^...#####...^...#",
            "#........*.........#",
            "#..###.......###...#",
            "#..*..#...^......E.#",
            "#.....#.......#....#",
            "####################"
        }
    };

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            map[r][c] = levels[levelIndex][r][c];
            visible[r][c] = 0; // Reset fog of war per level
        }
    }

    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemies[i].active = 0;
    }

    *px = 1;
    *py = 1;
    *enemyCount = 0;

    // Configure patrol enemies per level
    if (levelIndex == 0) {
        enemies[0] = (Enemy){6, 3, 1, 0, 1};
        enemies[1] = (Enemy){14, 5, -1, 0, 1};
        *enemyCount = 2;
    } else {
        enemies[0] = (Enemy){7, 3, 1, 0, 1};
        enemies[1] = (Enemy){12, 6, -1, 0, 1};
        enemies[2] = (Enemy){4, 8, 1, 0, 1};
        *enemyCount = 3;
    }

    updateVisibility(*px, *py, visible);
}

// Find active enemy at (x, y), or return -1
int findEnemyAt(Enemy enemies[MAX_ENEMIES], int enemyCount, int x, int y) {
    for (int i = 0; i < enemyCount; i++) {
        if (enemies[i].active && enemies[i].x == x && enemies[i].y == y) {
            return i;
        }
    }
    return -1;
}

void drawScreen(char map[ROWS][COLS], int px, int py, int hp, int score,
                int highScore, int gemsLeft, int level, int fogEnabled,
                int visible[ROWS][COLS], Enemy enemies[MAX_ENEMIES], int enemyCount) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif

    printf("=== ASCII QUEST (FULL STAGES 1-6) ===\n");
    printf("Level: %d/%d | HP: %d | Score: %d | Best: %d | Gems: %d\n",
           level + 1, MAX_LEVELS, hp, score, highScore, gemsLeft);
    printf("Move: W/A/S/D + Enter | Fog Toggle: F + Enter | Quit: Q + Enter\n\n");

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            // Hide unexplored tiles when fog of war is active
            if (fogEnabled && !visible[r][c]) {
                printf(" ");
                continue;
            }

            if (r == py && c == px) {
                printf("@");
            } else if (findEnemyAt(enemies, enemyCount, c, r) != -1) {
                printf("G");
            } else {
                printf("%c", map[r][c]);
            }
        }
        printf("\n");
    }

    printf("\nLegend: @=Player  G=Enemy  *=Gem  ^=Trap(-1 HP)  E=Exit  #=Wall\n");
}

Direction parseInput(char ch, int *shouldQuit, int *toggleFog) {
    if (ch >= 'A' && ch <= 'Z') {
        ch = ch + ('a' - 'A');
    }

    switch (ch) {
        case 'w': return DIR_UP;
        case 's': return DIR_DOWN;
        case 'a': return DIR_LEFT;
        case 'd': return DIR_RIGHT;
        case 'f': *toggleFog = 1; return DIR_NONE;
        case 'q': *shouldQuit = 1; return DIR_NONE;
        default:  return DIR_NONE;
    }
}

// Move player and resolve tile or enemy interactions
void tryMovePlayer(char map[ROWS][COLS], int *px, int *py, Direction dir,
                   int *hp, int *score, int *gemsLeft, int *levelCleared,
                   int *exitLockedMsg, char *statusMsg,
                   Enemy enemies[MAX_ENEMIES], int enemyCount) {
    int nx = *px;
    int ny = *py;

    switch (dir) {
        case DIR_UP:    ny--; break;
        case DIR_DOWN:  ny++; break;
        case DIR_LEFT:  nx--; break;
        case DIR_RIGHT: nx++; break;
        case DIR_NONE:  return;
    }

    if (nx < 0 || nx >= COLS || ny < 0 || ny >= ROWS || map[ny][nx] == '#') {
        return;
    }

    // Check collision with patrol enemy
    if (findEnemyAt(enemies, enemyCount, nx, ny) != -1) {
        (*hp)--;
        snprintf(statusMsg, 100, "Hit patrol enemy G! -1 HP");
        return;
    }

    char tile = map[ny][nx];

    if (tile == '*') {
        *score += 10;
        (*gemsLeft)--;
        map[ny][nx] = '.';
        snprintf(statusMsg, 100, "Collected a gem! +10 score");
    } else if (tile == '^') {
        (*hp)--;
        map[ny][nx] = '.'; // Disarm trap once triggered
        snprintf(statusMsg, 100, "Stepped on a trap! -1 HP");
    } else if (tile == 'E') {
        if (*gemsLeft == 0) {
            *score += 50;
            *levelCleared = 1;
            snprintf(statusMsg, 100, "Exit unlocked! +50 bonus");
        } else {
            *exitLockedMsg = 1;
            return;
        }
    }

    *px = nx;
    *py = ny;
}

// Turn-based patrol AI for enemies
void updateEnemies(char map[ROWS][COLS], Enemy enemies[MAX_ENEMIES], int enemyCount,
                   int px, int py, int *hp, char *statusMsg) {
    for (int i = 0; i < enemyCount; i++) {
        if (!enemies[i].active) {
            continue;
        }

        int tx = enemies[i].x + enemies[i].dx;
        int ty = enemies[i].y + enemies[i].dy;

        // Reverse patrol direction if blocked by wall, boundary, or exit
        if (tx < 0 || tx >= COLS || ty < 0 || ty >= ROWS ||
            map[ty][tx] == '#' || map[ty][tx] == 'E') {
            enemies[i].dx = -enemies[i].dx;
            enemies[i].dy = -enemies[i].dy;
            tx = enemies[i].x + enemies[i].dx;
            ty = enemies[i].y + enemies[i].dy;
        }

        // Move if space is clear and not occupied by another enemy
        if (tx >= 0 && tx < COLS && ty >= 0 && ty < ROWS &&
            map[ty][tx] != '#' && map[ty][tx] != 'E' &&
            findEnemyAt(enemies, enemyCount, tx, ty) == -1) {
            enemies[i].x = tx;
            enemies[i].y = ty;
        }

        // Damage player if enemy reaches player tile
        if (enemies[i].x == px && enemies[i].y == py) {
            (*hp)--;
            snprintf(statusMsg, 100, "Enemy G attacked you! -1 HP");
        }
    }
}

int main(void) {
    char map[ROWS][COLS];
    int visible[ROWS][COLS];
    Enemy enemies[MAX_ENEMIES];

    int px = 1, py = 1;
    int hp = 5;
    int score = 0;
    int highScore = loadHighScore();
    int level = 0;
    int enemyCount = 0;
    int gemsLeft = 0;
    int fogEnabled = 1;
    int shouldQuit = 0;

    loadLevel(level, map, &px, &py, enemies, &enemyCount, visible);
    gemsLeft = countGems(map);

    char statusMsg[100] = "Explore carefully and collect all gems.";
    int endState = 0; // 0 = playing, 1 = victory, 2 = game over

    while (!shouldQuit && hp > 0 && endState == 0) {
        updateVisibility(px, py, visible);
        drawScreen(map, px, py, hp, score, highScore, gemsLeft, level,
                   fogEnabled, visible, enemies, enemyCount);

        printf("Status: %s\n", statusMsg);
        statusMsg[0] = '\0';

        printf("Enter action: ");
        char input;
        if (scanf(" %c", &input) != 1) {
            break;
        }

        int toggleFog = 0;
        int exitLockedMsg = 0;
        int levelCleared = 0;

        Direction dir = parseInput(input, &shouldQuit, &toggleFog);

        if (toggleFog) {
            fogEnabled = !fogEnabled;
            snprintf(statusMsg, 100, "Fog of War %s", fogEnabled ? "enabled" : "disabled");
            continue;
        }

        if (shouldQuit || dir == DIR_NONE) {
            continue;
        }

        tryMovePlayer(map, &px, &py, dir, &hp, &score, &gemsLeft,
                      &levelCleared, &exitLockedMsg, statusMsg,
                      enemies, enemyCount);

        if (exitLockedMsg) {
            snprintf(statusMsg, 100, "Exit locked! Collect all gems first (%d left).", gemsLeft);
        }

        if (hp <= 0) {
            endState = 2;
            break;
        }

        if (levelCleared) {
            level++;
            if (level >= MAX_LEVELS) {
                endState = 1;
                break;
            }
            loadLevel(level, map, &px, &py, enemies, &enemyCount, visible);
            gemsLeft = countGems(map);
            snprintf(statusMsg, 100, "Advancing to Level %d!", level + 1);
            continue;
        }

        // Advance enemies one turn after player action
        updateEnemies(map, enemies, enemyCount, px, py, &hp, statusMsg);
        updateVisibility(px, py, visible);

        if (hp <= 0) {
            endState = 2;
        }
    }

    if (score > highScore) {
        highScore = score;
        saveHighScore(highScore);
    }

    // Show final screen
    fogEnabled = 0; // Reveal full map on end screen
    drawScreen(map, px, py, hp, score, highScore, gemsLeft, level,
               fogEnabled, visible, enemies, enemyCount);

    if (endState == 1) {
        printf("\n=== VICTORY SCREEN ===\n");
        printf("You cleared all %d levels!\n", MAX_LEVELS);
    } else if (endState == 2) {
        printf("\n=== GAME OVER SCREEN ===\n");
        printf("You ran out of HP.\n");
    } else {
        printf("\n=== GAME EXITED ===\n");
    }

    printf("Final Score: %d | High Score: %d\n", score, highScore);
    return 0;
}
