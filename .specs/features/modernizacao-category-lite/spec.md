# Modernização do ShadowCategories (`category_lite.prx`)

**Status:** rascunho para revisão. Nenhuma capacidade nova foi implementada ou validada em VSH.

## Problem Statement

A base v1.6 documenta oito categorias no modo Pastas, incluindo Sem categoria, e um limite de 30 para a soma de categoria e pasta, sem `/`. O código mistura buffers em bytes, títulos e caminhos físicos; converter o limite histórico em um número de caracteres Unicode não resolveria o problema. O PSP Go ainda exige VSH reset na troca de categoria segundo o histórico; a mesclagem ISO/GAME no ME e o comportamento no ARK-4 precisam de evidência por plataforma.

Baseline informado: `6b995ee`, `scripts/build-psp.ps1` com `pspdev/pspdev:latest` e GCC 15.2.0, PRX de 40.422 bytes, um `-Wmisleading-indentation` em `SET_DEVICENAME` (`categories_lite.h:175`, `main.c:115-116`). Não recompilado nesta etapa. A inspeção encontrou `pt` no mapa de `language.c:31`, mas **não** encontrou `lang/category_lite_pt.txt` nesta árvore.

## Goals

- Organizar bibliotecas grandes no XMB sem renomear arquivos nem perder a associação entre título e caminho.
- Validar 6.60/6.61 nos CFWs alvo, incluindo atualização do catálogo no PSP Go e mídia `ms0:` de 128 GB ou mais.
- Preservar a integração com o CFW para conteúdo executável e DLC. Entregar PT-BR e um build limpo com testes reproduzíveis.

## Out of Scope

| Item | Limite |
| --- | --- |
| Carregadores e formatos | Sem novo driver ISO/CSO/ZSO, leitor de POPS, conversor, alteração de licenças ou de carregamento de DLC; o CFW continua responsável pela execução. |
| Plataformas | Sem portar para firmware oficial, ARK-5, Vita/Adrenaline ou garantir a execução do PRX no PPSSPP. 6.20/6.3x mantêm o caminho legado, sem nova promessa de certificação. |
| Armazenamento | Sem formatar cartão, instalar firmware, editar flash, migrar `gclite.bin` ou modificar bibliotecas do usuário. |
| UX e localização | Sem substituir o XMB, criar um modo de navegação permanente novo ou alterar outras traduções. |

## Assumptions & Open Questions

| Área | Padrão proposto | Motivo | Confirmado? |
| --- | --- | --- | --- |
| A1 · Capacidade | Garantir 32 categorias visíveis por volume em Pastas, contando Sem categoria quando exibida; acima disso manter a lista nativa não categorizada do volume. | Amplia 4× o contrato histórico sem descartar categorias em silêncio. T1 mede antes de implementar. | Não |
| A2 · Comprimento e Unicode | Até 255 bytes no caminho físico completo, do `ms0:`/`ef0:` até o arquivo usado pelo fixture, sem contar NUL, dentro dos limites de componente aceitos pelo volume. UTF-8 não muda a identidade; rótulo pode encurtar sem cortar sequência. | Separa transporte do título e torna testáveis ASCII, acentos e CJK. T1 deve verificar todos os consumidores, não só buffers internos. | Não |
| A3 · Identidade/ordenação | Mesclar pelo nome real da categoria, por volume e por igualdade exata de bytes, preservando `XX`; remover `CAT_` para exibição se o modo exigir e `XX` apenas quando a ordenação estiver ligada e o prefixo for válido. Chaves com diferenças de caixa, acento ou normalização continuam distintas. | Evita unir diretórios diferentes pelo rótulo e preserva o contrato de prefixos. | Não |
| A4 · Alvo e evidência | ARK-4 em 6.60 e 6.61 (documentação oficial `PSP-Archive/ARK-4`); PRO-C2 e LME em 6.60 e 6.61, com versões exatas fixadas em T1. Hardware disponível do usuário: **PSP-3000 em 6.61 ARK-4 cIPL (`ms0:`)** — cobre diretamente a linha **M1**. PSP Go certificado em pelo menos ARK-4 6.61 quando houver hardware. | O grupo `FW_660` não prova ABI. A documentação oficial `PSP-Archive/ARK-4` suporta 6.60 e 6.61. | Sim (6.61 ARK-4 cIPL em hardware real) |
| A5 · Arquivos e idiomas | Manter nomes e localização de `gclite.bin`, `gclite_filter.txt` e traduções. No Go, preferir `ef0:/seplugins` para esses arquivos mesmo com jogos em `ms0:`. Tradução externa válida para o idioma XMB vence; na ausência ou erro, usar o idioma embutido, `en` por padrão. | Mantém instalações existentes; `pt` é o identificador PSP, PT-BR é o conteúdo, sem alias obrigatório. | Não |
| A6 · Formatos | ZSO/CSO só quando o mesmo fixture funciona nativamente no CFW/driver com o plugin desligado. DLC é consumido pelo jogo anfitrião, nunca convertido em item executável pelo plugin. | Distingue defeito de catálogo de capacidade do CFW. | Não |
| A7 · Validação | C99 host para regras puras, build limpo `en`/`pt`, smoke PPSSPP quando aplicável e matriz em PSP real. | Sem framework existente na árvore; emulador não substitui a prova de VSH/CFW. | Não |

