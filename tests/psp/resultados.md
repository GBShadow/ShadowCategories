# Resultados da homologação — `category_lite.prx` (T17)

**Data:** 2026-12-30  
**Veredito:** **APROVADO PARCIALMENTE** (regras host `144/144`, sensor de discriminação `5/5` mortos, builds `en`/`pt` reproduzíveis com `0` warnings e PRX candidato `50.050` bytes `b6c335b2...` — commit `2f715c2` — confirmado em hardware no `M1`, incluindo correção `ERR-002` dos menus de Configurações na 1ª abertura; **não** homologado como suporte universal porque não há hardware para `M1b`, `M2`–`M7`, `≥ 128 GB`, `CSO/ZSO/DLC`, nem fixture de `33` categorias / `254–256` bytes).

## Artefatos candidatos

- **Toolchain:** `pspdev/pspdev@sha256:197b0f4e483ad9d1a24cf43a1656d2bd19ab372666421d181c37d2b5fbb0b945`, `psp-gcc (GCC) 15.2.0`
- **Build `en` (commit `2f715c2`):** `50.026` bytes, `sha256=3b7bcea5bffffd9a701d9ebc69f80b34e6090b53b1f185b4c89255b47ac3f7d9` (`0` warnings)
- **Build `pt` (commit `2f715c2`):** `50.050` bytes, `sha256=b6c335b2c0a3818f0f629fbf6a44b7253332bc314f30dbc9107318efbb1897ed` (`0` warnings)
- **Idioma inválido (`CONFIG_LANG=zz`):** `rc=2`, `Makefile:30: *** CONFIG_LANG 'zz' invalido: lang/category_lite_zz.txt nao encontrado.  Stop.`

## Resultados host (`mingw32-make test-host`, sem PSPSDK)

| Família | Resultado | Requisitos cobertos |
| --- | --- | --- |
| `runner` (+ controle negativo) | `1 passed, 0 failed` (exit ≠ 0 confirmado no negativo) | SC-24 |
| `path` | `17 passed, 0 failed` | SC-03, SC-04, SC-05, SC-24 |
| `catalog` | `31 passed, 0 failed` | SC-01, SC-02, SC-11, SC-16, SC-17, SC-24 |
| `filter` | `12 passed, 0 failed` | SC-15, SC-24 |
| `language` | `22 passed, 0 failed` | SC-19, SC-20, SC-24 |
| `language-assets` | `46 passed, 0 failed` | SC-18, SC-24 |
| `profile` | `15 passed, 0 failed` | SC-06, SC-10, SC-24 |
| **Total** | **`144 passed, 0 failed`** | — |

## Matriz de hardware / emulador (M1–M9)

| ID | Ambiente | Status | Evidência / observação |
| --- | --- | --- | --- |
| **M1** | PSP-3000, 6.61 ARK-4 cIPL, `ms0:` (FAT32 7,46 GB) | **PASS (núcleo + smoke + ERR-002)** | **PRX candidato `50.050` bytes (`b6c335b2...`, commit `2f715c2`) validado pelo usuário no PSP-3000 6.61 ARK-4 cIPL:**<br>- **Configurações do sistema (`ERR-002`):** todas as opções aparecem logo na **1ª abertura** (`Modo de categoria` com 3 opções incluindo `Pastas`, `Mostrar sem categoria` com 4 opções), com buffer reutilizável e clone de `backup[0]` em `HijackContext`.<br>- **Smoke anterior (`964654d`, `49.322` bytes):** `__SmokeVazia` ocultada, `Sem categoria` por último em ambos os modos de ordenação, `01_Ação` exibindo apenas 1 item (`__OcultaPorFiltro` ocultado por `gclite_filter.txt` sem `\n` final — `SC-15`), `02_Longa` (47 chars) sem travar, prefixos `01`/`02`/`99` removidos, `SemPrefixo` inteiro, 3 modos OK.<br>- Evidências anteriores da mesma linha: boot `PLUGINS.TXT`, PT-BR acentos OK, `ERR-001` (`filebuf[64]`), **32/32 categorias rápidas** (`HijackGameClass_66x(32)`, `DEC-TEC-001`, `refs=87`, `size=1212`).<br>- **Pendente:** fixtures de `33` categorias (fallback), `254/255/256` bytes e `CSO/ZSO/DLC`. |
| **M1b** | PSP não-Go, 6.60 ARK-4, `ms0:` | **SEM EVIDÊNCIA** | Sem hardware 6.60 disponível. Assinatura em `HijackGameClass_66x` protege contra patch parcial se divergir. |
| **M2** | PSP não-Go, 6.60 PRO-C2, `ms0:` | **SEM EVIDÊNCIA** | Sem hardware disponível. |
| **M3** | PSP não-Go, 6.61 PRO-C2, `ms0:` | **SEM EVIDÊNCIA** | Sem hardware disponível. |
| **M4** | PSP não-Go, 6.60 LME, `ms0:` | **SEM EVIDÊNCIA** | Sem hardware disponível. |
| **M5** | PSP não-Go, 6.61 LME, `ms0:` | **SEM EVIDÊNCIA** | Sem hardware disponível. |
| **M6** | PSP não-Go, ARK-4 6.61, FAT32 ≥ 128 GB | **SEM EVIDÊNCIA** | Testado apenas cartão FAT32 de **7,46 GB**; sem mídia ≥ 128 GB disponível. |
| **M7** | PSP Go, 6.61 ARK-4, `ef0:` e `ms0:` | **SEM EVIDÊNCIA** | Sem hardware PSP Go disponível. Guarda de invalidação na troca `ms0 ↔ ef0` foi aplicada em `multims.c`/`context.c` (`0bd833a`), mas não certificada em VSH real no Go. |
| **M8** | Perfil 6.6x incompatível / legado | **PASS (host)** | `CASE=profile` (`15/15`) comprova `0` escritas parciais em assinatura incompatível ou offset fora de `text_size`. Hardware legado não testado. |
| **M9** | PPSSPP `v2.0.2` (smoke complementar) | **SEM EVIDÊNCIA** | Executável instalado no Windows; não usado como prova de hooks VSH/CFW (fora da capacidade do emulador). |

## Lacunas abertas que bloqueiam certificação completa (SC-25)

1. Evidência física dedicada para `33` categorias (fallback), caminhos de fronteira `254/255/256` bytes e filtro em `M1`.
2. Evidência física para `M1b`, `M2`–`M7`, `M6` (`≥ 128 GB`), `CSO`, `ZSO`, `DLC` e **PSP Go (`ef0:`)**.
3. `tests/psp/resultados.md` não substitui a verificação independente (`Verifier`) exigida pela skill `spec-driven` antes de encerrar formalmente a feature.
