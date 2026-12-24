#ifndef SNAKE_GAME_H
#define SNAKE_GAME_H
#include <stdint.h>
#define COLS 20
#define ROWS 14
#define CELLS (COLS * ROWS)
#define TURN_QUEUE 3
typedef struct { int x, y; } Point;
typedef enum { UP, RIGHT, DOWN, LEFT } Direction;
typedef enum { PLAYING, PAUSED, DEAD, WON } Status;
typedef struct {
    Point body[CELLS], food;
    int length, score, best, foods;
    Direction direction, pending;
    int turn_pending;
    Direction turn_queue[TURN_QUEUE];
    int turn_head, turn_count;
    Status status;
    uint32_t rng;
} Game;
void game_reset(Game *g, uint32_t seed, int best);
void game_turn(Game *g, Direction d);
void game_clear_turns(Game *g);
void game_step(Game *g);
int game_interval(const Game *g);
#endif
