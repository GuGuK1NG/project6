#include <stdio.h>

#include "pages.h"
#include "ui.h"
#include "text.h"
#include "button.h"
#include "app_state.h"

static UiText   s_tTitle;
static UiText   s_tCount;
static UiButton s_bSettings;
static char     s_szCount[64];

static void OnSettings(void *pArg)
{
    (void)pArg;
    SelectPage("settings");
}

static void MainPageEnter(void)
{
    Region rTitle = { 40, 40, 400, 24 };
    Region rCount = { 40, 100, 400, 24 };
    Region rBtn   = { 40, 180, 160, 60 };

    /* 先把业务数据刷进文本缓冲，再交给控件 */
    snprintf(s_szCount, sizeof(s_szCount), "计数: %d", g_iCount);

    UiTextInit(&s_tTitle, &rTitle, "主页", 0xFFFFFF);
    UiTextInit(&s_tCount, &rCount, s_szCount, 0x00FF00);
    UiButtonInit(&s_bSettings, &rBtn, "设置", OnSettings, NULL);

    UiAdd(&s_tTitle.tBase);
    UiAdd(&s_tCount.tBase);
    UiAdd(&s_bSettings.tBase);
}

static Page s_tMainPage = {
    "main", 0x000000, MainPageEnter, NULL, NULL
};

Page *GetMainPage(void)
{
    return &s_tMainPage;
}
