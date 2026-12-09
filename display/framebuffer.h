#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

/* framebuffer 设备：只负责把自己注册进显示设备链表。
 * 用法：FrameBufferInit() 注册，再 SelectDefaultDisplayDevice("framebuffer")。 */
void FrameBufferInit(void);

#endif
