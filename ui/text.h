#ifndef __TEXT_H
#define __TEXT_H
#include "ui.h"
#include "region.h"
typedef struct UiText{
    UiControl tBase;
    const char* str;
    unsigned int dwColor;
}UiText;
int  UiTextInit(UiText *pText, const Region *pRegion,
                const char *str, unsigned int dwColor);

int  UiDrawString(int x, int y, const char *str, unsigned int dwColor);
int  UiStringWidth(const char *str);
#endif