# Auditoria de Consistência Intrafamiliar de NodeIdentity

**Estado:** investigação somente-leitura concluída no HEAD `395860d0` (branch `v2`); as correções do
plano (§G) foram aplicadas **depois, no working tree — ainda não commitadas** — e conferidas item a item
em 2026-12-26 (ver §I). Segunda rodada implementou os resíduos: restam só decisões
(`esp32/` e versionamento de dois MDs — ver §I). As seções A–H permanecem como registro da investigação pré-correção; o estado atual
vive no §I (e na coluna `Status` do §G). Regressões em `tests/node_identity_intrafamiliar_test.cpp`
(19 cenários, registrada em `CMakeLists.txt` na família `contract_core`). Verificação 2026-12-26:
`ctest` completo — 45/45; `symmath_contract_core` — 25 suítes, 3871 verificações, 0 falhas;
idem sob ASan+UBSan (`-fno-sanitize-recover=all`).

> **OBS — suposições obsoletas:** as seções A–H são um snapshot congelado do HEAD `395860d0`.
> Toda afirmação do tipo “Bug confirmado”, “requer teste”, “decisão pendente”, “cópias de
> binder” ou “zero chamadores” ali descrita **não vale mais no worktree** — cada NI foi corrigido
> (ver a marca ✅ no cabeçalho de §E e a tabela §I). Não use A–H como descrição do código atual;
> use-as apenas como histórico da investigação.

**Inventário efetivo** (a partir de `include/symmath/core/node/types/*.hpp`): **27 identidades
construtíveis + 6 reservadas** (32 válidas). Numeric: `Rational, Complex, Approximate, Extended`
(+`SpecialFunction` reservado). Atomic: `Symbol, Constant`. Algebraic: `Add, Mul, Pow, RootOf`.
Functional: `Fn, Lambda, Apply`. Evaluation: `Hold, Inactive`. Structural: `List, Piecewise`.
Calculus: `Derivative, Integral, Limit, Sum, Product, Series`. LinearAlgebra: `Matrix`
(+`Tensor` reservado). Logic: `Boolean, Relation, LogicalOp`. Quantum: `Commutator,
AntiCommutator, Adjoint, TensorProduct` — **inteira reservada, sem construtor**.

**Método:** varredura integral por `identity_of`/`is_kind`/`is_any_of`/`family_of` (2.621 ocorrências
de enum de família em `src/`+`include/`; despacho é por cadeias `if/else-if`, não `switch` — os únicos
`switch` sobre família/subtipo são os exaustivos de `node_identity.cpp`/`node_properties.cpp`),
leitura integral dos núcleos de fundação (`expression.cpp`, `nodes.cpp`, `node_build.cpp`,
`equivalence.cpp`, `free_symbols.hpp`, `term_apply.cpp`, `structural.cpp`, `walk.cpp`,
`node_properties.cpp`, `node_descriptor.cpp`, `node_invariants.cpp`, `serialization.cpp`,
`format.cpp`) e auditoria paralela por subsistema (algebra+engine, calculus, linalg+inequalities+
solver+numeric, histórico/documentação/testes). Achados marcados **verificado na fonte** foram
relidos neste relatório; achados marcados **executado** foram reproduzidos por probes contra os
binários pré-existentes do repo. Categorias F1–F10 conforme o briefing. Severidade/confiança/estado
conforme §9 do briefing — ausência de subtipo **não** foi tratada como bug por si só.

---

## A. Resumo executivo

> Snapshot pré-correção (HEAD `395860d0`): os riscos abaixo foram todos endereçados no worktree
> (ver §I); esta seção é histórica, não estado atual.

**24 ocorrências** (NI-01…NI-24). Distribuição por severidade: **Crítica 1 · Alta 11 · Média 8 · Baixa 4**.
Por categoria (uma ocorrência pode ter várias): **F9** (violação de invariantes/binder/payload) domina
(12), seguida de **F1** omissão intrafamiliar (9), **F4** fallback silencioso (7), **F2** especialização
prematua/duplicação sem guarda (5), **F3** assimetria entre algoritmos (6), **F6** generalização indevida
(3), **F7** integração incompleta (4), **F10** especialização legítima não documentada (5).
F5 (classificação incorreta) e F8 (duplicação inconsistente) aparecem como causas secundárias de NI-01,
NI-04, NI-05, NI-10, NI-19, NI-22.

**Famílias mais afetadas:** Calculus (Limit, RootOf na borda; binders em três cópias de substituição) e
Evaluation (Hold/Inactive atravessados). **Subsistemas mais afetados:** `engine/term_apply` +
`algebra/structural` + `algebra/arith_fold` (três motores de substituição divergentes), `solver/ode_classify`
e `calculus/diff_detail`.

**Principais riscos arquiteturais**

1. **A fundação é genérica e correta** — `expr_equal`, `expression_hash`, `structural_order`,
   `Node(const Node&)`/`rebuild_node`, `format`, `serialization`, `node_invariants` (cobertura de
   identidades) e `node_properties` tratam os 27 tipos uniformemente, com payload discriminado onde
   necessário. O problema **não** está na representação; está nas **recursões locais reimplementadas**
   que copiam a forma de uma função binder-aware mas não as guardas (NI-05, NI-06, NI-07, NI-01, NI-04).
2. **Cadeias `if/else-if` sem retorno final** em 4 sítios (NI-02, NI-03) — o commit `395860d0`
   (“correção de UB em fallthroughs”) corrigiu 10 e deixou estes. `ode_classify_fold_disguises`
   converte a omissão em **nulo propagado → abort** (NI-01, Crítica).
3. **Binders são conhecimento distribuído e frágil**: a tabela “quem liga o quê” vive em 5+ cópias
   (`free_symbols.hpp`, `ast_args.cpp:binder_of`, `structural.cpp:binder_kind_of`,
   `equivalence.cpp:alpha_impl`, `term_apply.cpp:subst_node`, `arith_fold.cpp:subst_node`) e `Limit`
   está ausente de todas, apesar de `HasBoundVars` (NI-08).
4. **Documentação de cobertura é uma tabela de crença**: `docs/architecture/algorithm_support_matrix.md`
   afirma `Apply`/`Matrix`/`Calculus`/`Logic` como `Implemented`/`Genérico` onde o código recusa —
   nenhuma verificação automatizada a sustenta (NI-22).

## B. Inventário de verificações

Despacho por identidade é quase sempre `is_kind`/`is_any_of` (383 hits em `src/`+`include/`; os mais
densos: `core/expression.cpp` 47, `core/equivalence.cpp` 31, `core/node_invariants.cpp` 20). Há
**zero** `switch` sobre `NodeIdentity` fora de `node_identity.cpp`/`node_properties.cpp` (ambos
exaustivos, com guarda de faixa antes do `static_cast`). As decisões relevantes são:

> Obsolescência: o inventário de binders abaixo descreve as cópias pré-unificação. Hoje há uma
> única tabela em `src/internal/binders.hpp` (+ `src/internal/hold_scope.hpp` para `HoldFirst`/`HoldRest`).

- **Predicados de família** (`is_numeric`, `is_calculus`, … em `expression.hpp:64-78`) — praticamente
  não usados em despacho (só `NodeFamily::` aparece 8–9× por família, em contagens/nomes).
- **Tabelas centrais**: `getNodeProperties` (27 entradas, reservados → `None`), `describe`/
  `all_node_descriptors`, `node_invariants_hold` (27 ramos de aridade), `is_valid_properties`.
- **Binders**: `free_symbols.hpp:collect_free_into` (Lambda/Sum/Product/Integral/Series);
  `ast_args.cpp:binder_of` (idêntico); `structural.cpp:binder_kind_of` (idêntico); `equivalence.cpp:
  alpha_impl` (idêntico); `term_apply.cpp:subst_node` (só Lambda); `arith_fold.cpp:subst_node` (só
  Lambda); `node_descriptor.cpp:is_valid_properties` (binder inclui `Limit`).
- **Payloads discriminados**: `expr_equal`/`hash`/`structural_order`/`compare_payload`/
  `payload_alpha_equal` — exatamente os 7 tipos com payload escalar (Rational, Approximate,
  Symbol/Constant, Extended, Fn, Relation/LogicalOp, Boolean); demais têm conteúdo só nos filhos.
- **Gates de avaliação**: `n_evaluate`/`eval_numeric_node` (só Add/Mul/Pow/Fn/Complex/Rational/
  Approximate — NI-02), `diff_core` (Add/Mul/Pow/Fn/Integral/Derivative), `integrate_node`
  (Add/Mul/Pow/Symbol/Fn + constantes), `num_detail::eval_node`/`sample_node` (ausência nomeada
  no restante), `poly_canon` (domínio polinomial ℚ).
