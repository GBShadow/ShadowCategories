---
id: "ERR-001"
title: "Overflow de 1 byte em filebuf[32] corrompe config.mode no load_filter()"
date: "2026-12-30"
status: "resolvido"
evidence: "verificado"
source_refs:
  - repo: "ShadowCategories"
    path: "config.c:30"
  - repo: "ShadowCategories"
    path: "filter.c:90"
  - repo: "ShadowCategories"
    path: "tests/psp/viabilidade.md"
tags: ["psp", "c", "buffer-overflow", "config", "filter"]
---

# ERR-001 — Overflow de 1 byte em `filebuf[32]` corrompe `config.mode`

## Sintoma observado em hardware real (PSP-3000 · 6.61 ARK-4 cIPL)

Com `ms0:/seplugins/gclite.bin` gravado em `02-00-00-00-00-00-00-00-03-00-00-00-00-00-00-00-00-00-00-00` (`mode = MODE_FOLDER (2)`, `uncategorized = BOTH (3)`), o plugin carregava o arquivo via `load_config()`, mas imediatamente caía em `PatchAddVshItemForMultiMs` (`mode == 0`) mantendo `uncategorized == 3`.

## Causa raiz comprovada

Na tabela de símbolos de `category_lite.elf` (`psp-nm`):
- `filebuf`: `0x00009d38` (`char filebuf[32]`, range `0x9d38..0x9d57`).
- `config`: `0x00009d58` (`config.mode` ocupa `0x9d58..0x9d5b`).

Em `filter.c:90`, `sce_paf_private_strcpy(filebuf, "xx0:/seplugins/gclite_filter.txt")` grava **33 bytes** (32 caracteres + NUL). O NUL em `filebuf[32]` sobrescrevia o primeiro byte de `config.mode` em `0x9d58`, zerando `MODE_FOLDER (2)` para `MODE_MULTI_MS (0)` a cada chamada de `load_filter()`.

## Correção aplicada e verificada em hardware

- `filebuf` ampliado de `32` para `64` bytes em `config.h:43` e `config.c:30` (novo layout: `filebuf` em `0x9d48`, `config` em `0x9d88`).
- `filter.c:90` alterado para `sce_paf_private_snprintf(filebuf, sizeof(filebuf), "xx0:/seplugins/gclite_filter.txt")`.
- Confirmado no PSP-3000 6.61 ARK-4 cIPL: após Reset VSH, `game_plugin_module` carregou em `0x0A0BD400` com `ToggleCategoryMode(1)`, `sceIoDreadPatchedFolder`, `CategorizeGamePatched` (13 itens: 10 GAME + 3 `@ISOGAME@`), `scePafAddGameItemsPatched`, `GetCategoryTitle("Sem categoria")` e `GetGameSubtitle` (`for 3.01 - 6.61` / `for 1.00 - 6.61`).
