#include "catalog_rules.h"
#include <string.h>

static int is_ascii_digit(char c)
{
    return c >= '0' && c <= '9';
}

size_t sc_sort_prefix_len(const char *name, size_t len)
{
    if (!name || len < 3) {
        return 0;
    }
    if (is_ascii_digit(name[0]) && is_ascii_digit(name[1])) {
        return 2;
    }
    return 0;
}

static int byte_cmp(const char *a, const char *b)
{
    const unsigned char *ua = (const unsigned char *)a;
    const unsigned char *ub = (const unsigned char *)b;
    while (*ua && *ua == *ub) {
        ua++;
        ub++;
    }
    return (int)*ua - (int)*ub;
}

static const char *canonical_key(const ScCategoryInput *in)
{
    if (in->is_uncategorized) {
        return in->raw_name ? in->raw_name : "";
    }
    if (in->has_prefix_mode && in->raw_name && strncmp(in->raw_name, "CAT_", 4) == 0) {
        return in->raw_name + 4;
    }
    return in->raw_name ? in->raw_name : "";
}

static int entry_less(const ScCategoryEntry *a, const ScCategoryEntry *b, int catsort)
{
    if (a->is_uncategorized != b->is_uncategorized) {
        return a->is_uncategorized < b->is_uncategorized; /* uncategorized always last */
    }
    if (catsort) {
        return byte_cmp(a->key, b->key) < 0;
    }
    if (a->mtime != b->mtime) {
        return a->mtime > b->mtime; /* newest first */
    }
    return byte_cmp(a->key, b->key) < 0; /* deterministic tie-break */
}

ScProjectionStatus sc_project_catalog(
    int target_volume,
    int folder_mode,
    int catsort,
    int include_uncategorized,
    const char *uncat_label,
    const ScCategoryInput *inputs,
    size_t input_count,
    ScCategoryEntry *out_entries,
    size_t out_cap,
    size_t *out_count)
{
    size_t count = 0;

    if (!out_count) {
        return SC_PROJ_FALLBACK_NATIVE;
    }
    *out_count = 0;

    for (size_t i = 0; i < input_count; i++) {
        if (inputs[i].volume != target_volume || inputs[i].is_uncategorized) {
            continue;
        }
        const char *key = canonical_key(&inputs[i]);
        if (!key[0]) {
            continue;
        }

        /* Merge if exact byte-wise key already exists in this volume */
        size_t found = count;
        for (size_t j = 0; j < count; j++) {
            if (byte_cmp(out_entries[j].key, key) == 0) {
                found = j;
                break;
            }
        }
        if (found < count) {
            if (inputs[i].mtime > out_entries[found].mtime) {
                out_entries[found].mtime = inputs[i].mtime;
            }
            continue;
        }

        if (count >= out_cap) {
            return SC_PROJ_FALLBACK_NATIVE;
        }

        size_t skip = 0;
        if (catsort) {
            skip = sc_sort_prefix_len(key, strlen(key));
        }

        out_entries[count].volume = target_volume;
        out_entries[count].key = key;
        out_entries[count].display_name = key + skip;
        out_entries[count].mtime = inputs[i].mtime;
        out_entries[count].is_uncategorized = 0;
        count++;
    }

    if (include_uncategorized) {
        if (count >= out_cap) {
            return SC_PROJ_FALLBACK_NATIVE;
        }
        out_entries[count].volume = target_volume;
        out_entries[count].key = uncat_label ? uncat_label : "";
        out_entries[count].display_name = uncat_label ? uncat_label : "";
        out_entries[count].mtime = 0;
        out_entries[count].is_uncategorized = 1;
        count++;
    }

    if (folder_mode && count > SC_MAX_FOLDER_CATEGORIES) {
        *out_count = 0;
        return SC_PROJ_FALLBACK_NATIVE;
    }

    /* Stable insertion sort (n <= 32 typically; deterministic and zero-alloc) */
    for (size_t i = 1; i < count; i++) {
        ScCategoryEntry tmp = out_entries[i];
        size_t j = i;
        while (j > 0 && entry_less(&tmp, &out_entries[j - 1], catsort)) {
            out_entries[j] = out_entries[j - 1];
            j--;
        }
        out_entries[j] = tmp;
    }

    *out_count = count;
    return SC_PROJ_OK;
}
