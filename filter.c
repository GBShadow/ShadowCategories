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

#include <pspiofilemgr.h>
#include <string.h>
#include "psppaf.h"
#include "utils.h"
#include "config.h"
#include "filter_rules.h"
#include "logger.h"

extern int model;

static char *filter_data = NULL;
static SceSize filter_size = 0;
static int filter_complete = 0;

int check_filter(const char *str)
{
    if(filter_data == NULL || !filter_complete || str == NULL) {
        return 0;
    }
    return sc_filter_match_exact(filter_data, (size_t)filter_size, filter_complete, str, strlen(str));
}

void unload_filter()
{
    if(filter_data != NULL) {
        sce_paf_private_free(filter_data);
        filter_data = NULL;
    }
    filter_size = 0;
    filter_complete = 0;
}

int load_filter()
{
    SceUID fd;

    if(filter_data != NULL) {
        kprintf("unloading previous filter\n");
        unload_filter();
    }

    kprintf("loading filter\n");
    sce_paf_private_snprintf(filebuf, sizeof(filebuf), "xx0:/seplugins/gclite_filter.txt");
    SET_DEVICENAME(filebuf, model == 4 ? INTERNAL_STORAGE : MEMORY_STICK);
    if((fd = sceIoOpen(filebuf, PSP_O_RDONLY, 0777)) >= 0) {
        SceOff sz = sceIoLseek(fd, 0, PSP_SEEK_END);
        sceIoLseek(fd, 0, PSP_SEEK_SET);
        if(sz <= 0 || sz > 65536) {
            sceIoClose(fd);
            return -1;
        }
        filter_size = (SceSize)sz;
        filter_data = sce_paf_private_malloc(filter_size);
        if(!filter_data) {
            sceIoClose(fd);
            filter_size = 0;
            return -1;
        }
        int nread = sceIoRead(fd, filter_data, filter_size);
        sceIoClose(fd);
        if(nread == (int)filter_size) {
            filter_complete = 1;
            return 0;
        }
        unload_filter();
        return -1;
    } else {
        kprintf("filter not found\n");
    }
    return -1;
}

