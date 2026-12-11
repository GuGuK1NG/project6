#ifndef __BUTTON_H
#define __BUTTON_H

#include "ui.h"
#include "region.h"

typedef struct UiButton {
    UiControl tBase;          /* 必须放在第一个成员！ */
    const char *strText;
    unsigned int dwColorNormal;   /* 正常态背景色 */
    unsigned int dwColorPressed;  /* 按下态背景色 */
    unsigned int dwTextColor;     /* 文字颜色（必须和背景不同） */
    int bPressed;
    void (*OnClick)(void *pArg);
    void *pArg;
} UiButton;

void UiButtonInit(UiButton *pBtn, const Region *pRegion, const char *strText,
                  void (*OnClick)(void *), void *pArg);

void UiButtonDraw(UiControl *pThis);

#endif
