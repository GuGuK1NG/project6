#include "test.h"
#include "draw.h"
#include "canvas.h"
#include "bitmap.h"
#include "font_manager.h"
#include <string.h>

#define TW 16
#define TH 16
#define TPIX (TW * TH * 4)

/* 画布前后各留 4 字节哨兵，用来证明"没写坏别人的内存" */
static unsigned char s_buf[TPIX + 8];

#define CANARY_BEFORE 0xA5
#define CANARY_AFTER  0x5A

static void canvas_setup(void)
{
	memset(s_buf, 0, sizeof(s_buf));
	s_buf[0] = CANARY_BEFORE;
	s_buf[1] = CANARY_BEFORE;
	s_buf[2] = CANARY_BEFORE;
	s_buf[3] = CANARY_BEFORE;
	for (int i = 0; i < 4; i++) {
		s_buf[4 + TPIX + i] = CANARY_AFTER;
	}

	Canvas c = {0};
	c.base = s_buf + 4;
	c.line_length = TW * 4;
	c.pixel_width = 4;
	c.bpp = 32;
	c.xres = TW;
	c.yres = TH;
	c.red.offset = 16;   c.red.length = 8;
	c.green.offset = 8;  c.green.length = 8;
	c.blue.offset = 0;   c.blue.length = 8;
	DrawInit(&c);
}

static void canvas_clear(void)
{
	DrawInit(NULL);
}

static int pixel_on(int x, int y)
{
	unsigned int v = 0;
	memcpy(&v, s_buf + 4 + y * TW * 4 + x * 4, 4);
	return v != 0;
}

static int pixel_count(void)
{
	int n = 0;
	for (int y = 0; y < TH; y++) {
		for (int x = 0; x < TW; x++) {
			n += pixel_on(x, y);
		}
	}
	return n;
}

static int canary_ok(void)
{
	for (int i = 0; i < 4; i++) {
		if (s_buf[i] != CANARY_BEFORE) {
			return 0;
		}
	}
	for (int i = 0; i < 4; i++) {
		if (s_buf[4 + TPIX + i] != CANARY_AFTER) {
			return 0;
		}
	}
	return 1;
}

static Region mk_region(int x, int y, int w, int h)
{
	Region r;
	r.iLeftUpX = x;
	r.iLeftUpY = y;
	r.iWidth = w;
	r.iHeight = h;
	return r;
}

/* ---------------- PutPixel ---------------- */

static void test_putpixel(void)
{
	canvas_setup();
	TEST_ASSERT(PutPixel(0, 0, 0xFFFFFF) == 0);
	TEST_ASSERT(PutPixel(TW - 1, TH - 1, 0xFFFFFF) == 0);
	TEST_ASSERT(pixel_on(0, 0));
	TEST_ASSERT(pixel_on(TW - 1, TH - 1));

	/* 越界一律拒绝，且不能写内存 */
	TEST_ASSERT(PutPixel(-1, 0, 0xFFFFFF) == -1);
	TEST_ASSERT(PutPixel(0, -1, 0xFFFFFF) == -1);
	TEST_ASSERT(PutPixel(TW, 0, 0xFFFFFF) == -1);
	TEST_ASSERT(PutPixel(0, TH, 0xFFFFFF) == -1);
	TEST_ASSERT(PutPixel(1000, 1000, 0xFFFFFF) == -1);

	TEST_ASSERT(pixel_count() == 2);
	TEST_ASSERT(canary_ok());
}

/* ---------------- DrawRegion ---------------- */

