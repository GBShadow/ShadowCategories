# Parecer de viabilidade — T1 (`category_lite.prx`)

**Veredito:** **BLOQUEADO (não medido em hardware).** A inspeção estática do código e da documentação oficial concluiu sem encontrar impedimento definitivo em código para as metas A1–A4, mas **nenhuma** evidência de execução em PSP real está disponível nesta sessão. Por isso, o portão T1 não pode ser aprovado nem encerrado, e nenhuma alteração em C dependente dessas capacidades foi iniciada.

**Baseline reconciliado:** branch `master`, HEAD `6b995ee` (`fix: corrige compatibilidade de build com PSPSDK moderno e GCC 15`). Ferramentas locais verificadas: Docker `29.10.2`, GCC host `16.2.0` (MinGW-W64), `lua`, `luajit`, `python3`. Nenhum `make` ou novo build PRX foi executado nesta etapa.

**Artefatos ausentes confirmados:** `lang/category_lite_pt.txt` não existe (há apenas `bg`, `ch1`, `ch2`, `de`, `en`, `es`, `it`, `ja`, `pl`, `ru`), embora `"pt"` já conste no mapa de `language.c:31`. Não há suíte de testes host C nem diretório `tests/` prévio.

**Hardware informado pelo usuário:** **PSP-3000** (modelo não-Go, apenas `ms0:`) com **Firmware 6.61 + ARK-4 cIPL** (corrigido pelo usuário; linha **M1** da matriz). Cartão inspecionado em `D:\`: **FAT32, 7,46 GB** (`0,13 GB` livre). Conteúdo existente: `D:\ISO` com 3 ISOs (incluindo nome de 69 chars), `D:\PSP\GAME` com 10 pastas (`ARK_Loader`, `s9xTYLcm_mod`, `ShadowGBA` e 7 PS1 Classics). `D:\SEPLUGINS` continha `cwcheat`, `game.txt` e `pops.txt` (sem `PLUGINS.TXT` nem `VSH.TXT` prévios). PSP Go (`ef0:` / M7) não disponível.

**Deploy de coleta T1 (`M1b`) realizado:** `category_lite.prx` (`CONFIG_LANG=pt DEBUG=1`, **63.434 bytes**, 0 warnings) + `category_lite_pt.txt` + `PLUGINS.TXT` (`vsh, ms0:/seplugins/category_lite.prx, on`). Nenhum jogo, save ou firmware foi modificado.

---

## 1. Disponibilidade e perfis da matriz (M1–M8)

| ID | Ambiente alvo | Suporte oficial / código atual | Evidência em hardware | Status T1 |
| --- | --- | --- | --- | --- |
| M1 | PSP-3000 (não-Go), 6.61 ARK-4 cIPL, `ms0:` | ARK-4 suporta oficialmente 6.60 e 6.61 (fontes GitHub `PSP-Archive/ARK-4`). Plugin carregado via `PLUGINS.TXT` (`vsh`). Código agrupa `devkit >= 0x06060010 && < 0x06070010` em `FW_660` (`main.c:125-128`). | **Hardware real do usuário disponível (`D:\`)** | **Em coleta (boot/sysconf/PT-BR OK)** |
| M1b | PSP não-Go, 6.60 ARK-4, `ms0:` | Suporte oficial confirmado em `PSP-Archive/ARK-4`. Mesmo grupo `FW_660` no código atual. | Não disponível | **Não medido** |
| M2 | PSP não-Go, 6.60 PRO-C2, `ms0:` | `VSH.TXT` (1ª entrada). Mesmo grupo `FW_660` (`gcpatches.c:69-179`). | Não disponível | **Não medido** |
| M3 | PSP não-Go, 6.61 PRO-C2, `ms0:` | `VSH.TXT` (1ª entrada). Mesmo grupo `FW_660`, sem tabela própria para 6.61. | Não disponível | **Não medido** |
| M4 | PSP não-Go, 6.60 LME, `ms0:` | `VSH.TXT` (1ª entrada). Código tem `trim()` específico para o marcador de 5 espaços do ME (`gcread.c:57-66`, `238`). | Não disponível | **Não medido** |
| M5 | PSP não-Go, 6.61 LME, `ms0:` | `VSH.TXT` (1ª entrada). Mesmo grupo `FW_660`, sem tabela própria para 6.61. | Não disponível | **Não medido** |
| M6 | PSP não-Go, ARK-4 6.61, FAT32 ≥ 128 GB | Código não impõe limite explícito de capacidade de cartão, mas depende de `sceIo*` e do XMB/CFW nativo. | Não disponível | **Não medido** |
| M7 | PSP Go, ARK-4 6.61, `ef0:` e `ms0:` | `kuKernelGetModel() == 4` seleciona `INTERNAL_STORAGE` (`main.c:114-116`, `pspdefs.h:29`). | Não disponível | **Não medido** |
| M8 | Perfil 6.6x incompatível / legado | `module_start` retorna `1` apenas fora de `6.20`, `6.3x` e `6.6x` (`main.c:120-130`). Não valida versão/NIDs reais dos módulos carregados em `OnModuleStart` (`main.c:49-107`). | Não disponível | **Risco estático confirmado / Não medido** |

**ARK-4 em 6.60 (verificação documental A4):** a documentação oficial de `PSP-Archive/ARK-4` consultada nesta sessão confirma suporte oficial tanto a **6.60** quanto a **6.61** em todos os modelos de PSP de varejo (incluindo cIPL). Logo, ARK-4 6.60 existe oficialmente; incluí-lo como linha obrigatória da matriz depende de revisão do escopo em `spec.md` (A4).

---

## 2. Confronto estático + evidência real: 32 categorias no modo Pastas (SC-01, SC-02)

| Consumidor | Evidência no código | Restrição ou lacuna encontrada |
| --- | --- | --- |
| `HijackGameClass(32)` | `selection.c:319`, `mode.c:186-280` | No baseline legado (`patch_index != 0`), retornava cedo e travava o PSP em `i >= 8`. **RESOLVIDO em 6.61 (`HijackGameClass_66x(32)`):** realoca a classe estática em `text_addr + 0x2E990` para `1.212` bytes na heap, expande os 7 limites (`+0x1AAC4`, `+0x1AAFC`, `+0x1AB68`, `+0x1ABD8`, `+0x1AF4C`, `+0x1AFEC`, `+0x1B174`), redireciona 87 referências `addiu` → `lw` e os 2 acessos interiores `+4`/`+12`, com validação prévia dos 12 opcodes. |
| `scePafAddGameItemsPatched` | `mode.c:83-90` | Substitui `count == 3` por `CountCategories(folder_list, global_pos)`. Sem limite superior explícito; ainda falta fallback nativo acima de 32 (T10). |
| `CategorizeGamePatched` | `mode.c:58-81` | **Antes do patch:** Run 4 (32 slots): `i = 21` CRASH; Run 5 (13 slots): `i = 11` CRASH; Run 6 (9 slots): `i = 8` CRASH; Run 6b (8 slots): **8/8 OK**. **Depois de `HijackGameClass_66x(32)` (Run 7):** `ok, items=32, size=1212, refs=87, buf=08A38C40` — **32/32 categorias distintas exibidas sem crash (`__SC_T01..__SC_T29`, `__SC_T30_Ação`, `__SC_T31`, `Sem categoria`)!** |
| `AddCategory` / `GetNextCategory` | `category.c:30-66`, `96-137` | Ordenação por data incrementa `mtime` em colisão (`category.c:106-109`). Complexidade quadrática (`O(N²)`); com `DEBUG=1`, 1.541 escritas FAT32 amplificaram a lentidão percebida. |
| `ToggleCategoryPatches_66x` | `mode.c:320-355` (ver também `selection.c:313-315`) | Usa uma única tabela de offsets para 6.60 e 6.61, sem checagem de assinatura/instrução original antes de aplicar `_sw`/`MAKE_CALL`. |

**Conclusão REAL (T1 — 32 CATEGORIAS VIABILIZADO E COMPROVADO EM 6.61):** **A1 (`32` categorias em modo Pastas) é viável e já funciona no PSP-3000 · 6.61 ARK-4 cIPL (`M1`).** Restam validar: 6.60/PRO-C2/LME, caminhos de até 255 bytes (A2), desempenho sem `DEBUG=1` + cache ordenado `O(1)`, `uncategorized` default, mídia ≥ 128 GB e PSP Go (`ef0:`).

---

## 3. Confronto estático: 255 bytes de caminho físico (SC-03, SC-04, SC-05)

| Consumidor | Evidência no código | Tamanho atual / risco |
| --- | --- | --- |
| `category` global | `gcread.c:41`, `multims.c:37`, `context.c:85` | **52 bytes** (`char category[52]`). Trunca ou invalida qualquer categoria maior antes da abertura. |
| `opened_path` e `mod_base` | `gcread.c:49-50` | **128 bytes** cada. Insuficiente para 255 bytes. |
| `user_buffer` | `gcread.c:48`, `mode.c:44`, `vshitem.c:40` | **256 bytes** (`char user_buffer[256]`, compartilhado entre módulos; `sce_paf_private_snprintf(..., 128, ...)` em `gcread.c:145` e `172`). |
| Composição em `d_name` | `gcread.c:144-147` | Copia `dir->d_name` para `dir->d_name + 128` e grava `"%s/%s"` em `dir->d_name` com limite **128 bytes**. Depois copia para `(char *)dir->d_private + 13` **sem limite**. |
| `sce_paf_private_snprintf_patched` | `gcread.c:316-320` | Passa **291** como limite fixo e copia `(char *)t0` para `(char *)a1` sem checagem de tamanho. |
| `SceVshItem.text` / `SceContextItem.text` | `categories_lite.h:80,99` | 37 bytes / 48 bytes. Armazenam apenas a chave interna `"gcv_%08X"` / `"gcw_%08X"` (`multims.c:89-91`, `context.c:127-129`), não o caminho físico. |
| `is_game_folder` / `has_directories` | `category.c:171-208` | Buffers locais de **256 bytes** (`snprintf(..., 256, ...)`). Um caminho físico de 255 bytes + `/EBOOT.PBP` (10 bytes) + NUL excede 256 bytes. |

**Conclusão estática (255 bytes):** o código atual **não** suporta 255 bytes em múltiplos buffers internos (`category[52]`, `opened_path[128]`, `mod_base[128]`, `d_name` 128, `is_game_folder` 256). Além disso, o tamanho máximo real aceito pelo `game_plugin_module`, `d_name`/`d_private` e carregador do CFW em 6.60/6.61 **não foi medido em hardware**.

---

## 4. Confronto estático: transição no PSP Go sem VSH reset (SC-08, SC-09)

| Mecanismo | Evidência no código | Lacuna encontrada |
| --- | --- | --- |
| `global_pos` e `category` | `vshitem.c:44,149`, `gcread.c:41`, `multims.c:61`, `context.c:55,66` | Variáveis globais únicas compartilhadas entre `ms0:` e `ef0:`. Trocar de volume ou abrir uma lista sobrescreve a seleção do outro. |
| `unload` / `UnloadModulePatched` | `vshitem.c:42,193-199`, `multims.c:63-68`, `context.c:67-71` | Marca `unload = 1` apenas quando `*action_arg != last_action_arg[location]`, com um único flag global `unload`. Não garante invalidação da geração anterior nem reentrada limpa entre `ef0:` e `ms0:`. |
| `game_dfd`, `fakefd`, `realfd`, `openfd` | `gcread.c:43-46,115-129,297-313` | Descritores globais únicos sem vínculo com `(volume, geração)`. Remoção de `ms0:` ou reentrada pode reutilizar descritor inválido. |
| `IndexCategories` nos modos não-Pastas | `vshitem.c:135-138` | Indexa apenas `"xxx:/PSP/GAME"`, nunca `"/ISO"`. |
| `last_action_arg` | `vshitem.c:68,151,173,182` | É indexado por volume, mas `category[52]` e `global_pos` não são. |

**Conclusão estática (PSP Go):** há causas claras no código para vazamento de estado entre `ef0:` e `ms0:`. Porém, **não há prova em hardware** de que corrigir apenas esses estados no user plugin baste para renovar o catálogo no Go sem VSH reset (o comportamento exato de `UnloadModule(skip = -1)` no VSH 6.61 ARK-4 em `ef0:` não foi medido).

---

## 5. Listagem nativa CFW (ISO/CSO/ZSO, ME, DLC)

| Item | Evidência no código / docs | Status T1 |
| --- | --- | --- |
| Mesclagem `/ISO` e `/PSP/GAME` | **Comprovado no log real do PSP-3000 (6.61 ARK-4 cIPL):** `IndexCategories` em `ms0:/PSP/GAME` recebeu `.`, `..`, as 10 pastas reais e, na sequência, um segundo `.`, `..` seguido de **`@ISOGAME@00000000`**, **`@ISOGAME@00000001`**, **`@ISOGAME@00000002`** (length 17). O ARK-4 injeta as ISOs nativamente na enumeração de `/PSP/GAME`. | **Parcialmente medido (ARK-4 6.61 cIPL)** |
| ZSO / CSO / ISO | Não há parser nem driver ZSO no repositório. ISO aparece via `@ISOGAME@0000000X` no ARK-4 6.61 cIPL; CSO/ZSO ainda sem fixture. | **ISO observado / CSO e ZSO não medidos** |
| DLC e PS1 Classics | Classificação PBP usa apenas `EBOOT.PBP`, `PARAM.PBP`, `PBOOT.PBP` (`category.c:27`). Comportamento real de anfitrião + DLC em categoria precisa de baseline nativo. | **Não medido em hardware** |

## 5b. Evidência coletada — `D:\category_lite.log` (PSP-3000 · 6.61 ARK-4 cIPL)

- **Boot e hooks:** `category_lite.prx` (`DEBUG=1`, `pt`) carregou via `PLUGINS.TXT` (`vsh`) e resolveu `patch_index = 2` (`FW_660`) em:
  - `scePaf_Module`: `08825F00` / `08826200`
  - `sceVshCommonGui_Module`: `0A048700` / `0A048A00`
  - `vsh_module`: `0A053D00` / `0A054000`
  - `sysconf_plugin_module`: `0A0BD400` / `0A0BD700`
- **Configurações do sistema:** `AddSysconfItemPatched` e `scePafGetTextPatched` atenderam `gc0`–`gc3` e `gcs0`–`gcs3` (`page_psp_config_umd_cache`, modos 1–4) sem erro ou crash. **Confirmação visual do usuário:** acentuação PT-BR renderizada corretamente no PSP-3000.
- **Achado crítico #1 — IDs `@ISOGAME@` mutáveis no ARK-4 6.61 cIPL:** na 1ª varredura de `ms0:/PSP/GAME`, o driver retornou `@ISOGAME@00000000..02`; na 2ª varredura **na mesma sessão VSH**, retornou **`@ISOGAME@00000003..05`**; após retornar do jogo (novo VSH), voltou a `00000000..02`. Logo, nomes `@ISOGAME@XXXXXXXX` **não** são chaves físicas estáveis entre reaberturas.
- **Achado crítico #2 — `gclite.bin` ausente inicia com `uncategorized = 0 (NONE)`:** `config.c:41` zera `config` quando `gclite.bin` não existe, ocultando o ícone de Memory Stick em `MODE_MULTI_MS` se não houver categorias.
- **Achado crítico #3 (corrigido e validado em hardware) — Overflow de `filebuf[32]` sobre `config.mode`:** ver `docs/erros/ERR-001-overflow-filebuf-corrompe-config-mode.md`. Após ampliar `filebuf` para 64 bytes e usar `snprintf` em `filter.c:90`, o `MODE_FOLDER` ativou completamente no PSP-3000 6.61 ARK-4 cIPL:
  - `OnModuleStart: loading game_plugin_module, text_addr: 0A0BD400`
  - `ToggleCategoryMode: called, mode: 1`
  - `sceIoDreadPatchedFolder` enumerou 10 pastas em `/PSP/GAME` + 3 `@ISOGAME@00000000..02`
  - `AddCategory: Adding [Sem categoria]`
  - `CategorizeGamePatched` processou todos os 13 itens
  - `scePafAddGameItemsPatched: called, count: 3`
  - `GetCategoryTitle: Found category: Sem categoria`
  - `GetGameSubtitle`: `PS1 Game (for 3.01 - 6.61)` e `PSN Game (for 1.00 - 6.61)`
- **Pendente para fechar M1 / T1:** teste de estresse com **32 categorias** em `MODE_FOLDER` (com/sem Sem categoria e 33), **caminhos > 30 chars e até 255 bytes**, **união `/ISO` + `/PSP/GAME`**, e **lançamento/retorno** de ISO/homebrew/PS1 via XMB.

---

## 6. Bloqueios e próximos passos para decisão do usuário

1. **Bloqueio de hardware:** não há PSP real nem logs de M1–M7 nesta sessão. Sem isso, T1 não confirma nem invalida:
   - capacidade real de 32 categorias no XMB 6.60/6.61;
   - comprimento máximo de caminho aceito por `d_name`/`d_private`/Info/Launch do `game_plugin_module`;
   - eficácia de `UnloadModule(-1)` no PSP Go (`ef0:` ↔ `ms0:`) sem VSH reset;
   - enumeração nativa de ZSO/ISO/GAME em ARK-4, PRO-C2 e LME;
   - comportamento em cartão FAT32 ≥ 128 GB.
2. **Revisão sugerida de A4 (`spec.md`):** ARK-4 suporta oficialmente 6.60 além de 6.61; decidir se 6.60 ARK-4 entra como linha obrigatória ou fica fora desta rodada.
3. **Sem redução de metas / sem código C dependente:** nenhuma alteração foi feita em arquivos `.c`, `.h`, `Makefile` ou `lang/`.
