#include "test.h"
#include "touch_screen.h"
#include "inputevent.h"

#include <linux/input.h>
#include <string.h>

/* 每个用例开头调一次：设范围 + 清状态。
 * 解析状态是全局的，不清的话上一个用例的"按下"会污染下一个。 */
static void reset(void)
{
    TouchSetRange(1024, 600, 0, 800, 0, 480);
    TouchResetState();
}

static struct input_event mk(int type, int code, int value)
{
    struct input_event e;
    memset(&e, 0, sizeof(e));
    e.type = type;
    e.code = code;
    e.value = value;
    return e;
}

static int feed(int type, int code, int value, InputEvent *pOut)
{
    struct input_event e = mk(type, code, value);
    return TouchHandleRawEvent(&e, pOut);
}

/* 一整套"手指按下"的 MT-B 事件（不含最后的 SYN_REPORT） */
static void press_raw(int raw_x, int raw_y, InputEvent *pOut)
{
    feed(EV_ABS, ABS_MT_TRACKING_ID, 0, pOut);
    feed(EV_ABS, ABS_MT_POSITION_X, raw_x, pOut);
    feed(EV_ABS, ABS_MT_POSITION_Y, raw_y, pOut);
}

/* ---------------- 按下 / 移动 / 抬起 ---------------- */

static void test_input_down(void)
{
    InputEvent ev;

    reset();
    TEST_ASSERT(feed(EV_ABS, ABS_MT_TRACKING_ID, 0, &ev) == 0);
    TEST_ASSERT(feed(EV_ABS, ABS_MT_POSITION_X, 412, &ev) == 0);
    TEST_ASSERT(feed(EV_ABS, ABS_MT_POSITION_Y, 233, &ev) == 0);

    TEST_ASSERT(feed(EV_SYN, SYN_REPORT, 0, &ev) == 1);
    TEST_ASSERT(ev.iType == INPUT_EVENT_DOWN);
    TEST_ASSERT(ev.iX == 526);          /* 412 * 1023 / 800 */
    TEST_ASSERT(ev.iY == 290);          /* 233 * 599 / 480 */
}

static void test_input_move(void)
{
    InputEvent ev;

    reset();
    press_raw(412, 233, &ev);
    TEST_ASSERT(feed(EV_SYN, SYN_REPORT, 0, &ev) == 1);
    TEST_ASSERT(ev.iType == INPUT_EVENT_DOWN);

    /* 按住滑动：驱动不会再发 TRACKING_ID */
    TEST_ASSERT(feed(EV_ABS, ABS_MT_POSITION_X, 0, &ev) == 0);
    TEST_ASSERT(feed(EV_ABS, ABS_MT_POSITION_Y, 0, &ev) == 0);
    TEST_ASSERT(feed(EV_SYN, SYN_REPORT, 0, &ev) == 1);
    TEST_ASSERT(ev.iType == INPUT_EVENT_MOVE);
    TEST_ASSERT(ev.iX == 0);
    TEST_ASSERT(ev.iY == 0);
}

static void test_input_up(void)
{
    InputEvent ev;

    reset();
    press_raw(400, 240, &ev);
    TEST_ASSERT(feed(EV_SYN, SYN_REPORT, 0, &ev) == 1);
    TEST_ASSERT(ev.iType == INPUT_EVENT_DOWN);

    TEST_ASSERT(feed(EV_ABS, ABS_MT_TRACKING_ID, -1, &ev) == 0);
    TEST_ASSERT(feed(EV_SYN, SYN_REPORT, 0, &ev) == 1);
    TEST_ASSERT(ev.iType == INPUT_EVENT_UP);

    /* 抬起之后再来的空 SYN，不应该再产生事件 */
    TEST_ASSERT(feed(EV_SYN, SYN_REPORT, 0, &ev) == 0);
}

static void test_input_press_again(void)
{
    InputEvent ev;

    reset();
    press_raw(100, 100, &ev);
    TEST_ASSERT(feed(EV_SYN, SYN_REPORT, 0, &ev) == 1);
    TEST_ASSERT(ev.iType == INPUT_EVENT_DOWN);

    feed(EV_ABS, ABS_MT_TRACKING_ID, -1, &ev);
    TEST_ASSERT(feed(EV_SYN, SYN_REPORT, 0, &ev) == 1);
    TEST_ASSERT(ev.iType == INPUT_EVENT_UP);

    /* 第二次触摸必须重新从 DOWN 开始，不能是 MOVE */
    press_raw(200, 200, &ev);
    TEST_ASSERT(feed(EV_SYN, SYN_REPORT, 0, &ev) == 1);
    TEST_ASSERT(ev.iType == INPUT_EVENT_DOWN);
}

