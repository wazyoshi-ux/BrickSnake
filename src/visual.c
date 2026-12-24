#define BRICK_MENU_UNIT 2
#include "brick_menu.h"
#include "visual.h"
#include "sprites.h"
#include "motion.h"
#include <stdio.h>
#include <string.h>

static const unsigned char glyphs[36][7] = {
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
 {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
 {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14},
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
 {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
 {7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
 {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31}
};
static SDL_Renderer *r;
static SDL_Texture *textures[12];
static SDL_Texture *board_texture;
enum { HEAD, BODY, APPLE, STRAWBERRY, CHERRY, ORANGE, BANANA,
       GRAPES, WATERMELON, LEMON, GEM, COIN,
       ITEM_COUNT=10, SPRITE_COUNT=12 };
/* The HUD leaves 640 by 448 pixels for 20 by 14 square cells. */
#if (640 % COLS) || (448 % ROWS) || ((640 / COLS) != (448 / ROWS))
#error Board cells must be square and fit the viewport exactly
#endif
enum { HUD=32, BX=0, BY=HUD, TW=640/COLS, TH=(480-HUD)/ROWS,
       BW=COLS*TW, BH=ROWS*TH };
typedef struct { float x,y,vx,vy,life,maxlife; int color,size; } Particle;
static Particle sparks[160];
static unsigned int seed=12345;
static float flash;
typedef struct {
    unsigned char dark[3], light[3], edge[3], rivet[3], detail[3], hud[3], hud_line[3];
} Theme;
/* Low-saturation slate, charcoal and taupe tones. No greens, reds, purples or golds,
   so the snake and item sprites always stand out. */
static const Theme themes[] = {
    {{28,36,46},{32,41,52},{41,52,64},{43,55,68},{50,62,76},{22,29,38},{48,60,72}},
    {{34,35,38},{38,40,43},{49,51,55},{52,54,58},{60,62,67},{26,27,30},{56,58,62}},
    {{40,36,33},{45,40,36},{56,50,45},{59,53,47},{68,60,53},{31,28,25},{63,56,50}},
    {{24,34,48},{27,38,54},{36,48,66},{38,51,70},{44,58,78},{19,26,37},{42,55,74}},
    {{36,39,43},{40,43,48},{52,56,62},{55,59,65},{63,68,75},{28,30,34},{58,63,70}},
    {{38,35,40},{42,39,45},{54,50,57},{57,53,60},{66,61,69},{29,27,31},{61,57,64}}
};
#define THEME_COUNT ((int)(sizeof(themes)/sizeof(themes[0])))
/* Six real-world snake colourways; entries map sprite palette indices 1..6. */
typedef struct {
    unsigned char outline[3], shadow[3], body[3], light[3], highlight[3], bright[3];
} SnakeSkin;
static const SnakeSkin skins[] = {
    /* Emerald tree boa / green tree python */
    {{23,43,49},{36,85,75},{55,157,91},{103,204,110},{151,223,132},{214,246,173}},
    /* Corn snake: sandy orange-brown */
    {{58,38,28},{112,68,44},{178,116,74},{214,160,108},{236,198,152},{246,224,190}},
    /* Ball python: chocolate brown with cream */
    {{40,30,24},{84,62,42},{138,104,68},{186,152,108},{216,190,150},{236,214,180}},
    /* Blue morph tree boa: steel blue */
    {{20,38,58},{34,78,118},{58,116,178},{94,158,210},{150,204,232},{204,234,246}},
    /* Rat snake: silver grey */
    {{28,32,36},{72,78,86},{126,132,140},{174,180,186},{210,216,220},{236,240,242}},
    /* Rosy boa: dusty rose-taupe */
    {{54,38,40},{108,76,76},{168,124,118},{204,166,156},{228,198,186},{244,222,212}}
};
#define SKIN_COUNT ((int)(sizeof(skins)/sizeof(skins[0])))
static int skin_index;
static int theme_start, theme_index;
static unsigned int rnd(void) { seed=seed*1664525u+1013904223u; return seed; }
static const Theme *theme_current(void) { return &themes[theme_index]; }
static float unit(void) { return (float)(rnd()>>8)/16777216.0f; }
static void color(int a,int b,int c) { SDL_SetRenderDrawColor(r,a,b,c,255); }
static void rect(int x,int y,int w,int h) { SDL_Rect q={x,y,w,h}; SDL_RenderFillRect(r,&q); }
static void text(int x,int y,int scale,const char *s) {
    for(;*s;++s,x+=6*scale) {
        int n=-1;
        if(*s>='0'&&*s<='9') n=*s-'0';
        if(*s>='A'&&*s<='Z') n=10+*s-'A';
        if(*s=='-') { rect(x,y+3*scale,5*scale,scale); continue; }
        if(n<0) continue;
        for(int j=0;j<7;j++) for(int i=0;i<5;i++)
            if(glyphs[n][j] & (1<<(4-i))) rect(x+i*scale,y+j*scale,scale,scale);
    }
}
static void sprite(int id,int x,int y,int w,int h,double angle) {
    SDL_Rect q={x,y,w,h};
    if(textures[id]) SDL_RenderCopyEx(r,textures[id],NULL,&q,angle,NULL,SDL_FLIP_NONE);
}
static const unsigned char *skin_color(const SnakeSkin *sk,int idx) {
    switch(idx) {
    case 1: return sk->outline;
    case 2: return sk->shadow;
    case 3: return sk->body;
    case 4: return sk->light;
    case 5: return sk->highlight;
    default: return sk->bright;
    }
}
static SDL_Texture *make_head_texture(void) {
    const SnakeSkin *sk=&skins[skin_index];
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,16,16,32,SDL_PIXELFORMAT_RGBA32);
    if(!s) return NULL;
    for(int y=0;y<16;y++) for(int x=0;x<16;x++) {
        unsigned char idx=sprite_pixels[HEAD][y*16+x];
        const unsigned char *c=(idx>=1 && idx<=6)?skin_color(sk,idx):sprite_palette[idx];
        unsigned char *px=(unsigned char *)s->pixels+y*s->pitch+x*4;
        /* Index 0 is transparent; recolouring indices 1..6 must keep that
           alpha or the head turns into an opaque black square. */
        memcpy(px,c,3); px[3]=sprite_palette[idx][3];
    }
    SDL_Texture *t=SDL_CreateTextureFromSurface(r,s);
    SDL_FreeSurface(s);
    if(t) SDL_SetTextureBlendMode(t,SDL_BLENDMODE_BLEND);
    return t;
}
static SDL_Texture *make_board_texture(void) {
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,BW,BH,32,SDL_PIXELFORMAT_RGBA32);
    if(!s) return NULL;
    const Theme *th=theme_current();
    Uint32 dark=SDL_MapRGB(s->format,th->dark[0],th->dark[1],th->dark[2]);
    Uint32 light=SDL_MapRGB(s->format,th->light[0],th->light[1],th->light[2]);
    Uint32 edge=SDL_MapRGB(s->format,th->edge[0],th->edge[1],th->edge[2]);
    Uint32 rivet=SDL_MapRGB(s->format,th->rivet[0],th->rivet[1],th->rivet[2]);
    Uint32 detail=SDL_MapRGB(s->format,th->detail[0],th->detail[1],th->detail[2]);
    for(int y=0;y<ROWS;y++) for(int x=0;x<COLS;x++) {
        int px=x*TW,py=y*TH;
        SDL_Rect q={px,py,TW,TH}; SDL_FillRect(s,&q,(x+y)&1?dark:light);
        q=(SDL_Rect){px,py,TW,1}; SDL_FillRect(s,&q,edge);
        q=(SDL_Rect){px,py,1,TH}; SDL_FillRect(s,&q,edge);
        q=(SDL_Rect){px+2,py+2,2,2}; SDL_FillRect(s,&q,rivet);
        if((x*7+y*11)%13==0) {
            q=(SDL_Rect){px+23,py+19,3,1}; SDL_FillRect(s,&q,detail);
            q=(SDL_Rect){px+24,py+18,1,3}; SDL_FillRect(s,&q,detail);
        }
    }
    SDL_Texture *t=SDL_CreateTextureFromSurface(r,s);
    SDL_FreeSurface(s); return t;
}
void visual_randomize_snake(void) {
    skin_index=(int)(rnd() % (unsigned int)SKIN_COUNT);
    SDL_Texture *t=make_head_texture();
    if(t) {
        if(textures[HEAD]) SDL_DestroyTexture(textures[HEAD]);
        textures[HEAD]=t;
    }
}
int visual_init(SDL_Renderer *renderer) {
    r=renderer;
    seed=(unsigned int)SDL_GetTicks() ^ (unsigned int)SDL_GetPerformanceCounter();
    theme_start=(int)(rnd() % (unsigned int)THEME_COUNT);
    theme_index=theme_start;
    for(int s=1;s<SPRITE_COUNT;s++) {
        SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(0,16,16,32,SDL_PIXELFORMAT_RGBA32);
        if(!surface) return 0;
        for(int y=0;y<16;y++) for(int x=0;x<16;x++) {
            const unsigned char *p=sprite_palette[sprite_pixels[s][y*16+x]];
            memcpy((unsigned char *)surface->pixels+y*surface->pitch+x*4,p,4);
        }
        textures[s]=SDL_CreateTextureFromSurface(r,surface);
        SDL_FreeSurface(surface);
        if(!textures[s]) return 0;
        SDL_SetTextureBlendMode(textures[s],SDL_BLENDMODE_BLEND);
    }
    visual_randomize_snake();
    if(!textures[HEAD]) return 0;
    board_texture=make_board_texture();
    return 1;
}
void visual_close(void) {
    if(board_texture) { SDL_DestroyTexture(board_texture); board_texture=NULL; }
    for(int i=0;i<SPRITE_COUNT;i++) if(textures[i]) { SDL_DestroyTexture(textures[i]); textures[i]=NULL; }
}
static void sync_theme(int foods) {
    int want=(theme_start + foods/10) % THEME_COUNT;
    if(want==theme_index && board_texture) return;
    theme_index=want;
    if(board_texture) { SDL_DestroyTexture(board_texture); board_texture=NULL; }
    board_texture=make_board_texture();
}
void visual_burst(Point cell,int kind) {
    int count=kind==2?55:kind==1?34:20;
    if(kind==2) flash=0.35f;
    for(int n=0;n<count;n++) {
        int slot=-1;
        for(int i=0;i<160;i++) if(sparks[i].life<=0) { slot=i; break; }
        if(slot<0) break;
        Particle *p=&sparks[slot];
        p->x=BX+cell.x*TW+TW/2; p->y=BY+cell.y*TH+TH/2;
        p->vx=(unit()-0.5f)*115; p->vy=(unit()-0.65f)*115;
        p->life=p->maxlife=0.3f+unit()*0.45f;
        p->color=kind==2?(unit()<0.5f?9:11):kind==1?(unit()<0.5f?12:15):(unit()<0.5f?5:12);
        p->size=2+(int)(unit()*3);
    }
}
void visual_update(float dt) {
    if(dt>0.05f) dt=0.05f;
    flash-=dt; if(flash<0) flash=0;
    for(int i=0;i<160;i++) if(sparks[i].life>0) {
        Particle *p=&sparks[i]; p->life-=dt;
        p->x+=p->vx*dt; p->y+=p->vy*dt; p->vy+=110*dt;
    }
}
int visual_effects_active(void) {
    if(flash>0) return 1;
    for(int i=0;i<160;i++) if(sparks[i].life>0) return 1;
    return 0;
}
static void panel(int x,int y,int w,int h) {
    color(41,65,67); rect(x,y,w,h);
    color(20,34,39); rect(x+2,y+2,w-4,h-4);
}
/* Batch the strokes and round joints into one silhouette per color.
   Drawing the outline and fill separately keeps internal joints invisible. */
static SDL_Rect stroke_shapes[CELLS*32];
static void stroke_circle(int *n,int x,int y,int radius) {
    for(int dy=-radius;dy<=radius;dy++) {
        int dx=radius;
        while(dx*dx+dy*dy>radius*radius) --dx;
        stroke_shapes[(*n)++]=(SDL_Rect){x-dx,y+dy,dx*2+1,1};
    }
}
static void snake_stroke(const MotionPoint *path,int count,int radius,int ox,int oy) {
    int n=0;
    for(int i=1;i<count;i++) {
        int x1=path[i-1].x+ox,y1=path[i-1].y+oy;
        int x2=path[i].x+ox,y2=path[i].y+oy;
        int rr=radius;
        if(y1==y2) stroke_shapes[n++]=(SDL_Rect){x1<x2?x1:x2,y1-rr,
            (x1>x2?x1-x2:x2-x1)+1,rr*2+1};
        else stroke_shapes[n++]=(SDL_Rect){x1-rr,y1<y2?y1:y2,rr*2+1,
            (y1>y2?y1-y2:y2-y1)+1};
    }
    for(int i=0;i<count;i++) {
        int joint=i==0 || i==count-1;
        if(!joint) joint=(path[i-1].x!=path[i+1].x && path[i-1].y!=path[i+1].y);
        if(joint) {
            stroke_circle(&n,path[i].x+ox,path[i].y+oy,radius);
        }
    }
    if(n) SDL_RenderFillRects(r,stroke_shapes,n);
}
static void snake_body(const Game *g,const MotionPoint *path,int count) {
    const SnakeSkin *sk=&skins[skin_index];
    color(sk->outline[0],sk->outline[1],sk->outline[2]); snake_stroke(path,count,13,0,0);
    color(sk->body[0],sk->body[1],sk->body[2]); snake_stroke(path,count,11,0,0);
    color(sk->light[0],sk->light[1],sk->light[2]); snake_stroke(path,count,2,-3,-5);
    for(int pass=0;pass<3;pass++) {
        int n=0;
        for(int i=1;i<g->length-1;i++) {
            MotionPoint p=motion_sample(path,count,i*TW);
            int x=p.x,y=p.y,shift=(i&1)?2:-1;
            if(pass==0) stroke_shapes[n++]=(SDL_Rect){x-3+shift,y+1,6,3};
            if(pass==1) stroke_shapes[n++]=(SDL_Rect){x-3+shift,y,3,1};
            if(pass==2) stroke_shapes[n++]=(SDL_Rect){x+3+shift,y+4,2,2};
        }
        if(pass==0) color(sk->shadow[0],sk->shadow[1],sk->shadow[2]);
        if(pass==1) color(sk->highlight[0],sk->highlight[1],sk->highlight[2]);
        if(pass==2) color(sk->body[0],sk->body[1],sk->body[2]);
        if(n) SDL_RenderFillRects(r,stroke_shapes,n);
    }
}
static void board(const Game *g,const Game *old,float phase) {
    SDL_Rect clip={BX,BY,BW,BH}; SDL_RenderSetClipRect(r,&clip);
    if(board_texture) SDL_RenderCopy(r,board_texture,NULL,&clip);
    else {
        const Theme *th=theme_current();
        for(int y=0;y<ROWS;y++) for(int x=0;x<COLS;x++) {
            int px=BX+x*TW, py=BY+y*TH;
            if((x+y)&1) color(th->dark[0],th->dark[1],th->dark[2]);
            else color(th->light[0],th->light[1],th->light[2]);
            rect(px,py,TW,TH);
            color(th->edge[0],th->edge[1],th->edge[2]); rect(px,py,TW,1); rect(px,py,1,TH);
            color(th->rivet[0],th->rivet[1],th->rivet[2]); rect(px+2,py+2,2,2);
            if((x*7+y*11)%13==0) {
                color(th->detail[0],th->detail[1],th->detail[2]);
                rect(px+23,py+19,3,1); rect(px+24,py+18,1,3);
            }
        }
    }
    if(g->status!=WON) {
        int x=BX+g->food.x*TW, y=BY+g->food.y*TH;
        color(19,35,32); rect(x+5,y+25,22,3);
        sprite(APPLE+(g->foods%ITEM_COUNT),x,y,TW,TH,0);
    }
    MotionPoint path[CELLS+2];
    int count=motion_path(g,old,phase,path,TW,BX,BY);
    snake_body(g,path,count);
    const double angles[]={270,0,90,180};
    sprite(HEAD,path[0].x-TW/2,path[0].y-TH/2,TW,TH,angles[g->direction]);
    for(int i=0;i<160;i++) if(sparks[i].life>0) {
        Particle *p=&sparks[i]; const unsigned char *c=sprite_palette[p->color];
        color(c[0],c[1],c[2]);
        int size=p->life<p->maxlife*0.3f?2:p->size;
        rect((int)p->x,(int)p->y,size,size);
    }
    SDL_RenderSetClipRect(r,NULL);
    if(flash>0) {
        color(255,101,85); rect(BX,BY,BW,4); rect(BX,BY+BH-4,BW,4);
        rect(BX,BY,4,BH); rect(BX+BW-4,BY,4,BH);
    }
}
static void hud(const Game *g) {
    const char *labels[]={"SCORE","BEST","LEVEL","LENGTH"};
    int level=g->foods/3+1; if(level>15) level=15;
    int values[]={g->score,g->best,level,g->length};
    char value[32];
    const Theme *th=theme_current();
    color(th->hud[0],th->hud[1],th->hud[2]); rect(0,0,640,HUD);
    color(th->hud_line[0],th->hud_line[1],th->hud_line[2]); rect(0,30,640,2);
    for(int i=0;i<4;i++) {
        int x=i*160+12;
        if(i) { color(th->hud_line[0],th->hud_line[1],th->hud_line[2]); rect(x-9,7,2,17); }
        color(130,163,151); text(x,9,2,labels[i]);
        color(i==1?106:239,i==1?232:245,i==1?157:216);
        snprintf(value,sizeof(value),"%d",values[i]); text(x+82,9,2,value);
    }
}
void visual_draw(const Game *g,const Game *old,float phase,const char *heading,const char *subtitle,
                 const char *const *items,int count,int selected) {
    sync_theme(g->foods);
    color(15,25,30); SDL_RenderClear(r);
    board(g,old,phase);
    hud(g);
    if(heading) {
        SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r,8,18,22,190); rect(0,0,640,480);
        SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
        panel(BM_PANEL_X,BM_PANEL_Y,BM_PANEL_W,BM_PANEL_H);
        color(106,232,157); text(BM_TITLE_X,BM_TITLE_Y,BM_TITLE_SCALE,heading);
        sprite(HEAD,462,58,48,48,0);
        color(130,163,151); text(BM_SUB_X,BM_SUB_Y,BM_SUB_SCALE,subtitle);
        for(int i=0;i<count;i++) {
            int y=BM_ROW_Y(i);
            if(i==selected) {
                color(49,94,72); rect(BM_ROW_X,y,BM_ROW_W,BM_ROW_H);
                color(106,232,157); rect(BM_ROW_X,y,BM_ROW_BAR_W,BM_ROW_H);
                rect(BM_ROW_DOT_X,BM_ROW_DOT_Y(i),BM_ROW_DOT_W,BM_ROW_DOT_W);
                color(239,245,216);
            } else color(150,179,162);
            text(BM_ROW_TEXT_X,y+BM_ROW_TEXT_DY,BM_ROW_SCALE,items[i]);
        }
        color(54,82,73); rect(BM_LINE_X,BM_LINE_Y,BM_LINE_W,BM_LINE_H);
        color(130,163,151); text(BM_HINT_X,BM_HINT_Y,BM_HINT_SCALE,BM_HINT);
    }
    SDL_RenderPresent(r);
}
