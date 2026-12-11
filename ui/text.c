#include "draw.h"
#include "ui.h"
#include "text.h"
#include "region.h"
#include "font_8x16.h"
#include <stddef.h>
int UiDrawString(int x, int y, const char *str, unsigned int dwColor)
{
    FontBitMap fbitmap;
    int penX=x;
    for(const char *ch=str;*ch!='\0';++ch){
        GetFontBitMap((unsigned char)*ch,&fbitmap);
        DrawBitmap(&fbitmap.tBitmap,penX,y,dwColor);
        penX+=fbitmap.iAdvance;
    }
    return 0;
}
int UiStringWidth(const char *str)
{
    return GetStringWidth(str);
}
void UiTextDraw(UiControl *pThis){
    UiText *pText = (UiText *)pThis;
    UiDrawString(pThis->tRegion.iLeftUpX,
                 pThis->tRegion.iLeftUpY,
                 pText->str, pText->dwColor);
}
int UiTextInit(UiText *pText, const Region *pRegion, const char *str, unsigned int dwColor)
{
    pText->tBase.Draw=UiTextDraw;
    pText->tBase.Event=NULL;
    pText->tBase.bVisible=1;
    pText->tBase.tRegion = *pRegion;
    pText->tBase.ptNext = NULL;
    pText->str = str;
    pText->dwColor = dwColor;
    return 0;
}