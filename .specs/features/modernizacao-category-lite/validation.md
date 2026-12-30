# Validation Report — `modernizacao-category-lite`

**Data:** 2026-12-30  
**Verifier:** Subagente independente (`author != verifier`, modo read-only sobre a árvore real)  
**Escopo / Diff:** `6b995ee..HEAD` (`20` commits, `39` arquivos, `+1851 / -265` linhas)  
**Baseline `git status --porcelain`:**
```text
?? .specs/
?? STATE.md
?? scripts/deploy-psp.ps1
?? tests/psp/
```

## Veredito Geral: **FAIL (Issues — bloqueado para homologação completa)**

- **Camada Host / Regras Puras:** **PASS** — `mingw32-make test-host` (`7` suítes, `144 passed, 0 failed`, controle negativo com exit code não zero confirmado) e Discrimination Sensor (`5/5` mutantes **KILLED**).
- **Camada Hardware / Matriz Obrigatória (`spec.md`):** **FAIL / `SEM EVIDÊNCIA`** — apenas o núcleo de `M1` possui histórico de execução em PSP-3000 (`6.61 ARK-4 cIPL`), sem log/artefato anexado para o PRX final `bedd4bd5...`. `M1b`, `M2`–`M7`, cartão `>= 128 GB`, `CSO/ZSO/DLC`, fallback de `33` categorias, fronteira `254/255/256` bytes e testes reais de filtro/idioma externo seguem `SEM EVIDÊNCIA`.
- **Consistência Documental & Wiring:** foram identificados **6 achados reais de código/teste/documentação** (listados em **Code Quality** e **Ranked Gaps**).

---

## Task Completion (`tasks.md` vs `git log 6b995ee..HEAD`)

| Status em `tasks.md` | Tarefas | Contagem |
| --- | --- | --- |
| `[x]` Marcadas como concluídas | T2, T4, T5, T6, T7 | `5` |
| `[ ]` Em aberto (gates de hardware/build/integração pendentes) | T1, T3, T8, T9, T10, T11, T12, T13, T14, T15, T16, T17 | `12` |

> Nota: existem commits locais para `T2`–`T16` em `git log 6b995ee..HEAD` (`47fcb08` até `c9ddd22`). A ausência de `[x]` em `T1, T3, T8–T17` reflete corretamente que os gates de integração/matriz em hardware não foram concluídos (e `T17` permanece sem commit próprio).

---

## Spec-Anchored Acceptance Criteria (SC-01 a SC-25)

Critério `evidence-or-zero`: nenhum requisito recebe `PASS` de hardware sem evidência executada e vinculada.

