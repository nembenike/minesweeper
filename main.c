#include <stdio.h>
#include <curses.h>
#include <stdlib.h>
#include <time.h>

#define MAP_WIDTH 16
#define MAP_HEIGHT 16
#define BOMB_AMOUNT 40

typedef enum {
    NORMAL,
    BOMB
} TileType;

typedef enum {
    PLAYING,
    WON,
    LOST
} GameState;

typedef struct {
    int pos_x;
    int pos_y;
} Selection;

typedef struct {
    TileType tiles[MAP_WIDTH][MAP_HEIGHT];
    int revealed[MAP_WIDTH][MAP_HEIGHT];
    int flagged[MAP_WIDTH][MAP_HEIGHT];
} Map;

int count_neighbors(const Map* map, int x, int y);

void initialize_map(Map* map) {
    for (int x = 0; x < MAP_WIDTH; x++) {
        for (int y = 0; y < MAP_HEIGHT; y++) {
            map->tiles[x][y] = NORMAL;
            map->revealed[x][y] = 0;
            map->flagged[x][y] = 0;
        }
    }
    int bombs_placed = 0;
    while (bombs_placed < BOMB_AMOUNT) {
        int x = rand() % MAP_WIDTH;
        int y = rand() % MAP_HEIGHT;
        if (map->tiles[x][y] != BOMB) {
            map->tiles[x][y] = BOMB;
            bombs_placed++;
        }
    }
}

void initialize_map_avoid(Map* map, int avoid_x, int avoid_y) {
    int valid = 0;
    while (!valid) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            for (int y = 0; y < MAP_HEIGHT; y++) {
                map->tiles[x][y] = NORMAL;
                map->revealed[x][y] = 0;
                map->flagged[x][y] = 0;
            }
        }
        int bombs_placed = 0;
        while (bombs_placed < BOMB_AMOUNT) {
            int x = rand() % MAP_WIDTH;
            int y = rand() % MAP_HEIGHT;
            if (map->tiles[x][y] != BOMB && !(x == avoid_x && y == avoid_y)) {
                map->tiles[x][y] = BOMB;
                bombs_placed++;
            }
        }
        if (count_neighbors(map, avoid_x, avoid_y) == 0) {
            valid = 1;
        }
    }
}

void move_selection(Selection* selection, int dx, int dy) {
    selection->pos_x += dx;
    selection->pos_y += dy;
    if (selection->pos_x < 0) selection->pos_x = 0;
    if (selection->pos_x >= MAP_WIDTH) selection->pos_x = MAP_WIDTH - 1;
    if (selection->pos_y < 0) selection->pos_y = 0;
    if (selection->pos_y >= MAP_HEIGHT) selection->pos_y = MAP_HEIGHT - 1;
}

int count_neighbors(const Map* map, int x, int y) {
    int count = 0;
    for (int dx = -1; dx <= 1; dx++) {
        for (int dy = -1; dy <= 1; dy++) {
            if (dx == 0 && dy == 0) continue;
            int nx = x + dx;
            int ny = y + dy;
            if (nx >= 0 && nx < MAP_WIDTH && ny >= 0 && ny < MAP_HEIGHT) {
                if (map->tiles[nx][ny] == BOMB) {
                    count++;
                }
            }
        }
    }
    return count;
}

void reveal_tile_recursive(Map* map, int x, int y) {
    if (x < 0 || x >= MAP_WIDTH || y < 0 || y >= MAP_HEIGHT) return;
    if (map->revealed[x][y] || map->flagged[x][y]) return;
    
    map->revealed[x][y] = 1;
    
    if (map->tiles[x][y] == BOMB) return;
    
    int neighbors = count_neighbors(map, x, y);
    if (neighbors == 0) {
        for (int dx = -1; dx <= 1; dx++) {
            for (int dy = -1; dy <= 1; dy++) {
                if (dx == 0 && dy == 0) continue;
                reveal_tile_recursive(map, x + dx, y + dy);
            }
        }
    }
}

int reveal_tile(Map* map, int x, int y, int is_first_move) {
    if (is_first_move && map->tiles[x][y] == BOMB) {
        return -1;
    }
    
    if (map->revealed[x][y] || map->flagged[x][y]) {
        return 0;
    }
    
    reveal_tile_recursive(map, x, y);
    
    if (map->tiles[x][y] == BOMB) {
        return 1;
    }
    return 0;
}

