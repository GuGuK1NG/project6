#include "test.h"
#include "font_manager.h"
#include "font_8x16.h"

int g_tests_run = 0;
int g_tests_failed = 0;

void TestDraw(void);
void TestFont(void);
void TestInput(void);

/* M0 的连通性测试：证明构建链、断言宏、退出码都通了。 */
static void test_skeleton(void)
{
    TEST_ASSERT(1 + 1 == 2);
}

int main(void)
{
    /* 测试里统一用点阵字体：不依赖系统字体文件，结果确定 */
    Ascii8x16Register();
    SelectAndInitFont("ascii8x16", NULL, 0);

    RUN_TEST(test_skeleton);
    RUN_TEST(TestDraw);
    RUN_TEST(TestFont);
    RUN_TEST(TestInput);

    if (g_tests_failed) {
        printf("FAILED: %d/%d checks\n", g_tests_failed, g_tests_run);
        return 1;
    }
    printf("PASS (%d checks)\n", g_tests_run);
    return 0;
}
