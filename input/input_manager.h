#ifndef __INPUT_MANAGER_H
#define __INPUT_MANAGER_H
#include "inputevent.h"
typedef struct InputOpr {
    char *name;
    int (*DeviceInit)(int xres_in, int yres_in);
    int (*DeviceExit)(void);
    int (*GetInputEvent)(InputEvent *pEvent, int iTimeoutMs);  /* 1=拿到，0=超时，-1=错误 */
    struct InputOpr *ptNext;
} InputOpr;

void RegisterInputDevice(InputOpr *ptOpr);
int  SelectDefaultInput(char *name);
int  GetInputEvent(InputEvent *pEvent, int iTimeoutMs);
InputOpr *GetDefaultInputDevice(void);
#endif