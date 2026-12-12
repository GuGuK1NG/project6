#include "font_manager.h"
#include "utf8.h"

#include <stddef.h>
#include <string.h>

static FontOpr *g_ptFontList = NULL;
static FontOpr *g_ptDefault = NULL;

void RegisterFont(FontOpr *ptOpr)
{
    if (!ptOpr) {
        return;
    }
    ptOpr->ptNext = g_ptFontList;
    g_ptFontList = ptOpr;
}

int SelectAndInitFont(const char *name, const char *fontFile, int iSize)
{
    if (!name) {
        return -1;
    }

    for (FontOpr *p = g_ptFontList; p; p = p->ptNext) {
        if (strcmp(p->name, name) == 0) {
            if (p->FontInit && p->FontInit(fontFile, iSize) != 0) {
                return -1;
            }
            g_ptDefault = p;
            return 0;
        }
    }
    return -1;
}

int GetFontBitMap(unsigned int dwCode, FontBitMap *pBitmap)
{
    if (!g_ptDefault || !pBitmap) {
        return -1;
    }
    return g_ptDefault->GetFontBitMap(dwCode, pBitmap);
}

int GetStringWidth(const char *str)
{
    if (!str) {
        return -1;
    }

    int width = 0;
    const char *p = str;

    while (*p) {
        unsigned int code;
        if (Utf8Decode(&p, &code) < 0) {
            break;
        }

        FontBitMap fb;
        if (GetFontBitMap(code, &fb) == 0) {
            width += fb.iAdvance;
        }
        /* 取不到字形的字符（比如 ASCII 字体遇到中文）宽度记 0，跳过 */
    }

    return width;
}
