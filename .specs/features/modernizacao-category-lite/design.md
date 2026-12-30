# Design: modernização do `category_lite.prx`

**Spec:** [spec.md](spec.md) · **Status:** proposta para revisão, não aprovada. O design não pressupõe que os limites de 32 categorias/255 bytes ou a atualização no Go já funcionem em VSH.

## Architecture Overview

**Recomendação:** separar as regras puras do catálogo dos adaptadores de I/O e VSH. Manter o PRX de usuário, os três modos, as opções XMB e a rota de lançamento nativa. Antes de modificar hooks, comprovar o contrato de integração de cada perfil em T1. Não inferir capacidade pelos tamanhos dos buffers ou pelo sucesso do linker.

| Abordagem para o mesmo contrato | Benefício | Custo / risco |
| --- | --- | --- |
| Núcleo C99 compartilhado + adaptadores VSH existentes | Testar identidade, limites e regras sem firmware; isolar diferenças reais de ABI. | Mapear vida útil e autoria das entradas do CFW antes de publicar o catálogo. **Recomendada.** |
| Troca incremental de capacidades nos adaptadores, com regras mantidas nos modos | Diff inicial menor e mantém callbacks. | Para cumprir o mesmo contrato, cada modo teria de sincronizar identidade, limites, filtros e fallbacks; mais superfície de divergência e pouca prova host. |
| Um provedor VSH por família de CFW sobre um catálogo comum | Isola o que diverge entre ARK-4/PRO/LME quando a ABI exige. | Duplica ciclo de vida e apresentação se adotado como padrão. Usar especialização somente no ponto de divergência demonstrada. |

```mermaid
flowchart LR
    A[Volumes e raízes /ISO e /PSP/GAME] --> B[Adaptador de I/O e CFW]
    B --> C[Catálogo por volume e geração]
    D[Filtro e regras puras] --> C
    C --> E[Pastas, Menu contextual, Multi MS]
    F[Tradução e preferências] --> E
    E --> G[Informações e lançamento originais do CFW]
    H[Validação do perfil VSH] --> B
    H --> E
```

## Code Reuse Analysis

| Código existente | Evidência e reaproveitamento |
| --- | --- |
| `main.c:47-107`, `gcpatches.c:69-179`, `pspdefs.h` | Entry point e tabelas de firmware/NID atuais. `module_start` agrupa 6.60/6.61, mas o repositório só tem um conjunto `FW_660`. O perfil precisa validar os módulos chamados, incluindo `scePaf`, `sceVshCommonGui`, `Sysconf` e `game_plugin`, não apenas `devkit`. |
| `category.c:30-137`, `category.c:161-254` | Manter semântica de reconhecimento de categorias (`CAT_`, pastas de jogos) e ordenação, não a busca repetida da próxima categoria nem o ajuste artificial de timestamps. |
| `gcread.c:40-52`, `gcread.c:133-174`, `gcread.c:226-297` | Adaptador de diretório e `getstat`; hoje há seleção de 52 bytes, buffers de 128/256, composição em `d_name`, cópia para `d_private` sem limite visível e fallback para ISO com marcador do ME. Rastrear também informações e operações nativas sobre o item, além de `Dread`. |
| `mode.c:58-93`, `mode.c:190-207`, `selection.c:319` | Reusar o modo Por categoria e a integração XMB: contagem, índice e título devem usar o mesmo snapshot. `HijackGameClass(32)` escapa no grupo 6.30+; não prova 32 no 6.6x. `CategorizeGamePatched` usa volume `0` ao avançar; não replicar. |
| `multims.c:39-74`, `context.c:48-105`, `vshitem.c:115-199` | Reusar a seleção VSH e a rota original de ação. A base compartilha `category`, `global_pos`, unload e alguns descritores globais; `last_action_arg` é indexado por volume, mas isso não invalida todos os dados antigos. `vshitem.c:139-140` indexa só `/PSP/GAME` nos modos não-Pastas; não assumir que o CFW entrega mesclagem. |
| `config.c:30-95`, `sysconf.c:147-200`, `language.c:31-109`, `filter.c:56-106`, `utils.c:119-150,193-220` | Manter arquivos e chave de idioma do XMB. Corrigir os pontos de entrada que leem contagens/tamanhos ou publicam campos em etapas; tratar entradas defeituosas como dados e não como parte do catálogo em uso. |
| `Makefile:1-24`, `scripts/build-psp.ps1`, `Dockerfile.psp` | Reusar `bin2c`, as flags de compatibilidade e o wrapper Docker. A geração atual compartilha um header para todos os idiomas; validar dependências em builds limpos, incrementais e paralelos. |

