#ifndef FONT_BITMAP_H
#define FONT_BITMAP_H

#include "bitmap.h"

/* 一个字符的"长相"和排版信息。
 *
 * 字体模块只回答两件事：这个字的点阵是什么、占多宽。
 * 屏幕坐标由调用方决定，所以这里没有任何 x/y 屏幕坐标。
 */
typedef struct FontBitMap {
    Bitmap tBitmap;    /* 点阵数据（1bpp） */

    int iAdvance;      /* 画完这个字，笔位右移多少像素 */

    /* 位图相对"笔位 / 行顶"的偏移。
     * 8x16 点阵字体都是 0；freetype 的中文字形大小不一，必须靠它定位。 */
    int iBearingX;     /* 相对笔位的 x 偏移 */
    int iBearingY;     /* 相对行顶的 y 偏移 */
} FontBitMap;

#endif
