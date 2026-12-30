ifeq ($(MAKECMDGOALS),test-host)
HOST_CC ?= gcc
HOST_CFLAGS ?= -O2 -Wall -Wextra -Wshadow -Wpointer-arith -Wwrite-strings -std=c99
HOST_BUILD_DIR := tests/host/build
CASE ?= all

.PHONY: test-host
test-host:
	@python3 tests/host/run_case.py --cc "$(HOST_CC)" --cflags "$(HOST_CFLAGS)" --out "$(HOST_BUILD_DIR)" --case "$(CASE)"
else

TARGET = category_lite
STUBS = imports.o scePaf.o func_stubs.o
CATEGORY_MODES = multims.o context.o vshitem.o mode.o selection.o
HELPER = clearcache.o  logger.o utils.o config.o filter.o path_rules.o catalog_rules.o filter_rules.o language_rules.o profile_rules.o
OBJS = main.o category.o gcread.o gcpatches.o sysconf.o language.o
OBJS += $(CATEGORY_MODES) $(HELPER) $(STUBS) 
LIBS =  -lpsprtc -lpspreg

EXTRA_TARGETS = category_lite_lang.h
EXTRA_CLEAN = category_lite_??.h category_lite_lang.h .config_lang.last

ifeq (x$(CONFIG_LANG), x)
CONFIG_LANG = en
endif

LANG_FILE := lang/category_lite_$(CONFIG_LANG).txt
ifneq ($(filter clean,$(MAKECMDGOALS)),clean)
ifeq ($(wildcard $(LANG_FILE)),)
$(error CONFIG_LANG '$(CONFIG_LANG)' invalido: $(LANG_FILE) nao encontrado)
endif
endif

LAST_LANG := $(strip $(if $(wildcard .config_lang.last),$(shell cat .config_lang.last),))

# use a psp-filer with VSH support or the plugin won't load on PRO firmware
# edit: 6.20 Pro won't work with this. Bugs, bugs everywhere....
all: category_lite_lang.h
#	-psp-packer category_lite.prx

.PHONY: FORCE
FORCE:

category_lite_lang.h: $(LANG_FILE) $(if $(filter-out $(CONFIG_LANG),$(LAST_LANG)),FORCE,)
	bin2c $(LANG_FILE) category_lite_lang.h category_lite_lang
	@echo $(CONFIG_LANG) > .config_lang.last

language.o: category_lite_lang.h

EXTRA_WARNS= -Wextra -Wfloat-equal -Wundef -Wshadow -Wpointer-arith -Wwrite-strings -Wunreachable-code
CFLAGS =-O2 -Wall -G0 -std=c99 -fshort-wchar $(EXTRA_WARNS)

ifeq ($(DEBUG), 1)
CFLAGS+=-DDEBUG
endif

ifeq ($(BENCHMARK), 1)
CFLAGS+=-DBENCHMARK
endif

ASFLAGS = $(CFLAGS)
LDFLAGS = -nostartfiles

BUILD_PRX = 1
PRX_EXPORTS = exports.exp

USE_USER_LIBS = 1
USE_USER_LIBC = 1

PSP_FW_VERSION=620

PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak

endif
