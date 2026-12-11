# algebra

[![build-and-test](https://github.com/astrowar/algebra/actions/workflows/ci.yml/badge.svg)](https://github.com/astrowar/algebra/actions/workflows/ci.yml)

A prototype symbolic algebra system built with C++20.

Expressions are stored as **trees** whose leaves are exactly two kinds of terms —
`Number` and `Variable` — and whose internal nodes are **unary** or **binary**
operator applications or **function calls**. The numeric *type* (int, exact
rational, or floating-point) is a property of each `Number` **leaf**, not of
the tree: a single expression may mix kinds (e.g. `1 + 3.14`).

## Design

| Concept | Model |
| --- | --- |
| Numeric types | `algebra::NumValue` — per-leaf value: `Int` (int64), `Rational` (exact p/q), `Real` (= `double`) |
| Terms | `Number` (holds a `NumValue`) and `Variable` (a name) — the only two leaf kinds |
| Unary operators | `Neg` |
| Binary operators | `Add`, `Sub`, `Mul`, `Div`, `Pow` |
| Function application | `Apply(name, args...)` — variadic, 1+ arguments |
| Representation | `algebra::Expr` — move-only tree (`lhs`/`rhs` for binary, `args` vector for `Apply`); not templated |
| Parser | Recursive descent: `expr → term → unary → power → primary`, supports `+ - * / ^ !`, unary `-`, parens, multi-letter identifiers, function calls `f(a,b,c)`, implicit multiplication, range-checked int64 integer literals, decimal/scientific literals → Real leaves |
| Manipulations | `simplify`, `expand`, `replace`, `canonicalize` |
| Pattern matching | `match()` with metavariable bindings, `structurally_equal()` |
| Like-term matching | Canonical sorted key (`"x:1\|y:2"`) for multi-variable monomials |
| Equality engine | Tri-state `check_equality` (`Equal`/`NotEqual`/`Unknown`) under a mathematical context, domain policy, and proof tiers; exact tiers gated off Real leaves (IEEE-754). Phase 6: stable `UnknownReason` codes, one shared resource budget per request, human-readable explanations, bounded deterministic traces, replayable certificates, and an independent verifier (`verify_result`) that re-derives every certificate from the original query |
| Resource ceilings | Every unbounded-looking operation has a library ceiling, not a caller courtesy (`<algebra/limits.hpp>`): polynomial extraction 4096 monomials / degree, `expand()` 1024 monomials per power + 100 000 distribution steps, parser nesting 2000 levels. Exhausting a ceiling leaves an **equivalent** expression (an un-distributed power or product) or reports refusal — it never fabricates a conclusion. Refusals that are mathematical, not use errors, are reported, not thrown (e.g. a divisor that simplifies to zero) |
| Deep expressions | `Expr`'s destructor, `clone()`, `free_variables()` and `depth()` are iterative, so a 100 000-level tree can be built, cloned, walked and destroyed; the parser rejects over-nesting as an input error; and every value-producing entry point checks `Expr::too_deep()` (`kMaxTransformDepth` 4096) and returns the input unchanged instead of running the stack out — the passes themselves are still recursive, so depth is refused rather than supported (`TODO_ROBUSTEZ_E_HIGIENE.md` §3) |
| Condition parser | `parse_condition` — boolean conditions over expressions (Phase 7): `==`, `!=`, `<`, `<=`, `>`, `>=`, `&&`, `||`, prefix `!`, `True`/`False`, WL precedence; a `'(' boolean ')'` group is disambiguated from a `'(' expr ')'` group at the comparison level |
| Integer systems | `solve_systems` (Phase 7) — Diophantine solve over the integers: NNF + support validation, exact box derivation to a fixpoint (univariate Cauchy bound, dominant-monomial bounds, linear sign/inequality rules, Gauss-Jordan point boxes for pure-linear subsystems, disjunction pins), DFS with candidate reduction and pruning, every solution independently verified against the original condition; honest status (`Solved`/`NoSolutions`/`Indeterminate`) with stable reason codes |

### Numeric types (`NumValue`)

| Kind | Representation | Exact? |
| --- | --- | --- |
| `Int` | `int64_t` | yes |
| `Rational` | `p/q` (reduced, q > 0), fully `constexpr` | yes |
| `Real` | `double` (IEEE-754) | no |

Arithmetic **promotes** `Int < Rational < Real`; division is exact:
`Int / Int` stays `Int` when it divides evenly, otherwise becomes `Rational`
(no silent truncation). Comparison is kind-agnostic (`2 == 2/1 == 2.0`).

The exactness of leaves is what the equality engine's **exact tiers**
(canonical / polynomial / rational / elementary) require: a query containing a
`Real` leaf in the exact-arithmetic setting reports `Unknown` with a
diagnostic — a `double` constant is a machine value, not an exact real.
`Rational` supports all standard arithmetic (`+`, `-`, `*`, `/`), comparison,
unary negation, compound assignment, construction from `int`/`int64_t`, and
implicit conversion to `int`/`int64_t` (for use as exponents or degrees).
Division by zero throws `std::runtime_error`. The class is fully `constexpr`
(C++20) — rational arithmetic can run at compile time.

```cpp
#include <algebra/numeric.hpp>
#include <algebra/expr.hpp>
#include <algebra/parser.hpp>
#include <algebra/manipulation.hpp>
#include <algebra/derivative.hpp>
using namespace algebra;

Rational r{1, 3} + Rational{1, 6};   // 1/2
std::cout << r;                       // "1/2"

// Fractional coefficients in the algebra system
auto e = parse("1/2*x + 1/3*x");
auto s = simplify(std::move(e));
std::cout << s->print();              // "5/6x"

// Derivatives with exact rational constants
auto d = derivative(parse("x^3 + 1/2*x^2"), "x");
std::cout << d->print();              // "3 * x^2 + x"

// Real (double) leaves mix freely with Int leaves in one tree
auto re = parse("2.5*x + 1.5*x");
auto rs = simplify(std::move(re));
std::cout << rs->print();             // "4 * x"
```

## Layout

One concern per header, split by LAYER on disk: `src/core/<concern>/` is the
library (every transform, values and the symbol store) and `src/frontend/<concern>/` is
the boundary that owns text (parser, the text-in APIs, report/demo). Two archives come out
of it — `algebra_core` and `algebra_frontend` (which links it); `algebra` remains the union
target every existing consumer uses. `<algebra/algebra.hpp>`
pulls in the whole public API; per-concern umbrellas are marked **U**. Part headers next
to an umbrella are installed as well — they are split for compile time and include-order
clarity, not hidden — but the convention (also in `API.md`) is to include the umbrella,
not the parts. The tree below names headers by concern; on disk each
concern is a directory (`include/algebra/<concern>/<header>.hpp`).

```
include/algebra/
│
├── Core
│   ├── numeric.hpp (U)            umbrella → rational_number + num_value
│   ├── rational_number.hpp        Rational (exact p/q, fully constexpr)
│   ├── num_value.hpp              Real (= double) + NumValue (per-leaf value)
│   ├── expr.hpp (U)               Expr tree (NumValue Number leaves)
│   │   ├── expr_core              Op enum, node struct, factories
│   │   ├── expr_eval              evaluate() → NumValue
│   │   ├── expr_print             print()
│   │   └── expr_cons              ExprCons hash-consing (O(1) state identity)
│   ├── sort.hpp                   one sort body for the library (type-erased comparator)
│   ├── parser.hpp (U)             recursive-descent parser (parse)
│   │   └── parser_detail          grammar bodies
│   └── manipulation.hpp (U)       simplify + expand + replace
│       ├── simplify.hpp           bottom-up rewrite driver
│       │   └── simplify_detail    pass infrastructure
│       │       ├── simplify_term        term-level passes
│       │       ├── simplify_combine     like-term combining
│       │       ├── simplify_elementary  elementary function folding
│       │       └── simplify_pi          flatten / pi normalization
│       ├── rewrite_common.hpp     shared rewrite primitives
│       ├── expand.hpp             distribute products over sums
│       └── replace.hpp            variable substitution
│
├── Structural
│   ├── canonicalize.hpp (U)       AC canonical form
│   │   └── canonicalize_detail    passes A–E
│   ├── matching.hpp (U)           structural pattern matching
│   └── solve.hpp (U)              equation solver + solve_system (Gauss n×n)
│       ├── solve_detail           SolveResult + term classification
│       └── solve_solvers          linear / quadratic / Cardano / Ferrari
│
├── Domain analysis
│   ├── domain.hpp (U)             DomainInfo, guards, keys
│   │   ├── domain_analyze         analyze_domain
│   │   ├── domain_eval            guard evaluation
│   │   ├── domain_detail          guard internals
│   │   ├── domain_coerce          to_exact (Real-leaf gate for exact tiers)
│   │   └── domain_witness         domain counterexample search
│   ├── polynomial.hpp (U)         polynomial extraction (Phase 3)
│   │   ├── polynomial_detail      monomial representation
│   │   └── polynomial_witness     polynomial counterexample search
│   └── rational.hpp (U)           rational function form (Phase 4)
│       ├── rational_extract       numerator/denominator extraction
│       ├── rational_form          shared form helpers
│       └── rational_witness       grid counterexample search
│
├── Equality engine
│   ├── equality.hpp (U)           entry point, Phases 1–6
│   │   ├── equality_types         context, options, result + evidence
│   │   │                          types (§1–§3, §3b traces/certificates)
│   │   ├── equality_detail        context helpers, guard logic (§4)
│   │   ├── resource_budget        shared per-request budget + usage (6A)
│   │   ├── equality_poly_tier     polynomial tier (Phase 3)
│   │   ├── equality_rational_tier rational tier (Phase 4)
│   │   ├── equality_check         check_equality pipeline (§5)
│   │   ├── proof_recorder         detailed proof recorder (6C, internal)
│   │   └── proof_verify           independent certificate checker (6D)
│   └── elementary.hpp (U)         elementary functions tier (Phase 5)
│       ├── elementary_sign        context-aware sign provers (bitmask)
│       ├── elementary_rules       context rules + bounded normalize
│       └── elementary_tier        try_elementary_tier
│
├── Conditions & integer systems (Phase 7)
│   ├── condition.hpp (U)          Condition tree: atoms + And/Or/Not + True/False
│   │   └── condition_detail       NNF, negation, evaluation, printing
│   ├── parser_condition.hpp       boolean levels above the arithmetic grammar
│   │                              (pulled in by parser.hpp's bottom include)
│   └── systems.hpp (U)            solve_systems entry point + public types
│       ├── systems_normalize      NNF → conjuncts/atoms + support validation
│       ├── systems_bounds         boxes, monomial ranges, per-atom rules
│       ├── systems_linear         Gauss-Jordan point boxes, disjunct pins
│       └── systems_search         fixpoint driver + DFS + candidate reduction
│
└── derivative.hpp (U)             symbolic differentiation
    └── derivative_detail          apply_outer_derivative helper
```

## API

The canonical owner of the public surface is **`API.md`** (~2000 lines: every
signature, tier table and contract lives there). This section is the five-minute
tour only — anything duplicated here must be treated as a preview, never as a
second source of truth.

```cpp
#include <algebra/parser.hpp>
#include <algebra/manipulation.hpp>
#include <algebra/equality.hpp>
using namespace algebra;

auto s = simplify(parse("2+x+x+x*x"));
std::cout << s->print();                        // x^2 + 2x + 2

auto r = check_equality(parse("(x+1)^2"), parse("x^2+2*x+1"));
// r.status == Equal, r.method == ProofMethod::Polynomial
```

| Topic | Where it lives in `API.md` |
| --- | --- |
| Numeric types (`Rational`, `NumValue`, complex leaves) | Part I — Core numeric types |
| Parser grammar (incl. postfix `!`, implicit products) | Part I — Parser |
| simplify / expand / cancel / apart / factor | Part I — Manipulation |
| Pattern matching (structural + AC), rewrite rules | Part I — Matching, Rewrite rules |
| Solving (Cardano/Ferrari, `solve_systems` honesty statuses) | Part I — Solving, Integer systems |
| Derivative | Part I — Derivative |
| Conditions language (`parse_condition`) | Part I — Conditions |
| Equality engine: tiers, domains, witnesses | Part II — Domain analysis → Rational functions |
| Proofs: traces, certificates, explanations, budgets | Part II — Evidence & verification |

House idioms worth knowing before reading the reference:

- Numbers live on the LEAVES (`NumValue`: Int/Rational/Real/Complex) — one tree
  may mix kinds; arithmetic promotes Int < Rational < Real.
- `Unknown` is first-class everywhere: an exhausted budget or an unprovable
  guard reports `UnknownReason`/`Indeterminate`, never a fabricated verdict —
  the same honesty contract as the equality engine (`API.md` Part II).
- Include the umbrella (`<algebra/algebra.hpp>` or per-concern umbrellas marked
  **U**); part headers exist for compile time, not for direct use.

## Benchmark

The test suite includes a **30-case aggressive structural matching benchmark**
designed to stress the matcher:

| Category | Cases | What it tests |
| --- | --- | --- |
| Metavariable consistency | 1–2, 5–8, 13–14, 25–26 | Same var must bind to identical sub-trees everywhere |
| Commutativity near-misses | 4, 10, 12, 14, 18, 22, 24, 28, 30 | `x+y` vs `y+x`, `x*y` vs `y*x` must FAIL |
| Nested functions (2–5 levels) | 5–6, 11–12, 19–20, 27–28 | Deep structural agreement through function calls |
| Variadic functions (8 args) | 15–16 | Arity check + positional arg matching |
| Late failures | 2, 8, 12, 14, 20, 22, 28, 30 | Inconsistency appears only near the end of traversal |
| Multi-metavariable independence | 3, 17, 23, 29 | Two vars bind independently, cross-check at shared positions |
| Self-referential patterns | 7, 13, 29 | `a^a`, `a^2+a^2` — same var as base AND exponent |

The full suite passes via `ctest` — two binaries, organized by concern with
per-concern section files:

| Binary | Contents |
| --- | --- |
| `algebra_tests` (expression) | the expression-engine sections: evaluate, zero/one identities, constant folding, like terms, mul combining, expand, pattern matching, derivative (base + advanced + general power rule), factorial, sqrt, `Rational`, `Real`, equation solver, expression tree (ET), canonicalization (CA/CAN/PROP/DOM), integer systems (S-01…S-29, Phase 7), trig rewrite (TR-01…TR-10), rule contracts (MT / TR / RR — incl. `ReplaceRepeated`), symbolic integration (IN-01…IN-15, first stage), Integration Engine v2 (IE-01…IE-99 — hub tiers, grouped u-sub, recognisers), §2.02 general formulas (GF-01…GF-15c), product-pair decomposition (PP-01…PP-07), and the hyperbolic / inverse-trig family-parity matrix (HB/HR/HX/RG/IP/ID); plus the structural-key injectivity contract (KEY) and exact-number radical extraction with its overflow refusal (SX) |
| `algebra_numeric_tests` (isolated) | links **only** `libalgebra_numeric.a`: the numeric module's own contract (Int128 width, Rational normalisation, kind promotion, poison-on-refusal, `EuclideanOps<Int128>`). It is the boundary test — a line that reaches for another module fails at link instead of at review |
| `algebra_equality_tests` | 391 checks: the engine sections (EQ, CT, PL, RF, RP), the Phase 6A–6E evidence tiers (budgets, explanations, traces, certificates, verifier, robustness), and the adversarial acceptance suite (PS proof soundness, CT certificate tampering, CW witness soundness, CP context/policy binding, BG resource robustness, NS numerical soundness, MT mutation invariants, RM per-method regression matrix)  |

`ctest` registers **one entry per section**, not one per binary: the ids come from
the drivers' `SEC(...)` table (`tests/expression_tests.cpp`,
`tests/equality_tests.cpp` — the same list the executable compiles), so there is a
single source of truth and `ctest -R expression.derivative` names a concern instead
of re-running every check:

| selection | what runs |
| --- | --- |
| `ctest` | everything: both suites section by section, plus the gates below |
| `ctest -L expression` / `-L equality` | one suite |
| `ctest -E '\.stress\.'` / `-L stress` | without / only the heavy tier |
| `ctest -j 8` | concerns in parallel (they share no state; verified: 83 isolated runs sum to exactly the monolith's 2018 checks) |

One more entry runs on its own archive: `numeric.module` (label `module`) builds
`algebra_numeric_tests` against `libalgebra_numeric.a` and nothing else. The module graph
says numeric is a leaf; this makes that claim a build failure if it stops being true.

Two gate entries ride along, because a gate nobody runs is a gate that stopped running:
`hygiene.ownership`, `hygiene.layer`, `hygiene.core_text`, `hygiene.core_strings`,
`hygiene.core_stl`, `hygiene.contract` and `hygiene.line_limits` (the shell gates, in every
configuration)
and `<suite>.sections_listed`, which compares the binary's `--list` against the list
CTest registered — drift fails instead of quietly shrinking the gate. Rows that are
heavy by construction (degree-29 expansions, nine-fold by-parts, multi-family
combinations) sit in the `stress` tier: their entry sets `ALGEBRA_STRESS=1`, and a
run that selects them without it fails rather than passing on nothing. Anything
skipped inside a section still reports through `defer()` — visible and counted.

## Build

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build                     # every section + the gates
ctest --test-dir build -R expression.match # one concern
ctest --test-dir build -L stress           # the heavy tier alone
./build/algebra_tests --list               # the registered sections (id + tier)
cmake --install build --prefix /tmp/algebra-install   # static library + headers
```

Or through the presets, which pin generator and flags in one place:
`cmake --preset gcc && cmake --build --preset gcc`.

**Build tooling.** Presets use **Ninja**, and a compile cache (ccache/sccache) is picked
up automatically when present (`ALGEBRA_USE_CCACHE=OFF` to opt out). Both ship with the
MinGW-w64 install, next to `g++`. Measured on this tree:

| scenario | before | after |
| --- | --- | --- |
| edit one file, rebuild | ~30 s | **3 s** |
| wipe objects, rebuild all | 301 s | **12 s** (cache warm) |

* `--preset gcc-dev` builds only what `ctest` runs (~193 of 305 targets): it skips the
  header-isolation gate and the probe/demo executables, which matter in CI but not while
  iterating.
* A pre-existing build directory configured with *MinGW Makefiles* refuses to reconfigure
  under the new preset ("generator does not match") — delete it once.
* A cold build (empty cache) is break-even; the win is everything after it.

Helpers that live beside the tests (`tools/`, not part of the library):

| tool | o que faz |
| --- | --- |
| `gen_formula_matrix.py` | TSV da matriz §2.02 → `tests/integration_formula_matrix_tests.cpp` |
| `integ_matrix_probe.cpp` | roda a matriz fora do runner: status, primitivo, oráculo; `ALGEBRA_PROFILE=1` dá os tempos por estágio e `ALGEBRA_SKIP=<ids>` pula casos conhecidos |
| `api_bench.cpp` | microbenchmark por API (parse/derivative/simplify/apart/integrate) |
| `stage_profile.cpp` | cronômetro por estágio de uma expressão única |
| `diff_probe.cpp` | harness diferencial usado nas auditorias de simplificação |
| `check_section_registration.cmake` | portão `<suíte>.sections_listed`: compara o `--list` do binário com a lista que o CTest registou (drift falha) |
| `module_bytes.py` | para onde vai o `.text` de um módulo: lógica própria × cópias de símbolos compartilhados × closures × STL, por arquivo (`objdump -h`, artefato real) |

Targets: `algebra` (everything), `algebra_core` (library only — no parser, no report,
no stdio), `algebra_frontend` (text in/out). For a bare target link `algebra_core` and
include `<algebra/core.hpp>`; stdin/stdout/UART/I2C belong to the APPLICATION or to
`algebra_frontend`, never to the core (gate `hygiene.layer`).

Options: `-DALGEBRA_WERROR=ON` (`-Wall -Wextra -Wvla -Wformat=2 -Wcast-qual`,
promoted to errors), `-DALGEBRA_POOL_ALLOC=ON -DALGEBRA_POOL_SIZE=<bytes>`
(routes `operator new/delete` through a static pool), and
`-DALGEBRA_EMBEDDED=ON` (size-optimized library for bare targets — ESP32:
`-Os`, function/data sections, no exceptions/RTTI in the library), and
`-DALGEBRA_WITH_INTEGRATION_ENGINE=OFF` (drops Integration Engine v2). The
legacy table-driven integration module was deleted on 2026-12-11 — `algebra::engine::integrate`
is the only integration path left.
Measured on host: −26% with EMBEDDED, and **−45% total** with both (1.93 MB
→ 1.04 MB library text). Tests adjust automatically.
The tree builds
**warning-free** with GCC 14 and Clang 16, and CI also runs an ASan+UBSan configuration
(`.github/workflows/ci.yml`) — this engine's failure modes are lifetime and depth
failures, so sanitizers are part of the contract, not an extra.

The library targets bare environments (ESP32): it is **lock-free and
context-independent** — no mutexes, atomics or threads in `src/`/`include/`,
no mutable global state; every call owns its contexts (budgets, tables,
options). `tests/check_ownership.sh` §4 fails the build if a synchronization
primitive ever lands in library code.

```
cmake -B build-san -DCMAKE_BUILD_TYPE=Debug       -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"       -DALGEBRA_WERROR=ON
cmake --build build-san && ctest --test-dir build-san
```

### Gates defensivos

Além dos testes de exemplo, o build carrega barreiras que falham quando uma *classe* de
defeito volta (a motivação e as provas estão em `ISSUES.md`, seção 2026-10-22):

| Barreira | Onde | O que impede |
| --- | --- | --- |
| uma TU com **todos** os headers públicos | alvo `algebra_api_gate`, gerado pelo CMake | colisão ODR / redefinition entre subsistemas |
| uma TU **por** header documentado | mesmo alvo; isenções em `tests/api_isolation.allow.txt` | header que só compila "na ordem certa" |
| gate de preservação de valor | `tests/expression_value_preservation_tests.cpp` | transformação que muda o valor da expressão — dois oráculos: um substitui a variável no texto impresso (uma variável), o outro (VP-2) substitui `Variable` na árvore, para entradas com várias variáveis que o primeiro descartava em silêncio |
| tabela de contratos (`DEF-01..09`, 222 checagens) | `tests/expression_defensive_tests.cpp` | falta de recusa por profundidade, exceção em entrada degenerada, extração desonesta, `print` que não round-tripa (R13 e R21: um `Rational` impresso colado voltava como outra árvore; R28: `Add(x, Neg(Add(b,c)))` impresso como `x - b + c`), churn de alocador para o LeakSanitizer, off-by-one no teto de profundidade, teto de polinômio passado como `int` posicional, expoente somado em `int` (R24: `x^2147483647*x` virava `x^-2147483648`), grau lido como `int` fora de intervalo (R25) |
| análise estática | `.clang-tidy`, job `static-analysis` na CI | as famílias `bugprone-*` que o compilador não vê (declaração antecipada em namespace errado, estreitamento sem guarda) |
| pin exato das respostas da camada polinomial (`PV`, R31) | `tests/expression_formula_tests.cpp` | `gcd`/`divide`/`cancel` multivariable que devolve `1` para um divisor que divide (a ordem lexicográfica parava a divisão num resto nulo-falso); o valor fica igual, então o oráculo de valor não vê — o que falha é o *resposta* fixado |
| padrões de posse de memória | `ctest -L hygiene` (`tests/check_ownership.sh`) | `std::move(*p.release())` (o vazamento R2), `new`/`delete` cru, `RationalForm()` defaultável |
| registro de seções × ctest | `ctest -R sections_listed` (`tools/check_section_registration.cmake`) | uma seção registrada que não existe no binário (teste verde que não roda nada) ou uma seção do binário fora do gate |
| biblioteca lock-free (alvo ESP32) | `check_ownership.sh` §4 | mutex/atomic/thread/thread_local em `src`/`include` — cada contexto é independente, sem sincronização |
| núcleo sem terminal | `check_ownership.sh` §5 | `<iostream>` em código de biblioteca — a saída de texto é do frontend (`main.cpp`, `tools/`); o núcleo só constrói strings (`<sstream>`/`<ostream>`) |
| `-Wshadow` no conjunto de avisos | `CMakeLists.txt` (GCC) | enumerador sombreando alias público — 334 avisos saíram de duas declarações |

Cada uma foi falsificada de propósito: reintroduzir o bug da negação derruba 28 checagens,
volver imprimir achatada uma soma precedida de menos (R28) derruba 5 checagens do DEF-04 com o
valor trocado, devolver o `nullptr` que engolia o sinal em `collect` (R30) derruba 26,
distribuir o menos só um nível (R29) derruba mais de 50 entre simplify, expand, collect e os
dois gates de valor, deletar a guarda `too_deep()` de `simplify` derruba DEF-01 e aborta o binário, reintroduzir
o alias `RewriteContext` faz o build falhar com `conflicting declaration`, devolver o
`struct Parser;` no namespace errado faz o `clang-tidy` reclamar, e pôr `monomials = 0` no
`PolyLimits` derruba DEF-07, voltar a imprimir racionais colados (`x^1/2`, `2/3^x`) derruba
7 checagens do DEF-04 — duas delas com o valor trocado — e voltar a somar expoentes em `int`
derruba DEF-08 com `x^-2147483648` no output. As duas últimas barreiras (análise estática e
posse) não precisam de sanitizer nem de harness próprio — rodam no toolchain puro, por isso
rodam em todo push. A barreira de análise estática já foi verde por erro: sem as paths de
include do compilador, o `clang-tidy` não encontrava `<cstdint>`, não analisava nada e
reportava silêncio (R23). Contar achados faz parte do gate.

The project targets **C++20** (`CMAKE_CXX_STANDARD 20`). Bump it to 23 in
`CMakeLists.txt` when the toolchain allows (full C++23 library features —
`std::format`, `std::print`, `std::expected`, `std::to_underlying` — need
GCC 13+ / Clang 16+). The test harness uses `TEST_ASSERT`, which stays live in every
configuration — the older `assert()`-based checks were compiled out of Release builds.
`cmake --build build --target format` reformats with the checked-in `.clang-format`
(the tree is not bulk-reformatted yet; that is an isolated commit).

## Documentation map

Os documentos da raiz são os VIVOS; o histórico fechado mora em
`docs/archive/` (índice lá, nomes preservados para citações antigas).

| Documento | Papel |
|---|---|
| `README.md` · `ARCHITECTURE.md` · `API.md` | entrada, arquitetura, superfície pública |
| `ISSUES.md` · `PROFILING.md` | registro de defeitos/resoluções; guia de medição |
| `CORE_TEXT_INVENTORY.md` · `SIZE_PROFILER_BLOATY.md` | medidas vivas: onde há TEXTO no core e onde estão os BYTES do binário (ambos com ferramenta reproduzível em `tools/`) |
| `TODO_PRIORITARIO.md` §"Próximo incremento" | a fila atual, com critérios de aceitação — começar por aqui |
| `PLANO_DIVISAO_ARQUIVOS.md` | contrato dos 200 linhas por arquivo (gate: `tests/check_line_limits.sh`) |
| `PLANO_FUNCOES_IMPLICITAS.md` + `DESIGN_FUNCOES_NAO_INTERPRETADAS.md` + `TODO_FUNCOES_NAO_INTERPRETADAS.md` | funções não interpretadas — trios contrato/plano/executável (Batch A/B feitos) |
| `PLANO_PATTERN_MATCHING_AVANCADO.md` + `TODO_PATTERN_MATCHING_AVANCADO.md` | pattern matching avançado (M1 feito; M2–M7 abertos) |
| `TODO_*.md` restantes | trackers vivos por domínio (CAPACIDAD, ROBUSTEZ_E_HIGIENE, FUNCOES_CAS, REWRITING, TAMANHO_ESP32, COMPLEXOS…) |
| `*_VALIDATION.md`, `U_SUBSTITUTION.md`, `Solve.md`, `Integration_v2.md`, `GENERAL_FORMULAS_INTEGRATION.md`, `PRODUCT_PAIR_DECOMPOSITION.md`, `Plano_Simplificacao_Elementar.md`, `Regras_Transformacao_Funcoes_e_Testes.md`, `PLANO_DIVISAO_ARQUIVOS.md` | contratos e relatórios de validação com trabalho/pendências registradas |

Convenção dos trios: `DESIGN_*` guarda contratos/fronteiras matemáticas,
`PLANO_*` a análise crítica mapeada no estado da árvore, `TODO_*` o checklist
executável com critérios de aceitação — fecham juntos, com evidência.

## Roadmap

- Equality engine (contratos vivos: `ARCHITECTURE.md` §"Equality engine" + `API.md`
  Part II; as specs de design por fase foram aposentadas em df037c0) —
  `check_equality` with context validation, structural + canonical tiers,
  IEEE 754 gating, domain analysis (original-domain guards, rich context
  assumptions, verified rational **domain witnesses** under SameDomain),
  exact polynomial **coefficient maps** (Phase 3): equal maps decide `Equal`
  (EQ-05/06/07/08/27/28), distinct maps are disproved by verified value
  witnesses (EQ-09/10), and overflow-safe arithmetic degrades out-of-range
  inputs to `Unknown`; exact **rational function** comparison (Phase 4,
  `API.md` Part II — Rational functions): (numerator, denominator) pairs with
  a zero cross product proving value identity, common-domain `Equal` with
  conditions (RF-01/02/03), verified value witnesses for `NotEqual`
  (RF-13/14/16), and spec-labeled `Unknown`s where guard implication is not
  yet provable (RF-04/16/17); the **elementary rewrite tier** (Phase 5,
  `API.md` Part II — Elementary identities): context sign provers,
  sign-justified function rules, a bounded normalizer, and grid value
  witnesses for elementary `NotEqual`; and **Phase 6**
  (`ARCHITECTURE.md` §"Equality engine";
  acceptance matrix now lives in the suites themselves — e.g.
  `tests/equality_adversarial_*`): stable `UnknownReason`
  codes and one shared resource budget per request (6A), human-readable
  explanations (6B), bounded deterministic traces (6C), replayable certificates
  plus an independent verifier that re-derives every claim under the
  caller-supplied context and policy (6D), and resource-robustness guarantees
  (6E) — accepted by the 165-check adversarial suite.
- `canonicalize` (AC structural standardization for `Add`/`Mul`) **and** AC *matching*
  are both complete — the full-expression matcher does recursive AC at any depth with an
  AC-aware structural fallback (accepted by the P2 / integration-table suites).
- Factor and partial-fraction decomposition are shipped: `factor`, `factor_terms`,
  `collect`, `together`, `apart`, `cancel_checked`, `horner_form`, `coefficient`
  (`API.md` § Manipulation, `FORMULA_MANIPULATION_TEST_MATRIX.csv`).
- A decomposição em pares de produto está disponível: `product_pairs(f)` enumera todas as
  formas estruturais f = g·h que a própria expressão sugere — frações incluídas (o denominador
  fica sob a barra, nunca vira wrap recíproco `g·(1/h)`, e lado-unitário ou reciprocó puro são
  descartados como redundantes), potências atravessando a linha da fração (`x²/y → x·(x/y)`)
  e extração de monômio comum (`x³+x → x·(x²+1)`). Quando há exatamente uma decomposição,
  `only_product_pair` devolve o par direto como resposta. Sobre ela assenta o check rápido de
  padrão f(x)·f′(x): derivar um lado de cada par e comparar com o outro pelo oráculo de igualdade
  — `sin(x)*cos(x)` casa (f = sin), enquanto `sec(x)*tan(x)` e `2*x*cos(x²)` corretamente **não**
  casam (são as fórmulas #4 e u-subst, padrões distintos mantidos distintos). Modelo, política de
  redundância, tabela medida e limitações: `PRODUCT_PAIR_DECOMPOSITION.md`.
- As fórmulas gerais §2.02 estão mapeadas no hub do engine v2 (tiers da mais simples à mais
  complexa): linearidade e by-parts já cobriam a maior parte; entraram os reconhecedores de
  diferença exata (#11 quotient-reverso → f/φ, com candidato negado e recusa honesta na variante
  de sinal trocado), #12 ln(f/φ) sobre pares fatorados do denominador, #15 via ponte de frações
  parciais (`apart` + linearidade — fecha também o IE-79 antes recusado), #17 geral com p,q
  racionais EXATOS (escala irracional recusa), e a tática identity-retry no topo final para
  integrandos que só se resolvem após uma relação dobrar (`cosh²−sinh²`). A família hiperbólica
  ganhou paridade completa: linhas diretas de `acosh`/`atanh` no registry, derivada de `acot`,
  relações (`cosh²−sinh²→1`) integráveis via tier 10. Mapa fórmula→estratégia com matriz
  verificada e limites honestos: `GENERAL_FORMULAS_INTEGRATION.md`.
- A `Neg` é o fator `-1` para **todos** os leitores de um termo — coeficiente, forma,
  combinação de produtos, o `strip_var` de `collect`. Se um leitor conta o sinal e o outro o
  deixa dentro do termo, o sinal é aplicado duas vezes, e isso não é um formato feio: é um
  número diferente. A mesma assimetria apareceu três vezes (`ISSUES.md` R27, R29, R30):
  `expand((x+1)^2*(x-1)^2)` denotava x⁴+18x³−62x²+1, `simplify(a-(b-(c-d)))` virava
  `a-b-c-d`, `collect(-(x^2+1),x)` virava `x^2-1`. Medido com `tools/diff_probe.cpp` sobre 72
  entradas × 9 transformações que produzem valor: a biblioteca antes do lote corrompia **156
  de 1497** comparações de valor (`horner_form` 39, `collect` 36, `factor_terms` 33, `expand`
  33, `simplify` 15); agora, 0. O gate de valor ganhou um segundo oráculo (VP-2) que substitui
  `Variable`s na árvore — com apenas um `x` textual, uma entrada de quatro variáveis nunca
  chegava a ser comparada. Quatro strings de derivada que estavam *pinadas* com o sinal
  trocado (`d/dx sin x·cos x` = `1`) foram re-pinadas contra diferença central.
- `simplify_low` é a parte estrutural de `simplify` como API própria: somas planas com um sinal
  por termo, fatores e potências fundidos, termos semelhantes unidos e ordenados por grau
  decrescente. Não cancela sobre `Div`, não reescreve `Apply`, não dobra constantes nem
  trigonometria, não usa hipóteses — por isso é barato e cabe dentro de outra transformação.
  `expand` agora faz `simplify(simplify_low(expandido))`, que é o que separa
  `x^4 + 2x^3 - x^2 + 4 - 2x^3 + 4x^2` de `x^4 + -5 * x^2 + 4`. Reusa `flatten_negated` /
  `build_sum` / `combine_mul_terms` / `combine_add_terms` em vez de acrescentar uma sexta
  caminhada sobre o termo — as três correções acima são o argumento para fechar o Lote 5 de
  `TODO_DUPRICAO_E_HELPERS.md`.
- A ordem dos monómios da camada polinomial é **grevlex** (`MonomialLess`: grau total
  primeiro; a paridade resolvida na última variável em ordem alfabética — nome maior primeiro
  entre os expoentes, e o menor expoente ali é o maior monómio), com o nome alfabético como
  prioridade (`x ≻ y ≻ z`). Não era estética: o `std::less` default comparava os mapas de
  expoentes lexicograficamente, que **não é translacionalmente invariante** (`{y:2} > {x:2}`
  mas `{x:1,y:2} < {x:3}`); cada passo da divisão multiplica por um monómio, então um orden
  que vira com a multiplicação faz o "termo líder" não ter sentido, e dividir `(x+y)^2` por
  `x+y` parava num resto nulo-falso para um divisor que divide exatamente. Conseqüência
  (`ISSUES.md` R31): `polynomial_gcd(x^2+2xy+y^2, x+y)` devolvia `1` e `cancel_checked`
  não cancelava nenhum fracionário multivariable. Com grevlex, um único divisor é uma base
  de Gröbner do ideal que gera, então o resto fica vazio **exatamente** quando a divisão é
  exata — o que `gcd`/`cancel`/`factor` testam. O que não muda é o valor: o oráculo
  estrutural (1497 comparações) dá `bad=0` antes e depois; o defeito só é visível nas
  *respostas*, que é por isso que o conjunto PV em `tests/expression_formula_tests.cpp` fixa
  `q`, `r` e `gcd` exatos e não apenas a identidade `a = q·b + r` (essa passa nos dois
  ordenamentos). O output reconstruído de um mapa agora apresenta o monómio mais alto
  primeiro (`together(1/x+1/y)` → `(x + y) / (x * y)`), na mesma direção em que
  `combine_add_terms` ordena — quatro strings pinadas mudaram (dois em `expand`, ROB-06,
  DEF-03) e a busca por substrings do P03 virou pin exato.
- Remaining backlog, split by concern and kept current:
  - `TODO_POLYNOMIAL.md` — fechado: a ordem grevlex (R31), o GCD completo sobre `ℚ[x,y]`
    (R32: conteúdo + parte primitiva no campo de frações, com kernel inteiro e CRT modular) e
    as guardas `[[nodiscard]]` de overflow; resta só o swelling honesto de denominadores sob
    orçamento explícito (`kMaxGcdWorkMonomials`), documentado como recusa, nunca valor errado.
  - `TODO_CAPACIDAD.md` — what the existing public functions still cannot do: general irreducible factorization (degree ≥ 4 / multivariate without rational roots), `Gamma`/`digamma` for `fact(f(x))`, transcendent common-factor cancellation and the conditional branch rules (`log(x^2)`, `refine`) in `simplify`, the Sylvester resultant degree ceiling, real projection, and multivariate `apart`. Closed since the last revision: recursive square-free `factor` (`x^4-1` decomposes), Cardano/Ferrari `solve`, `n×n` Gauss `solve_system`, guard implication in `check_equality`, and multivariate `cancel_checked` (full GCD, R32).
  - `TODO_FUNCOES_CAS.md` — public operations that do not exist yet (`TrigFactor`, `FunctionExpand`, `ComplexExpand`, `Element`). Landed since the last revision: `ExpandAll`, `TrigToExp`/`ExpToTrig`, `PowerExpand` (`include/algebra/formal/formal.hpp`, 2026-10-23). `integrate` went far past its first stage (polynomial MVP, affine table, u-sub, parts/trig, rational backend, parameters, independent verification, generalized power rule, transcentental cofactor parts; remaining gaps return `Unevaluated` honestly) and `ReplaceRepeated` (top-down traversal + FixedPoint/CycleDetected/ResourceLimit) is implemented.
  - `TODO_ROBUSTEZ_E_HIGIENE.md` — robustness, contracts and repo hygiene. Largely closed:
    library-wide work ceilings, non-throwing refusals everywhere (the tree-wide
    `throw std::runtime_error` audit ended in 2026-12 with **zero** sites left, and the
    exceptions/RTTI-free contract is now gated automatically by `check_ownership.sh` §6 for
    the ESP32 target — see `TODO_TAMANHO_ESP32.md`), parser depth limit, iterative `Expr`
    lifetime (`~Expr`, `clone`, `free_variables`, `depth`), zero build warnings + `-Werror`,
    CMake presets (gcc/clang/debug/sanitize), an `install` rule, `.clang-format`, GCC
    `-Wshadow`, `clang-tidy` config, and the ODR collision between two different
    `ResourceUsage` structs. Note: the GitHub Actions workflow was deliberately disabled
    (`8d7f161`); every gate runs locally. Still open: iterative
    `simplify`/`canonicalize`/`expand`/`derivative` and the printer, Clang's stricter
    `-Wshadow`, a pinned `clang-format` version, doc references to retired spec files.
  - `TODO_FUNCOES_NAO_INTERPRETADAS.md` — user functions WITHOUT closed forms: declarative axioms (`f(x)=x·f(x−1)` + knot `f(0)`), literal recurrence evaluation under the existing rewrite budget, axiom-aware equality context, Nat/Int membership gates. Design contracts and the mathematical boundaries (domain-relative consistency, Gamma stays Unknown, symbolic induction is future research) live in `DESIGN_FUNCOES_NAO_INTERPRETADAS.md`; SMT/e-graphs are registered as permanent non-goals (dependency + ROM discipline).
  - `TODO_DUPRICAO_E_HELPERS.md` — resolved (see the file's own §6 Progresso): the
    duplication batches were consumed and what remains is registered as won't-do.
    History — lots 1–2 landed (2026-10-23): the shared shape and
    degree readers (`detail::expr::as_int_power` / `as_var_power` / `as_apply`,
    `detail::polynomial::degree_of_var` / `pow_map`), one numeric key (`num_key`), one
    refusing GCD (`detail::numeric::rational_gcd`). Extracting them exposed two more
    defects — `R25` (a degree read as `int` indexed `solve`'s coefficient vector out of
    range: `solve(x^2147483648)` segfaulted) and `R26` (`factor_terms` re-seeded its
    coefficient GCD and factored primitive polynomials) — both gated (`DEF-09`, `A04b`)
    and kept honest by the differential harness `tools/diff_probe.cpp`.
