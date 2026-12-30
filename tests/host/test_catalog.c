#include <stdio.h>
#include <string.h>
#include "test_runner.h"
#include "catalog_rules.h"

static void test_prefix_and_identity(TestState *st)
{
    TEST_ASSERT_EQ_INT(st, (int)sc_sort_prefix_len("00Games", 7), 2, "00 prefix valid");
    TEST_ASSERT_EQ_INT(st, (int)sc_sort_prefix_len("99Z", 3), 2, "99 prefix valid");
    TEST_ASSERT_EQ_INT(st, (int)sc_sort_prefix_len("99", 2), 0, "digits only not valid prefix");
    TEST_ASSERT_EQ_INT(st, (int)sc_sort_prefix_len("1A", 2), 0, "single digit not valid prefix");
    TEST_ASSERT_EQ_INT(st, (int)sc_sort_prefix_len("RPG", 3), 0, "no digits keeps full name");

    ScCategoryInput inputs[] = {
        { SC_VOL_MS0, "CAT_01Action", 10, 1, 0 },
        { SC_VOL_MS0, "CAT_02Action", 20, 1, 0 },
        { SC_VOL_MS0, "CAT_action",   30, 1, 0 }, /* distinct case */
    };
    ScCategoryEntry out[8];
    size_t n = 0;
    ScProjectionStatus status = sc_project_catalog(SC_VOL_MS0, 1, 1, 0, "Uncat", inputs, 3, out, 8, &n);
    TEST_ASSERT_EQ_INT(st, status, SC_PROJ_OK, "prefix projection ok");
    TEST_ASSERT_EQ_INT(st, (int)n, 3, "distinct keys must not merge");
    TEST_ASSERT_EQ_STR(st, out[0].key, "01Action", "key keeps XX prefix");
    TEST_ASSERT_EQ_STR(st, out[0].display_name, "Action", "display strips valid XX when sorted");
    TEST_ASSERT_EQ_STR(st, out[1].key, "02Action", "02Action kept separate from 01Action");
    TEST_ASSERT_EQ_STR(st, out[2].key, "action", "lowercase key kept separate");
}

static void test_union_and_volume_isolation(TestState *st)
{
    ScCategoryInput inputs[] = {
        { SC_VOL_MS0, "RPG", 100, 0, 0 },
        { SC_VOL_MS0, "RPG", 250, 0, 0 }, /* same volume, newer mtime */
        { SC_VOL_EF0, "RPG", 999, 0, 0 }, /* different volume, must not affect ms0 */
    };
    ScCategoryEntry out[8];
    size_t n = 0;
    sc_project_catalog(SC_VOL_MS0, 1, 0, 1, "Sem categoria", inputs, 3, out, 8, &n);
    TEST_ASSERT_EQ_INT(st, (int)n, 2, "ms0 merges duplicate RPG + adds Uncategorized");
    TEST_ASSERT_EQ_STR(st, out[0].key, "RPG", "RPG first");
    TEST_ASSERT_EQ_INT(st, (int)out[0].mtime, 250, "union keeps max mtime within same volume");
    TEST_ASSERT_EQ_INT(st, out[1].is_uncategorized, 1, "uncategorized always last");
}

static void test_tie_break_and_zero_date(TestState *st)
{
    ScCategoryInput inputs[] = {
        { SC_VOL_MS0, "Beta",  500, 0, 0 },
        { SC_VOL_MS0, "Alpha", 500, 0, 0 }, /* tie mtime */
        { SC_VOL_MS0, "Zero",    0, 0, 0 }, /* unavailable mtime */
    };
    ScCategoryEntry out[8];
    size_t n = 0;
    sc_project_catalog(SC_VOL_MS0, 1, 0, 1, "Uncat", inputs, 3, out, 8, &n);
    TEST_ASSERT_EQ_INT(st, (int)n, 4, "no tied item suppressed");
    TEST_ASSERT_EQ_STR(st, out[0].key, "Alpha", "tie-break ascending bytes");
    TEST_ASSERT_EQ_STR(st, out[1].key, "Beta", "tie-break second item");
    TEST_ASSERT_EQ_STR(st, out[2].key, "Zero", "zero date after valid dates");
    TEST_ASSERT_EQ_INT(st, out[3].is_uncategorized, 1, "uncategorized still last");
}

static void test_capacity_boundaries(TestState *st)
{
    static char names[33][8];
    ScCategoryInput inputs[33];
    ScCategoryEntry out[40];
    size_t n = 0;

    for (int i = 0; i < 33; i++) {
        snprintf(names[i], sizeof(names[i]), "C%02d", i + 1);
        inputs[i].volume = SC_VOL_MS0;
        inputs[i].raw_name = names[i];
        inputs[i].mtime = (uint64_t)(i + 1);
        inputs[i].has_prefix_mode = 0;
        inputs[i].is_uncategorized = 0;
    }

    TEST_ASSERT_EQ_INT(st, sc_project_catalog(SC_VOL_MS0, 1, 1, 0, "U", inputs, 0, out, 40, &n),
                       SC_PROJ_OK, "0 categories ok");
    TEST_ASSERT_EQ_INT(st, (int)n, 0, "0 count");

    TEST_ASSERT_EQ_INT(st, sc_project_catalog(SC_VOL_MS0, 1, 1, 0, "U", inputs, 8, out, 40, &n),
                       SC_PROJ_OK, "8 categories ok");
    TEST_ASSERT_EQ_INT(st, sc_project_catalog(SC_VOL_MS0, 1, 1, 0, "U", inputs, 9, out, 40, &n),
                       SC_PROJ_OK, "9 categories ok");

    TEST_ASSERT_EQ_INT(st, sc_project_catalog(SC_VOL_MS0, 1, 1, 1, "U", inputs, 31, out, 40, &n),
                       SC_PROJ_OK, "31 + uncat = 32 ok");
    TEST_ASSERT_EQ_INT(st, (int)n, 32, "31 + uncat yields 32");
    TEST_ASSERT_EQ_INT(st, out[31].is_uncategorized, 1, "uncat at slot 32");

    TEST_ASSERT_EQ_INT(st, sc_project_catalog(SC_VOL_MS0, 1, 1, 0, "U", inputs, 32, out, 40, &n),
                       SC_PROJ_OK, "32 without uncat ok");

    TEST_ASSERT_EQ_INT(st, sc_project_catalog(SC_VOL_MS0, 1, 1, 1, "U", inputs, 32, out, 40, &n),
                       SC_PROJ_FALLBACK_NATIVE, "32 + uncat = 33 falls back to native");
    TEST_ASSERT_EQ_INT(st, (int)n, 0, "fallback returns empty partial count");

    TEST_ASSERT_EQ_INT(st, sc_project_catalog(SC_VOL_MS0, 1, 1, 0, "U", inputs, 33, out, 40, &n),
                       SC_PROJ_FALLBACK_NATIVE, "33 falls back to native");
}

int main(void)
{
    TestState st = {0, 0};
    test_prefix_and_identity(&st);
    test_union_and_volume_isolation(&st);
    test_tie_break_and_zero_date(&st);
    test_capacity_boundaries(&st);
    return test_finish("catalog", &st);
}
