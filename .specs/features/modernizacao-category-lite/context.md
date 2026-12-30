# Contexto da revisão: `category_lite.prx`

**Estado:** propostas iniciais, sem aprovação de comportamento ou arquitetura. A solicitação definiu o escopo e autorizou apenas Specify, Design e Tasks.

## Limite da feature

Modernizar o catálogo no XMB sem trocar o carregador do CFW, sem alterar os jogos do usuário e sem substituir os três modos existentes. O build em `6b995ee` é o baseline informado; ele não comprova compatibilidade em execução.

## Pontos para a revisão

| Pergunta de produto | Proposta submetida | Alternativa e custo |
| --- | --- | --- |
| O que o usuário vê quando o modo Pastas excede a capacidade? | Limite alvo de 32, com retorno à lista nativa para não esconder o excedente (A1). | Paginar no XMB manteria a categorização, mas exigiria uma nova interação e prova adicional da ABI. |
| O que define a mesma categoria ou item? | Chave física exata por volume e ambos os roots; rótulo abreviado não participa da seleção (A2, A3). | Unir pelo rótulo ignorando caixa/acentos reduz categorias aparentes, mas pode unir diretórios intencionalmente distintos. |
| O que pode ser publicado como compatível? | Somente a combinação de modelo, firmware, CFW, driver e formato realmente testada; 6.61 ARK-4 em PSP Go é alvo obrigatório (A4, A6). | Tratar a família 6.6x como compatível por versão reduziria a matriz, mas não comprova o ciclo de vida de módulos nem a ABI. |
| Como um usuário escolhe PT-BR? | Chave `pt` para a tradução externa do idioma XMB ou para o idioma embutido no build; fallback sempre integral (A5). | Adicionar seletor ou alias `pt-BR` criaria nova configuração sem evidência de que a atual seja insuficiente. |

Os padrões propostos e o motivo estão na [spec](spec.md#assumptions--open-questions). A [matriz](tasks.md#test-coverage-matrix) aplica testes host, build, PSP real e smoke limitado no PPSSPP (A7). Não há escolha de produto registrada em nome do usuário. Rever as metas ou confirmar o plano antes de T1.
