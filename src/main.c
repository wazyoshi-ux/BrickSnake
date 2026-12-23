#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Five by seven bitmap characters, one byte per row. */
static const unsigned char glyphs[36][7] = {
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
 {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
 {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14},
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
 {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
 {7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
 {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31}
};
static SDL_Renderer *r;
static void color(int r1,int g,int b) { SDL_SetRenderDrawColor(r,r1,g,b,255); }
static void rect(int x,int y,int w,int h) { SDL_Rect a={x,y,w,h}; SDL_RenderFillRect(r,&a); }
static void text(int x,int y,int scale,const char *s) {
    for (;*s;++s,x+=6*scale) {
        int n=-1;
        if (*s>='0' && *s<='9') n=*s-'0';
        if (*s>='A' && *s<='Z') n=10+*s-'A';
        if (n<0) continue;
        for (int row=0;row<7;++row) for (int col=0;col<5;++col)
            if (glyphs[n][row] & (1 << (4-col))) rect(x+col*scale,y+row*scale,scale,scale);
    }
}
static void draw(const Game *g) {
    char buf[32];
    color(16,23,30); SDL_RenderClear(r);
    color(88,224,163); text(16,17,3,"BRICK SNAKE");
    color(113,137,151); text(480,24,2,"ARCADE");
    color(42,59,69); rect(14,63,444,356); 
    for (int y=0;y<ROWS;++y) for (int x=0;x<COLS;++x) {
        if ((x+y)%2) color(24,36,43); else color(27,41,48);
        rect(16+x*22,65+y*22,22,22);
    }
    int fx=16+g->food.x*22, fy=65+g->food.y*22;
    if (g->status!=WON) {
        color(255,111,92); rect(fx+4,fy+6,14,13); rect(fx+7,fy+4,8,17);
        color(255,190,130); rect(fx+7,fy+8,3,3);
        color(88,224,163); rect(fx+11,fy+2,6,3);
    }
    for (int i=g->length-1;i>=0;--i) {
        int x=16+g->body[i].x*22, y=65+g->body[i].y*22;
        if (i==0) color(171,255,193); else color(55,181,126);
        rect(x+2,y+2,18,18);
        if (i==0) {
            color(19,58,42);
            int ex=9,ey=9;
            if(g->direction==RIGHT) ex=14;
            if(g->direction==LEFT) ex=5;
            if(g->direction==UP) ey=5;
            if(g->direction==DOWN) ey=14;
            rect(x+ex,y+ey,3,3);
        }
    }
    color(113,137,151); text(478,74,2,"SCORE");
    color(236,245,235); snprintf(buf,sizeof(buf),"%d",g->score); text(478,96,3,buf);
    color(113,137,151); text(478,142,2,"BEST");
    color(88,224,163); snprintf(buf,sizeof(buf),"%d",g->best); text(478,164,3,buf);
    color(113,137,151); text(478,212,2,"LENGTH");
    color(236,245,235); snprintf(buf,sizeof(buf),"%d",g->length); text(478,234,3,buf);
    color(42,59,69); rect(478,280,146,2);
    color(153,174,184); text(478,296,2,"MENU PAUSE"); text(478,318,2,"SEL EXIT");
    color(113,137,151); text(16,441,2,"D PAD MOVE"); text(220,441,2,"START REPLAY");
    if (g->status!=PLAYING) {
        color(12,22,28); rect(78,179,320,108);
        color(88,224,163); rect(78,179,320,3);
        color(236,245,235);
        const char *label=g->status==PAUSED?"PAUSED":g->status==WON?"YOU WIN":"GAME OVER";
        text(100,195,3,label);
        color(153,174,184);
        text(100,244,2,g->status==PAUSED?"START TO RESUME":"START TO REPLAY");
    }
    SDL_RenderPresent(r);
}
static char savepath[1024];
static int load_best(void) {
    int best=0; FILE *f=fopen(savepath,"r");
    if(f) { if(fscanf(f,"%d",&best)!=1 || best<0 || best>1000000) best=0; fclose(f); }
    return best;
}
static void save_best(int best) {
    FILE *f=fopen(savepath,"w");
    if(f) { fprintf(f,"%d\n",best); fclose(f); }
    else fprintf(stderr,"Cannot write score: %s\n",savepath);
}
static void toggle(Game *g, uint32_t *last) {
    if(g->status==PLAYING) g->status=PAUSED;
    else if(g->status==PAUSED) g->status=PLAYING;
    else game_reset(g,SDL_GetTicks() ^ (uint32_t)time(NULL),g->best);
    *last=SDL_GetTicks();
}
int main(int argc,char **argv) {
    (void)argc; (void)argv;
    const char *dir=getenv("SNAKE_SAVE_DIR");
    snprintf(savepath,sizeof(savepath),"%s%ssnake-best.txt",dir?dir:".",dir?"/":"/");
    SDL_SetMainReady();
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK|SDL_INIT_TIMER)<0) {
        fprintf(stderr,"SDL init: %s\n",SDL_GetError()); return 1;
    }
    Uint32 flags=SDL_WINDOW_ALLOW_HIGHDPI;
    if(getenv("SNAKE_FULLSCREEN")) flags|=SDL_WINDOW_FULLSCREEN_DESKTOP;
    SDL_Window *win=SDL_CreateWindow("Brick Snake",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,960,720,flags);
    if(!win) { fprintf(stderr,"Window: %s\n",SDL_GetError()); SDL_Quit(); return 1; }
    r=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    if(!r) r=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);
    if(!r) { fprintf(stderr,"Renderer: %s\n",SDL_GetError()); SDL_DestroyWindow(win); SDL_Quit(); return 1; }
    SDL_RenderSetLogicalSize(r,640,480);
    SDL_JoystickEventState(SDL_ENABLE);
    SDL_Joystick *joy=SDL_NumJoysticks()>0?SDL_JoystickOpen(0):NULL;
    Game g; game_reset(&g,(uint32_t)time(NULL),load_best());
    uint32_t last=SDL_GetTicks(); int running=1;
    while(running) {
        SDL_Event e;
        while(SDL_PollEvent(&e)) {
            if(e.type==SDL_QUIT) running=0;
            if(e.type==SDL_KEYDOWN && !e.key.repeat) {
                switch(e.key.keysym.sym) {
                case SDLK_UP: case SDLK_w: game_turn(&g,UP); break;
                case SDLK_RIGHT: case SDLK_d: game_turn(&g,RIGHT); break;
                case SDLK_DOWN: case SDLK_s: game_turn(&g,DOWN); break;
                case SDLK_LEFT: case SDLK_a: game_turn(&g,LEFT); break;
                case SDLK_RETURN: case SDLK_SPACE: case SDLK_p: toggle(&g,&last); break;
                case SDLK_r: if(g.status==DEAD || g.status==WON) toggle(&g,&last); break;
                case SDLK_ESCAPE: case SDLK_q: running=0; break;
                default: break;
                }
            }
            if(e.type==SDL_JOYHATMOTION) {
                if(e.jhat.value & SDL_HAT_UP) game_turn(&g,UP);
                else if(e.jhat.value & SDL_HAT_RIGHT) game_turn(&g,RIGHT);
                else if(e.jhat.value & SDL_HAT_DOWN) game_turn(&g,DOWN);
                else if(e.jhat.value & SDL_HAT_LEFT) game_turn(&g,LEFT);
            }
            if(e.type==SDL_JOYAXISMOTION) {
                if(e.jaxis.axis==0 && e.jaxis.value < -18000) game_turn(&g,LEFT);
                if(e.jaxis.axis==0 && e.jaxis.value > 18000) game_turn(&g,RIGHT);
                if(e.jaxis.axis==1 && e.jaxis.value < -18000) game_turn(&g,UP);
                if(e.jaxis.axis==1 && e.jaxis.value > 18000) game_turn(&g,DOWN);
            }
            if(e.type==SDL_JOYBUTTONDOWN) {
                /* tg5040 raw joystick: Select 6, Start 7, Menu 8. */
                if(e.jbutton.button==6) running=0;
                if(e.jbutton.button==7 || e.jbutton.button==8) toggle(&g,&last);
            }
        }
        uint32_t now=SDL_GetTicks();
        if(g.status==PLAYING && (uint32_t)(now-last)>=(uint32_t)game_interval(&g)) {
            int oldbest=g.best;
            game_step(&g); last=now;
            if(g.best>oldbest) save_best(g.best);
        }
        draw(&g);
        SDL_Delay(8);
    }
    if(joy) SDL_JoystickClose(joy);
    SDL_DestroyRenderer(r); SDL_DestroyWindow(win); SDL_Quit();
    return 0;
}
