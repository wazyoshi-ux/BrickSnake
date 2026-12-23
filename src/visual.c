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
enum { BX=16, BY=65, TILE=22, BW=COLS*TILE, BH=ROWS*TILE };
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
        p->x=BX+cell.x*TILE+TILE/2; p->y=BY+cell.y*TILE+TILE/2;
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
static void panel(int x,int y,int w,int h) {
    color(41,65,67); rect(x,y,w,h);
    color(20,34,39); rect(x+2,y+2,w-4,h-4);
    color(62,98,87); rect(x+4,y+4,w-8,1);
}
static int cx(int i,const Game *g) { return BX+g->body[i].x*TILE+TILE/2; }
static int cy(int i,const Game *g) { return BY+g->body[i].y*TILE+TILE/2; }
static void link(int x1,int y1,int x2,int y2,int thickness) {
    int x=x1<x2?x1:x2, y=y1<y2?y1:y2;
    rect(x-thickness/2,y-thickness/2,(x1>x2?x1-x2:x2-x1)+thickness,
         (y1>y2?y1-y2:y2-y1)+thickness);
}
static void board(const Game *g) {
    color(58,99,83); rect(BX-3,BY-3,BW+6,BH+6);
    color(19,37,37); rect(BX-1,BY-1,BW+2,BH+2);
    SDL_Rect clip={BX,BY,BW,BH}; SDL_RenderSetClipRect(r,&clip);
    for(int y=0;y<ROWS;y++) for(int x=0;x<COLS;x++) {
        int px=BX+x*TILE, py=BY+y*TILE;
        if((x+y)&1) color(26,45,44); else color(29,50,47);
        rect(px,py,TILE,TILE);
        color(39,63,54); rect(px+2,py+2,2,2);
        if((x*7+y*11)%13==0) { color(42,70,56); rect(px+15,py+13,3,1); rect(px+16,py+12,1,3); }
    }
    if(g->status!=WON) {
        int x=BX+g->food.x*TILE, y=BY+g->food.y*TILE;
        color(19,35,32); rect(x+4,y+18,15,3);
        sprite(APPLE+(g->foods%3),x,y,TILE,TILE,0);
    }
    color(23,43,42);
    for(int i=1;i<g->length;i++) link(cx(i,g),cy(i,g),cx(i-1,g),cy(i-1,g),17);
    color(49,138,98);
    for(int i=1;i<g->length;i++) link(cx(i,g),cy(i,g),cx(i-1,g),cy(i-1,g),13);
    for(int i=g->length-1;i>=1;i--)
        sprite(BODY,BX+g->body[i].x*TILE,BY+g->body[i].y*TILE,TILE,TILE,0);
    const double angles[]={270,0,90,180};
    sprite(HEAD,BX+g->body[0].x*TILE,BY+g->body[0].y*TILE,TILE,TILE,angles[g->direction]);
    for(int i=0;i<160;i++) if(sparks[i].life>0) {
        Particle *p=&sparks[i]; const unsigned char *c=sprite_palette[p->color];
        color(c[0],c[1],c[2]);
        int size=p->life<p->maxlife*0.3f?2:p->size;
        rect((int)p->x,(int)p->y,size,size);
    }
    SDL_RenderSetClipRect(r,NULL);
    if(flash>0) {
        color(255,101,85); rect(BX-3,BY-3,BW+6,3); rect(BX-3,BY+BH,BW+6,3);
    }
}
void visual_draw(const Game *g,const char *heading,const char *subtitle,
                 const char *const *items,int count,int selected) {
    char buf[32];
    color(15,25,30); SDL_RenderClear(r);
    color(106,232,157); text(16,15,3,"BRICK SNAKE");
    color(103,150,137); text(480,24,2,"ARCADE");
    color(56,83,74); rect(16,48,608,2);
    board(g);
    panel(472,63,152,354);
    color(130,163,151); text(484,78,2,"SCORE");
    color(239,245,216); snprintf(buf,sizeof(buf),"%d",g->score); text(484,99,3,buf);
    color(130,163,151); text(484,141,2,"BEST");
    color(106,232,157); snprintf(buf,sizeof(buf),"%d",g->best); text(484,162,3,buf);
    color(130,163,151); text(484,204,2,"LEVEL");
    int level=g->foods/3+1; if(level>15) level=15;
    color(239,245,216); snprintf(buf,sizeof(buf),"%d",level); text(484,225,3,buf);
    color(130,163,151); text(484,270,2,"LENGTH");
    color(239,245,216); snprintf(buf,sizeof(buf),"%d",g->length); text(484,291,3,buf);
    color(54,82,73); rect(484,335,124,2);
    color(130,163,151); text(484,352,2,"NEXT SPEED");
    for(int i=0;i<3;i++) {
        if(i<g->foods%3) color(80,199,122); else color(48,76,65);
        rect(484+i*40,374,34,6);
    }
    color(130,163,151); text(16,440,2,"D PAD MOVE"); text(220,440,2,"START PAUSE");
    if(heading) {
        SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r,8,18,22,190); rect(0,0,640,480);
        SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
        int top=78, height=112+count*34+28;
        panel(112,top,416,height);
        color(106,232,157); text(132,top+18,3,heading);
        sprite(HEAD,464,top+10,48,48,0);
        color(130,163,151); text(132,top+54,2,subtitle);
        for(int i=0;i<count;i++) {
            int y=top+78+i*34;
            if(i==selected) {
                color(49,94,72); rect(130,y,380,30);
                color(106,232,157); rect(130,y,4,30); rect(141,y+12,5,5);
                color(239,245,216);
            } else color(150,179,162);
            text(158,y+8,2,items[i]);
        }
        color(130,163,151); text(132,top+83+count*34,2,"A SELECT  B BACK");
    }
    SDL_RenderPresent(r);
}
