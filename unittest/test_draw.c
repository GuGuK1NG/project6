#include "test.h"
#include "draw.h"
#include "canvas.h"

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
	r.iHeigh = h;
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

void TestDraw(void)
{
	test_putpixel();
	test_draw_region();
	test_draw_rect();
	test_draw_line();
	test_uninitialized();
}
