# Roadmap & Sugestões Futuras — ShadowCategories

Este documento registra as sugestões de evolução e pendências fora do ciclo já validado no **PSP-3000 · 6.61 ARK-4 cIPL** (`M1`), para priorização em rodadas futuras.

> **Referência do estado atual:** ver [`tests/psp/resultados.md`](../tests/psp/resultados.md), [`docs/INDEX.md`](./INDEX.md) e [`.specs/features/modernizacao-category-lite/validation.md`](../.specs/features/modernizacao-category-lite/validation.md).

---

## 1. Novas funcionalidades (maior impacto)

| Item | Descrição | Complexidade | Notas / cuidados |
| --- | --- | --- | --- |
| **64 ou 128 categorias no modo Pastas** | Expandir `HijackGameClass_66x(N)` além de `32` (`64` ≈ `1,6 KB`, `128` ≈ `2,4 KB` na heap do `game_plugin_module`) ou implementar paginação em blocos de `32`. | Média (buckets) / Alta (paginação) | Medir uso de RAM, tempo de abertura e scroll real no PSP-3000; revisar `active_folder_limit`, `MAX_CACHED_CATS` (`64` em `mode.c`) e `SC-01`/`SC-02`. |
| **Varredura direta de `xxx:/ISO` em `vshitem.c`** | Nos modos *Múltiplos MS* e *Menu contextual*, `vshitem.c:138` varre hoje apenas `xxx:/PSP/GAME` (dependendo do `@ISOGAME@` do ARK-4). | Média | Permite independência de CFW (PRO-C2 / LME) e integração real de `sc_project_catalog` (`catalog_rules.c`) para unificação `/ISO` + `/PSP/GAME` (`SC-11`). |
| **Evolução de `gclite_filter.txt`** | Aceitar linhas de comentário (`# ...`) e diferenciar ocultação de **categoria** vs **pasta de jogo individual**. | Baixa | Preservar compatibilidade total com regras exatas atuais (`SC-15`) e manter cobertura em `tests/host/test_filter.c`. |
| **UX no XMB (contador / última categoria)** | Exibir quantidade de itens no subtítulo da categoria no modo Pastas (ex.: `12 itens`) ou restaurar a última categoria aberta. | Média | Validar espaço de texto UTF-8/UTF-16 em `user_buffer` e custo de contagem no `mode.c`. |
| **Eliminar colisão `ms0:` ↔ `ef0:` em `multims.c`** | Hoje `PSPMS_MULTIMS_SENTINEL = 100` e `PSPGO_MULTIMS_SENTINEL = 1000` (acima de `900` categorias no `ms0:` colide com `ef0:`). | Baixa | Separar faixas ou usar guarda explícita de limite em `PatchAddVshItemForMultiMs`. |

---

## 2. Robustez, testes e segurança

| Item | Descrição | Complexidade | Notas / cuidados |
| --- | --- | --- | --- |
| **Testes host de regressão para `ERR-001`, `ERR-002` e `ERR-003`** | Extrair lógica pura de `HijackContext` (clone de `backup[0]`, invalidação por `mlist`, buffer reutilizável), `CheckFolderOverflowFallback` (`32` vs `33`) e validação do caminho físico completo (`ms0:/PSP/GAME/<cat>/<pasta>/EBOOT.PBP` ≤ `255` bytes). | Média | Permite capturar regressões na CI antes de copiar para o PSP físico. |
| **Validação de opcodes em `selection.c`** | Estender `sc_validate_patch_group` para `PatchSelection` (fechando 100% dos patches do `game_plugin_module`). | Baixa | Capturar opcodes verificados do dump 6.61 antes de adicionar a checagem. |
| **Verificação de `user_buffer[256]` em `sysconf.c` / `mode.c`** | Revisar truncamento seguro de UTF-16 (`wchar_t`) em `gc_utf8_to_unicode` para títulos/subtítulos muito longos (`120+` caracteres). | Baixa | Evita overflow caso uma categoria de `120+` chars ASCII/UTF-8 ou tradução longa passe para `user_buffer[256]`. |

---

## 3. Matriz de hardware / CFW pendente (`SEM EVIDÊNCIA`)

| Ambiente | O que validar |
| --- | --- |
| **PSP-3000 · 6.61 ARK-4 cIPL (`M1`)** | Fixtures dedicados de `CSO`, `ZSO` e `DLC` (núcleo, `32/32`, fallback `33+`, fronteira `146/255/256/279`, `ERR-001/002/003` já validados). |
| **PSP não-Go · 6.60 ARK-4 (`M1b`)** | Confirmar se `HijackGameClass_66x`, `ToggleCategoryMode`, `PatchGamePluginForGCread` e `ERR-002` batem opcodes no `6.60`. |
| **PSP não-Go · PRO-C2 (`M2/M3`) e LME (`M4/M5`)** | Boot via `VSH.TXT`, modos de exibição, `/ISO` sem `@ISOGAME@` e `ERR-002` nas Configurações do sistema. |
| **Cartão FAT32 ≥ 128 GB (`M6`)** | Capacidade/espaço livre exibidos, navegação e abertura de itens inicial/final sem perda de dados. |
| **PSP Go · 6.61 ARK-4 (`ef0:`, `M7`)** | Troca a quente `ef0:A → ef0:B → ms0:A → ef0:A` sem VSH reset, suspensão/retomada e tradução externa em `ef0:/seplugins`. |

---

## 4. Ecossistema e distribuição

- **Traduções adicionais:** revisar e empacotar outros idiomas em `lang/` (ex.: `es`, `fr`) seguindo a regra UTF-8 sem BOM (`21` linhas, até `255` bytes por linha).
- **Documentação para colaboradores:** manter `docs/INDEX.md` sem drift (`python3 scripts/sync_docs.py --check`) e exigir preenchimento do template `.github/ISSUE_TEMPLATE/bug_report.yml` em relatos de compatibilidade.
