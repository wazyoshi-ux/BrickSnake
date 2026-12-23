#include "visual.h"
#include "sprites.h"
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
static SDL_Texture *textures[5];
enum { HEAD, BODY, APPLE, GEM, COIN };
/* A compact HUD sits above the 20 by 16 board. */
enum { HUD=32, BX=0, BY=HUD, TW=640/COLS, TH=(480-HUD)/ROWS,
       BW=COLS*TW, BH=ROWS*TH };
typedef struct { float x,y,vx,vy,life,maxlife; int color,size; } Particle;
static Particle sparks[160];
static unsigned int seed=12345;
static float flash;
static unsigned int rnd(void) { seed=seed*1664525u+1013904223u; return seed; }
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
int visual_init(SDL_Renderer *renderer) {
    r=renderer;
    for(int s=0;s<5;s++) {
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
    return 1;
}
void visual_close(void) {
    for(int i=0;i<5;i++) if(textures[i]) { SDL_DestroyTexture(textures[i]); textures[i]=NULL; }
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
    color(62,98,87); rect(x+4,y+4,w-8,1);
}
static int cx(int i,const Game *g) { return BX+g->body[i].x*TW+TW/2; }
static int cy(int i,const Game *g) { return BY+g->body[i].y*TH+TH/2; }
static void link(int x1,int y1,int x2,int y2,int thickness) {
    int x=x1<x2?x1:x2, y=y1<y2?y1:y2;
    rect(x-thickness/2,y-thickness/2,(x1>x2?x1-x2:x2-x1)+thickness,
         (y1>y2?y1-y2:y2-y1)+thickness);
}
static void board(const Game *g) {
    SDL_Rect clip={BX,BY,BW,BH}; SDL_RenderSetClipRect(r,&clip);
    for(int y=0;y<ROWS;y++) for(int x=0;x<COLS;x++) {
        int px=BX+x*TW, py=BY+y*TH;
        if((x+y)&1) color(26,45,44); else color(29,50,47);
        rect(px,py,TW,TH);
        color(39,63,54); rect(px+2,py+2,2,2);
        if((x*7+y*11)%13==0) { color(42,70,56); rect(px+23,py+19,3,1); rect(px+24,py+18,1,3); }
    }
    if(g->status!=WON) {
        int x=BX+g->food.x*TW, y=BY+g->food.y*TH;
        color(19,35,32); rect(x+5,y+25,22,3);
        sprite(APPLE+(g->foods%3),x+1,y,TH,TH,0);
    }
    color(23,43,42);
    for(int i=1;i<g->length;i++) link(cx(i,g),cy(i,g),cx(i-1,g),cy(i-1,g),23);
    color(49,138,98);
    for(int i=1;i<g->length;i++) link(cx(i,g),cy(i,g),cx(i-1,g),cy(i-1,g),19);
    for(int i=g->length-1;i>=1;i--)
        sprite(BODY,BX+g->body[i].x*TW+1,BY+g->body[i].y*TH,TH,TH,0);
    const double angles[]={270,0,90,180};
    sprite(HEAD,BX+g->body[0].x*TW+1,BY+g->body[0].y*TH,TH,TH,angles[g->direction]);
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
    color(20,34,39); rect(0,0,640,HUD);
    color(54,82,73); rect(0,30,640,2);
    for(int i=0;i<4;i++) {
        int x=i*160+12;
        if(i) { color(54,82,73); rect(x-9,7,2,17); }
        color(130,163,151); text(x,9,2,labels[i]);
        color(i==1?106:239,i==1?232:245,i==1?157:216);
        snprintf(value,sizeof(value),"%d",values[i]); text(x+82,9,2,value);
    }
}
void visual_draw(const Game *g,const char *heading,const char *subtitle,
                 const char *const *items,int count,int selected) {
    color(15,25,30); SDL_RenderClear(r);
    board(g);
    hud(g);
    if(heading) {
        SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r,8,18,22,190); rect(0,0,640,480);
        SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
        panel(112,48,416,384);
        color(106,232,157); text(132,68,3,heading);
        sprite(HEAD,462,58,48,48,0);
        color(130,163,151); text(132,100,2,subtitle);
        for(int i=0;i<count;i++) {
            int y=132+i*46;
            if(i==selected) {
                color(49,94,72); rect(128,y,384,38);
                color(106,232,157); rect(128,y,4,38); rect(140,y+16,5,5);
                color(239,245,216);
            } else color(150,179,162);
            text(156,y+12,2,items[i]);
        }
        color(54,82,73); rect(128,386,384,2);
        color(130,163,151); text(132,403,2,"A SELECT  B BACK"); text(362,403,2,"D PAD MOVE");
    }
    SDL_RenderPresent(r);
}
