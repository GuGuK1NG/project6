#ifndef UTF8_H
#define UTF8_H

/* 从 *ps 解一个 UTF-8 码点。
 * 成功：返回消耗的字节数（1..4），*ps 前进，*pCode 写码点；
 * 失败（非法序列）：返回 -1，*ps 不动。 */
int Utf8Decode(const char **ps, unsigned int *pCode);

#endif
