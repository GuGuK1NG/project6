#include "display_manager.h"
#include "framebuffer.h"
#include "canvas.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/fb.h>
#include <linux/kd.h>

static int fd_fb = -1;
static struct fb_var_screeninfo var;
static struct fb_fix_screeninfo fix;
static size_t screen_size;
static unsigned char *fb_base;

/* 控制台图形模式：让 fbcon 停止在这个 VT 上画光标/文字 */
static int fd_tty = -1;
static int bGraphicsMode = 0;

static void ConsoleEnterGraphics(void)
{
    fd_tty = open("/dev/tty0", O_RDWR);
    if (fd_tty < 0) {
        printf("console: cannot open /dev/tty0 (%s), skip\n", strerror(errno));
        return;
    }
    if (ioctl(fd_tty, KDSETMODE, KD_GRAPHICS) < 0) {
        printf("console: KDSETMODE(KD_GRAPHICS) failed (%s)\n", strerror(errno));
        close(fd_tty);
        fd_tty = -1;
        return;
    }
    bGraphicsMode = 1;
}

static void ConsoleExitGraphics(void)
{
    if (bGraphicsMode && fd_tty >= 0) {
        ioctl(fd_tty, KDSETMODE, KD_TEXT);
        bGraphicsMode = 0;
    }
    if (fd_tty >= 0) {
        close(fd_tty);
        fd_tty = -1;
    }
}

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

    ConsoleEnterGraphics();
    return 0;

err:
    if (fb_base) {
        munmap(fb_base, screen_size);
        fb_base = NULL;
    }
    if (fd_fb >= 0) {
        close(fd_fb);
        fd_fb = -1;
    }
    return -1;
}

int FbGetCanvas(Canvas *c)
{
    if (!c || !fb_base) {
        return -1;
    }

    c->base        = fb_base;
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
    /* 直接写的就是显存，不需要真正刷；
     * 保留这个钩子，给以后用后备缓冲的设备（web / 离屏）实现。 */
    (void)ptRegion;
    (void)pCanvas;
    return 0;
}

static int FbDeviceExit(void)
{
    ConsoleExitGraphics();

    if (fb_base) {
        munmap(fb_base, screen_size);
        fb_base = NULL;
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
