#pragma once
#include <cstdio>
extern int g_fail, g_total;
#define EXPECT(cond, msg) do { g_total++; if (!(cond)) { g_fail++; printf("FAIL: %s\n", msg); } } while (0)