**Open questions: none** sem padrão registrado. A1–A7 serão revisadas antes de Execute. Falta de evidência em T1 não é aprovação para reduzir as metas ou trocar plataforma silenciosamente.

## User Stories

### P1 · Usar modo Pastas com um catálogo grande

Como usuário de Pastas, quero selecionar categorias além da oitava e abrir itens de nomes longos ou acentuados sem cair em outro diretório.

**Acceptance Criteria**
1. WHEN o volume ativo contém 31 categorias não vazias e pelo menos um item elegível para Sem categoria habilitado, THEN o plugin SHALL apresentar exatamente 32 categorias navegáveis, com Sem categoria na última posição (SC-01).
2. IF o volume ativo ultrapassar 32 categorias exibíveis, THEN o plugin SHALL apresentar a lista nativa do CFW para aquele volume, sem uma lista categorizada parcial (SC-02).
3. WHEN o usuário abre itens com `categoria/pasta` de 30 e 31 caracteres ASCII ou com nome UTF-8 válido e caminho físico de até 255 bytes, THEN o plugin SHALL usar o caminho original completo, inclusive na abertura das informações e no lançamento dos fixtures de jogo (SC-03).
4. IF um nome contiver UTF-8 inválido ou o caminho físico exceder 255 bytes, THEN o plugin SHALL excluir somente a entrada inválida do catálogo, sem criar uma referência truncada nem gravar no volume (SC-04).
5. WHEN dois rótulos diferentes têm o mesmo prefixo visível após o encurtamento, THEN o plugin SHALL manter o destino de cada seleção separado pelo caminho original, com rótulos em Unicode válido (SC-05).

**Teste independente:** fixtures `C01`–`C32`, vazios e Sem categoria; contar e abrir primeiro, oitavo, nono e último; abrir dois títulos longos semelhantes e conferir o identificador impresso por cada homebrew.

### P1 · Carregar no CFW e trocar de volume no PSP Go

Como usuário de CFW, quero ativar o plugin pelo mecanismo nativo e alternar categorias em mídias grandes ou internas sem reiniciar o XMB.

