# SymMath — Algebraic Calculations (implementação completa + meta de cobertura G&R em curso)

O contrato público completo começou como esqueleto e foi trocado, fase a fase, para implementação
real: **Fase 1** núcleo numérico/estrutural (`Integer`/`Rational`, `equivalent()`,
`node_invariants`); **Fase 2** engine de reescrita (casamento real com bindings, `rewrite`
iterativo com limites); **Fase 3** álgebra simbólica (expansão, fatoração sobre Q, camada racional
exata, `simplify` guiado por complexidade/hipóteses); **Fase 4** cálculo (derivação formal,
limites exatos, integração imediata validada por derivação, séries com residual tipado);
**Fase 5** solver/linalg/numeric (Gauss/RREF em Rational, Bareiss sobre Integer arbitrário,
solve simbólico exato, eigen até grau 2, LP simplex Bland; bisseção com cota Rigorous genuína,
Simpson adaptativo, RK4 rastreado e ponto único de pontos notáveis). Tudo sobre a camada canônica
compartilhada (`src/internal/poly_canon`). Depois vieram os lotes pós-missão: identidades
transcendentes (`trig_identities`; `trig_expand`/`trig_reduce`/`trig_to_exp` reais; fábricas
públicas `sinh`…`arctan` aditivas), integrações técnicas (oráculo de cancelamento racional na
camada de confirmação; tabela G&R portada de `docs/reference/integral_tables/` com IDs por assert),
correções de interação entre módulos (F1–F13: `expr_equal` com payload/fn_identity, `part` real
por Index, `head(nulo)`=trap, `truncate` via Taylor real, `substitute` profundo simultâneo) e a
implementação ampliada (integração geral L7–L9: partes LIATE, frações parciais cover-up, divisão
imprópria; Cardano/Ferrari + RootOf tipado; complexos exatos em ℚ(i): `complex_expand`/
`conjugate`/`abs` — ver `docs/TODO.md §CPL`). Está CONCLUÍDA a missão de **cobertura da tabela G&R**: a amostra representativa (89 casos das famílias
elementares; o arquivo versionado `tools/gr_sample.tsv` saiu com a árvore `tools/`, recuperável por
`git show <commit>:tools/gr_sample.tsv`) fecha em **79/89 = 88% resolvida por
técnicas genéricas** (medido pós-INT-01 `2bf3869`; re-medição de confirmação sem flips sobre HEAD
`1fc9e46`). Meta declarada ≥80% ALCANÇADA E EXCEDIDA; residuais classificados em
`docs/TODO.md §COB-04` (elípticas permanentemente fora por Liouville; teto real da amostra 86/89). Continuam stubs honestos apenas os itens listados na tabela abaixo + gaps
documentados (`IntegrateOverRegion`; valor principal de Cauchy; Weierstrass para racionais sen/cos;
elípticas fora do escopo elementar — nunca palpite).

## Dois contratos que guiam o código

**1. Puramente funcional.** Toda operação é uma função sobre valores imutáveis:

- sem estado global (não há registro de símbolos, contadores ou caches implícitos);
- sem parâmetros de saída nem mutação de coleções (`RuleSet::with_rule`,
  `Assumptions::with`/`operator&&` devolvem valores novos);
- chamada repetida produz o mesmo resultado e o argumento nunca é consumido;
- ausência de resultado é representada por `Expression` nula (`is_null()`), não por exceção de fluxo.

**2. Sem strings na semantica.** A AST carrega apenas valores tipados:

| Antes (string) | Agora (tipo) |
| --- | --- |
| nome do símbolo em texto | `Identifier` — token atômico de identidade |
| número em texto (`"1/2"`, `"0.5"`) | torre tipada: `Integer` ⊂ `Rational` (par de inteiros arbitrários) ⊂ complexo (`complex_number(re, im)`) ⊂ aproximado opt-in (`Numeric`) |
| nome de função em texto | `FnKind` — enumerador (`Sin`, `Cos`, `Gamma`, …) |
| `stop_reason_name(...) == "no-rules"` | `StopReason` — enumerador |
| `operation_is_stub("expand")` | `operation_is_stub(Operation::Expand)` — enumerador |
| `Rule.name`, `TransformResult.trace` | `RuleId` + `std::vector<RuleId> applied` |