static void test_draw_region(void)
{
	Region r;

	/* 完全在内部：4x4 = 16 */
	canvas_setup();
	r = mk_region(2, 2, 4, 4);
	TEST_ASSERT(DrawRegion(&r, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == 16);
	TEST_ASSERT(pixel_on(2, 2));
	TEST_ASSERT(pixel_on(5, 5));
	TEST_ASSERT(!pixel_on(1, 1));
	TEST_ASSERT(!pixel_on(6, 6));
	TEST_ASSERT(canary_ok());

	/* 整屏 */
	canvas_setup();
	r = mk_region(0, 0, TW, TH);
	TEST_ASSERT(DrawRegion(&r, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == TW * TH);

	/* 左上越界：只剩 2x2 */
	canvas_setup();
	r = mk_region(-2, -2, 4, 4);
	TEST_ASSERT(DrawRegion(&r, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == 4);
	TEST_ASSERT(pixel_on(0, 0));
	TEST_ASSERT(pixel_on(1, 1));
	TEST_ASSERT(!pixel_on(2, 2));
	TEST_ASSERT(canary_ok());

	/* 右下越界：只剩 2x2 */
	canvas_setup();
	r = mk_region(TW - 2, TH - 2, 4, 4);
	TEST_ASSERT(DrawRegion(&r, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == 4);
	TEST_ASSERT(pixel_on(TW - 2, TH - 2));
	TEST_ASSERT(pixel_on(TW - 1, TH - 1));
	TEST_ASSERT(canary_ok());

	/* 完全在外：一个都不能画 */
	canvas_setup();
	r = mk_region(-10, -10, 5, 5);
	TEST_ASSERT(DrawRegion(&r, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == 0);

	canvas_setup();
	r = mk_region(TW + 5, 2, 5, 5);
	TEST_ASSERT(DrawRegion(&r, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == 0);

	canvas_setup();
	r = mk_region(TW, 0, 5, 5);
	TEST_ASSERT(DrawRegion(&r, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == 0);

	/* 零宽 / 零高 */
	canvas_setup();
	r = mk_region(2, 2, 0, 5);
	TEST_ASSERT(DrawRegion(&r, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == 0);

	canvas_setup();
	r = mk_region(2, 2, 5, 0);
	TEST_ASSERT(DrawRegion(&r, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == 0);

	/* NULL */
	canvas_setup();
	TEST_ASSERT(DrawRegion(NULL, 0x00FF00) == -1);
	TEST_ASSERT(pixel_count() == 0);
}

/* ---------------- DrawRect ---------------- */

static void test_draw_rect(void)
{
	Region r;

	/* 完全在内部：4x4 周长 12 */
	canvas_setup();
	r = mk_region(2, 2, 4, 4);
	TEST_ASSERT(DrawRect(&r, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == 12);
	TEST_ASSERT(pixel_on(2, 2));
	TEST_ASSERT(pixel_on(5, 5));
	TEST_ASSERT(!pixel_on(3, 3));   /* 内部不填 */
	TEST_ASSERT(canary_ok());

	/* 左上越界：可见的是"右边 + 下边"进入屏幕的部分，共 3 个点 */
	canvas_setup();
	r = mk_region(-2, -2, 4, 4);
	TEST_ASSERT(DrawRect(&r, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == 3);
	TEST_ASSERT(pixel_on(0, 1));
	TEST_ASSERT(pixel_on(1, 0));
	TEST_ASSERT(pixel_on(1, 1));
	TEST_ASSERT(canary_ok());

	/* 右下越界：可见的是"上边 + 左边"进入屏幕的部分，共 3 个点 */
	canvas_setup();
	r = mk_region(TW - 2, TH - 2, 4, 4);
	TEST_ASSERT(DrawRect(&r, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == 3);
	TEST_ASSERT(pixel_on(TW - 2, TH - 2));
	TEST_ASSERT(pixel_on(TW - 1, TH - 2));
	TEST_ASSERT(pixel_on(TW - 2, TH - 1));
	TEST_ASSERT(canary_ok());

	/* 完全在外 */
	canvas_setup();
	r = mk_region(-10, -10, 5, 5);
	TEST_ASSERT(DrawRect(&r, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == 0);

	/* NULL */
	canvas_setup();
	TEST_ASSERT(DrawRect(NULL, 0x00FF00) == -1);
}

/* ---------------- DrawLine ---------------- */

static void test_draw_line(void)
{
	canvas_setup();
	TEST_ASSERT(DrawLine(0, 0, TW - 1, TH - 1, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == TW);
	TEST_ASSERT(pixel_on(0, 0));
	TEST_ASSERT(pixel_on(TW - 1, TH - 1));
	TEST_ASSERT(canary_ok());

	canvas_setup();
	TEST_ASSERT(DrawLine(0, 0, 0, 0, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == 1);

	canvas_setup();
	TEST_ASSERT(DrawLine(0, 0, TW - 1, 0, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == TW);

	canvas_setup();
	TEST_ASSERT(DrawLine(TW - 1, TH - 1, 0, 0, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == TW);

	/* 完全在外：不崩、不画 */
	canvas_setup();
	TEST_ASSERT(DrawLine(-5, -5, -1, -1, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == 0);
	TEST_ASSERT(canary_ok());

	/* 穿出屏幕：只画可见部分，且不能崩 */
	canvas_setup();
	TEST_ASSERT(DrawLine(-5, 8, TW + 5, 8, 0x00FF00) == 0);
	TEST_ASSERT(pixel_count() == TW);
	TEST_ASSERT(canary_ok());
}

/* ---------------- 未初始化 ---------------- */

static void test_uninitialized(void)
{
	Region r = mk_region(0, 0, 4, 4);

	canvas_clear();
	TEST_ASSERT(PutPixel(0, 0, 0xFFFFFF) == -1);
	TEST_ASSERT(DrawLine(0, 0, 5, 5, 0xFFFFFF) == -1);
	TEST_ASSERT(DrawRegion(&r, 0xFFFFFF) == -1);
	TEST_ASSERT(DrawRect(&r, 0xFFFFFF) == -1);
}

/* ---------------- DrawBitmap ---------------- */

static void test_draw_bitmap(void)
{
	FontBitMap fb;
	int expected;

	TEST_ASSERT(GetFontBitMap('A', &fb) == 0);

	/* 先从字库算出 'A' 应该点亮多少个像素，再和画出来的比 */
	expected = 0;
	for (int y = 0; y < fb.tBitmap.iHeight; y++) {
		for (int x = 0; x < fb.tBitmap.iWidth; x++) {
			if (fb.tBitmap.pucData[y * fb.tBitmap.iPitch + x / 8] & (0x80 >> (x % 8))) {
				expected++;
			}
		}
	}
	TEST_ASSERT(expected == 39);   /* 'A' 一共 39 个 1 */

	/* 画在原点：点数、位置都要对 */
	canvas_setup();
	TEST_ASSERT(DrawBitmap(&fb.tBitmap, 0, 0, 0xFFFFFF) == 0);
	TEST_ASSERT(pixel_count() == expected);
	TEST_ASSERT(pixel_on(3, 2));    /* 第 3 行 0x10，只有第 4 列 */
	TEST_ASSERT(pixel_on(4, 7));    /* 第 8 行 0xfe 的中间 */
	TEST_ASSERT(pixel_on(0, 5));    /* 第 6 行 0xc6 的最高位 */
	TEST_ASSERT(!pixel_on(7, 5));   /* 同一行最低位是 0 */
	TEST_ASSERT(!pixel_on(0, 0));
	TEST_ASSERT(canary_ok());

	/* 左上角出界：只画可见部分，不崩、不写坏哨兵 */
	canvas_setup();
	TEST_ASSERT(DrawBitmap(&fb.tBitmap, -4, -4, 0xFFFFFF) == 0);
	TEST_ASSERT(pixel_count() > 0);
	TEST_ASSERT(pixel_count() < expected);
	TEST_ASSERT(pixel_on(2, 3));    /* 原本的 (6,7) */
	TEST_ASSERT(canary_ok());

	/* 右边出界：放在 x=14，只有原图第 0、1 列可见 */
	canvas_setup();
	TEST_ASSERT(DrawBitmap(&fb.tBitmap, 14, 0, 0xFFFFFF) == 0);
	TEST_ASSERT(pixel_on(14, 5));   /* 原 (0,5) */
	TEST_ASSERT(pixel_on(15, 4));   /* 原 (1,4)，0x6c 的 bit6 */
	TEST_ASSERT(!pixel_on(15, 0));  /* 原 (1,0)，空行 */
	TEST_ASSERT(canary_ok());

	/* 整个画在画布上方：一个都不能画 */
	canvas_setup();
	TEST_ASSERT(DrawBitmap(&fb.tBitmap, 0, -16, 0xFFFFFF) == 0);
	TEST_ASSERT(pixel_count() == 0);

	/* 空指针 */
	canvas_setup();
	TEST_ASSERT(DrawBitmap(NULL, 0, 0, 0xFFFFFF) == -1);
}

void TestDraw(void)
{
	test_putpixel();
	test_draw_region();
	test_draw_rect();
	test_draw_line();
	test_uninitialized();
	test_draw_bitmap();
}
void clear_screen(){
	canvas_setup();
	Region r = mk_region(0, 0, TW, TH);
	DrawRegion(&r, 0x000000);
}
