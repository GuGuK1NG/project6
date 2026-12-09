#include "draw.h"
#include "canvas.h"

#include <stdio.h>

static Canvas g_canvas;

void DrawInit(const Canvas* c) {
    g_canvas = *c;
}

int PutPixel(int x, int y, unsigned int dwColor)
{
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