- **Fallthroughs terminais**: `walk.cpp:rewrite_levels/rewrite_postorder` (desce em todos os filhos,
  sem gate de Hold/binder), `simplify_recursive`, `piecewise_expand_node`, `transform` via `walk`.

## C. Matriz intrafamiliar

> Snapshot pré-correção: as células `?` e as referências NI descrevem o HEAD `395860d0`; todas as
> assimetrias foram resolvidas ou pinadas como recusas nomeadas (ver §I).

Legenda: **T** tratado · **P** preservado intencionalmente · **N** não suportado (recusa/absência
nomeada) · **NA** não aplicável · **R** reservado/bloqueado · **?** assimetria investigada (ver NI).
Preservação ≠ suporte.

| Operação | Numeric R/C/A/E | Atomic S/C | Algebraic A/M/P/Ro | Functional Fn/L/A | Evaluation H/I | Structural L/Pw | Calculus D/I/L/S/Pr/Se | LinAlg M/T | Logic B/R/LO | Quantum |
|---|---|---|---|---|---|---|---|---|---|---|
| `expr_equal` / `expression_hash` / `structural_order` | T (payload) | T | T (filhos) | T | T | T | T | T | T | R |
| clonagem (`Node` copy, `rebuild_node`) | T | T | T | T | T | T | T | T | T | R |
| `node_invariants_hold` (aridade) | T | T | T | T | T | T | T (forma fraca, NI-20) | T | T | R |
| `format` | T | T | T | T | T | T | T | T | T | R |
| `serialization` | T | T | T | T | T | T | T (Limit sem teste) | T | T | R |
| `free_symbols_of` (público) | NA | T | T | L: T | T (desce) | T | D: NA · **I/S/Pr/Se: T · L: ?** (NI-08) · Ro: ? (NI-09) | T | T | R |
| `mentions_symbol` / `has_free_symbol` | NA | T | T | T | T (desce) | T | igual a `free_symbols` | T | T | R |
| `substitute` público (`replace_deep`) | T | T | T | L: T (alfa) · A: desce | desce (NI-15) | T | **I/S/Pr/Se: T (filtro, sem alfa, NI-06) · L: ?** (NI-08) | T | T | R |
| `term_apply::subst_node` (beta) | T | T | T | L: T · A: T | desce | T | **? — sem binders de cálculo** (NI-05) | T | T | R |
| `arith_fold::subst_node` (`subst_var`) | T | T | T | L: T | desce | T | **? — sem binders** (NI-07) | T | T | R |
| `alpha_equivalent` | T | T | T | L: T | T | T | **I/S/Pr/Se: T · L: ?** (NI-08) | T | T | R |
| `simplify` / `expand` | T / polinomial | T | T | Fn: átomo · L/A: P | **desce (NI-15)** | Pw: `piecewise_expand` desce tudo | Genérico (recursivo) | T | T | R |
| `differentiate` | 0 (folhas) · **Complex: ?** (NI-11) | T | T | Fn: abstrata · L/A: N | N (honesto) | Pw: N | Integral: FTC arity 2 · **arity 4: ?** · D: atom · demais: N | N | N | R |
| `integrate` | T | T | T | Fn: T · L/A: N | N | Pw: N | — (é o nó) | N | N | R |
| `n_evaluate` | T | pi/e: folha | T | Fn: T · L/A: **UB** (NI-02) | **UB** (NI-02) | L/Pw: **UB** | **UB** | **UB** | **UB** | R |
| `num_detail` eval/sample | T | T | T | Fn: T · L/A: N | N | N | N | N | N | R |
| `solve` / `inequalities` | exato ℚ | T | T | Fn: T · L/A: N | P | Pw: N | N | Matrix: T | Relation: T · **LO/Or: ?** (NI-18) · Boolean: N | R |

## D. Matriz interalgoritmos

| Par | Assimetria | Veredicto |
|---|---|---|
| `substitute` público vs `term_apply::subst_node` vs `arith_fold::subst_node` | Só o público é binder-aware (Lambda + 4 de cálculo); os dois internos só tratam `Lambda` | **Inconsistência (NI-05/NI-06/NI-07)** — três motores, um contrato |
| `free_symbols` vs `mentions` (plano) | `mentions_symbol` é binder-aware; `mentions` (igualdade estrutural) é plano e usado em `solve`, `trig_solve`, `sum_product` | Conservador (só recusa a mais) — NI-24 |
| `alpha_equivalent` vs `expr_equal` | Alfa trata os mesmos 5 binders; `expr_equal` é estrito (correto) | Legítimo |
| `simplify` vs `expand`/`n_evaluate` | `simplify` desce em tudo (inclusive Hold); `expand` é polinomial (Fn = folha); `n_evaluate` é opaco fora de 6 tipos | `expand`/`n_evaluate` legítimos; `simplify`+`walk` vs Hold é NI-15 |
| `differentiate` (Integral arity 2) vs arity 4 | FTC só para indefinida; definida cai em `nullopt` | Capacidade, NI-05 § calculus (ver NI-23) |
| `evaluate_sum`/`evaluate_product` vs `integrate_iterated` | Ordem de índices oposta (documentada, mas sem checagem de duplicata em `evaluate_sum_multi`); caps 64/32 vs série | NI-17 |
| `sign_of` vs `eval_double` (mesmo arquivo) | `Approximate`/`π`/`e` decididos no double, `Unknown` no sinal | NI-23 |
| `canon_rational_form` vs `canon_polynomial` | `Complex` com partes ℚ aceito no segundo, `nullopt` no primeiro | NI-23 |
| `ode_classify_fold_disguises` vs `ode_classify_preexpand_tree` | A primeira devolve nulo para tipos fora da lista; a segunda preserva | **Bug (NI-01)** — a própria casa tem o padrão correto |
| `rebuild()` vs `rebuild_node()` | `rebuild` descarta `fn_payload` (kind+identidade custom); `rebuild_node` preserva o nó inteiro | **Bug (NI-04)** |

## E. Lista de inconsistências

### NI-01 — `ode_classify_fold_disguises` devolve `Expression()` nulo → abort com `Piecewise`/`Complex` aninhados — ✅ corrigido (ver §I)
- **Categoria:** F1, F4, F9 · **Severidade:** Crítica · **Confiança:** Alta · **Estado:** Bug confirmado
  (verificado na fonte: `src/solver/ode_classify.cpp:475-528`).
- **Subsistema/função:** solver/ODE — `ode_classify_fold_disguises`. **Família:** Algebraic, Functional,
  Structural, Calculus, LinearAlgebra, Logic, Evaluation, Numeric.
- **Tratados:** `Add, Mul, Pow, Fn, List`, folhas `Rational/Approximate` e `Derivative` (retorno cedo).
  **Não tratados:** `Complex, Piecewise, Hold, Inactive, Lambda, Apply, RootOf, Integral, Matrix,
  Relation, LogicalOp` — o `Expression node;` local fica nulo, `cancel(full_simplify(null))` é nulo e
  `return folded.is_null() ? node : folded;` devolve **nulo**; o pai (`make_add`/`make_mul`) chama
  `push_operand` com filho nulo → `reject()` → abort.
- **Semântica/consequência:** entrada pública `classify_ode_equation(Piecewise(…)+D(y,x)==0, …)`.
  Quando o tipo fora da lista é o topo, `collect_ode_terms` restaura a entrada (dano contido); aninhado,
  aborta o processo. **Evidência:** `src/solver/ode_classify.cpp:501-528`; padrão correto vizinho:
  `ode_classify_preexpand_tree` (`:379-381`).
- **Recomendação:** ramo final `return e;` (preservar) ou `rebuild_node(e, rebuilt, …)` — nunca
  propagar nulo. **Teste:** `classify_ode_equation(add(piecewise(...), derivative(...)))` deve devolver
  `ok=false` com motivo tipado, sem abort (sob ASan/UBSan).

### NI-02 — `eval_numeric_node` cai sem retorno (UB) para 21 dos 27 tipos — ✅ corrigido (ver §I)
- **Categoria:** F1, F4, F9 · **Severidade:** Alta · **Confiança:** Alta · **Estado:** Bug confirmado
  (verificado na fonte; executado sob UBSan pelo subsistema algebra — `runtime error: execution reached
  the end of a value-returning function`).
