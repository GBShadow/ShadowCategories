#include "profile_rules.h"

ScFwProfile sc_resolve_fw_profile(uint32_t devkit)
{
    if (devkit == 0x06020010u) {
        return SC_FW_620;
    }
    if (devkit >= 0x06030010u && devkit < 0x06040010u) {
        return SC_FW_630;
    }
    if (devkit >= 0x06060010u && devkit < 0x06070010u) {
        return SC_FW_660;
    }
    return SC_FW_UNSUPPORTED;
}

int sc_validate_patch_group(
    uint32_t text_addr,
    uint32_t text_size,
    const ScOpcodeCheck *checks,
    size_t check_count,
    uint32_t (*read_word)(void *ctx, uint32_t addr),
    void *ctx)
{
    if (text_addr == 0 || text_size == 0 || !checks || check_count == 0 || !read_word) {
        return 0;
    }

    for (size_t i = 0; i < check_count; i++) {
        uint32_t off = checks[i].offset;
        if (off > text_size || text_size - off < 4u) {
            return 0;
        }
        uint32_t word = read_word(ctx, text_addr + off);
        if ((word & checks[i].expected_mask) != checks[i].expected_value) {
            return 0;
        }
    }

    return 1;
}
