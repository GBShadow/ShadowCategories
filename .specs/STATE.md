# STATE

## Decisions

Nenhuma decisão de arquitetura ativa. As escolhas de produto A1–A7 e a abordagem do [Design](features/modernizacao-category-lite/design.md) são propostas; registrar como decisão transversal somente após revisão, se o compromisso passar os três critérios da skill.

## Handoff

- **Feature:** [Modernização do `category_lite.prx`](features/modernizacao-category-lite/spec.md).
- **Phase / Task:** **Implementação de código, testes host, builds reproduzíveis e documentação operacional concluídos (`T2–T16`, `T17` registrado com lacunas honestas).** Certificação universal (`SC-25`) permanece bloqueada pela ausência de hardware adicional (`M1b`, `M2`–`M7`, `≥ 128 GB`, `CSO/ZSO/DLC`).
- **Completed (commits locais em `master`, sem push):**
  - `T2` (`47fcb08`), `T3` (`fade71e`), `T4` (`1ebe974`), `T5` (`015b4cd`), `T6` (`0ba74b5`), `T7` (`8d272bc`), `T13` (`00bedc5`), `T15` (`80dbc20`).
  - `ERR-001` (`f5971ce`, `35ff0c6`): overflow `filebuf[32]` → `config.mode` corrigido e verificado em hardware.
  - `DEC-TEC-001` (`dfec1e2`, `1f3a910`): `HijackGameClass_66x(32)` portado e comprovado **32/32** no PSP-3000 · 6.61 ARK-4 cIPL.
  - `84d6983`: default `uncategorized = BOTH` sem `gclite.bin`.
  - `9b03083` (`T14`): validação atômica de idioma/filtro, fechamento do FD em `language.c` e guarda `lang_width`.
  - `178b0b5`: `AddCategory` `O(N)`, tie-break sem mutar `mtime`, cache ordenado `O(1)` em `mode.c`.
  - `c927ac8` (`T8`): `profile_rules.{h,c}` + `CASE=profile` (`15/15`) + integração em `main.c`/`mode.c`.
  - `0c4a1c8` (`T9`): `category[256]`, `opened_path/mod_base/user_buffer[320]`, `entry_tmp[256]`, `is_game_folder/has_directories[320]`, validação UTF-8/255 bytes e `d_private` delimitado.
  - `d7176ef` (`T10`): fallback acima de `active_folder_limit`, `Sem categoria` sempre por último em ambos os modos de ordenação, `sc_sort_prefix_len` em `GetCategoryTitle` e `global_pos` no fechamento.
  - `0bd833a` (`T11/T12`): `sc_sort_prefix_len` + guarda de ponteiro em `vshitem.c`/`multims.c`/`context.c`, invalidação por troca de volume `ms0 ↔ ef0` e fechamento de `openfd` pendente.
  - `T16` (`c9ddd22`, `ce2a036`, READMEs PT-BR + EN atualizados com hash validado no smoke).
  - `964654d`: validação de 13 opcodes em `ToggleCategoryMode`, `gc_utf8_to_unicode` via `sc_utf8_decode_one`, typo EN corrigido e `ascii30`/`ascii31` exatos sem `/`.
  - `2f715c2` (`ERR-002`): `context_mode` atualizado em `scePafGetTextPatched` (`gcs0..gcs3`) para as chamadas `GetPageNodeByID` anteriores a `vshGetRegistryValue` no 6.61; `HijackContext` clona sempre de `backup[0]`, invalida `backup` na troca de `mlist`/reload e reutiliza buffer persistente.
  - **Smoke completo em hardware real (`M1`, PSP-3000 · 6.61 ARK-4 cIPL) aprovado pelo usuário** (`964654d` smoke + `2f715c2` `ERR-002` com todas as opções abrindo logo na 1ª tentativa no PRX `50.050` bytes `b6c335b2...`).
- **Verificação final:**
  - Host (`mingw32-make test-host`): **144 passed, 0 failed** (7 suítes).
  - Sensor de discriminação (Verifier): **5/5 mutações mortas**.
  - Builds Docker (`pspdev/pspdev@sha256:197b0f4e483ad9d1a24cf43a1656d2bd19ab372666421d181c37d2b5fbb0b945`, `psp-gcc 15.2.0`, `0` warnings):
    - `en`: `50.026` bytes, `sha256=3b7bcea5bffffd9a701d9ebc69f80b34e6090b53b1f185b4c89255b47ac3f7d9`
    - `pt`: `50.050` bytes, `sha256=b6c335b2c0a3818f0f629fbf6a44b7253332bc314f30dbc9107318efbb1897ed`
- **Next step:** demais plataformas seguem `SEM EVIDÊNCIA` (fixtures de smoke já removidos de `D:\`).
- **Blockers:** sem hardware para `M1b`, `M2`–`M7`, `M6` (`≥ 128 GB`), `CSO/ZSO/DLC` e **PSP Go (`ef0:`)**.
- **Uncommitted files:** `.specs/`, `STATE.md`, `scripts/deploy-psp.ps1` e `tests/psp/`.
- **Branch:** `master` (sem push).