- **Função:** `src/algebra/structural.cpp:854-875` (`n_evaluate`). **Tratados:** `Add, Mul, Pow, Fn,
  Complex, Rational, Approximate`. **Não tratados (UB):** `Constant` (π/e), `Extended`, `Symbol`,
  `Hold, Inactive, List, Piecewise, Lambda, Apply, Derivative, Integral, Limit, Sum, Product, Series,
  Matrix, Relation, LogicalOp, Boolean, RootOf`.
- **Consequência:** `n_evaluate(add({1, pi()}))` e `n_evaluate(hold(...))` devolvem valor indeterminado;
  um teste existente passa “por sorte do registrador”. `CMakeLists.txt` não usa `-Werror`.
- **Recomendação:** `return expression;` final (preservar), como já documentado no doc-comment.
  **Teste:** `n_evaluate(constant("pi")) == constant("pi")`; `n_evaluate(boolean_literal(true))` idêntico;
  rodar sob UBSan.

### NI-03 — `ode_classify_distribute` e `special_derivative` sem retorno final — ✅ corrigido (ver §I)
- **Categoria:** F1, F4 · **Severidade:** Alta · **Confiança:** Alta (leitura; `distribute` mascarado
  hoje por NI-01) · **Estado:** Bug confirmado (UB latente).
- **Funções:** `src/solver/ode_classify.cpp:537-596` (só `Pow, Fn, List, Rational, Approximate` após a
  recursão; `Complex, Piecewise, Hold, Lambda, RootOf, Integral, Matrix, Relation, …` com filho alterado
  caem fora) e `src/solver/ode_special.cpp:710-755` (sem ramo final; `Complex, Extended, Piecewise,
  Hold, RootOf, List, Matrix, Relation` caem fora; o comentário “Lambda/Derivative/...: ausência tipada”
  está no ramo de `Lambda/Approximate`, não é `return` final).
- **Recomendação:** `return e;` / `return std::nullopt;` finais. **Teste:** UBSan com filho alterado
  dentro de `Piecewise`/`Complex`.

### NI-04 — `rebuild(head, args)` descarta o payload de `Fn` (perda de `fn_kind` e identidade custom) — ✅ corrigido (ver §I)
- **Categoria:** F5, F9 · **Severidade:** Alta · **Confiança:** Alta · **Estado:** Bug confirmado.
- **Função:** `src/core/nodes.cpp:64-68` — `new_node(head)` sem copiar `fn_payload`. Chamadores:
  `src/solver/solve.cpp:465-476` (`replace_variable_node` — denominador `1/sin(x)` vira `Fn(None)`, polo
  passa a parecer não-nulo e a raiz-polo pode ser publicada), `src/solver/ode_exact.cpp:506-518`
  (`normalize_powers`) e `:933-948` (`unfold_exp_of_logs`, contraste com `:942` que usa `make_fn`).
- **Recomendação:** usar `rebuild_node(expression, args, …)` (preserva payload; já usado em
  `numeric/ode.cpp:213` e `structural.cpp`) ou `make_fn(fn_kind(), args)` com ramo de função custom.
  **Teste:** `normalize_powers(sin(x))` deve preservar `fn_kind()==Sin`; `root_at_pole` com denominador
  `sin(x)` deve excluir o polo `0`.

### NI-05 — `term_apply::subst_node`: binders de cálculo ignorados + vazamento de `bindings` alfa — ✅ corrigido (ver §I)
- **Categoria:** F2, F9 · **Severidade:** Alta · **Confiança:** Alta · **Estado:** Bug confirmado
  (executado: `β(λx. Sum_{x=0..1}(x), 5)` devolve `sum(5, list(5,0,1))`).
- **Função:** `src/engine/term_apply.cpp:62-107`. Só trata `Symbol` e `Lambda`; `Sum/Product/Integral/
  Series` (e `Limit`/`RootOf`) são recorrados genericamente — substitui ligante **e** corpo ligado.
  Pior: `alpha_rename` grava `bindings` permanentemente e `subst_lambda` restaura `shadow` mas não
  `bindings` — bindings vazam para irmãos (`substitution(Add(Lambda(x, x+y), x), y, x)` renomeia o
  parâmetro interno e depois substitui o `x` externo).
- **Recomendação:** extrair a tabela de binders para `internal/` e reutilizar nos dois motores
  (`structural.cpp` e `term_apply.cpp`); salvar/restaurar `bindings` ao redor do corpo do `Lambda`.
  **Teste:** `beta_reduce(apply_function(lambda({x}, make_sum(x, x, 0, 1)), number(5)))` preserva o
  `Sum` com ligante `x`.

### NI-06 — `substitute` público: binders de cálculo só filtram `from == ligante`, sem renomeação alfa — ✅ corrigido (ver §I)
- **Categoria:** F2, F9 · **Severidade:** Alta · **Confiança:** Alta · **Estado:** Bug confirmado
  (verificado na fonte; executado: `substitute(make_sum(z, list(k,0,10)), z, k)` captura).
- **Função:** `src/algebra/structural.cpp:100-120, 179-215` (`replace_deep`). `Lambda` tem renomeação
  alfa completa; `Sum/Product/Integral/Series` apenas filtram substituições cuja origem é o ligante
  (`filter_binder`) — se o `to` contém o ligante livremente, o corpo captura (`Integral(z,x)` com
  `z→x`). Além disso, a substituição de `from` em limites/ponto usa `replacements` completas, o que é
  correto, mas não há renomeação do ligante em colisão.
- **Recomendação:** renomeação alfa de binder quando `to` contém o ligante livremente, espelhando o
  ramo `Lambda`. **Teste:** `substitute(make_sum(Z, list(K,0,10)), Z, K)` deve ser alfa-equivalente a
  `Sum` com ligante renomeado (não `Sum(k, list(k,0,10))`).

### NI-07 — Terceiro motor de substituição: `arith_fold::subst_node` (`calc_detail::subst_var`) sem binders — ✅ corrigido (ver §I)
- **Categoria:** F2, F9 · **Severidade:** Alta · **Confiança:** Alta · **Estado:** Bug confirmado.
- **Função:** `src/algebra/arith_fold.cpp:40-81`, exposto como `calc_detail::subst_var`/`eval_at`.
  Só protege `Lambda`. Consumido por `series.cpp:386` (`derivative_terms`), `integrate.cpp`
  (`sym_bound`, `ftc_parametric`, `staged_bound_value`), `limit_detail.cpp` (`symbolic_continuity`,
  `vanishes_at`), `sum_product.cpp:1246,1564,1045`, `series_extensions.cpp:38` (`asymptotic_series`).
- **Consequência:** `eval_at(Sum(k, k, 0, n), k, 0)` reescreve ligante e corpo; avaliação de
  `Series`/`Integral` aninhados com o mesmo símbolo do ponto sofre captura.
- **Recomendação:** delegar a `substitute` público ou unificar os três motores sobre a mesma tabela
  de binders (com `Limit`/`RootOf`). **Teste:** `eval_at(make_sum(k, k, 0, n), k, number(0))` não toca
  o nó ligado.

### NI-08 — `Limit` é binder em `HasBoundVars`/invariantes, mas não em nenhum algoritmo de ligantes — ✅ corrigido (ver §I)
- **Categoria:** F1, F7 · **Severidade:** Alta (latente) · **Confiança:** Alta · **Estado:** Omissão
  confirmada; impacto hoje limitado porque não há fábrica pública.
- **Funções:** `free_symbols.hpp:34-92`, `ast_args.cpp:182-221` (`binder_of`), `structural.cpp:100-120`
  (`binder_kind_of`), `equivalence.cpp:494-537` (`alpha_impl`) — nenhum tem ramo `Limit`, embora
  `node_properties.cpp:109-115` e `node_descriptor.cpp:75-77` marquem `HasBoundVars` e
  `node_invariants.cpp:63` declare aridade 2 `(expressão, variável)`. Não existe `limit_term` nem
  `is_limit` (só comentários em `calculus_node.hpp:17`); o nó é construível via `rebuild()` e
  `deserialize_expression`.
- **Consequência:** `free_symbols_of(Limit(f(x), x))` conta `x` como livre;
  `alpha_equivalent(Limit(f(x),x), Limit(f(y),y))` é `false`;
  `substitute(Limit(f(x),x), x→5)` gera `Limit(f(5), 5)`. `Integral` é o análogo óbvio (corpo=arg0,
  variável=arg1, slots 2.. livres) e foi omitido na Fase 8 (`7e2e2c4d`).
