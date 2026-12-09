#ifndef DRAW_H
#define DRAW_H

#include "canvas.h"

void DrawInit(const Canvas *c);
int PutPixel(int x, int y, unsigned int dwColor);

#endif
