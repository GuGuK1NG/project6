#include "ui.h"
#include "button.h"
#include "text.h"
#include "draw.h"
#include "fontdata_8x16.h"
#include "inputevent.h"

#include <stddef.h>

static int InRegion(const Region *r, int x, int y)
{
    return x >= r->iLeftUpX && x < r->iLeftUpX + r->iWidth &&
           y >= r->iLeftUpY && y < r->iLeftUpY + r->iHeight;
}

/* 只负责画：背景用当前状态的颜色，文字用独立的文字色 */
static void DrawButton(const UiButton *pBtn)
{
    const Region *r = &pBtn->tBase.tRegion;
    unsigned int dwBg = pBtn->bPressed ? pBtn->dwColorPressed
                                       : pBtn->dwColorNormal;

    DrawRegion(r, dwBg);

    int tw = UiStringWidth(pBtn->strText);
    int tx = r->iLeftUpX + (r->iWidth - tw) / 2;
    int ty = r->iLeftUpY + (r->iHeight - FONT_8X16_HEIGHT) / 2;

    UiDrawString(tx, ty, pBtn->strText, pBtn->dwTextColor);
}

void UiButtonDraw(UiControl *pThis)
{
    DrawButton((UiButton *)pThis);
}

/* 事件回调只改状态，不画图；重绘交给 UiDraw() */
static int UiButtonEvent(UiControl *pThis, const InputEvent *pEv)
{
    UiButton *pBtn = (UiButton *)pThis;

    switch (pEv->iType) {
    case INPUT_EVENT_DOWN:
        pBtn->bPressed = 1;
        return 1;

    case INPUT_EVENT_MOVE:
        pBtn->bPressed = InRegion(&pThis->tRegion, pEv->iX, pEv->iY);
        return 1;

    case INPUT_EVENT_UP:
        /* 只有"按下时在按钮上，抬起时也还在按钮上"才算一次点击 */
        if (pBtn->bPressed && InRegion(&pThis->tRegion, pEv->iX, pEv->iY)) {
            if (pBtn->OnClick) {
                pBtn->OnClick(pBtn->pArg);
            }
        }
        pBtn->bPressed = 0;
        return 1;

    default:
        return 0;
    }
}

void UiButtonInit(UiButton *pBtn, const Region *pRegion, const char *strText,
                  void (*OnClick)(void *), void *pArg)
{
    pBtn->tBase.Draw = UiButtonDraw;
    pBtn->tBase.Event = UiButtonEvent;
    pBtn->tBase.bVisible = 1;
    pBtn->tBase.tRegion = *pRegion;
    pBtn->tBase.ptNext = NULL;

    pBtn->strText = strText;
    pBtn->dwColorNormal = 0xD0D0D0;      /* 浅灰底 */
    pBtn->dwColorPressed = 0x707070;     /* 按下变深 */
    pBtn->dwTextColor = 0x000000;        /* 黑字 */
    pBtn->bPressed = 0;
    pBtn->OnClick = OnClick;
    pBtn->pArg = pArg;
}
