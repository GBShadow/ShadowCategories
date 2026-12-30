#include <string.h>
#include "test_runner.h"
#include "filter_rules.h"

int main(void)
{
    TestState st = {0, 0};

    /* 1. Exact basename match including extension; prefixes / near-misses must not match */
    const char *f_lf = "GameA.iso\nHomeBrew\n\nLastItem\n";
    TEST_ASSERT_EQ_INT(&st, sc_filter_match_exact(f_lf, strlen(f_lf), 1, "GameA.iso", 9), 1,
                       "exact ISO name matches");
    TEST_ASSERT_EQ_INT(&st, sc_filter_match_exact(f_lf, strlen(f_lf), 1, "GameA", 5), 0,
                       "prefix without extension must not match");
    TEST_ASSERT_EQ_INT(&st, sc_filter_match_exact(f_lf, strlen(f_lf), 1, "GameA.iso.bak", 13), 0,
                       "longer name with matching prefix must not match");
    TEST_ASSERT_EQ_INT(&st, sc_filter_match_exact(f_lf, strlen(f_lf), 1, "HomeBrew", 8), 1,
                       "exact folder name matches");
    TEST_ASSERT_EQ_INT(&st, sc_filter_match_exact(f_lf, strlen(f_lf), 1, "HomeBrew2", 9), 0,
                       "near-equal folder name must not match");

    /* 2. CRLF and optional final LF produce identical results */
    const char *f_crlf = "GameA.iso\r\n\r\nLastNoLF";
    TEST_ASSERT_EQ_INT(&st, sc_filter_match_exact(f_crlf, strlen(f_crlf), 1, "GameA.iso", 9), 1,
                       "CRLF entry matches");
    TEST_ASSERT_EQ_INT(&st, sc_filter_match_exact(f_crlf, strlen(f_crlf), 1, "LastNoLF", 8), 1,
                       "final entry without trailing LF matches");
    TEST_ASSERT_EQ_INT(&st, sc_filter_match_exact(f_crlf, strlen(f_crlf), 1, "", 0), 0,
                       "empty candidate never matches empty line");

    /* 3. Absent or empty filter hides nothing */
    TEST_ASSERT_EQ_INT(&st, sc_filter_match_exact(NULL, 0, 1, "GameA.iso", 9), 0,
                       "NULL filter hides nothing");
    TEST_ASSERT_EQ_INT(&st, sc_filter_match_exact("", 0, 1, "GameA.iso", 9), 0,
                       "empty filter hides nothing");
    TEST_ASSERT_EQ_INT(&st, sc_filter_match_exact("\r\n\n", 3, 1, "GameA.iso", 9), 0,
                       "whitespace-only newlines hide nothing");

    /* 4. Incomplete/partial read hides nothing */
    TEST_ASSERT_EQ_INT(&st, sc_filter_match_exact(f_lf, strlen(f_lf), 0, "GameA.iso", 9), 0,
                       "incomplete read must not apply filter");

    return test_finish("filter", &st);
}
