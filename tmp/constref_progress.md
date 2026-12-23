# constref_progress — auditoria de cópias desnecessárias em assinaturas (missão const-ref-audit)

Data: dez/2026 · Branch: v2 · Commits: `210610a` (Head::functional), `626932c` (exact_power),
`ac65a4d` (operator- unário). Ferramenta de varredura: `tmp/audit_constref.py` / `_2` / `_3`
(regex multilinha sobre include/symmath/**/*.hpp + src/**/*.hpp internos). Sondas:
`tmp/cr_probe.cpp` (micro-loop dos 3 sites + pins de ambiguidade), harness `tmp/alloc_bench.cpp`.

## Classificação COMPLETA dos sítios por valor encontrados

| Sítio | Assinatura atual | Veredito | Justificativa |
|---|---|---|---|
| core/head.hpp:28 | `Head::functional(Expression)` | **[CONVERTER] → feito (210610a)** | Único consumidor é `head()` (lvalue-only, mesmo TU); corpo copiava param + movia para membro. const& elimina o par atômico de refcount por chamada. Medido: 200k×(head(Fn)+head(Apply)) 33,5ms → 28,8–29,4ms (~13% do micro-loop). |
| numeric/num_detail.hpp:58 | `exact_power(Rational base, long long)` | **[CONVERTER] → feito (626932c)** | Corpo só LÊ a base (`numerator()/denominator()` já devolvem cópias próprias). Por valor, cada chamada com lvalue copiava o Rational inteiro — com limbs >64 bits isso aloca 2 blocos heap por chamada. Medido: W_roots_grau10 **−144 alocações, −1152 B de churn**, golden idêntico. |
| core/expression.hpp:359 | `operator-(Expression a)` unário | **[CONVERTER] → feito (ac65a4d)** | Argumento é consumido dentro de `make_mul({number(-1), a})`; const& copia direto da origem (lvalue: −1 copia+destruição; rvalue: param nem materializa — nunca pior). Pins de ambiguidade explícitos no probe (ver §Ambiguidades). |
| core/expression.hpp:358 | `operator+(Expression a)` unário | **[VOLUME-OK]** | MOVE-SINK puro (`return a;`). Pass-by-value casa rvalue direto no retorno sem refcount atômico; const& SERIA PIOR (copia onde hoje há dois steals de ponteiro). Razão registrada no header. |
| core/numeric_facade.hpp:40,45 | `NumericValue(Rational)`, `NumericValue::rational(Rational)` | **[NUMERICVALUE-CUIDADO] mantido por valor** | É o ctors IMPLÍCITO documentado da promoção Integer⊂Rational→variant; pass-by-value + `std::move` para o variant é o desenho declarado no header ([F6]). Migrar quebraria resolução de sobrecarga nos laços de promoção (risco real mapeado na missão) e tocaria pins. |
| core/interval.hpp:33 | `RationalInterval::build(Rational, Rational)` | **[VOLUME-OK]** | Param é MOVIDO para os membros (`std::move`); contagem de construções idêntica à forma const&+copia para lvalues, melhor para rvalues. Zero ganho. |
| core/integer.hpp:142 | `gcd(Integer a, Integer b)` (friend) | **[VOLUME-OK]** | Parâmetros são ACUMULADORES do loop Euclides (`a = b; b = rest;`) — mutáveis por necessidade; const& exigiria cópias locais anyway. Integer=24B trivial-copiável. |
| engine/rules.hpp:38 | `RuleResult::produced(Expression value)` | **[VOLUME-OK]** | Inline move-sink (`result.expression = std::move(value)`); chamadas em rules.cpp passam rvalues (`(*kept)[0]`, `make_add(...)`) — conversão custaria mais. |
| engine/patterns.hpp:73,77 | `conditional(Pattern inner,...)`, `optional(Pattern inner, Expression fallback)` | **[VOLUME-OK]** | Fábricas puras que MOVEM ambos para dentro do Pattern retornados; uso típico é com rvalues construídos na chamada. |
| engine/patterns.hpp:120 | `MatchResult::bind(Identifier, Expression)` (privado) | **[VOLUME-OK]** | `bindings_.emplace_back(std::move(name), std::move(value))` — source de move interno. |
| engine/definitions.hpp:40,43 | `rule_immediate/rule_delayed(..., Pattern left, ...)` | **[VOLUME-OK]** | Pattern (~80B, vector+function) movido para o RewriteRule; todos os callers reais (tests/examples) passam rvalues `any()`, `variable(id)`. |
| engine/rules.hpp:56, core/assumptions.hpp:46, core/attributes.hpp:33 | ctors `explicit ...(std::vector<X>)` | **[VOLUME-OK]** | `std::move(items)` direto para o membro — padrão canônico sink. |
| core/expression.hpp:143 | `explicit Expression(NodePtr node)` [ROM-01 C] | **[VOLUME-OK]** | Move para `node_` fora de linha; conversão violaria o registro ROM-01. |
| internal/trace.hpp:55 | `trace_record(std::string stage, ..., std::string note)` | **[VOLUME-OK]** | Diagnostic-only (compilado OUT no perfil shipped); strings movidas para TraceStep. Strings aqui são borda declarada (política de strings: guard verde). |
| head.hpp:26 / patterns.hpp:71 | `symbolic(Identifier)`, `variable(Identifier name)` | **[VALOR-PEQUENO-OK]** | Identifier ≈ 8 B (token+origin), trivial-copiável; cópia custa menos que indireção. |
| integer.hpp enums/fábricas | `Attribute`, `NodeType`, `FnKind`, `HoldKind` etc. por valor | **[ENUM-OK]** | Enums de 4 B — fora do escopo. |
| restante dos 60 headers públicos | — | já const&/initializer_list | make_add/make_mul/pow/sin/cond_*/piecewise/substitute/hold/lambda... todos `const Expression&` ou views. Superfície pública já varrida antes desta missão. |

