#include "page_manager.h"
#include "ui.h"
#include "draw.h"

#include <stddef.h>
#include <string.h>

static Page *g_PageList = NULL;
static Page *g_CurrentPage = NULL;

/* 只用于 PageDraw 清屏 */
static int g_screenX = 0;
static int g_screenY = 0;

void PageSystemInit(int iXres, int iYres)
{
    /* 只保存尺寸，不要动注册链表和当前页 */
    g_screenX = iXres;
    g_screenY = iYres;
}

void RegisterPage(Page *pPage)
{
    if (!pPage || !pPage->name) {
        return;
    }
    pPage->ptNext = g_PageList;
    g_PageList = pPage;
}

int SelectPage(const char *name)
{
    if (!name) {
        return -1;
    }

    for (Page *p = g_PageList; p; p = p->ptNext) {
        if (strcmp(p->name, name) != 0) {
            continue;
        }

        /* 1. 先断开控件链表，避免 Exit 碰到悬空指针 */
        UiInit();

        /* 2. 离开旧页（首次切页时 g_CurrentPage 为 NULL） */
        if (g_CurrentPage && g_CurrentPage->Exit) {
            g_CurrentPage->Exit();
        }

        /* 3. 切换当前页 */
        g_CurrentPage = p;

        /* 4. 进入新页，建立并挂载控件 */
        if (p->Enter) {
            p->Enter();
        }
        return 0;
    }

    return -1;
}

Page *GetCurrentPage(void)
{
    return g_CurrentPage;
}

void PageDraw(void)
{
    if (!g_CurrentPage) {
        return;
    }

    Region tAll = { 0, 0, g_screenX, g_screenY };
    DrawRegion(&tAll, g_CurrentPage->dwBgColor);
    UiDraw();
}
