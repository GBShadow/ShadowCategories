# ShadowCategories (Fork Privado de Game Categories Lite / `gclite`)

![ShadowCategories](./assets/shadowcategories-banner-pt.jpg)

**[Português (BR)](./README.md)** · **[English](./README.en.md)**

Fork privado de desenvolvimento e modernização do **Game Categories Lite (`category_lite.prx`)**, plugin VSH/XMB para organizar jogos (ISO/CSO/ZSO), homebrews, PS1 Classics e DLCs em categorias/pastas no **PlayStation Portable (PSP)**.

> **Nota sobre o repositório:** o GitHub não permite forks privados de repositórios públicos. Este repositório é um mirror/espelho privado com o remote `upstream` apontando para o repositório público original [`codestation/gclite`](https://github.com/codestation/gclite).

---

## 🎯 Objetivo do Fork

Modernizar e expandir o `category_lite.prx` para o ecossistema atual de PSP:

- Compilação limpa no toolchain moderno [`pspdev/pspdev`](https://github.com/pspdev/pspdev) (`pspsdk`).
- Melhor suporte a **6.60 / 6.61** e CFWs atuais (**ARK-4**, PRO-C2, LME), incluindo integração com `ef0:` (PSP Go) e cartões SD grandes (128 GB+).
- Superar limitações clássicas do *folder mode* (máximo de 8 categorias, limite de 30 caracteres em `categoria/pasta` e tratamento de nomes UTF-8/acentos).
- Atualizar e expandir traduções (incluindo revisão de `pt` / `pt-BR`).

---

## 📚 Referências do Projeto

### Upstream e Forks Relacionados
- **Repositório original (upstream):** [codestation/gclite](https://github.com/codestation/gclite)
- **Fork relacionado (commits já incorporados no upstream):** [ticky/game-categories-lite](https://github.com/ticky/game-categories-lite)
- **Documentação original preservada:** [`readme.txt`](./readme.txt)
- **Roadmap e sugestões futuras:** [`docs/ROADMAP.md`](./docs/ROADMAP.md)
- **Licença:** GNU General Public License v3.0 ([`COPYING.txt`](./COPYING.txt))

### Ecossistema e Toolchain
- **ARK-4 CFW (padrão atual de CFW para PSP/Vita):** [PSP-Archive/ARK-4](https://github.com/PSP-Archive/ARK-4)
- **Documentação de plugins do ARK-4:** [PSP-Archive/ARK-4 Wiki — Plugins](https://github.com/PSP-Archive/ARK-4/wiki/Plugins)
- **Toolchain / SDK oficial moderno:** [pspdev/pspdev](https://github.com/pspdev/pspdev) e [pspdev/pspsdk](https://github.com/pspdev/pspsdk)
- **Lista curada da cena PSP:** [jeromeberg/awesome-psp](https://github.com/jeromeberg/awesome-psp)

### Créditos Originais
- **Autor deste fork base (`gclite`):** Codestation.
- **Base original:** Bubbletune (*Game Categories Revised v12 / GCR* e *Game Categories Light v1.3 / GCL*).
- **Contribuições e traduções:** `ticky`, `azumukupoe`, `Nekmo`, `raing3`, `RUSTII`, `popsdeco`, `KOlle`, `The Z`, `Xian Nox`, `phoe-nix`, `Raiyou`, `Frostegater`, `stevealexanderames`.

---

## 🗂️ Estrutura do Repositório

```text
gclite/
├── main.c / categories_lite.h     # Entry point do plugin VSH e definições principais
├── category.c                     # Gerenciamento de categorias e ordenação (CAT_XX / XXnome)
├── gcread.c / gcread.h            # Leitura de diretórios e parsing de categorias
├── gcpatches.c / gcpatches.h      # Hooks/patches na VSH/XMB
├── sysconf.c                      # Integração com System Settings da XMB
├── language.c / language.h        # Carregamento de idiomas UTF-8 (sem BOM)
├── lang/                          # Arquivos de tradução (category_lite_*.txt)
├── multims.c / multims.h          # Suporte Multi-MS (ms0: e ef0:)
├── context.c / context.h          # Modo menu contextual
├── vshitem.c / vshitem.h          # Itens e entradas exibidos na XMB
├── mode.c / selection.c           # Modos de exibição e seleção de categoria
├── config.c / config.h            # Persistência de configurações
├── filter.c / filter.h            # Filtro de ocultação (gclite_filter.txt)
├── logger.c / logger.h            # Logging de debug (-DDEBUG)
├── utils.c / utils.h              # Utilitários gerais
├── imports.S / scePaf.S / func_stubs.S / clearcache.S / stub_macro.s / stub_funcs.h
├── pspdefs.h / psppaf.h / exports.exp
├── Makefile                       # Build do PRX (PSP_FW_VERSION=620)
├── readme.txt                     # README e changelog originais
└── COPYING.txt                    # Licença GPLv3
```

---

## 🔧 Build (PSPSDK / pspdev)

O plugin é compilado como PRX de usuário (`USE_USER_LIBS = 1`, `USE_USER_LIBC = 1`, `BUILD_PRX = 1`, `-std=c99 -fshort-wchar`), linkando `-lpsprtc` e `-lpspreg`, e embutindo o idioma via `bin2c`.

```bash
# Build padrão (idioma embutido: en)
make

# Build com idioma padrão específico (ex.: pt)
make CONFIG_LANG=pt

# Build com logs de debug
make DEBUG=1

# Build com benchmark de folder mode
make BENCHMARK=1

# Limpar artefatos
make clean
```

> **Ambiente Windows (Docker `pspdev/pspdev`):**
```powershell
powershell -ExecutionPolicy Bypass -File scripts/build-psp.ps1
powershell -ExecutionPolicy Bypass -File scripts/build-psp.ps1 -Lang pt
powershell -ExecutionPolicy Bypass -File scripts/build-psp.ps1 -DebugBuild
powershell -ExecutionPolicy Bypass -File scripts/build-psp.ps1 -Clean
```
> Também disponível via [`Dockerfile.psp`](./Dockerfile.psp).

---

## 🎮 Uso e Instalação (Referência e Recuperação)

Copie `category_lite.prx` (e opcionalmente `category_lite_pt.txt` e `gclite_filter.txt`) para `ms0:/seplugins/` (ou `ef0:/seplugins/` no PSP Go).

**ARK-4 (`PLUGINS.TXT` — não duplicar em `VSH.TXT`):**
```text
vsh, ms0:/seplugins/category_lite.prx, on
```
*(No PSP Go: `vsh, ef0:/seplugins/category_lite.prx, on`.)*

**CFW legado (`VSH.TXT` — manter como 1º plugin da lista):**
```text
ms0:/seplugins/category_lite.prx 1
```

**Desativação / Rollback (sem editar flash):**
- **ARK-4:** troque `on` por `off` na linha de `PLUGINS.TXT` (ou remova a linha) e dê **Reset VSH**.
- **CFW legado:** troque `1` por `0` na linha de `VSH.TXT` e dê **Reset VSH**.

- **Ordenação de categorias:** use prefixo `CAT_XXnome` ou `XXnome` (`XX` de `00` a `99`). Categorias sem prefixo `XX` válido preservam o nome inteiro; `Sem categoria` fica sempre por último.
- **Ocultar pastas:** crie `seplugins/gclite_filter.txt` com um nome exato por linha (LF ou CRLF, LF final opcional). Arquivo ausente, vazio ou com leitura incompleta não oculta entradas.
- **Traduções:** salve `category_lite_<código>.txt` em **UTF-8 sem BOM** (`21` linhas não vazias, até `255` bytes por linha). Arquivos externos inválidos fazem fallback integral para o catálogo embutido (`en` por padrão ou `pt` com `CONFIG_LANG=pt`).
- **Configuração inicial (`gclite.bin`):** se ausente ou incompleto, o plugin inicia exibindo `Sem categoria` em ambos os volumes (`uncategorized = BOTH`) para nunca ocultar o ícone do Memory Stick na primeira instalação.

## 🧪 Testes Host e Status de Compatibilidade

```bash
# Suite C99 pura no host (sem PSPSDK; no Windows use mingw32-make)
make test-host
```

| Ambiente | Status | Evidência |
| --- | --- | --- |
| **PSP-3000 · 6.61 ARK-4 cIPL (`ms0:`, `M1`)** | **Validado (núcleo + smoke + `ERR-002` + `ERR-003` — ver `tests/psp/resultados.md`)** | Boot via `PLUGINS.TXT`, 4 opções PT-BR na 1ª abertura (`ERR-002`), **32/32 categorias rápidas**, fallback nativo com **33 categorias** (`SC-02`/`ERR-003`), validação `gcread` (10 opcodes), fronteira física **`146/255` aceitos e `256/279` ignorados** (`SC-03`/`SC-04`), `ERR-001` (`filebuf[64]`), categoria vazia oculta, filtro sem `\n` final, prefixo `XX` + `SemPrefixo` inteiro, `Sem categoria` por último e 3 modos OK |
| **PSP não-Go · 6.60 ARK-4 (`M1b`), PRO-C2 (`M2/M3`), LME (`M4/M5`)** | **SEM EVIDÊNCIA** | Sem hardware disponível nesta rodada (assinatura `HijackGameClass_66x` protege contra patch parcial) |
| **Cartão FAT32 ≥ 128 GB (`M6`) / CSO / ZSO / DLC** | **SEM EVIDÊNCIA** | Sem mídia/fixtures nesta rodada |
| **PSP Go · 6.61 ARK-4 (`ef0:`, `M7`)** | **SEM EVIDÊNCIA** | Sem hardware PSP Go disponível nesta rodada |

---

## 🖥️ Hardware Testado

- **Dispositivo validado:** **PSP-3000** (não-Go, `ms0:`)
- **Firmware / CFW:** **6.61 com ARK-4 cIPL** (`PLUGINS.TXT`: `vsh, ms0:/seplugins/category_lite.prx, on`)
- **Mídia testada:** Memory Stick / adaptador **FAT32 de 7,46 GB**
- **Artefato validado:** `category_lite.prx` (`CONFIG_LANG=pt`, commit `6c1e116`, `51.154` bytes, `sha256=73b96e457e06847d232a66a5fba7d3718242b66469ec7e56946a73c9ff6b54db`, compilado com `psp-gcc 15.2.0` / `0` warnings)

> **Não testado em hardware nesta rodada:** PSP-1000/2000/E1000, **PSP Go (`ef0:`)**, firmware **6.60**, **PRO-C2**, **LME**, cartões **≥ 128 GB**, e fixtures dedicados de **CSO/ZSO/DLC** no aparelho.

## 🐛 Reportar Bugs (Issues)

Encontrou algum bug, crash, travamento, problema de tradução ou comportamento inesperado em outro modelo/CFW? **Abra uma Issue no repositório** descrevendo o ocorrido com o máximo de informações possível:

- **Modelo do PSP:** (ex.: 1000, 2000, 3000, Street/E1000, Go)
- **Firmware e CFW/versão:** (ex.: 6.61 ARK-4 cIPL, 6.60 PRO-C2, 6.61 LME)
- **Driver ISO ativo:** (ex.: Inferno, NP9660, M33)
- **Cartão / mídia:** capacidade, sistema de arquivos (FAT32) e se usa `ms0:` ou `ef0:`
- **Configuração do plugin:** modo ativo (*Multi MS*, *Menu contextual* ou *Pastas*), prefixo (`CAT_` ou nenhum), idioma (`en`/`pt` embutido ou externo) e linha exata de `PLUGINS.TXT` / `VSH.TXT`
- **Passos para reproduzir:** o que você fez e o que aconteceu (incluindo quantidade de categorias e nomes longos/acentos, se aplicável)
- **Log (se possível):** compile com `DEBUG=1` (`scripts/build-psp.ps1 -DebugBuild`) e anexe `ms0:/category_lite.log` (ou `ef0:/category_lite.log`)

---

## ⚠️ Limitações e Achados Registrados

- **Capacidade no modo Pastas (6.61 ARK-4 cIPL):** expandida de **8** para **32 categorias** (incluindo `Sem categoria`) via `HijackGameClass_66x(32)` (`DEC-TEC-001`). Acima de 32 (ou em variantes 6.6x onde a assinatura não bate), o plugin limita com segurança para não corromper a BSS do `game_plugin_module`.
- **ARK-4 `@ISOGAME@`:** entradas virtuais de ISO enumeradas pelo ARK-4 em `ms0:/PSP/GAME` (`@ISOGAME@00000000..`) mudam de número a cada nova leitura; não devem ser usadas como chave persistente de cache ou filtro.
- **PSP Go:** troca sem VSH reset e reentrada `ef0:` ↔ `ms0:` permanecem sem prova em hardware real.

---

## 🔄 Sincronização com Upstream

```bash
git remote -v
# origin    https://github.com/GBShadow/ShadowCategories.git (privado)
# upstream  https://github.com/codestation/gclite.git (público)

git fetch upstream
```
