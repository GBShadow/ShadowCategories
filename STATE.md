# Estado do projeto

**Objetivo ativo:** modernização e estabilização do ShadowCategories (`category_lite.prx`).

**Estado:** Implementação, testes host (`144/144`), builds `en` (`50.026` bytes) e `pt` (`50.050` bytes) com **0 warnings** e validação em hardware real (`M1`, PSP-3000 · 6.61 ARK-4 cIPL) concluídos até o commit `2f715c2`: **32/32 categorias rápidas** (`DEC-TEC-001`), PT-BR com acentos, `ERR-001` (`filebuf[64]`), smoke completo e `ERR-002` (menus de Configurações abrindo com todas as opções logo na 1ª tentativa). `M1b`, `M2`–`M7`, `≥ 128 GB` e `CSO/ZSO/DLC` seguem como `SEM EVIDÊNCIA` em [`tests/psp/resultados.md`](tests/psp/resultados.md).

O [estado canônico em `.specs/STATE.md`](.specs/STATE.md) mantém o Handoff completo.
