#include "utf8.h"

#include <stddef.h>

int Utf8Decode(const char **ps, unsigned int *pCode)
{
    if (!ps || !*ps || !pCode) {
        return -1;
    }

    const unsigned char *p = (const unsigned char *)*ps;
    unsigned int c = p[0];
    unsigned int code;
    int n;

    if (c < 0x80) {
        *pCode = c;
        *ps += 1;
        return 1;
    } else if ((c & 0xE0) == 0xC0) {
        if ((p[1] & 0xC0) != 0x80) {
            return -1;
        }
        code = ((c & 0x1F) << 6) | (p[1] & 0x3F);
        if (code < 0x80) {          /* 过长编码 */
            return -1;
        }
        n = 2;
    } else if ((c & 0xF0) == 0xE0) {
        if ((p[1] & 0xC0) != 0x80 || (p[2] & 0xC0) != 0x80) {
            return -1;
        }
        code = ((c & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
        if (code < 0x800) {
            return -1;
        }
        n = 3;
    } else if ((c & 0xF8) == 0xF0) {
        if ((p[1] & 0xC0) != 0x80 || (p[2] & 0xC0) != 0x80 ||
            (p[3] & 0xC0) != 0x80) {
            return -1;
        }
        code = ((c & 0x07) << 18) | ((p[1] & 0x3F) << 12) |
               ((p[2] & 0x3F) << 6) | (p[3] & 0x3F);
        if (code < 0x10000 || code > 0x10FFFF) {
            return -1;
        }
        n = 4;
    } else {
        return -1;
    }

    *pCode = code;
    *ps += n;
    return n;
}
