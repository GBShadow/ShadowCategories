---
id: "ERR-002"
title: "GetSysconfItem nao dispara no 6.61 e causa menus com 2 opcoes na 1a abertura"
date: "2026-12-30"
status: "resolvido"
evidence: "verificado"
source_refs:
  - repo: "ShadowCategories"
    path: "sysconf.c:36"
  - repo: "ShadowCategories"
    path: "vshitem.c:224"
  - repo: "ShadowCategories"
    path: "tests/psp/resultados.md"
tags: ["psp", "c", "sysconf", "vsh", "6.61", "ark-4", "memory-leak"]
---

# ERR-002 — `GetSysconfItem` não dispara no 6.61 e causa menus com 2 opções na 1ª abertura

## Sintoma observado em hardware real (PSP-3000 · 6.61 ARK-4 cIPL)

Em **Configurações → Configurações do sistema**, ao abrir **Modo de categoria** (`gc0`, 3 opções) ou **Mostrar sem categoria** (`gc2`, 4 opções) pela primeira vez, apenas **2 opções** apareciam (ocultando *Pastas* e as demais). Ao fechar (`O`) e abrir novamente, todas as opções (3 e 4) apareciam normalmente.

## Causa raiz comprovada

No trace `ms0:/category_lite.log` (build `DEBUG=1` PT-BR):

- `GetSysconfItemPatched` (`sysconf_plugin_module + 0x02A28`) **nunca foi chamado** em nenhuma sessão no 6.61 ARK-4 cIPL (`AddSysconfItemPatched` disparou normalmente).
- Ao focar e abrir **Modo de categoria** (`gc0`):
  - `scePafGetTextPatched` retornou `gcs0`, e o `sysconf_plugin` chamou `GetPageNodeByID("page_psp_config_umd_cache")` **3 vezes antes** de `vshGetRegistryValue("gc0")`.
  - Nessas 3 chamadas, `context_mode` ainda estava em `4` (`gc3`, `n = 2`), deixando `mlist->child_count = 2`.
  - Só depois `vshGetRegistryValue("gc0")` definiu `context_mode = 1` (`n = 3`) — tarde demais para a 1ª abertura, mas já correto para a 2ª.
- Ao focar e abrir **Mostrar sem categoria** (`gc2`):
  - `scePafGetTextPatched` retornou `gcs2`, seguido de 3 chamadas com `context_mode = 0` (após `umd_autoboot`), restaurando o backup de `2` opções do UMD Cache antes de `vshGetRegistryValue("gc2")` definir `context_mode = 3` (`n = 4`).
- Além disso, `HijackContext` em `sysconf.c` clonava `base` de `mlist->first_child` (já sobrescrito pela chamada anterior) em vez de `backup[0]`, não invalidava `backup` quando `mlist`/módulo mudavam e alocava um novo buffer via `sce_paf_private_malloc` a cada chamada sem reutilização (18+ vazamentos em uma única visita às Configurações).

## Correção aplicada e verificada em hardware (commit `2f715c2`)

- `vshitem.c:224-243`: `scePafGetTextPatched` agora atualiza `context_mode` (`1..4`) ao resolver `gcs0..gcs3`, garantindo que as chamadas `GetPageNodeByID` anteriores a `vshGetRegistryValue` já usem o número correto de opções.
- `sysconf.c:36-159`: `HijackContext` agora sempre clona a partir do template original (`backup[0]`), invalida `backup` e o buffer ao recarregar `sysconf_plugin_module` ou mudar `mlist`, valida `stride`/`param` antes do `memcpy` e reutiliza um único buffer persistente (`cap >= 4`).
- Confirmado pelo usuário no PSP-3000 6.61 ARK-4 cIPL (`category_lite.prx` Release PT-BR, `50.050` bytes, `sha256=b6c335b2c0a3818f0f629fbf6a44b7253332bc314f30dbc9107318efbb1897ed`): **todas as opções apareceram logo na 1ª abertura**.
