/*
 *  this file is part of Game Categories Lite
 *
 *  Copyright (C) 2011  Codestation
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <pspsdk.h>
#include <pspkernel.h>
#include <psprtc.h>
#include <string.h>
#include "categories_lite.h"
#include "psppaf.h"
#include "gcpatches.h"
#include "pspdefs.h"
#include "vshitem.h"
#include "config.h"
#include "filter.h"
#include "language.h"
#include "path_rules.h"
#include "profile_rules.h"
#include "logger.h"

#define GAME_FOLDER "/PSP/GAME"

//extern variables
extern Category *folder_list[2];

// global vars
char category[256];

// unit vars
static SceUID game_dfd = -1;
static SceUID fakefd = -1;
static SceUID realfd = -1;
static SceUID openfd = -1;
static int uncategorized;
static char user_buffer[320];
static char mod_base[320];
static char opened_path[320];
static char entry_tmp[256];
static char full_path[320];

#ifdef BENCHMARK
u64 start_mtime;
int display_flag;
#endif

inline void trim(char *str)
{
    int i = sce_paf_private_strlen(str);
    while(i > 0 && str[i - 1] == ' ') {
        --i;
    }
    str[i] = '\0';
}

int is_category_folder(SceIoDirent *dir)
{
    kprintf("checking %s\n", dir->d_name);
    if(FIO_S_ISDIR(dir->d_stat.st_mode)) {
        if(!*category) {
            if(config.mode == MODE_FOLDER) {
                kprintf("base: %s\n", opened_path);
                if(!config.prefix && (*opened_path && !is_game_folder(opened_path, dir->d_name)) && !FindCategory(folder_list, dir->d_name, global_pos)) {
                    return 1;
                }
            } else {
                if(!config.prefix && FindCategory(cat_list, dir->d_name, global_pos)) {
                    return 1;
                }
            }
            if(config.prefix && sce_paf_private_strncmp(dir->d_name, "CAT_", 4) == 0) {
                return 1;
            }
        }
        if(!config.prefix && sce_paf_private_strcmp(dir->d_name, category) == 0) {
            return 1;
        }
        if(config.prefix && sce_paf_private_strcmp(dir->d_name + 4, category) == 0) {
            return 1;
        }
    }
    return 0;
}


static int path_is_game_root(const char *path)
{
    return path && sce_paf_private_strlen(path) >= 4 &&
           sce_paf_private_strcmp(path + 4, GAME_FOLDER) == 0;
}

SceUID sceIoDopenPatched(const char *path)
{
    SceUID fd = sceIoDopen(path);

    // only make a backup of the opened path if the game folder is opened in uncategorized mode
    if (!*category && path_is_game_root(path)) {
        sce_paf_private_snprintf(opened_path, sizeof(opened_path), "%s", path);
    } else {
        *opened_path = '\0';
    }

    if(config.mode == MODE_FOLDER && path_is_game_root(path)) {
#ifdef BENCHMARK
        display_flag = 0;
        sceRtcGetCurrentTick(&start_mtime);
#endif
        sce_paf_private_snprintf(opened_path, sizeof(opened_path), "%s", path);
        ClearCategories(folder_list, global_pos);
        uncategorized = 0;
        game_dfd = fd;
    }

    kprintf("opened dir, path: [%s], fd: %08X\n", path, fd);
    // we are receiving a kernel mode file descriptor
    if(fd > 0xFFFF) {
        realfd = fd;
        sce_paf_private_strncpy(user_buffer, path, 13);
        user_buffer[13]= '\0';
        // lets return a dummy fd instead
        fakefd = sceIoDopen(user_buffer);
        kprintf("Opening fake dir: [%s], fd: %08X\n", user_buffer, fakefd);
        fd = fakefd;
    }
    return fd;
}

int sceIoDreadPatchedFolder(SceUID fd, SceIoDirent *dir)
{
    int res;

    if (fd == game_dfd) {
        while (1) {
            if (openfd >= 0) {
                res = sceIoDread(openfd, dir);
                if (res > 0) {
                    if (dir->d_name[0] != '.' && !check_filter(dir->d_name)) {
                        sce_paf_private_snprintf(entry_tmp, sizeof(entry_tmp), "%s", dir->d_name);
                        int written = sce_paf_private_snprintf(
                            dir->d_name, sizeof(dir->d_name), "%s/%s",
                            user_buffer + 14, entry_tmp);
                        int full_len = sce_paf_private_snprintf(
                            full_path, sizeof(full_path), "%s/%s/EBOOT.PBP",
                            user_buffer, entry_tmp);
                        if (written <= 0 || (size_t)written >= sizeof(dir->d_name) ||
                            full_len <= 0 || (size_t)full_len >= sizeof(full_path) ||
                            !sc_validate_physical_path(full_path, (size_t)full_len)) {
                            kprintf("C) invalid/oversized full path (%d bytes), skipped\n", full_len);
                            continue;
                        }
                        if (dir->d_private) {
                            size_t priv_len = (size_t)written;
                            if (priv_len >= sizeof(dir->d_name) - 13u) {
                                kprintf("C) entry exceeds d_private slot, skipped\n");
                                continue;
                            }
                            sce_paf_private_strncpy((char *)dir->d_private + 13, dir->d_name, priv_len);
                            ((char *)dir->d_private + 13)[priv_len] = '\0';
                        }
                        kprintf("B) exit, dir: [%s]\n", dir->d_name);
                        return res;
                    } else {
                        kprintf("C) ignoring [%s]\n", dir->d_name);
                        continue;
                    }
                } else {
                    sceIoDclose(openfd);
                    openfd = -1;
                }
            }

            res = sceIoDread(fd, dir);

            if (res > 0) {
                kprintf("checking %s\n", dir->d_name);
                if (dir->d_name[0] != '.') {
                    if(is_category_folder(dir) && has_directories(opened_path, dir->d_name)) {
                        u64 mtime;

                        int cat_full_len = sce_paf_private_snprintf(
                            full_path, sizeof(full_path), "%s/%s", opened_path, dir->d_name);
                        if (cat_full_len <= 0 || (size_t)cat_full_len >= sizeof(full_path) ||
                            !sc_validate_physical_path(full_path, (size_t)cat_full_len)) {
                            kprintf("ignoring invalid category UTF-8/length\n");
                            continue;
                        }
                        kprintf("category match: %s\n", dir->d_name);
                        sceRtcGetTick(&dir->d_stat.sce_st_mtime, &mtime);
                        kprintf("Adding %s\n", dir->d_name);
                        if(AddCategory(folder_list, dir->d_name, mtime, global_pos)) {
                            int n = sce_paf_private_snprintf(user_buffer, sizeof(user_buffer), "%s/%s", opened_path, dir->d_name);
                            if (n > 0 && (size_t)n < sizeof(user_buffer)) {
                                openfd = sceIoDopen(user_buffer);
                            }
                        }
                        continue;
                    } else {
                        if (!global_pos && (config.uncategorized & ONLY_MS)) {
                            uncategorized = 1;
                        } else if (global_pos && (config.uncategorized & ONLY_IE)) {
                            uncategorized = 1;
                        } else {
                            kprintf("A) ignoring [%s]\n", dir->d_name);
                            continue; // ignore this Dread
                        }
                        if(dir->d_name[0] == '.' || check_filter(dir->d_name) || (*opened_path && !is_game_folder(opened_path, dir->d_name))) { // ignore non game folders
                            kprintf("B) ignoring [%s]\n", dir->d_name);
                            continue;
                        }
                    }
                }
            }
            if(res > 0) {
                kprintf("A) exit, dir: [%s]\n", dir->d_name);
            } else {
                kprintf("exit, end of directory\n");
            }
            return res;
        }
    }

    return sceIoDread(fd, dir);
}

int sceIoDreadPatched(SceUID fd, SceIoDirent *dir)
{
    SceUID ret;

    //if our fake fd is being used then replace it with the kernel one
    if(fd == fakefd) {
        kprintf("Replacing fakefd: %08X with realfd: %08X\n", fakefd, realfd);
        fd = realfd;
    }

    while((ret = sceIoDread(fd, dir)) > 0) {
        kprintf("read dir: [%s]\n", dir->d_name);
        if(!check_filter(dir->d_name) && (*category || !*opened_path || dir->d_name[0] == '.' || is_game_folder(opened_path, dir->d_name))) {
            break;
        }
    }
    if(ret <= 0) {
        kprintf("end of directory reached\n");
    }
    return ret;
}

int gcGetStatIso(SceIoStat *stat)
{
    int n;
    if(config.prefix) {
        n = sce_paf_private_snprintf(user_buffer, sizeof(user_buffer), "xxx:/ISO/CAT_%s", category);
    } else {
        n = sce_paf_private_snprintf(user_buffer, sizeof(user_buffer), "xxx:/ISO/%s", category);
    }
    if (n <= 0 || (size_t)n >= sizeof(user_buffer)) {
        return -1;
    }
    SET_DEVICENAME(user_buffer, global_pos);

    // trim away the ME marker (5 spaces at the end of the category)
    trim(user_buffer);

    sce_paf_private_memset(stat, 0, sizeof(SceIoStat));
    kprintf("opening [%s]\n", user_buffer);
    return sceIoGetstat(user_buffer, stat);
}

int sceIoGetstatPatched(char *file, SceIoStat *stat)
{
    int ret;

    kprintf("checking [%s]\n", file);
    ret = sceIoGetstat(file, stat);
    if(ret < 0 && *category && file && sce_paf_private_strlen(file) >= 4) {
        // lets verify if it was trying to open a ISO category
        int n;
        if(config.prefix) {
            n = sce_paf_private_snprintf(user_buffer, sizeof(user_buffer), "%s/CAT_%s", GAME_FOLDER, category);
        } else {
            n = sce_paf_private_snprintf(user_buffer, sizeof(user_buffer), "%s/%s", GAME_FOLDER, category);
        }
        if (n > 0 && (size_t)n < sizeof(user_buffer)) {
            kprintf("comparing to [%s]\n", user_buffer);
            if(sce_paf_private_strcmp(user_buffer, file + 4) == 0) {
                kprintf("tried to open a iso category, retry\n");
                // check if the category exists in /ISO
                ret = gcGetStatIso(stat);
                kprintf("gcGetStatIso result: %08X\n", ret);
            }
        }
    }
    return ret;
}

char *ReturnBasePathPatched(char *base)
{
    kprintf("orig base: [%s]\n", base);
    // only do the patch if a category is being accessed
    if(*category && base && path_is_game_root(base)) {
        int n;
        if(config.prefix) {
            n = sce_paf_private_snprintf(mod_base, sizeof(mod_base), "%s/CAT_%s", base, category);
        } else {
            n = sce_paf_private_snprintf(mod_base, sizeof(mod_base), "%s/%s", base, category);
        }
        if (n > 0 && (size_t)n < sizeof(mod_base)) {
            // force the device name
            SET_DEVICENAME(mod_base, global_pos);
            kprintf("modified base: [%s]\n", mod_base);
            base = mod_base;
        }
    }
    return base;
}

int sceIoDclosePatched(SceUID fd)
{
    kprintf("closing dir, fd: %08X\n", fd);
    if(config.mode == MODE_FOLDER && fd == game_dfd) {
        if (openfd >= 0) {
            sceIoDclose(openfd);
            openfd = -1;
        }
        // add the uncategorized content in folder mode
        if(uncategorized) {
            AddCategory(folder_list, lang_container.msg_uncategorized, 1, global_pos);
        }
        CheckFolderOverflowFallback(global_pos);
        game_dfd = -1;
    }
    // close the kernel descriptor along the fake one
    if(fd == fakefd) {
        kprintf("closing realfd: %08X\n", realfd);
        sceIoDclose(realfd);
        fakefd = -1;
    }
    return sceIoDclose(fd);
}

int sce_paf_private_snprintf_patched(char *a0, int a1, const char *a2, void *a3, void *t0)
{
    sce_paf_private_strcpy((char *)a1, (char *)t0);
    return sce_paf_private_snprintf(a0, 291, a2, a3, t0);
}


static uint32_t read_gcread_word(void *ctx UNUSED, uint32_t addr)
{
    return _lw(addr);
}

extern u32 text_size_game;

int PatchGamePluginForGCread(u32 text_addr)
{
    if (patch_index == FW_660) {
        static const ScOpcodeCheck gcread_checks_661[] = {
            { 0x2A8A4u, 0xFFFFFFFFu, 0x03E00008u }, // io_dread_stub: jr $ra
            { 0x2A894u, 0xFFFFFFFFu, 0x03E00008u }, // io_dopen_stub: jr $ra
            { 0x2A8ACu, 0xFFFFFFFFu, 0x03E00008u }, // io_dclose_stub: jr $ra
            { 0x2A88Cu, 0xFFFFFFFFu, 0x03E00008u }, // io_getstat_stub: jr $ra
            { 0x215B4u, 0xFFFFFFFFu, 0x03E00008u }, // base_path: jr $ra
            { 0x215B8u, 0xFFFFFFFFu, 0x00601021u }, // base_path_arg: move $v0, $v1
            { 0x1E6A8u, 0xFC000000u, 0x0C000000u }, // snprintf_call_arg_1[0]: jal
            { 0x1E69Cu, 0xFFFFFFFFu, 0x24050123u }, // snprintf_call_arg_1[1]: li $a1, 291
            { 0x21340u, 0xFC000000u, 0x0C000000u }, // snprintf_call_arg_2[0]: jal
            { 0x21304u, 0xFFFFFFFFu, 0x24050123u }, // snprintf_call_arg_2[1]: li $a1, 291
        };
        if (!sc_validate_patch_group(text_addr, text_size_game, gcread_checks_661,
                                     ITEMSOF(gcread_checks_661), read_gcread_word, NULL)) {
            kprintf("PatchGamePluginForGCread: 6.6x signature mismatch, skipping\n");
            return 0;
        }
    }

    // hook some sceIo funcs
    MAKE_STUB(text_addr + patches.io_dread_stub[patch_index], config.mode == MODE_FOLDER ? sceIoDreadPatchedFolder : sceIoDreadPatched);
    MAKE_STUB(text_addr + patches.io_dopen_stub[patch_index], sceIoDopenPatched);
    MAKE_STUB(text_addr + patches.io_dclose_stub[patch_index], sceIoDclosePatched);
    MAKE_STUB(text_addr + patches.io_getstat_stub[patch_index], sceIoGetstatPatched);

    // hook the base path creation
    MAKE_JUMP(text_addr + patches.base_path[patch_index], ReturnBasePathPatched);
    _sw(0x00602021, text_addr + patches.base_path_arg[patch_index]); // move $a0, $v1

    /* SCE renames folders before removal, but it doesn't handle
        categories in doing so. It will try to move things out of
        the category with the rename function... just get rid of
        renaming to fix this lame bug. */
    // #1
    MAKE_CALL(text_addr+patches.snprintf_call_arg_1[patch_index][0], sce_paf_private_snprintf_patched);
    _sw(0x02402821, text_addr+patches.snprintf_call_arg_1[patch_index][1]); // li $a1, 291 -> move $a1, $s2

    // #2
    MAKE_CALL(text_addr+patches.snprintf_call_arg_2[patch_index][0], sce_paf_private_snprintf_patched);
    _sw(0x02002821, text_addr+patches.snprintf_call_arg_2[patch_index][1]); // li $a1, 291 -> move $a1, $s0

    return 1;
}