Texto aparece **somente** no formatador (`core/format.hpp`: `format(Expression)`,
`format(Assumptions)`, `join`) e em diagnósticos (`node_type_name`,
`predicate_kind_name`, `operation_name`, `symmath_version`). Nada do resto do
sistema compara ou interpreta texto — igualdade é estrutural
(`expr_equal`, `operator==`).

## `Simplify` / `FullSimplify` (referências das funções)

| Conceito da referência | SymMath | Estado |
| --- | --- | --- |
| `ComplexityFunction` | `ComplexityFunction = Expression -> long long` + criterios prontos (`node_count_cost`, `leaf_count_cost`, `with_penalty`) | real |
| `TransformationFunctions` | `std::vector<ExprFunction>` em `SimplifyOptions` (vazio ⇒ preset do escopo) | valor real; lista vazia |
| diferença Simplify vs FullSimplify | `TransformationScope {Automatic, Extended}` — mesmo criterio e mesmos limites, só o conjunto de regras muda | enum real |
| `TimeConstraint` | `std::chrono::milliseconds time_budget` nas opções | campo real |
| `$IterationLimit`/custo | `ResourceLimits` dentro de `SimplifyOptions` | real |
| escolha entre formas | `candidate_forms(...)` gera variantes REAIS sobre a camada canônica (coletada, expandida, fatorada, juntas racionais) + `best_candidate(...)` escolhe o menor custo com desempate determinístico | real (Fase 3) |
| `Refine` | `refine(expr, assumptions)` | real parcial (Fase 3 + lote transcendentes: regras condicionais do motor de identidades ligadas sob hipóteses) |

Duas consequências de projeto ficaram explícitas: o criterio de complexidade é um
**valor injetável** (não uma heurística escondida no algoritmo) e a busca deve ser
determinística para preservar o contrato funcional.

## `Part` (referência da função)

O endereço deixou de ser `long long` solto e passou a declarar a espécie de seleção:

| Wolfram | SymMath | Estado |
| --- | --- | --- |
| `Part[expr, n]` | `part(expr, position(n))` — 1-based | real (finding F3: extração por espécie de índice) |
| `Part[expr, -n]` | `part(expr, from_end(n))` | real |
| `Part[expr, All]` | `part(expr, all())` | real |
| `Part[expr, a;;b]` | `part(expr, span(a, b))` — inclusivo; a>b devolve lista vazia (decisão registrada) | real |
| `expr[[2, 3]]` | `part_path(expr, {position(2), position(3)})` | real |
| `First` / `Last` | `first(expr)` / `last(expr)` = `position(1)` / `from_end(1)` | delegam a `part` |

O endereço não conhece o tamanho da expressão: validação pertence a quem extrai,
que devolve `Expression` nula fora de alcance. O enumerador `IndexKind` mantém essa
distinção tipada em vez de codificar sinais em inteiros.

## `Map` (referência da função)

| Wolfram | SymMath | Estado |
| --- | --- | --- |
| `Map[f, expr]` (nível padrão `{1}`) | `map_at_levels(expr, f, first_level())` | real (Fase 2: traversal por níveis) |
| `Map[f, expr, {2}]` / `{Infinity}` | `LevelSpec{depth, include_self}` + fabricas `at_depth`, `every_level`, `including_root` | real |
| `MapThread[f, {l1, l2}]` | `map_thread(ExprMultiFunction, listas)` | stub (ausência explícita) |

A especificação de nível agora mora num único lugar — `engine/traversal.hpp` — e é
compartilhada por `map_at_levels`, `apply_at_levels`, `replace_all`,
`replace_at_levels` e `rewrite`. Antes cada header tinha sua própria noção de
"onde aplicar", que viraria dívida quando o Algebra Engine entrasse.

## `Apply` (referência da função)

A página de referência fixa a diferença entre `Map` e `Apply`, que a API agora
reflete:

| Wolfram | SymMath | Estado |
| --- | --- | --- |
| `Map[f, expr]`  — cada elemento | `map_terms(expr, f)` | real (Fase 2 / finding F13) |
| `Apply[f, expr]` / `f @@ expr` — aos **argumentos** do nó | `apply_to_args(f, expr)` → nó `Apply` com `f` na cabeça e os operandos do alvo | real (construção) |
| `Apply[f, expr, {2}]` | `apply_at_levels(f, expr, LevelSpec{depth, include_self})` | real (Fase 2) |
| `Apply[f, expr, 0]` — troca o cabeçalho | `rebuild(NodeType::Mul, args)` | real (construção) |

Isso expõe uma limitação honesta do modelo atual: como o cabeçalho é o enumerador
`NodeType`, "trocar o head" só serve para operadores estruturais (`Add` → `Mul`).
Heads de usuário (`Plus`, `Plus[x_] := ...`) dependem da decisão sobre
`RewriteTable` por símbolo + beta-redução.

## Operações funcionais (*Functional Operations*)

| Ideia do Wolfram | SymMath (estágio atual) |
| --- | --- |
| listas / resultados múltiplos | nó `List` real: `list({a, b, c})`, `is_list`, `expression_head == NodeType::List` |
| `Map[f, expr]` | `map_terms(expr, f)` com `ExprFunction` — real (Fase 2) |
| `Nest`, `NestList`, `NestWhile` | `nest`, `nest_list`, `nest_while` — reais (Fase 2) |
| `Fold` | `fold_left(initial, elements, ExprBinary)` — real (Fase 2) |
| composição (`@*`, `Compose`) | `compose(expr, {f1, f2})` e **`compose_functions(outer, inner)`** que devolve uma função-valor | ambos reais (Fase 2 / F13) |
| `Select` / `Cases` por predicado | `select_subexpressions(expr, ExpressionPredicate)` — real (Fase 2) |
| curry / partial application | `apply_function`; aguarda a decisão sobre beta-redução |

`ExpressionPredicate` e `ExprBinary` são tipos tipados (`std::function` sobre
`Expression`): nenhuma operação recebe nome de função como texto.

## Avaliação de expressões (*Evaluation of Expressions*)

| Ideia do Wolfram | SymMath (estágio atual) |
| --- | --- |
| `Head[e]` (`Plus`, `Times`, `Integer`) | `expression_head(e)` → enumerador `NodeType`; sem simbolo textual |
| atributos (`HoldAll`, `Orderless`, `Flat`, `OneIdentity`, `NumericFunction`, …) | `Attribute` + `SymbolAttributes` imutável (`with`, `without`, `has`) |
| segurar argumentos / `Unevaluated` | nó `Hold` com modo tipado: `hold(HoldKind::All, {...})`, `hold_kind_of`, `is_held` |
| `$RecursionLimit` / `$IterationLimit` | `ResourceLimits {recursion_depth, iterations, max_nodes}` + `LimitExceeded` |
| `$Pre` / `$Post` (ganchos globais) | **não portado de propósito**: em API funcional viram hooks explícitos num `Context` passado às funções (decisão aberta) |

Ganchos globais são estado mutável oculto e inverteriam o contrato de pureza; o
equivalente aqui é um valor de configuração explicito.

## Regras e definições (*Transformation Rules and Definitions*)

| Ideia do Wolfram | SymMath (estágio atual) |
| --- | --- |
| `lhs -> rhs` (imediato) | `rule_immediate(id, padrao, valor)` — lado direito pronto na construção |
| `lhs :> rhs` (atrasado) | `rule_delayed(id, padrao, builder)` — `builder(MatchResult)` roda a cada casamento |
| down/own-values por símbolo | `RewriteTable::with_rule(simbolo, regra)` — tabela **imutável**, cópia nova a cada acréscimo |
| inspeção de definições | `table.rules_for(simbolo)` devolve copia ordenada |
| ordem/estratégia de aplicação | `EvaluationStrategy {Sequential, LeftmostOutermost, LeftmostInnermost}` + `RewriteOptions` |
| reescrita (`expr //. regra`) | `rewrite(expr, table, options)` → `RewriteOutcome {expression, applied, iterations}` — **real (Fase 2)**: iterate até estabilizar ou esgotar limites (`MaxIterations`/`NodeLimit`/ciclo reportam `FailureKind::ResourceLimit`) |
| regras de transformação genéricas | `transform(expr, RuleSet, TransformOptions)` (motor de baixo nível) |

