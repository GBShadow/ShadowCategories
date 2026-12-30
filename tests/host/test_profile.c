#include <stdint.h>
#include <string.h>
#include "test_runner.h"
#include "profile_rules.h"

typedef struct {
    uint32_t base;
    uint32_t words[64];
    int write_count;
} FakeMem;

static uint32_t fake_read_word(void *ctx, uint32_t addr)
{
    const FakeMem *m = (const FakeMem *)ctx;
    uint32_t idx = (addr - m->base) / 4u;
    if (addr < m->base || idx >= 64u) {
        return 0xDEADBEEFu;
    }
    return m->words[idx];
}

static int apply_guarded_patch(
    FakeMem *mem,
    uint32_t text_size,
    const ScOpcodeCheck *checks,
    size_t check_count)
{
    if (!sc_validate_patch_group(mem->base, text_size, checks, check_count, fake_read_word, mem)) {
        return 0;
    }
    mem->words[0] = 0x00000000u;
    mem->write_count++;
    return 1;
}

int main(void)
{
    TestState st = {0, 0};

    /* 1. Known supported firmware profiles */
    TEST_ASSERT_EQ_INT(&st, sc_resolve_fw_profile(0x06020010u), SC_FW_620, "6.20 maps to FW_620");
    TEST_ASSERT_EQ_INT(&st, sc_resolve_fw_profile(0x06030510u), SC_FW_630, "6.35 maps to FW_630");
    TEST_ASSERT_EQ_INT(&st, sc_resolve_fw_profile(0x06060010u), SC_FW_660, "6.60 maps to FW_660");
    TEST_ASSERT_EQ_INT(&st, sc_resolve_fw_profile(0x06060110u), SC_FW_660, "6.61 maps to FW_660");

    /* 2. Unknown / unsupported firmware profiles */
    TEST_ASSERT_EQ_INT(&st, sc_resolve_fw_profile(0x00000000u), SC_FW_UNSUPPORTED, "0x0 unsupported");
    TEST_ASSERT_EQ_INT(&st, sc_resolve_fw_profile(0x05050010u), SC_FW_UNSUPPORTED, "5.50 unsupported");
    TEST_ASSERT_EQ_INT(&st, sc_resolve_fw_profile(0x06050010u), SC_FW_UNSUPPORTED, "6.50 unsupported");
    TEST_ASSERT_EQ_INT(&st, sc_resolve_fw_profile(0x06070010u), SC_FW_UNSUPPORTED, "6.70 unsupported");

    /* 3. Incomplete preconditions / out-of-bounds / mismatch produce ZERO writes */
    FakeMem mem;
    memset(&mem, 0, sizeof(mem));
    mem.base = 0x0A000000u;
    mem.words[0] = 0x24110007u; /* li s1, 7 */
    mem.words[1] = 0x2A420008u; /* slti v0, s2, 8 */
    mem.words[2] = 0x3C020A0Fu; /* lui v0, 0x0a0f */

    const ScOpcodeCheck checks[3] = {
        { 0u, 0xFFFFFFFFu, 0x24110007u },
        { 4u, 0xFFFFFFFFu, 0x2A420008u },
        { 8u, 0xFFFF0000u, 0x3C020000u },
    };

    TEST_ASSERT_EQ_INT(&st, sc_validate_patch_group(0u, 256u, checks, 3, fake_read_word, &mem), 0,
                       "NULL text_addr rejected");
    TEST_ASSERT_EQ_INT(&st, sc_validate_patch_group(mem.base, 8u, checks, 3, fake_read_word, &mem), 0,
                       "offset out of text_size rejected");

    /* Flip last opcode to simulate incompatible 6.6x module (M8) */
    mem.words[2] = 0x3C030A0Fu;
    TEST_ASSERT_EQ_INT(&st, apply_guarded_patch(&mem, 256u, checks, 3), 0,
                       "mismatched signature aborts patch group");
    TEST_ASSERT_EQ_INT(&st, mem.write_count, 0, "zero partial writes on mismatch");
    TEST_ASSERT_EQ_INT(&st, (int)mem.words[0], (int)0x24110007u, "original opcode untouched");

    /* 4. Valid profile passes and applies group cleanly */
    mem.words[2] = 0x3C020A0Fu;
    TEST_ASSERT_EQ_INT(&st, apply_guarded_patch(&mem, 256u, checks, 3), 1,
                       "valid signature approves patch group");
    TEST_ASSERT_EQ_INT(&st, mem.write_count, 1, "patch group applied once");

    return test_finish("profile", &st);
}
