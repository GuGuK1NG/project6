#ifndef _INPUTEVENT_H_
#define _INPUTEVENT_H_

/* InputEvent.iType 的取值。
 * 注意：不是 tracking id，而是"这一条事件是什么动作"。 */
enum {
    INPUT_EVENT_DOWN = 0,   /* 手指按下 */
    INPUT_EVENT_MOVE = 1,   /* 按住移动 */
    INPUT_EVENT_UP   = 2    /* 手指抬起 */
};

typedef struct InputEvent {
    int iType;          /* INPUT_EVENT_DOWN / MOVE / UP */
    int iX, iY;         /* 屏幕坐标，已经换算过 */
    int iPressure;
    unsigned int dwTimeMs;
} InputEvent;

#endif
