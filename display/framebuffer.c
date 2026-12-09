#include "display_manager.h"
#include "framebuffer.h"
#include "canvas.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/fb.h>
#include <sys/mman.h>

static int fd_fb = -1;
static struct fb_var_screeninfo var;
static struct fb_fix_screeninfo fix;
static size_t screen_size;
static unsigned char *fb_base;

static int FbDeviceInit(void) {
    fd_fb = open("/dev/fb0", O_RDWR);
    if (fd_fb < 0) { perror("open /dev/fb0"); return -1; }

    if (ioctl(fd_fb, FBIOGET_FSCREENINFO, &fix) < 0) {
        perror("FBIOGET_FSCREENINFO");
        goto err;
    }
    if (ioctl(fd_fb, FBIOGET_VSCREENINFO, &var) < 0) {
        perror("FBIOGET_VSCREENINFO");
        goto err;
    }

    /* 行宽用 fix.line_length；高度用 yres_virtual */
    screen_size = (size_t)fix.line_length * var.yres_virtual;

    fb_base = (unsigned char *)mmap(NULL, screen_size,
                                    PROT_READ | PROT_WRITE,
                                    MAP_SHARED, fd_fb, 0);
    if (fb_base == MAP_FAILED) {                          /* MAP_FAILED 比 -1 可读 */
        perror("mmap");
        fb_base = NULL;
        goto err;
    }
    return 0;

err:
    if (fd_fb >= 0) { close(fd_fb); fd_fb = -1; }
    return -1;
}

int FbGetCanvas(Canvas* c) {
    c->base        = fb_base;                 // mmap 地址
    c->line_length = fix.line_length;         // 用 fix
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


static int FbFlushRegion(const Region * ptRegion, const Canvas *buf){
    /* framebuffer 直接写显存，不需要真正刷；
     * 保留这个钩子，给以后用后备缓冲的设备（web / 离屏）实现。 */
    (void)ptRegion;
    (void)buf;
    return 0;
}

static int FbDeviceExit(void) {
    if (fb_base) { munmap(fb_base, screen_size); fb_base = NULL; }
    if (fd_fb >= 0) { close(fd_fb); fd_fb = -1; }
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

void FrameBufferInit(void){
    RegisterDisplayDevice(&g_tFramebufferDisplayManager);
}
