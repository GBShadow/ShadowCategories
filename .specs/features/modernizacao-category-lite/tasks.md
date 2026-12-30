# Tarefas: modernização do `category_lite.prx`

## Execution Protocol

**Estado:** rascunho. Todas as tarefas estão abertas; nenhuma autoriza execução antes de aprovação explícita. **Design:** [design.md](design.md). Ativar `spec-driven` pelo nome e ler o fluxo Execute antes de T1; se a skill não puder ser ativada, parar. `spec.md` é o contrato. Testes e marcação de estado entram no mesmo Conventional Commit local de cada tarefa. Não pular um gate nem aprovar PR/push, instalar CFW ou mexer em flash por extensão da aprovação deste plano.

Usar Laya MCP para contexto/triagem, se útil, e Context7 quando houver consulta a APIs; portas e offsets privados exigem evidência de fonte/hardware. Ferramentas locais propostas: Docker/PSPSDK, compilador C99 host, Lua/LuaJIT para automação, PSP real e PPSSPP como smoke complementar. Confirmar ferramentas e disponibilidade de hardware antes de Execute. Sugestões de lotes se houver autorização para subagentes: fases 1–2 (7), fases 3–4 (8), fase 5 (2). Não despachar lote de implementação na revisão.

## Test Coverage Matrix

> Provisória até aprovação. Fontes: `AGENTS.md` (verificação pela superfície real), `Makefile` e `scripts/build-psp.ps1` (build, sem alvo de teste host), `README.md` e `readme.txt` (opções e limites). Não foi encontrada suíte C nesta árvore. As famílias `CASE` abaixo são **novas** e começam a existir em T2–T8/T15; não são comandos verificados como presentes hoje.

| Camada | Tipo exigido | Expectativa de cobertura | Local proposto | Execução |
| --- | --- | --- | --- | --- |
| Algoritmos de categoria e ordenação | Unitário C99 | `catalog`: prefixos CAT_/XX (ligado/desligado, 00, 99 e inválidos), igualdade byte a byte, união e separação de volumes/raízes, empate, data 0, Sem categoria, 0/8/9/31/32/33. Seis famílias de resultados (prefixo, identidade, união, data, ordem, capacidade). SC-01/02/11/16/17/24. | `tests/host/` | `make test-host CASE=catalog` |
| Caminho e rótulo | Unitário C99 | `path`: cinco famílias (ASCII 30/31; caminho 254/255/256; UTF-8 válido; inválido; colisão visual com destinos distintos). SC-03–05/24. | `tests/host/` | `make test-host CASE=path` |
| Filtro | Unitário C99 | `filter`: quatro famílias (igualdade/base e quase iguais; LF/CRLF/última linha; ausente/vazio; leitura incompleta). SC-15/24. | `tests/host/` | `make test-host CASE=filter` |
| Idioma | Unitário C99 e integração do loader | `language`: cinco famílias (21 entradas; escape e BOM externo; arquivo 0–2 bytes/20/22 linhas; UTF-8/linha longa; idioma fora da faixa ou leitura parcial com fallback integral). Em hardware provar seleção e largura em Configurações do sistema. SC-18–20/24. | `tests/host/` | `make test-host CASE=language`; M7 |
| Perfil de firmware | Integração de perfil e smoke em dispositivo | `profile`: quatro famílias (perfil conhecido, desconhecido, pré-condição incompleta, zero escrita parcial); ativação/desativação real em M1–M5 e controle M8. SC-06/10. | `tests/host/` e evidência M8 | `make test-host CASE=profile`; M1–M5/M8 |
| I/O, catálogo VSH e ciclo de vida | Integração PSP | M1–M7: conteúdo, ordem, seleção, retorno, limite e falha por perfil; comparação nativa e teste de manipulação apenas em cópia descartável de fixture. SC-01–17/21. | `tests/psp/` | Rodar linhas M1–M7 conforme a tarefa |
| Texto fonte, geração e build | Validação de dados e build | `language-assets`: dois catálogos com 21 entradas cada; confirmar acentos/vocabulário em M7. Dois builds limpos, três na troca incremental, falha para língua inexistente; zero warning com as flags originais. SC-18/22/23. | `tests/host/` e logs do Docker | `make test-host CASE=language-assets`; Build |
| Documentação operacional | Integração manual de procedimento | Conferir que o roteiro é executável e que não anuncia combinação sem prova. SC-06/25. | [design.md](design.md) e `tests/psp/` | Integração / Matriz |

