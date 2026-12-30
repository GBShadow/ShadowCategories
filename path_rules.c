#include "path_rules.h"
#include <string.h>

size_t sc_utf8_decode_one(const char *buf, size_t len, uint32_t *out_cp)
{
    const unsigned char *s = (const unsigned char *)buf;
    if (!buf || len == 0) {
        return 0;
    }

    unsigned char b0 = s[0];
    if (b0 == 0x00) {
        return 0;
    }
    if (b0 < 0x80) {
        if (out_cp) {
            *out_cp = b0;
        }
        return 1;
    }
    if ((b0 & 0xE0) == 0xC0) {
        if (len < 2 || b0 < 0xC2) {
            return 0;
        }
        unsigned char b1 = s[1];
        if ((b1 & 0xC0) != 0x80) {
            return 0;
        }
        if (out_cp) {
            *out_cp = ((uint32_t)(b0 & 0x1F) << 6) | (uint32_t)(b1 & 0x3F);
        }
        return 2;
    }
    if ((b0 & 0xF0) == 0xE0) {
        if (len < 3) {
            return 0;
        }
        unsigned char b1 = s[1];
        unsigned char b2 = s[2];
        if ((b1 & 0xC0) != 0x80 || (b2 & 0xC0) != 0x80) {
            return 0;
        }
        uint32_t cp = ((uint32_t)(b0 & 0x0F) << 12) |
                      ((uint32_t)(b1 & 0x3F) << 6) |
                      (uint32_t)(b2 & 0x3F);
        if (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF)) {
            return 0;
        }
        if (out_cp) {
            *out_cp = cp;
        }
        return 3;
    }
    if ((b0 & 0xF8) == 0xF0) {
        if (len < 4 || b0 > 0xF4) {
            return 0;
        }
        unsigned char b1 = s[1];
        unsigned char b2 = s[2];
        unsigned char b3 = s[3];
        if ((b1 & 0xC0) != 0x80 || (b2 & 0xC0) != 0x80 || (b3 & 0xC0) != 0x80) {
            return 0;
        }
        uint32_t cp = ((uint32_t)(b0 & 0x07) << 18) |
                      ((uint32_t)(b1 & 0x3F) << 12) |
                      ((uint32_t)(b2 & 0x3F) << 6) |
                      (uint32_t)(b3 & 0x3F);
        if (cp < 0x10000 || cp > 0x10FFFF) {
            return 0;
        }
        if (out_cp) {
            *out_cp = cp;
        }
        return 4;
    }
    return 0;
}

int sc_utf8_is_valid(const char *buf, size_t len)
{
    size_t pos = 0;
    if (!buf) {
        return 0;
    }
    while (pos < len) {
        size_t step = sc_utf8_decode_one(buf + pos, len - pos, NULL);
        if (step == 0) {
            return 0;
        }
        pos += step;
    }
    return 1;
}

int sc_validate_physical_path(const char *path, size_t len)
{
    if (!path || len == 0 || len > SC_MAX_PHYSICAL_PATH_BYTES) {
        return 0;
    }
    return sc_utf8_is_valid(path, len);
}

size_t sc_utf8_truncate_label(char *dst, size_t dst_cap, const char *src, size_t src_len)
{
    size_t pos = 0;
    if (!dst || dst_cap == 0) {
        return 0;
    }
    if (!src || dst_cap == 1) {
        dst[0] = '\0';
        return 0;
    }
    size_t limit = dst_cap - 1;
    while (pos < src_len) {
        size_t step = sc_utf8_decode_one(src + pos, src_len - pos, NULL);
        if (step == 0 || pos + step > limit) {
            break;
        }
        memcpy(dst + pos, src + pos, step);
        pos += step;
    }
    dst[pos] = '\0';
    return pos;
}

int sc_bytes_equal(const char *a, size_t a_len, const char *b, size_t b_len)
{
    if (a_len != b_len) {
        return 0;
    }
    if (a_len == 0) {
        return 1;
    }
    if (!a || !b) {
        return 0;
    }
    return memcmp(a, b, a_len) == 0;
}
