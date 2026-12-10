#ifndef __TOUCH_SCREEN_H
#define __TOUCH_SCREEN_H

#include "inputevent.h"
#include <linux/input.h>

void TouchScreenInit(void);

/* 读设备和解析原始事件，返回 1=有效事件，0=无事件/被吸收，-1=出错 */
int TouchHandleRawEvent(const struct input_event *ptRaw, InputEvent *pOut);

/* ---- 下面两个是给单元测试用的钩子 ---- */

/* 清空解析状态，每个测试用例开始前调一次 */
void TouchResetState(void);

/* 直接设置"原始范围 -> 屏幕尺寸"的映射，跳过打开设备 */
void TouchSetRange(int xres_in, int yres_in,
                   int xmin, int xmax, int ymin, int ymax);

#endif
