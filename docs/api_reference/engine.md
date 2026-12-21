# engine/ — padrões, definições, motor de regras, composição funcional, níveis, limites, status

Fontes: `engine/{patterns,definitions,rules,composition,traversal,limits,status}.hpp`.
Tudo aqui é API puramente funcional sem strings na semântica: casamento por Pattern (valor), regras
com identidade inteira (`RuleId = unsigned`), auditoria por ids — nunca texto.

## traversal (`engine/traversal.hpp`) — LevelSpec compartilhado

`LevelSpec{depth (-1 = todos os níveis, Infinity da Wolfram), include_self}`; fábricas legíveis:
`every_level()`, `including_root()` (nível 0 incluído), `at_depth(n)` (n==0 ⇒ include_self=true),
`first_level()` (padrão de Map). `level_spec_equal(l,r)`: igualdade estrutural determinística.
Um ÚNICO valor de nível é usado por Map/Apply/replace_all/transform/rewrite.

## limits (`engine/limits.hpp`) — orçamentos centralizados

- `ResourceLimits{recursion_depth=256, iterations=32, max_nodes=1024, time_budget=0ms(sem limite),
  memory_budget_bytes=0(sem teto)}`: traduz $RecursionLimit/$IterationLimit + orçamento em BYTES (D25:
  sizeof(Node) medido ~192B torna contar nós insuficiente no embarcado).
- `exceeds(nodes)`, `exceeds_memory(bytes)` (0 = desligado); checagem única com motivo estruturado.
- `LimitExceeded {None, RecursionDepth, Iterations, NodeBudget, MemoryBudget}` (+ name → "node-budget");
  `default_limits()` (saída real do tour: max_nodes=1024).

## patterns (`engine/patterns.hpp`) — Pattern/MatchResult/RewriteRule reais

Padrões são VALORES imutáveis (fábricas puras C1):

| Fábrica | Análogo Wolfram | Nota |
|---|---|---|
| `any()` | `_` | casa qualquer nó |
| `of_type(t)` | `_Add`, `_Rational` | só NodeType indicado |
| `variable(name)` | `x_` | captura subárvore sob o nome |
| `conditional(inner, NamedPredicate{id,test})` | `x_ /; teste(x)` | identidade dá comparação estrutural |
| `alternative({p1,p2,…})` | `p1 \| p2` | primeira alternativa que casa vence |
| `optional(inner, fallback)` | `p__:fallback` | ausência usa fallback como valor do binding |
| `sequence_any()` | `___` | zero-ou-mais dentro de listas de args |
| `satisfying(NamedPredicate)` | `?Positive` | predicado solto com IDENTIDADE explícita (D9); não há variante anônima (anônima = `NamedPredicate{{},test}` e nunca iguala outro padrão) |
| `headed(head, {args…})` | `f[x_, y_]` | identidade da cabeça + args (distinto de `of_type`+parts, que ignora a cabeça) |
| `literal(value)` | `a`, `0` | expressão concreta, só igualdade estrutural (análogo de literal; `Verbatim` sem correspondente) |
| `named(name, inner)` | `x : pattern` | liga o todo o candidato; repetições exigem igualdade |
| `except(exc)` / `except(exc, inner)` | `Except[c]` / `Except[c, patt]` | casa quem não case com a exceção (e case com o inner) |
| `sequence_one_or_more` / `sequence_zero_or_more` | `x__` / `x___` | 1+ / 0+ elementos; binding vira nó `List` (não `Sequence`) |
| `repeated(element, min, max)` | `p..` / `p...` / `Repeated[p, {min, max}]` | repete o padrão; `longest` escolhe ordem Longest/Shortest |

Réplica medido-a-medida do tutorial Wolfram *Patterns* (oráculo 12.3):
`docs/patterns_wolfram_replica.md`; pins em `tests/engine_patterns_test.cpp`.