| ID | Status | Evidência Host / Estática (`file:line` + asserção) | Evidência Hardware |
| --- | --- | --- | --- |
| **SC-01** | **PARTIAL** | Host PASS: `tests/host/test_catalog.c:88-91` (`sc_project_catalog(..., 1, "U", inputs, 31, ...) == SC_PROJ_OK`, `n == 32`, `out[31].is_uncategorized == 1`). | Parcial (rodada anterior em `tests/psp/viabilidade.md:45`): `32/32` em `M1` (`__SC_T01..T31` + `Sem categoria`) no build `DEBUG=1` anterior. **Sem fixture/log anexado** para o PRX final `bedd4bd5...`. |
| **SC-02** | **PARTIAL** | Host PASS: `tests/host/test_catalog.c:96-101` (`32 + uncat = 33` e `33` → `SC_PROJ_FALLBACK_NATIVE`, `n == 0`). Produção: `mode.c:104` (`if (cached_raw_count > active_folder_limit)`) e `mode.c:131` (`if (total > active_folder_limit)`). | **SEM EVIDÊNCIA** — `33` categorias não testado em hardware (`tests/psp/resultados.md:32`). |
| **SC-03** | **PARTIAL** | Host PASS (com ressalva): `tests/host/test_path.c:12-15` (`ascii30`/`ascii31` → `1`), `tests/host/test_path.c:22-25` (`p254`/`p255` → `1`), `tests/host/test_path.c:34-37` (`Ação`/`カラフル` → `1`). **Ressalva:** `ascii30` tem 30 chars **incluindo** `/` (29 sem `/`); `gcread.c:161` rejeita `priv_len >= 243` quando `dir->d_private != NULL`. | **SEM EVIDÊNCIA** — fronteira `254/255` e Info/Launch em hardware não testados (`tests/psp/resultados.md:32`). |
| **SC-04** | **PARTIAL** | Host PASS: `tests/host/test_path.c:26-29` (`p256` e `""` → `0`), `tests/host/test_path.c:45-54` (`bad_lead`, `bad_trunc`, `bad_overlong`, `bad_surrogate`, `bad_cont` → `0`). Produção: `gcread.c:155,188` chama `sc_validate_physical_path`. | **SEM EVIDÊNCIA** — exclusão em catálogo real sem truncar/gravar não testada em PSP. |
| **SC-05** | **PARTIAL** | Host PASS: `tests/host/test_path.c:58-62` (`sc_utf8_truncate_label` retorna `6`, `sc_utf8_is_valid == 1`) e `tests/host/test_path.c:69-72` (prefixos truncados iguais, `sc_bytes_equal == 0`). | **SEM EVIDÊNCIA** — colisão visual com destinos distintos não testada no XMB real. |
| **SC-06** | **FAIL** | Estático: perfis `6.20`/`6.3x`/`6.6x` em `main.c:122-133`. | `M1` (boot e 4 opções em System Settings) reportado em `tests/psp/viabilidade.md:93-102`. **`M1b`, `M2`, `M3`, `M4`, `M5`: SEM EVIDÊNCIA** (`tests/psp/resultados.md:33-37`). |
| **SC-07** | **SEM EVIDÊNCIA** | Sem regra host dedicada para mídia `>= 128 GB`. | **SEM EVIDÊNCIA** (`M6`, testado apenas cartão FAT32 de `7,46 GB`; `tests/psp/resultados.md:38`). |
| **SC-08** | **SEM EVIDÊNCIA** | Guarda de invalidação adicionada em `multims.c:69-74` e `context.c:68-73`. | **SEM EVIDÊNCIA** (`M7`, sem hardware PSP Go; `tests/psp/resultados.md:39`). |
| **SC-09** | **SEM EVIDÊNCIA** | Sem teste host para remoção/reinserção de mídia. | **SEM EVIDÊNCIA** (`tests/psp/resultados.md:38-39`). |
| **SC-10** | **PARTIAL** | Host PASS: `tests/host/test_profile.c:48-51` (`0x0`/`5.50`/`6.50`/`6.70` → `SC_FW_UNSUPPORTED`), `tests/host/test_profile.c:66-76` (`write_count == 0`, opcode preservado). **Lacuna de wiring:** somente `HijackGameClass_66x` (`mode.c:260`) chama `sc_validate_patch_group`; `main.c`, `ToggleCategoryMode` e `PatchGamePluginForGCread` não chamam. | **SEM EVIDÊNCIA** em hardware (`M8` validado apenas no host; `tests/psp/resultados.md:40`). |
| **SC-11** | **PARTIAL** | Host PASS: `tests/host/test_catalog.c:39-44` (`SC_VOL_MS0` mescla `RPG` com max `mtime=250`, isola `SC_VOL_EF0`). **Lacuna de wiring:** `sc_project_catalog` **não** é chamada em código de produção PSP; `vshitem.c:138` indexa apenas `xxx:/PSP/GAME` (não `xxx:/ISO`). | **SEM EVIDÊNCIA** — união `/ISO` + `/PSP/GAME` e separação `ms0:`/`ef0:` sem fixture em hardware. |
| **SC-12** | **PARTIAL** | Sem teste host para drivers ISO/CSO/ZSO. | ISO observado via `@ISOGAME@00000000..02` no `M1` (`tests/psp/viabilidade.md:85`). **`CSO` e `ZSO`: SEM EVIDÊNCIA** (`tests/psp/resultados.md:32,45`). |
| **SC-13** | **SEM EVIDÊNCIA** | Sem teste host para lançamento de homebrew/PS1 Classic. | **SEM EVIDÊNCIA** — comparação de lançamento/retorno contra XMB nativo não registrada. |
| **SC-14** | **SEM EVIDÊNCIA** | Sem teste host para acesso a DLC pelo anfitrião. | **SEM EVIDÊNCIA** (`tests/psp/resultados.md:45`). |
| **SC-15** | **PARTIAL** | Host PASS: `tests/host/test_filter.c:10-20` (exato vs prefixo/quase igual), `tests/host/test_filter.c:23-29` (CRLF/sem LF final), `tests/host/test_filter.c:32-37` (NULL/vazio), `tests/host/test_filter.c:40-41` (`complete_read == 0` → `0`). Produção: `filter.c:39`. | **SEM EVIDÊNCIA** — arquivo `gclite_filter.txt` real não testado em PSP (`tests/psp/resultados.md:32`). |
| **SC-16** | **PARTIAL** | Host PASS: `tests/host/test_catalog.c:8-12` (`sc_sort_prefix_len`), `tests/host/test_catalog.c:21-27` (`01Action` → `Action`, `02Action`, `action` distintos). Produção: `mode.c:218`, `vshitem.c:247,262`. | **SEM EVIDÊNCIA** — ordenação por nome no XMB real não registrada. |
| **SC-17** | **PARTIAL** | Host PASS: `tests/host/test_catalog.c:55-60` (empate `mtime=500`: `Alpha` antes de `Beta`, `Zero` após válidas, `uncategorized` por último). Produção: `category.c:30-46` (`mtime == 1u` sentinela sempre por último). | **SEM EVIDÊNCIA** — ordenação por data/empate no XMB real não registrada. |
| **SC-18** | **PASS** | Host PASS (Verifier): `tests/host/test_language_assets.c:47-51,60-61` (`lang/category_lite_en.txt` e `lang/category_lite_pt.txt` com `SC_LANG_OK`, `allow_bom=0`, 21 entradas não vazias, UTF-8 válido). Inspeção manual de `lang/category_lite_pt.txt:1-21` confirma 21 linhas em ordem. *(Obs.: typo menor em `category_lite_en.txt:2`: `"the the"`.)* | Acentos PT-BR reportados OK no `M1` (`tests/psp/viabilidade.md:102`); revisão visual em `M7` `SEM EVIDÊNCIA`. |
| **SC-19** | **PARTIAL** | Host testa o parser (`tests/host/test_language.c:58-60`, `allow_bom=1`), não o I/O externo de `language.c:64-86`. | Prioridade visual de tradução externa PT-BR reportada em `M1` (`tests/psp/viabilidade.md:102`); `M7` `SEM EVIDÊNCIA`. |
| **SC-20** | **PARTIAL** | Host PASS: `tests/host/test_language.c:53-55` (BOM rejeitado com `allow_bom=0`), `tests/host/test_language.c:64-78` (2 bytes, 20/22 linhas), `tests/host/test_language.c:85-95` (linha 256 bytes, UTF-8 inválido), `tests/host/test_language.c:101-103` (leitura incompleta), `tests/host/test_language.c:105-107` (`sc_lang_resolve_index`). Produção: `language.c:61,78,92`. | **SEM EVIDÊNCIA** — fallback real com arquivo corrompido/ausente em PSP não registrado. |
| **SC-21** | **PARTIAL** | Estático: `config.c:43,50` define `config.uncategorized = BOTH` em ausência/erro e preserva os 5 campos de `CategoryConfig` (`config.h:26-32`). | **SEM EVIDÊNCIA** — atualização preservando `gclite.bin` existente em `ms0:`/`ef0:` não registrada. |
| **SC-22** | **PARTIAL** | `Makefile:45-47` regenera `category_lite_lang.h` via `FORCE` ao trocar `CONFIG_LANG`. `tests/psp/resultados.md:9-11` reporta `en` (`48.830` B, `cd214de2...`) e `pt` (`48.850` B, `bedd4bd5...`) com `0` warnings. **Não reexecutado pelo Verifier** (sem logs brutos anexados). | Build apenas; não substitui hardware. |
| **SC-23** | **PARTIAL** | Estático: `Makefile:28-31` aborta com `$(error CONFIG_LANG '$(CONFIG_LANG)' invalido: $(LANG_FILE) nao encontrado)`. `tests/psp/resultados.md:12` reporta `rc=2` para `CONFIG_LANG=zz`. **Não reexecutado pelo Verifier**. | N/A (build). |
| **SC-24** | **PASS** | **Executado diretamente pelo Verifier:** `mingw32-make test-host` → `runner: 1/0` (+ negativo confirmado exit ≠ 0), `path: 17/0`, `catalog: 31/0`, `filter: 12/0`, `language: 22/0`, `language-assets: 46/0`, `profile: 15/0` (**Total: `144 passed, 0 failed`**). Discrimination Sensor: **`5/5` killed**. | N/A (host puro). |
| **SC-25** | **FAIL** | `tests/psp/resultados.md` marca corretamente `M1b`, `M2`–`M7`, `M9` como `SEM EVIDÊNCIA`, mas contém **contradição interna** (L4 diz falta *"revalidação final do PRX `0bd833a` em `D:\`"*, enquanto L32 afirma *"PRX candidato final `48.850` bytes (`bedd4bd5...`, commit `0bd833a`) confirmado funcionando corretamente pelo usuário"*) e **não** vincula log/captura do build `bedd4bd5...`. | Bloqueia declaração de suporte completo. |

