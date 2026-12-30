#include "filter_rules.h"
#include <string.h>

int sc_filter_match_exact(
    const char *filter_buf,
    size_t filter_len,
    int complete_read,
    const char *candidate,
    size_t candidate_len)
{
    if (!filter_buf || filter_len == 0 || !complete_read || !candidate || candidate_len == 0) {
        return 0;
    }

    size_t pos = 0;
    while (pos < filter_len) {
        size_t start = pos;
        while (pos < filter_len && filter_buf[pos] != '\n' && filter_buf[pos] != '\r') {
            pos++;
        }
        size_t line_len = pos - start;
        if (line_len > 0 && line_len == candidate_len &&
            memcmp(filter_buf + start, candidate, line_len) == 0) {
            return 1;
        }
        while (pos < filter_len && (filter_buf[pos] == '\n' || filter_buf[pos] == '\r')) {
            pos++;
        }
    }
    return 0;
}
