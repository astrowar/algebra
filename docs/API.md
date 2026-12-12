# SymMath — Referência da API

**Estado:** esqueleto de API com todas as operações como stub honesto. Nada é calculado; o que existe
é contrato, verificação e medição. Este documento substitui integralmente a versão anterior
(arquivada em `docs/archive/API_v1_pre_reescrita.md`), que havia acumulado drift: falava de
`long long` no corpo numérico quando já há inteiros arbitrários, de exceções como único canal de
erro quando o padrão virou trap, e não mencionava orçamento de memória nem limites de identificador.

---

## 1. Como verificar tudo o que está escrito aqui

Nada neste arquivo deve ser aceito por credibilidade. Cada afirmação verificável tem comando:

```bash
cmake -S . -B build -G "MinGW Makefiles" && cmake --build build -j6
cmake --build build --target check          # suíte paralela (~1 s de trabalho)
bash tools/regen_api_inventory.sh --check   # Apêndice D em dia (símbolos)
bash tools/regen_api_inventory.sh --prose-check      # quantos símbolos a prosa cita
bash tools/gen_api_surface.sh --check       # Apêndice E em dia (assinaturas reais)
bash tools/api_coverage.sh                  # todo símbolo exercitado por teste
bash tools/static_analysis.sh               # clang-tidy + baseline (opt-in no ctest)
bash tools/hardened_build.sh                # libstdc++ endurecida (_GLIBCXX_DEBUG)
bash tools/sanitize_wsl.sh                  # ASan/UBSan/LSan dentro do WSL
bash tools/size_report.sh                   # decomposição de tamanho (bloaty/size)
```

Os Apêndices **D** (inventário de símbolos) e **E** (assinaturas reais) são **gerados**: se um header
muda e o documento não, o cheque falha. É o mecanismo que impede o drift deste texto.

Consequência deliberada de design: a prosa **não** lista assinatura por símbolo — esse papel migrou para
o Apêndice E, gerado. Assim o texto descreve contratos e medições (onde reside o juízo humano) e não
copia tipos (onde residem os fatos sujeitos a mudar). O invariante ficou em duas partes verificáveis:
todo símbolo tem assinatura gerada (E) e todo símbolo é exercitado por teste (`api_coverage.sh`).

---

## 2. Princípios e política de falhas

| Invariante | Significado | Como se viola |
| --- | --- | --- |
| **C1 — puramente funcional** | sem estado global, sem parâmetro de saída, valores imutáveis, determinismo | função que escreve em lugar recebido, lê relógio ou usa registro global |
| **C2 — texto não é semântica** | nomes vivem em `Identifier`; strings aparecem só em formatação e diagnóstico | comparar expressões por dump; derivar tipo de string |
| **Sem ponto flutuante no núcleo** | o aproximado existe como tipo DISTINTO e opt-in (`Numeric`, nó `NodeType::Numeric`); cálculo exato nunca aceita `double` implicitamente | converter double em `Rational`; comparar aproximado sem tolerância |
| **Exception-free por padrão** | entrada inválida vira *trap*; exceções existem só para diagnóstico em host | lançar em caminho embarcado; exigir captura no contrato |

### Os quatro estados de "não produzi resultado"

Confundir estes casos foi o defeito mais citado nas revisões; hoje cada um tem canal próprio.

| Situação | Canal | Exemplo |
| --- | --- | --- |
| Nada foi construído | `Expression()` nulo | `part()` fora do alcance |
| Valor matematicamente indeterminado | nó `Extended` (`indeterminate()`) | `0/0`, `∞-∞` |
| Operação ainda não implementada | `FailureKind::NotSupported` + status estruturado | `solve`, `integrate`, `reduce_equations` |
| Recurso esgotado | `StopReason` + `FailureKind::ResourceLimit` | limite de nós, iterações, tempo, memória |
| Entrada inválida (erro de programa) | **trap**: aborta ou chama `SYMMATH_TRAP` | índice `0`, denominador zero, nome > 31 chars |

Precedência registrada (D20): quando `failure != None`, só ele é significativo — `stop_reason` descreve
por que o *motor* parou, e motor inexistente não "parou por falta de regras".

Recuperabilidade sem quebrar invariantes: quem precisa validar antes de construir usa os acessores
defensivos — `try_rational()`, `try_symbol_identity()`, `try_fn_kind()` — que devolvem `std::optional`
em vez de valor ambíguo. Inspeção direta é feita por `type()`.

---

## 3. Modelo de dados

### Expressão

`Expression` é um valor imutável que aponta para um nó compartilhado (`shared_ptr<const Node>`). O
tipo é um enumerador (`NodeType`), nunca uma string. Nós disponíveis: estruturais (`Add`, `Mul`, `Pow`,
`List`), atômicos (`Symbol`, `Constant`, `Rational`), funcionais (`Fn`, `Apply`, `Lambda`), operadores
(`Derivative`), relacionais/lógicos (`cond_equal/not_equal/less/greater/and/or/not`, via `FnKind`),
valores estendidos (`Extended`), forma inerte (`Hold`, `Inactive`), `Piecewise` e `RootOf`.

**Operando nulo é entrada inválida** (D17): construtores lançam/trapam. Ausência é coisa de *retorno*,
nunca de operando — essa linha separa "não tenho resultado" de "você me pediu algo malformado".

