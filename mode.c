/*
 Game Categories Light v 1.3
 Copyright (C) 2011, Bubbletune

 This program is free software: you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation, either version 3 of the License, or
 (at your option) any later version.

 This program is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <pspsdk.h>
#include <pspkernel.h>
#include <psprtc.h>
#include "psppaf.h"
#include <string.h>
#include "categories_lite.h"
#include "vshitem.h"
#include "utils.h"
#include "catalog_rules.h"
#include "profile_rules.h"
#include "logger.h"
#include "config.h"

typedef struct {
    u32 addr;
    u32 opcode;
} ToggleCategoryPatch;

/* Function pointers */
static int (*CategorizeGame)(void *unk, int folder, int unk2);

/* Global variables */
extern char currfw[5];
int by_category_mode;
extern u32 text_addr_game, text_size_game;
//static void *GetSelectionArg;
static int active_folder_limit = 8;
static int folder_overflow_fallback = 0;
static u32 saved_folder_mode = 0;
static void *class_buffer = NULL;
static u32 tramp_write4[6] __attribute__((aligned(8)));
static u32 tramp_read12[6] __attribute__((aligned(8)));
extern char user_buffer[256];

Category *folder_list[2] = { NULL, NULL };

#define MAX_CACHED_CATS 64
static Category *cached_cats[MAX_CACHED_CATS];
static int cached_lens[MAX_CACHED_CATS];
static int cached_count = 0;
static Category *cached_head = NULL;
static u32 cached_sort = 0xFFFFFFFFu;
static int cached_raw_count = -1;
static int cached_location = -1;

static void ensure_category_cache(int location)
{
    Category *head = folder_list[location];
    int raw = CountCategories(folder_list, location);
    if (location == cached_location && head == cached_head &&
        raw == cached_raw_count && config.catsort == cached_sort) {
        return;
    }
    cached_location = location;
    cached_head = head;
    cached_raw_count = raw;
    cached_sort = config.catsort;
    cached_count = 0;

    Category *p = GetNextCategory(folder_list, NULL, location);
    while (p && cached_count < MAX_CACHED_CATS) {
        cached_cats[cached_count] = p;
        cached_lens[cached_count] = sce_paf_private_strlen(&p->name);
        cached_count++;
        p = GetNextCategory(folder_list, p, location);
    }
}

#ifdef BENCHMARK
extern u64 start_mtime;
u64 now_mtime;
double benchmark_result;
extern int display_flag;
#endif

static int (*scePafAddGameItems)(void *unk, int count, void *unk2);

/* Functions */
int CategorizeGamePatched(void *unk, int folder, int unk2)
{
    int base = patches.index[patch_index];
    u32 *array = (u32 *) *(u32 *) ((*(u32 *) (text_addr_game + patches.struct_addr[patch_index])) + ((u32) folder << 2));
    char *title = (char *) array[68 / 4];
    kprintf("called\n");
    ensure_category_cache(global_pos);

    /* Never write past active allocated buckets (SC-02 native fallback). */
    if (cached_raw_count > active_folder_limit) {
        return CategorizeGame(unk, -1, unk2);
    }

    for (int idx = 0; idx < cached_count; idx++) {
        Category *p = cached_cats[idx];
        char *name = &p->name;
        int len = cached_lens[idx];

        if (sce_paf_private_strncmp(name, title, len) == 0 && title[len] == '/') {
            return CategorizeGame(unk, base + idx, unk2);
        }
    }

    /* uncategorized */
    int fallback_idx = cached_count > 0 ? cached_count - 1 : 0;
    if (fallback_idx >= active_folder_limit) {
        fallback_idx = active_folder_limit - 1;
    }
    return CategorizeGame(unk, base + fallback_idx, unk2);
}

int scePafAddGameItemsPatched(void *unk, int count, void *unk2)
{
    kprintf("called, count: %i\n", count);
    if(count == 3) {
        int total = CountCategories(folder_list, global_pos);
        if (total > active_folder_limit) {
            return scePafAddGameItems(unk, count, unk2);
        }
        count = total;
    }
    return scePafAddGameItems(unk, count, unk2);
}

