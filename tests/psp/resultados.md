# Resultados da homologação — `category_lite.prx` (T17)

**Data:** 2026-12-30  
**Veredito:** **APROVADO PARCIALMENTE** (regras host `144/144`, sensor de discriminação `5/5` mortos, builds `en`/`pt` reproduzíveis na CI com `0` warnings e PRX candidato `51.154` bytes `73b96e45...` — commit `6c1e116` — confirmado em hardware no `M1` incluindo `ERR-002`, fallback `SC-02` de `33` categorias e fronteira física `146/255/256/279` bytes; **não** homologado como suporte universal porque não há hardware para `M1b`, `M2`–`M7`, `≥ 128 GB` nem `CSO/ZSO/DLC`).

## Artefatos candidatos

- **Toolchain:** `pspdev/pspdev@sha256:197b0f4e483ad9d1a24cf43a1656d2bd19ab372666421d181c37d2b5fbb0b945`, `psp-gcc (GCC) 15.2.0`
- **Build `en` (commit `6c1e116`, LF via `.gitattributes`):** `51.110` bytes, `sha256=21dfc3048f02b649443f8ff0585747fb3944473f91ac4a0d83ce57123d65d5f0` (`0` warnings)
- **Build `pt` (commit `6c1e116`):** `51.154` bytes, `sha256=73b96e457e06847d232a66a5fba7d3718242b66469ec7e56946a73c9ff6b54db` (`0` warnings)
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
| **M1** | PSP-3000, 6.61 ARK-4 cIPL, `ms0:` (FAT32 7,46 GB) | **PASS (núcleo + smoke + `ERR-002` + `ERR-003`)** | **PRX candidato `51.154` bytes (`73b96e45...`, commit `6c1e116`) validado pelo usuário no PSP-3000 6.61 ARK-4 cIPL:**<br>- **Fallback `33` categorias (`SC-02`/`ERR-003`):** lista plana nativa real sem pastas vazias (`ToggleCategoryMode(0)` + `MODE_ALL`) e retorno automático ao modo Pastas com `<= 32`.<br>- **Fronteira de caminho físico (`SC-03`/`SC-04`/`ERR-003`):** `146` e `255` bytes completos aceitos; `256` e `279` bytes ignorados sem desligar o PSP (`dir->d_private == NULL` no 6.61).<br>- **Hardening `gcread` (`18b8f5d`):** 10 opcodes verificados antes do patch.<br>- **Configurações do sistema (`ERR-002`):** todas as opções na **1ª abertura**.<br>- **Smoke e núcleo anteriores:** boot `PLUGINS.TXT`, PT-BR acentos, `ERR-001` (`filebuf[64]`), **32/32 categorias rápidas**, `__SmokeVazia` ocultada, filtro sem `\n` final, prefixo `XX` + `SemPrefixo` inteiro, `Sem categoria` por último e 3 modos OK.<br>- **Pendente em `M1`:** fixtures dedicados de `CSO/ZSO/DLC`. |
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

1. Evidência física dedicada para `CSO`, `ZSO` e `DLC` em `M1`.
2. Evidência física para `M1b`, `M2`–`M7`, `M6` (`≥ 128 GB`), `CSO`, `ZSO`, `DLC` e **PSP Go (`ef0:`)**.
3. `tests/psp/resultados.md` não substitui a verificação independente (`Verifier`) exigida pela skill `spec-driven` antes de encerrar formalmente a feature.
