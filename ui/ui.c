#include "ui.h"
#include <stddef.h>
static UiControl *g_uiCtrlList = NULL;
static UiControl *g_Active = NULL;
void UiInit(void)
{
    g_uiCtrlList = NULL;
    g_Active = NULL;
}
void UiAdd(UiControl *pCtrl)
{
    pCtrl->ptNext = g_uiCtrlList;
    g_uiCtrlList = pCtrl;
}
void UiDraw(void)
{
    for (UiControl *p = g_uiCtrlList; p; p = p->ptNext)
    {
        if(!p->bVisible){
            continue;
        }
        p->Draw(p);
    }
}

int UiDispatchEvent(const InputEvent *pEv)
{
    if (pEv->iType == INPUT_EVENT_DOWN)
    {
        UiControl *p = UiFindAt(pEv->iX, pEv->iY);
        if (!p)
        {
            return 0;
        }
        g_Active = p;
        return p->Event(p, pEv);
    }
    if (g_Active)
    {
        int handled = g_Active->Event(g_Active, pEv);
        if (pEv->iType == INPUT_EVENT_UP)
        {
            g_Active = NULL;
        }
        return handled;
    }
    return 0;
}
int UiRegionContains(const Region *r, int x, int y)
{
    return x >= r->iLeftUpX && x < r->iLeftUpX + r->iWidth && y >= r->iLeftUpY && y < r->iLeftUpY + r->iHeight;
}
UiControl *UiFindAt(int x, int y)
{
    for (UiControl *p = g_uiCtrlList; p; p = p->ptNext)
    {
        if (!p->bVisible)
        {
            continue;
        }
        if (!p->Event)
        {
            continue;
        }
        if (UiRegionContains(&p->tRegion, x, y))
        {
            return p;
        }
    }
    return NULL;
}