### Números (`Rational` + `Integer`) — decisão D7

`Rational` guarda dois `Integer` normalizados: denominador positivo, mdc 1, zero com denominador 1.
`Integer` é implementação própria (base 2³², sinal separado, magnitude acumulada em 64 bits — que nunca
transborda). Consequências práticas:

* **não existe teto**: `rational(LLONG_MIN, -1)` vale `2^63`, não lança;
* conversão para `long long` é explícita (`to_long_long()`) e **lança/trapa** fora do intervalo, em vez
  de truncar;
* compararação é exata: `LLONG_MAX/3 < LLONG_MAX/2` funciona, coisa que `double` colapsaria.

### Torre numérica — decisão D28

| Nível | Representação | Situação |
| --- | --- | --- |
| `Integer` | classe própria base 2³² | pronto (D7) |
| racional | `Rational` = par `Integer/Integer` normalizado (`core/rational_value.hpp`) | pronto |
| real exato | racional **ou** irracional simbólico (`sqrt(2)`, `pi` como nós de expressão) | funciona; sem aproximação no núcleo |
| complexo | nó `Complex` com duas partes **reais**: `complex_number(re, im)` | pronto |
| aproximado | `Numeric` (double) como nó próprio, opt-in; intervalos racionais em `solver/numeric.hpp` | fronteira deliberada (D29) |

Não existe tipo `Real`: chamá-lo assim sugeriria precisão aproximada que não temos. O que existe é
"real exato", e ele já é representável pela árvore. Complexo imprime como `3+4i`; comparar complexo
com qualquer coisa devolve `OrderResult::NotComparable`, pois complexos não têm ordem total — devolver
`Less` seria mentira silenciosa.

Nome vive **dentro** do objeto, em buffer fixo de até `max_length = 31` caracteres: zero heap por
símbolo, tamanho previsível. Acima disso a construção é **recusada**, nunca truncada — truncamento
silencioso é a armadilha vista em CAS embarcados de calculadora. Procedência (`User`/`Generated`)
participa da igualdade e do ordenamento, e o marcador `'#'` pertence ao gerador: nomes de usuário que
o contenham são recusados na raiz do tipo. Isso torna impossível colidir `symbol("x#1")` com um token
de renomeação alfa.

### Custos medidos (não estimados)

| Grandeza | Valor | Observação |
| --- | --- | --- |
| `sizeof(Node)` | 192 B | carrega campos de todos os tipos → alvo da D11 |
| nó atômico com bloco de controle | ~210 B | `estimate_footprint()` |
| polinômio de 5 nós | ~1 KB | escala com a estrutura |
| código próprio no executável | 31 KB (~45%) | `nm --size-sort` |
| runtime C++ no executável | 38 KB (~55%) | template instantiations, CRT |

A segunda coluna é a que dói em MCU: contagem de nós **não** é orçamento de bytes, por isso
`ResourceLimits` ganhou `memory_budget_bytes` e `estimate_footprint()` passou a existir.

---

## 4. Orçamento de recursos e alvo embarcado

```cpp
struct ResourceLimits {
  long long recursion_depth = 256;
  long long iterations = 32;
  std::size_t max_nodes = 1024;
  std::chrono::milliseconds time_budget{0};   // 0 ⇒ sem relógio (determinismo garantido)
  std::size_t memory_budget_bytes = 0;        // 0 ⇒ sem teto (comportamento desktop)
  bool exceeds(std::size_t nodes) const;
  bool exceeds_memory(std::size_t estimated_bytes) const;
};
enum class LimitExceeded { None, RecursionDepth, Iterations, NodeBudget, MemoryBudget };
```

Determinismo (C1) vale com `time_budget = 0`. Com relógio ligado, o resultado pode variar entre execuções
e **obrigatoriamente** reporta `StopReason::TimeBudget`.

### Tamanho real dos artefatos (MinSizeRel, Linux/WSL)

| Artefato | sem flags extras | + `--gc-sections` | com exceções (referência) |
| --- | --- | --- | --- |
| `symmath_demo` | 112 KB | **69 KB** | 133 KB |
| `symmath_usage_test` | 164 KB | 116 KB | 202 KB |
| `symmath_api_test` | 262 KB | 262 KB | 350 KB |

Três leituras honestas daqui:

1. `--gc-sections` corta 39% onde há stubs não referenciados e **nada** nos testes — que exercitam tudo
   por construção. Não é defeito da ferramenta, é evidência do papel dela;
2. tirar exceções/RTTI vale ~24%, mas `.eh_frame` persiste (6,3 KiB): o resíduo vem do libstdc++, não
   nosso código;
3. `strip` leva 69 KB → 51 KB sem tocar em RAM — são tabelas de símbolos, ganho gratuito para flash.

O que ainda falta para ESP32 (registrado como D25/D26): alocador injetado, nó compacto com
identificadores internados, traversal iterativo com pilha limitada, relógio injetado e retirada de
`ostringstream` do caminho interno de formatação.

---

## 5. Build

| Opção | Default | Efeito |
| --- | --- | --- |
| `SYMMATH_ALLOW_EXCEPTIONS` | OFF | liga lançamentos **só para diagnóstico em host**; no caminho embarcado entrada inválida vira trap |
| `SYMMATH_EMBEDDED_FLAGS` | OFF | `-ffunction-sections`/`-fdata-sections` + `--gc-sections` (~40% menos binário) |
| `SYMMATH_STRICT_CHECKS` | OFF | inclui clang-tidy com baseline no ctest (~12 s) |
| `SYMMATH_SANITIZED_WSL` | OFF | registra teste ASan/UBSan/LSan rodando no WSL |
| `CHECK_JOBS` | 6 | jobs usados pelo alvo `check` |

