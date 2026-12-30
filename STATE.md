# Estado do projeto

**Objetivo ativo:** modernização e estabilização do ShadowCategories (`category_lite.prx`).

**Estado:** Implementação, CI GitHub Actions (`.github/workflows/build.yml`), testes host (`144/144`), builds `en` (`51.110` bytes) e `pt` (`51.154` bytes) com **0 warnings** e validação em hardware real (`M1`, PSP-3000 · 6.61 ARK-4 cIPL) concluídos até o commit `6c1e116`: **32/32 categorias rápidas** (`DEC-TEC-001`), PT-BR com acentos, `ERR-001` (`filebuf[64]`), `ERR-002` (menus de Configurações na 1ª abertura), `ERR-003` (fallback nativo com 33+ categorias e guarda de caminho físico completo de 255 bytes), hardening `gcread` (10 opcodes) e fixtures temporários limpos em `D:\`. `M1b`, `M2`–`M7`, `≥ 128 GB` e `CSO/ZSO/DLC` seguem como `SEM EVIDÊNCIA` em [`tests/psp/resultados.md`](tests/psp/resultados.md).

O [estado canônico em `.specs/STATE.md`](.specs/STATE.md) mantém o Handoff completo.