Note a separação de nomes: `evaluate` continua reservado à avaliação **numérica**
(módulo Numeric futuro), enquanto `rewrite` é a reescrita **simbólica** dirigida por
padrões. No Wolfram as duas coisas se misturam; aqui ficam rotuladas.

## Composição de cálculos (*Building Up Calculations*)

As ideias desse tutorial entraram como termos de primeira classe, mantendo o contrato
funcional:

| Ideia do Wolfram | SymMath (estágio atual) |
| --- | --- |
| função é valor (`Function`, `#1^2&`) | `lambda({x}, corpo)` → nó `Lambda`; igualdade estrutural vale como igualdade de funções |
| aplicação (`f[a, b]`) | `apply_function(f, {a, b})` → nó `Apply`; **beta-reduction ainda não existe** |
| substituição em profundidade (`expr /. x -> 7`) | `substitute(expr, {Replacement{x, 7}})` — real (finding F8): substituição profunda SIMULTÂNEA (sem corrente x→y,y→z), preserva payloads do nó, não consome a origem |
| mapear sobre a AST (`Map`) | `map_terms(expr, f)` com `ExprFunction = Expression(Expression)` — real (Fase 2) |
| calcular por etapas encadeadas (`Nest`, `ComposeList`) | `compose(expr, {f1, f2, f3})` — real (Fase 2) |
| iterar até estabilizar (`FixedPoint`) | `fixed_point(expr, f)` — real (Fase 2); `transform(expr, rules, options)` declara ausência estruturada até o motor de baixo nível madurar |

Toda função recebida é `Expression -> Expression`: sem contexto mutável e sem argumento
de saída, o que permite trocar os stubs pelo Algebra Engine sem alterar chamadas.

## O que já funciona / o que é stub