wchar_t* GetGameSubtitle(void *arg0 UNUSED, SfoInfo *sfo)
{
    const char *game_type;
    char subtitle[128];
    char firmware[5];
    char *sfofirm, *sfocat, *sfocode;

    sfofirm = patch_index ? sfo->sfo630.firmware : sfo->sfo620.firmware;
    sfocat = patch_index ? sfo->sfo630.category : sfo->sfo620.category;
    sfocode = patch_index ? sfo->sfo630.gamecode: sfo->sfo620.gamecode;

    kprintf("called\n");

    sce_paf_private_strcpy(firmware, sfofirm);

    if (sce_paf_private_strcmp(sfocat, "EG") == 0) {
        game_type = "PSN Game";

        if (sfofirm[0] == 0) {
            sce_paf_private_strcpy(firmware, "5.00");
        }
    } else if (sce_paf_private_strcmp(sfocat, "ME") == 0) {
        game_type = "PS1 Game";

        if (sfofirm[0] == 0) {
            sce_paf_private_strcpy(firmware, "3.03");
        }
    } else {
        if (sfocode[0] == 0 || sce_paf_private_strcmp(sfocode, "UCJS10041") == 0) {
            game_type = "Homebrew Game";
            sce_paf_private_strcpy(firmware, "2.71");
        } else {
            game_type = "Game";

            if (sfofirm[0] == 0) {
                sce_paf_private_strcpy(firmware, "1.00");
            }
        }
    }

    if (firmware[0] >= currfw[0] && firmware[2] >= currfw[2] && firmware[3] >= currfw[3]) {
        sce_paf_private_snprintf(subtitle, 128, "%s (requires %s)", game_type, firmware);
    } else {
        sce_paf_private_snprintf(subtitle, 128, "%s (for %s - %s)", game_type, firmware, currfw);
    }

#ifdef BENCHMARK
    sce_paf_private_snprintf(subtitle, 128, "Benchmark result: %.4f seconds", benchmark_result);
#endif

    kprintf("Returning %s\n", subtitle);
    gc_utf8_to_unicode((wchar_t*)user_buffer, subtitle);
    return (wchar_t*)user_buffer;
}

int ToggleCategoryMode(int mode);

void CheckFolderOverflowFallback(int location)
{
    int total = CountCategories(folder_list, location);
    u32 mode_addr = text_addr_game + patches.current_mode[patch_index] + 56u;

    if (total > active_folder_limit) {
        if (by_category_mode) {
            saved_folder_mode = _lw(mode_addr);
            folder_overflow_fallback = 1;
            ToggleCategoryMode(0);
            _sw(0u, mode_addr); /* MODE_ALL: native flat list fallback (SC-02) */
            kprintf("SC-02 fallback active: total=%i > limit=%i (saved_mode=%u)\n",
                    total, active_folder_limit, saved_folder_mode);
        }
    } else if (folder_overflow_fallback) {
        folder_overflow_fallback = 0;
        if (!by_category_mode) {
            ToggleCategoryMode(1);
            _sw(saved_folder_mode ? saved_folder_mode : (u32)patches.MODE_BY_EXPIRE_DATE[patch_index], mode_addr);
            kprintf("SC-02 fallback cleared: total=%i <= limit=%i\n", total, active_folder_limit);
        }
    }
}

