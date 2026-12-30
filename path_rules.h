#ifndef PATH_RULES_H_
#define PATH_RULES_H_

#include <stddef.h>
#include <stdint.h>

#define SC_MAX_PHYSICAL_PATH_BYTES 255u

/* Returns 1 if buf[0..len-1] is valid UTF-8 with no embedded NUL byte. */
int sc_utf8_is_valid(const char *buf, size_t len);

/* Decodes one UTF-8 code point from buf[0..len-1].
 * Returns byte length (1..4) on success, or 0 on invalid/incomplete sequence. */
size_t sc_utf8_decode_one(const char *buf, size_t len, uint32_t *out_cp);

/* Validates a physical path (excluding NUL terminator).
 * Must be non-empty, <= 255 bytes, and valid UTF-8. */
int sc_validate_physical_path(const char *path, size_t len);

/* Copies a valid UTF-8 prefix of src[0..src_len-1] fitting in dst_cap - 1 bytes
 * without splitting any multi-byte UTF-8 code point.
 * Always NUL-terminates dst when dst_cap > 0.
 * Returns number of bytes written (excluding NUL). */
size_t sc_utf8_truncate_label(char *dst, size_t dst_cap, const char *src, size_t src_len);

/* Exact byte-wise equality check for physical keys/paths. */
int sc_bytes_equal(const char *a, size_t a_len, const char *b, size_t b_len);

#endif /* PATH_RULES_H_ */
