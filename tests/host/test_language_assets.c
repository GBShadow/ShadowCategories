#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "test_runner.h"
#include "language_rules.h"

static char *read_entire_file(const char *path, size_t *out_len)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        return NULL;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return NULL;
    }
    long sz = ftell(fp);
    if (sz < 0 || fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return NULL;
    }
    char *buf = (char *)malloc((size_t)sz + 1u);
    if (!buf) {
        fclose(fp);
        return NULL;
    }
    size_t nread = fread(buf, 1, (size_t)sz, fp);
    fclose(fp);
    if (nread != (size_t)sz) {
        free(buf);
        return NULL;
    }
    buf[sz] = '\0';
    *out_len = nread;
    return buf;
}

static void check_catalog(TestState *st, const char *path, const char *label)
{
    size_t len = 0;
    char *data = read_entire_file(path, &len);
    TEST_ASSERT(st, data != NULL, label);
    if (!data) {
        return;
    }
    ScLangSnapshot snap;
    ScLangStatus status = sc_lang_parse_atomic(data, len, 1, 0, &snap);
    TEST_ASSERT_EQ_INT(st, status, SC_LANG_OK, label);
    if (status == SC_LANG_OK) {
        for (size_t i = 0; i < SC_LANG_ENTRY_COUNT; i++) {
            TEST_ASSERT(st, snap.entries[i][0] != '\0', "catalog entry must be non-empty");
        }
    }
    free(data);
}

int main(void)
{
    TestState st = {0, 0};
    check_catalog(&st, "lang/category_lite_en.txt", "en catalog valid UTF-8 no BOM, 21 entries");
    check_catalog(&st, "lang/category_lite_pt.txt", "pt catalog valid UTF-8 no BOM, 21 entries");
    return test_finish("language-assets", &st);
}
