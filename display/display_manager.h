#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include "canvas.h"
#include "region.h"


typedef struct DisplayManager {
    char *name;
    int (*DeviceInit)(void);
    int (*DeviceExit)(void);
    int (*GetCanvas)(Canvas *pCanvas);
    int (*FlushRegion)(const PRegion ptRegion,const Canvas *buf);
    struct DisplayManager *next;
} DisplayManager, *PDisplayManager;

void RegisterDisplayDevice(PDisplayManager ptDisplayManager);
int SelectDefaultDisplayDevice(char *name);
PDisplayManager GetDefaultDisplayDevice(void);

#endif
