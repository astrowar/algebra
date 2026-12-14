# Descoberta da API pública — camada de texto SymMath (etapa 1)

Data: varredura direta dos headers `include/symmath/**/*.hpp` (GCC MinGW/UCRT host).
Tudo abaixo foi CONFIRMADO lendo o header, não confiado do briefing.

## Trindade de falhas (`core/failure.hpp`) — confirmado

- `enum class FailureKind { None, NotSupported, InvalidArgument, ResourceLimit }` +
  `failure_kind_name(FailureKind)` e `is_failure()`.
- Declaração no próprio header: ausência matemática → `Expression()` nulo (`is_null()`);
  entrada inválida → exceção `std::domain_error`; limite computacional → resultado
  estruturado com motivo.
- Canal adjunto [DES12-F]: `struct FrontierReport { Expression expression; FailureKind failure;
  const char* reason; bool failed(); }` — quando `failed()==true`, `.expression` ecoa a ENTRADA,
  nunca é resultado matemático. APIs irmãs `*_report`: `simplify_report`, `full_simplify_report`,
  `together_report`, `apart_report`, `cancel_report` (confirmadas em `algebra/simplify.hpp` e
  `algebra/rational.hpp`).

## Formatação (`core/format.hpp`) — confirmado

- `std::string format(const Expression&)`: dump prefixado estável e canônico
  (`add(x,mul(2,y))`, `pow(x,3)`, `sin(x)`), sem tabela de precedência — é a representação
  textual estável para reanálise/renderizador.
- **Bônus importante**: `format_into(expr, char*, size_t capacity)` — versão SEM alocação que
  devolve o tamanho exigido se o buffer for pequeno (nunca trunca silenciosamente). É exatamente
  o contrato de buffer-fornecido-pelo-chamador que a camada C99 precisa; o adaptador deve usá-la.
- Há também `format(const Assumption&)`, `format(const Assumptions&)`, `join({...}, sep)`.

## Expressão (`core/expression.hpp`) — construtores e tipos

- `NodeType`: Rational, Integer?, Symbol, Constant, Add, Mul, Pow, Fn, Lambda, Apply, Hold, List,
  Derivative, Extended, Piecewise, Inactive, RootOf, Complex, Numeric (double opt-in D29).
- Construtores: `symbol(name)`, `constant(name)` (pi/e/i = identidade SEM valor numérico,
  verificados em `constants.hpp`: `pi()`, `euler()`, `imaginary_unit()` existem e são só símbolo),
  `number(long long)`, `rational(num,den)`, `make_add/make_mul/make_pow(list)`,
  `make_fn(FnKind, args)`, `complex_number(re,im)`, `approximate(Numeric)`,
  `positive_infinity/negative_infinity/complex_infinity/indeterminate`,
  `cond_equal/cond_not_equal/cond_less/cond_greater/cond_and/cond_or/cond_not`,
  `list(...)`, `root_of(poly,index)`, `piecewise(...)`, `lambda/apply_function`.
- Igualdade estrutural `operator==`; args diretos via `args()`; head via `expression_head`.

### Catálogo de funções elementares (FnKind) — VERIFICADO em `src/core/expression.cpp`

`sin cos tan exp log gamma abs arcsin arccos arctan sinh cosh tanh erf floor sign`
+ relacionais/lógicos como nós (`EvEqual "=="`, `EvNotEqual "!="`, `EvLess "<"`,
`EvGreater ">"`, `EvAnd "and"`, `EvOr "or"`, `EvNot "not"`) + `BigO "O"`.
`fn_kind_of(std::string_view name)` aceita nome externo (borda de parsing) e
`catalog_fn_names()` lista todos. ATENÇÃO: NÃO existem `sqrt`, `ln`, `cot`, `sec`, `csc`
como FnKind — `sqrt(x)` vira custom/pow 1/2 conforme fronteira; a interface de texto só expõe
o catálogo real (não inventar `sqrt`).

## Operações confirmadas (operação → assinatura → status/falha)

