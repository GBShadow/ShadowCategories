---
id: "DEC-TEC-001"
title: "Realocação da classe de categorias (8 → 32 buckets) no game_plugin_module 6.6x"
date: "2026-12-30"
status: "vigente"
evidence: "verificado"
source_refs:
  - repo: "ShadowCategories"
    path: "mode.c:186-280"
  - repo: "ShadowCategories"
    path: "tests/psp/viabilidade.md"
tags: ["psp", "vsh", "6.61", "ark-4", "folder-mode", "mips"]
---

# DEC-TEC-001 — Realocação da classe de categorias (`8 → 32`) no `game_plugin_module` 6.6x

## Contexto e problema comprovado

O comentário legado em `mode.c:192` afirmava que `HijackGameClass(32)` não era necessário em 6.30+. Em hardware real (**PSP-3000 · 6.61 ARK-4 cIPL**), a busca binária comprovou:
- `i = 0..7` (8 slots, incluindo `Sem categoria`): **funciona**.
- `i >= 8` (testado em `i = 8`, `i = 11`, `i = 21`): **crash com desligamento imediato do PSP**.

O dump somente-leitura de `game_plugin_module` `.text` (`190.664` bytes, `text_size = 0x2E8C8`) revelou que o 6.61 ainda mantém a classe estática de **8 buckets** (`816 + 12 + 8*12 = 924` bytes) em BSS (`text_addr + 0x2E990`, `lo16 = 0xC190`), com 7 loops/limites fixos para `7`/`8`/`924`, 87 referências `addiu rd, rs, 0xC190` e 2 acessos interiores diretos (`+4` em `+0x0184C..0x01854` e `+12` em `+0x098D8..0x098DC`).

## Decisão

Portar `HijackGameClass_66x(32)` em `mode.c` com:
1. **Validação estrita de assinatura** dos 12 opcodes esperados antes de modificar qualquer instrução (protege contra firmwares/variantes incompatíveis sem patch parcial).
2. **Alocação na heap** de `816 + 12 + (32 * 12) = 1.212` bytes (`sce_paf_private_malloc`), zerada e gravada em `*(void **)(text_addr + 0x2E990)`.
3. **Atualização dos 7 limites/loops** (`+0x1AAC4`, `+0x1AAFC`, `+0x1AB68`, `+0x1ABD8`, `+0x1AF4C`, `+0x1AFEC`, `+0x1B174`).
4. **2 trampolins MIPS mínimos** (preservando `$v0` no retorno de `+0x0184C`) para os acessos `+4` e `+12`, mais reescrita das 87 instruções `addiu rd, rs, 0xC190` para `lw rd, 0xC190(rs)`.

## Evidência em hardware real

No PSP-3000 6.61 ARK-4 cIPL (`category_lite_run7_32cats_SUCCESS.log`):
- `HijackGameClass_66x: ok, items=32, size=1212, refs=87, buf=08A38C40`
- **32/32** categorias distintas exibidas via `GetCategoryTitle` (`__SC_T01..__SC_T29`, `__SC_T30_Ação`, `__SC_T31` e `Sem categoria`), sem crash.

## Limite conhecido

A assinatura foi validada em **6.61 ARK-4 cIPL**. Perfis **6.60**, **PRO-C2** e **LME** ainda precisam de verificação em hardware; se o opcode divergir, a função aborta com segurança sem aplicar patch parcial.
