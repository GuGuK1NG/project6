#ifndef DRAW_H
#define DRAW_H

#include "canvas.h"
#include "region.h"
#include "bitmap.h"
void DrawInit(const Canvas *c);
int PutPixel(int x, int y, unsigned int dwColor);

int DrawRegion(const Region *r, unsigned int dwColor);     // 填充矩形
int DrawLine(int x1, int y1, int x2, int y2, unsigned int dwColor);
int DrawRect(const Region *r, unsigned int dwColor);       // 只画边框
int DrawBitmap(const Bitmap *ptBitmap, int iX, int iY, unsigned int dwColor);
#endif