Modo sem exceções aplica `-fno-exceptions -fno-rtti` (GCC/Clang) ou `/GR-` (MSVC) e define
`SYMMATH_NO_EXCEPTIONS` publicamente, para que headers e testes saibam qual modo estão compilados.
Não há dependência real de RTTI no código (zero `typeid`/`dynamic_cast`).

Custo de ciclo medido: **~10 s** de build limpo completo (configure 2,3 s + compilação 6,2 s + suíte
1,7 s). Antes das otimizações eram ~30 s, sendo que os testes levavam 0,3 s — o peso estava em
verificações de consistência mal escritas (um grep por símbolo; um `awk` dentro de laço).

---

## 6. Testes

Dois binários, papéis distintos — não são redundantes:

| Binário | Pergunta que responde | Verificações |
| --- | --- | --- |
| `symmath_api_test` | a API tem a **forma** certa e é funcionalmente pura? | 479 |
| `symmath_usage_test` | alguém consegue **usar** a API num fluxo real? (20 cenários) | 125 |

O harness é compartilhado (`tests/harness.hpp`): contagem, `check`/`check_dump`, grupo corrente e
`run()`/`scenario()` isolando exceção por grupo. A macro `EXPECT_REJECT` é agnóstica ao modo de
compilação: verifica o lançamento quando há exceção e **registra a limitação** quando não há — nunca
simula cobertura.

Grupos de tripwire ficam em `limitacoes-conhecidas`, referenciando D3/D12/D4: falha ali significa
"decisão avançou", não "regressão introduzida".

Sanitização de memória real só existe em Linux (MinGW não traz runtimes de ASan; clang exige MSVC).
A detecção foi **provada** com bug injetado — overflow de heap reportado e exit ≠ 0 — porque exit code
limpo seria indistinguível de sanitizer desligado.

---

## 7. Decisões

Tabela condensada; a justificativa completa está em `docs/archive/API_v1_pre_reescrita.md` e no log do git.

| ID | Tema | Estado |
| --- | --- | --- |
| D7 | Corpo numérico | **resolvido**: `Integer` próprio, `Rational` sem teto |
| D8 | Erros | exceção → **trap por padrão** (D26); statuses estruturados continuam |
| D9/D10 | closures em padrões, função-valor | resolvidos (`NamedPredicate`, `apply_term`) |
| D11 | Internalizar `Node` + fábricas validadas | pendente — **pré-requisito** do alvo embarcado |
| D12 | Normalização na construção | pendente; escolha registrada foi "na construção", com exceção obrigatória de `Hold`/`Inactive` |
| D13–D16 | contexto de laço, motivos de parada, relacionais, cálculo de limites | registrados |
| D17–D21 | operandos nulos, colisões de nome, nomes reservados, precedência `stop_reason`/`failure`, validação de `Index` | resolvidos |
| D15 | Semântica dos relacionais | parcial: construção existe; faltam valor de verdade, dobra entre literais e impressão matemática |
| D22/D23 | tamanho base de enums; parâmetros simétricos | adiados por decisão registrada |
| D24 | Sanitização | resolvida via WSL, com detecção provada |
| D25 | Orçamento restrito | parcial: tetos de bytes + `estimate_footprint`; faltam arena/nó compacto/traversal iterativo |
| D26 | Exception-free | **resolvido**: padrão obrigatório; opção de diagnóstico em host |
| D27 | `Identifier` sem heap | parcial: buffer fixo e limite explícito resolvidos; `<sstream>` do formatador pendente |
| D28 | Torre numérica: `Integer` ⊂ racional ⊂ real exato ⊂ complexo | resolvido quanto à forma: nó `Complex` com **duas partes reais** (`complex_number(re, im)`), impressão `3+4i`/`3-4i` e colapso quando a parte imaginária é literal zero. "Real" aqui é EXATO — inclui irracionais simbólicos como `sqrt(2)`. Ordenação virou tipada (`OrderResult`): complexo devolve `NotComparable` porque não tem ordem total. Limite registrado: nada prova que as partes são reais — isso exige o motor de provas (D11/D15) | feito |
| D29 | Porta para valor aproximado (`Numeric`) | resolvido com fronteira explícita: `Numeric` guarda um `double`, construtor é `explicit` (nada de conversão implícita a partir de float), comparação exige tolerância NOMEADA — não há `operator==` justamente porque `0.1 + 0.2 != 0.3`. Na árvore vira nó `NodeType::Numeric` impresso como `~0.500000`, distinto de `Rational` exato. Operações exatas devem recusar operandos aproximados; enquanto são stub, a distinção é verificável pelo tipo do nó | feito |

---

## 8. Roteiro

Ordem depende de decisões abertas, não de preferências:

1. **D11** — internalizar `Node`, fábricas validadas, nó compacto com arena explícita e identificadores
   internados. Só 3 call sites fora do core dependem da forma atual, então é o momento mais barato;