wchar_t *GetCategoryTitle(int number)
{
    char *name;

#ifdef BENCHMARK
    if(!display_flag) {
        sceRtcGetCurrentTick(&now_mtime);
        benchmark_result = (double)(now_mtime - start_mtime) / sceRtcGetTickResolution();
        display_flag = 1;
    }
#endif

    kprintf("called, number: %i\n", number);
    ensure_category_cache(global_pos);

    if (cached_raw_count > active_folder_limit) {
        return NULL;
    }

    int idx = number - patches.index[patch_index];
    if (idx >= 0 && idx < cached_count) {
        Category *p = cached_cats[idx];
        name = &p->name;
        kprintf("Found category: %s\n", name);
        if(sce_paf_private_strncmp(&p->name, "CAT_", 4) == 0) {
            name += 4;
        }
        if(config.catsort && p->mtime != 1) {
            size_t skip = sc_sort_prefix_len(name, (size_t)sce_paf_private_strlen(name));
            gc_utf8_to_unicode((wchar_t *) user_buffer, name + skip);
        } else {
            gc_utf8_to_unicode((wchar_t *) user_buffer, name);
        }
        return (wchar_t *) user_buffer;
    }
    kprintf("Cannot find title\n");
    return NULL;
}

static uint32_t read_psp_word(void *ctx UNUSED, uint32_t addr)
{
    return _lw(addr);
}

static int HijackGameClass_66x(int items)
{
    u32 text_addr = text_addr_game;
    u32 text_end = text_addr + text_size_game;
    u32 original_addr = text_addr + 0x2E990;
    u32 orig_hi = (original_addr + 0x8000u) >> 16;
    u32 orig_lo = original_addr & 0xFFFFu;
    u32 end_off = 828u + (u32)(items * 12);
    int size = 816 + 12 + (items * 12);

    static const ScOpcodeCheck checks_661[] = {
        { 0x1AAC4u, 0xFFFFFFFFu, 0x24110007u },
        { 0x1AAFCu, 0xFFFFFFFFu, 0x24110007u },
        { 0x1AB68u, 0xFFFFFFFFu, 0x2650039Cu },
        { 0x1ABD8u, 0xFFFFFFFFu, 0x2650039Cu },
        { 0x1AF4Cu, 0xFFFFFFFFu, 0x2A420008u },
        { 0x1AFECu, 0xFFFFFFFFu, 0x2A420008u },
        { 0x1B174u, 0xFFFFFFFFu, 0x24110007u },
        { 0x0184Cu, 0xFFFF0000u, 0x3C020000u },
        { 0x01850u, 0xFC000000u, 0x08000000u },
        { 0x01854u, 0xFFFF0000u, 0xAC430000u },
        { 0x098D8u, 0xFFFF0000u, 0x3C020000u },
        { 0x098DCu, 0xFFFF0000u, 0x8C430000u },
    };

    /* Validate all expected 6.61 opcodes and bounds before modifying any instruction. */
    if (!sc_validate_patch_group(text_addr, text_size_game, checks_661, ITEMSOF(checks_661),
                                 read_psp_word, NULL)) {
        kprintf("HijackGameClass_66x: signature mismatch, skipping\n");
        return -1;
    }

    if (class_buffer) {
        sce_paf_private_free(class_buffer);
    }
    class_buffer = sce_paf_private_malloc(size);
    if (!class_buffer) {
        kprintf("HijackGameClass_66x: malloc(%i) failed\n", size);
        return -1;
    }
    sce_paf_private_memset(class_buffer, 0, size);
    *(void **)original_addr = class_buffer;

    /* Expand the 8 hardcoded bucket loops/bounds to `items`. */
    _sh((u16)(items - 1), text_addr + 0x1AAC4);
    _sh((u16)(items - 1), text_addr + 0x1AAFC);
    _sh((u16)end_off,     text_addr + 0x1AB68);
    _sh((u16)end_off,     text_addr + 0x1ABD8);
    _sh((u16)items,       text_addr + 0x1AF4C);
    _sh((u16)items,       text_addr + 0x1AFEC);
    _sh((u16)(items - 1), text_addr + 0x1B174);

    /* Redirect interior +4 write (preserving $v0) and +12 read. */
    u32 ret_write4 = (text_addr & 0xF0000000u) | ((_lw(text_addr + 0x01850) & 0x03FFFFFFu) << 2);
    u32 orig_lui_w4 = _lw(text_addr + 0x0184C);
    tramp_write4[0] = 0x3C010000u | orig_hi;            /* lui $at, orig_hi */
    tramp_write4[1] = 0x8C210000u | orig_lo;            /* lw  $at, orig_lo($at) */
    tramp_write4[2] = 0xAC230004u;                      /* sw  $v1, 4($at) */
    tramp_write4[3] = orig_lui_w4;                      /* lui $v0, orig_hi (restore) */
    tramp_write4[4] = 0x08000000u | ((ret_write4 & 0x0FFFFFFCu) >> 2);
    tramp_write4[5] = NOP_OPCODE;

    MAKE_JUMP(text_addr + 0x0184C, tramp_write4);
    _sw(NOP_OPCODE, text_addr + 0x01850);
    _sw(NOP_OPCODE, text_addr + 0x01854);

    u32 ret_read12 = text_addr + 0x098E0;
    tramp_read12[0] = 0x3C020000u | orig_hi;            /* lui $v0, orig_hi */
    tramp_read12[1] = 0x8C420000u | orig_lo;            /* lw  $v0, orig_lo($v0) */
    tramp_read12[2] = 0x8C43000Cu;                      /* lw  $v1, 12($v0) */
    tramp_read12[3] = 0x08000000u | ((ret_read12 & 0x0FFFFFFCu) >> 2);
    tramp_read12[4] = NOP_OPCODE;
    tramp_read12[5] = NOP_OPCODE;

    MAKE_JUMP(text_addr + 0x098D8, tramp_read12);
    _sw(NOP_OPCODE, text_addr + 0x098DC);

    /* Rewrite all `addiu rd, rs, orig_lo` references into `lw rd, orig_lo(rs)`. */
    u32 match = 0x24000000u | orig_lo;
    int patched = 0;
    for (u32 addr = text_addr; addr < text_end; addr += 4) {
        u32 read = _lw(addr);
        if ((read & 0xFC00FFFFu) == match) {
            if ((read & 0x03E00000u) && (read & 0x001F0000u)) {
                _sw((read & 0x03FFFFFFu) | 0x8C000000u, addr);
                patched++;
            }
        }
    }

    ClearCaches();
    kprintf("HijackGameClass_66x: ok, items=%i, size=%i, refs=%i, buf=%08X\n",
            items, size, patched, (u32)class_buffer);
    return 0;
}

