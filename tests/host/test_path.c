#include <string.h>
#include "test_runner.h"
#include "path_rules.h"

int main(void)
{
    TestState st = {0, 0};

    /* 1. ASCII 30 and 31 characters (categoria + pasta, NOT counting '/') */
    const char *ascii30 = "My homebrews/AwesomeBigHomebrew"; /* 12 + 18 = 30 (without '/') */
    const char *ascii31 = "My homebrews/AwesomeBigHomebrews"; /* 12 + 19 = 31 (without '/') */
    TEST_ASSERT_EQ_INT(&st, sc_validate_physical_path(ascii30, strlen(ascii30)), 1,
                       "ASCII 30 path must be valid");
    TEST_ASSERT_EQ_INT(&st, sc_validate_physical_path(ascii31, strlen(ascii31)), 1,
                       "ASCII 31 path must be valid");

    /* 2. Physical path byte boundaries: 254, 255, 256 */
    char p254[255], p255[256], p256[257];
    memset(p254, 'a', 254); p254[254] = '\0';
    memset(p255, 'b', 255); p255[255] = '\0';
    memset(p256, 'c', 256); p256[256] = '\0';
    TEST_ASSERT_EQ_INT(&st, sc_validate_physical_path(p254, 254), 1,
                       "254-byte path must be valid");
    TEST_ASSERT_EQ_INT(&st, sc_validate_physical_path(p255, 255), 1,
                       "255-byte path must be valid");
    TEST_ASSERT_EQ_INT(&st, sc_validate_physical_path(p256, 256), 0,
                       "256-byte path must be rejected");
    TEST_ASSERT_EQ_INT(&st, sc_validate_physical_path("", 0), 0,
                       "empty path must be rejected");

    /* 3. Valid UTF-8 (accented Latin and CJK) */
    const char *pt = "A\xC3\xA7\xC3\xA3o"; /* Ação */
    const char *ja = "\xE3\x82\xAB\xE3\x83\xA9\xE3\x83\x95\xE3\x83\xAB"; /* カラフル */
    TEST_ASSERT_EQ_INT(&st, sc_validate_physical_path(pt, strlen(pt)), 1,
                       "valid accented UTF-8 must pass");
    TEST_ASSERT_EQ_INT(&st, sc_validate_physical_path(ja, strlen(ja)), 1,
                       "valid CJK UTF-8 must pass");

    /* 4. Invalid / incomplete UTF-8 sequences */
    const char bad_lead[] = "\xFF\xFE";
    const char bad_trunc[] = "abc\xE3\x82";
    const char bad_overlong[] = "\xC0\xAF";
    const char bad_surrogate[] = "\xED\xA0\x80";
    const char bad_cont[] = "\x80" "abc";
    TEST_ASSERT_EQ_INT(&st, sc_validate_physical_path(bad_lead, 2), 0,
                       "invalid lead bytes must fail");
    TEST_ASSERT_EQ_INT(&st, sc_validate_physical_path(bad_trunc, 5), 0,
                       "truncated UTF-8 sequence must fail");
    TEST_ASSERT_EQ_INT(&st, sc_validate_physical_path(bad_overlong, 2), 0,
                       "overlong UTF-8 must fail");
    TEST_ASSERT_EQ_INT(&st, sc_validate_physical_path(bad_surrogate, 3), 0,
                       "UTF-16 surrogate in UTF-8 must fail");
    TEST_ASSERT_EQ_INT(&st, sc_validate_physical_path(bad_cont, 4), 0,
                       "stray continuation byte must fail");

    /* 5. Truncation never splits UTF-8 & colliding labels keep distinct keys */
    char lbl[8]; /* max 7 bytes + NUL */
    size_t written = sc_utf8_truncate_label(lbl, sizeof(lbl), ja, strlen(ja));
    TEST_ASSERT_EQ_INT(&st, (int)written, 6,
                       "CJK truncation to 7 bytes must stop at 2 chars (6 bytes)");
    TEST_ASSERT_EQ_INT(&st, sc_utf8_is_valid(lbl, written), 1,
                       "truncated label must remain valid UTF-8");

    const char *full_a = "CategoriaMuitoLongaAlpha";
    const char *full_b = "CategoriaMuitoLongaBeta";
    char trunc_a[16], trunc_b[16];
    sc_utf8_truncate_label(trunc_a, sizeof(trunc_a), full_a, strlen(full_a));
    sc_utf8_truncate_label(trunc_b, sizeof(trunc_b), full_b, strlen(full_b));
    TEST_ASSERT_EQ_STR(&st, trunc_a, trunc_b,
                       "colliding prefixes produce same truncated label");
    TEST_ASSERT_EQ_INT(&st, sc_bytes_equal(full_a, strlen(full_a), full_b, strlen(full_b)), 0,
                       "full physical paths remain distinct despite label collision");

    return test_finish("path", &st);
}