- **Recomendação:** criar `limit_term`/`is_limit` e adicionar o ramo `Limit` às quatro camadas
  (corpo=arg0, variável=arg1, sem slots livres). **Teste:** com `lim = rebuild(Limit, {pow(x,2), x})`:
  `free_symbols_of(lim)` vazio; `alpha_equivalent(lim, rebuild(Limit, {pow(y,2), y}))` verdadeiro;
  `substitute(lim, x, 5)` preserva `lim`.

### NI-09 — `RootOf`: a variável dummy do polinômio é tratada como livre — ✅ corrigido (ver §I)
- **Categoria:** F1, F9 · **Severidade:** Média · **Confiança:** Alta · **Estado:** Bug provável.
- **Funções:** `free_symbols.hpp` (sem ramo `RootOf`), `structural.cpp` (substituição genérica),
  `equivalence.cpp` (alfa genérico); `node_properties.cpp:52-53` não marca `HasBoundVars` para
  `RootOf`. Consumidores já sabem: `limit_detail.cpp:1142-1147` (“polinômio interno tem variável
  dummy ligada”), `solve_detail.cpp:974-987` (`single_free_symbol`).
- **Consequência:** `free_symbols_of(root_of(x²-2, 1)) == {x}`;
  `substitute(root_of(x²-2, 1), x, 2)` corrompe o polinômio (`RootOf(2, 1)`);
  `alpha_equivalent(root_of(x²-2,1), root_of(y²-2,1))` é `false`.
- **Recomendação:** tratar `RootOf` como escopo ligado (extrair a dummy única do polinômio, como
  `solve_detail` faz) ou declarar o polinômio opaco para `free_symbols`/`substitute`/`alpha`; revisar
  `HasBoundVars`. **Teste:** `free_symbols_of(root_of(pow(x,2)-2, 1))` vazio;
  `substitute(..., x, 2)` preserva o nó.

### NI-10 — `node_category` classifica errado por fallthrough (regressão da migração `74d75048`) — ✅ corrigido (ver §I)
- **Categoria:** F5, F4 · **Severidade:** Média · **Confiança:** Alta · **Estado:** Bug confirmado
  (verificado na fonte: `src/core/expression.cpp:33-62`).
- **Tratados:** `Rational/Extended` (Atom), `Add/Pow` (Algebraic), `Fn/Apply` (Function),
  `List/RootOf` (Structure), `Hold/Inactive` (Wrapper), `Integral/Matrix` (Structure),
  `Relation/Boolean` (Function). **Não tratados (caem em `Atom`, com comentário “inalcançável para
  identidades reais” — falso):** `Mul, Complex, Approximate, Symbol, Constant, Lambda, Piecewise,
  Derivative, Limit, Sum, Product, Series, LogicalOp`, reservados (`Tensor`, `Quantum.*`,
  `SpecialFunction`). `Boolean→Function` também contradiz o header. Nenhum consumidor interno
  (só `tests/core_integrity_test.cpp:393-398`, que pinam 6 casos); o switch pré-migração
  (`ea41615b`) era exaustivo.
- **Recomendação:** tabela exaustiva dos 27 construtíveis conforme `expression.hpp:88-100`, decisão
  explícita para reservados. **Teste:** parametrizado sobre `all_node_descriptors()`.

### NI-11 — `diff_core` devolve `0` para `Complex` sem inspecionar os filhos — ✅ corrigido (ver §I)
- **Categoria:** F6, F1 · **Severidade:** Alta · **Confiança:** Média-Alta · **Estado:** Bug provável
  (verificado na fonte: `src/calculus/diff_detail.cpp:537-540`).
- **Tratados como constante:** `Rational, Approximate, Constant, Complex, Extended`. Os demais são
  folhas (invariante em `node_invariants.cpp:38-42`); `Complex` tem aridade 2 com operandos
  arbitrários (`:43`). `differentiate(complex_number(x, 1), x)` deve ser `Complex(1, 0)` (ou ausência
  honesta), não `0`. Mitigação parcial: o oráculo de `integrate` só publica primitivas confirmadas
  por derivação.
- **Recomendação:** remover `Complex` do balde de constantes e derivar componente a componente
  (`Complex(u', v')`) ou devolver `nullopt`. **Teste:** `differentiate(complex_number(x, 1), x) != 0`;
  controle `differentiate(complex_number(1, 2), x) == 0`.

### NI-12 — `linear_form` descarta silenciosamente monômios de grau > 1 — ✅ corrigido (ver §I)
- **Categoria:** F6 · **Severidade:** Alta · **Confiança:** Alta · **Estado:** Bug confirmado
  (executado: `linear_form((x+1)*x + 5, x)` devolve `coeff=1, rest=5`, i.e. afirma `(x+1)x+5 = x+5`,
  perdendo `x²`; o contrato de `linear_form.hpp:38` promete `nullopt`).
- **Função:** `src/internal/linear_form.cpp:65` — `if (degree < 0 || degree > 1) continue;` no
  convolução de `Mul` descarta o monômio; só devolve `nullopt` se **nenhum** monômio linear sobrevive.
  Consumidores: `solver/solve_detail.cpp:760` (`parametric_linear_root` → raiz errada) e
  `inequalities/transformations.cpp:265` (`normalize_linear` → decisão de sinal sobre equação errada).
- **Recomendação:** sinalizar não-linearidade (flag) e devolver `nullopt`. **Teste:**
  `linear_form(mul({add({x,1}), x}), x)` → `nullopt`; `linear_form(mul({2, add({x,3})}), x)` →
  `coeff=2, rest=6`.

### NI-13 — `extended_pow_value(±∞, 0)` devolve `+∞` — ✅ corrigido (ver §I)
- **Categoria:** F6 · **Severidade:** Alta · **Confiança:** Alta · **Estado:** Bug confirmado
  (verificado na fonte: `src/internal/special_values.cpp:505-510`; executado).
- **Função:** ramo de expoente inteiro não testa expoente 0 antes; `(±∞, 0) → +∞` (paridade).
  `power_rules.cpp:44` chama esta função antes de qualquer guarda de 0⁰, então `candidate_impl` pode
  publicar `+∞`; `simplify()` hoje devolve `1` apenas porque outra transformação vence por custo.
  Contraste: `arith_fold.cpp:589` (`fold_pow`) trata o zero primeiro.
- **Recomendação:** `if (exponent.is_zero()) return number(1);` no topo (convenção já usada em
  `fold_pow`/`fold_rational_powers`). **Teste:** `power_candidate(pow(+∞, 0))` → `1`.

### NI-14 — `groebner::parse_pow` aceita base não-polinomial quando o expoente é 0 — ✅ corrigido (ver §I)
- **Categoria:** F6, F1 · **Severidade:** Média · **Confiança:** Alta · **Estado:** Bug confirmado
  (verificado na fonte: `src/algebra/groebner.cpp:522-540`; executado).
- **Função:** se `n == 0`, devolve polinômio `1` **sem parsear a base**. `groebner({sin(x)^0}, {x})`
  → `Ok`, base `[1]`, idem para variável não declarada. Todo o resto do repo recusa base simbólica
  a 0 (DEC-09=A, `poly_canon.cpp`, `rules.cpp:pow_zero_rule`).
- **Recomendação:** parsear a base antes do atalho `n == 0` (ou rejeitar bases que não sejam
  `Rational`/símbolo declarado). **Teste:** `groebner({pow(sin(x), 0)}, {x})` → `InvalidInput`;
  `groebner({pow(x, 0)}, {x})` → base `[1]`.

### NI-15 — `Hold`/`Inactive` atravessados por `simplify`, `transform`, `substitute`, `piecewise_expand`, árvores trigonométricas — ✅ corrigido (ver §I)
- **Categoria:** F4, F1 · **Severidade:** Média · **Confiança:** Alta (descida) / Média (intenção)
  · **Estado:** Probável / omissão — **decisão de política pendente**.
- **Funções:** `walk.cpp:26-77` (genérico; usado por `rules.cpp:462`, `definitions.cpp:83-89`,
  `patterns.cpp:586,739`, `composition.cpp:370`), `simplify.cpp:826-842` (`simplify_recursive`),
  `expand.cpp:602-615` (`piecewise_expand_node` fallback), `simplify_candidate.cpp:36-44`,
  `trigonometric.cpp` (`expand_tree`, `reduce_tree`, `to_exp_tree`, …), `structural.cpp:123`
  (`replace_deep` sem ramo `Hold/Inactive`). Executado: `simplify(hold(All, {1+2})) → hold(1,3)`;
  `substitute(hold(x), x→7) → hold(1,7)`; `transform(hold(1+0), algebraic_rules()) → hold(1,1)`;
  `piecewise_expand` distribui dentro de `Hold`. Contradiz `docs/architecture/traversal_semantics.md`
  (“substituição não desce”), `algorithm_support_matrix.md` (“Preserved (não desce)”) e a propriedade
  `HoldsArguments`. Contraste: `term_apply.cpp:134,199` e `n_evaluate` **fazem** a guarda.
  `hold_kind_of` (`nodes.cpp:35`) é chamado **apenas por testes** — `HoldKind` nunca é consultado por
  nenhum traversal.
