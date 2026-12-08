#include "test_util.h"
int g_fail = 0, g_total = 0;
void TestConfig();
void TestConfigValidation();
void TestRememberedSource();
void TestMoveHotkey();
void TestClampWindowPos();
void TestWinfilter();
void TestPickerUtf8();
int main() {
    TestConfig();
    TestConfigValidation();
    TestRememberedSource();
    TestMoveHotkey();
    TestClampWindowPos();
    TestWinfilter();
    TestPickerUtf8();
    printf("%d/%d passed\n", g_total - g_fail, g_total);
    return g_fail == 0 ? 0 : 1;
}
