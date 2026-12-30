#include <stdio.h>
#include <string.h>
#include "test_runner.h"
#include "language_rules.h"

static void build_lines(char *dst, size_t cap, size_t n_lines, const char *eol, int trailing_eol)
{
    size_t pos = 0;
    dst[0] = '\0';
    for (size_t i = 0; i < n_lines; i++) {
        int written = snprintf(dst + pos, cap - pos, "Line%u%s",
                               (unsigned)(i + 1),
                               (i + 1 < n_lines || trailing_eol) ? eol : "");
        if (written > 0) {
            pos += (size_t)written;
        }
    }
}

static void init_sentinel(ScLangSnapshot *s)
{
    memset(s, 0, sizeof(*s));
    for (size_t i = 0; i < SC_LANG_ENTRY_COUNT; i++) {
        snprintf(s->entries[i], sizeof(s->entries[i]), "FALLBACK_%u", (unsigned)(i + 1));
    }
}

int main(void)
{
    TestState st = {0, 0};
    char buf[8192];
    ScLangSnapshot snap;

    /* 1. Valid 21 entries with backslash escape */
    build_lines(buf, sizeof(buf), 21, "\n", 1);
    const char *with_esc = "First\\Second\n";
    char esc_buf[8192];
    size_t p = (size_t)snprintf(esc_buf, sizeof(esc_buf), "%s", with_esc);
    for (size_t i = 1; i < 21; i++) {
        p += (size_t)snprintf(esc_buf + p, sizeof(esc_buf) - p, "Entry%u\n", (unsigned)(i + 1));
    }
    init_sentinel(&snap);
    TEST_ASSERT_EQ_INT(&st, sc_lang_parse_atomic(esc_buf, strlen(esc_buf), 1, 0, &snap),
                       SC_LANG_OK, "valid 21 entries parse ok");
    TEST_ASSERT_EQ_STR(&st, snap.entries[0], "First\nSecond", "backslash converts to newline");
    TEST_ASSERT_EQ_STR(&st, snap.entries[20], "Entry21", "21st entry parsed");

    /* 2. BOM allowed for external (allow_bom=1), forbidden for embedded (allow_bom=0) */
    char bom_buf[8192];
    bom_buf[0] = '\xEF'; bom_buf[1] = '\xBB'; bom_buf[2] = '\xBF';
    build_lines(bom_buf + 3, sizeof(bom_buf) - 3, 21, "\r\n", 0);
    init_sentinel(&snap);
    TEST_ASSERT_EQ_INT(&st, sc_lang_parse_atomic(bom_buf, 3 + strlen(bom_buf + 3), 1, 0, &snap),
                       SC_LANG_ERR_BOM_FORBIDDEN, "embedded rejects BOM");
    TEST_ASSERT_EQ_STR(&st, snap.entries[0], "FALLBACK_1", "fallback untouched after BOM error");

    init_sentinel(&snap);
    TEST_ASSERT_EQ_INT(&st, sc_lang_parse_atomic(bom_buf, 3 + strlen(bom_buf + 3), 1, 1, &snap),
                       SC_LANG_OK, "external accepts BOM + CRLF without trailing LF");
    TEST_ASSERT_EQ_STR(&st, snap.entries[0], "Line1", "BOM stripped cleanly");

    /* 3. 0-2 bytes, 20 lines, 22 lines leave fallback completely intact */
    init_sentinel(&snap);
    TEST_ASSERT_EQ_INT(&st, sc_lang_parse_atomic("ab", 2, 1, 1, &snap),
                       SC_LANG_ERR_EMPTY_OR_SHORT, "2-byte file rejected");
    TEST_ASSERT_EQ_STR(&st, snap.entries[0], "FALLBACK_1", "fallback intact on short file");

    build_lines(buf, sizeof(buf), 20, "\n", 1);
    init_sentinel(&snap);
    TEST_ASSERT_EQ_INT(&st, sc_lang_parse_atomic(buf, strlen(buf), 1, 1, &snap),
                       SC_LANG_ERR_WRONG_COUNT, "20 lines rejected");
    TEST_ASSERT_EQ_STR(&st, snap.entries[0], "FALLBACK_1", "fallback intact on 20 lines");

    build_lines(buf, sizeof(buf), 22, "\n", 1);
    init_sentinel(&snap);
    TEST_ASSERT_EQ_INT(&st, sc_lang_parse_atomic(buf, strlen(buf), 1, 1, &snap),
                       SC_LANG_ERR_WRONG_COUNT, "22 lines rejected");
    TEST_ASSERT_EQ_STR(&st, snap.entries[20], "FALLBACK_21", "fallback intact on 22 lines");

    /* 4. Line > 255 bytes and invalid UTF-8 rejected atomically */
    char long_buf[8192];
    memset(long_buf, 'x', 256);
    long_buf[256] = '\n';
    build_lines(long_buf + 257, sizeof(long_buf) - 257, 20, "\n", 1);
    init_sentinel(&snap);
    TEST_ASSERT_EQ_INT(&st, sc_lang_parse_atomic(long_buf, strlen(long_buf), 1, 1, &snap),
                       SC_LANG_ERR_LINE_TOO_LONG, "256-byte line rejected");
    TEST_ASSERT_EQ_STR(&st, snap.entries[0], "FALLBACK_1", "fallback intact on long line");

    char utf8_buf[8192];
    p = (size_t)snprintf(utf8_buf, sizeof(utf8_buf), "Bad\xFF\xFE\n");
    for (size_t i = 1; i < 21; i++) {
        p += (size_t)snprintf(utf8_buf + p, sizeof(utf8_buf) - p, "Entry%u\n", (unsigned)(i + 1));
    }
    init_sentinel(&snap);
    TEST_ASSERT_EQ_INT(&st, sc_lang_parse_atomic(utf8_buf, strlen(utf8_buf), 1, 1, &snap),
                       SC_LANG_ERR_INVALID_UTF8, "invalid UTF-8 rejected");
    TEST_ASSERT_EQ_STR(&st, snap.entries[0], "FALLBACK_1", "fallback intact on invalid UTF-8");

    /* 5. Incomplete read and out-of-range language id */
    build_lines(buf, sizeof(buf), 21, "\n", 1);
    init_sentinel(&snap);
    TEST_ASSERT_EQ_INT(&st, sc_lang_parse_atomic(buf, strlen(buf), 0, 1, &snap),
                       SC_LANG_ERR_INCOMPLETE_READ, "incomplete read rejected");
    TEST_ASSERT_EQ_STR(&st, snap.entries[0], "FALLBACK_1", "fallback intact on incomplete read");

    TEST_ASSERT_EQ_INT(&st, sc_lang_resolve_index(-1, 12, 1), 1, "negative lang id falls back");
    TEST_ASSERT_EQ_INT(&st, sc_lang_resolve_index(12, 12, 1), 1, "out-of-range lang id falls back");
    TEST_ASSERT_EQ_INT(&st, sc_lang_resolve_index(7, 12, 1), 7, "pt (7) resolves cleanly");

    return test_finish("language", &st);
}
