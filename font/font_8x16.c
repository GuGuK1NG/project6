#include "font_8x16.h"
#include "fontdata_8x16.h"
#include <string.h>
#include <stdio.h>
int GetFontBitMap(unsigned char ch, FontBitMap *ptFontBitMap){
    if(ch>=128){
        return -1;
    }
    if(ptFontBitMap==NULL){
        return -1;
    }
    ptFontBitMap->tBitmap.pucData = &fontdata_8x16[ch*FONT_8X16_HEIGHT];
    ptFontBitMap->tBitmap.iWidth = FONT_8X16_WIDTH;
    ptFontBitMap->tBitmap.iHeight = FONT_8X16_HEIGHT;
    ptFontBitMap->tBitmap.iPitch = (FONT_8X16_WIDTH + 7) / 8;
    ptFontBitMap->iAdvance = FONT_8X16_WIDTH;
    ptFontBitMap->iBearingY = 0;
    return 0;
}
int GetStringWidth(const char *str){
    if(str==NULL) return -1;
    if(strlen(str)==0) return 0;
    int width = 0;
    while(*str){
        width += FONT_8X16_WIDTH;
        str++;
    }
    return width;
}