#include "../src/game.h"
#include <assert.h>
#include <stdio.h>
static int eq(Point a, Point b) { return a.x==b.x && a.y==b.y; }
int main(void) {
    Game g;
    game_reset(&g,42,100);
    assert(g.length==4 && g.best==100 && g.status==PLAYING);
    for(int i=0;i<g.length;i++) assert(!eq(g.food,g.body[i]));
    game_turn(&g,LEFT);
    assert(!g.turn_pending);
    game_turn(&g,UP);
    game_turn(&g,LEFT);
    game_step(&g);
    assert(g.body[0].x==8 && g.body[0].y==7 && g.direction==UP);
    assert(g.turn_pending && g.pending==LEFT);
    game_clear_turns(&g);
    g.food=(Point){8,6};
    game_step(&g);
    assert(g.length==5 && g.score==10 && g.best==100);
    g.status=PAUSED;
    Point p=g.body[0]; game_step(&g); assert(eq(p,g.body[0]));
    game_reset(&g,1,0);
    for(int i=0;i<12;i++) game_step(&g);
    assert(g.status==DEAD);
    /* Moving into the departing tail is legal. */
    game_reset(&g,1,0);
    g.body[0]=(Point){2,2}; g.body[1]=(Point){2,3};
    g.body[2]=(Point){1,3}; g.body[3]=(Point){1,2};
    g.direction=UP; g.food=(Point){9,9};
    game_turn(&g,LEFT); game_step(&g);
    assert(g.status==PLAYING && eq(g.body[0],(Point){1,2}));
    /* The final free square can be filled on the new board. */
    game_reset(&g,1,0);
    int n=0;
    for(int x=COLS-2;x>=0;x--) g.body[n++]=(Point){x,0};
    for(int y=1;y<ROWS;y++) {
        if(y%2) for(int x=0;x<COLS;x++) g.body[n++]=(Point){x,y};
        else for(int x=COLS-1;x>=0;x--) g.body[n++]=(Point){x,y};
    }
    assert(n==CELLS-1);
    g.length=n; g.direction=RIGHT; g.food=(Point){COLS-1,0};
    game_step(&g);
    assert(g.status==WON && g.length==CELLS && g.score==10);
    game_reset(&g,1,0);
    g.body[0]=(Point){8,ROWS-1}; g.direction=DOWN;
    game_step(&g);
    assert(g.status==DEAD);
    /* Rapid consecutive turns execute on successive steps instead of being dropped. */
    game_reset(&g,1,0); g.food=(Point){0,0};
    game_turn(&g,UP); game_turn(&g,LEFT);
    game_step(&g);
    assert(g.direction==UP && g.body[0].x==8 && g.body[0].y==7);
    game_step(&g);
    assert(g.direction==LEFT && g.body[0].x==7 && g.body[0].y==7);
    assert(!g.turn_pending);
    /* A reversal relative to the queued turn is rejected. */
    game_turn(&g,UP); game_turn(&g,DOWN);
    assert(g.turn_pending && g.pending==UP);
    game_step(&g);
    assert(g.direction==UP && !g.turn_pending);
    /* Queue depth is bounded. */
    game_reset(&g,1,0); g.food=(Point){0,0};
    game_turn(&g,UP); game_turn(&g,LEFT); game_turn(&g,DOWN); game_turn(&g,RIGHT);
    assert(g.turn_count==3 && g.pending==UP);
    /* Faster logical step interval. */
    assert(game_interval(&g)==130);
    g.foods=3; assert(game_interval(&g)==125);
    g.foods=42; assert(game_interval(&g)==60);
    puts("All game tests passed.");
    return 0;
}
