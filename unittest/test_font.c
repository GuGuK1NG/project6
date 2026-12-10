#include "test.h"
#include "font_8x16.h"
#include "fontdata_8x16.h"

#include <string.h>

/* 'A' 的 16 行点阵，独立写死在这里：既验证字库数据，也验证接口返回的指针 */
static const unsigned char s_a_bitmap[FONT_8X16_HEIGHT] = {
	0x00, 0x00, 0x10, 0x38, 0x6c, 0xc6, 0xc6, 0xfe,
	0xc6, 0xc6, 0xc6, 0xc6, 0x00, 0x00, 0x00, 0x00
};

/* ----- 取一个字的位图 ----- */
static void test_font_get_A(void)
{
	FontBitMap fb;

	memset(&fb, 0xFF, sizeof(fb));       /* 先弄脏，确认函数真的填了每个字段 */

	int ret = GetFontBitMap('A', &fb);
	TEST_ASSERT(ret == 0);

	TEST_ASSERT(fb.tBitmap.iWidth  == FONT_8X16_WIDTH);
	TEST_ASSERT(fb.tBitmap.iHeight == FONT_8X16_HEIGHT);
	TEST_ASSERT(fb.tBitmap.iPitch  == 1);
	TEST_ASSERT(fb.iAdvance == FONT_8X16_WIDTH);
	TEST_ASSERT(fb.iBearingY == 0);
	TEST_ASSERT(fb.tBitmap.pucData != NULL);

	for (int i = 0; i < FONT_8X16_HEIGHT; i++) {
		TEST_ASSERT(fb.tBitmap.pucData[i] == s_a_bitmap[i]);
	}
}

/* ----- 非法参数 ----- */
static void test_font_errors(void)
{
	FontBitMap fb;

	TEST_ASSERT(GetFontBitMap(0x80, &fb) == -1);   /* 0x80 已经不是 ASCII */
	TEST_ASSERT(GetFontBitMap(0xC4, &fb) == -1);   /* 汉字的高字节 */
	TEST_ASSERT(GetFontBitMap('A', NULL) == -1);   /* 空指针 */

	TEST_ASSERT(GetStringWidth(NULL) == -1);
}

/* ----- 字符串宽度 ----- */
static void test_font_string_width(void)
{
	TEST_ASSERT(GetStringWidth("") == 0);
	TEST_ASSERT(GetStringWidth("A") == FONT_8X16_WIDTH);
	TEST_ASSERT(GetStringWidth("ABC") == 3 * FONT_8X16_WIDTH);
	TEST_ASSERT(GetStringWidth("Hello, M5!") == 10 * FONT_8X16_WIDTH);
}

/* ----- 0..127 全都能取，且指针落在字库的正确位置 ----- */
static void test_font_all_ascii(void)
{
	for (int ch = 0; ch < 128; ch++) {
		FontBitMap fb;
		TEST_ASSERT(GetFontBitMap((unsigned char)ch, &fb) == 0);
		TEST_ASSERT(fb.tBitmap.pucData == &fontdata_8x16[ch * FONT_8X16_HEIGHT]);
	}
}

void TestFont(void)
{
	test_font_get_A();
	test_font_errors();
	test_font_string_width();
	test_font_all_ascii();
}
