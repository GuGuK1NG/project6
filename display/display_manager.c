#include "display_manager.h"
#include "framebuffer.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

static PDisplayManager g_DisPlayDeviceList = NULL;
static PDisplayManager g_DisPlayDeviceDefault = NULL;

void RegisterDisplayDevice(PDisplayManager ptDisplayManager){
    ptDisplayManager->next = g_DisPlayDeviceList;
    g_DisPlayDeviceList = ptDisplayManager;
}

PDisplayManager GetDefaultDisplayDevice(void){
    return g_DisPlayDeviceDefault;
}

int SelectDefaultDisplayDevice(char *name){
    PDisplayManager PTMP = g_DisPlayDeviceList;
    while(PTMP){
        if(strcmp(PTMP->name, name) == 0){
            g_DisPlayDeviceDefault = PTMP;
            return 0;
        }
        PTMP = PTMP->next;
    }
    return -1;
}

void DisplayDeviceInit(void){
    FrameBufferInit();
    //WebInit();
}

void GetDisplayCanvas(Canvas *pCanvas){
    g_DisPlayDeviceDefault->GetCanvas(pCanvas);
}
