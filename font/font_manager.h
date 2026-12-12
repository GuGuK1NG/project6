#ifndef FONT_MANAGER_H
#define FONT_MANAGER_H

#include "font_bitmap.h"

/* 字体后端接口。和 DisplayManager / InputOpr 是同一套路。 */
typedef struct FontOpr {
    char *name;
    int (*FontInit)(const char *fontFile, int iSize);
    int (*GetFontBitMap)(unsigned int dwCode, FontBitMap *pBitmap);
    struct FontOpr *ptNext;
} FontOpr;

void RegisterFont(FontOpr *ptOpr);

/* 按名字选字体并初始化；返回 0 成功 */
int SelectAndInitFont(const char *name, const char *fontFile, int iSize);

/* 用当前字体取一个码点的位图；返回 0 成功 */
int GetFontBitMap(unsigned int dwCode, FontBitMap *pBitmap);

/* UTF-8 字符串的像素宽度（按当前字体累加 advance） */
int GetStringWidth(const char *str);

#endif