## Components

| Componente e fronteira | Interface e responsabilidade |
| --- | --- |
| **Núcleo host C99** · `category.c`, `utils.c`, `filter.c`, `language.c` ou vizinhos pequenos para regras puras | Recebe segmentos com comprimento, registros candidatos e bytes de configuração; devolve validação, comparação, filtragem e projeção de rótulo determinísticas. Não chama PAF, registry ou filesystem; execução host usa a regra que o PRX usa. |
| **I/O e integração de raízes** · `gcread.c` | Resolver `(volume, raiz, caminho original)` para os hooks necessários. Associar cada entrada à origem já exposta pelo driver; não fabricar EBOOT para uma ISO nem duplicar a enumeração entre VSH e CFW. Validar comprimentos de saída antes de copiar; onde a ABI não comporta o caminho, só transportar referência opaca se todos os consumidores verificados a resolverem, inclusive informações/lançamento e rotas nativas de manipulação. |
| **Catálogo e apresentação** · `category.c`, `mode.c`, `selection.c`, `vshitem.c`, `context.c`, `multims.c` | Publicar uma geração ordenada por volume, com a mesma contagem para criação de slots, títulos e seleção. Adaptadores recebem uma identidade tipada que distingue categoria, Sem categoria e item nativo; não usam bytes do rótulo ou índice de outro volume para resolver caminho. O limite 32 vale para Pastas; nos outros modos, preservar a navegação legada sem colisão nos IDs dos casos da matriz. |
| **Perfil e ciclo VSH** · `main.c`, `gcpatches.c`, `selection.c`, `vshitem.c`, `pspdefs.h` | Validar pré-requisitos do conjunto de alterações de cada capacidade: versão/distribuição, módulo carregado, limites da região e interface esperada, incluindo dependências do CFW na rota de cache. Publicar apenas um conjunto coerente. Na troca de categoria ou de volume, selecionar/carregar apenas a geração alvo, sem reiniciar VSH. |
| **Idioma e configurações** · `language.c`, `language.h`, `sysconf.c`, `config.c`, `filter.c` | Instalação usa o volume do modelo para arquivos auxiliares (`ef0:` no Go, `ms0:` nos demais). Validar tamanho, conteúdo e leitura de cada entrada antes de ativá-la; `gclite.bin` válido retém layout/valores. Usar catálogo embutido após rejeitar o externo como unidade. |
| **Build e documentação de uso** · `Makefile`, `scripts/build-psp.ps1`, `README.md` | `CONFIG_LANG` precisa selecionar o insumo efetivo da compilação de `language.o`, sem reusar um header do idioma anterior. O wrapper repassa o código e propaga o erro; manter `DEBUG`, `BENCHMARK`, PRX/ABI e SDK-alvo. Atualizar documentação pública somente com combinações e resultados demonstrados. |

## Data Models

