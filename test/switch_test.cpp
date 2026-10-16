// Offline tests for src/model/switch_rules.h. Run build_tests.bat.

#include <cstdio>

#include "../src/model/switch_rules.h"

using namespace bettertabs;

namespace {

int g_failures = 0;

void check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++g_failures;
}

} // namespace

int main() {
    check(is_blank("") && is_blank(" ") && is_blank(" \t\r\n "), "blank: nothing, or only spaces, tabs, line breaks");
    check(!is_blank("1") && !is_blank("  x  ") && !is_blank("\t0\n"), "text, even 0, is not blank");
    static_assert(is_blank("") && !is_blank("a"), "usable at compile time");

    std::printf("%s (%d failure%s)\n", g_failures == 0 ? "PASS" : "FAIL", g_failures, g_failures == 1 ? "" : "s");
    return g_failures == 0 ? 0 : 1;
}
