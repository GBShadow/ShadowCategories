#include "language_rules.h"
#include "path_rules.h"
#include <string.h>

ScLangStatus sc_lang_parse_atomic(
    const char *buf,
    size_t len,
    int complete_read,
    int allow_bom,
    ScLangSnapshot *out_snap)
{
    ScLangSnapshot tmp;
    memset(&tmp, 0, sizeof(tmp));

    if (!out_snap) {
        return SC_LANG_ERR_EMPTY_OR_SHORT;
    }
    if (!complete_read) {
        return SC_LANG_ERR_INCOMPLETE_READ;
    }
    if (!buf || len < 3) {
        return SC_LANG_ERR_EMPTY_OR_SHORT;
    }

    size_t pos = 0;
    if ((unsigned char)buf[0] == 0xEF &&
        (unsigned char)buf[1] == 0xBB &&
        (unsigned char)buf[2] == 0xBF) {
        if (!allow_bom) {
            return SC_LANG_ERR_BOM_FORBIDDEN;
        }
        pos = 3;
    }

    size_t count = 0;
    while (pos < len) {
        size_t start = pos;
        while (pos < len && buf[pos] != '\n' && buf[pos] != '\r') {
            pos++;
        }
        size_t line_len = pos - start;

        /* Consume line ending (CRLF, LF, or CR) */
        int had_eol = 0;
        if (pos < len && buf[pos] == '\r') {
            pos++;
            had_eol = 1;
            if (pos < len && buf[pos] == '\n') {
                pos++;
            }
        } else if (pos < len && buf[pos] == '\n') {
            pos++;
            had_eol = 1;
        }

        /* Ignore single trailing empty region after final EOL */
        if (line_len == 0 && had_eol) {
            return SC_LANG_ERR_EMPTY_ENTRY;
        }
        if (line_len == 0) {
            continue;
        }
        if (count >= SC_LANG_ENTRY_COUNT) {
            return SC_LANG_ERR_WRONG_COUNT;
        }
        if (line_len > SC_LANG_MAX_LINE_BYTES) {
            return SC_LANG_ERR_LINE_TOO_LONG;
        }
        if (!sc_utf8_is_valid(buf + start, line_len)) {
            return SC_LANG_ERR_INVALID_UTF8;
        }

        for (size_t k = 0; k < line_len; k++) {
            char ch = buf[start + k];
            tmp.entries[count][k] = (ch == '\\') ? '\n' : ch;
        }
        tmp.entries[count][line_len] = '\0';
        count++;
    }

    if (count != SC_LANG_ENTRY_COUNT) {
        return SC_LANG_ERR_WRONG_COUNT;
    }

    memcpy(out_snap, &tmp, sizeof(tmp));
    return SC_LANG_OK;
}

int sc_lang_resolve_index(int lang_id, int lang_count, int fallback_idx)
{
    if (lang_id < 0 || lang_id >= lang_count) {
        return fallback_idx;
    }
    return lang_id;
}
