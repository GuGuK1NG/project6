#include "framebuffer.h"
#include "display_manager.h"
#include "draw.h"
void DisplayDeviceInit(void){
    FrameBufferInit();
    //WebInit();
}   
int main(){
    DisplayDeviceInit();
    SelectDefaultDisplayDevice("framebuffer");
    PDisplayManager dm = GetDefaultDisplayDevice();
    if(dm == NULL){
        printf("No default display device selected.\n");
        return -1;
    }
    Canvas c;
    dm->DeviceInit();
    dm->GetCanvas(&c);
    DrawInit(&c);
}