- `pattern_equal(l,r)`: estrutural, IGNORA predicados (preserva reflexividade).
- `pattern_equality(l,r)` → `{Equal, Different, Indeterminate}`: predicado sem identidade torna a
  comparação INDETERMINADA (não "diferente") — chave de cache/dedup. Saída real: `pattern_equality(any(),any())` = equal.
- `MatchResult{matched, bindings}`: `unmatched()`, `made_from(bindings)` (ordem de captura),
  `has(name)`, `bound(name)`, `bindings()` imutável; `format(MatchResult)` → dump das ligações
  (`"{a->sin(x)}"`). Padrões sem capturáveis casam com lista vazia.
- `match(e,p)` → bool (não-case é false normal, sem exceção); `match_with_bindings(e,p)`;
  `match_q(e,p)` (legibilidade para padrões com predicado). Saídas reais: `match_with_bindings(sin(x),
  variable(a))` case com `{a->sin(x)}`; `match_q(x, satisfying(?eh_x))`=true.
- Reescritas: `replace_all(e, {rules…})` (analógico `/.`, traversal real com níveis; ocorrências não
  casadas permanecem); `replace_part(e, Index, replacement)` — substituição ÚNICA posicional endereçada
  por Index tipado (`position(1)`==raiz PRÉ-ORDER; all()/span() são inválidos aqui — recusa nomeada);
  `apply_at_levels(term, e, levels)` (análogo parcial de `Apply[f,expr,{n}]`; depth==0 troca o cabeçalho;
  EM CADEIAS o nível NÃO alcança descendentes de nó já trocado — early-return documentado, pode diferir
  do Apply[{k}] wolframiano, golden ANCESTRAL-BLOCK); `replace_at_levels(e, {rules}, levels)`.
- `RewriteRule{id, left: Pattern, right: function(MatchResult)→Expression, delayed}`: o lado direito
  é função pura sobre as ligações — x_→x² escreve-se lendo a ligação, jamais interpretando strings.

## definitions (`engine/definitions.hpp`) — RewriteTable e rewrite dirigida

- `rule_immediate(id, pattern, replacement)` (`lhs -> rhs`, valor pronto) e
  `rule_delayed(id, pattern, builder)` (`lhs :> rhs`, constrói a cada par ligado).
- `EvaluationStrategy {Sequential, LeftmostOutermost, LeftmostInnermost}` (+ name → "leftmost-innermost").
- `RewriteTable` (valor imutável): `with_rule(subject, rule)` devolve tabela nova; `rules_for(subject)`
  em ordem de tentativa; despacho consultável por head(). Contrato COR-01/F2b pinado por testes:
  1) ORIGEN-SENSÍVEL — regra sob token User NUNCA é consultada por símbolo Generated de mesmo texto (e vice-versa);
  2) namespace único por design estilo Wolfram — symbol f e função custom f(x) compartilham a entrada
  'f'; a barreira prática é a ARIDADE estrita dos patterns;
  3) funções nativas do catálogo NUNCA despacham definições (fn_identity vazio não tem subject;
   colisões recusadas na fábrica custom_function).
- `RewriteOptions{strategy=Sequential, max_iterations=32, max_nodes=1024, stop_on_first_match=false}`.
- `rewrite(e, table[, options[, levels]])` → `RewriteOutcome{expression, applied: vector<RuleId>,
  iterations, stabilized, failure}` — trilha AUDITÁVEL por RuleId (nunca texto); Precedência D14 sob
  falha. Estabiliza quando nada mais aplica OU esgota tetos (ResourceLimit reportado estruturado —
  limite estourado NÃO trava: audita o teto e declara failed=sim).

## rules (`engine/rules.hpp`) — RuleSet/motor de transformações directed

- `Rule{id, apply: (Expression, TransformContext{assumptions, iteration, nodes}) → RuleResult}`;
  `RuleResult::not_applicable()/produced(value)` — "não aplicada" ≠ "aplicada com resultado idêntico".
