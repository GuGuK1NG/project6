#ifndef FONTDATA_8X16_H
#define FONTDATA_8X16_H

/* 8x16 ASCII 点阵字库：256 个字符，每个 16 字节，每字节一行，MSB 为最左像素。
 * 数据来源：课程资料 04_disp_unittest/unittest/disp_test.c。 */

#define FONT_8X16_WIDTH   8
#define FONT_8X16_HEIGHT  16
#define FONT_8X16_COUNT   256
#define FONTDATAMAX       (FONT_8X16_COUNT * FONT_8X16_HEIGHT)

extern const unsigned char fontdata_8x16[FONTDATAMAX];



#endif