| Funciona | É stub (no-op) |
| --- | --- |
| construção da AST (`symbol`, `rational`, operadores `+ - * / ^`); **Fase 3**: expansão distributiva real `expand`/`expand_all` | — |
| padrões como valor; **Fase 2**: casamento real `match`/`match_with_bindings` (qualificadores `any`, `of_type`, `variable`, `conditional`, `alternative`, `optional`, `sequence_any`, `satisfying`; bindings em ordem de captura; `MatchResult::made_from`) | `map_thread` devolve ausência explícita enquanto aguarda alinhamento posicional |
| definições por símbolo: `RewriteTable` imutável + **Fase 2**: `rewrite(...)` iterativo real com estratégia/limites de recursos; `replace_all`/`replace_part`/`replace_at_levels`/`apply_at_levels` reais com traversal por níveis (ponto fixo ou tetos) | `transform(expr, RuleSet, ...)` declara `FailureKind` estruturado até o motor de baixo nível madurar |
| termos de função (`lambda`, `apply_function`), sem beta-reduction; **Fase 3**: fatoração real sobre Q — `factor`/`factor_terms`/`factor_list`/`factor_complete` (conteúdo + trinômio + diferença de quadrados); **lote transcendentes**: motor de identidades `trig_identities` interno (`tan≡sin/cos`, reduções, valores especiais) consumido por `equivalent()`/`simplify` | `function_expand`, `power_expand` seguem fiéis à identidade |
| listas na AST (`List`), atributos e retenção; traversal completo (`map_terms`, `map_at_levels`, `nest*`, `fold_left`, `select_subexpressions`, `compose_functions`) — real desde Fase 2 (finding F13) | — |
| igualdade estrutural e `count_nodes`; **Fase 1**: `equivalent()` (diferença canônica polinomial + fallback transcendental), `node_invariants` por NodeType, números `Integer`/`Rational`/`Numeric` exatos; **Fase 3**: `simplify` guiado por `ComplexityFunction` + hipóteses (ex.: `x/x==1` só sob `Nonzero(x)`), `full_simplify` real sobre o mesmo motor; equivalência-com-domínio aditiva `rational_equivalent` (cancelamento racional provado publicamente sem tocar os adversariais D01/D04) | — |
| hipoteses imutáveis (`positive(x)`, `real(z)`, conjunção `&&`); **Fase 3**: camada racional exata real — `together`, `apart`, `cancel`/`cancel_with_domain`, `domain_restrictions` | `refine` segue honesto sem hipótese declarada |
| formatador dump-prefixado (`add(x,mul(2,y))`, `pow(x,3)`, `sin(x)`); **Fase 3**: `collect`, `coefficient*`, `monomial_list`, `degree`, `polynomial_*` exatos sobre Q | — |
| diagnóstico tipado (`Operation`, `StopReason`); **Fase 4**: `differentiate` real (regras formais: produto/cadeia/potências/trig/exp/log, ausência honesta fora delas), `limit` por avaliação exata + análise racional (status distingue "não existe"/"tem cotas"/"não sei"), integração real validada por derivação (`integrate` com `ConstantPolicy`) e, no lote ampliado, **integração geral L7–L9**: partes por LIATE determinístico, frações parciais cover-up (lineares + uma quadrática com √(4AC−B²) racional), divisão imprópria automática — tudo confirmado pelo oráculo oficial, com condições `nonzero(x−ri)` publicáveis via Assumptions (canal F4 parcial); `trig_expand`/`trig_reduce`/`trig_to_exp` reais; séries `series`/Taylor-Maclaurin com residual `O(x^n)` tipado; **Fase 5**: linalg exato — Gauss/RREF e `linear_solve` em Rational com prova por posto, `inverse` com singularidade provada, `determinant` Bareiss sobre Integer arbitrário, LU, charpoly/eigensystem até grau 2, LP simplex (Bland) com Infeasible/Unbounded provados; **lote complexos**: aritmética fechada em ℚ(i) — `complex_expand`/`complex_conjugate`/`complex_abs` exatos sem aproximação (D29) | `IntegrateOverRegion` é gap declarado de API; valor principal de Cauchy documentado |
| **Fase 5**: solver simbólico `solve` exato (fatoração racional + deflação Ruffini, sistemas lineares racionais, `SolutionSet`+`Replacement`); no lote ampliado, **Cardano/Ferrari** para cúbicas/quárticas (casus irreducibilis trigonométrico) e **RootOf tipado** k=0..deg−1 para graus maiores (raízes racionais absorvidas — x⁵−1 completa); cross-validação numérico↔simbólico ≤1e-10 nos testes dourados; eigen≥3 via charpoly+Cardano; ODE vetorial acoplada RK4. Eixo numérico honesto — `n_value`, raízes por bisseção com Bolzano e cota `Approximation::Rigorous` genuína (Estimated jamais promove por construção — F10 ratificada), deflation de raízes múltiplas via gcd(f,f′) com completude Σmultiplicidades==grau, sistemas diagonais (Newton racional) e desacoplados (cartesiano, teto ResourceLimit), Simpson adaptativo, somas finitas exatas, RK4 rastreado; ponto único de pontos notáveis (`num_detail::fn_notable_value`); conversor `approximation_of(BoundedValue)` (F10 ratificada; alias legado `to_approximation` removido) | Sturm/isolamento de raízes, otimização global com constraints, ordem>1 automática de ODE, substituição de Weierstrass (INT-05), composição geral trig/k=nπ/L pleno (GM/Bloco-5), Hermite/Risch LONG |
|  | `numerator`, `denominator` (extração real de fração = gap F3b), `map_thread`, `IntegrateOverRegion` (gap D03: API ou remover do enum), canal pleno de condições F4 a jusante |

Contrato dos stubs restantes: **identidade**. `f(e) == e` para toda operação algébrica não
implementada; as que retornam escalar/lista devolvem `Expression()` nulo ou contêiner vazio.
A missão de implementação está CONCLUÍDA e os lotes pós-missão foram revisados e pusheados:
todos os algoritmos declarados em `declared_operations()` são reais ou têm gap documentado; nenhuma
operação pública ficou sem verificação assertiva. Fontes das tabelas douradas: G&R (Jeffrey,
`docs/reference/integral_tables/`) + `algebra_old` (TSV/validações). Estado dos gates por módulo:
`docs/TODO.md §COB`.