void HijackGameClass(int items)
{
    if (patch_index == FW_660) {
        active_folder_limit = (HijackGameClass_66x(items) == 0) ? items : 8;
        return;
    }
    if (patch_index) {
        active_folder_limit = 8;
        return;
    }
    active_folder_limit = items;

    /* There's a class inside game_plugin_module that is way to small for
     all the crap we want to do. We need to take control of it to supply
     a buffer of the size we really want. */

    u32 text_addr = text_addr_game;
    u32 text_end = text_addr + text_size_game;
    int size = 816 + (items * 12);

    /* Allocate the buffer */
    if (class_buffer) {
        sce_paf_private_free(class_buffer);
    }

    class_buffer = sce_paf_private_malloc(size);

    void *original = (void *) (text_addr + 0x2C8E8);

    /* Copy the original to the buffer */
    sce_paf_private_memset(class_buffer, 0, size);

    /* Set a pointer to the buffer */
    *(void **) original = class_buffer;

    /* Patch the size */
    _sh(items - 1, text_addr + 0x197D4);
    _sh(items - 1, text_addr + 0x19ECC);

    /* Hijack the opcodes */
    u32 code = 0x24000000 | ((u32) original & 0xFFFF);

    for (; text_addr < text_end; text_addr += 4) {
        u32 read = _lw(text_addr);

        /* Check for addiu */
        if ((read & 0xFC00FFFF) == code) {
            /* Check if the registers are not $zero */
            if ((read & 0x03E00000) && (read & 0x001F0000)) {
                /* addiu -> lw */
                _sw((read & 0x03FFFFFF) | 0x8C000000, text_addr);
            }
        }
    }
}

