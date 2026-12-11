#ifndef REGION_H
#define REGION_H

/* 矩形区域。显示层用它描述"刷哪块"，绘制层用它做裁剪，
 * 所以它是公共数据契约，既不属于 display 也不属于 draw。 */
typedef struct Region {
    int iLeftUpX;
    int iLeftUpY;
    int iWidth;
    int iHeight;
} Region, *PRegion;

#endif
