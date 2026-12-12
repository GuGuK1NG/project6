#include "freetype.h"
#include "font_manager.h"
#include "font_bitmap.h"

#include <ft2build.h>
#include FT_FREETYPE_H

#include <stddef.h>
#include <string.h>

/* 单个字形的位图缓冲：最多 64 行，每行最多 8 字节（64 像素宽）。
 * 16px 的中文远小于这个尺寸，足够了。 */
#define FT_BUF_MAX_ROWS 64
#define FT_BUF_MAX_PITCH 8

static FT_Library g_tLib;
static FT_Face g_tFace;
static int g_iAscent;
static int g_bInited;
static unsigned char g_ucBitmapBuf[FT_BUF_MAX_ROWS * FT_BUF_MAX_PITCH];

static int FreetypeInit(const char *fontFile, int iSize)
{
    if (!fontFile || iSize <= 0) {
        return -1;
    }

    if (g_bInited) {
        FT_Done_Face(g_tFace);
        FT_Done_FreeType(g_tLib);
        g_bInited = 0;
    }

    if (FT_Init_FreeType(&g_tLib)) {
        return -1;
    }
    if (FT_New_Face(g_tLib, fontFile, 0, &g_tFace)) {
        FT_Done_FreeType(g_tLib);
        return -1;
    }
    if (FT_Set_Pixel_Sizes(g_tFace, 0, (FT_UInt)iSize)) {
        FT_Done_Face(g_tFace);
        FT_Done_FreeType(g_tLib);
        return -1;
    }

    g_iAscent = (int)(g_tFace->size->metrics.ascender >> 6);
    g_bInited = 1;
    return 0;
}

static int FreetypeGetFontBitMap(unsigned int dwCode, FontBitMap *pBitmap)
{
    if (!pBitmap || !g_bInited) {
        return -1;
    }

    if (FT_Load_Char(g_tFace, dwCode, FT_LOAD_RENDER)) {
        return -1;
    }

    FT_GlyphSlot pSlot = g_tFace->glyph;
    int w = (int)pSlot->bitmap.width;
    int h = (int)pSlot->bitmap.rows;
    int pitch = (w + 7) / 8;

    if (h > FT_BUF_MAX_ROWS || pitch > FT_BUF_MAX_PITCH) {
        return -1;              /* 字形太大，缓冲不够 */
    }

    /* 转成 1bpp。注意 freetype 可能给两种格式：
     *   FT_PIXEL_MODE_GRAY  每像素 1 字节灰度（矢量字体）
     *   FT_PIXEL_MODE_MONO  每像素 1 位（内嵌点阵字体，比如 uming 16px）
     * 两种的"行跨度"都不一样，全靠 bitmap.pitch。 */
    memset(g_ucBitmapBuf, 0, sizeof(g_ucBitmapBuf));

    for (int y = 0; y < h; y++) {
        const unsigned char *pSrc = pSlot->bitmap.buffer + (size_t)y * pSlot->bitmap.pitch;
        unsigned char *pDst = g_ucBitmapBuf + (size_t)y * pitch;

        if (pSlot->bitmap.pixel_mode == FT_PIXEL_MODE_MONO) {
            for (int x = 0; x < w; x++) {
                if (pSrc[x / 8] & (0x80 >> (x % 8))) {
                    pDst[x / 8] |= (unsigned char)(0x80 >> (x % 8));
                }
            }
        } else {
            for (int x = 0; x < w; x++) {
                if (pSrc[x] > 127) {
                    pDst[x / 8] |= (unsigned char)(0x80 >> (x % 8));
                }
            }
        }
    }

    pBitmap->tBitmap.pucData = g_ucBitmapBuf;
    pBitmap->tBitmap.iWidth = w;
    pBitmap->tBitmap.iHeight = h;
    pBitmap->tBitmap.iPitch = pitch;

    pBitmap->iAdvance = (int)(pSlot->advance.x >> 6);
    pBitmap->iBearingX = pSlot->bitmap_left;
    pBitmap->iBearingY = g_iAscent - pSlot->bitmap_top;
    return 0;
}

static FontOpr g_tFreetypeOpr = {
    .name = "freetype",
    .FontInit = FreetypeInit,
    .GetFontBitMap = FreetypeGetFontBitMap,
    .ptNext = NULL
};

void FreetypeRegister(void)
{
    RegisterFont(&g_tFreetypeOpr);
}