- **Recomendação:** decidir por operação (avaliação/simplificação para em `HoldAll` e respeita
  `HoldFirst/Rest`; substituição estrutural decide explicitamente) e implementar a guarda centralizando
  `hold_kind_of`, com testes para os 4 `HoldKind` e `Inactive`. **Teste:** `simplify(hold(All, {1+0}))`
  idêntico à entrada; `substitute(hold(All, x), x, y)` idêntico (se a decisão for “não desce”).

### NI-16 — `integrate_definite` com bordas invertidas esvazia os audits de polo — ✅ corrigido (ver §I)
- **Categoria:** F3 · **Severidade:** Alta · **Confiança:** Média · **Estado:** Suspeito — requer teste.
- **Funções:** `src/calculus/integrate.cpp:4262-4338` (caminho racional: `pole_gate_publication` →
  `verified_primitive` → `F(b)−F(a)`); `integ_detail.cpp:1418` (`lower <= root && root <= upper`);
  `integrate.cpp:3286` (`quadratic_placement`). Para `b < a`, `F(b)−F(a)` tem o sinal certo pela FTC,
  mas todos os audits de singularidade assumem `lower ≤ upper`: o audit fica vazio e o polo interior
  vira “fora”. `constant_bounds` numérico exige `lo < hi` (`numeric/integrate.cpp:584-589`) e
  `evaluate_sum`/`evaluate_product` tratam `lo > hi` explicitamente.
- **Consequência:** `integrate_definite(1/(x-3/2), x, 2, 1)` pode publicar `Closed log(1/3)` em vez de
  `Divergent`. **Recomendação:** auditar `[min, max]` e negar o valor, ou recusar/normalizar bordas
  invertidas no início. **Teste:** `integrate_definite(1/(x-3/2), x, 2, 1)` esperado `Divergent`;
  `integrate_definite(x^2, x, 2, 1)` esperado `Closed −7/3`.

### NI-17 — `Sum`/`Product` só têm rota infinita para superior `+∞`; `evaluate_sum_multi` sem checagem de duplicata — ✅ corrigido (ver §I)
- **Categoria:** F1, F3 · **Severidade:** Média · **Confiança:** Alta (dispatch) / Média (fórmulas)
  · **Estado:** Confirmado (dispatch) / Suspeito (fórmulas).
- **Funções:** `src/calculus/sum_product.cpp:1179-1189, 1573-1582` (só `upper == +∞` →
  `infinite_sum`); `:363-392` (`finite_geometric` sem guarda de borda estendida); `:1258`
  (`evaluate_sum_multi` avalia `ranges[0]` primeiro, ordem oposta a `integrate_iterated`, sem verificar
  índices duplicados — que `integrate_iterated:4634+` já verifica). Caps divergem: soma direta ≤ 64,
  produto ≤ 32, `series_sum` limitado a `start ∈ [−64, 64]`.
- **Consequência:** `evaluate_sum(2^k, k, −∞, 0)` (termos → ∞) e análogos podem publicar forma com
  `Pow(r, −∞)`/`count` infinito em vez de `Divergent`/`Preserved`; somas bidimensionais com índices
  repetidos dobram faixas. **Recomendação:** rota `−∞` simétrica (ou recusa nomeada) antes de
  `finite_geometric`/fallbacks; checar duplicata em `evaluate_sum_multi`. **Teste:**
  `evaluate_sum(2^k, k, −∞, 0)` esperado `Divergent`/`Preserved`; `evaluate_sum_multi` com dois
  `SumRange` de mesmo índice esperado `InvalidArgument`.

### NI-18 — Lógica: `Or` produzido por `transformations` não é consumido; `Not`/`Boolean` sem recusa nomeada — ✅ corrigido (ver §I)
- **Categoria:** F1, F3 · **Severidade:** Alta · **Confiança:** Alta · **Estado:** Omissão confirmada.
- **Funções:** `inequalities/inequality.cpp:129-157` aceita raiz `And`/`Or` de `LogicalOp` (mas
  `child_is_constraint` só aceita filhos `Relation` — `And` aninhado invalida o sistema inteiro);
  `inequalities/transformations.cpp:466-530` (`absolute_value_expansion`) **produz** sistemas `Or`,
  mas `inequalities/inequality_solve.cpp:905-1030` (`reduce_inequality_system`) só achata peças `And`
  (`flatten_piece`); uma peça `Or` cai em `atom_bound` falso → `intersection_unreadable`. `Not` e
  `Boolean` são recusados sem canal de erro distinto em `inequality.cpp`, `analysis.cpp:530-536`
  (`verify_relation` só aceita `Relation` binário) e `solver/solve.cpp:89-108` (`is_equation` só via
  `relation_kind_of`; `validate_solve_equations:2321-2330` devolve `InvalidArgument` genérico).
- **Recomendação:** ou representar peças `Or` como união de intervalos em
  `reduce_inequality_system`, ou declarar a saída de `absolute_value_expansion` terminal e dar recusa
  nomeada para `Not`/`Boolean`/`LogicalOp` em `solve`. **Teste:**
  `reduce_inequality_system({saída Or de absolute_value_expansion}, x)` → união ou recusa nomeada.

### NI-19 — `Apply`, `Piecewise`, `RootOf` com infraestrutura órfã / sem despachante — ✅ corrigido (ver §I)
- **Categoria:** F7, F8 · **Severidade:** Média · **Confiança:** Alta · **Estado:** Integração incompleta.
- **`Apply`:** zero ocorrências nos 31 arquivos de linalg/inequalities/solver/numeric; fábrica existe
  (`apply_function`, `nodes.cpp:609`) e `term_apply.cpp:131` aplica, mas `eval_node`/`sample_node`/
  `numv_evaluate_node`/`canon_polynomial` caem no fallthrough `nullopt` sem recusa nomeada.
- **`Piecewise`:** única menção no escopo é um comentário (`linear_programming.cpp:50`); todos os
  despachantes recusam por fallthrough — seguro, exceto pelo abort de NI-01. `integrate` não tem
  análogo de `abs_split_definite` para `Piecewise` (sempre `Unevaluated`); `differentiate` idem.
- **`RootOf`:** `root_of_parts`/`root_of_degree`/`compare_root_of_families` (`solve_detail.cpp:959-1030`,
  `solve_detail.hpp:177-228`) têm **zero chamadores** no repo; o comentário de `solve.cpp:23` promete
  “classificação REAL de RootOf (Sturm)” inexistente; `solver/algebraic.cpp:137-145` reconhece só
  `Pow(q, 1/n)`. `solve` publica `root_of(p, k)` apenas como forma formal (`root_object_set:220-235`).
- **Recomendação:** pinar recusas nomeadas primeiro (`ApplyNotSupported`, `PiecewiseNotSupported`);
  ligar `compare_root_of_families` ao dedup ou remover a unidade e corrigir o comentário. Não
  implementar `Piecewise`/`Apply` em solvers sem decisão do dono.

### NI-20 — Invariantes fracos de binder e `is_valid_properties` aceita `Evaluatable` para `Inactive` — ✅ corrigido (ver §I)
- **Categoria:** F1, F4, F9 · **Severidade:** Média-Baixa · **Confiança:** Alta · **Estado:** Omissão.
- **Funções:** `node_invariants.cpp:38-92` verifica aridade, não forma: `Piecewise` só `arity >= 2`
  (sem paridade condição/valor); `Derivative` só exige `List` (ordens não validadas); `Sum/Product`
  só exigem `List` de 3 (índice não exigido `Symbol`); `Integral/Series` não exigem variável `Symbol`
  nem ordem racional; `LogicalOp And/Or` aceita aridade 1; `Lambda/Apply` só `arity >= 1` (parâmetros
  não exigidos `Symbol`); `Matrix` vazia passa. `rebuild()` (`nodes.cpp:64-68`) não chama
  `node_invariants_hold` (só `deserialize` chama). `node_descriptor.cpp:86-89` proíbe `Evaluatable`
  só para `Lambda`/`Hold`, omitindo `Inactive` (cuja tabela é só `HasChildren`).
