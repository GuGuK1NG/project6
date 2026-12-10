#ifndef FONT_BITMAP_H
#define FONT_BITMAP_H

#include "bitmap.h"

/* 一个字符的"长相"和排版信息。
 *
 * 字体模块只回答两件事：这个字的点阵是什么、画完占多宽。
 * 屏幕坐标由调用方决定，所以这里没有任何 x/y 字段。
 */
typedef struct FontBitMap {
    Bitmap tBitmap;    /* 点阵数据 */
    int    iAdvance;   /* 画完这个字，原点右移多少像素 */
    int    iBearingY;  /* 原点到位图顶部的偏移；点阵字体为 0，freetype 会用到 */
} FontBitMap;



#endif