2. **D7 já concluído** destrava coeficientes → passo 1 do roadmap: forma canônica de polinômio
   (monômio → mapa de coeficientes), que também tipa os parâmetros simétricos (D23);
3. **D12** — normalização na construção, com `Hold`/`Inactive` escapando por contrato;
4. **D15** — fechar semântica dos relacionais, pré-requisito do solver;
5. Algoritmos: `diff` (cadeia/produto/suma) → `series` → `limit` sobre série → `integrate`; depois
   solver linear exato, polinomial univariada, sistemas, transcendental.

Cada algoritmo entra com property test: `expand(factor(p)) ≡ p`, `diff(integrate(f,x),x) ≡ f`,
 completeza por Sturm. Property tests vieram junto do primeiro algoritmo real, não antes.

---

## Apêndice A — Mapeamento Wolfram → SymMath

| Wolfram | SymMath | Nota |
| --- | --- | --- |
| `Expand`, `Factor`, `Simplify` | `algebra/expand.hpp`, `factor.hpp`, `simplify.hpp` | opções espelham `Method`/`TransformationFunctions` |
| `Apart`, `Together`, `Cancel` | `algebra/rational.hpp` | `cancel_with_domain` devolve domínio junto |
| `D`, `Derivative` | `calculus/differentiate.hpp` | operador (`derivative_of`) e expressão (`differentiate`) separados |
| `Series` | `calculus/series.hpp` | ordem = primeiro expoente **omitido**; ponto aceita ∞ |
| `Limit` | `calculus/limit.hpp` | `LimitPoint`, direção tipada, variantes multivariada/aninhada |
| `Integrate` | `calculus/integrate.hpp` | `ConditionPolicy` com quatro comportamentos |
| `Solve`/`Reduce`/`FindInstance` | `solver/solve.hpp` | `Reduce` devolve afirmação lógica (`ReductionResult`) |
| `NSolve`/`FindRoot`/`NIntegrate` | `solver/numeric.hpp` | incerteza viaja em cotas racionais, não em float |

## Apêndice B — Inventário de arquivos

| Caminho | Papel |
| --- | --- |
| `include/symmath/core|algebra|engine|calculus|solver` | headers públicos (assinaturas no Apêndice E) |
| `src/**` | implementações stub |
| `tests/api_shape_test.cpp` | contratos de forma e pureza (479 verificações) |
| `tests/usage_scenarios_test.cpp` | cenários de uso — 20 fluxos completos (125 verificações) |
| `tests/harness.hpp` | harness compartilhado, agnóstico ao modo de exceção |
| `examples/physics_throw.cpp` | formulação de problema físico + conferência externa |
| `tools/*.sh` | verificações: inventário, assinaturas, cobertura, análise estática, sanitização, tamanho |

## Apêndice C — Proveniência

Assinaturas de cálculo foram extraídas de páginas da Wolfram via `curl` quando possível; o que veio de
memória está marcado como inferido no documento arquivado. Nenhum trecho de código de terceiros foi
copiado: as análises de CAS embarcado (MIT) ficaram no nível de ideias, registradas em D25/D25b, e as
páginas da Wolfram em Apêndice A.

---

<!-- MARCADORES DE APÊNDICES GERADOS: mantidos pelas ferramentas -->

---


---


---


---


---


---


---


---


---

## Apêndice D — Inventário completo de símbolos públicos

Gerado por `tools/regen_api_inventory.sh`; não é prosa. Se o código mudar, regere.

`algebra/complex.hpp`

```
complex_expand
```

`algebra/expand.hpp`

```
expand expand_all
```

`algebra/factor.hpp`

```
factor factor_complete factor_list factor_terms factor_terms_list
```

`algebra/polynomial.hpp`

```
coefficient coefficient_list coefficient_rules collect degree exponent monomial_list 
polynomial_gcd polynomial_quotient polynomial_remainder terms_list
```

`algebra/rational.hpp`

```
apart cancel cancel_with_domain domain_restrictions together
```

`algebra/simplify.hpp`

```
best_candidate candidate_forms default_transformations full_simplify refine simplify 
transformation_scope_name
```

`algebra/structural.hpp`

```
denominator evaluate_numeric first last length numerator part part_path substitute
```

`algebra/trigonometric.hpp`

```
exp_to_trig function_expand power_expand trig_expand trig_factor trig_reduce trig_to_exp
```

`calculus/differentiate.hpp`

```
derivative_of derivative_orders diff_var differentiate is_derivative_operator operator_form 
total_order
```

`calculus/integrate.hpp`

```
antiderivative_domain_name constant_policy_name integrate integrate_definite 
integrate_iterated integration_status_name
```

`calculus/limit.hpp`

```
direction_kind_name limit limit_multivariate limit_nested limit_point limit_status_name
```

`calculus/series.hpp`

```
big_o compose_series has_residual_term normal_series series taylor truncate_to_order
```

`core/assumptions.hpp`

```
assumptions condition_policy_name conjunction equal greater integer less nonzero positive 
predicate_kind_name real
```

`core/attributes.hpp`

```
attribute_name attributes
```

`core/complexity.hpp`

```
estimate_footprint evaluate_cost leaf_count_cost node_count_cost with_penalty
```

`core/constants.hpp`

```
euler imaginary_unit is_constant_named pi
```

`core/equivalence.hpp`

```
compare_values equivalent order_result_name
```

`core/expression.hpp`

