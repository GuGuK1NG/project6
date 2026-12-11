#ifndef CANVAS_H
#define CANVAS_H

#include <linux/fb.h>
//位域暂未使用，PutPixel 固定 565
/* 一块可绘制的画布：显存地址 + 几何 + 像素格式。
 * 显示设备层负责填充，绘制层只读使用；两层都只依赖这个头，互不 include。 */
typedef struct Canvas {
    unsigned char *base;    // 显存起始地址（mmap 返回值）
    int    line_length;     // 每行字节数（= fix.line_length，注意 ≠ xres*bpp/8）
    int    pixel_width;     // 每像素字节数（= bpp / 8）
    int    bpp;             // 每像素位数
    int    xres, yres;      // 可见分辨率
    struct fb_bitfield red, green, blue, transp;   // 像素格式位域
} Canvas;

#endif
