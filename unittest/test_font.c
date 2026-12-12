#include "test.h"
#include "font_manager.h"
#include "font_8x16.h"
#include "fontdata_8x16.h"
#include "utf8.h"

#include <string.h>

/* 'A' 的 16 行点阵，独立写死，用来验证字库和接口 */
static const unsigned char s_a_bitmap[FONT_8X16_HEIGHT] = {
    0x00, 0x00, 0x10, 0x38, 0x6c, 0xc6, 0xc6, 0xfe,
    0xc6, 0xc6, 0xc6, 0xc6, 0x00, 0x00, 0x00, 0x00
};

/* ----- 字体管理器 ----- */
static void test_font_manager(void)
{
    TEST_ASSERT(SelectAndInitFont("no_such_font", NULL, 0) == -1);
    TEST_ASSERT(SelectAndInitFont("ascii8x16", NULL, 0) == 0);
}

/* ----- 取一个字的位图 ----- */
static void test_font_get_a(void)
{
    FontBitMap fb;

    memset(&fb, 0xFF, sizeof(fb));

    TEST_ASSERT(GetFontBitMap('A', &fb) == 0);
    TEST_ASSERT(fb.tBitmap.iWidth == FONT_8X16_WIDTH);
    TEST_ASSERT(fb.tBitmap.iHeight == FONT_8X16_HEIGHT);
    TEST_ASSERT(fb.tBitmap.iPitch == 1);
    TEST_ASSERT(fb.tBitmap.pucData != NULL);
    TEST_ASSERT(fb.iAdvance == FONT_8X16_WIDTH);
    TEST_ASSERT(fb.iBearingX == 0);
    TEST_ASSERT(fb.iBearingY == 0);

    for (int i = 0; i < FONT_8X16_HEIGHT; i++) {
        TEST_ASSERT(fb.tBitmap.pucData[i] == s_a_bitmap[i]);
    }
}

/* ----- 非法参数 ----- */
static void test_font_errors(void)
{
    FontBitMap fb;

    TEST_ASSERT(GetFontBitMap(0x80, &fb) == -1);      /* ASCII 字库没有 */
    TEST_ASSERT(GetFontBitMap(0x4E2D, &fb) == -1);    /* 中文，ASCII 字库没有 */
    TEST_ASSERT(GetFontBitMap('A', NULL) == -1);
}

/* ----- 宽度 ----- */
static void test_font_width(void)
{
    TEST_ASSERT(GetStringWidth("") == 0);
    TEST_ASSERT(GetStringWidth("A") == 8);
    TEST_ASSERT(GetStringWidth("ABC") == 24);
    TEST_ASSERT(GetStringWidth("Hello") == 40);
    TEST_ASSERT(GetStringWidth(NULL) == -1);

    /* ASCII 字库没有中文字形，宽度记 0（换成 freetype 后这里会是 32） */
    TEST_ASSERT(GetStringWidth("中文") == 0);
}

/* ----- UTF-8 解码 ----- */
static void test_utf8_decode(void)
{
    unsigned int code;
    int n;
    const char *p;

    p = "A";
    n = Utf8Decode(&p, &code);
    TEST_ASSERT(n == 1);
    TEST_ASSERT(code == 0x41);
    TEST_ASSERT(*p == '\0');

    p = "\xE4\xB8\xAD";            /* 中 */
    n = Utf8Decode(&p, &code);
    TEST_ASSERT(n == 3);
    TEST_ASSERT(code == 0x4E2D);
    TEST_ASSERT(*p == '\0');

    p = "\xE2\x82\xAC";            /* € */
    n = Utf8Decode(&p, &code);
    TEST_ASSERT(n == 3);
    TEST_ASSERT(code == 0x20AC);

    p = "\xF0\x9F\x98\x80";        /* 😀 四字节 */
    n = Utf8Decode(&p, &code);
    TEST_ASSERT(n == 4);
    TEST_ASSERT(code == 0x1F600);

    p = "\xE4\xB8";                /* 截断的三字节序列 */
    n = Utf8Decode(&p, &code);
    TEST_ASSERT(n == -1);
    TEST_ASSERT(*p == '\xE4');     /* 失败时不推进 */

    p = "\x80";                    /* 孤立的续字节 */
    TEST_ASSERT(Utf8Decode(&p, &code) == -1);

    p = "\xC0\x80";                /* 过长编码（0） */
    TEST_ASSERT(Utf8Decode(&p, &code) == -1);
}

/* ----- 0..127 全都能取，且指针落在字库正确位置 ----- */
static void test_font_all_ascii(void)
{
    for (int ch = 0; ch < 128; ch++) {
        FontBitMap fb;
        TEST_ASSERT(GetFontBitMap((unsigned int)ch, &fb) == 0);
        TEST_ASSERT(fb.tBitmap.pucData == &fontdata_8x16[ch * FONT_8X16_HEIGHT]);
        TEST_ASSERT(fb.iAdvance == FONT_8X16_WIDTH);
    }
}

void TestFont(void)
{
    test_font_manager();
    test_font_get_a();
    test_font_errors();
    test_font_width();
    test_font_all_ascii();
    test_utf8_decode();
}
