# Regras de transformação: funções, contratos e testes para o CAS

## 1. Escopo e referências

Especificação para ampliar o CAS C++20 documentado nos arquivos API.md e ARCHITECTURE.md fornecidos. Foi escrita antes do motor de reescrita; desde então as etapas de travessia e `ReplaceRepeated` foram implementadas (status abaixo), então parte do que aqui era proposta já é código — conferir `API.md` e o status. Assinaturas/helpers que ainda apareçam como proposta podem ter sido implementadas.

Referência principal: [Transformation Rules and Definitions — Wolfram Language](https://reference.wolfram.com/language/tutorial/TransformationRulesAndDefinitions.html).

O objetivo é implementar um núcleo de reescrita reutilizável por simplificação e integração, sem exigir uma linguagem de programação equivalente à Wolfram Language. Separar operações estruturais de regras matemáticas justificadas. Nem toda substituição estrutural preserva valores ou domínio.

> **Status (2026-10-24):** as etapas 1–3 do §8 estão implementadas
> (`replace`/`replace_all` em `src/rewrite/replace.cpp`, `Rule`/`make_rule` em
> `src/rewrite/rule.cpp`, e o motor *bottom-up* com cascata `apply_rules` em
> `src/rewrite/rewrite.cpp` preservado como estratégia separada). A etapa 5
> (`ReplaceRepeated`) foi implementada: `replace_repeated` executa
> `replace_all` em passes até `FixedPoint` (estados consecutivos estruturalmente
> iguais), `CycleDetected` (estado igual a um anterior) ou `ResourceLimit`
> (orçamento único compartilhado; um passe truncado é descartado e o último
> estado commitado é devolvido). Hashes servem só de índice; a igualdade é
> confirmada estruturalmente. TR-05 e TR-10 deixaram de ser *deferred* e passam
> com `FixedPoint`; RR-01..RR-04 cobrem a distinção terminação/ciclo/limite.
> Guardas tipados (etapa 4) e `ReplaceList`/`ReplacePart` (etapa 6) seguem
> abertos.

## 2. Base existente

- `match(expr, pattern, pattern_vars)` reconhece padrões estritamente estruturais e devolve bindings consistentes; não faz matching associativo ou comutativo.
- `matches` é a versão booleana do matching.
- `replace(UExpr, name, replacement)` substitui ocorrências de uma variável por nome; não é um mecanismo geral de aplicação de regras.
- `Expr` é uma árvore binária move-only, exceto chamadas Apply com argumentos posicionais variádicos.
- `clone`, comparação estrutural, análise de domínio, contexto e orçamentos já são conceitos documentados.

Preservar esses contratos. A nova funcionalidade fica em APIs próprias, sem fazer `match` adquirir semântica algébrica implicitamente.

## 3. Notação usada nos testes

Os exemplos usam uma DSL de especificação, não strings que o parser atual necessariamente aceita:

- `$u`, `$v`, `$n`: metavariáveis que capturam uma árvore inteira.
- `u`, `v`, `x`, `y`: símbolos literais, salvo indicação.
- `f[$u]`: Apply com nome literal f e um argumento; colchetes evitam a ambiguidade do parser atual entre função e multiplicação.
- `Add(a,b)`, `Mul(a,b)`: forma estrutural explícita quando associação importa.
- `->`: regra de template imediato; `:>`: regra por callback avaliado após casar e aprovar a condição.
- Condições como `Integer($n)` e `Independent($u,x)` são predicados tipados do mecanismo de regras, não funções numéricas no AST.
- `RA`, `RR`, `RL`: replace_all, replace_repeated e replace_list propostos.
- Exceto quando indicado, não executar simplify, canonicalize ou evaluate automaticamente.

Comparar árvores por estrutura, não por impressão. Nos testes matemáticos, verificar também as condições e o domínio. Construir AST diretamente nos testes de estrutura evita que o parser mascare defeitos.

## 4. Funções e operadores importantes

### Rule — lhs -> rhs

Representa um padrão de entrada e um template de saída. Na Wolfram Language, o lado direito é avaliado quando a regra é construída. Para o CAS sem avaliador global, propor contrato mais simples e explícito: armazenar um template imutável já preparado pelo chamador; só executar preparação se uma política declarada a solicitar.

Na aplicação, instanciar o template com os bindings de uma única vez, sem substituir novamente dentro das árvores capturadas. Clonar cada uso de um binding para manter ownership seguro. Rejeitar na criação metavariáveis livres no template que não estejam declaradas no padrão; símbolos literais são permitidos.

Exemplo: `f[$u] -> Add($u,1)` transforma `f[x^2]` em `Add(x^2,1)`.

### RuleDelayed — lhs :> builder

Executa um construtor de resultado depois do matching e da aprovação da condição. O construtor recebe bindings somente de leitura e contexto. Isso permite derivar uma captura, calcular um coeficiente ou construir uma chamada recursiva de integração.

Não executar o builder para um padrão incompatível ou condição não provada. Builder não deve modificar contexto, regras ou bindings. Callbacks com contadores existem nos testes como instrumentação, não como semântica matemática.

### Replace — aplicação na raiz

Tenta regras em ordem somente contra a expressão inteira e usa a primeira aprovada. Se nenhuma se aplicar, devolve uma cópia intacta. Variante com níveis pode vir depois; não mudar o padrão de aplicação na raiz.

### ReplaceAll — aplicação em árvore

Definir percurso de cima para baixo: tentar a lista na raiz; se alguma regra se aplicar, devolver a substituição sem visitar os filhos originais nem o novo resultado nesse passe. Se nenhuma se aplicar, visitar os filhos originais, na ordem estrutural, e reconstruir o nó.

Aplicar somente a primeira regra aprovada em cada posição. Não voltar a testar o pai depois de transformar filhos. Não significa “reescrever cada nó até saturar”. O contrato deve ser testado explicitamente para evitar uma implementação bottom-up com resultados diferentes.

### ReplaceRepeated — repetição de passes

Executa ReplaceAll em passes sucessivos até igualdade estrutural entre estados consecutivos, detecção de ciclo ou limite. Distinguir `FixedPoint`, `CycleDetected` e `ResourceLimit`. Usar hashes apenas como índice e confirmar igualdade estrutural.

Um passo sintaticamente aplicado que devolve a mesma árvore pode ter ocorrido sem progresso; registrar isso sem consumir infinitos passes. O orçamento inclui matching, guardas, builders e tamanho gerado.

### ReplaceList — enumeração de resultados

Na primeira versão, tentar todas as regras na raiz e devolver os resultados de todas as regras aprovadas, em ordem. Isso difere de Replace, que usa só a primeira. Com o matcher estrutural atual, cada regra tem no máximo um binding para a raiz.

Não prometer todas as decomposições AC de uma soma. Essa capacidade exige outro matcher. Preservar duplicatas por padrão; deduplicação estrutural pode ser opção explícita. Enumeração interrompida precisa indicar `complete=false`.

### ReplacePart — substituição por posição

Usar caminhos com índices base zero: `[]` é a raiz; binários têm filhos 0/1; Neg tem filho 0; Apply tem argumentos 0..n-1. Nome da função, operador e conteúdo numérico não são filhos acessíveis nesta versão.

Validar o caminho antes de editar. Para múltiplos caminhos, interpretar posições na árvore original e aplicar simultaneamente; rejeitar duplicatas e relações ancestral/descendente para evitar ambiguidade. Não deixar uma edição anterior mudar o significado da seguinte.

### Dispatch — indexação de regras

Compilar um conjunto de regras em índices por operador, nome e aridade, mantendo um bucket de padrões genéricos. A indexação só elimina candidatos impossíveis; não reordena prioridades. Intercalar candidatos específicos e genéricos pela ordem original.

O conjunto compilado é imutável; mudar a lista exige nova compilação ou invalidação explícita. Regras condicionais e callbacks conservam o comportamento da versão sem índice.

### Condition e PatternTest — condições e predicados

Usar condições tipadas, por exemplo Integer, Independent, NonZero, Positive e uma composição lógica. Distinguir fatos estruturais decidíveis de proposições matemáticas incompletas.

Predicados matemáticos retornam `Proven`, `Disproven` ou `Unknown`; somente Proven habilita uma regra rigorosa. Unknown não significa falso, mas a aplicação deve ser recusada. Uma API que carrega condições pode devolver uma alternativa condicional separada; não unir esse comportamento ao perfil rigoroso implicitamente.

### Map e MapAt — aplicação controlada de uma função

Map aplica uma transformação aos filhos imediatos definidos pelo contrato; MapAt aplica em posições explícitas. São úteis para controlar a travessia, mas não precisam bloquear o MVP de regras. Não presumir que o AST binário tenha a mesma noção de termos de uma soma variádica.

### Set, SetDelayed, Unset e Clear — definições de sessão

Set avalia e armazena uma definição; SetDelayed armazena uma receita avaliada a cada uso; Unset remove uma definição específica; Clear remove definições de símbolos. Requerem um ambiente de avaliação que o CAS atual não documenta.

Deixar como fase opcional. Se implementados, usar um `EvaluationEnvironment` explícito por sessão, sem estado global oculto. Diferenciar prioridades de definições persistentes das regras de uma lista explícita: a primeira versão deve usar prioridade declarada, sem tentar inferir automaticamente a generalidade de padrões arbitrários.

### OwnValues, DownValues, UpValues e memoização

Representam categorias de definições ligadas a símbolos e aplicações. São conceitos de um avaliador completo, não requisitos para simplificar ou integrar. Memoização interna é útil antes disso, desde que a chave inclua contexto, semântica e versão das regras e não transforme uma falha por limite em impossibilidade matemática.

## 5. Arquitetura proposta

Tipos conceituais:

```cpp
struct RewriteRule {
    RuleId id;
    Pattern pattern;
    Guard condition;
    Replacement replacement; // template ou builder
};

struct RewriteOptions {
    RewriteLimits limits;
    bool record_steps = false;
};

enum class RewriteStop { SinglePass, FixedPoint, CycleDetected,
                         ResourceLimit, Unsupported };

struct RewriteResult {
    UExpr expression;
    bool changed;
    RewriteStop stop;
    ResourceUsage usage;
    // condições e evidência, quando aplicáveis
};
```

Separar: matching; instanciação simultânea; condições; construção; estratégia de percurso; índice; orçamento; evidência. O integrador chama o mesmo núcleo com regras próprias, sem codificar Integral como uma função comum em Apply.

Metavariáveis devem ter identidade própria no Pattern. Adaptar os nomes do matcher legado sem confundir um símbolo literal com uma captura. Bindings compartilhados imutáveis não dispensam clones no resultado move-only.

Regras estruturais arbitrárias não produzem certificados de igualdade. Regras matemáticas precisam de identificador, hipóteses, checker e política de domínio. Sem checker, um trace continua sendo explicação, não prova independente.

## 6. Matriz de testes

### A. Matching e instanciação — 12 testes

| ID | Entrada e regra | Resultado esperado |
| --- | --- | --- |
| MT-01 | f[x]; f[$u] -> $u | x |
| MT-02 | f[x+y]; f[$u] -> g[$u] | g[x+y], preservando a associação capturada |
| MT-03 | f[x,x]; f[$u,$u] -> same[$u] | same[x] |
| MT-04 | f[x,y]; f[$u,$u] -> same[$u] | Nenhuma aplicação |
| MT-05 | f[x+y,y+x]; f[$u,$u] -> 1 | Nenhuma aplicação: sem comutatividade |
| MT-06 | f[x,y]; f[$u,$v] -> g[$v,$u] | g[y,x] |
| MT-07 | f[x,y,z]; f[$u,$v] -> 0 | Nenhuma aplicação: aridade diferente |
| MT-08 | g[x]; f[$u] -> 0 | Nenhuma aplicação: nome diferente |
| MT-09 | x+y; x -> z | Símbolo x é literal; Replace na raiz não aplica |
| MT-10 | f[x]; f[$u] -> g[$missing] | Rejeitar regra na criação |
| MT-11 | f[x]; f[$u] -> g[$u,$u] | Duas árvores independentes de x |
| MT-12 | Add(x,Add(y,z)) contra Add(Add($u,$v),$w) | Não casar associações diferentes |

### B. Percurso, simultaneidade e prioridade — 14 testes

| ID | Operação | Resultado esperado |
| --- | --- | --- |
| TR-01 | Replace(f[x], x->y) | f[x] |
| TR-02 | RA(f[x], x->y) | f[y] |
| TR-03 | Replace(f[x], f[$u]->g[$u]) | g[x] |
| TR-04 | RA(x, [x->y,y->z]) | y, não z |
| TR-05 | RR(x, [x->y,y->z]) | z, FixedPoint com orçamento suficiente |
| TR-06 | RA(pair[x,y], [x->y,y->x]) | pair[y,x], sem cascata |
| TR-07 | RA(h[h[x]], h[$u]->g[$u]) | g[h[x]], não g[g[x]] |
| TR-08 | RA(Add(x,y), [Add(x,y)->a,x->b]) | a: pai substituído antes dos filhos |
| TR-09 | RA(f[x], [x->y,f[y]->z]) | f[y]; pai não é retestado no mesmo passe |
| TR-10 | RR(f[x], [x->y,f[y]->z]) | z |
| TR-11 | Replace(f[x], [f[$u]->a,f[x]->b]) | a: lista explícita preserva ordem |
| TR-12 | Mesma consulta com lista invertida | b |
| TR-13 | RA(x, x->Add(x,1)) | Add(x,1), sem recursão na saída |
| TR-14 | RA(Add(f[x],f[y]), f[$u]->g[$u]) | Add(g[x],g[y]) |

### C. Templates e callbacks — 8 testes

| ID | Cenário | Resultado esperado |
| --- | --- | --- |
| CB-01 | Template preparado com contador externo e três casamentos | Preparação uma vez; instanciação três vezes |
| CB-02 | Builder delayed em três casamentos aprovados | Três chamadas |
| CB-03 | Padrão incompatível | Builder nunca executado |
| CB-04 | Condição Disproven | Builder nunca executado |
| CB-05 | Condição Unknown no perfil rigoroso | Builder nunca executado |
| CB-06 | Bindings u->y e v->x; template pair[$u,$v] | pair[y,x], sem substituir dentro da captura y |
| CB-07 | Builder devolve ausência de resultado | Contrato explícito: não aplicada, continuar próxima regra |
| CB-08 | Builder lança erro de programação | Propagar erro tipado; não converter em prova ou NoMatch silencioso |

Instrumentação de efeitos não deve alterar a semântica de regras matemáticas puras. Definir na API a diferença entre builder que declina e falha de execução.

### D. Condições e pegadinhas matemáticas — 12 testes

| ID | Regra/caso | Resultado esperado |
| --- | --- | --- |
| GD-01 | Pow($u,2) -> $u; nenhuma condição | Pode executar no perfil estrutural, mas nunca gerar Equal automaticamente |
| GD-02 | sqrt($u^2) -> $u sob u>=0; entrada sqrt(x^2), x>=0 | x |
| GD-03 | Mesma regra com x<0 | Não aplicar; regra alternativa correta pode produzir -x |
| GD-04 | Mesma regra sem sinal conhecido | Não aplicar no perfil rigoroso |
| GD-05 | $u/$u -> 1, condição NonZero($u); x/x, x!=0 | 1 |
| GD-06 | Mesma regra, x/x, sem hipótese | Não aplicar em PreserveDomain |
| GD-07 | Mesma regra, u=0 | Recusar antes de construir resultado |
| GD-08 | log($u*$v) -> log($u)+log($v), ambos positivos | Aplicar sob provas independentes de positividade |
| GD-09 | u<0 e v<0 na regra anterior | Não aplicar, embora u*v>0 |
| GD-10 | 0*(1/x) -> 0 | Recusar no perfil rigoroso sem x!=0 ou carregar restrição em modo explícito |
| GD-11 | Contexto contraditório e regra x->x | InvalidContext antes de qualquer prova matemática |
| GD-12 | Metavariável ligada a árvore com Real em regra algébrica exata | UnsupportedSemantics ou regra recusada; nenhuma racionalização silenciosa |

Não simplificar a entrada antes de guardar as restrições: x/x e 0*(1/x) podem já ter perdido os polos no simplificador legado. Testar a árvore original.

### E. Enumeração e posições — 12 testes

| ID | Operação | Resultado esperado |
| --- | --- | --- |
| EP-01 | RL(f[x], [f[$u]->g[$u],f[$u]->h[$u]]) | [g[x],h[x]] |
| EP-02 | RL(f[x], [x->y]) | Lista vazia: somente raiz |
| EP-03 | Duas regras distintas produzem g[x] | Duas saídas por padrão |
| EP-04 | EP-03 com deduplicação explícita | Uma saída, com evidência das origens conforme contrato |
| EP-05 | RL(Add(a,Add(b,c)), Add($u,$v)->pair[$u,$v]) | Somente pair[a,Add(b,c)], sem decomposições AC extras |
| EP-06 | Limite de uma saída em EP-01 | [g[x]], complete=false se enumeração interrompida |
| EP-07 | ReplacePart(f[x,y], [1], z) | f[x,z] |
| EP-08 | ReplacePart(Add(x,y), [], z) | z |
| EP-09 | ReplacePart(Neg(x), [1], z) | Erro de posição; entrada intacta |
| EP-10 | Substituir simultaneamente [0] e [1] em f[x,y] por y e x | f[y,x] |
| EP-11 | Caminhos [0] e [0,1] na mesma operação | Rejeitar sobreposição antes de editar |
| EP-12 | Mesmo caminho fornecido duas vezes | Rejeitar duplicata, mesmo com mesma saída |

### F. Ciclos, limites e determinismo — 12 testes

| ID | Cenário | Resultado esperado |
| --- | --- | --- |
| BG-01 | RR(x, x->x) | FixedPoint, sem loop |
| BG-02 | RR(x, [x->y,y->x]) | CycleDetected |
| BG-03 | RR(x, [x->y,y->z,z->x]) | CycleDetected, ciclo de três estados |
| BG-04 | RR(x, x->Add(x,1)) | ResourceLimit, não alegar ciclo |
| BG-05 | max_passes=0 | Consulta intacta e ResourceLimit, sem executar callbacks |
| BG-06 | Zero orçamento de matching e padrão não trivial | ResourceLimit, não NoMatch |
| BG-07 | Saída excederia max_ast_nodes | Recusar commit do candidato |
| BG-08 | Profundidade excessiva na entrada | Preflight antes de clone, print ou matching recursivo |
| BG-09 | Hash constante injetado para todos os estados | Comparação estrutural evita falso ciclo |
| BG-10 | Trace ligado/desligado ou truncado | Mesma saída e motivo de parada |
| BG-11 | Repetir consulta idêntica | Mesma saída, prioridade e status |
| BG-12 | Regra duplica captura grande em cada passe | Limite de nós gerados aplicado também ao custo de clones |

Para este plano, commit atômico por passe em ReplaceAll/ReplaceRepeated: se o passe falhar por recursos, devolver o último estado de passe confirmado. Cobrar o trabalho descartado. ReplaceList é diferente: pode preservar um prefixo enumerado, marcado incompleto.

### G. Dispatch, cache e ownership — 10 testes

| ID | Cenário | Resultado esperado |
| --- | --- | --- |
| DS-01 | Executar cada caso com e sem Dispatch | Árvores, condições e status semânticos iguais sob orçamento suficiente |
| DS-02 | Regra genérica $u->a antes de f[$v]->b | a com e sem índice |
| DS-03 | Inverter as regras de DS-02 | b para entrada f[x] |
| DS-04 | Mesmo nome de função, aridades 1 e 8 | Bucket de aridade não perde regras elegíveis |
| DS-05 | Condição da primeira regra falha, segunda aprova | Segunda regra usada com e sem índice |
| DS-06 | Alterar RuleSet após criar índice | Snapshot permanece imutável ou reconstrução exigida; nenhum índice obsoleto |
| DS-07 | Cache com x>0 e depois x<0 | Nenhum resultado condicionado reutilizado indevidamente |
| DS-08 | Destruir a entrada após construir a saída | Saída permanece válida |
| DS-09 | Modificar uma das duas cópias produzidas de $u | Outra cópia e entrada não mudam |
| DS-10 | ASan/UBSan em reconstrução de árvores e erros | Sem use-after-free, double-free ou overflow indefinido |

Contadores de trabalho podem diferir entre índices e busca linear. Não exigir independência de resultado em budgets minúsculos: índice pode encontrar uma regra antes do esgotamento. Exigir que toda saída confirmada continue válida e que o limite seja declarado.

### H. Integração e casos estruturais complexos — 10 testes

| ID | Caso | Resultado esperado |
| --- | --- | --- |
| CX-01 | f[g[h[x]],g[h[x]],k[y]] contra f[$u,$u,$v] | u=g[h[x]], v=k[y] |
| CX-02 | CX-01 com segunda captura g[h[z]] | Falha tardia; nenhum binding parcial exposto como sucesso |
| CX-03 | F[a,b,c,d,e,f,g,h] contra F[$a,$b,$c,$d,$a,$b,$c,$d] | Falha por inconsistência, não só aridade |
| CX-04 | F[p,q,r,s,p,q,r,s] contra padrão de CX-03 | Sucesso com quatro bindings |
| CX-05 | Mul(y,Mul(cos(x),tan(x))) com regra binária Mul(tan($u),cos($u)) | Não casar automaticamente; passe especializado de fatores é separado |
| CX-06 | Preparação explícita de fatores para CX-05 | y*sin(x), com cos(x)!=0 conservado no modo restrito |
| CX-07 | Regra de integração x^n para inteiro n!=-1 | Produzir x^(n+1)/(n+1) apenas no fragmento declarado |
| CX-08 | Mesma regra com n=-1 | Não dividir por zero; regra específica log(abs(x)) |
| CX-09 | Expoente x em x^x tratado como suposta constante | Independent(n,x) falha; regra de potência não aplica |
| CX-10 | Captura de g(x) em g'(x)*H(g(x)) | Composição não exige g'!=0 globalmente; não introduzir exclusões por quociente formal |

As consultas de integração usam tipos próprios do integrador; a notação integral não implica adicionar Apply("integral", ...) ao AST. Se forem introduzidos binders, adicionar testes de substituição sem captura antes de habilitar regras dentro deles.

### I. Ambiente de definições — 10 testes opcionais

Estes testes pertencem à fase de linguagem/sessão e não bloqueiam o núcleo de reescrita. Assume-se um avaliador com operações aritméticas e chamadas explicitamente suportadas.

| ID | Cenário | Resultado esperado |
| --- | --- | --- |
| EV-01 | a=1; b=a+2; a=5; avaliar b | 3: definição imediata |
| EV-02 | a=1; b:=a+2; a=5; avaliar b | 7: definição adiada |
| EV-03 | Clear(a) depois de a=3 | a volta a ser símbolo sem valor |
| EV-04 | Definir f[1] e f[2]; remover só f[1] | f[2] permanece definido |
| EV-05 | Definir f[$u] e um caso f[1] com prioridade explícita maior | Caso específico vence em f[1] |
| EV-06 | Sessão A define x=3; sessão B não define x | Nenhuma contaminação entre sessões |
| EV-07 | Definições adiadas a:=b e b:=a | Ciclo detectado ou limite, sem travar |
| EV-08 | Memoização e alteração de contexto | Invalidar ou separar chave |
| EV-09 | Falha por recursos memoizada | Nova tentativa com orçamento maior continua permitida |
| EV-10 | Clear de símbolo com regras e cache associados | Invalidar dependências conforme contrato documentado |

Total: 100 especificações, das quais 90 pertencem ao núcleo e sua integração e 10 são opcionais para o ambiente de definições.

## 7. Harness sugerido

Pseudocódigo, sem compromisso com assinaturas atuais:

```cpp
expect_ast("TR-04", replace_all(symbol("x"), rules("x->y", "y->z")), symbol("y"));
expect_stop("BG-02", replace_repeated(symbol("x"), rules("x->y", "y->x")), CycleDetected);
expect_builder_calls("CB-05", unknown_guard_rule(), 0);
expect_dispatch_equivalent("DS-02", input, ordered_rules);
expect_domain_preserved("GD-06", input_x_over_x, nonzero_cancel_rule, empty_context);
```

Helpers precisam verificar entrada intacta, resultado estrutural, status, completude da enumeração e condições. Testar builders com contadores e injetar colisões de hash. Não validar tudo chamando o mesmo motor que construiu o resultado.

Aplicar testes de propriedades: identidade com lista vazia; inexistência de metavariáveis residuais; determinismo; equivalência entre dispatch e sequência linear com orçamento suficiente; consistência dos bindings; idempotência apenas após FixedPoint; ausência de mutação da entrada.

## 8. Ordem de implementação

1. Congelar contratos de travessia, prioridade, ownership, posições e status.
2. Pattern tipado e adaptador para match existente; templates e instanciação simultânea.
3. Replace na raiz e ReplaceAll com testes de pais/filhos e sem cascata.
4. Guardas tipados e builders; distinguir desconhecido, recusa e erro.
5. ReplaceRepeated com orçamento, ciclos e commit atômico.
6. ReplaceList e ReplacePart com completude e posições simultâneas.
7. Dispatch e cache contextual, sem mudar prioridade.
8. Regras matemáticas auditadas e integração com simplificação/integrador.
9. Ambiente de definições, somente se o produto exigir linguagem de sessão.

Headers e fontes devem seguir a organização híbrida do projeto, com tipos/declaracões em headers pequenos e implementações em src. O mecanismo estrutural não depende do pipeline de igualdade; o adaptador matemático adiciona domínio, contexto e evidência.

## 9. Critérios de conclusão

- Nenhuma mudança silenciosa no match estrutural ou no replace por nome existentes.
- Ordem e percurso independentes de detalhes de hash e indexação.
- Unknown em uma condição não dispara regra rigorosa.
- Limites e ciclos nunca são apresentados como ponto fixo ou prova matemática.
- Regras de usuário arbitrárias não ganham autoridade de identidade algébrica.
- Os 90 testes do núcleo são implementados nas fases correspondentes; os 10 opcionais só passam a ser exigidos com o ambiente de sessão.
- Suites anteriores continuam passando, com mudanças intencionais documentadas; as etapas de travessia (TR) e `ReplaceRepeated` (RR) já estão implementadas e passam (2026-10-24) e o restante do plano segue prospectivo.