```
abs add apply_function apply_to_args approximate catalog_fn_names complex_imaginary_part 
complex_infinity complex_number complex_real_part cond_and cond_equal cond_greater 
cond_less cond_not cond_not_equal cond_or constant cos count_nodes custom_function 
custom_function_name derivative_term exp expr_equal expression_head extended_kind_name 
extended_kind_of fn_kind_name fn_kind_of gamma hold hold_kind_name hold_kind_of inactive 
indeterminate is_approximate is_complex_number is_conditional is_custom_function 
is_derivative is_extended is_held is_inactive is_list is_piecewise is_root_object lambda 
list log make_add make_fn make_mul make_pow mul negative_infinity node_type_name number 
numeric_value_of piecewise positive_infinity pow rational rebuild root_of sin sqrt symbol 
tan
```

`core/failure.hpp`

```
failure_kind_name is_failure
```

`core/format.hpp`

```
format format_into join
```

`core/head.hpp`

```
head head_kind_name
```

`core/identifier.hpp`

```
identifier_text
```

`core/index.hpp`

```
all from_end index_equal index_kind_name position span
```

`core/integer.hpp`

```
hash_integer
```

`core/node_invariants.hpp`

```
invariant_violation node_invariants_hold
```

`core/rational_value.hpp`

```
igcd
```

`core/symbol.hpp`

```
is_constant is_operator is_rational is_symbol symbol_of
```

`engine/composition.hpp`

```
apply_term compose compose_functions fixed_point fold_left map_at_levels map_terms 
map_thread nest nest_list nest_while select_subexpressions
```

`engine/definitions.hpp`

```
definition_table evaluation_strategy_name rewrite rule_delayed rule_immediate
```

`engine/limits.hpp`

```
default_limits limit_exceeded_name
```

`engine/patterns.hpp`

```
alternative any apply_at_levels conditional format match match_q match_with_bindings 
of_type optional pattern_equal pattern_equality pattern_equality_name pattern_kind_name 
replace_all replace_at_levels replace_part satisfying sequence_any variable
```

`engine/rules.hpp`

```
algebraic_rules complex_rules polynomial_rules rational_rules special_function_rules 
stop_reason_name transform transformation_rules trigonometric_rules union_of
```

`engine/status.hpp`

```
declared_operations is_debug_stub_build operation_is_stub operation_name symmath_version
```

`engine/traversal.hpp`

```
at_depth every_level first_level including_root level_spec_equal
```

`solver/numeric.hpp`

```
bounded_roots bracketed_root definite_integral
```

`solver/solve.hpp`

```
closed_form_policy_name find_instance reduce_equations solve solve_domain_name 
solve_status_name solve_values
```

_Total de funções livres listadas: 258._

---

## Apêndice E — Assinaturas reais extraídas dos headers

Gerado por `tools/gen_api_surface.sh`: estas linhas saíram dos headers, não da memória.
Comentários foram removidos; tipos e aridades são os reais.

### `algebra/complex.hpp`

```cpp
Expression complex_expand(const Expression& expression);
Expression complex_expand(const Expression& expression, const Assumptions& assumptions);
```

### `algebra/expand.hpp`

```cpp
Expression expand(const Expression& expression);
Expression expand(const Expression& expression, const Assumptions& assumptions);
Expression expand_all(const Expression& expression);
Expression expand_all(const Expression& expression, const Assumptions& assumptions);
```

### `algebra/factor.hpp`

```cpp
Expression factor(const Expression& expression);
Expression factor(const Expression& expression, const Assumptions& assumptions);
Expression factor_terms(const Expression& expression, const Expression& variable);
std::vector<FactorEntry> factor_list(const Expression& expression);
Expression factor_complete(const Expression& expression);
Expression factor_complete(const Expression& expression, const Assumptions& assumptions);
FactorTermsResult factor_terms_list(const Expression& expression);
```

### `algebra/polynomial.hpp`

```cpp
Expression collect(const Expression& expression, const Expression& variable);
Expression coefficient(const Expression& expression, const Expression& variable);
Expression coefficient(const Expression& expression, const Expression& variable, long long n);
std::vector<CoefficientRule> coefficient_rules(const Expression& expression);
std::vector<Expression> monomial_list(const Expression& expression);
std::vector<Expression> terms_list(const Expression& expression);
Expression exponent(const Expression& expression, const Expression& variable);
DegreeResult degree(const Expression& expression, const Expression& variable);
Expression polynomial_gcd(const Expression& a, const Expression& b);
```

### `algebra/rational.hpp`

```cpp
Expression together(const Expression& expression);
Expression apart(const Expression& expression);
Expression apart(const Expression& expression, const Expression& variable);
Expression cancel(const Expression& expression);
GuardedExpression cancel_with_domain(const Expression& expression);
std::vector<DomainRestriction> domain_restrictions(const Expression& original);
```

### `algebra/simplify.hpp`

```cpp
enum class TransformationScope { Automatic, Extended };
const char* transformation_scope_name(TransformationScope scope);
std::vector<ExprFunction> default_transformations(TransformationScope scope);
Expression simplify(const Expression& expression);
Expression simplify(const Expression& expression, const Assumptions& assumptions);
Expression full_simplify(const Expression& expression);
Expression full_simplify(const Expression& expression, const Assumptions& assumptions);
Expression refine(const Expression& expression, const Assumptions& assumptions);
```

