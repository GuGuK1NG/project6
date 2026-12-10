#include "touch_screen.h"
#include "input_manager.h"
#include <stddef.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#include <stdio.h>
#include <errno.h>
#include <sys/select.h>

static int fd_ts = -1;

/* 设备报告的原始范围 */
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
            return 0;               /* 不关心的轴，吸收掉 */
        }
        return 0;                   /* 单条轴事件不产生输出 */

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
                return 0;           /* 没有手指、也没按下过，忽略这条 SYN */
            }

            pOut->iType = type;
            pOut->iX = (g_tState.raw_x - abs_x.minimum) * (xres-1)
                       / (abs_x.maximum - abs_x.minimum);
            pOut->iY = (g_tState.raw_y - abs_y.minimum) * (yres-1)
                       / (abs_y.maximum - abs_y.minimum);
            pOut->iPressure = g_tState.raw_pressure;
            pOut->dwTimeMs = (unsigned int)(ptRaw->time.tv_sec * 1000
                                            + ptRaw->time.tv_usec / 1000);
            return 1;
        }

    default:
        return 0;                   /* EV_KEY 等其他事件，吸收掉 */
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

    TouchSetRange(xres_in, yres_in,
                  abs_x.minimum, abs_x.maximum,
                  abs_y.minimum, abs_y.maximum);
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
            return 0;               /* 超时 */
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
            return -1;              /* EOF */
        }
        if (bytes_read != (ssize_t)sizeof(raw_event)) {
            continue;               /* 部分读，重试 */
        }

        int handle = TouchHandleRawEvent(&raw_event, pEvent);
        if (handle > 0) {
            return 1;               /* 有效事件 */
        }
        if (handle < 0) {
            return -1;              /* 解析出错 */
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
