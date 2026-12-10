#ifndef _FONT_8X16_H_
#define _FONT_8X16_H_
#include "font_bitmap.h"

int GetFontBitMap(unsigned char ch, FontBitMap *ptFontBitMap);
int GetStringWidth(const char *str);
#endif