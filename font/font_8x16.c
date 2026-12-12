#include "font_8x16.h"
#include "font_manager.h"
#include "fontdata_8x16.h"

#include <stddef.h>

static int Ascii8x16Init(const char *fontFile, int iSize)
{
    (void)fontFile;      /* 点阵字体不需要文件，也不支持缩放 */
    (void)iSize;
    return 0;
}

static int Ascii8x16GetFontBitMap(unsigned int dwCode, FontBitMap *pBitmap)
{
    if (!pBitmap || dwCode >= 128) {
        return -1;
    }

    pBitmap->tBitmap.pucData = &fontdata_8x16[dwCode * FONT_8X16_HEIGHT];
    pBitmap->tBitmap.iWidth = FONT_8X16_WIDTH;
    pBitmap->tBitmap.iHeight = FONT_8X16_HEIGHT;
    pBitmap->tBitmap.iPitch = (FONT_8X16_WIDTH + 7) / 8;

    pBitmap->iAdvance = FONT_8X16_WIDTH;
    pBitmap->iBearingX = 0;
    pBitmap->iBearingY = 0;
    return 0;
}

static FontOpr g_tAscii8x16Opr = {
    .name = "ascii8x16",
    .FontInit = Ascii8x16Init,
    .GetFontBitMap = Ascii8x16GetFontBitMap,
    .ptNext = NULL
};

void Ascii8x16Register(void)
{
    RegisterFont(&g_tAscii8x16Opr);
}
