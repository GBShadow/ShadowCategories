---
id: "ERR-003"
title: "Fallback 33+ criava 3 pastas vazias e validacao de 255 bytes omitia prefixo/EBOOT"
date: "2026-12-30"
status: "resolvido"
evidence: "verificado"
source_refs:
  - repo: "ShadowCategories"
    path: "mode.c:44"
  - repo: "ShadowCategories"
    path: "gcread.c:152"
  - repo: "ShadowCategories"
    path: "tests/psp/resultados.md"
tags: ["psp", "c", "folder-mode", "sc-02", "sc-03", "sc-04", "path-limit", "crash"]
---

# ERR-003 — Fallback 33+ criava 3 pastas vazias e validação de 255 bytes omitia prefixo/`EBOOT.PBP`

## Sintomas observados em hardware real (PSP-3000 · 6.61 ARK-4 cIPL)

1. **`SC-02` (33 categorias):** com `32` pastas `__T33_01..32` + *Sem categoria* (`33` total), o XMB exibia **apenas 3 pastas vazias** (`__T33_27`, `__T33_28`, `__T33_29`), escondendo todos os jogos e *Sem categoria*.
2. **`SC-03` / `SC-04` (fronteira de caminho):** com uma categoria de `120` bytes contendo subpastas cujos nomes relativos `categoria/pasta` tinham `242`, `243`, `255` e `256` bytes, o PSP **desligava** logo após `CategorizeGamePatched` e `ReturnBasePathPatched`.

## Causas raízes comprovadas

1. **Fallback `SC-02`:**
   - `CategorizeGamePatched` enviava os jogos para `-1` (lista plana `a0 + 816`), mas `scePafAddGameItemsPatched` mantinha `count = 3` (padrão nativo de 3 grupos) e `GetCategoryTitle` não verificava `cached_raw_count > active_folder_limit`, rotulando 3 pastas vazias com os 3 primeiros nomes do cache.
2. **Crash em caminhos longos (`SC-03` / `SC-04`):**
   - Teste discriminante no PSP-3000 comprovou que `categoria(120)/G` (`146` bytes completos) abria normalmente, e `dir->d_private` é `NULL` no 6.61.
   - `gcread.c` validava apenas `dir->d_name` (`categoria/pasta`, `242..255` bytes) com `sc_validate_physical_path`, **omitindo** os `14` bytes de `ms0:/PSP/GAME/` e os `10` bytes de `/EBOOT.PBP` — deixando caminhos físicos completos de **`266`, `267` e `279` bytes** passarem para o `game_plugin_module`/kernel do PSP.

## Correções aplicadas e verificadas em hardware (commit `6c1e116`)

- `mode.c` + `gcread.c` + `categories_lite.h`: `CheckFolderOverflowFallback(global_pos)` executa ao final de `sceIoDclosePatched` (já com *Sem categoria* adicionada). Acima de `active_folder_limit` (`32`), chama `ToggleCategoryMode(0)` e grava `current_mode = 0` (`MODE_ALL`), exibindo a **lista plana nativa real** da Sony; ao retornar para `<= 32`, reativa o modo Pastas automaticamente. `GetCategoryTitle` também retorna `NULL` quando `cached_raw_count > active_folder_limit`.
- `gcread.c`: passa a montar e validar o **caminho físico completo** (`ms0:/PSP/GAME/<categoria>/<pasta>/EBOOT.PBP`) contra `255` bytes com `sc_validate_physical_path`, e valida `opened_path/<categoria>` antes de indexar a categoria.
- Confirmado no PSP-3000 · 6.61 ARK-4 cIPL (`category_lite.prx` PT-BR, `51.154` bytes, `sha256=73b96e457e06847d232a66a5fba7d3718242b66469ec7e56946a73c9ff6b54db`):
  - **33 categorias:** caiu na lista plana nativa sem pastas vazias nem crash.
  - **Recuperação automática** após remover as 32 pastas: modo Pastas voltou normalmente.
  - **Fronteira `146 / 255 / 256 / 279` bytes completos:** abriu sem desligar exibindo apenas os **2 itens válidos** (`146` e `255` bytes), ignorando `256` e `279`.
