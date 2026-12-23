#include "../src/motion.h"
#include <assert.h>
#include <stdio.h>

static void at(MotionPoint p,int x,int y) { assert(p.x==x && p.y==y); }
int main(void) {
    Game old,g;
    MotionPoint p[CELLS+2];
    game_reset(&old,1,0);
    g=old; g.food=(Point){0,0};
    game_turn(&g,UP); game_step(&g);
    int n=motion_path(&g,&old,0.5f,p,32,0,32);
    at(p[0],272,288); /* halfway up from (8,8) */
    at(p[1],272,304); /* retain the corner */
    at(motion_sample(p,n,32),256,304);
    at(p[n-1],192,304);
    n=motion_path(&g,&old,1,p,32,0,32);
    at(p[0],272,272); at(p[n-1],208,304);
    g=old; g.food=(Point){9,8}; game_step(&g);
    n=motion_path(&g,&old,0.5f,p,32,0,32);
    at(p[0],288,304); at(p[n-1],176,304); /* tail stays while growing */
    n=motion_path(&g,NULL,0,p,32,0,32);
    at(p[0],304,304); assert(n==g.length);
    puts("Motion interpolation checks passed.");
    return 0;
}
