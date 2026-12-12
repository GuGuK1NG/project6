#include "pages.h"
#include "ui.h"
#include "text.h"
#include "button.h"

#include <stddef.h>

static UiText   s_tTitle;
static UiText   s_tInfo;
static UiButton s_bBack;

static void OnBack(void *pArg)
{
    (void)pArg;
    SelectPage("main");
}

static void SettingsEnter(void)
{
    Region rTitle = { 40, 40, 400, 24 };
    Region rInfo  = { 40, 100, 700, 24 };
    Region rBack  = { 40, 180, 160, 60 };

    UiTextInit(&s_tTitle, &rTitle, "设置", 0xFFFFFF);
    UiTextInit(&s_tInfo, &rInfo, "这里是设置页，按返回回到主页", 0xAAAAAA);
    UiButtonInit(&s_bBack, &rBack, "返回", OnBack, NULL);

    UiAdd(&s_tTitle.tBase);
    UiAdd(&s_tInfo.tBase);
    UiAdd(&s_bBack.tBase);
}

static Page s_tSettingsPage = {
    "settings", 0x101030, SettingsEnter, NULL, NULL
};

Page *GetSettingsPage(void)
{
    return &s_tSettingsPage;
}
