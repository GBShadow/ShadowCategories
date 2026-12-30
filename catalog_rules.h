#ifndef CATALOG_RULES_H_
#define CATALOG_RULES_H_

#include <stddef.h>
#include <stdint.h>

#define SC_MAX_FOLDER_CATEGORIES 32u

typedef enum {
    SC_VOL_MS0 = 0,
    SC_VOL_EF0 = 1
} ScVolume;

typedef struct {
    int volume;
    const char *raw_name;      /* Exact physical directory name (bytes) */
    uint64_t mtime;            /* Valid mtime or 0 if unavailable */
    int has_prefix_mode;       /* 1 when CAT_ prefix mode is active */
    int is_uncategorized;      /* 1 for explicit Uncategorized sentinel */
} ScCategoryInput;

typedef struct {
    int volume;
    const char *key;           /* Exact physical key (CAT_ stripped only in prefix mode) */
    const char *display_name;  /* Display label (XX stripped only when sort enabled & valid XX) */
    uint64_t mtime;            /* Max valid mtime across merged roots, or 0 */
    int is_uncategorized;      /* 1 for Uncategorized entry (always last) */
} ScCategoryEntry;

typedef enum {
    SC_PROJ_OK = 0,
    SC_PROJ_FALLBACK_NATIVE = 1
} ScProjectionStatus;

typedef struct {
    ScProjectionStatus status;
    size_t count;
    ScCategoryEntry *entries;
} ScCatalogProjection;

/* Checks if name starts with two ASCII digits followed by at least 1 byte of text.
 * Returns 2 if valid sort prefix (so caller can skip 2 bytes), or 0 otherwise. */
size_t sc_sort_prefix_len(const char *name, size_t len);

/* Projects candidate categories for a single target volume:
 * - Filters to target_volume
 * - Exact byte-wise union by canonical key (preserves case, accents, XX)
 * - Union mtime = maximum mtime across merged roots (0 stays 0)
 * - Sort by name (catsort=1): lexicographical byte order ascending
 * - Sort by date (catsort=0): mtime descending, tie-break by key bytes ascending
 * - Uncategorized always placed last when include_uncategorized=1
 * - If total visible entries > SC_MAX_FOLDER_CATEGORIES (32) in folder_mode,
 *   returns SC_PROJ_FALLBACK_NATIVE with no partial list.
 * Caller provides out_entries buffer with capacity out_cap. */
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
    size_t *out_count);

#endif /* CATALOG_RULES_H_ */