ToggleCategoryPatch ToggleCategoryPatches_620[] = {
    /* Force the branch to "msgvideoms_info_expired" */
    { 0x0000EBF0, 0x100000C7 }, // beq $s2, $v0, loc_EF10 -> b loc_EF10
    { 0x00011EA4, 0x10000065 }, // beq $v1, $v0, loc_1203C -> b loc_1203C

    /* Move a value we need later to a callee-saved register */
    { 0x00012040, 0x00608821 }, // lw $a0, 4($v0) -> move $s1, $v1

    /* Patch the call of scePafGetText to GetCategoryTitle */
    { 0x0000EF1C, (u32) GetCategoryTitle }, // jal scePaf_CB608DE5 -> jal GetCategoryTitle
    { 0x0000EF20, 0x26440001 }, // addiu $a1, $a1, -21896 -> addiu $a0, $s2, 1
    { 0x00012048, (u32) GetCategoryTitle }, // jal scePaf_CB608DE5 -> jal GetCategoryTitle
    { 0x0001204C, 0x26240001 }, // addiu $a1, $a1, -21896 -> addiu $a0, $s1, 1

    /* Patch a usually hardcoded value to a dynamic one from earlier in the code */
    { 0x0000EF34, 0x26450001 }, // li $a1, 2 -> addiu $a1, $s2, 1
    { 0x00012060, 0x26250001 }, // li $a1, 2 -> addiu $a1, $s1, 1

    /* Force a branch to be taken regardless of the timelimit situation */
    { 0x00001524, 0x10000012 }, // beqz $v0, loc_1570 -> b loc_1570

    /* Change a call for hardcoded organization to our own category-based one */
    { 0x0001570, (u32) CategorizeGamePatched }, // jal sub_19B5C -> jal CategorizeGamePatched
    { 0x0001528, 0x8E050004 }, // move $a1, $zr -> lw $a1, 4($s0)

    /* Force a branch to be taken regardless of the timelimit situation */
    { 0x0000A52C, 0x100000DC }, // beqz $v0, loc_A8A0 -> b loc_A8A0

    /* Patch the call of scePafGetText to GetGameSubtitle */
    { 0x0000A8AC, (u32) GetGameSubtitle }, // jal scePaf_CB608DE5 -> jal GetGameSubtitle
    { 0x0000A8B0, 0x02402821 }, // addiu $a1, $a1, -21952 -> move $a1, $s2

    /* Patch the call of scePafAddGameItems to change the number */
    { 0x0000DC38, (u32) scePafAddGameItemsPatched }, // jal scePaf_FBC4392D -> jal scePafAddGameItemsPatched

    /* Patch some checks regarding the number of folders */
    { 0x00019940, 0x00000000 }, { 0x00019A18, 0x00000000 }, { 0x00019AE8, 0x00000000 }, { 0x00019B94, 0x10000006 },
};

