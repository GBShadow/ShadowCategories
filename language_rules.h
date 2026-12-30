#ifndef LANGUAGE_RULES_H_
#define LANGUAGE_RULES_H_

#include <stddef.h>

#define SC_LANG_ENTRY_COUNT 21u
#define SC_LANG_MAX_LINE_BYTES 255u

typedef struct {
    char entries[SC_LANG_ENTRY_COUNT][SC_LANG_MAX_LINE_BYTES + 1u];
} ScLangSnapshot;

typedef enum {
    SC_LANG_OK = 0,
    SC_LANG_ERR_EMPTY_OR_SHORT = 1,
    SC_LANG_ERR_INCOMPLETE_READ = 2,
    SC_LANG_ERR_BOM_FORBIDDEN = 3,
    SC_LANG_ERR_LINE_TOO_LONG = 4,
    SC_LANG_ERR_INVALID_UTF8 = 5,
    SC_LANG_ERR_EMPTY_ENTRY = 6,
    SC_LANG_ERR_WRONG_COUNT = 7
} ScLangStatus;

/* Parses a complete translation file into out_snap atomically:
 * - On any error, out_snap is NOT modified (caller keeps embedded fallback intact).
 * - Requires exactly 21 non-empty lines, each <= 255 bytes before '\' -> '\n' conversion.
 * - Accepts LF, CRLF, optional trailing LF.
 * - Preserves backslash '\' as newline escape ('\n').
 * - Validates strict UTF-8 on every line.
 * - UTF-8 BOM (EF BB BF) is permitted only when allow_bom=1 (external files), never when 0 (embedded). */
ScLangStatus sc_lang_parse_atomic(
    const char *buf,
    size_t len,
    int complete_read,
    int allow_bom,
    ScLangSnapshot *out_snap);

/* Maps an XMB language id into [0..lang_count-1], or returns fallback_idx (1 = "en") if out of range. */
int sc_lang_resolve_index(int lang_id, int lang_count, int fallback_idx);

#endif /* LANGUAGE_RULES_H_ */
