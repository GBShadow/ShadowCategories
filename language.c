/*
 *  this file is part of Game Categories Lite
 *
 *  Copyright (C) 2009  Bubbletune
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
#include <string.h>
#include <pspreg.h>
#include "language.h"
#include "language_rules.h"
#include "categories_lite.h"
#include "category_lite_lang.h"
#include "utils.h"
#include "psppaf.h"

static const char *lang[] = { "ja", "en", "fr", "es", "de", "it", "nl", "pt", "ru", "ko", "ch1", "ch2" };

int lang_width[] = {1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1};

LanguageContainer lang_container;
static ScLangSnapshot lang_snapshot;

static void publish_snapshot(void)
{
    for (size_t i = 0; i < SC_LANG_ENTRY_COUNT; i++) {
        ((char **)&lang_container)[i] = lang_snapshot.entries[i];
    }
}

int LoadLanguageContainer(void *data, int size)
{
    if (!data || size <= 0) {
        return 0;
    }
    if (sc_lang_parse_atomic((const char *)data, (size_t)size, 1, 0, &lang_snapshot) != SC_LANG_OK) {
        return 0;
    }
    publish_snapshot();
    return 1;
}

void LoadLanguage(int id, int location)
{
    int loaded = 0;
    int safe_id = sc_lang_resolve_index(id, (int)(sizeof(lang) / sizeof(char *)), -1);

    if (safe_id >= 0) {
        char path[128];
        sce_paf_private_snprintf(path, sizeof(path), "xx0:/seplugins/category_lite_%s.txt", lang[safe_id]);
        SET_DEVICENAME(path, location);
        SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0);

        if (fd >= 0) {
            SceOff sz = sceIoLseek(fd, 0, PSP_SEEK_END);
            sceIoLseek(fd, 0, PSP_SEEK_SET);

            if (sz >= 3 && sz <= 8192) {
                char *temp = (char *)sce_paf_private_malloc((size_t)sz);
                if (temp) {
                    int nread = sceIoRead(fd, temp, (SceSize)sz);
                    int complete = (nread == (int)sz);
                    if (sc_lang_parse_atomic(temp, (size_t)(complete ? nread : 0),
                                             complete, 1, &lang_snapshot) == SC_LANG_OK) {
                        publish_snapshot();
                        loaded = 1;
                    }
                    sce_paf_private_free(temp);
                }
            }
            sceIoClose(fd);
        }
    }

    if (!loaded) {
        /* Embedded catalogs must never contain a UTF-8 BOM. */
        if (sc_lang_parse_atomic((const char *)category_lite_lang,
                                 (size_t)size_category_lite_lang,
                                 1, 0, &lang_snapshot) == SC_LANG_OK) {
            publish_snapshot();
        }
    }
}