ToggleCategoryPatch ToggleCategoryPatches_63x[] = {
    /* Change the mode to 'All' in order to avoid all the mess and get to categorizing immediatly */
    { 0x000014C8, 0x10000027 }, // beqz $v1, loc_1568 -> b loc_1568

    /* Change a call for hardcoded organization to our own category-based one */
    { 0x00001568, (u32) CategorizeGamePatched }, // jal sub_1ABF4 -> jal CategorizeGamePatched
    { 0x000014CC, 0x8E050004 }, // li $a1, -1 -> lw $a1, 4($s0)

    /* Patch the call of scePafAddGameItems to change the number */
    { 0x0000E98C, (u32) scePafAddGameItemsPatched }, // jal scePaf_FBC4392D -> jal scePafAddGameItemsPatched

    /* Force the branch to "msgvideoms_info_expired" */
    { 0x0000FDE4, 0x10000019 }, // beq $s3, $v0, loc_FE4C -> b loc_FE4C
    { 0x0001288C, 0x1000001B }, // beq $a0, $v0, loc_128FC -> b loc_128FC

    /* Move a value we need later to a callee-saved register */
    { 0x00012900, 0x00809821 }, // lw $a0, 4($v0) -> move $s3, $a0

    /* Patch the call of scePafGetText to GetCategoryTitle */
    { 0x00012908, (u32) GetCategoryTitle }, // jal scePaf_70082F6F -> jal GetCategoryTitle
    { 0x0001290C, 0x02602021 }, // addiu $a1, $a1, -13004 -> move $a0, $s3
    { 0x0000FE54, (u32) GetCategoryTitle }, // jal scePaf_70082F6F -> jal GetCategoryTitle
    { 0x0000FE58, 0x02602021 }, // addiu $a1, $a1, -13716 -> move $a0, $s3

    /* Patch a usually hardcoded value to a dynamic one from earlier in the code */
    /* Where it gets subtitle from? ;-) */
    { 0x00012920, 0x02602821 }, // li $a1, 1 -> move $a1, $s3
    { 0x0000FE6C, 0x02602821 }, // li $a1, 1 -> move $a1, $s3

    /* Force a branch to be taken regardless of the timelimit situation */
    { 0x0000A0AC, 0x100000D8 }, // beqz $v0, loc_A410 -> b loc_A410

    /* Patch the call of scePafGetText to GetGameSubtitle */
    { 0x0000A420, (u32) GetGameSubtitle }, // jal scePaf_CB608DE5 -> jal GetGameSubtitle
    { 0x0000A424, 0x02602821 }, // addiu $a1, $a1, -21952 -> move $a1, $s3
};

ToggleCategoryPatch ToggleCategoryPatches_66x[] = {
    /* Change the mode to 'All' in order to avoid all the mess and get to categorizing immediatly */
    { 0x000014C8, 0x10000027 }, // beqz $v1, loc_1568 -> b loc_1568

    /* Change a call for hardcoded organization to our own category-based one */
    { 0x00001568, (u32) CategorizeGamePatched }, // jal sub_1AE10 -> jal CategorizeGamePatched
    { 0x000014CC, 0x8E050004 }, // li $a1, -1 -> lw $a1, 4($s0)

    /* Patch the call of scePafAddGameItems to change the number */
    { 0x0000EB10, (u32) scePafAddGameItemsPatched }, // jal scePaf_E219FD72 -> jal scePafAddGameItemsPatched

    /* Force the branch to "msgvideoms_info_expired" */
    { 0x0000FF68, 0x10000019 }, // beq $s3, $v0, loc_FE4C -> b loc_FFD0
    { 0x00012A6C, 0x1000001B }, // beq $a0, $v0, loc_128FC -> b loc_12ADC

    /* Move a value we need later to a callee-saved register */
    { 0x00012AE0, 0x00809821 }, // lw $a0, 4($v0) -> move $s3, $a0

    /* Patch the call of scePafGetText to GetCategoryTitle */
    { 0x00012AE8, (u32) GetCategoryTitle }, // jal scePaf_3874A5F8 -> jal GetCategoryTitle
    { 0x00012AEC, 0x02602021 }, // addiu $a1, $a1, -12268 ->  move $a0, $s3
    { 0x0000FFD8, (u32) GetCategoryTitle }, // jal scePaf_3874A5F8 -> jal GetCategoryTitle
    { 0x0000FFDC, 0x02602021 }, // addiu $a1, $a1, -13828 ->  move $a0, $s3

    /* Patch a usually hardcoded value to a dynamic one from earlier in the code */
    /* Where it gets subtitle from? ;-) */
    { 0x00012B00, 0x02602821 }, // li $a1, 1 -> move $a1, $s3
    { 0x0000FFF0, 0x02602821 }, // li $a1, 1 -> move $a1, $s3

    /* Force a branch to be taken regardless of the timelimit situation */
    { 0x0000A230, 0x100000D8 }, // beqz $v0, loc_A594 -> b loc_A594

    /* Patch the call of scePafGetText to GetGameSubtitle */
    { 0x0000A5A4, (u32) GetGameSubtitle }, // jal scePaf_3874A5F8 -> jal GetGameSubtitle
    { 0x0000A5A8, 0x02602821 }, // addiu $a1, $a1, -13876 -> move $a1, $s3
};

