#include "framebuffer.h"
#include "display_manager.h"
#include "draw.h"
#include "mem.h"
#include <stdio.h>
int main(int argc, char *argv[])
{
    int ret;
    FrameBufferInit();
    MemDisplayInit();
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
    PutPixel(0,0,0xFF0000);
    PutPixel(1023,0,0x00FF00);
    PutPixel(0,599,0x0000FF);
    PutPixel(1023,599,0xFFFFFF);  
    Region r1 = {100, 100, 200, 200};
    Region r2 = {-10,-10,5,5};
    DrawRegion(&r1, 0xFFFF00);
    DrawRegion(&r2, 0xFF00FF);
    dm->FlushRegion(NULL, &c);     
    dm->DeviceExit();
    return 0;
}