### `algebra/structural.hpp`

```cpp
Expression numerator(const Expression& expression);
Expression denominator(const Expression& expression);
Expression part(const Expression& expression, const Index& index);
Expression first(const Expression& expression);
Expression last(const Expression& expression);
Expression part_path(const Expression& expression, std::initializer_list<Index> indices);
long long length(const Expression& expression);
Expression evaluate_numeric(const Expression& expression);
Expression evaluate_numeric(const Expression& expression, const Assumptions& assumptions);
```

### `algebra/trigonometric.hpp`

```cpp
Expression trig_expand(const Expression& expression);
Expression trig_factor(const Expression& expression);
Expression trig_reduce(const Expression& expression);
Expression trig_to_exp(const Expression& expression);
Expression exp_to_trig(const Expression& expression);
Expression function_expand(const Expression& expression);
Expression power_expand(const Expression& expression, const Assumptions& assumptions);
Expression power_expand(const Expression& expression, bool allow_conditional = false);
```

### `calculus/differentiate.hpp`

```cpp
inline DiffVar diff_var(const Expression& variable, const Expression& order = Expression()) {
Expression differentiate(const Expression& expression, const Expression& variable);
Expression differentiate(const Expression& expression, const Expression& variable, long long order);
Expression differentiate(const Expression& expression, std::initializer_list<DiffVar> variables);
Expression derivative_of(const Expression& function_term, const std::vector<long long>& orders);
bool is_derivative_operator(const Expression& expression);
std::vector<long long> derivative_orders(const Expression& expression);
long long total_order(const Expression& operator_expression);
ExprFunction operator_form(const Expression& operator_expression);
```

### `calculus/integrate.hpp`

```cpp
enum class ConstantPolicy { NamedConstant, IndexedConstants, None };
const char* constant_policy_name(ConstantPolicy policy);
enum class AntiderivativeDomain { Complex, Real };
const char* antiderivative_domain_name(AntiderivativeDomain domain);
enum class IntegrationStatus {
const char* integration_status_name(IntegrationStatus status);
```

### `calculus/limit.hpp`

```cpp
enum class DirectionKind { TwoSided, FromAbove, FromBelow, Complex, Angle };
const char* direction_kind_name(DirectionKind kind);
enum class LimitStatus { Exists, DoesNotExist, Bounded, Unknown };
const char* limit_status_name(LimitStatus status);
```

### `calculus/series.hpp`

```cpp
SeriesData taylor(const Expression& expression, const Expression& variable, long long order);
Expression normal_series(const SeriesData& data);
Expression compose_series(const Expression& outer_series, const Expression& inner_series);
Expression big_o(const Expression& term, long long order);
bool has_residual_term(const Expression& expression);
```

### `core/assumptions.hpp`

```cpp
enum class PredicateKind { Real, Integer, Positive, Nonzero, Greater, Less, Equal };
const char* predicate_kind_name(PredicateKind kind);
Assumptions conjunction(const Assumptions& a, const Assumptions& b);
Assumptions operator&&(const Assumptions& a, const Assumptions& b);
Assumption real(const Expression& x);
Assumption integer(const Expression& n);
Assumption positive(const Expression& x);
Assumption nonzero(const Expression& x);
Assumption greater(const Expression& lhs, const Expression& rhs);
Assumption less(const Expression& lhs, const Expression& rhs);
Assumption equal(const Expression& lhs, const Expression& rhs);
Assumptions assumptions(std::initializer_list<Assumption> items);
enum class ConditionPolicy { Automatic, Always, Never, RejectConditional };
const char* condition_policy_name(ConditionPolicy policy);
```

### `core/attributes.hpp`

```cpp
enum class Attribute {
const char* attribute_name(Attribute attribute);
SymbolAttributes attributes(std::initializer_list<Attribute> list);
```

### `core/complexity.hpp`

```cpp
using ComplexityFunction = std::function<long long(const Expression&)>;
ComplexityFunction node_count_cost();
ComplexityFunction leaf_count_cost();
long long evaluate_cost(const ComplexityFunction& cost, const Expression& expression);
std::size_t estimate_footprint(const Expression& expression);
```

### `core/constants.hpp`

```cpp
inline Expression pi() { return constant("pi"); }
inline Expression euler() { return constant("e"); }
inline Expression imaginary_unit() { return constant("i"); }
bool is_constant_named(const Expression& expression, std::string_view name);
```

### `core/equivalence.hpp`

```cpp
bool equivalent(const Expression& left, const Expression& right);
enum class OrderResult { Less, Equal, Greater, NotComparable };
const char* order_result_name(OrderResult result);
OrderResult compare_values(const Expression& left, const Expression& right);
```

### `core/expression.hpp`

