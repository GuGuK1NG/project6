#include "framebuffer.h"
#include "display_manager.h"
#include "draw.h"
#include <stdio.h>
int main(int argc, char *argv[])
{
    int ret;
    FrameBufferInit();
    if (argc > 1)
    {
        ret = SelectDefaultDisplayDevice(argv[1]);
    }
    else
    {
        ret = SelectDefaultDisplayDevice("framebuffer");
    }
    if (ret != 0)
    {
        printf("SelectDefaultDisplayDevice failed\n");
        return -1;
    }
    PDisplayManager dm = GetDefaultDisplayDevice();
    if (dm == NULL)
    {
        printf("No default display device selected.\n");
        return -1;
    }
    Canvas c = {0};
    ret = dm->DeviceInit();
    if (ret != 0)
    {
        printf("DeviceInit failed\n");
        return -1;
    }
    ret = dm->GetCanvas(&c);
    if (ret != 0)
    {
        printf("GetCanvas failed\n");
        return -1;
    }
    DrawInit(&c);
    printf("Canvas: base=%p, line_length=%d, pixel_width=%d, bpp=%d, xres=%d, yres=%d\n",
           c.base, c.line_length, c.pixel_width, c.bpp, c.xres, c.yres);
    dm->DeviceExit();
}