Sítios AUDIADOS E LIMPOS (nada por valor de tipos pesados): algebra/{expand,factor,polynomial,simplify,structural,trigonometric}, calculus/* (salvo nada), solver/*, linalg/*, numeric/{integrate,ode,optimize}, core/{format,equivalence,complexity,failure*,identifier*,index,interval(acessórios),trap}, engine/{composition,limits,status,traversal}, symmath.hpp. Headers internos src/**/*.hpp: só os 3 acima (trace.hpp, num_detail.hpp).

## Ambiguidades testadas explicitamente (probe tmp/cr_probe.cpp, bloco pins)

`static_assert`s de `decltype` provam pós-conversão: `-e` (lvalue) e `-symbol("y")` (rvalue) →
`Expression` (unário); `5 - e` e `e - 5` continuam os binários mistos long-long; `+e` continua o
unário por valor; o ctor implícito `NumericValue nv = Rational(3,2)` segue resolvendo sem desvio
para nenhum overload de operador. Resultado: `pins-ambiguidade OK`. Nenhum overload novo entrou
em conflito porque a conversão REMOVE uma forma por valor sem criar caminhos de conversão User-Defined.

## Medições antes/depois (-O2, harness tmp/alloc_bench.cpp; tabelas tmp/table_before.txt / tmp/table_after.txt)

| Workload | pico B antes→depois | churn B antes→depois | alocs antes→depois | nós |
|---|---|---|---|---|
| W_expand_n192 | 144492 → 144492 | 3928851 → 3928851 | 208512 → 208512 | 1918 |
| W_expand_n384 | 308484 → 308484 | 26449596 → 26449596 | 878009 → 878009 | 17 |
| W_ode_lin2_familia | 16351 → 16351 | 406785 → 406785 | 10287 → 10287 | 16 |
| W_integrate_racional | 9910 → 9910 | 155389 → 155389 | 3709 → 3709 | 5 |
| W_factor_grau5 | 6766 → 6766 | 32447 → 32447 | 507 → 507 | 11 |
| W_simplify_racional | 5486 → 5486 | 37245 → 37245 | 802 → 802 | 0 |
| **W_roots_grau10** | 8118 → 8118 | **2954994 → 2953842 (−1152 B)** | **103955 → 103811 (−144)** | 0 |

Churn/alocs IDÊNTICOS em todos menos roots (onde 626932c elimina exatamente os pares heap de
limbs>64b das cópias de base em `exact_power`). Tempos não confiáveis nesta janela (agents irmãos
recompilando build/ em paralelo — variância de 2× observada entre execuções idênticas); o signal
robusto é churn/alocs + o micro-loop dedicado do probe (head: −13%; unary-minus/exact_power
dominados por aritmética Integer::pow, ganho fica nas alocações acima).

Golden byte-a-byte: `diff tmp/golden_cr_before.log tmp/golden_cr_r{1,2,3}.log` = IDÊNTICO nos três commits.

## Estado das suítes após cada commit

- 210610a: raiz 17/17 ✓ · ui/build-adapter 68/68 ✓ · check_internal_strings ✓
- 626932c: raiz 17/17 ✓ · ui/build-adapter 68/68 ✓ · guard ✓
- ac65a4d: raiz 17/17 ✓ · ui: 1 falha (`test_regressions_c45:300`) ATRIBUÍDA ao WIP não-commitado
  de `ftc-support` (FTC muda ∫log(x){x,a,b} de NOT_SUPPORTED para resolvido; ele está editando
  ui/adapter+session.c sem commit) — reproduzível sem minhas mudanças; avisado via agent_send.