**Acceptance Criteria**
1. WHEN cada linha obrigatória M1–M5 da matriz do [Design](design.md#matriz-de-compatibilidade) ativa o PRX em VSH pelo arquivo do CFW, THEN o XMB SHALL abrir os três modos e exibir as quatro opções do plugin em Configurações do sistema (SC-06).
2. WHEN o cartão FAT32 de 128 GB ou mais já é reconhecido pelo CFW e contém a biblioteca M6, THEN o plugin SHALL listar as categorias e abrir os itens inicial e final esperados, sem mudar a capacidade e o espaço livre exibidos em relação ao CFW sem o plugin e sem escrita de arquivos pelo fixture (SC-07).
3. WHILE o mesmo XMB está em execução, WHEN o usuário alterna `ef0:A → ef0:B → ms0:A → ef0:A` em cada modo na M7, THEN o plugin SHALL abrir o conteúdo do volume selecionado sem VSH reset, sem exigir que o usuário o execute e sem cruzar os itens homônimos (SC-08).
4. IF a mídia é removida entre listar e abrir, THEN o plugin SHALL retornar ao XMB com o volume removido indisponível e reconstruir sua lista na próxima abertura após reinserção (SC-09).
5. IF o firmware não é reconhecido ou um perfil 6.6x não passa na validação de compatibilidade, THEN o plugin SHALL deixar a operação afetada no fluxo nativo, sem aplicar alterações parciais ao módulo e sem alterar arquivos (SC-10).

**Teste independente:** rodar M1–M7 com hash do PRX e CFW/modelo identificados. Confirmar troca a quente na mesma sessão, antes/depois de suspender e após reinserir mídia. Desativar pela mesma entrada e confirmar recuperação do XMB nativo.

### P1 · Unificar categorias sem quebrar conteúdo

Como usuário com a mesma categoria em ISO e GAME, quero uma única categoria por volume e os itens corretos dentro dela.

**Acceptance Criteria**
1. WHEN `/ISO` e `/PSP/GAME` no mesmo volume contêm uma categoria de chave igual, THEN o plugin SHALL apresentar um rótulo de categoria com a união dos itens elegíveis exatamente uma vez por caminho físico; chaves distintas ou volumes distintos permanecem separados (SC-11).
2. WHILE o driver CFW lança o fixture ISO, CSO ou ZSO sem o plugin, WHEN o mesmo fixture é aberto pela categoria correspondente, THEN o plugin SHALL encaminhar o mesmo conteúdo ao carregador original, sem duplicar a entrada (SC-12).
3. WHEN um homebrew e um PS1 Classic elegíveis em `PSP/GAME` são abertos a partir de uma categoria, THEN o plugin SHALL encaminhar cada item ao mesmo destino observado no XMB nativo (SC-13).
4. WHEN o título anfitrião é iniciado a partir de uma categoria e o DLC já funciona sem o plugin, THEN o jogo SHALL continuar acessando o DLC, sem que o plugin promova arquivos de DLC a lançadores (SC-14).
5. WHEN nomes iguais ou prefixos de um nome estão presentes em `gclite_filter.txt`, THEN o plugin SHALL ocultar apenas as entradas cujo nome físico final coincide exatamente, incluindo extensão quando houver; linhas vazias, LF/CRLF e a ausência de LF final não mudam essa regra (SC-15).
6. WHEN a ordenação está ativa, THEN o plugin SHALL ordenar pelo nome físico de categoria em ordem lexicográfica de bytes, reconhecendo dois dígitos ASCII seguidos por texto como prefixo de ordenação; categorias sem prefixo válido mantêm o nome visível inteiro (SC-16).
7. WHILE a ordenação por nome está desativada, o plugin SHALL ordenar categorias pela data decrescente, usando, em empate, o nome físico em ordem crescente de bytes; Sem categoria, quando visível, fica sempre por último em ambos os modos de ordenação (SC-17).

**Teste independente:** árvore com categoria em ambos os roots, mídia duplicada por alias de enumeração e dois itens reais de mesmo nome em roots distintos. Comparar lista e lançamentos contra CFW nativo; executar casos de filtro e empate fora do PSP.

### P1 · Usar PT-BR e conservar preferências

Como usuário do PSP em português, quero textos revisados em PT-BR e fallback completo quando a tradução externa não puder ser usada.

**Acceptance Criteria**
1. WHEN a tradução `lang/category_lite_pt.txt` é inspecionada, THEN o arquivo SHALL conter os 21 textos na ordem de `LanguageContainer`, com UTF-8 válido sem BOM, sem entrada vazia, preservando a barra invertida (`\`) como escape de quebra de linha (SC-18).
2. WHEN a tradução externa válida do idioma XMB está disponível em `seplugins` no volume configurado em A5, THEN o plugin SHALL apresentar os 21 textos dessa tradução em vez do catálogo embutido (SC-19).
3. IF a tradução externa está ausente, incompleta, longa demais, contém UTF-8 inválido ou sofre leitura incompleta, THEN o plugin SHALL mostrar integralmente os 21 textos embutidos, em inglês no build padrão ou PT-BR em `CONFIG_LANG=pt` (SC-20).
4. WHEN a instalação atualiza o PRX mantendo um `gclite.bin` válido, THEN o plugin SHALL preservar os cinco campos persistidos e a localização do arquivo, sem migração (SC-21).

**Teste independente:** XMB em português com tradução externa válida e reconhecível, com arquivo inválido e sem arquivo; repetir no build `pt` e no padrão. Verificar labels, subtítulos, acentos e a opção Por categoria em PSP real.

### P1 · Reproduzir o build e saber o que foi validado

Como mantenedor, quero um PRX compilado sem o warning conhecido e evidência reproduzível de comportamento.

**Acceptance Criteria**
1. WHEN o plugin é compilado do zero com o PSPSDK/GCC do baseline e os perfis `en` e `pt`, THEN cada build SHALL linkar `category_lite.prx` sem warnings, sem silenciá-los por flags; o catálogo PT-BR SHALL ser selecionável também em uma troca `en → pt → en` sem `clean` (SC-22).
2. IF `CONFIG_LANG` seleciona um arquivo que não existe, THEN o build SHALL falhar com o código solicitado no diagnóstico e sem reportar sucesso reaproveitando um PRX antigo (SC-23).
3. WHEN a lógica pura de categoria, caminhos/UTF-8, ordenação, filtro e tradução é exercitada, THEN o gate host SHALL aprovar somente os resultados esperados em [Tasks](tasks.md#test-coverage-matrix), sem depender de SDK ou hardware (SC-24).
4. WHEN uma combinação de firmware/CFW/formato é publicada como suportada, THEN o registro de evidência SHALL vincular o caso da matriz ao resultado observado e ao hash de um PRX testado em hardware; ausência de evidência NÃO equivale a PASS (SC-25).

**Teste independente:** build Docker limpo por idioma, troca incremental, código inexistente, execução host e auditoria da matriz de evidências. PPSSPP é regressão opcional para carregamento dos fixtures, não prova de hooks.

## Edge Cases

| Caso | Resultado exigido |
| --- | --- |
| 0, 8, 9, 31, 32 e 33 entradas visíveis; Sem categoria ligada/desligada por volume | Sem categoria fantasma, nenhum item perdido abaixo da meta; lista nativa acima dela (SC-01/02). |
| Categoria vazia ou somente com itens filtrados; pasta de jogo com `EBOOT.PBP`, `PARAM.PBP` ou `PBOOT.PBP` | Categoria vazia não ocupa slot; pasta que representa conteúdo não vira uma categoria pelo mero fato de conter subpastas (SC-01/11/13/15). |
| 30/31 caracteres e 254/255/256 bytes; `Ação`, `カラフル`, dois caminhos com mesmo prefixo, byte inválido e sequência incompleta | Caminho inteiro ou exclusão apenas da entrada inválida; rótulo sem sequência cortada (SC-03/04/05). |
| Mesmo nome em dois roots, mesmo rótulo com `XX` diferentes, diferenças de caixa/acentuação, timestamp empatado, ordem de diretório invertida | União só pela chave correta; ordem e rótulos independentes da ordem de leitura (SC-11/16/17). |
| Volume ausente, reinserido, suspensão/retorno, dois dispositivos com categoria homônima; perfil não reconhecido | Sem contaminação de estado nem escrita de patch parcial; seleção válida na nova leitura (SC-08/09/10). |
| Filtro ausente ou vazio, CRLF/LF, linhas vazias, entrada final sem LF, nome quase igual, leitura incompleta | Filtro ausente, vazio ou incompleto não oculta entradas; igualdade exata quando válido (SC-15). |
| Tradução 0–2 bytes, 20 ou 22 linhas, linha acima de 255 bytes, formato inválido, idioma XMB sem arquivo | Fallback integral; aceitar BOM inicial somente em arquivo externo válido para compatibilidade, nunca no arquivo embarcado (SC-18/19/20). |
| Configuração válida e íntegra; código inexistente com PRX antigo presente | Mantém configuração válida; build falha de forma inequívoca (SC-21/23). |

## Dimensões implícitas

| Dimensão | Resolução |
| --- | --- |
| Limites e entradas externas | SC-01–05, SC-15, SC-18–20, SC-23. |
| Erro parcial, fallback e dependências | SC-02/09/10/12/14/20/23. |
| Idempotência, duplicatas e ordenação | SC-08/11/12/16/17. |
| Estado e concorrência | SC-08/09, inclusive descritores e callbacks antigos. Sem novo modelo de threads. |
| Persistência e ciclo de vida | SC-21; catálogos e referências duram uma geração de leitura, sem TTL ou migração em disco. |
| Observabilidade | SC-22/25: build, perfil, hash, fixture e divergência observada. Nada é obrigatório em rede. |
| Autenticação, rate limiting e pagamentos | N/A: plugin local sem serviço, usuário autenticado ou fluxo financeiro. |

## Requirement Traceability

| Requirement ID | Área | Tarefa(s) | Status |
| --- | --- | --- | --- |
| SC-01 | Capacidade | T1, T5, T10, T17 | In Tasks |
| SC-02 | Excesso | T1, T10, T17 | In Tasks |
| SC-03 | Caminho | T1, T4, T9, T17 | In Tasks |
| SC-04 | Entrada inválida | T4, T9 | In Tasks |
| SC-05 | Rótulo e identidade | T4, T9, T11, T17 | In Tasks |
| SC-06 | Firmware e instalação | T1, T8, T16, T17 | In Tasks |
| SC-07 | Cartão ≥ 128 GB | T1, T12, T17 | In Tasks |
| SC-08 | PSP Go | T1, T11, T12, T17 | In Tasks |
| SC-09 | Reinserção | T12, T17 | In Tasks |
| SC-10 | Perfil incompatível | T1, T8, T17 | In Tasks |
| SC-11 | União por volume | T5, T9, T10, T11, T17 | In Tasks |
| SC-12 | ISO/CSO/ZSO | T1, T9, T17 | In Tasks |
| SC-13 | Homebrew/PS1 | T9, T17 | In Tasks |
| SC-14 | DLC | T9, T17 | In Tasks |
| SC-15 | Filtro | T6, T9, T17 | In Tasks |
| SC-16 | Ordenação por nome | T5, T10, T11 | In Tasks |
| SC-17 | Ordenação por data | T5, T10, T11 | In Tasks |
| SC-18 | Catálogo PT-BR | T13, T15 | In Tasks |
| SC-19 | Tradução externa | T7, T14, T17 | In Tasks |
| SC-20 | Tradução embutida | T7, T14, T15, T17 | In Tasks |
| SC-21 | Configuração | T3, T12, T14, T17 | In Tasks |
| SC-22 | Build limpo | T3, T15 | In Tasks |
| SC-23 | Idioma inválido no build | T15 | In Tasks |
| SC-24 | Teste host | T2, T4–T7 | In Tasks |
| SC-25 | Evidência | T16, T17 | In Tasks |

25 requisitos mapeados; nenhum implementado nesta fase.

## Coverage (Join)

| Superfície | Requirement IDs |
| --- | --- |
| XMB Jogos → Pastas / Por categoria | SC-01, SC-02, SC-03, SC-04, SC-05, SC-11, SC-15, SC-16, SC-17 |
| XMB Jogos → Multi MS / Menu contextual | SC-03, SC-05, SC-08, SC-11, SC-15, SC-16, SC-17 |
| XMB → Informações / lançamento / retorno | SC-03, SC-05, SC-09, SC-12, SC-13, SC-14 |
| Configurações do sistema, `gclite.bin`, `category_lite_<idioma>.txt` | SC-06, SC-18, SC-19, SC-20, SC-21 |
| Seleção de volume no Go e `ms0:` ≥ 128 GB | SC-07, SC-08, SC-09 |
| Inicialização VSH, `PLUGINS.TXT`, `VSH.TXT` | SC-06, SC-10, SC-25 |
| Regras host e build Docker/`CONFIG_LANG` | SC-18, SC-20, SC-22, SC-23, SC-24, SC-25 |

## Success Criteria

- [ ] 25 requisitos têm evidência direta no gate correspondente, sem plataformas inferidas pelo sucesso do build.
- [ ] As dez primeiras alternâncias da M7, mais o retorno de suspensão, mantêm volume, categoria e sessão do XMB.
- [ ] Catálogo M6: os mesmos 512 itens elegíveis aparecem nas categorias esperadas após reentrada, sem duplicação ou mistura entre volumes.
- [ ] Build `en`/`pt` reproduzível com zero warnings e tradução externa/embutida nunca parcialmente publicada.