## Estrutura

```
include/symmath/
├── core/       expression nodes symbol identifier integer rational_value numeric_value
│               attributes constants assumptions format index complexity equivalence head
│               failure trap node_invariants identifier_generator api
├── algebra/    expand factor simplify rational polynomial trigonometric complex structural
├── calculus/   differentiate integrate limit series
├── linalg/     matrix solve eigen linear_programming
├── numeric/    value roots integrate sum ode optimize
├── solver/     solve numeric
├── engine/     patterns rules definitions composition traversal limits status
└── symmath.hpp         (umbrela)
src/{core,algebra,engine,calculus,linalg,numeric,solver}/*.cpp — implementações reais
src/internal/            text (formatação única) · poly_canon (canonical-kernel) ·
                         trig_identities · walk · node_build · term_apply
tests/ — layout achatado, UM padrão (ver tests/CONVENTIONS.md §7): suítes `<familia>_<tema>_test.cpp`,
         entry-points `runner_*.cpp`; TRÊS binários consolidados (registro automático de suítes + filtro argv no ctest):
         symmath_contract_tests (api_shape/usage/physics + core_*), symmath_math_tests (demais
         families: algebra/engine/calculus/solver/adversarial/linalg/cross_domain) e
         symmath_net_regression (regressão + corpus tabelado tests/net_corpus.hpp — fonte
         canônica dos 158 casos da rede; sem JSONL em runtime). Goldens citam fontes por assert:
         G&R, spec dos 200 testes, algebra_old. Regras de nomenclatura/metodologia/usos das APIs:
         tests/CONVENTIONS.md (fonte única: R1–R6 nomenclatura, M1–M5 metodologia, A1–A5 APIs).
examples/demo_solve_verify.cpp, demo_integral_quadrature.cpp, demo_limit_two_routes.cpp —
         demos de uso real self-verificando (rc) registrados no ctest como demo_*.
docs/API.md                        — referencia completa (§1–§10 + apêndices A–E gerados)
docs/TODO.md                       — fonte ÚNICA de pendências: bugs §BUG, features §FEAT,
                           decisões §DEC, lacunas de cobertura §COB, follow-ups de medição §MED
                           (fundiu conformidade/roadmap/residuais/complexos/relatórios de missão;
                           procedência e recuperação no git em §PROC)
docs/reference/integral_tables/    — tabela Gradshteyn & Ryzhik transcrita (fonte dourada)

```

> **Ferramental removido (decisão do dono):** a árvore `tools/` inteira foi apagada — não há Python no
> projeto e a ferramenta de build é somente CMake. Saíram com ela os portões `module_budget` (≤200 KiB
> compilados por módulo), `function_length` (corpo ≤30 linhas), `api_coverage`/`mark_api`/`text_boundary`/
> `regen_api_inventory`/`gen_api_surface`, o watchdog anti-travamento e as medições `embedded_size`. As
> disciplinas continuam valendo como CONVENÇÃO verificada à mão e reportada (ver `tests/CONVENTIONS.md`);
> nenhum ctest alvo corresponder a elas existe mais. Registros históricos em `docs/audit/**` também foram
> removidos; recupere por `git show <commit>:<caminho>`.

O padrão é **exception-free**: entrada inválida vira trap (`abort` ou gancho `SYMMATH_TRAP`). Exceções
existem apenas com `-DSYMMATH_ALLOW_EXCEPTIONS=ON`, para diagnóstico em host. Outras opções:
`SYMMATH_EMBEDDED_FLAGS` (gc-sections, ~40% menos binário). Duas opções morreram com a remoção da árvore
`tools/`: `SYMMATH_STRICT_CHECKS` (clang-tidy no ctest) e `SYMMATH_SANITIZED_WSL` (ASan/UBSan/LSan); análise
estática e sanitizers continuam possíveis compilando diretamente, fora do ctest.

## Build