### Contagem Spec-Anchored (`25` requisitos)
- **PASS (completo, evidenciado pelo Verifier):** `2` (`SC-18`, `SC-24`)
- **PARTIAL (host/estático/reportado, falta evidência de hardware ou log bruto):** `16` (`SC-01`, `SC-02`, `SC-03`, `SC-04`, `SC-05`, `SC-10`, `SC-11`, `SC-12`, `SC-15`, `SC-16`, `SC-17`, `SC-19`, `SC-20`, `SC-21`, `SC-22`, `SC-23`)
- **SEM EVIDÊNCIA (nenhuma prova executada):** `5` (`SC-07`, `SC-08`, `SC-09`, `SC-13`, `SC-14`)
- **FAIL (matriz obrigatória incompleta / contradição de evidência):** `2` (`SC-06`, `SC-25`)

---

## Discrimination Sensor (cópia isolada fora do repositório)

Cópia temporária criada em `%TEMP%\sc_sensor_17bbc522ed5d41d48bb6f9df9ce15c8f` com `path_rules.*`, `catalog_rules.*`, `filter_rules.*`, `language_rules.*`, `profile_rules.*`, `tests/host/*.c`, `tests/host/*.h` e `lang/`. Compilado com `gcc -O2 -Wall -Wextra -Wshadow -Wpointer-arith -Wwrite-strings -std=c99`.