- `RuleSet` imutável: `with_rule`, union via `union_of(a,b)` / `operator|`, `transformation_rules({...})`.
- Presets sonoros por domínio (cada um devolve RuleSet pronto): `algebraic_rules()`,
  `polynomial_rules()`, `rational_rules()`, `trigonometric_rules()`, `complex_rules()`,
  `special_function_rules()`. kMulZero/kReciprocalCancel/kPowZero CONSULTAM o canal de hipóteses:
  bases simbólicas não-comprovadamente não-nulas são RECUSADAS sem ele (ausência preferível a palpite);
  literais ≠0 dispensam declaração [DEC-13].
- `StopReason {FixedPoint, MaxIterations, NodeLimit, RecursionLimit, CycleDetected, TimeBudget, NoRules}`
  (+ name): diagnóstico do fluxo, nunca semântica — FixedPoint é sucesso; ler antes `failed()`.
- `TransformResult{expression, iterations, nodes, stop_reason, failure, applied[]}`;
  `converged()` = sem falha ∧ FixedPoint.
- `transform(e, rules[, options[, assumptions]])`: variantes com limites e hypotheses ligadas ao
  TransformContext. Saída real: transform de expand((x+1)³) com polynomial_rules → stop=fixed-point
  converged iters=1; `algebraic_rules() | polynomial_rules()` tamanho 5.

## composition (`engine/composition.hpp`) — operações funcionais reais (F13)

Functors: `ExprFunction` (E→E puro), `ExpressionPredicate`, `ExprBinary` (fold), `ExprMultiFunction`
(MapThread). Nada muta argumentos nem usa estado global.

| Função | Semântica | Ausência/canal nomeado |
|---|---|---|
| `apply_term(lambda term)` → ExprFunction | beta-redução LOCAL do corpo aos args capturados | acima do teto interno de rodadas beta ⇒ nulo; forma residual+motivo em `apply_term_report` (SHC-205: mantém última forma observável + ResourceLimit nomeado) |
| `map_terms(e, f)` | aplica nos termos da AST (traversal por níveis reais) | ausência propaga (sem substituto inventado) |
| `map_at_levels(e, f, LevelSpec)` | Map[... levelspec] | — |
| `compose(e, {steps…})` | encadeia à esquerda: compose(e,{f1,f2,f3}) == f3(f2(f1(e))) | `compose_report` nomeia: `"compose_empty_step_list"`, `"compose_null_functor"`, `"compose_step_returns_absence"` |
| `compose_functions(outer, inner)` | composição de FUNÇÕES como valor; NÃO avalia — devolve cadeia de applies (ordem visível) | saída real: `apply(lambda(q,pow(q,2)),apply(lambda(q,pow(q,2)),2))` |
| `nest(e, times, f)` | aplica `times` vezes, só o resultado final (times==0 ⇒ identidade) | contagem negativa é inválida na face pura (trap histórico) |
| `nest_list(e, times, f)` → vetor | todas as etapas EM ORDEM | `nest_list_report`(+history&): `"nest_list_negative_times"`, teto (`"nest_list_iteration_ceiling_exceeded"` recusado ANTES de avaliar), `"nest_list_null_functor"`, `"nest_list_functor_returns_absence"`; times==0 permanece {e} sucesso |
| `nest_while(e, keep_going, f)` | itera enquanto o predicado se mantém | parada depende do predicado; `nest_while_report` nomeia (incluindo `"nest_while_predicate_holds_at_iteration_limit"`) |
| `fold_left(init, elems, op)` | acumula na ordem literal | `fold_left_report` nomeia cada causa (lista VAZIA = sucesso legítimo classe-L, 0 aplicações) |
| `fixed_point(e, f)` | itera até estabilizar ou esgotar tetos | `fixed_point_report` carrega converged/failure/reason; motivos medidos: `"fixed_point_iteration_ceiling_exceeded"` (resource-limit, steps=32), `"fixed_point_functor_returns_absence"` (invalid-argument), `"fixed_point_structural_cycle"` (ciclo estrutural publica a parada com failure=None — registrado COMO O CÓDIGO FAZ) |
| `select_subexpressions(e, predicate)` / `(e, Pattern)` | filtra nós pre-order (nó corrente ANTES dos filhos), cópia imutável; zero correspondências = vetor vazio (nunca erro) | entrada nula é recusa: `try_select_subexpressions(...&, report)` nomeia `"select_null_expression"` (literal REUSADO pelas duas faces — Pattern não tem estado nulo, DEC-FUT-03) |
| `map_thread(f, {listas…})` | MapThread: zip por posições correspondentes (listas desiguais tratadas por aligned_lengths) | aridades diferentes ⇒ `<null>` (ausência declarada antes de fan-out real); `try_map_thread(..., results&, report)` nomeia `"map_thread_operand_not_a_list"` / `"map_thread_lists_length_mismatch"` |
| `CompositionOutcome{expression, converged, steps_used, failure, reason}` | canal unificado das rotas iterativas | `failed() = !converged \|\| is_failure` — ausência JAMAIS se disfarça de sucesso (≠ FrontierReport, onde classe-L fica em None) |