```sh
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build -j$(nproc)
./build/symmath_api_tour.exe  # tour executavel da superficie publica (imprime saidas reais)
cd build && ctest             # roda os testes de viabilidade
```

Builds de DEV/testes mais rápidos (medido: suíte 67 s → ~37 s; ver `docs/build_performance.md`):
acrescente `-DSYMMATH_DEV_OPT=ON -DSYMMATH_CCACHE=ON` e use `-j$(nproc)` também no ctest.

### Camadas de teste (regra operacional — `docs/mission_rules.md` §6)

O portão do dia a dia NÃO é "suíte inteira". Medido em 2026-12-15 (31 alvos): 265 s somados,
71 s de wall com `-j20`, dos quais `math_solver` (69 s) + `math_algebra` (65 s) = metade.

| Camada | Comando | Quem |
|---|---|---|
| Rápida (por edição) | `ctest --test-dir <build> -j4 -R "contract_core\|<familia>"` | executor |
| Módulo+dependentes | `ctest --test-dir <build> -j4 -R "<familia>\|<vizinhos>"` | executor |
| Completa (integração) | `ctest --test-dir <build> -jN` sem filtro | orquestrador, estado mesclado, perfil real |
| Noturna | HY-03 + sanitizers + cache frio eventual | periódica na principal |

Regras derivadas: build-dir PERSISTENTE reutilizado (nunca clean build; nunca apagar o build-dir —
reportar se parecer errado); reconfigurar o CMake só quando `CMakeLists.txt` mudou (o manifesto `tools/modules.manifest` saiu com a
árvore `tools/`); como editar um cabeçalho público recompila tudo (19–22 s medido;
7 s com ccache quente), **agrupe mudanças de cabeçalho em lote** e rode o regen HY-07 uma vez.

### Perfil embarcado (ESP32, ~1 MiB de flash)

```sh
cmake -S . -B build-embed -DSYMMATH_NO_EXCEPTIONS=ON -DSYMMATH_NO_IO=ON \
        -DSYMMATH_EMBEDDED_FLAGS=ON -DSYMMATH_EMBEDDED_PROFILE=ON -DCMAKE_BUILD_TYPE=MinSizeRel
cmake --build build-embed -j6
# Medição de flash: feito à mão desde a remoção de tools/ — strip --strip-all + size/nm sobre o alvo
# stripped e os objetos do perfil; declare artefato, alvo, toolchain e flags na medida registrada.
```

O que cada opção compra, medido nesta máquina APÓS a implementação completa (re-medido em
dez/2026 sobre o estado pusheado; a coluna útil é a **stripped**: tabela de símbolo em COFF ocupa
mais que o código e não vai para flash):

| Métrica | Valor atual |
| --- | --- |
| código da lib (soma dos objetos, pre-link) | ~520 KB / 142 objetos |
| `.text` vinculado no binário (`symmath_demo`, legado — alvo fundido em `symmath_api_tour`) | ~197 KB (COMDAT funde repetidos) |
| `embedded_min.stripped.exe` (consumidor mínimo) | **43,0 KiB** |
| `symmath_demo.stripped.exe` (legado: exemplo fundido em `symmath_api_tour`; NÃO exercita a superfície nova) | 219,5 KiB |
| consumidor COMPLETO medido (integração simbólica ∫ln(x²−a²) + n_integrate + solve + Cardano + derivada/limite/série + linalg + complexos) | **339,0 KiB** stripped |

O dado que importa para o ESP32: o consumidor mínimo continua em ~43 KiB MESMO com a biblioteca
inteira implementada — `--gc-sections` + seções por função linkam apenas o que o programa usa.
Quem exercita TODA a superfície paga ~339 KiB (~33% do flash de 1 MiB); cada subsistema isolado
custa menos — orce pela composição que seu firmware realmente chama.

Três decisões apareceram aqui, e nenhuma é gosto:

* **`SYMMATH_NO_IO`** remove as sobrecargas `operator<<` dos headers: nenhum TU pode puxar iostream por
  engano, e a saída passa a ser `format_into(expr, buffer, capacidade)`.