static u32 backup[sizeof(ToggleCategoryPatches_620) / sizeof(ToggleCategoryPatch)];

int ToggleCategoryMode(int mode)
{
    int total;
    ToggleCategoryPatch *ToggleCategoryPatches;

    kprintf("called, mode: %i\n", mode);

    if (patch_index == 0) {
        ToggleCategoryPatches = ToggleCategoryPatches_620;
        total = sizeof(ToggleCategoryPatches_620) / sizeof(ToggleCategoryPatch);
    } else if (patch_index == 1) {
        ToggleCategoryPatches = ToggleCategoryPatches_63x;
        total = sizeof(ToggleCategoryPatches_63x) / sizeof(ToggleCategoryPatch);
    } else if (patch_index == 2) {
        ToggleCategoryPatches = ToggleCategoryPatches_66x;
        total = sizeof(ToggleCategoryPatches_66x) / sizeof(ToggleCategoryPatch);

    } else {
        return -1;
    }

    kprintf("text_addr: %08X\n", text_addr_game);
    if (by_category_mode == 0 && mode == 1) {
        if (patch_index == FW_660) {
            static const ScOpcodeCheck toggle_checks_661[] = {
                { 0x014C8u, 0xFFFFFFFFu, 0x10600027u },
                { 0x01568u, 0xFC000000u, 0x0C000000u },
                { 0x014CCu, 0xFFFFFFFFu, 0x2405FFFFu },
                { 0x0EB10u, 0xFC000000u, 0x0C000000u },
                { 0x0FF68u, 0xFFFFFFFFu, 0x12620019u },
                { 0x12A6Cu, 0xFFFFFFFFu, 0x1082001Bu },
                { 0x12AE0u, 0xFFFFFFFFu, 0x8C440004u },
                { 0x12AE8u, 0xFC000000u, 0x0C000000u },
                { 0x0FFD8u, 0xFC000000u, 0x0C000000u },
                { 0x12B00u, 0xFFFFFFFFu, 0x24050001u },
                { 0x0FFF0u, 0xFFFFFFFFu, 0x24050001u },
                { 0x0A230u, 0xFFFFFFFFu, 0x104000D8u },
                { 0x0A5A4u, 0xFC000000u, 0x0C000000u },
            };
            if (!sc_validate_patch_group(text_addr_game, text_size_game, toggle_checks_661,
                                         ITEMSOF(toggle_checks_661), read_psp_word, NULL)) {
                kprintf("ToggleCategoryMode: 6.6x signature mismatch, skipping\n");
                return -1;
            }
        }
        by_category_mode = 1;
        for (int i = 0; i < total; i++) {
            u32 addr = text_addr_game + ToggleCategoryPatches[i].addr;
            u32 opcode = ToggleCategoryPatches[i].opcode;
            backup[i] = _lw(addr);
            if ((opcode & 0xFF000000) == 0x08000000) {
                if(opcode == (u32)scePafAddGameItemsPatched) {
                    scePafAddGameItems = (void *)U_EXTRACT_CALL(addr);
                } else if(opcode == (u32)CategorizeGamePatched) {
                    CategorizeGame = (void *)U_EXTRACT_CALL(addr);
                }
                MAKE_CALL(addr, opcode);
            } else {
                _sw(opcode, addr);
            }
        }
        ClearCachesForUser();
        return 0;
    }

    else if (by_category_mode == 1 && mode == 0) {
        by_category_mode = 0;

        for (int i = 0; i < total; i++) {
            kprintf("restoring backup[%i] == %08X, to addr %08X\n", i, backup[i], text_addr_game + ToggleCategoryPatches[i].addr);
            _sw(backup[i], text_addr_game + ToggleCategoryPatches[i].addr);
        }
        ClearCachesForUser();

        return 0;
    }
    return -1;
}
