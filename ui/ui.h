#ifndef __UI_H
#define __UI_H

#include "inputevent.h"
#include "region.h"
typedef struct UiControl UiControl;
struct UiControl {
    Region tRegion;                                  /* 屏幕上的位置 */
    int bVisible;

    void (*Draw)(UiControl *pThis);                  /* 画自己 */
    int  (*Event)(UiControl *pThis, const InputEvent *pEv);  /* 返回 1=我处理了 */
    UiControl *ptNext;
};

void      UiInit(void);
void      UiAdd(UiControl *pCtrl);
void      UiDraw(void);
int       UiRegionContains(const Region* r,int x,int y);
int       UiDispatchEvent(const InputEvent *pEv);    /* 1=有控件处理 */
UiControl *UiFindAt(int x, int y);

#endif