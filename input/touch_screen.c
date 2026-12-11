#include "touch_screen.h"
#include "input_manager.h"
#include <stddef.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#include <stdio.h>
#include <errno.h>
#include <sys/select.h>

/*
 * 这颗 goodix 驱动用 800x480 声明自己的范围（EVIOCGABS 也是这么报的），
 * 但实际上报的坐标是 1024x600 的屏幕像素坐标。
 * 下面的值来自四角实测：
 *   左上 raw(5,16)   右上 raw(1014,18)
 *   左下 raw(16,536) 右下 raw(1018,591)
 * 换屏、换驱动、换分辨率之后必须重新标定这四个数。
 */
#define TS_CAL_X_MIN   5
#define TS_CAL_X_MAX   1018
#define TS_CAL_Y_MIN   16
#define TS_CAL_Y_MAX   591

static int fd_ts = -1;

/* 驱动报告的原始范围（现在只用来诊断，不参与换算） */
static struct input_absinfo abs_x, abs_y;
/* 目标屏幕尺寸 */
static int xres, yres;

/* 一次触摸会被拆成多条事件，这里跨调用保存中间状态 */
static struct {
    int id;            /* 当前手指的 tracking id；-1 表示没有手指 */
    int raw_x;
    int raw_y;
    int raw_pressure;
    int bDown;         /* 是否已经发过 DOWN */
} g_tState = { -1, 0, 0, 0, 0 };

void TouchResetState(void)
{
    g_tState.id = -1;
    g_tState.raw_x = 0;
    g_tState.raw_y = 0;
    g_tState.raw_pressure = 0;
    g_tState.bDown = 0;
}

void TouchSetRange(int xres_in, int yres_in,
                   int xmin, int xmax, int ymin, int ymax)
{
    xres = xres_in;
    yres = yres_in;
    abs_x.minimum = xmin;
    abs_x.maximum = xmax;
    abs_y.minimum = ymin;
    abs_y.maximum = ymax;
}

/* 原始值 -> 屏幕坐标，带钳位，保证结果一定在 [0, res-1] */
static int MapAxis(int raw, const struct input_absinfo *abs, int res)
{
    int range = abs->maximum - abs->minimum;
    int v;

    if (range <= 0) {
        return 0;
    }

    v = (raw - abs->minimum) * (res - 1) / range;

    if (v < 0) {
        v = 0;
    }
    if (v > res - 1) {
        v = res - 1;
    }
    return v;
}

int TouchHandleRawEvent(const struct input_event *ptRaw, InputEvent *pOut)
{
    if (!ptRaw || !pOut) {
        return -1;
    }

    switch (ptRaw->type) {
    case EV_ABS:
        switch (ptRaw->code) {
        case ABS_MT_TRACKING_ID:
            g_tState.id = ptRaw->value;
            break;
        case ABS_MT_POSITION_X:
            g_tState.raw_x = ptRaw->value;
            break;
        case ABS_MT_POSITION_Y:
            g_tState.raw_y = ptRaw->value;
            break;
        case ABS_MT_PRESSURE:
            g_tState.raw_pressure = ptRaw->value;
            break;
        default:
            return 0;
        }
        return 0;

    case EV_SYN:
        if (ptRaw->code != SYN_REPORT) {
            return 0;
        }

        if (abs_x.maximum <= abs_x.minimum || abs_y.maximum <= abs_y.minimum) {
            return -1;              /* 范围没设置，调用方有 bug */
        }

        {
            int type;

            if (g_tState.id >= 0 && !g_tState.bDown) {
                type = INPUT_EVENT_DOWN;
                g_tState.bDown = 1;
            } else if (g_tState.id >= 0) {
                type = INPUT_EVENT_MOVE;
            } else if (g_tState.bDown) {
                type = INPUT_EVENT_UP;
                g_tState.bDown = 0;
            } else {
                return 0;
            }

            pOut->iType = type;
            pOut->iX = MapAxis(g_tState.raw_x, &abs_x, xres);
            pOut->iY = MapAxis(g_tState.raw_y, &abs_y, yres);
            pOut->iPressure = g_tState.raw_pressure;
            pOut->dwTimeMs = (unsigned int)(ptRaw->time.tv_sec * 1000
                                            + ptRaw->time.tv_usec / 1000);
            return 1;
        }

    default:
        return 0;
    }
}

static int TsDeviceInit(int xres_in, int yres_in)
{
    fd_ts = open("/dev/input/event1", O_RDONLY | O_NONBLOCK);
    if (fd_ts < 0) {
        perror("open /dev/input/event1");
        goto err;
    }
    if (ioctl(fd_ts, EVIOCGABS(ABS_MT_POSITION_X), &abs_x) < 0) {
        perror("ioctl ABS_MT_POSITION_X");
        goto err;
    }
    if (ioctl(fd_ts, EVIOCGABS(ABS_MT_POSITION_Y), &abs_y) < 0) {
        perror("ioctl ABS_MT_POSITION_Y");
        goto err;
    }

    printf("touch: ioctl 报 X %d..%d Y %d..%d，按标定值 %d..%d / %d..%d 换算\n",
           abs_x.minimum, abs_x.maximum, abs_y.minimum, abs_y.maximum,
           TS_CAL_X_MIN, TS_CAL_X_MAX, TS_CAL_Y_MIN, TS_CAL_Y_MAX);

    TouchSetRange(xres_in, yres_in,
                  TS_CAL_X_MIN, TS_CAL_X_MAX,
                  TS_CAL_Y_MIN, TS_CAL_Y_MAX);
    TouchResetState();
    return 0;

err:
    if (fd_ts >= 0) {
        close(fd_ts);
        fd_ts = -1;
    }
    return -1;
}

int TsDeviceExit(void)
{
    if (fd_ts >= 0) {
        close(fd_ts);
        fd_ts = -1;
    }
    TouchResetState();
    return 0;
}

int TsGetInputEvent(InputEvent *pEvent, int iTimeoutMs)
{
    if (fd_ts < 0 || pEvent == NULL) {
        return -1;
    }

    while (1) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(fd_ts, &readfds);

        struct timeval timeout;
        timeout.tv_sec = iTimeoutMs / 1000;
        timeout.tv_usec = (iTimeoutMs % 1000) * 1000;

        int ret;
        if (iTimeoutMs < 0) {
            ret = select(fd_ts + 1, &readfds, NULL, NULL, NULL);
        } else {
            ret = select(fd_ts + 1, &readfds, NULL, NULL, &timeout);
        }
        if (ret < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("select");
            return -1;
        } else if (ret == 0) {
            return 0;
        }
        if (!FD_ISSET(fd_ts, &readfds)) {
            continue;
        }

        struct input_event raw_event;
        ssize_t bytes_read = read(fd_ts, &raw_event, sizeof(raw_event));
        if (bytes_read < 0) {
            if (errno == EINTR || errno == EAGAIN) {
                continue;
            }
            perror("read");
            return -1;
        }
        if (bytes_read == 0) {
            return -1;
        }
        if (bytes_read != (ssize_t)sizeof(raw_event)) {
            continue;
        }

        int handle = TouchHandleRawEvent(&raw_event, pEvent);
        if (handle > 0) {
            return 1;
        }
        if (handle < 0) {
            return -1;
        }
    }
}

static InputOpr g_TouchScreenOpr = {
    .name = "touch_screen",
    .DeviceInit = TsDeviceInit,
    .DeviceExit = TsDeviceExit,
    .GetInputEvent = TsGetInputEvent,
    .ptNext = NULL
};

void TouchScreenInit(void)
{
    RegisterInputDevice(&g_TouchScreenOpr);
}