| Registro | Contrato |
| --- | --- |
| Volume | `ms0:` e `ef0:` têm gerações e descritores separados. Seleção atual = `(volume, geração, categoria-ou-sem-categoria)`. Callback fora da geração atual não pode abrir a identidade antiga. |
| Categoria | Chave `(volume, nome físico canônico)`, com `CAT_` removido da parte comparável apenas quando exigido pela política de prefixo. Não dobrar caixa, normalizar Unicode ou descartar `XX` da chave. Guardar raiz/caminho original nos itens. Para união, data = maior `mtime` válido entre raízes; data indisponível = 0. Sem categoria é um tipo separado, nunca uma chave derivada da tradução. |
| Item | Chave física `(volume, raiz, caminho relativo em bytes)`. Duas leituras/aliases do mesmo conteúdo físico resultam em um item; caminhos reais distintos mantêm dois itens, mesmo quando o nome final coincide. DLC validado em jogo não é entrada de lançamento. |
| Caminho vs. texto | Até 255 bytes físicos mais NUL no domínio testado; verificar cada destino real do adaptador. UTF-8 inválido rejeita a entrada; caracteres válidos fora do repertório comprovado do renderer podem usar substituto visual sem alterar o caminho. Encurtar por unidades completas para o limite do campo VSH, separado do comprimento do caminho. |
| Metadados temporários | Um snapshot por volume ativo, invalidação explícita antes de reler; iterar o catálogo ordenado sem reordenar por item emitido. Guardar referências dos itens somente quando o CFW não consegue fornecer a identidade para a seleção; não copiar a biblioteca inteira em cada abertura. |
| Filtro e tradução | Filtro usa linhas não vazias e comparação exata do basename em bytes, incluindo extensão. Tradução é um snapshot de 21 entradas com até 255 bytes por linha antes da conversão. LF/CRLF, último LF opcional e barra invertida (`\`) preservada como escape. BOM opcional só no externo. Arquivos de idioma `pt`/`en` embutidos não usam BOM. |

### Transição de catálogo no PSP Go

1. Resolver o volume a partir da ação ou caminho real, não de uma escolha anterior compartilhada por ambos os dispositivos.
2. Ao fechar a geração ativa, invalidar referências e fechar descritores dessa geração. Uma saída do XMB ou falha de reabertura não publica uma geração parcial.
3. Reusar o ciclo de reentrada/unload do `game_plugin` somente se T1 comprovar que limpa a lista para o próximo destino no Go sem reiniciar VSH. Validar a mesma sessão em Multi MS e Menu contextual, e a navegação por volume em Pastas; selecionar cada modo antes da sequência de teste.
4. Ativar a nova geração somente quando a interface VSH e os caminhos da seleção estiverem prontos. Ausência de volume mostra o comportamento nativo do dispositivo, sem reusar o catálogo de outro volume.

## Matriz de compatibilidade

Os testes são diferenciais: ativar/desativar só o plugin e comparar em mesma mídia, CFW, driver e conjunto de fixtures. Fixar modelo, build do CFW, modo, caminho da instalação e hash do PRX. Usar bibliotecas descartáveis, homebrews de identificação e conteúdo legitimamente disponível ao testador; não distribuir dumps, jogos ou licenças. Jogos/PS1 passam ao ver o identificador/cena de referência e retornar ao XMB. DLC passa quando é visível no jogo anfitrião do baseline, não pela presença de um arquivo.

| ID | Ambiente obrigatório | Casos e resultado |
| --- | --- | --- |
| M1 | PSP-3000 (não-Go), 6.61 ARK-4 cIPL, `ms0:` | `vsh, ms0:/seplugins/category_lite.prx, on` em `PLUGINS.TXT`, sem registro concorrente em `VSH.TXT`. **Hardware real do usuário disponível (`D:\`, FAT32 7,46 GB).** Três modos e opções, união ISO/GAME, ISO/CSO/ZSO nativos ao CFW, homebrew, PS1, DLC anfitrião, filtro e retorno nativo ao desativar. |
| M1b | PSP não-Go, 6.60 ARK-4, `ms0:` | Mesmo procedimento `PLUGINS.TXT` de M1 no firmware 6.60 oficial suportado pelo ARK-4. Sem hardware 6.60 disponível no momento. |
| M2 | PSP não-Go, 6.60 PRO-C2, `ms0:` | `ms0:/seplugins/category_lite.prx 1` como primeira entrada de `VSH.TXT`; três modos, união, ISO sem duplicação, homebrew e PS1 quando presentes no controle nativo. |
| M3 | PSP não-Go, 6.61 PRO-C2, `ms0:` | Equivalente à M2 com versão/driver fixados de forma independente. |
| M4 | PSP não-Go, 6.60 LME, `ms0:` | Primeira entrada de `VSH.TXT`, três modos, categoria homônima ISO/GAME, espaço final legítimo separado do marcador ME, ISO e homebrew pelo caminho correto. |
| M5 | PSP não-Go, 6.61 LME, `ms0:` | Equivalente à M4; validar com o driver realmente selecionado no CFW. |
| M6 | PSP não-Go, ARK-4 6.61, adaptador/cartão FAT32 de ≥ 128 GB reconhecido nativamente | 31 categorias físicas visíveis, Sem categoria e 512 itens elegíveis distribuídos entre raízes. Conferir enumeração/reentrada, lançamento do primeiro e último e capacidade/espaço livre do XMB com o PRX ligado/desligado; medir duração e memória sem transformar uma estimativa não medida em limite. Executar também fixtures de 9, 32 e 33 categorias e caminhos de 254/255/256 bytes em um volume descartável ou adaptador de teste para fronteiras que o FS não possa criar. |
| M7 | PSP Go, ARK-4 6.61, `ef0:` e `ms0:` disponíveis | `vsh, ef0:/seplugins/category_lite.prx, on` na localização de `PLUGINS.TXT` suportada pelo CFW. Categorias homônimas com títulos distintos. Dez ciclos da sequência SC-08 em cada modo; repetir um após suspensão. Remover/reinserir `ms0:` entre lista e abertura; provar que `ef0:` continua navegável. Rodar PT-BR externo no `ef0:`, fallback embutido `en`/`pt` e preservação de configuração. |
| M8 | Perfil 6.6x incompatível simulado em host/fixture autorizado; firmware legado em hardware se disponível | Em incompatibilidade, nenhum grupo parcial é aplicado. No legado, preservar o caminho existente e registrar `não testado` se não houver hardware; não declarar regressão resolvida nem certificação. |
| M9 | PPSSPP, versão registrada; XMB emulado se disponível | Smoke dos fixtures de homebrew/PS1 e do retorno onde os recursos existem, sem depender do PRX. Registrar o que se executou; a execução do plugin PSP tradicional e o suporte CFW são prova de hardware. |

Em M1–M5, registrar cada formato exigido pela matriz separadamente como `PASS`, `FAIL`, `NATIVO NÃO SUPORTADO` (controle negativo com plugin desligado) ou `SEM EVIDÊNCIA`. Para ISO, homebrew e a união nas linhas obrigatórias, `NATIVO NÃO SUPORTADO` não substitui o fixture mínimo esperado: escolher mídia/driver funcional ou registrar bloqueio. Para ZSO, usar uma linha em que o driver confirme suporte, preferencialmente M1. Capture o retorno ao XMB, não só a presença do ícone.

**Fontes verificadas:** [Wiki oficial de plugins ARK-4](https://github.com/PSP-Archive/ARK-4/wiki/Plugins) para `PLUGINS.TXT` no runlevel `vsh` e [README oficial ARK-4](https://github.com/PSP-Archive/ARK-4/blob/main/README.md) para instalação em 6.61. [XMB no PPSSPP](https://www.ppsspp.org/docs/getting-started/how-to-run-the-xmb) e [plugins no PPSSPP](https://www.ppsspp.org/docs/reference/plugins) descrevem superfícies diferentes. `README.md` e `readme.txt` são histórico do fork, não certificação de ABI. Não houve confirmação independente para a ABI de 6.61, a capacidade de slots, a identidade de entradas ZSO no XMB ou a atualização em `ef0:`. Context7 não encontrou ARK-4; a pesquisa usou a documentação primária e manteve os limites como hipóteses.

## Error Handling Strategy

| Condição | Resposta e prova prevista |
| --- | --- |
| Região ou perfil incompatível | Validar antes de publicar hooks dependentes. Preservar a operação nativa; mock das escritas com total igual a zero para grupo não aprovado, mais comparação do fluxo nativo. |
| Excesso de categorias ou enumeração incompleta | Não publicar a lista parcial em Pastas. Preservar a lista nativa nesse volume e invalidar a geração incompleta; log de diagnóstico em build `DEBUG`. |
| Caminho/UTF-8 inválido | Não montar referência truncada; ignorar a entrada e manter as demais. Verificar o destino também em Informações/lançamento e a ausência de escrita involuntária. |
| Ausência/remoção de mídia | Fechar descritores da geração afetada e não consultar identidades antigas. Encaminhar a condição para VSH nativo e reler na próxima abertura. |
| Filtro/idioma lido parcialmente | Filtro inválido não se aplica. Idioma inválido resulta em 21 entradas embutidas, sem mistura de traduções. |
| `CONFIG_LANG` ausente da árvore | Falhar antes de tratar a saída como atual; não declarar sucesso nem desabilitar warnings para passar. |

## Risks & Concerns

| Risco | Evidência | Mitigação / gate |
| --- | --- | --- |
| Slot da VSH ou campo de caminho menor que a meta | `mode.c:190-207`, `gcread.c:145-152`, `selection.c:319` | T1 confronta capacidade e consumidores no hardware antes de qualquer novo hook. Aumentar buffer local ou testar apenas enumeração não libera o gate. |
| Compatibilidade aparente pela versão | `main.c:119-130`, `gcpatches.c:69-179`, `selection.c:313-319` | T1/T8: evidência de ABI por perfil; tratar hardcode fora da tabela junto do perfil; nenhuma escrita parcial em incompatibilidade. |
| O Go usa catálogo, descritor ou categoria de outro volume | `mode.c:77`, `gcread.c:300-315`, `vshitem.c:164-199`, `multims.c:60-70` | T11/T12/M7: identidade de volume e geração; testar com categorias homônimas, retorno e reentrada real. |
| Perda/duplicação de títulos com integração nativa do CFW | `category.c:217-254`, `vshitem.c:139-140`, `gcread.c:226-268` e histórico do ME | Reusar rotas observadas de listagem/lançamento. Fixture homônimo, três modos, controle PRX desligado e validação de ZSO/PS1/DLC separadamente. |
| Ordenação perde item em empate e iteração repetida cresce com a biblioteca | `category.c:30-65,96-131` | T5 mede um único ordenamento por snapshot; usa desempate explícito e conserva `mtime` original. M6 registra duração e alocações do catálogo em reentrada. |
| Conversão e leituras sem fronteira | `utils.c:119-150,193-220`, `filter.c:41-70`, `language.c:37-109`; índice de largura em `vshitem.c` | T4/T6/T7/T14 cobrem tamanho, registro de idioma fora da faixa, bytes UTF-8 inválidos, entradas parciais e tradução integral antes de publicar. |
| `gclite.bin` e atualização de mídia têm ciclo distinto | `config.c:32-89`, `sysconf.c:173-196` | Preservar o layout válido e não usar regravação de preferências como mecanismo de troca de categoria. T12/T14 testam ambos os caminhos. |

## Tech Decisions

| Proposta | Escolha e razão |
| --- | --- |
| Caminho físico não é rótulo VSH | Rastrear identidade de ponta a ponta. Não usar truncamento, casefold, normalização Unicode ou prefixo visual como chave de acesso. |
| Uma política de catálogo, vários adaptadores | Centralizar igualdade, filtro, ordem e elegibilidade; manter diferenças de CFW na borda. Evita reescrever o carregador de disco. |
| Compatibilidade por evidência | Usar bases conhecidas e checar pré-condições; ausência de prova bloqueia a declaração de suporte. Nenhuma decisão transversal aprovada neste rascunho. |

## Portão de viabilidade (T1)

Antes de editar C, registrar a versão/disponibilidade de M1–M7, a capacidade observada da lista VSH em 6.6x, os limites nos consumidores de caminho, as rotas de enumeração/lançamento nativo por CFW e a estratégia verificável de reentrada em `ef0:`. Se faltar hardware para medir 32 slots, 255 bytes ou atualização sem reset, o registro deve distinguir **não medido** de **inviável**. Nenhum dos dois libera mudanças que dependam da capacidade. Se um limite real impedir A1, A2 ou A4, voltar à revisão com o limite medido e as alternativas; não baixar o critério durante Execute.