| Mutante | Arquivo e mutação | Exit | Falha capturada | Resultado |
| --- | --- | --- | --- | --- |
| **M1** | `catalog_rules.h`: `SC_MAX_FOLDER_CATEGORIES` `32u` → `8u` | `1` | `test_catalog.c:85,88,90,93` (`catalog: 27 passed, 4 failed`) | **KILLED** |
| **M2** | `path_rules.c`: `len > SC_MAX_PHYSICAL_PATH_BYTES` → `len >= SC_MAX_PHYSICAL_PATH_BYTES` | `1` | `test_path.c:24` (`255-byte path must be valid`, `16 passed, 1 failed`) | **KILLED** |
| **M3** | `filter_rules.c`: remove `!complete_read` da guarda de retorno | `1` | `test_filter.c:40` (`incomplete read must not apply filter`, `11 passed, 1 failed`) | **KILLED** |
| **M4** | `language_rules.c`: `if (!allow_bom)` → `if (0 && !allow_bom)` | `1` | `test_language.c:53,55` (`embedded rejects BOM`, `20 passed, 2 failed`) | **KILLED** |
| **M5** | `profile_rules.c`: remove `return 0;` em opcode mismatch | `1` | `test_profile.c:73,75,76,82` (`mismatched signature aborts patch group`, `11 passed, 4 failed`) | **KILLED** |

**Resultado:** **`5/5` KILLED** (`TEMP_DELETED: True`).

---

## Code Quality & Achados Técnicos

1. **Contradição em `tests/psp/resultados.md` (SC-25):** L4 declara pendente a *"revalidação final do PRX `0bd833a` em `D:\`"*, mas L32 declara *"PRX candidato final `48.850` bytes (`bedd4bd5...`, commit `0bd833a`) confirmado funcionando corretamente pelo usuário"*, sem anexo de log/captura.
2. **Desconexão parcial entre regras puras e produção PSP:**
   - `sc_project_catalog` (`catalog_rules.c`) é chamada apenas em `tests/host/test_catalog.c`, não em `category.c`/`mode.c`/`vshitem.c`.
   - `sc_validate_patch_group` (`profile_rules.c`) é chamada apenas em `HijackGameClass_66x` (`mode.c:260`), não em `main.c`, `ToggleCategoryMode` nem `PatchGamePluginForGCread`.
