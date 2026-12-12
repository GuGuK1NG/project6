#include <stdio.h>

#include "framebuffer.h"
#include "display_manager.h"
#include "input_manager.h"
#include "ui.h"
#include "page_manager.h"
#include "app_state.h"
#include "pages.h"
#include "draw.h"
#include "mem.h"
#include "region.h"
#include "touch_screen.h"
#include "inputevent.h"
#include "font_manager.h"
#include "font_8x16.h"
#include "freetype.h"


static int g_iAppRunning=0;
static int g_iCount=0;

static char g_szCount[64] = "计数: 0";


/* 依次尝试中文字体，找不到就退回 8x16 点阵 */
static int FontSystemInit(void)
{
    static const char *fonts[] = {
        "/usr/lib/fonts/msyh.ttc",                                      /* 板子 */
        "/usr/share/fonts/truetype/arphic/uming.ttc",                   /* VM */
        "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
        "/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc",
        NULL
    };

    Ascii8x16Register();
    FreetypeRegister();

    for (int i = 0; fonts[i]; i++) {
        if (SelectAndInitFont("freetype", fonts[i], 16) == 0) {
            printf("font: freetype %s\n", fonts[i]);
            return 0;
        }
    }

    if (SelectAndInitFont("ascii8x16", NULL, 0) == 0) {
        printf("font: ascii8x16 (fallback)\n");
        return 0;
    }
    return -1;
}

int main(int argc, char **argv)
{
    const char *dev = (argc > 1) ? argv[1] : "framebuffer";
    int ret;

    FrameBufferInit();
    MemDisplayInit();

    if (SelectDefaultDisplayDevice((char *)dev) != 0) {
        printf("select %s failed\n", dev);
        return -1;
    }

    PDisplayManager dm = GetDefaultDisplayDevice();
    if (!dm || dm->DeviceInit() != 0) {
        printf("DeviceInit failed\n");
        return -1;
    }

    Canvas c = {0};
    if (dm->GetCanvas(&c) != 0) {
        printf("GetCanvas failed\n");
        dm->DeviceExit();
        return -1;
    }
    DrawInit(&c);

    if (FontSystemInit() != 0) {
        printf("no font available\n");
        dm->DeviceExit();
        return -1;
    }

    Region all = { 0, 0, c.xres, c.yres };
    DrawRegion(&all, 0x000000);

    PageSystemInit(c.xres,c.yres);
    RegisterPage(GetMainPage());
    SelectPage("main");
    PageDraw();

    dm->FlushRegion(NULL, &c);

    InputOpr *im = NULL;
    int input_ok = 0;
    TouchScreenInit();
    if (SelectDefaultInput("touch_screen") == 0) {
        im = GetDefaultInputDevice();
        if (im && im->DeviceInit(c.xres, c.yres) == 0) {
            input_ok = 1;
        }
    }
    if (!input_ok) {
        printf("warning: no input device, display only\n");
    }

    while (input_ok && g_iAppRunning) {
        InputEvent ev;

        ret = im->GetInputEvent(&ev, 100);
        if (ret != 1) {
            continue;
        }

        if (UiDispatchEvent(&ev)) {
            PageDraw();
            dm->FlushRegion(NULL, &c);
        }
    }

    if (input_ok) {
        im->DeviceExit();
    }
    dm->DeviceExit();

    printf("done: %s %dx%d, count=%d\n", dev, c.xres, c.yres, g_count);
    return 0;
}