- **Consequência:** nós malformados de binder entram por `rebuild` e caem no fallback genérico de
  NI-08/NI-09. **Recomendação:** endurecer invariantes de binder; chamar `node_invariants_hold` em
  `rebuild()` ou documentá-lo como escape sem checagem; acrescentar `Inactive` à proibição.
  **Teste:** `node_invariants_hold(rebuild(Sum, {x, list({1, 0, 10})}))` deve ser `false`;
  `is_valid_properties(Inactive, HasChildren|Evaluatable)` deve ser `false`.

### NI-21 — `Fn` vs `Lambda` vs `Apply`: `head`, definições, padrões e beta só parciais — ✅ corrigido (ver §I)
- **Categoria:** F1, F10 · **Severidade:** Baixa-Média · **Confiança:** Alta · **Estado:** Especialização
  legítima (parcial) + omissão menor.
- **Funções:** `head()` (`head.cpp:61-78`): `Fn → functional(nó inteiro)`, `Apply → functional(arg0)`,
  `Lambda → structural` — `head(Lambda)` difere de `head(Apply(Lambda, …))` sem justificativa no
  doc-comment. `subject_of` (`definitions.cpp:26-42`) e `head_identifier` (`patterns.cpp:234-…`) só
  aceitam `Symbol/Constant/Fn` com identidade — `headed(Identifier{"add"}, …)` **nunca** casa,
  silenciosamente. `beta_once` (`term_apply.cpp:131-142`) só reduz cabeça `Lambda` direta; aplicação
  parcial é gap documentado em `term_apply.hpp`.
- **Recomendação:** documentar a distinção (Fn = função conhecida/custom; Lambda = definição; Apply =
  aplicação genérica) e ou estender `head_identifier` para cabeças estruturais ou rejeitar `headed()`
  com nomes não-identificadores na fábrica. **Teste:** `match(add({x, 1}), headed("add", …))` —
  hoje `false`; ou factory rejeitando o nome.

### NI-22 — Documentação diverge do código; `docs/nodes.md` deletado e contraditório no HEAD — ✅ corrigido (ver §I)
- **Categoria:** F4, F10 · **Severidade:** Baixa · **Confiança:** Alta · **Estado:** Problema documental.
- **Evidências:** `docs/architecture/algorithm_support_matrix.md` afirma `Apply`/`Matrix`/`Calculus`/
  `Logic` como `Implemented`/`Genérico` e `Hold` como “Preserved (não desce)” — contradito por NI-15
  e pelo zero hits de `Calculus`/`Matrix`/`Logic` em `num_detail`/`transcendent`; nenhuma verificação
  automatizada sustenta a matriz. `docs/architecture/bound_variables.md` omite `Limit`/`RootOf` e afirma
  substituição capture-avoiding em geral (só `Lambda` em `structural.cpp`). `docs/nodes.md` (HEAD)
  contém duas seções incompatíveis (linha 726: “`Node::type` permanece `NodeType`”; linha 761:
  “`Node::type` é `NodeIdentity`”) e está deletado no working tree. `docs/switch_audit.md` é pré-migração
  (`ea41615b`, 2026-12-25, cita enum `NodeType` inexistente). `esp32/repl_cardputer_slim/.../expression.hpp:29`
  ainda usa `enum class NodeType` plano — a cópia embarcada não foi migrada. `format::dump`
  (`format.cpp:294-420`) não tem `else` terminal (identidade inválida/reservada construída manualmente
  imprime string vazia); `Integral` imprime `"intg"` vs `node_subtype_name` nos demais Calculus.
- **Recomendação:** restaurar `docs/nodes.md` do HEAD removendo a seção contraditória ou substituí-lo
  por índice; alinhar a matriz e `bound_variables.md` ao código (ou vice-versa); refazer o
  `switch_audit` pós-migração; versionar `nodes_passo2.md`/`nodes_audit.md`.

### NI-23 — Assimetrias de capacidade conservadoras (não-soundness): sinal, `Complex` em `canon_rational_form`, `expand_all`, `Integral` arity 4 — ✅ corrigido (ver §I)
- **Categoria:** F1, F3 · **Severidade:** Baixa-Média · **Confiança:** Alta · **Estado:** Especialização
  legítima conservadora / capacidade ausente.
- **`sign_of`** (`inequalities/analysis.cpp:463-464`): `Approximate` e `Constant` π/e caem em
  `Unknown`, embora `eval_double` (mesmo arquivo) decida ambos; `Pow` só decide expoente `1/2` ou
  inteiro — `x^(1/3)`, `x^(2/3)` são `Unknown`.
- **`canon_rational_form`** (`poly_canon.cpp:1323`): `rat_of` sem ramo `Complex`, embora
  `canon_polynomial` decompõe `Complex(a, b)` racionais em `a + b·I` — `rational_reduce` recusa o que
  `expand`/`factor` aceitam.
- **`expand_all`** (`expand.cpp:63,131,187`): trata só `Add/Mul/Pow` (+folhas), embora o cabeçalho
  prometa “todas as subestruturas”; `expand_all(sin((x+1)²))` e `expand_all(list(...))` ficam intactos.
- **`differentiate` de `Integral` arity 4**: só a indefinida (arity 2) tem FTC; a definida cai em
  `nullopt` — `d/dx ∫_a^b f(x) dx = 0` (x fora dos limites) e Leibniz `−f(a)`/`f(b)` não têm canal.
- **Recomendação:** decidir sinal de `Approximate` por `numeric_payload()` e de `Constant` π/e;
  espelhar o ramo `Complex` em `rat_of`; corrigir a promessa de `expand_all`; implementar FTC/Leibniz
  para arity 4 reusando `mentions_symbol`.

### NI-24 — Coletas de símbolos não binder-aware e bordas `Rational`-only no solver numérico — ✅ corrigido (ver §I)
- **Categoria:** F1, F9 · **Severidade:** Baixa · **Confiança:** Alta · **Estado:** Especialização
  conservadora (segura).
- **Funções:** `free_symbol_ids` (`numeric/num_detail.cpp:1024-1035`, via `collect_symbol_nodes`),
  `collect_symbol_leaves` (`ode_classify.cpp`), `collect_ids` (`ode_common.cpp:33-42`) contam
  parâmetros de `Lambda` e índices de `Sum/Product`/`Integral` como livres — só recusa (ex.:
  `coordinate_variable` em `solver/numeric.cpp:83-92`) ou avança o gerador de constantes frescas
  (nunca captura). `mentions` (plano, `ast_args.cpp:161-167`) é usado em `solve`, `trig_solve`,
  `inequalities/transformations`, `linear_form` — sobre-aproximação segura. `bracketed_root`/
  `definite_integral` (`solver/numeric.cpp:168-214`) exigem `try_rational()` nas bordas — `Approximate`
  é recusado embora `n_integrate` aceitasse; `n_value` ignora `digits` (correto — erro zero — mas o
  parâmetro é enganoso).
- **Recomendação:** migrar as três coletas para `free_symbols_of`/`mentions_symbol`; aceitar
  `Approximate` nas bordas ou documentar o gate `Rational`-only. **Teste:** equação `Lambda(x, x) == 0`
  deve ser recusada por ausência (não por ambiguidade de símbolos).

## F. Especializações justificadas (diferenças de tratamento corretas — verificadas)

1. **Fundação genérica** (C/D): `expr_equal`/`hash`/`order`/`Node` copy/`rebuild_node`/`format`/
   `serialization`/`node_invariants` (cobertura) tratam os 27 tipos uniformemente; o payload é
   discriminado exatamente nos 7 tipos com campo escalar. `Derivative` sem ligante é correto (ordens
   são uma `List`, não variável ligada). `Complex` tem filhos e não é folha — tratado como tal em
   `node_properties`/`node_invariants`.
2. **Reservados bloqueados**: `Quantum.*`, `Tensor`, `SpecialFunction` nunca são construídos
   (`new_node` exige `is_constructible_identity`, `node_build.cpp:87`; `serialization.cpp:178`);
   `getNodeProperties` devolve `None`. `Gamma`/`Beta`/`Zeta` vivem em `FnKind` por decisão
   documentada em `numeric_node.hpp` — não é omissão. O enum local `SpecialFunction` em
   `ode_exact.hpp:207` é `custom_function` → nó `Fn`, não `Numeric::SpecialFunction`.
3. **Domínio polinomial exato ℚ** (`poly_canon`, `groebner`): só `Rational`, `Symbol`/`Constant`/`Fn`
   (átomos), `Complex` com partes racionais, `Add/Mul/Pow` inteiro não-negativo. Rejeita
   `Approximate`, `Extended`, `Lambda/Apply/Hold/List/Derivative/Piecewise/Inactive/RootOf` — correto.