## Fase 2 — funções INTERNAS (.cpp, namespace anônimo/file-local)

Varredura com mini-parser de listas de parâmetros (só assinaturas, não variáveis locais):
53 sítios por valor em src/**/*.cpp (`tmp/cr_cpp_scan.txt`). Migrações executadas:

| Commit | Sítios | Ganho |
|---|---|---|
| `79ebabe` calculus/diff_detail.cpp | `rational_minus_one(const Rational&)`, `collapse_add/collapse_mul/sum_terms(const vector<Expression>&)` | caminho quente de differentiate (tidy recursivo chama collapse_* por nó Add/Mul); cópia profunda do vector por chamada eliminada |
| `456dddc` calculus/calc_detail.cpp | `fold_sum/fold_product/merge_exp_factors(const vector<Expression>&)` | folds de normalize só-liam o vector; callers lvalue (flatten) pagavam heap+refcounts por element |
| `66f99f9` algebra | `assemble(const vector<Expression>&)` (factor.cpp), `merge_multiplicities(const vector<FactorPiece>&)` | assemble copiava o vector antes de make_mul(const&); 3 callers lvalue |
| `8967186` linalg+internal | `accumulate_folded(const Expression&)`, `rat_unit(const Rational&)` | determinante soma elemento-a-elemento sem copia+destruição do acumulado; rat_unit elimina a copia do param (emplace continua copiando uma vez) |
| `bb22239` calculus/series.cpp | `split_published(const Rational&, vector, const Assumptions&)` | deep-copy de vector<Assumption> por publicação eliminada; `parts` PERMANECE por valor (corpo o muta — sink) |

Classificação do RESTO dos 53 (nenhum migrado, todos justificados):
- **[VOLUME-OK] sinks/moves**: `make_relation` (move p/ make_fn), `RationalInterval::build`, `gcd`,
  `NumericValue` ctor/factory, `conditional/optional/bind`, `rule_immediate`, `trace_record`,
  `monic_normalize` (muta poly e o devolve), `rat_gcd` (reaproveita left/right via std::move),
  `without_complex_numbers` (erase in-place), `unique_roots`/`combine_coefficients`/`ordered_candidates`
  (callers já passam `std::move(...)` — intenção de consumo explícita; corpo lê, mas mover o param
  custa zero vs const& que ignoraria o move do caller), `collapse_terms` (erase/push_back in-place),
  `pair_for`/`dp_commit` (move p/ membro), `split_published::parts` (muta).
- **[VOLUME-OK] acumuladores numéricos mutáveis**: `bisect(lo,hi,flo)` (halving reattribui as fronteiras),
  `newton_component(start)` (semeia NewtonState), `accumulate/finite_accumulation(identity)` (seed do
  Accumulator; construção local custaria igual), `minimal_radical_form(radicand)` (cópia local mutável
  idêntica em contagem), `gcd(a,b)`.
- **Neutros (mesma contagem de construções)**: nada adicional convertido para não inflar churn de diff.
- **[ADIADO — coordenação]** `integrate.cpp::resolved(Expression primitive,...)` e
  `integ_detail.cpp::solve_linear_exact(...)`: território declarado do agente irmão `ftc-support`
  (mission FTC ativa nos mesmos arquivos);有 ganho real (uma cópia Expression / vector<Rational>) mas
  a coordenação evita conflito — avisado via agent_send; aplicar após ele terminar.

Validação da fase 2 (por commit): raiz ctest 17/17 ✓, golden alloc_bench IDÊNTICO byte-a-byte ✓,
check_internal_strings ✓, ui/build-adapter verde (75/75 na contagem atual ampliado pelos irmãos;
warnings de test_render_pretty.c são WIP de irmão, alheio a estas mudanças). Nenhum lock adicionado;
nenhum std::string novo.

## Guard

- tools/check_internal_strings.sh: verde após cada commit (nenhum std::string novo; trace.hpp
  intocado — borda diagnostic-only já catalogada).
- Nenhum lock/mutex introduzido (contrato single-thread 902a475 respeitado — nada de
  sincronização adicionado).

## [ADIADO]

Nada adiado por complexidade. Únicos não-convertidos são os classificados [VOLUME-OK]/
[NUMERICVALUE-CUIDADO] acima — cada um tem justificativa de source-de-move, acumulador,
enum pequeno ou risco de ambiguidade com ctors implícitos (NumericValue) que a própria missão
manda preservar.