```cpp
enum class NodeType {
enum class ExtendedKind { PosInfinity, NegInfinity, ComplexInfinity, Indeterminate };
const char* extended_kind_name(ExtendedKind kind);
const char* node_type_name(NodeType type);
enum class FnKind {
FnKind fn_kind_of(std::string_view name);
std::string_view fn_kind_name(FnKind kind);
std::vector<std::string_view> catalog_fn_names();
Expression symbol(std::string_view name);
Expression symbol(const Identifier& id);
Expression constant(std::string_view name);
Expression complex_number(const Expression& real_part, const Expression& imaginary_part);
Expression approximate(Numeric value);
bool is_approximate(const Expression& value);
Numeric numeric_value_of(const Expression& value);
Expression complex_real_part(const Expression& value);
Expression complex_imaginary_part(const Expression& value);
bool is_complex_number(const Expression& value);
Expression number(long long value);
Expression rational(long long numerator, long long denominator);
Expression number(const Integer& value);
Expression rational(const Integer& numerator, const Integer& denominator);
Expression make_add(const std::vector<Expression>& terms);
Expression make_mul(const std::vector<Expression>& factors);
Expression make_pow(const Expression& base, const Expression& exponent);
Expression make_fn(FnKind kind, const std::vector<Expression>& args);
Expression lambda(const std::vector<Identifier>& parameters, const Expression& body);
enum class HoldKind { None, All, First, Rest };
const char* hold_kind_name(HoldKind kind);
Expression hold(HoldKind kind, const std::vector<Expression>& arguments);
HoldKind hold_kind_of(const Expression& expression);
bool is_held(const Expression& expression);
Expression list(std::initializer_list<Expression> elements);
Expression list(const std::vector<Expression>& elements);
bool is_list(const Expression& expression);
Expression rebuild(NodeType head, const std::vector<Expression>& arguments);
Expression positive_infinity();
Expression negative_infinity();
Expression complex_infinity();
Expression indeterminate();
bool is_extended(const Expression& expression);
ExtendedKind extended_kind_of(const Expression& expression);
Expression custom_function(Identifier name, const std::vector<Expression>& arguments);
bool is_custom_function(const Expression& expression);
Identifier custom_function_name(const Expression& expression);
Expression inactive(const Expression& expression);
bool is_inactive(const Expression& expression);
Expression cond_equal(const Expression& left, const Expression& right);
Expression cond_not_equal(const Expression& left, const Expression& right);
Expression cond_less(const Expression& left, const Expression& right);
Expression cond_greater(const Expression& left, const Expression& right);
Expression cond_and(std::initializer_list<Expression> operands);
Expression cond_or(std::initializer_list<Expression> operands);
Expression cond_not(const Expression& operand);
bool is_conditional(const Expression& expression);
Expression root_of(const Expression& polynomial, long long index);
bool is_root_object(const Expression& expression);
bool is_piecewise(const Expression& expression);
bool is_derivative(const Expression& expression);
Expression apply_to_args(const Expression& function_term, const Expression& target);
NodeType expression_head(const Expression& expression);
Expression add(std::initializer_list<Expression> terms);
Expression mul(std::initializer_list<Expression> factors);
Expression operator+(Expression a);
Expression operator-(Expression a);
Expression operator+(const Expression& a, const Expression& b);
Expression operator-(const Expression& a, const Expression& b);
Expression operator*(const Expression& a, const Expression& b);
Expression operator/(const Expression& a, const Expression& b);
Expression operator^(const Expression& a, const Expression& b);
Expression pow(const Expression& base, const Expression& exponent);
Expression pow(const Expression& base, long long exponent);
inline Expression operator+(long long a, const Expression& b) { return number(a) + b; }
inline Expression operator-(long long a, const Expression& b) { return number(a) - b; }
inline Expression operator*(long long a, const Expression& b) { return number(a) * b; }
inline Expression operator/(long long a, const Expression& b) { return number(a) / b; }
inline Expression operator+(const Expression& a, long long b) { return a + number(b); }
inline Expression operator-(const Expression& a, long long b) { return a - number(b); }
inline Expression operator*(const Expression& a, long long b) { return a * number(b); }
inline Expression operator/(const Expression& a, long long b) { return a / number(b); }
Expression sin(const Expression& x);
Expression cos(const Expression& x);
Expression tan(const Expression& x);
Expression exp(const Expression& x);
Expression log(const Expression& x);
Expression gamma(const Expression& x);
Expression abs(const Expression& x);
Expression sqrt(const Expression& x);
bool expr_equal(const Expression& a, const Expression& b);
std::size_t count_nodes(const Expression& e);
std::ostream& operator<<(std::ostream& os, const Expression& e);
```

### `core/failure.hpp`

```cpp
enum class FailureKind {
const char* failure_kind_name(FailureKind kind);
bool is_failure(FailureKind kind);
```

### `core/format.hpp`

```cpp
std::string format(const Expression& expression);
std::string format(const Assumption& assumption);
std::string format(const Assumptions& assumptions);
std::size_t format_into(const Expression& expression, char* buffer, std::size_t capacity);
```

### `core/head.hpp`

```cpp
enum class HeadKind { Structural, Symbolic, Functional };
Head head(const Expression& expression);
std::string_view head_kind_name(HeadKind kind);
```

### `core/identifier.hpp`

```cpp
std::string_view identifier_text(const Identifier& id);
```

### `core/identifier_generator.hpp`

```cpp
```

### `core/index.hpp`

```cpp
enum class IndexKind { Position, FromEnd, All, Span };
const char* index_kind_name(IndexKind kind);
inline Index position(long long n) {
inline Index from_end(long long n) {
inline Index all() { return Index{IndexKind::All, 0, 0}; }
inline Index span(long long from, long long to) {
bool index_equal(const Index& left, const Index& right);
```

### `core/integer.hpp`

```cpp
std::ostream& operator<<(std::ostream& os, const Integer& value);
std::size_t hash_integer(const Integer& value) noexcept;
```

