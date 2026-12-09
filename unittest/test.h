#ifndef TEST_H
#define TEST_H

#include <stdio.h>

/* 极简断言框架。M0 只求能跑，等测试多起来再考虑换框架。 */

extern int g_tests_run;
extern int g_tests_failed;

#define TEST_ASSERT(cond)                                                \
    do {                                                                 \
        g_tests_run++;                                                   \
        if (!(cond)) {                                                   \
            g_tests_failed++;                                            \
            printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);     \
        }                                                                \
    } while (0)

#define RUN_TEST(fn)                                                     \
    do {                                                                 \
        printf("- %s\n", #fn);                                           \
        fn();                                                            \
    } while (0)

#endif
