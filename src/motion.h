#ifndef BRICK_MOTION_H
#define BRICK_MOTION_H
#include "game.h"

/* Pixel coordinates on the board, with the head first. */
typedef struct { int x, y; } MotionPoint;
int motion_path(const Game *current, const Game *previous, float phase,
                MotionPoint *points, int cell, int left, int top);
MotionPoint motion_sample(const MotionPoint *points, int count, int distance);
#endif