* **Perfil de compilador** (`SYMMATH_EMBEDDED_PROFILE`): `-fno-threadsafe-statics`, `-fno-ident`, sem
  tabelas de desempilhamento. Sozinho derrubou o `symmath_demo` de 332 KB para 198 KB de arquivo.
* **Publicação de dígitos decimais** (`docs/size_ledger.md §13`, PROFILE POLICY): `%.*f` puxa `__gdtoa` e a
  família `__pformat_emit_*`, que sozinhos pesavam ~25 KB no binário final — mais que metade da biblioteca.
  O formatador escreve os dígitos por aritmética inteira (`src/internal/text.cpp`) e a reserva com snprintf
  foi REMOVIDA: dígitos decimais para apresentação são responsabilidade do FRONTEND. Fora do alcance da
  aritmética inteira a biblioteca publica AUSÊNCIA honesta (rótulo nomeado no dump, string vazia em
  `Numeric::to_string`), nunca um valor falso — e esse comportamento é IDÊNTICO em todos os perfis.

Toda formatação vive num único lugar — `src/internal/text.cpp` — e o teste `text_boundary` falha se
alguém voltar a abrir um stream ou chamar snprintf fora dali.

Onde o tamanho continua morando: os ~43 KB do programa mínimo são o próprio caminho enlazado
(construção de nós, formatação via `text.cpp`, shared_ptr/function/string do subset usado); os
vetores seguintes de qualquer crescimento são dependências, não nós da AST:
`shared_ptr` (blocos de controle instanciados para `Node`), `std::function` (regras/transformações) e
`basic_string`. Reduzir isso exige trocar ponteiros compartilhados por arena/ponteiro intrusivo e
callbacks por ponteiro de função + contexto — decisão de design, não flag de compilador. A política
contratual atual é o teto ABSOLUTO de 200 KiB compilados POR MÓDULO (medido à mão; o script que media
saiu com `tools/`).

## Política de tamanho (decisão registrada)

The budget is ABSOLUTE per module: none of the 23 logical modules may exceed **200 KiB of compiled code**
measured on the objects of the embedded profile. The old global flash ceiling (64 KiB) was removed from
ctest long ago and the current minimal consumer occupies ~44.6 KB stripped. **[Owner decision]** the
scripts that enforced this (`module_budget.sh`, `function_length.py` with its ratchet baseline,
`watchdog_scan.sh`) were deleted together with `tools/`, so both disciplines are now verified BY HAND and
reported per change instead of being gated by ctest.

## Próximo passo

A fila de implementação está zerada para trabalho autônomo; o que resta são decisões humanas e a
execução delas. Painel atual (espelho canônico em `docs/TODO.md` §GAP-DEC):

1. **SZ-P4 — teto de profundidade da AST (N\*=202)**: escolher (a) reduzir casos profundos,
   (b) aumentar stack FreeRTOS ou (c) iterativizar a destruição (~6,5–13 KB de pilha no perfil
   contratual; detalhe no ledger §8).
2. **P-SAMPLER-RATIONALS**: dominador bignum da refinação de intervalos (98,4% das allocs/op) —
   decisão de design (i) profundidade racional limitada ou (ii) memoização de conversões.
3. **COR-01b/COR-01c**: separação symbol↔function no RewriteTable e canal head() para funções de
   usuário — aguardam decisão/coordenação de superfície pública.
4. **Solver Engine — GM/Bloco-5** (+SLD-06): composição entre famílias; F3 (exp/log) e F4/F5
   (EDO/GM) ADIADOS por decisão vinculante (`docs/solver_engine_report_fecho.md` §5).
5. **Onda assintótica Ex3.1.4 c/e** (CPL-09): 1^∞ e dominância exp×potência exigem motor
   assintótico novo — gap formal declarado.
6. **SZ-P1/SZ-P3**: LTO Fase 2 (aguarda hardware físico do usuário) e design heap/pilha dedicado.

Decisões DEC-01..11 e o pacote D1–D7 estão TODAS tomadas e landeadas — registro vinculante em
`docs/TODO.md §DEC`. (O inventário documental `docs/audit/docs_inventario.md` foi removido junto com
`docs/audit/**`; histórico recuperável em `git show <commit>:docs/audit/docs_inventario.md`.)