## Gate Check Commands

| Gate | Quando | Comando ou procedimento |
| --- | --- | --- |
| Quick | Regra pura ou validação de catálogo de idioma | `make test-host CASE=<família>`; usar o alvo proposto de T2, sem `psp-config` para esta rota. T2 valida também que o runner falha quando há uma asserção falsa. |
| Build | Código compilado pelo SDK ou seleção de idioma | `powershell -ExecutionPolicy Bypass -File scripts/build-psp.ps1 -Clean`, depois o mesmo script sem opções ou com `-Lang en`/`-Lang pt`. T15 roda também `en → pt → en` sem `-Clean`, `-Lang zz` com artefato anterior presente, e build paralelo equivalente no Docker. Registrar o digest da imagem, GCC/SDK, tamanho e hash de cada PRX. Nenhum alvo lint existente. |
| Integração | Adaptador ou UI alterada | Build no idioma aplicável e linha/caso da [matriz](design.md#matriz-de-compatibilidade) indicado na tarefa, no XMB do PSP. Registrar esperado, observado, comparação nativa e configuração. Fixture host não substitui esse gate. |
| Matriz | Viabilidade, procedimento e homologação | T1 lê e mede contratos disponíveis, sem alterar o PRX. T16 valida o roteiro existente e suas condições. T17 executa M1–M9 e vincula evidência ao PRX. Célula obrigatória sem evidência bloqueia homologação. |

## Execution Plan

Fases sequenciais. As dependências abaixo indicam pré-requisitos de entrega; não representam autorização de executar em paralelo.

```mermaid
flowchart TD
    T1 --> T2 --> T3
    T2 --> T4 --> T7
    T2 --> T5
    T2 --> T6
    T1 --> T8
    T2 --> T8
    T4 --> T9
    T5 --> T9
    T6 --> T9
    T8 --> T9 --> T10 --> T11 --> T12
    T7 --> T13 --> T14 --> T15
    T7 --> T14
    T3 --> T15
    T12 --> T16
    T15 --> T16 --> T17
```

## Task Breakdown

### Phase 1: Viabilidade e build básico

#### T1: Medir viabilidade no firmware alvo

What: Produzir um parecer de viabilidade M1–M8 antes de alterar código.
Where: `tests/psp/viabilidade.md`
Depends on: None
Reuses: matriz e portão no Design, `readme.txt`, tabelas existentes.
Requirement: SC-01, SC-02, SC-03, SC-06, SC-07, SC-08, SC-10, SC-12.
Tests: inspeção e baseline em hardware, um registro por linha M1–M8; evidência/restrição de slots, caminho, mídia grande e reentrada do Go.
Gate: Matriz (T1).

- [ ] Fixar modelo, revisões, ABI observada e disponibilidade, incluindo a existência ou não de alvo oficial ARK-4 6.60.
- [ ] Confrontar 32/255 com cada consumidor e registrar a origem da entrada ZSO e o ponto de renovação de `ef0:`. Se não for viável ou mensurável, parar e pedir revisão dos limites; não seguir para código dependente.

Commit: `docs(compat): registra viabilidade dos alvos PSP`

#### T2: Criar o runner host C99

What: Disponibilizar a entrada de teste host sem PSPSDK, com seleção de casos e código de saída fiel.
Where: `Makefile`
Depends on: T1
Reuses: fluxo `make` e flags de C existentes, sem alterar a compilação PSP.
Requirement: SC-24.
Tests: integração do runner; dois controles, uma asserção verdadeira e uma falsa em fixture temporário, com saída observável e exit status distintos.
Gate: Quick (`CASE=runner`).

- [x] Executar o alvo com ambiente sem SDK; demonstrar que passa o positivo e falha o negativo. Remover o fixture de controle descartável após a prova.

Commit: `test(host): instala runner C99 sem PSPSDK`

#### T3: Eliminar o warning no ajuste do dispositivo

What: Remover a ambiguidade de bloco em `SET_DEVICENAME` sem mudar os bytes de `ms0:`/`ef0:` nem a convenção usada pela base para selecionar esses caminhos.
Where: `categories_lite.h`
Depends on: T2
Reuses: chamada de `main.c` e consumidores de caminho em config, filtro e idioma.
Requirement: SC-21, SC-22.
Tests: build limpo en; integração de dois destinos, PSP não-Go `ms0:` e Go `ef0:`, com leitura de `gclite.bin` válido.
Gate: Build + Integração (M1 e M7, casos de boot/config).

- [ ] Build en sem `-Wmisleading-indentation` e sem flags de supressão. Evidenciar que os dois destinos abrem a configuração esperada sem migração.

Commit: `fix(psp): delimita ajuste do nome do dispositivo`

### Phase 2: Regras puras

#### T4: Validar caminho e produzir rótulo UTF-8 delimitado

What: Criar uma unidade pura para validação de caminho e projeção de rótulo, preservando a chave física.
Where: `utils.c`
Depends on: T2
Reuses: convenção Unicode dos títulos atuais, sem depender de chamadas PAF na parte testada.
Requirement: SC-03, SC-04, SC-05, SC-24.
Tests: unitário `path`, cinco famílias da matriz host.
Gate: Quick (`CASE=path`).

- [x] Verificar 30/31 caracteres e 254/255/256 bytes, inválidos completos/incompletos e dois rótulos de mesmo prefixo que mantêm seus destinos.

Commit: `feat(catalogo): valida caminhos e rótulos UTF-8`

#### T5: Construir a projeção ordenada do catálogo

What: Produzir por volume a união, ordem e capacidade do snapshot para consumo pelos três adaptadores.
Where: `category.c`
Depends on: T2
Reuses: reconhecimento de categoria e política de prefixos.
Requirement: SC-01, SC-11, SC-16, SC-17, SC-24.
Tests: unitário `catalog`, seis famílias da matriz host.
Gate: Quick (`CASE=catalog`).

- [x] Provar que a união depende de chave física e que empates não suprimem itens. A posição de Sem categoria e o resultado de capacidade não dependem da ordem de leitura.

Commit: `feat(catalogo): unifica e ordena categorias por volume`

#### T6: Delimitar o parser de filtro por tamanho

What: Aplicar somente correspondências exatas dos nomes dos itens com linhas válidas do filtro.
Where: `filter.c`
Depends on: T2
Reuses: nome e localização de `gclite_filter.txt`.
Requirement: SC-15, SC-24.
Tests: unitário `filter`, quatro famílias da matriz host.
Gate: Quick (`CASE=filter`).

- [x] Provar comportamento idêntico em LF/CRLF, com/sem LF final; filtro vazio/ausente/leitura incompleta não esconde entradas.

Commit: `fix(filtro): lê entradas exatas dentro do tamanho lido`

#### T7: Validar o catálogo de idioma antes de publicá-lo

What: Transformar o parser de tradução em uma operação que devolve o conjunto completo ou rejeita o arquivo.
Where: `language.c`
Depends on: T4
Reuses: ordem de `LanguageContainer`, escape de quebra e validação UTF-8.
Requirement: SC-19, SC-20, SC-24.
Tests: unitário `language`, cinco famílias da matriz host, incluindo comparação integral com fallback.
Gate: Quick (`CASE=language`).

- [x] Provar que nenhum campo inválido troca parte do catálogo, incluindo leitura de 0–2 bytes, limite de linha e registros 20/21/22.

Commit: `fix(idioma): valida tradução integral antes de publicar`

### Phase 3: Adaptação VSH

#### T8: Ativar somente perfis VSH compatíveis

What: Proteger a ativação por perfil e pré-condições dos módulos em cada conjunto de hooks.
Where: `gcpatches.c`
Depends on: T1, T2
Reuses: seleção em `main.c`, metadados de `pspdefs.h` e tabelas existentes.
Requirement: SC-06, SC-10.
Tests: integração de perfil, quatro famílias host `profile`, mais ativar/desativar M1–M5 e falha controlada M8, sem carregar perfis incompatíveis no hardware do usuário.
Gate: Quick (`CASE=profile`) + Integração (M1–M5/M8).

- [ ] Perfil incompatível não publica hooks parciais; em cada perfil alvo o XMB abre e volta ao modo nativo ao desativar o plugin.

Commit: `fix(vsh): valida compatibilidade antes de aplicar hooks`

#### T9: Resolver itens por origem no adaptador de leitura

What: Publicar os itens elegíveis com o caminho real da origem, sem truncamento ou dupla publicação de aliases do CFW.
Where: `gcread.c`
Depends on: T4, T5, T6, T8
Reuses: rotas nativas de diretório/getstat/lançamento e classificação PBP.
Requirement: SC-03, SC-04, SC-05, SC-11, SC-12, SC-13, SC-14, SC-15.
Tests: host `path`/`catalog`/`filter` nos casos afetados; integração com caminhos de fronteira, união inicial, formatos nativos, Informações, lançamento, retorno e operações nativas sobre cópia descartável, em M1/M2/M4/M6.
Gate: Quick + Integração (M1/M2/M4/M6).

- [ ] O item aberto é o esperado em cada formato testável. Dois nomes quase iguais ou dois caminhos com o mesmo rótulo não trocam destinos. DLC permanece do anfitrião.

Commit: `fix(leitura): resolve conteúdo pela origem física`

#### T10: Entregar limite e retorno nativo no modo Pastas

What: Fazer contagem, título e seleção de Pastas consumirem a mesma geração e retornar à lista nativa em excesso.
Where: `mode.c`
Depends on: T9
Reuses: `selection.c`, opção Por categoria e snapshot de T5.
Requirement: SC-01, SC-02, SC-11, SC-16, SC-17.
Tests: integração de Pastas; sete estados de contagem observados: vazio, 8, 9, 31 sem Sem categoria, 31+1, 32 sem Sem categoria, 33. Verificar título, destino, ordem, volta à lista nativa e recuperação ao voltar abaixo do limite.
Gate: Integração (M1/M4/M6/M7, Pastas).

- [ ] Contagem e seleção correspondem ao snapshot; acima do limite só aparece a lista nativa do volume afetado.

Commit: `feat(pastas): amplia capacidade sem truncar o catálogo`

#### T11: Apresentar o mesmo catálogo no Menu contextual e Multi MS

What: Conectar os dois modos de seleção por ação ao catálogo por volume sem derivar destino do rótulo.
Where: `vshitem.c`
Depends on: T10
Reuses: pontos de entrada de `context.c`/`multims.c` e dispatcher do CFW.
Requirement: SC-05, SC-08, SC-11, SC-16, SC-17.
Tests: integração em dois modos com homônimos e prefixos, categoria nativa, abertura, retorno e Sem categoria, em M1/M4/M7.
Gate: Integração (M1/M4/M7, Menu contextual e Multi MS).

- [ ] Ambos os modos preservam a ordem e direcionam a ação à categoria correta; opções nativas continuam selecionáveis e sem colisão.

Commit: `fix(xmb): unifica seleção de categorias nos modos de ação`

#### T12: Renovar a geração do PSP Go sem VSH reset

What: Fechar/inutilizar a geração anterior na troca ou remoção e reabrir a geração do volume escolhido no mesmo VSH.
Where: `vshitem.c`
Depends on: T11
Reuses: ciclo de `game_plugin`, unload e ações por volume.
Requirement: SC-07, SC-08, SC-09, SC-21.
Tests: integração M7, dez ciclos SC-08 por modo, mais suspensão e reinserção; M6, reentrada em cartão grande e capacidade/espaço livre estáveis. Verificar que troca de categoria não regrava `gclite.bin` além do comportamento de seleção que já existe no modo contextual.
Gate: Integração (M6/M7).

- [ ] Um único VSH atende todos os passos, sem catálogo fantasma; remoção não impede navegar no outro dispositivo e reinserção reconstrói o catálogo.

Commit: `fix(psp-go): renova catálogo por volume sem reiniciar a VSH`

### Phase 4: Idioma e build reproduzível

#### T13: Adicionar o catálogo PT-BR

What: Traduzir as 21 posições em UTF-8 sem BOM, com vocabulário consistente para o XMB.
Where: `lang/category_lite_pt.txt`
Depends on: T7
Reuses: arquivo inglês e contrato `LanguageContainer`.
Requirement: SC-18.
Tests: validação de dados `language-assets` (pt e en, 21 textos em cada) e revisão visual em M7 via tradução externa, incluindo labels, opções, subtítulos e Sem categoria.
Gate: Quick (`CASE=language-assets`) + Integração (M7 com arquivo externo).

- [ ] O arquivo passa na validação de bytes/ordem; acentos e quebra não corrompem a tela portuguesa nem os valores das opções.

Commit: `feat(i18n): adiciona tradução brasileira para o XMB`

#### T14: Integrar a prioridade de idioma e o fallback integral

What: Aplicar a tradução externa válida do idioma XMB no volume auxiliar ou usar o catálogo embutido completo.
Where: `language.c`
Depends on: T7, T13
Reuses: mapa `pt`, `LoadLanguage`, consultas de `sysconf.c` e `vshitem.c`.
Requirement: SC-19, SC-20, SC-21.
Tests: `language` e integração: válida, ausente e inválida em M1/M7; comando do XMB com id fora de faixa em fixture host, sem índice inválido. Confirmar `gclite.bin` válido e o volume auxiliar em ambos os modelos.
Gate: Quick (`CASE=language`) + Integração (M1/M7, build padrão em T14; variante PT embutida em T15).

- [ ] As 21 entradas vêm sempre da mesma fonte; posição do arquivo de configuração e valores persistidos se conservam.

Commit: `fix(i18n): aplica tradução externa ou catálogo embutido integral`

#### T15: Tornar `CONFIG_LANG` determinístico no build

What: Gerar o idioma solicitado antes de compilar o consumidor, inclusive ao trocar `en` e `pt` de forma incremental.
Where: `Makefile`
Depends on: T3, T14
Reuses: `bin2c`, `-Lang` no wrapper e catálogos de T13.
Requirement: SC-18, SC-20, SC-22, SC-23.
Tests: `language-assets`; sete casos de build (dois limpos, três na sequência incremental, um idioma inexistente com saída anterior, um paralelo); smoke em M7 sem externo confirma fallback `pt` e `en`.
Gate: Quick (`CASE=language-assets`) + Build + Integração (M7, variantes embutidas).

- [ ] Todos os casos válidos geram o catálogo esperado e zero warnings; o inválido retorna código não zero e diagnóstico `zz`, sem reportar artefato antigo como novo.

Commit: `fix(build): regenera idioma embutido na troca de CONFIG_LANG`

### Phase 5: Procedimento e homologação

#### T16: Documentar o procedimento de instalação e retorno

What: Atualizar o guia operacional em português para ARK-4 e CFW legado, incluindo rollback, PSP Go, mídia grande, formatos dependentes de driver e `CONFIG_LANG`.
Where: `README.md`
Depends on: T12, T15
Reuses: documentação do repositório, `readme.txt` histórico e wiki do ARK-4.
Requirement: SC-06, SC-25.
Tests: integração manual de dois checklists, um por mecanismo de instalação/desativação, e checagem de que o procedimento não declara a matriz como aprovada sem evidência.
Gate: Matriz (procedimento M1/M2/M7).

- [ ] Um testador consegue ativar/desativar pelo arquivo correto, localizar configurações e traduções e confirmar retorno ao XMB sem editar flash.

Commit: `docs(psp): documenta instalação, idiomas e recuperação`

#### T17: Homologar a matriz com o PRX final

What: Registrar resultados reproduzíveis e limites de suporte para o artefato candidato.
Where: `tests/psp/resultados.md`
Depends on: T16
Reuses: fixtures/roteiro da matriz, hash do build T15 e critérios da spec.
Requirement: SC-01, SC-02, SC-03, SC-05, SC-06, SC-07, SC-08, SC-09, SC-10, SC-11, SC-12, SC-13, SC-14, SC-15, SC-19, SC-20, SC-21, SC-25.
Tests: matriz M1–M9 com ambiente, hash, esperado/observado e evidência (captura, log, saída nativa ou transcrição de passos). Apontar testes host para critérios exclusivamente puros. Incluir PPSSPP separado das provas VSH.
Gate: Matriz (cobertura de todas as linhas obrigatórias e controle de formatos).

- [ ] Resultado de cada célula é verificável; `FAIL` ou `SEM EVIDÊNCIA` bloqueia declaração de suporte. O relatório de T17 não substitui o Verifier independente.

Commit: `test(psp): registra a homologação do PRX candidato`

## Diagram-Definition Cross-Check

| Tarefa | Dependências mostradas no fluxo da fase | Pré-requisitos de outras fases no corpo |
| --- | --- | --- |
| T1 | — | — |
| T2 | T1 | — |
| T3 | T2 | — |
| T4 | — | T2 |
| T5 | — | T2 |
| T6 | — | T2 |
| T7 | T4 | — |
| T8 | — | T1, T2 |
| T9 | T8 | T4, T5, T6 |
| T10 | T9 | — |
| T11 | T10 | — |
| T12 | T11 | — |
| T13 | — | T7 |
| T14 | T13 | T7 |
| T15 | T14 | T3 |
| T16 | — | T12, T15 |
| T17 | T16 | — |

## Test Co-location Validation

| Tarefas | Entrega atômica / camada | Teste incluído |
| --- | --- | --- |
| T1, T17 | Um relatório de evidência por tarefa | Matriz, com T1 focado na viabilidade e T17 no comportamento final |
| T2 | Runner host | Controles positivo e negativo no próprio gate |
| T3 | Ajuste comum de dispositivo | Build e integração em dois volumes/modelos |
| T4, T5, T6, T7 | Uma regra/componente puro por tarefa | Casos `path`, `catalog`, `filter`, `language` respectivamente no mesmo commit da regra |
| T8 | Validador de perfil | Teste de perfil host e comparação real com XMB nativo |
| T9, T10, T11, T12 | Um adaptador, modo ou ciclo por tarefa | Integração PSP correspondente no mesmo gate; T9 repete unitários afetados |
| T13 | Catálogo PT-BR | Validação de dados e revisão visual do idioma externo |
| T14 | Seleção e fallback de idioma | Unitário e integração de linguagem no mesmo gate |
| T15 | Dependência do idioma no build | Validação de dados, build incremental e smoke do idioma embutido |
| T16 | Guia operacional | Roteiro reproduzido com os dois mecanismos |

Após o último commit local, um Verifier fresco, distinto dos autores, deriva a cobertura SC-01–25 a partir da spec e executa o sensor de discriminação isolado. Mutações candidatas: voltar a 8 vagas, cortar um byte UTF-8, mesclar dois volumes, deixar escapar a última linha do filtro e aceitar tradução parcial. O Verifier cria `validation.md` com `file:line` e evidência por requisito; `validate_state.py` é gate de conclusão do Execute, não desta revisão.
