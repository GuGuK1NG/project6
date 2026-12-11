#include <stdio.h>

#include "framebuffer.h"
#include "display_manager.h"
#include "input_manager.h"
#include "ui.h"
#include "text.h"
#include "button.h"
#include "draw.h"
#include "mem.h"
#include "region.h"
#include "touch_screen.h"
#include "inputevent.h"

static int g_count;
static int g_running = 1;
static char g_szCount[32] = "Count: 0";

static void OnClickPlus(void *pArg)
{
    (void)pArg;
    g_count++;
    snprintf(g_szCount, sizeof(g_szCount), "Count: %d", g_count);
    printf("click: %d\n", g_count);
}

static void OnClickExit(void *pArg)
{
    (void)pArg;
    printf("exit\n");
    g_running = 0;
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

    /* 清屏 */
    Region all = { 0, 0, c.xres, c.yres };
    DrawRegion(&all, 0x000000);

    /* 控件 */
    UiInit();

    static UiText tTitle, tCount;
    static UiButton bPlus, bExit;

    Region rTitle = { 40, 40, 400, 20 };
    Region rCount = { 40, 100, 400, 20 };
    Region rPlus  = { 40, 160, 160, 60 };
    Region rExit  = { 240, 160, 160, 60 };

    UiTextInit(&tTitle, &rTitle, "M7: button demo", 0xFFFFFF);
    UiTextInit(&tCount, &rCount, g_szCount, 0x00FF00);

    UiButtonInit(&bPlus, &rPlus, "+1", OnClickPlus, NULL);
    UiButtonInit(&bExit, &rExit, "Exit", OnClickExit, NULL);

    UiAdd(&tTitle.tBase);
    UiAdd(&tCount.tBase);
    UiAdd(&bPlus.tBase);
    UiAdd(&bExit.tBase);

    UiDraw();
    dm->FlushRegion(NULL, &c);

    /* 输入：失败只警告，不退出（VM 上可以用 mem 设备直接出图） */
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

    while (input_ok && g_running) {
        InputEvent ev;

        ret = im->GetInputEvent(&ev, 100);
        if (ret != 1) {
            continue;                 /* 超时或错误：等下一次 */
        }

        if (UiDispatchEvent(&ev)) {
            UiDraw();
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
