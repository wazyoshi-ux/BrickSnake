#ifndef BRICK_VISUAL_H
#define BRICK_VISUAL_H
#include <SDL.h>
#include "game.h"
int visual_init(SDL_Renderer *renderer);
void visual_close(void);
void visual_randomize_snake(void);
void visual_burst(Point cell, int kind);
void visual_update(float dt);
int visual_effects_active(void);
void visual_draw(const Game *g, const Game *previous, float phase, const char *heading, const char *subtitle,
                 const char *const *items, int count, int selected);
#endif
