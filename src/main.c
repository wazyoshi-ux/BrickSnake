#define SDL_MAIN_HANDLED
#include <SDL.h>
#define BRICK_MENU_UNIT 2
#include "brick_menu.h"
#include "game.h"
#include "audio.h"
#include "visual.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef enum { TITLE, RUN, PAUSE_MENU, DYING, END_MENU, HELP } Screen;
static Screen screen=TITLE;
static int selected, running=1, sound_on=1, music_on=1;
static char bestpath[1024], settingspath[1024];
static Game game;
static Game previous;
static int has_motion;
static Uint32 last_step;
static Uint32 paused_elapsed;

static void paths(void) {
    const char *dir=getenv("SNAKE_SAVE_DIR");
    if(!dir || !*dir) dir=".";
    snprintf(bestpath,sizeof(bestpath),"%s/snake-best.txt",dir);
    snprintf(settingspath,sizeof(settingspath),"%s/snake-settings.txt",dir);
}
static int load_best(void) {
    int n=0; FILE *f=fopen(bestpath,"r");
    if(f) { if(fscanf(f,"%d",&n)!=1 || n<0 || n>1000000) n=0; fclose(f); }
    return n;
}
static void save_best(int n) {
    FILE *f=fopen(bestpath,"w");
    if(f) { fprintf(f,"%d\n",n); fclose(f); }
    else fprintf(stderr,"Cannot save score: %s\n",bestpath);
}
static void load_settings(void) {
    int s=1,m=1; FILE *f=fopen(settingspath,"r");
    if(f) { if(fscanf(f,"%d %d",&s,&m)==2) { sound_on=!!s; music_on=!!m; } fclose(f); }
}
static void save_settings(void) {
    FILE *f=fopen(settingspath,"w");
    if(f) { fprintf(f,"%d %d\n",sound_on,music_on); fclose(f); }
    else fprintf(stderr,"Cannot save settings: %s\n",settingspath);
}
/* Unified menu: main action, sound, music, secondary actions, EXIT last. */
static int menu_count(void) {
    if(screen==PAUSE_MENU) return 6;
    return 5; /* TITLE, END_MENU and HELP all use five rows */
}
static void start_game(void) {
    int best=game.best;
    game_reset(&game,SDL_GetTicks() ^ (uint32_t)time(NULL),best);
    previous=game;
    has_motion=0;
    screen=RUN; selected=0; last_step=SDL_GetTicks();
    visual_randomize_snake();
    audio_play(S_START);
}
static void pause_game(void) {
    paused_elapsed=SDL_GetTicks()-last_step;
    game.status=PAUSED; screen=PAUSE_MENU; selected=0; audio_play(S_SELECT);
}
static void resume_game(void) {
    game.status=PLAYING; screen=RUN; last_step=SDL_GetTicks()-paused_elapsed; audio_play(S_SELECT);
}
static void back(void) {
    if(screen==DYING) return;
    if(screen==RUN) pause_game();
    else if(screen==PAUSE_MENU) resume_game();
    else if(screen==END_MENU) { screen=TITLE; selected=0; audio_play(S_SELECT); }
    else if(screen==HELP) { screen=TITLE; selected=BM_SLOT_ALT; audio_play(S_SELECT); }
    else running=0; /* TITLE: B leaves the game */
}
static void confirm(void) {
    if(screen==DYING) return;
    if(screen==RUN) { pause_game(); return; }
    if(screen==HELP) { back(); return; }
    if(selected==BM_SLOT_SOUND || selected==BM_SLOT_MUSIC) {
        if(selected==BM_SLOT_SOUND) sound_on=!sound_on; else music_on=!music_on;
        audio_settings(sound_on,music_on); save_settings(); audio_play(S_SELECT);
        return;
    }
    if(selected==BM_EXIT_INDEX(menu_count())) { running=0; return; }
    if(screen==TITLE) {
        if(selected==BM_SLOT_MAIN) start_game();
        else if(selected==BM_SLOT_ALT) { screen=HELP; audio_play(S_SELECT); }
    } else if(screen==PAUSE_MENU) {
        if(selected==BM_SLOT_MAIN) resume_game();
        else if(selected==BM_SLOT_ALT) start_game(); /* RESTART */
        else if(selected==4) { screen=TITLE; selected=0; audio_play(S_SELECT); }
    } else if(screen==END_MENU) {
        if(selected==BM_SLOT_MAIN) start_game();
        else if(selected==BM_SLOT_ALT) { screen=TITLE; selected=0; audio_play(S_SELECT); }
    }
}
static void move(Direction d) {
    if(screen==DYING || screen==HELP) return;
    if(screen==RUN) { game_turn(&game,d); return; }
    if(d==UP || d==DOWN) {
        int count=menu_count();
        selected=(selected+(d==UP?count-1:1))%count;
        audio_play(S_SELECT);
    }
}
static void draw_frame(void) {
    float phase=(float)(screen==PAUSE_MENU?paused_elapsed:(Uint32)(SDL_GetTicks()-last_step)) / game_interval(&game);
    const Game *from=has_motion && (screen==RUN || screen==PAUSE_MENU)?&previous:NULL;
    if(screen==RUN || screen==DYING) { visual_draw(&game,from,phase,NULL,NULL,NULL,0,0); return; }
    const char *items[BM_ROW_MAX],*heading,*sub;
    if(screen==HELP) {
        const char *help[]={"D PAD OR WASD TO TURN","EAT FOOD TO GROW","AVOID WALLS AND SELF",
                            "THREE TURNS CAN QUEUE","B TO RETURN"};
        visual_draw(&game,from,phase,"HOW TO PLAY","FIELD GUIDE",help,5,-1); return;
    }
    heading=screen==TITLE?"BRICK SNAKE":screen==PAUSE_MENU?"PAUSED":
             game.status==WON?"YOU WIN":"GAME OVER";
    sub=screen==TITLE?"ARCADE EDITION":screen==PAUSE_MENU?"GAME MENU":"ROUND ENDED";
    items[BM_SLOT_MAIN]=screen==TITLE?BM_LABEL_START:screen==PAUSE_MENU?BM_LABEL_RESUME:BM_LABEL_RETRY;
    items[BM_SLOT_SOUND]=sound_on?BM_LABEL_SOUND_ON:BM_LABEL_SOUND_OFF;
    items[BM_SLOT_MUSIC]=music_on?BM_LABEL_MUSIC_ON:BM_LABEL_MUSIC_OFF;
    if(screen==TITLE) {
        items[3]="HOW TO PLAY"; items[4]=BM_LABEL_EXIT;
    } else if(screen==PAUSE_MENU) {
        items[3]=BM_LABEL_RESTART; items[4]=BM_LABEL_TITLE; items[5]=BM_LABEL_EXIT;
    } else {
        items[3]=BM_LABEL_TITLE; items[4]=BM_LABEL_EXIT;
    }
    visual_draw(&game,from,phase,heading,sub,items,menu_count(),selected);
}
static SDL_Joystick *joystick;
static int axis_latch[2];
static void open_joystick(int index) {
    if(!joystick) joystick=SDL_JoystickOpen(index);
    axis_latch[0]=axis_latch[1]=0;
}
static void axis_event(int axis,int value) {
    if(axis<0 || axis>1) return;
    int sign=value< -BM_AXIS_THRESHOLD?-1:value>BM_AXIS_THRESHOLD?1:0;
    if(sign && sign!=axis_latch[axis]) {
        if(axis==0) move(sign<0?LEFT:RIGHT);
        else move(sign<0?UP:DOWN);
    }
    axis_latch[axis]=sign;
}
int main(int argc,char **argv) {
    int smoke=argc>1 && strcmp(argv[1],"--smoke-test")==0;
    paths(); load_settings();
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"0");
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK|SDL_INIT_TIMER)<0) {
        fprintf(stderr,"SDL init: %s\n",SDL_GetError()); return 1;
    }
    Uint32 flags=SDL_WINDOW_ALLOW_HIGHDPI;
    if(getenv("SNAKE_FULLSCREEN")) flags|=SDL_WINDOW_FULLSCREEN_DESKTOP;
    SDL_Window *win=SDL_CreateWindow("Brick Snake Arcade",SDL_WINDOWPOS_CENTERED,
                                      SDL_WINDOWPOS_CENTERED,960,720,flags);
    if(!win) { fprintf(stderr,"Window: %s\n",SDL_GetError()); SDL_Quit(); return 1; }
    SDL_Renderer *r=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    if(!r) r=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);
    if(!r) { fprintf(stderr,"Renderer: %s\n",SDL_GetError()); SDL_DestroyWindow(win); SDL_Quit(); return 1; }
    SDL_RenderSetLogicalSize(r,640,480);
    SDL_RendererInfo renderer_info;
    SDL_GetRendererInfo(r,&renderer_info);
    int vsync=(renderer_info.flags & SDL_RENDERER_PRESENTVSYNC)!=0;
    Uint64 frequency=SDL_GetPerformanceFrequency(), deadline=SDL_GetPerformanceCounter();
    if(!visual_init(r)) {
        fprintf(stderr,"Textures: %s\n",SDL_GetError()); visual_close();
        SDL_DestroyRenderer(r); SDL_DestroyWindow(win); SDL_Quit(); return 1;
    }
    audio_init(); audio_settings(sound_on,music_on);
    SDL_JoystickEventState(SDL_ENABLE);
    if(SDL_NumJoysticks()>0) open_joystick(0);
    game_reset(&game,(uint32_t)time(NULL),load_best());
    previous=game;
    Uint32 frame_time=SDL_GetTicks(); last_step=frame_time;
    int frames=0;
    while(running) {
        if(smoke) {
            if(frames==0) { confirm(); if(screen!=RUN) return 2; }
            if(frames==1) { move(UP); pause_game(); if(screen!=PAUSE_MENU) return 2; }
            if(frames==2) { selected=0; confirm(); if(screen!=RUN) return 2; }
            if(frames==3) {
                for(int i=0;i<game.length;i++) game.body[i]=(Point){COLS-1-i,8};
                game.direction=RIGHT;
                game_clear_turns(&game); last_step=SDL_GetTicks()-(Uint32)game_interval(&game);
            }
            if(frames==4) {
                if(screen!=DYING || !visual_effects_active()) return 2;
                confirm(); back(); move(DOWN);
                if(screen!=DYING) return 2;
            }
        }
        SDL_Event e;
        while(SDL_PollEvent(&e)) {
            if(e.type==SDL_QUIT) running=0;
            if(e.type==SDL_KEYDOWN && !e.key.repeat) {
                switch(e.key.keysym.sym) {
                case SDLK_UP: case SDLK_w: move(UP); break;
                case SDLK_DOWN: case SDLK_s: move(DOWN); break;
                case SDLK_LEFT: case SDLK_a: move(LEFT); break;
                case SDLK_RIGHT: case SDLK_d: move(RIGHT); break;
                case SDLK_RETURN: case SDLK_SPACE: confirm(); break;
                case SDLK_ESCAPE: case SDLK_p: back(); break;
                case SDLK_r: if(screen==END_MENU) start_game(); break;
                case SDLK_q: running=0; break;
                default: break;
                }
            }
            if(e.type==SDL_JOYDEVICEADDED && !joystick) open_joystick(e.jdevice.which);
            if(e.type==SDL_JOYDEVICEREMOVED && joystick &&
               e.jdevice.which==SDL_JoystickInstanceID(joystick)) {
                SDL_JoystickClose(joystick); joystick=NULL;
            }
            if(!joystick) continue;
            SDL_JoystickID id=SDL_JoystickInstanceID(joystick);
            if(e.type==SDL_JOYHATMOTION && e.jhat.which==id) {
                if(e.jhat.value & SDL_HAT_UP) move(UP);
                else if(e.jhat.value & SDL_HAT_DOWN) move(DOWN);
                else if(e.jhat.value & SDL_HAT_LEFT) move(LEFT);
                else if(e.jhat.value & SDL_HAT_RIGHT) move(RIGHT);
            }
            if(e.type==SDL_JOYAXISMOTION && e.jaxis.which==id) axis_event(e.jaxis.axis,e.jaxis.value);
            if(e.type==SDL_JOYBUTTONDOWN && e.jbutton.which==id) {
                /* Unified mapping: A / START confirm, B / SELECT / MENU back. */
                if(e.jbutton.button==BM_BTN_A || e.jbutton.button==BM_BTN_START) confirm();
                else if(e.jbutton.button==BM_BTN_B || e.jbutton.button==BM_BTN_SELECT ||
                        e.jbutton.button==BM_BTN_MENU) back();
            }
        }
        Uint32 now=SDL_GetTicks();
        visual_update((float)(Uint32)(now-frame_time)/1000.0f); frame_time=now;
        if(screen==DYING && !visual_effects_active()) { screen=END_MENU; selected=0; }
        int steps=0;
        while(screen==RUN && (Uint32)(now-last_step)>=(Uint32)game_interval(&game) && steps<4) {
            Uint32 interval=(Uint32)game_interval(&game);
            int oldscore=game.score, oldbest=game.best, oldfoods=game.foods;
            Point food=game.food;
            previous=game;
            game_step(&game); last_step+=interval; steps++;
            has_motion=game.status==PLAYING;
            if(game.score!=oldscore) {
                int level_up=game.foods/3>oldfoods/3 && game.foods/3<=14;
                visual_burst(food,level_up?1:0);
                audio_play(level_up?S_LEVEL:S_EAT);
            }
            if(game.best>oldbest) save_best(game.best);
            if(game.status==DEAD || game.status==WON) {
                selected=0;
                if(game.status==DEAD) {
                    screen=DYING; visual_burst(game.body[0],2); audio_play(S_CRASH);
                } else { screen=END_MENU; audio_play(S_LEVEL); }
            }
        }
        if(steps==4 && (Uint32)(now-last_step)>=(Uint32)game_interval(&game)) last_step=now;
        draw_frame();
        if(smoke) {
            frames++;
            if(frames>4 && screen==END_MENU) {
                if(visual_effects_active()) return 2;
                running=0;
            }
            if(frames>300) return 2;
        }
        /* VSync normally paces presentation. Pace software renderers at 60 Hz. */
        if(!vsync) {
            deadline+=frequency/60;
            Uint64 counter=SDL_GetPerformanceCounter();
            if(counter<deadline) {
                Uint32 delay=(Uint32)((deadline-counter)*1000/frequency);
                if(delay) SDL_Delay(delay);
            } else if(counter-deadline>frequency/15) deadline=counter;
        }
    }
    if(joystick) SDL_JoystickClose(joystick);
    audio_close(); visual_close(); SDL_DestroyRenderer(r); SDL_DestroyWindow(win); SDL_Quit();
    return 0;
}
