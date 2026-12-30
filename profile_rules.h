#ifndef PROFILE_RULES_H_
#define PROFILE_RULES_H_

#include <stddef.h>
#include <stdint.h>

typedef enum {
    SC_FW_UNSUPPORTED = -1,
    SC_FW_620 = 0,
    SC_FW_630 = 1,
    SC_FW_660 = 2
} ScFwProfile;

typedef struct {
    uint32_t offset;
    uint32_t expected_mask;
    uint32_t expected_value;
} ScOpcodeCheck;

/* Maps PSP devkit version to a supported patch profile, or SC_FW_UNSUPPORTED. */
ScFwProfile sc_resolve_fw_profile(uint32_t devkit);

/* Validates module bounds and every expected opcode BEFORE any patch write.
 * read_word(ctx, addr) reads one 32-bit word at addr.
 * Returns 1 if ALL checks pass (safe to apply patches), or 0 otherwise. */
int sc_validate_patch_group(
    uint32_t text_addr,
    uint32_t text_size,
    const ScOpcodeCheck *checks,
    size_t check_count,
    uint32_t (*read_word)(void *ctx, uint32_t addr),
    void *ctx);

#endif /* PROFILE_RULES_H_ */
