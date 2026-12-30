# ShadowCategories (Fork Privado de Game Categories Lite / `gclite`)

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

## 🎮 Uso e Instalação (Referência)

Copie `category_lite.prx` (e opcionalmente `category_lite_<idioma>.txt` e `gclite_filter.txt`) para `ms0:/seplugins/` (ou `ef0:/seplugins/` no PSP Go).

**ARK-4 (`PLUGINS.TXT`):**
```text
vsh, ms0:/seplugins/category_lite.prx, on
```

**CFW legado (`VSH.TXT` — manter como 1º plugin da lista):**
```text
ms0:/seplugins/category_lite.prx 1
```

- **Ordenação de categorias:** use prefixo `CAT_XXnome` ou `XXnome` (`XX` de `00` a `99`).
- **Ocultar pastas:** crie `seplugins/gclite_filter.txt` com um nome de pasta por linha (terminando com quebra de linha).
- **Traduções:** salve `category_lite_<código>.txt` em **UTF-8 sem BOM**. Idiomas suportados: `ja`, `en`, `fr`, `es`, `de`, `it`, `nl`, `pt`, `ru`, `ko`, `ch1`, `ch2` (e `pl`/`bg` no changelog).

---

## ⚠️ Limitações Conhecidas (Base v1.6)

- **Folder mode:** máximo de **8 categorias** (incluindo *Uncategorized*).
- **Tamanho de caminho:** `categoria + nome da pasta` limitado a **30 caracteres** (sem contar `/`; caracteres não-ASCII ocupam mais bytes).
- **PSP Go:** troca de categoria requer VSH reset.
- **ME CFW:** não mescla categorias com o mesmo nome entre `/ISO` e `/PSP/GAME`.

---

## 🔄 Sincronização com Upstream

```bash
git remote -v
# origin    https://github.com/GBShadow/ShadowCategories.git (privado)
# upstream  https://github.com/codestation/gclite.git (público)

git fetch upstream
```