/* ---------------- 坐标换算 ---------------- */

static void test_input_corner_min(void)
{
    InputEvent ev;

    reset();
    press_raw(0, 0, &ev);
    TEST_ASSERT(feed(EV_SYN, SYN_REPORT, 0, &ev) == 1);
    TEST_ASSERT(ev.iType == INPUT_EVENT_DOWN);
    TEST_ASSERT(ev.iX == 0);
    TEST_ASSERT(ev.iY == 0);
}

static void test_input_corner_max(void)
{
    InputEvent ev;

    reset();
    press_raw(800, 480, &ev);
    TEST_ASSERT(feed(EV_SYN, SYN_REPORT, 0, &ev) == 1);
    TEST_ASSERT(ev.iType == INPUT_EVENT_DOWN);

    /* 屏幕有效范围是 0..1023 / 0..599。
     * 现在的公式按 xres 缩放，会得到 1024 / 600 —— 这条会红，就是越界 bug。 */
    TEST_ASSERT(ev.iX == 1023);
    TEST_ASSERT(ev.iY == 599);
}

static void test_input_pressure(void)
{
    InputEvent ev;

    reset();
    press_raw(400, 240, &ev);
    TEST_ASSERT(feed(EV_ABS, ABS_MT_PRESSURE, 512, &ev) == 0);
    TEST_ASSERT(feed(EV_SYN, SYN_REPORT, 0, &ev) == 1);
    TEST_ASSERT(ev.iPressure == 512);
}

/* ---------------- 应该被吸收的事件 ---------------- */

static void test_input_absorbed(void)
{
    InputEvent ev;
    ev.iType = 0x7f;                    /* 哨兵：被吸收的事件不该改它 */
    ev.iX = -123;

    reset();
    TEST_ASSERT(feed(EV_KEY, BTN_TOUCH, 1, &ev) == 0);
    TEST_ASSERT(feed(EV_SYN, SYN_MT_REPORT, 0, &ev) == 0);
    TEST_ASSERT(feed(EV_ABS, ABS_MT_SLOT, 0, &ev) == 0);
    TEST_ASSERT(feed(EV_ABS, 0x7f, 123, &ev) == 0);   /* 不认识的轴 */

    /* 被吸收的事件不能改动输出 */
    TEST_ASSERT(ev.iType == 0x7f);
    TEST_ASSERT(ev.iX == -123);
}

static void test_input_no_down(void)
{
    InputEvent ev;

    reset();
    /* 没按下就来的 SYN，不能凭空产生事件 */
    TEST_ASSERT(feed(EV_SYN, SYN_REPORT, 0, &ev) == 0);

    /* 只有坐标、没有 tracking id 的 SYN 也一样 */
    feed(EV_ABS, ABS_MT_POSITION_X, 100, &ev);
    feed(EV_ABS, ABS_MT_POSITION_Y, 100, &ev);
    TEST_ASSERT(feed(EV_SYN, SYN_REPORT, 0, &ev) == 0);
}

static void test_input_reset(void)
{
    InputEvent ev;

    reset();
    press_raw(400, 240, &ev);
    TEST_ASSERT(feed(EV_SYN, SYN_REPORT, 0, &ev) == 1);
    TEST_ASSERT(ev.iType == INPUT_EVENT_DOWN);

    /* 重置之后，状态应该回到"没有手指" */
    TouchResetState();
    TEST_ASSERT(feed(EV_SYN, SYN_REPORT, 0, &ev) == 0);

    press_raw(10, 10, &ev);
    TEST_ASSERT(feed(EV_SYN, SYN_REPORT, 0, &ev) == 1);
    TEST_ASSERT(ev.iType == INPUT_EVENT_DOWN);
}

static void test_input_null(void)
{
    InputEvent ev;
    struct input_event e = mk(EV_SYN, SYN_REPORT, 0);

    TEST_ASSERT(TouchHandleRawEvent(NULL, &ev) == -1);
    TEST_ASSERT(TouchHandleRawEvent(&e, NULL) == -1);
}

void TestInput(void)
{
    test_input_down();
    test_input_move();
    test_input_up();
    test_input_press_again();
    test_input_corner_min();
    test_input_corner_max();
    test_input_pressure();
    test_input_absorbed();
    test_input_no_down();
    test_input_reset();
    test_input_null();
}
