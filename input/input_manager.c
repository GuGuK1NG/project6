#include "inputevent.h"
#include "input_manager.h"
#include <stddef.h>
#include <string.h>
static InputOpr *g_InputDeviceList = NULL;
static InputOpr *g_InputDeviceDefault = NULL;
void RegisterInputDevice(InputOpr *ptOpr){
    ptOpr->ptNext = g_InputDeviceList;
    g_InputDeviceList = ptOpr;
}
int  SelectDefaultInput(char *name){
    InputOpr *PTMP = g_InputDeviceList;
    while(PTMP){
        if(strcmp(PTMP->name, name) == 0){
            g_InputDeviceDefault = PTMP;
            return 0;
        }
        PTMP = PTMP->ptNext;
    }
    return -1;
}
int  GetInputEvent(InputEvent *pEvent, int iTimeoutMs){
    if(g_InputDeviceDefault==NULL){
        return -1;
    }
    return g_InputDeviceDefault->GetInputEvent(pEvent, iTimeoutMs);
}
InputOpr *GetDefaultInputDevice(void){
    return g_InputDeviceDefault;
}