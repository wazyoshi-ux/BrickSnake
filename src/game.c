#include "game.h"
#include <string.h>

static int same(Point a, Point b) { return a.x == b.x && a.y == b.y; }
static uint32_t random_next(Game *g) {
    uint32_t x = g->rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return g->rng = x;
}
static void place_food(Game *g) {
    int free_count = CELLS - g->length;
    if (!free_count) { g->status = WON; return; }
    int pick = (int)(random_next(g) % (uint32_t)free_count);
    for (int y = 0; y < ROWS; ++y) for (int x = 0; x < COLS; ++x) {
        Point p = {x,y};
        int occupied = 0;
        for (int i = 0; i < g->length; ++i) if (same(p,g->body[i])) { occupied=1; break; }
        if (!occupied && pick-- == 0) { g->food=p; return; }
    }
}
void game_reset(Game *g, uint32_t seed, int best) {
    memset(g,0,sizeof(*g));
    g->rng = seed ? seed : 1;
    g->best = best;
    g->length = 4;
    for (int i=0;i<4;++i) { g->body[i].x=8-i; g->body[i].y=8; }
    g->direction = g->pending = RIGHT;
    g->status = PLAYING;
    place_food(g);
}
void game_turn(Game *g, Direction d) {
    if (g->status != PLAYING || g->turn_pending || d < UP || d > LEFT) return;
    if (d == g->direction || ((d + 2) % 4) == g->direction) return;
    g->pending=d; g->turn_pending=1;
}
void game_step(Game *g) {
    if (g->status != PLAYING) return;
    static const int dx[] = {0,1,0,-1}, dy[] = {-1,0,1,0};
    if (g->turn_pending) g->direction=g->pending;
    g->turn_pending=0;
    Point next = {g->body[0].x+dx[g->direction],g->body[0].y+dy[g->direction]};
    if (next.x<0 || next.x>=COLS || next.y<0 || next.y>=ROWS) { g->status=DEAD; return; }
    int eating = same(next,g->food);
    /* The tail vacates its cell on a non-growing move. */
    int check = g->length - (eating ? 0 : 1);
    for (int i=0;i<check;++i) if (same(next,g->body[i])) { g->status=DEAD; return; }
    if (eating) ++g->length;
    for (int i=g->length-1;i>0;--i) g->body[i]=g->body[i-1];
    g->body[0]=next;
    if (eating) {
        ++g->foods; g->score+=10;
        if (g->score>g->best) g->best=g->score;
        place_food(g);
    }
}
int game_interval(const Game *g) {
    int ms=180-(g->foods/3)*8;
    return ms<75 ? 75 : ms;
}
