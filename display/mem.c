#include "display_manager.h"
#include "mem.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
unsigned char *g_mem_base = NULL;
static unsigned char scale_channel(unsigned int raw, unsigned int length) {
    if (length == 0) return 0;
    if (length == 8) return (unsigned char)raw;
    if (length >= 8) return (unsigned char)(raw >> (length - 8));   
    unsigned int mask = (1u << length) - 1;                          
    return (unsigned char)((raw * 255u + mask / 2) / mask);          
}
static void PixelToRGB(unsigned int v, const Canvas *c, unsigned char rgb[3]){
    if (!c || !rgb) return;
    rgb[0] = rgb[1] = rgb[2] = 0;

    /* red */
    if (c->red.length) {
        unsigned int raw = (v >> c->red.offset) & ((1u << c->red.length) - 1);
        rgb[0] = scale_channel(raw, c->red.length);
    }
    /* green */
    if (c->green.length) {
        unsigned int raw = (v >> c->green.offset) & ((1u << c->green.length) - 1);
        rgb[1] = scale_channel(raw, c->green.length);
    }
    /* blue */
    if (c->blue.length) {
        unsigned int raw = (v >> c->blue.offset) & ((1u << c->blue.length) - 1);
        rgb[2] = scale_channel(raw, c->blue.length);
    }
}
static int MemDeviceInit(void) {
    g_mem_base = malloc(1024*600*4);//分配一个缓冲区
    if(!g_mem_base){
        return -1;
    }
    memset(g_mem_base,0,1024*600*4);
    return 0;
}
static int MemGetCanvas(Canvas *pCanvas){
    pCanvas->base = (unsigned char *)g_mem_base;
    pCanvas->line_length = 1024*4;
    pCanvas->bpp = 32;
    pCanvas->pixel_width = 4;
    pCanvas->xres = 1024;
    pCanvas->yres = 600;
    pCanvas->red.offset = 16;
    pCanvas->red.length = 8;
    pCanvas->green.offset = 8;
    pCanvas->green.length = 8;
    pCanvas->blue.offset = 0;
    pCanvas->blue.length = 8;
    pCanvas->transp.offset = 0;
    pCanvas->transp.length = 0;
    return 0;
}
static int MemDeviceExit(void) {
    if(g_mem_base){
        free(g_mem_base);
        g_mem_base = NULL;
    }
    return 0;
}
static int MemFlushRegion(const Region * ptRegion, const Canvas *buf){
    (void)ptRegion;
    FILE *fp = fopen("out.ppm", "wb");
    if(!fp){
        return -1;
    }
    fprintf(fp, "P6\n%d %d\n255\n", buf->xres, buf->yres);
    for(int y = 0; y < buf->yres; y++){
        for(int x = 0; x < buf->xres; x++){
            unsigned char *pixel = buf->base + y * buf->line_length + x * buf->pixel_width;
            unsigned int v = 0;
            memcpy(&v, pixel, buf->pixel_width);
            unsigned char rgb[3];
            PixelToRGB(v, buf, rgb);
            fwrite(rgb, 1, 3, fp);
        }
    }
    fclose(fp);
    return 0;
}
static DisplayManager g_tMemDisplayManager = {
    .name = "mem",
    .DeviceInit = MemDeviceInit,
    .DeviceExit = MemDeviceExit,
    .GetCanvas = MemGetCanvas,
    .FlushRegion = MemFlushRegion,
    .next = NULL
};
void MemDisplayInit(void){
    RegisterDisplayDevice(&g_tMemDisplayManager);
}