| Operação | Header | Assinatura essencial | Status/falha |
|---|---|---|---|
| derivar | `calculus/differentiate.hpp` | `differentiate(e,x[,order])` | devolve `Expression` (nulo = nada demonstrado); exceção p/ entrada inválida |
| integrar indefinida | `calculus/integrate.hpp` | `integrate(f,x,opts)` → `IntegrationResult` | `IntegrationStatus{Unresolved,Closed,Conditional,ConditionalUnchecked,PrincipalValueOnly,Divergent,ProvenNonElementary,Unevaluated}` + `FailureKind`; `value` nulo quando Unresolved |
| integrar definida | idem | `integrate_definite(f,IteratedRange,opts)` → `IntegrationResult` | idem; `unverified()` = ConditionalUnchecked |
| limite | `calculus/limit.hpp` | `limit(e,LimitPoint{x→a,direcao},assumptions,opts)` → `LimitResult` | `LimitStatus{Exists,DoesNotExist,Bounded,Unknown}`; `value` nulo se !resolved. LIMITAÇÃO CONHECIDA DEC-10=C pinada no header: limite lateral não checado |
| solver exato | `solver/solve.hpp` | `solve(eqs[],unk[],assumptions,SolveOptions)` → `SolutionSet` | `SolveStatus{Complete,Generic,BranchLimited,Unknown}`; `proven_empty()` exige Complete+sem falha; `conditions` restringem parâmetros |
| solver numérico | `solver/numeric.hpp` | `bounded_roots/bounded_roots_outcome`, `bracketed_root`, `definite_integral` | `BoundedValue` com `Approximation` rastreada |
| simplificar | `algebra/simplify.hpp` | `simplify/full_simplify(+report)` | `FrontierReport` nas irmãs `_report` |
| equivalência | `core/equivalence.hpp` | `equivalent(l,r[,...])` → bool; `compare_values` → `OrderResult{Less,Equal,Greater,NotComparable}` | bool direto / enum tipado |
| avaliação numérica | `algebra/structural.hpp` | `evaluate_numeric(e[,assumptions])` → Expression; `substitute(e,bindings...)` | Numeric (double) é ilha opt-in; sempre marcar como APROXIMADO na UI |
| séries | `calculus/series.hpp` | `series(e,x,order,pt)` → `SeriesData`; `taylor` | `normal_series(SeriesData)` → Expression |
| expand | `algebra/expand.hpp` | `expand/expand_all(e[,assumptions])` | Expression |
| factor | `algebra/factor.hpp` | `factor/factor_complete/factor_terms` | Expression + listas |
| together/apart/cancel | `algebra/rational.hpp` | funções + `_report` (`FrontierReport`) + `domain_restrictions` | recusa estruturada disponível |
| trig | `algebra/trigonometric.hpp` | `trig_expand/trig_factor/trig_reduce/trig_to_exp/exp_to_trig/function_expand/power_expand` | Expression |

## Tipos de resultado usados pela UI

- Sucesso com valor: Expression não-nula (mostrar como EXATO salvo `is_approximate`).
- Ausência matemática: Expression nula OU `SolutionSet::empty()` sem `proven_empty()`
  ("nada encontrado" ≠ "sem solução"). NUNCA mostrar como `0` ou vazio.
- Recusa: `FailureKind` (+ `reason` ASCII nomeado do `FrontierReport`).
- Estado parcial/genérico: SolveStatus/IntegrationStatus/LimitStatus/NumericStatus — todos têm
  `*_name()` para diagnóstico; a UI rotula e NUNCA descarta as condições.
- `NumericStatus{Converged,GoalNotReached,EvaluationLimit,RecursionLimit,NonIntegrableSingularity,StepTooSmall,Diverged,NotConverged}` + `numeric_status_name`; `NumericWarning` separado; `trusted_value()` devolve `nullopt` quando não confiável.

## Não consegui confirmar / ficou fora

- Avaliação de constantes: `pi/e/i` são IDENTIDADE SEM VALOR (constants.hpp: "esqueleto");
  numérico de pi depende do módulo Numeric. A UI não pode afirmar `pi ≈ 3.14...` por conta própria.
- `linalg/*` (matrizes/autovalores/LP): superfície existe mas a interface de TEXTO inicial não
  cobre matrizes; fica registrado como fora de escopo (registro de limitação).
- Exceções `std::domain_error` atravessam a fronteira C: o adaptador precisa capturar
  `catch(...)`/`catch(const std::domain_error&)` e traduzir para `SMU_ST_INVALID_ARG`.
- `engine/definitions.hpp` existe (definições de usuário) mas o orçamento inicial não cobre
  `f(x):=` na sessão; registrado como NÃO-SUPORTADO no registro de comandos.

## Ferramentas — confirmação pedida pelo briefing

- `tools/function_length.py`: varre SOMENTE `src/ include/ examples/ tests/` (lista explícita
  `targets` na função `scan`, linha ~147) com sufixo `.cpp/.hpp` e exclui paths com "build".
  ⇒ arquivos `.c/.h` em `ui/` NÃO são medidos. Confirmado: `--check` verde (baseline 33 violações registradas).
- `tools/module_budget.sh`: mede objetos de `symmath.dir` em `build-embed` + cobra cobertura
  EXATA do manifest para arquivos sob `src/` e `include/`. ⇒ `ui/` isolado não é medido e não
  entra no manifest. Confirmei o escopo lendo o script.
- ESTADO ATUAL DOS PORTÕES (baseline da missão, antes de eu escrever qualquer arquivo):
  - `python tools/function_length.py --check` → VERDE (exit 0).
  - `bash tools/module_budget.sh --check` → no início da missão estava VERMELHO por trabalho-em-progresso DE OUTRO AGENTE:
    "manifestacao ambigua: src/linalg/rat_detail.cpp tem 0 donos" (git status mostra `D
    src/linalg/rat_detail.cpp` + `M tools/modules.manifest` pendentes). NÃO é causa minha; reportado.
    Atualização no fim da missão: o outro agente resolveu — ambos os portões da raiz
    voltaram VERDES com meu código em `ui/` presente (function_length exit 0; module_budget ok).