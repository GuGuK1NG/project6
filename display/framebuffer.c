#include "display_manager.h"
#include "framebuffer.h"
#include "canvas.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/fb.h>


static int fd_fb = -1;
static struct fb_var_screeninfo var;
static struct fb_fix_screeninfo fix;
static size_t screen_size;
static unsigned char *fb_base;
static unsigned char *fb_back;
static size_t canvas_size;

static int FbDeviceInit(void)
{
    fd_fb = open("/dev/fb0", O_RDWR);
    if (fd_fb < 0) {
        perror("open /dev/fb0");
        return -1;
    }

    if (ioctl(fd_fb, FBIOGET_FSCREENINFO, &fix) < 0) {
        perror("FBIOGET_FSCREENINFO");
        goto err;
    }
    if (ioctl(fd_fb, FBIOGET_VSCREENINFO, &var) < 0) {
        perror("FBIOGET_VSCREENINFO");
        goto err;
    }

    /* 行宽用 fix.line_length；mmap 大小用 yres_virtual */
    screen_size = (size_t)fix.line_length * var.yres_virtual;

    fb_base = (unsigned char *)mmap(NULL, screen_size,
                                    PROT_READ | PROT_WRITE,
                                    MAP_SHARED, fd_fb, 0);
    if (fb_base == MAP_FAILED) {
        perror("mmap");
        fb_base = NULL;
        goto err;
    }

    canvas_size = fix.line_length*var.yres;
    fb_back = malloc(canvas_size);
    if(!fb_back){
        perror("fb_back malloc err");
        goto err;
    }
    memset(fb_back, 0, canvas_size);

    return 0;

err:
    if (fb_base) {
        munmap(fb_base, screen_size);
        fb_base = NULL;
    }
    if(fb_back){
        free(fb_back);
        fb_back = NULL;
    }
    if (fd_fb >= 0) {
        close(fd_fb);
        fd_fb = -1;
    }
    return -1;
}

int FbGetCanvas(Canvas *c)
{
    if (!c || !fb_back) {
        return -1;
    }

    c->base        = fb_back;
    c->line_length = fix.line_length;
    c->bpp         = var.bits_per_pixel;
    c->pixel_width = var.bits_per_pixel / 8;
    c->xres        = var.xres;
    c->yres        = var.yres;
    c->red         = var.red;
    c->green       = var.green;
    c->blue        = var.blue;
    c->transp      = var.transp;
    return 0;
}

static int FbFlushRegion(const Region *ptRegion, const Canvas *pCanvas)
{
    if (!pCanvas || !fb_base || !fb_back) return -1;

    const size_t line_bytes  = (size_t)pCanvas->line_length;
    const size_t pixel_bytes = (size_t)pCanvas->pixel_width;

    /* 全屏刷新：拷完必须 return */
    if (ptRegion == NULL) {
        memcpy(fb_base, fb_back, line_bytes * (size_t)pCanvas->yres);
        return 0;
    }

    /*  按区域刷新：裁剪到画布范围 */
    int x0 = ptRegion->iLeftUpX;
    int y0 = ptRegion->iLeftUpY;                       
    int x1 = x0 + ptRegion->iWidth;
    int y1 = y0 + ptRegion->iHeight;                    

    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > pCanvas->xres) x1 = pCanvas->xres;
    if (y1 > pCanvas->yres) y1 = pCanvas->yres;
    if (x0 >= x1 || y0 >= y1) return 0;                /* 完全在画布外 */

    const size_t row_bytes = (size_t)(x1 - x0) * pixel_bytes;
    size_t offset = (size_t)y0 * line_bytes + (size_t)x0 * pixel_bytes;

    for (int y = y0; y < y1; y++) {
        memcpy(fb_base + offset, fb_back + offset, row_bytes);
        offset += line_bytes;                          /* 跳到下一行 */
    }
    return 0;
}

static int FbDeviceExit(void)
{
    if (fb_base) {
        munmap(fb_base, screen_size);
        fb_base = NULL;
    }
    if(fb_back){
        free(fb_back);
        fb_back=NULL;
    }
    if (fd_fb >= 0) {
        close(fd_fb);
        fd_fb = -1;
    }
    return 0;
}

static DisplayManager g_tFramebufferDisplayManager = {
    .name = "framebuffer",
    .DeviceInit = FbDeviceInit,
    .DeviceExit = FbDeviceExit,
    .GetCanvas = FbGetCanvas,
    .FlushRegion = FbFlushRegion,
    .next = NULL
};

void FrameBufferInit(void)
{
    RegisterDisplayDevice(&g_tFramebufferDisplayManager);
}