4. **Comutatividade/associatividade**: `NodeProperties` marca só `Add` como `Commutative|Associative`
   e `Mul` só `Associative` (`node_properties.cpp`); `canon_flatten` achata só o head indicado;
   distribuição `Mul` sobre `Add` é identidade de anel (válida também para matrizes).
5. **Domínios de expoente**: `poly_pow` exige `Nonzero(base)` para `x⁰` (DEC-09=A); `fold_pow` só
   dobra torre com expoente externo inteiro; `fold_same_base_powers` exige `positive(base)` só para
   expoentes fracionários (BUG-21 guardado); `trig power_tree` exige `positive` ou expoente inteiro.
6. **Trig/hiperbólico**: adição só para `kTrigExpansionMates` (catálogo único); ângulo-duplo só para
   expoentes pares ≥ 2 de `Sin/Cos/Sinh/Cosh`; `exp_to_trig` exige coeficiente exatamente `1/2`.
7. **Condicionais sob hipóteses**: `log_decomposition` exige `positive(fator)`; composições inversas
   exigem faixa do ramo principal; `log(exp x)` exige `real(x)`, `exp(log x)` exige `positive(x)`.
8. **`n_evaluate` como avaliação exata**: desce só `Add/Mul/Pow/Fn/Complex` (e promove a
   `Approximate` só quando unavoidable, `structural.cpp:573`); `Constant` π/e permanecem intactas
   (sem valor conhecido no núcleo). Legítimo — o UB de NI-02 foi corrigido (`return expression;`).
9. **Camadas exato/aproximado**: `linalg` rápido `Rational`-literal → paramétrico `canon_polynomial`
   → ausência; `eigen` recusa entradas não-racionais no grau ≥3. `eval_exact` só avalia `Sin/Cos/Tan`
   em múltiplos racionais de π; `eval_double` avalia 12 `FnKind` via tabela — domínios diferentes,
   justificados localmente.
10. **`solve` recusa `Or`/`Not`/`Boolean` como equação** é defensável (o chamador pré-separa
    conjunções, `solve.cpp:2390-2404`), e a recusa agora é nomeada (`NotSupported` — NI-18); `LogicalOp`/`Boolean`
    são `NA` por desenho em `linear_programming` (sentidos são enum `ConstraintSense`, não nós `Logic`).
11. **História**: a migração `74d75048` foi de representação/despacho (150 arquivos); os fixes de
    binder (`02b11f50`, `7e2e2c4d`) corrigiram apenas `substitute`/`mentions_symbol`/`free_symbols` —
    as cópias locais (NI-05/NI-07) e as recursões de `ode_classify` (NI-01) foram geradas já na forma
    defeituosa e nunca migradas. `395860d0` corrigiu 10 fallthroughs, mas a varredura foi por
    `switch`, não por retorno faltante em cadeias `if/else-if` (NI-02/NI-03).

## G. Plano de correção priorizado

Ordem por risco (não por facilidade). Nenhuma correção exige novos `NodeTypes`.

| # | Ocorrência | Ação | Status (worktree, §I) |
|---|---|---|---|
| 1 | NI-01, NI-03 | Retorno final em `ode_classify_fold_disguises`/`_distribute` e `special_derivative` (preservar/`nullopt`) | ✅ Feito (cenários dedicados + ASan/UBSan limpos) |
| 2 | NI-02 | `return expression;` em `eval_numeric_node` | ✅ Feito (teste na suíte; ASan/UBSan limpos) |
| 3 | NI-04 | `rebuild` → `rebuild_node` nos 3 sítios (+ `fold_rational_constants`, `rewrite_with_hypotheses`) | ✅ Feito |
| 4 | NI-05/06/07/08 | Unificar a tabela de binders em `internal/` (Lambda, Sum/Product, Integral, Series, **Limit**, RootOf) com renomeação alfa; salvar/restaurar `bindings` em `subst_lambda` | ✅ Feito (`src/internal/binders.hpp`; testes de beta/`subst_var`/`eval_at`) |
| 5 | NI-12, NI-13, NI-14 | `linear_form`: flag de não-linearidade; `extended_pow_value`: zero primeiro; `parse_pow`: parsear base no `n == 0` | ✅ Feito (testes diretos de NI-12/13/14) |
| 6 | NI-11 | `Complex` fora do balde de constantes em `diff_core`; derivar por componentes | ✅ Feito (+ Leibniz arity 4, NI-23) |
| 7 | NI-09 | `RootOf` como escopo ligado/opaco em `free_symbols`/`substitute`/`alpha` | ✅ Feito (incl. `HasBoundVars`) |
| 8 | NI-15 | Decidir política `HoldKind`/`Inactive` e implementar guarda central (começar por `walk`/`simplify_recursive`) | ✅ Refino `HoldFirst`/`HoldRest` em `walk`/`simplify`/`candidate_impl` |
| 9 | NI-10, NI-20 | `node_category` exaustiva; endurecer invariantes de binder; `Inactive` proibido de `Evaluatable` | ✅ Feito (incl. aridade `LogicalOp`, `Matrix` vazia, `rebuild` documentado) |
| 10 | NI-16, NI-17 | `integrate_definite`: auditar `[min,max]`; `Sum/Product`: rota `−∞`, duplicata em `evaluate_sum_multi` | ✅ Feito (teto único `kDirectRangeCap` unifica os caps) |
| 11 | NI-18, NI-19 | `Or` → união de intervalos ou recusa nomeada; pinar recusas de `Apply`/`Piecewise`; ligar ou remover `compare_root_of_families` | ✅ Feito (`Or` união, recusas nomeadas, `compare_root_of_families` ligado) |
| 12 | NI-21, NI-23, NI-24 | Documentar `head`/`Apply`/`expand_all`; `sign_of`/`rat_of` completude; coletas binder-aware | ✅ Feito (coletas binder-aware; `expand_all` documentado) |
| 13 | NI-22 | Restaurar `docs/nodes.md` sem seção contraditória; alinhar matriz/bound_variables; refazer `switch_audit` | ✅ Docs alinhados; contagem de `switch` (178) e `format::dump` `else` atualizados |

## H. Lacunas de testes — restantes (2026-12-26, após segunda rodada)

A suíte nova (`tests/node_identity_intrafamiliar_test.cpp`, **17 cenários**) cobre: `Limit` em
`free_symbols`/`mentions`/`alpha`/`substitute` (NI-08), `RootOf` opaco (NI-09), captura em
`substitute` de `Sum`/`Integral` (NI-06), `Hold`/`Inactive` em `substitute` (NI-15),
`node_category` parametrizado sobre `all_node_descriptors()` e `n_evaluate` sem UB (NI-10/NI-02),
`differentiate(Complex)` e Leibniz arity 4 (NI-11/NI-23), `Sum` com inferior `−∞` e duplicata em
`evaluate_sum_multi` (NI-17), bordas invertidas em `integrate_definite` (NI-16), `Or` em
`reduce_inequality_system`, parse de `Or` aninhado e recusa `NotSupported` de `Not`/`Boolean` em
`solve` (NI-18), `sign_of` (Approximate/`x^(1/3)`/`x^(2/3)`) (NI-23), `groebner(sin(x)^0)` (NI-14),
bordas `Approximate` em `definite_integral` (NI-24), `Hold`/`HoldFirst`/`HoldRest` em
`simplify`/`transform`/`piecewise_expand`/`substitute` (NI-15), `classify_ode_equation` com
`Piecewise` aninhado e `special_derivative` (NI-01/NI-03), beta e `subst_var`/`eval_at` com
binders (NI-05/NI-07), `linear_form` grau > 1 e `extended_pow_value(±∞, 0)` (NI-12/NI-13),
`n_value(Apply/Piecewise)` nomeado, `compare_root_of_families` e ausência de `integrate`/`differentiate`
de `Piecewise` (NI-19), `head`/`headed` estrutural (NI-21).

Verificação sob sanitizer: `symmath_contract_core` compilado com ASan+UBSan
(`-fno-sanitize-recover=all`) — 25 suítes, 3857 verificações, 0 falhas.

**Fechados na rodada final (2026-12-26):** `Product` alfa/`substitute`, `rat_of(Complex)` via
`canon_rational_form`, `HoldFirst`/`HoldRest` nas 5 árvores trigonométricas
(`trig_reduce`/`trig_expand`/`trig_to_exp`/`exp_to_trig`/`power_expand`), gerador de
`core_property_audit_test.cpp` expandido de 12 para 20 casos (incl. `Limit`/`RootOf`/`LogicalOp::Or`/
`Matrix`/`Piecewise`/`Inactive`/`Apply`/`Derivative`) e cenário `matriz_de_suporte_pontos_chave`
verificando pontualmente claims da `algorithm_support_matrix.md`.

