#ifndef FILTER_RULES_H_
#define FILTER_RULES_H_

#include <stddef.h>

/* Matches candidate basename exactly against any non-empty line in filter_buf[0..filter_len-1].
 * Rules:
 * - Handles LF, CRLF, CR, empty lines, and optional trailing LF.
 * - Does not read past filter_len (safe when buffer is not NUL-terminated).
 * - If filter_buf is NULL, filter_len is 0, or complete_read is 0 (partial/incomplete read),
 *   returns 0 (hides nothing).
 * - Exact byte-wise comparison including extension when present; prefixes do not match. */
int sc_filter_match_exact(
    const char *filter_buf,
    size_t filter_len,
    int complete_read,
    const char *candidate,
    size_t candidate_len);

#endif /* FILTER_RULES_H_ */
