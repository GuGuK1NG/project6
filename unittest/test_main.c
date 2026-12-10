#include "test.h"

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
