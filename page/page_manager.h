#ifndef __PAGE_MANAGER_H
#define __PAGE_MANAGER_H
typedef struct Page {
    char *name;
    unsigned int dwBgColor;
    void (*Enter)(void);      /* 建立本页控件 */
    void (*Exit)(void);
    struct Page *ptNext;
} Page;

void  PageSystemInit(int iXres, int iYres);
void  RegisterPage(Page *pPage);
int   SelectPage(const char *name);    /* 0=成功 */
Page *GetCurrentPage(void);
void  PageDraw(void);                  /* 清背景 + 画控件 */
#endif