void print_map(const Map* map, const Selection* selection, int show_bombs) {
    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            int is_selected = (selection->pos_x == x && selection->pos_y == y);
            
            if (is_selected) {
                attron(COLOR_PAIR(9) | A_BOLD);
                printw("[");
                attroff(COLOR_PAIR(9) | A_BOLD);
            } else {
                printw(" ");
            }
            
            if (map->flagged[x][y]) {
                attron(COLOR_PAIR(2) | A_BOLD);
                printw("F");
                attroff(COLOR_PAIR(2) | A_BOLD);
            } else if (map->revealed[x][y]) {
                if (map->tiles[x][y] == BOMB) {
                    attron(COLOR_PAIR(2) | A_BOLD);
                    printw("X");
                    attroff(COLOR_PAIR(2) | A_BOLD);
                } else {
                    int neighbors = count_neighbors(map, x, y);
                    if (neighbors > 0) {
                        int color_pair = 3;
                        if (neighbors == 1) color_pair = 3;
                        else if (neighbors == 2) color_pair = 4;
                        else if (neighbors == 3) color_pair = 5;
                        else if (neighbors == 4) color_pair = 6;
                        else color_pair = 7;
                        
                        attron(COLOR_PAIR(color_pair) | A_BOLD);
                        printw("%d", neighbors);
                        attroff(COLOR_PAIR(color_pair) | A_BOLD);
                    } else {
                        printw(" ");
                    }
                }
            } else if (show_bombs && map->tiles[x][y] == BOMB) {
                attron(COLOR_PAIR(2) | A_BOLD);
                printw("*");
                attroff(COLOR_PAIR(2) | A_BOLD);
            } else {
                attron(COLOR_PAIR(1));
                printw("#");
                attroff(COLOR_PAIR(1));
            }
            
            if (is_selected) {
                attron(COLOR_PAIR(9) | A_BOLD);
                printw("]");
                attroff(COLOR_PAIR(9) | A_BOLD);
            } else {
                printw(" ");
            }
        }
        printw("\n");
    }
}

void flag_tile(Map* map, const Selection* selection) {
    int x = selection->pos_x;
    int y = selection->pos_y;
    if (!map->revealed[x][y]) {
        map->flagged[x][y] = !map->flagged[x][y];
    }
}

int check_win(const Map* map) {
    for (int x = 0; x < MAP_WIDTH; x++) {
        for (int y = 0; y < MAP_HEIGHT; y++) {
            if (map->tiles[x][y] != BOMB && !map->revealed[x][y]) {
                return 0;
            }
        }
    }
    return 1;
}

int main(void) {
    srand(time(NULL));
    initscr();
    noecho();
    cbreak();
    keypad(stdscr, TRUE);
    curs_set(0);
    start_color();
    use_default_colors();
    init_pair(1, COLOR_WHITE, -1);
    init_pair(2, COLOR_RED, -1);
    init_pair(3, COLOR_CYAN, -1);
    init_pair(4, COLOR_GREEN, -1);
    init_pair(5, COLOR_YELLOW, -1);
    init_pair(6, COLOR_MAGENTA, -1);
    init_pair(7, COLOR_RED, -1);
    init_pair(8, COLOR_BLUE, -1);
    init_pair(9, COLOR_YELLOW, -1);
    attron(COLOR_PAIR(1));
    
    Map game_map;
    initialize_map(&game_map);
    Selection selection = {0, 0};
    GameState state = PLAYING;
    int first_move = 1;
    
    while (state == PLAYING) {
        clear();
        printw("Arrow keys: move | Space: reveal | F: flag | Q: quit\n\n");
        print_map(&game_map, &selection, 0);
        refresh();
        
        int ch = getch();
        switch (ch) {
            case KEY_UP:
                move_selection(&selection, 0, -1);
                break;
            case KEY_DOWN:
                move_selection(&selection, 0, 1);
                break;
            case KEY_LEFT:
                move_selection(&selection, -1, 0);
                break;
            case KEY_RIGHT:
                move_selection(&selection, 1, 0);
                break;
            case ' ':
            case '\n':
                if (!game_map.flagged[selection.pos_x][selection.pos_y]) {
                    int result = reveal_tile(&game_map, selection.pos_x, selection.pos_y, first_move);
                    if (result == -1) {
                        initialize_map_avoid(&game_map, selection.pos_x, selection.pos_y);
                        reveal_tile_recursive(&game_map, selection.pos_x, selection.pos_y);
                    }
                    if (result == 1) {
                        state = LOST;
                    } else if (check_win(&game_map)) {
                        state = WON;
                    }
                    first_move = 0;
                }
                break;
            case 'f':
            case 'F':
                flag_tile(&game_map, &selection);
                break;
            case 'q':
            case 'Q':
                endwin();
                return 0;
        }
    }
    
    clear();
    if (state == WON) {
        printw("Congratulations! You won!\n\n");
    } else {
        printw("Game Over! You hit a bomb!\n\n");
    }
    print_map(&game_map, &selection, 1);
    printw("\nPress any key to exit...");
    refresh();
    getch();
    
    endwin();
    return 0;
}