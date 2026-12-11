#include "draw.h"
#include "canvas.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Canvas g_canvas;

void DrawInit(const Canvas* c)
{
	if (c) {
		g_canvas = *c;
	} else {
		memset(&g_canvas, 0, sizeof(g_canvas));
	}
}

int PutPixel(int x, int y, unsigned int dwColor)
{
	/* 最后一道防线：没初始化、或坐标越界，一律拒绝，绝不落笔 */
	if (!g_canvas.base) {
		return -1;
	}
	if (x < 0 || x >= g_canvas.xres || y < 0 || y >= g_canvas.yres) {
		return -1;
	}

	unsigned char *pen_8 = g_canvas.base + y * g_canvas.line_length + x * g_canvas.pixel_width;
	unsigned short *pen_16;
	unsigned int *pen_32;

	unsigned int red, green, blue;

	pen_16 = (unsigned short *)pen_8;
	pen_32 = (unsigned int *)pen_8;

	switch (g_canvas.bpp)
	{
		case 8:
		{
			*pen_8 = dwColor;
			break;
		}
		case 16:
		{
			/* 565 */
			red   = (dwColor >> 16) & 0xff;
			green = (dwColor >> 8) & 0xff;
			blue  = (dwColor >> 0) & 0xff;
			dwColor = ((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3);
			*pen_16 = dwColor;
			break;
		}
		case 32:
		{
			*pen_32 = dwColor;
			break;
		}
		default:
		{
			printf("can't surport %dbpp\n", g_canvas.bpp);
			return -1;
		}
	}

	return 0;
}

/* 求 Region 与画布的交集，用半开区间 [x0,x1) x [y0,y1)。
 * 返回 0 表示没有可见部分。 */
static int ClipRegion(const Region *r, int *px0, int *py0, int *px1, int *py1)
{
	int x0 = r->iLeftUpX;
	int y0 = r->iLeftUpY;
	long x1 = (long)r->iLeftUpX + r->iWidth;
	long y1 = (long)r->iLeftUpY + r->iHeight;

	if (x0 < 0) {
		x0 = 0;
	}
	if (y0 < 0) {
		y0 = 0;
	}
	if (x1 > g_canvas.xres) {
		x1 = g_canvas.xres;
	}
	if (y1 > g_canvas.yres) {
		y1 = g_canvas.yres;
	}
	if (x1 <= x0 || y1 <= y0) {
		return 0;
	}

	*px0 = x0;
	*py0 = y0;
	*px1 = (int)x1;
	*py1 = (int)y1;
	return 1;
}

int DrawRegion(const Region *r, unsigned int dwColor)
{
	int x0, y0, x1, y1;

	if (!r || !g_canvas.base) {
		return -1;
	}
	if (r->iWidth <= 0 || r->iHeight <= 0) {
		return 0;
	}
	if (!ClipRegion(r, &x0, &y0, &x1, &y1)) {
		return 0;
	}

	/* 外层按行走，缓存友好；逐点调用 PutPixel，正确优先 */
	for (int y = y0; y < y1; ++y) {
		for (int x = x0; x < x1; ++x) {
			PutPixel(x, y, dwColor);
		}
	}
	return 0;
}

int DrawLine(int x1, int y1, int x2, int y2, unsigned int dwColor)
{
	if (!g_canvas.base) {
		return -1;
	}

	int dx = abs(x2 - x1);
	int dy = abs(y2 - y1);
	int sx = (x1 < x2) ? 1 : -1;
	int sy = (y1 < y2) ? 1 : -1;
	int err = dx - dy;               /* 误差项，初始为 dx-dy */

	while (1) {
		PutPixel(x1, y1, dwColor);   /* 边界检查在 PutPixel 里 */
		if (x1 == x2 && y1 == y2) {
			break;
		}

		int e2 = 2 * err;
		if (e2 > -dy) { err -= dy; x1 += sx; }   /* 走 x */
		if (e2 <  dx) { err += dx; y1 += sy; }   /* 走 y */
	}
	return 0;
}

int DrawRect(const Region *r, unsigned int dwColor)
{
	if (!r || !g_canvas.base) {
		return -1;
	}
	if (r->iWidth <= 0 || r->iHeight <= 0) {
		return 0;
	}

	/* 不做裁剪：直接用原始坐标画四条边，屏外的点由 PutPixel 拒绝。
	 * 这样矩形被屏幕边缘切掉时，剩下的边还留在原来的位置上。 */
	int left   = r->iLeftUpX;
	int top    = r->iLeftUpY;
	long right  = (long)left + r->iWidth  - 1;
	long bottom = (long)top  + r->iHeight - 1;

	DrawLine(left, top, (int)right, top, dwColor);                    /* 上 */
	DrawLine(left, (int)bottom, (int)right, (int)bottom, dwColor);    /* 下 */
	DrawLine(left, top, left, (int)bottom, dwColor);                  /* 左 */
	DrawLine((int)right, top, (int)right, (int)bottom, dwColor);      /* 右 */

	return 0;
}

int DrawBitmap(const Bitmap *ptBitmap, int iX, int iY, unsigned int dwColor){
	if(!ptBitmap || !g_canvas.base){
		return -1;
	}
	if(ptBitmap->iWidth <= 0 || ptBitmap->iHeight <= 0){
		return 0;
	}
	int x0 = (iX > 0) ? iX : 0;
	int x1 = (iX + ptBitmap->iWidth < g_canvas.xres) ? (iX + ptBitmap->iWidth) : g_canvas.xres;
	int y0 = (iY > 0) ? iY : 0;
	int y1 = (iY + ptBitmap->iHeight < g_canvas.yres) ? (iY + ptBitmap->iHeight) : g_canvas.yres;
	for(int y=y0; y<y1; y++){
		for(int x=x0; x<x1; x++){
			int iByteIndex = (y-iY) * ptBitmap->iPitch + (x-iX)/8;
			int iBitIndex = 7 - (x-iX)%8;
			if(ptBitmap->pucData[iByteIndex] & (1 << iBitIndex)){
				PutPixel(x, y, dwColor);
			}
		}
	}	
	return 0;

}