Saídas reais (tour): `nest(1,3,+1)` = `add(add(add(1,1),1),1)`; fold_left `0+[1,2,3]` =
`add(add(add(0,1),2),3)`; nest_while para em não-racional (parada honesta, não loop); map_terms multiplica
termo a termo; select/níveis coerentes; replace_at_levels `add(x,y)` → `add(7,7)`; pegadinha WL pinada:
`select_subexpressions(sin(x)², satisfying(?eh_sen))` devolve `{sin(x)}` — a raiz não case (cabeca Power),
a subexpressão interna sim.

## status (`engine/status.hpp`) — diagnóstico do build

- `Operation`: enumerador FECHADO de ~95 operações públicas declared (expansão..transform), sem strings.
- `symmath_version()` → `"0.4.0"`; `is_debug_stub_build()` → false no build atual.
- `declared_operations()` → vetor completo; `operation_name(op)`; `operation_is_stub(op)` → true enquanto
  a operação for esqueleto sem implementacao matemática (registro LEGADO-ATRASADO: ex. Integrate aparece
  não-stub hoje, FunctionExpand ainda é stub fiel declarado em algebra/trigonometric.hpp).

## Notas do auditor

1. **DISCREPÊNCIA já registrada no próprio tour**: `apply_at_levels` com lambda de argumento duplo
   vaza argumentos extras na saída (`apply(lambda(q,pow(q,2)),2,x)`) — comentado no api_tour.cpp como
   "reportado, não editado"; mantive o registro aqui conforme a regra da missão.
2. **`replace_all` auto-aplicável LANÇA** `std::overflow_error` ("iteration_ceiling_exceeded…") em vez
   de devolver ausência: medido neste probe com regra `f(u)→u²` self-match dentro de um functor de
   fixed_point_report — a exceção atravessa o canal CompositionOutcome (exceções de functors de usuário
   PROPAGAM, regra da casa). Quem quer auditoria de teto deve usar `rewrite`/`*_report`, não a face pura.
3. Faces puras vs `*_report` têm critérios de sucesso DIFERENTES por família: CompositionOutcome exige
   convergência AFIRMATIVA (`converged`), FrontierReport trata identidade classe-L como None e
   RewriteOutcome audita tetos sem lançar. Três contratos de "falha" coexistem — está tudo pinado, mas
   a referência do usuário precisa desta tabela menta.
4. `Pattern` default é `Any` (casa qualquer nó): uma regra criada com padrao-default não preenchido
   reescreve a árvore INTEIRA — pega-commum para quem copia structs.
5. Namespace único symbol↔função-custom (COR-01 item 2) significa que `with_rule(Identifier{"f"}, …)`
   alcança tanto `f` pelado quanto `f(x)` E constantes homónimas pi/e/i se o pattern for aridade-agnóstico;
   a separação por kind exigiria decisão DES pendente.