3. **Limite `d_private` abaixo de 255 bytes (`gcread.c:159-163`):** quando `dir->d_private != NULL`, o código descarta entradas com `priv_len >= sizeof(dir->d_name) - 13u` (`>= 243` bytes), contradizendo o teto de `255` bytes exigido por SC-03.
4. **Rótulo de teste impreciso em `tests/host/test_path.c:9-10`:** `"My homebrews/AwesomeBigHomebre"` possui 30 caracteres **incluindo** `/` (29 sem `/`), enquanto `SC-03` especifica contagem sem `/`.
5. **União `/ISO` fora do `vshitem.c:138`:** em modos não-Pastas, `AddVshItemPatched` chama `IndexCategories(cat_list, "xxx:/PSP/GAME", location)` e não varre `xxx:/ISO` (depende da injeção `@ISOGAME@` do CFW).
6. **Qualidade menor em `utils.c:111` / `lang/category_lite_en.txt:2`:** `gc_utf8_to_unicode` é declarada `void` em `utils.h:26` mas definida `int` em `utils.c:111`, não decodifica sequências UTF-8 de 4 bytes nem verifica limites de `user_buffer[256]`; `lang/category_lite_en.txt:2` contém `"Selects the the display mode"`.

---

## Gate Check

| Gate | Status | Detalhe |
| --- | --- | --- |
| Quick (`mingw32-make test-host`) | **PASS** (`144/144`) | Reexecutado pelo Verifier (7 suítes + controle negativo) |
| Discrimination Sensor | **PASS** (`5/5` killed) | Executado em `%TEMP%` isolado e removido |
| Build (`en`/`pt`/`zz` via Docker) | **PARTIAL** | Reportado em `tests/psp/resultados.md:9-12` (`0` warnings, `rc=2` em `zz`); não reexecutado pelo Verifier |
| Integração PSP (`M1`) | **PARTIAL** | Núcleo `32/32`/PT-BR/`ERR-001` em rodada anterior; falta log do PRX final `bedd4bd5...`, `33` cat, `254/255/256` B e filtro real |
| Matriz (`M1b`, `M2`–`M7`, `>= 128 GB`, `CSO/ZSO/DLC`) | **FAIL / `SEM EVIDÊNCIA`** | Bloqueio obrigatório de homologação |

---

## Summary & Ranked Gaps

1. **[P0 — Bloqueador de homologação]** Executar e registrar em hardware `M1` o PRX final `bedd4bd5...` com fixtures dedicados (`33` categorias, `254/255/256` bytes, filtro externo real, lançamento/retorno ISO/homebrew/PS1/DLC) e reconciliar a contradição de `tests/psp/resultados.md:4` vs `:32`.
2. **[P0 — Bloqueador de matriz]** Coletar evidência física para `M1b`, `M2`–`M5`, `M6` (`FAT32 >= 128 GB`), `M7` (PSP Go `ef0:` ↔ `ms0:` sem VSH reset) e `CSO`/`ZSO`/`DLC`.
3. **[P1 — Wiring / segurança]** Expandir `sc_validate_patch_group` para os demais patches (`ToggleCategoryMode`, `PatchGamePluginForGCread`, `main.c`) e resolver a divergência de `gcread.c:161` (`243` bytes em `d_private` vs meta `255` bytes).
4. **[P1 — Acoplamento de regras puras]** Integrar `sc_project_catalog` no pipeline real (ou documentar formalmente se é apenas referência de spec) e validar `/ISO` em `vshitem.c` para CFWs que não injetam `@ISOGAME@`.
5. **[P2 — Qualidade menor]** Ajustar `ascii30`/`ascii31` em `tests/host/test_path.c:9-10`, alinhar assinatura `gc_utf8_to_unicode` (`utils.h:26` vs `utils.c:111`) com guarda de buffer e corrigir typo `"the the"` em `lang/category_lite_en.txt:2`.

**Estado final do working tree:** nenhuma modificação feita em código/testes/Makefile/README; apenas `.specs/features/modernizacao-category-lite/validation.md` foi criado (verificado via `git status --porcelain`).
