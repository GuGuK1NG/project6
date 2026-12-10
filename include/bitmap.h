#ifndef BITMAP_H
#define BITMAP_H

/* 通用 1bpp 位图。
 *
 * draw 只认这个结构，不认识任何 font_*.h；字体模块只产出它，
 * 不关心画到屏幕的哪里。以后画图标、画 BMP 缩略图也复用它。
 *
 * 位序：每字节 8 个像素，MSB 是最左边那一位。
 *       第 y 行第 x 列 = pucData[y * iPitch + x / 8] & (0x80 >> (x % 8))
 * iPitch：每行字节数 = (iWidth + 7) / 8，不是 iWidth / 8。
 */
typedef struct Bitmap {
    const unsigned char *pucData;
    int iWidth;
    int iHeight;
    int iPitch;
} Bitmap;

#endif