**Ainda pendentes (decisões, não código):** `esp32/` ainda em `NodeType` (cópia embarcada — D-15, congelada);
`docs/nodes_passo2.md`/`docs/nodes_audit.md` versionados em `00ff144b` (D-16 fechada).

## I. Status pós-correção (worktree, 2026-12-26)

Legenda: ✅ feito · ⚠️ parcial · ⏳ pendente. Evidência = sítio alterado no worktree (não commitado
sobre `395860d0`); “teste” = cenário em `tests/node_identity_intrafamiliar_test.cpp`.

| NI | Status | Feito | Resíduo pendente |
|---|---|---|---|
| NI-01 | ✅ | `ode_classify_fold_disguises`: `node.is_null()` → `rebuild_node(e, rebuilt)` (nunca propagar nulo); teste `classify_ode_equation(D2 − Piecewise)` classifica sem abort + ASan/UBSan limpos | — |
| NI-02 | ✅ | `return expression;` final em `eval_numeric_node` (`structural.cpp`); ASan/UBSan limpos na suíte | — |
| NI-03 | ✅ | Retorno final em `ode_classify_distribute` (`return e;`) e `special_derivative` (`return std::nullopt;`); teste `special_derivative(Complex)` = nullopt, `sin` = `cos` | — |
| NI-04 | ✅ | `rebuild` → `rebuild_node` em `solve::replace_variable_node`, `ode_exact::{normalize_powers, unfold_exp_of_logs, fold_rational_constants}` e `simplify::rewrite_with_hypotheses` | — |
| NI-05 | ✅ | `term_apply`: `subst_calculus_binder` via `binders.hpp` + salvar/restaurar `ctx.bindings` em `subst_lambda`/`subst_calculus_binder`; teste beta(λx. `Sum_{x=0..1}(x)`, 5) preserva o ligante | — |
| NI-06 | ✅ | `structural::replace_deep`: renomeação alfa de binder quando `to` contém o ligante livremente; `Hold`/`Inactive`/`RootOf` não descem | — |
| NI-07 | ✅ | `arith_fold::subst_node` (`calc_detail::subst_var`): binders via `binders.hpp`, `Hold`/`Inactive`/`RootOf` opacos; testes `subst_var`/`eval_at` preservam `Sum_{k=0..n}(k)` | — |
| NI-08 | ✅ | Fábricas `limit_term`/`is_limit`; `Limit` em `binders.hpp`, `free_symbols`, `ast_args::binder_of`, `alpha_impl`; invariante exige variável `Symbol` | — |
| NI-09 | ✅ | `RootOf` opaco em `free_symbols`, `structural`, `term_apply`, `arith_fold`, `ast_args::mentions_symbol_bound`/`has_free_symbol_bound` e `alpha_impl` (só o índice conta); `HasBoundVars` de `RootOf` em `node_properties.cpp` + `is_valid_properties` | — |
| NI-10 | ✅ | `node_category` exaustiva sobre as 27 construtíveis (reservado/inválido → `Atom` documentado); teste parametrizado sobre `all_node_descriptors()` | — |
| NI-11 | ✅ | `diff_core`: `Complex` derivada componente a componente (constante colapsa em `0`) | — |
| NI-12 | ✅ | `linear_form::decompose`: flag `out_of_linear` → `nullopt` (grau > 1 nunca descartado em silêncio); testes diretos `(x+1)·x` → nullopt, `2·(x+3)` → 2x+6 | — |
| NI-13 | ✅ | `extended_pow_value`: `exponent.is_zero()` → `1` no topo; testes diretos `(±∞)^0` = 1 | — |
| NI-14 | ✅ | `groebner::parse_pow`: `parse_poly` da base **antes** do atalho `n == 0` | — |
| NI-15 | ✅ | Política refinada: `HoldAll`/`Inactive` nunca descem; `HoldFirst`/`HoldRest` descem só nas posições avaliadas (`src/internal/hold_scope.hpp`, em `walk`, `simplify_recursive`, `candidate_impl` e nas 5 árvores trigonométricas). `piecewise_expand`, `replace_deep`, `term_apply`, `arith_fold` seguem conservadores (não descem) | — |
| NI-16 | ✅ | `integrate_definite`: `pole_gate_publication` e `abs_split_definite` recebem `[min, max]`; FTC mantém as bordas originais | — |
| NI-17 | ✅ | Inferior `−∞` preservado em `evaluate_sum`/`evaluate_product`; `evaluate_sum_multi` rejeita índice duplicado (`InvalidArgument`); teto único `kDirectRangeCap` (64) para o fallback direto de `Sum` e `Product` | — |
| NI-18 | ✅ | `reduce_inequality_system` consome peças `Or` como união de intervalos (`flatten_pieces` + expansão de `Or`); `system_from_expression` achata aninhamento do mesmo operador; `solve` recusa `LogicalOp`/`Boolean` como equação com `NotSupported` (distinto de `InvalidArgument`) | — |
| NI-19 | ✅ | `compare_root_of_families` ligado ao dedup de `RootOf` em `ordered_merge` (`solve.cpp`); `n_value(Apply/Piecewise)` com recusas nomeadas `ApplyNotSupported`/`PiecewiseNotSupported`; ausência de `integrate`/`differentiate` de `Piecewise` pinada em teste | `integrate`/`differentiate` de `Piecewise`/`Apply` em solvers não implementados (decisão mantida: pinar recusas primeiro) |
| NI-20 | ✅ | Invariantes endurecidos: `Lambda` (parâmetros `Symbol`), `Derivative` (ordens inteiras ≥ 0), `Integral`/`Limit`/`Series` (variável `Symbol`; ordem `Series` inteira ≥ 0), `Sum`/`Product` (índice `Symbol`); `Inactive` proibido de `Evaluatable`; `LogicalOp` `And`/`Or` exigem aridade ≥ 2; `Matrix` vazia rejeitada; `Piecewise` `arity >= 2` já é suficiente (pares + `otherwise` opcional, forma não ambígua); `rebuild()` documentado como escape hatch sem checagem (checagem vive em `deserialize_expression`) | — |
| NI-21 | ✅ | Documentado e testado: `head(Lambda)` é `Structural` vs `head(Apply(Lambda))` é `Functional`; `headed("add", …)` casa cabeças estruturais por nome de subtipo no casamento (sem tocar `head_identifier`, usado por `head_swap`); `beta_once` parcial já documentado em `term_apply.hpp` | — |
| NI-22 | ✅ | `docs/nodes.md` sem a seção contraditória; `algorithm_support_matrix.md`/`bound_variables.md`/`node_properties.md` alinhados; `switch_audit.md` com nota pós-migração (178 `switch` em `src/`+`include/`); `format::dump` com `else` terminal rotulado; `Integral` mantém `intg` (rótulo canônico do `format()`, roundtrip testado) | `esp32/` ainda `NodeType` (cópia embarcada, fora do escopo); `nodes_passo2.md`/`nodes_audit.md` versionados em `00ff144b` (D-16 fechada) |
| NI-23 | ✅ | `sign_of`: `Approximate` por `numeric_payload()` e `π`/`e` positivos; `Pow` racional p/q (p par → `NonNegative`); `rat_of`: ramo `Complex` espelhando `canon_polynomial` (teste via `canon_rational_form`); `differentiate` de `Integral` arity 4 (FTC/Leibniz); `collect_ids`/`collect_symbol_leaves` migradas para `free_symbols_of` (binder-aware); `expand_all` documentado como Add/Mul/Pow (`expand.hpp`) | `n_value` ignora `digits` (correto — erro zero) |
| NI-24 | ✅ | `free_symbol_ids` migrada para `free_symbols_of` (binder-aware); bordas `Approximate` aceitas em `solver::definite_integral` e `numeric::digitize_bound`; `collect_ids` e `collect_symbol_leaves` migradas para `free_symbols_of` | — |

Nenhum `NodeType`/`NodeIdentity` novo foi criado. Fallthroughs adicionais da mesma classe (fora dos 24,
corrigidos no mesmo passe): retornos finais em `ode_exact::fold_same_base_powers`,
`vector_geometry::rational_tree_value`, `num_detail::sample_node`.

*Fim. A investigação pré-correção está nas seções A–H; o estado atual está no §I e é worktree, não commit.*