### `core/node_invariants.hpp`

```cpp
bool node_invariants_hold(const Expression& expression);
const char* invariant_violation(const Expression& expression);
```

### `core/numeric_value.hpp`

```cpp
inline constexpr double kDefaultTolerance = 1e-12;
inline constexpr double kDisplayDecimals = 6;
```

### `core/rational_value.hpp`

```cpp
Integer igcd(const Integer& a, const Integer& b);
std::ostream& operator<<(std::ostream& os, const Rational& value);
```

### `core/symbol.hpp`

```cpp
bool is_symbol(const Expression& expression);
bool is_constant(const Expression& expression);
bool is_rational(const Expression& expression);
bool is_operator(const Expression& expression);
Identifier symbol_of(const Expression& expression);
```

### `core/trap.hpp`

```cpp
```

### `engine/composition.hpp`

```cpp
using ExprFunction = std::function<Expression(const Expression&)>;
using ExpressionPredicate = std::function<bool(const Expression&)>;
using ExprBinary = std::function<Expression(const Expression&, const Expression&)>;
using ExprMultiFunction = std::function<Expression(const std::vector<Expression>&)>;
ExprFunction apply_term(const Expression& function_term);
Expression map_terms(const Expression& expression, ExprFunction function);
Expression map_at_levels(const Expression& expression, ExprFunction function, LevelSpec levels);
ExprFunction compose_functions(ExprFunction outer, ExprFunction inner);
Expression nest(const Expression& expression, long long times, ExprFunction function);
Expression fixed_point(const Expression& expression, ExprFunction function);
```

### `engine/definitions.hpp`

```cpp
enum class EvaluationStrategy { Sequential, LeftmostOutermost, LeftmostInnermost };
const char* evaluation_strategy_name(EvaluationStrategy strategy);
RewriteRule rule_immediate(RuleId id, Pattern left, const Expression& replacement);
RewriteTable definition_table(std::initializer_list<std::pair<const Identifier&, RewriteRule>> initial);
RewriteOutcome rewrite(const Expression& expression, const RewriteTable& table);
```

### `engine/limits.hpp`

```cpp
enum class LimitExceeded { None, RecursionDepth, Iterations, NodeBudget, MemoryBudget };
const char* limit_exceeded_name(LimitExceeded reason);
ResourceLimits default_limits();
```

### `engine/patterns.hpp`

```cpp
enum class PatternKind { Any, OfType, Variable, Conditional, Alternative, OptionalPart, SequenceAny, Satisfying };
const char* pattern_kind_name(PatternKind kind);
using PatternTest = std::function<bool(const Expression&)>;
Pattern any();
Pattern of_type(NodeType target);
Pattern variable(Identifier name);
Pattern conditional(Pattern inner, const NamedPredicate& predicate);
Pattern alternative(std::initializer_list<Pattern> branches);
Pattern optional(Pattern inner, Expression fallback);
Pattern sequence_any();
Pattern satisfying(const NamedPredicate& predicate);
bool pattern_equal(const Pattern& left, const Pattern& right);
enum class PatternEquality { Equal, Different, Indeterminate };
const char* pattern_equality_name(PatternEquality equality);
PatternEquality pattern_equality(const Pattern& left, const Pattern& right);
std::string format(const MatchResult& result);
bool match(const Expression& expression, const Pattern& pattern);
MatchResult match_with_bindings(const Expression& expression, const Pattern& pattern);
bool match_q(const Expression& expression, const Pattern& pattern);
```

### `engine/rules.hpp`

```cpp
using RuleFunction = std::function<RuleResult(const Expression&, const TransformContext&)>;
RuleSet algebraic_rules();
RuleSet polynomial_rules();
RuleSet rational_rules();
RuleSet trigonometric_rules();
RuleSet complex_rules();
RuleSet special_function_rules();
RuleSet union_of(const RuleSet& left, const RuleSet& right);
RuleSet operator|(const RuleSet& left, const RuleSet& right);
RuleSet transformation_rules(std::initializer_list<RuleSet> sets);
enum class StopReason {
const char* stop_reason_name(StopReason reason);
TransformResult transform(const Expression& expression, const RuleSet& rules);
```

### `engine/status.hpp`

```cpp
enum class Operation {
const char* symmath_version();
bool is_debug_stub_build();
std::vector<Operation> declared_operations();
const char* operation_name(Operation operation);
bool operation_is_stub(Operation operation);
```

### `engine/traversal.hpp`

```cpp
inline LevelSpec every_level() { return LevelSpec{-1, false}; }
inline LevelSpec including_root() { return LevelSpec{-1, true}; }
inline LevelSpec at_depth(long long depth) { return LevelSpec{depth, depth == 0}; }
inline LevelSpec first_level() { return LevelSpec{1, false}; }
bool level_spec_equal(const LevelSpec& left, const LevelSpec& right);
```

### `solver/numeric.hpp`

```cpp
```

### `solver/solve.hpp`

```cpp
enum class SolveMode { Generic, Complete };
enum class SolveDomain { Complex, Real, Integer };
const char* solve_domain_name(SolveDomain domain);
enum class SolveStatus { Complete, Generic, BranchLimited, Unknown };
const char* solve_status_name(SolveStatus status);
enum class ClosedFormPolicy { Radicals, RootObjects };
const char* closed_form_policy_name(ClosedFormPolicy policy);
```

