#include "draw.h"
#include "ui.h"
#include "text.h"
#include "utf8.h"
#include "font_manager.h"

#include <stddef.h>

/* ---------- 画字工具：UTF-8 感知 ---------- */

int UiDrawString(int x, int y, const char *str, unsigned int dwColor)
{
    if (!str) {
        return -1;
    }

    int penX = x;
    const char *p = str;

    while (*p) {
        unsigned int dwCode;

        if (Utf8Decode(&p, &dwCode) < 0) {
            return -1;
        }

        FontBitMap fb;
        if (GetFontBitMap(dwCode, &fb) != 0) {
            continue;               /* 没有字形：跳过，继续画后面的 */
        }

        DrawBitmap(&fb.tBitmap,
                   penX + fb.iBearingX,
                   y + fb.iBearingY,
                   dwColor);
        penX += fb.iAdvance;
    }

    return 0;
}

int UiStringWidth(const char *str)
{
    return GetStringWidth(str);
}

/* ---------- 文本控件 ---------- */

static void UiTextDraw(UiControl *pThis)
{
    UiText *pText = (UiText *)pThis;

    UiDrawString(pThis->tRegion.iLeftUpX,
                 pThis->tRegion.iLeftUpY,
                 pText->str,
                 pText->dwColor);
}

int UiTextInit(UiText *pText, const Region *pRegion,
               const char *str, unsigned int dwColor)
{
    if (!pText || !pRegion) {
        return -1;
    }

    pText->tBase.Draw = UiTextDraw;
    pText->tBase.Event = NULL;          /* 文字不响应点击 */
    pText->tBase.bVisible = 1;
    pText->tBase.tRegion = *pRegion;
    pText->tBase.ptNext = NULL;

    pText->str = str;
    pText->dwColor = dwColor;
    return 0;
}
