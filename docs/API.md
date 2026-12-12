# SymMath — Documentação da API (estágio esqueleto)

**Versão:** 0.2.0-skeleton · **Data do inventário:** ver `git log` / `CMakeLists.txt`
**Público-alvo deste documento:** revisão por especialista em sistemas de computação simbólica.
O objetivo é submeter a *superfície* da API (nomes, aridades, tipos, contratos) antes de
implementar qualquer algoritmo algébrico.

Como verificar tudo aqui: o repositório compila e roda testes.

```sh
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build -j4
./build/symmath_demo.exe      # esperado-vs-obtido por operação
cd build && ctest             # 221 verificações de forma/contrato
```

---

## 0. Changelog de contratos — adoção do `docs/feedback.txt`

| Item do feedback | Mudança no código | Estado |
| --- | --- | --- |
| 3.4 contrato insuficiente de regra | `RuleResult{applied, expression}` + fábricas `produced()`/`not_applicable()`; `RuleFunction` devolve `RuleResult` | **implementado** |
| 5.3 motivos de parada | `StopReason` ganha `RecursionLimit`, `CycleDetected`, `TimeBudget` | **implementado** |
| 5.4 orçamento temporal simétrico | `ResourceLimits` passa a conter `time_budget`; campo removido de `SimplifyOptions` | **implementado** |
| 5.2 `degree` sobrecarregado | `DegreeResult{is_polynomial, is_zero, degree}` | **implementado** |
| 5.1 retorno ambíguo | `FactorTermsResult{content, primitive_part}` substituindo `FactorEntry` | **implementado** |
| D6 cabeçalhos fechados | novo `core/head.hpp`: `Head` (`Structural`/`Symbolic`/`Functional`) + `head(e)`; `expression_head` segue disponível como classificação estrutural | **implementado** |
| D9 closures em `pattern_equal` | `NamedPredicate{id, test}`; padronado sem identidade **nunca** iguala outro padrão | **implementado** |
| D10 ergonomia de função-valor | `apply_term(const Expression&) -> ExprFunction` | **implementado** |
| D3 equivalência vs igualdade | novo `core/equivalence.hpp`: `equivalent(a, b[, hyp/EquivalenceQuery])`; stub só prova igualdade estrutural | **implementado (interface)** |
| 3.5 modelo de domínio | `GuardedExpression{expression, conditions}` + `cancel_with_domain(e)` | **implementado (interface)** |
| 3.1 invariantes de construção | `node_invariants_hold()` / `invariant_violation()` como verificador explícito; teste fixa que `Pow` com um operando viola a invariante | parcial — falta internalizar `Node` e usar fábricas `detail::` |
| 3.3 contrato de erros | novo `core/failure.hpp`: `FailureKind{None, NotSupported, InvalidArgument, ResourceLimit}`; `TransformResult`/`RewriteOutcome` ganham `failure` + `failed()`; stubs passam a se declarar `NotSupported` | **implementado** |
| 3.7 despacho da `RewriteTable` | semântica formalizada no header: `subject` = definição por símbolo/cabeçalho, tentativa em ordem de inserção, `stop_on_first_match`; percurso sai da tabela e vem de `LevelSpec` (`rewrite(..., options, levels)`) | **implementado (contrato)** |
| 5.5 casos extremos de `Index` | contratos escritos no header: `position(0)` inválido, negativos exigem `from_end`, `from_end(0)` inválido, `span(a,b)` com `a>b` ⇒ seleção vazia, fora dos limites ⇒ `Expression()` | **documentado** |
| D2 identificadores internos | novo `core/identifier_generator.hpp`: `IdentifierGenerator` imutável e determinístico (`generate()`, `advance()`), sem contador global | **implementado (contrato)** |
| 3.2 inteiros arbitrários | — | **decisão registrada, implementação fora de escopo** (ver D7) |

Sobre D7: a direção aprovada é migrar `Literal` para inteiros de precisão arbitrária
**antes** de qualquer representação polinomial (coeficientes em `long long` herdam o limite).
Nada foi implementado aqui propositalmente: este estágio testa consistência de API, não
mecânica numérica. O registro abaixo documenta a decisão para que o Algebra Engine a honre.

```text
D7 — corpo de Literal (decisão registrada, não implementada)
  direção:   Integer/Rational de precisao arbitraria antes de polinomios
  motivacao: coeficientes em long long limitam fatoracao, mdc e comparacao cruzada;
             normalizacao de fracao e abs tambem transbordam (LLONG_MIN)
  fronteira:  aritmetica exata pertence a um modulo numerico de baixo nivel,
             nao ao mecanismo de expansao/fatoracao
  pendente:  boost::multiprecision indisponivel offline -> decidir entre vendorizar
             ou escrever Integer proprio (~600-900 linhas, base 2^32)
  contrato atual: Literal permanece par de long long; overflow NAO e detectado
                  e deve ser tratado como decisao explicita quando o motor entrar
```

### Política de falhas (item 3.3)

| Situação | Representação |
| --- | --- |
| resultado matematicamente inexistente | `Expression()` (`is_null()`) |
| entrada fora do domínio | exceção (`std::domain_error`) na construção |
| limite computacional atingido | resultado estruturado com `StopReason` + `FailureKind::ResourceLimit` |
| operação sem implementação (estágio atual) | resultado devolve a entrada **e** declara `FailureKind::NotSupported` |

Motivos disponíveis: `StopReason { FixedPoint, MaxIterations, NodeLimit, RecursionLimit,
CycleDetected, TimeBudget, NoRules }` e `FailureKind { None, NotSupported, InvalidArgument,
ResourceLimit }`. Nenhum deles vira zero, lista vazia ou silêncio.

### Endereços e seus casos extremos (item 5.5)

| Caso | Contrato |
| --- | --- |
| `position(0)` | inválido — base 1 |
| `position(n < 0)` | inválido; use `from_end(-n)` (ambiguidade evitada por tipo, não por sinal) |
| `from_end(0)` | inválido |
| `span(a, b)` com `a > b` | seleção vazia, não erro |
| índice válido fora do alvo | `Expression()` (ausência) |
| `all()` em nó atômico | `Expression()` |

---

## 1. O que este estágio é (e não é)

É um **esqueleto executável**: todas as operações públicas declaradas existem com a
assinatura pretendida e podem ser chamadas, encadeadas e combinadas. Nenhuma opera
matematicamente. O que funciona de verdade é:

- construção e comparação de expressões (AST imutável);
- valores auxiliares tipados (`Literal`, `Identifier`, `Index`, `LevelSpec`,
  `ComplexityFunction`, `SymbolAttributes`, `Pattern`, `ResourceLimits`);
- tabelas imutáveis (`RewriteTable`, `Assumptions`, `RuleSet`, `SymbolAttributes`);
- formatador (`core/format.hpp`) e diagnóstico enumerado (`Operation`, `StopReason`).

O que **não** existe: normalização canônica, aritmética sobre `Literal`, casamento de
padrões, beta-redução, expansão, fatoração, simplificação, resolução, cálculo. Cada
stub carrega um `TODO(<Módulo dono>)` apontando onde a implementação vai morar.

### Convenção de contrato dos stubs

| Tipo de retorno | Comportamento do stub |
| --- | --- |
| `Expression` | devolve a própria entrada (`f(e) == e`) |
| `std::vector<Expression>` | devolve `{}` ou `{e}` quando o tipo é "lista de candidatas" |
| escalares (`long long`) | `-1` para "sem resultado" (`degree`), `0` para contagens triviais (`length`) |
| `MatchResult` | `MatchResult::unmatched()` |
| structs de saída | preenchidos com neutros + motivo (`StopReason::NoRules`) |

Essa convenção permite escrever testes e exemplos agora e trocar os corpos pelo motor
sem alterar nenhuma chamada do usuário.

---

## 2. Contratos de projeto

### C1 — Puramente funcional

Toda operação pública é uma função sobre valores imutáveis:

- **sem estado global** — não há registro de símbolos, contador de identificadores, cache
  nem singleton mutável; `symbol("x")` é função pura do nome;
- **sem parâmetros de saída** — regras são `Expression -> Expression`; coleções se
  compõem por cópia (`with_rule`, `with`, `operator|`, `conjunction`);
- **determinismo** — mesma entrada ⇒ mesma saída; a escolha entre formas candidatas em
  `simplify` também deve ser determinística (isso está sob teste);
- **ausência de resultado** é `Expression` nula (`is_null()`), nunca exceção de fluxo;
- **library stateless** ⇒ leitura concorrente é segura por construção (nenhum dado
  compartilhado mutável no momento).

Consequências já aceitas: não há `SetDelayed`, `$Pre`/`$Post`, nem `Module` implícito.
Definições e limites são *valores* passados às funções (ver §7 e decisão D1).

### C2 — Sem strings na semântica

A AST não carrega texto. Texto aparece apenas na borda.

| Concepto | Representação | Onde o texto vive |
| --- | --- | --- |
| identidade de símbolo | `Identifier` (token atômico) | `debug_text()`, só para impressão |
| constante numérica | `Literal` (par de inteiros normalizado) | `operator<<` do formatador |
| função elementar | `FnKind` (enumerador) | `fn_kind_name()` |
| cabeçalho de nó | `NodeType` (enumerador) | `node_type_name()` |
| motivo de parada | `StopReason` | `stop_reason_name()` |
| operação registrada | `Operation` | `operation_name()` |
| regra identificada | `RuleId` (`unsigned`) | nada |
| endereço de parte | `Index` + `IndexKind` | `index_kind_name()` |

Igualdade é **estrutural** (`expr_equal`, `operator==`), nunca comparativo de dump.
Exceção documentada: `pattern_equal` ignora `Pattern::test` (predicados são closures sem
identidade comparável); a comparação usa estrutura + nome.

---

## 3. Modelo de dados

### 3.1 `Expression` e `Node`

```cpp
class Expression {                    // valor imutável, copiável, semantics value-like
  bool is_null() const;               // expression vazia
  explicit operator bool() const;
  NodeType type() const;              // sempre definido (Literal para null)
  Literal literal_value() const;      // Literal() quando não é Literal
  Identifier symbol_identity() const; // Identifier() vazio caso contrário
  FnKind fn_kind() const;             // FnKind::None caso contrário
  std::vector<Expression> args() const;
  bool operator==(const Expression&) const;   // igualdade estrutural
  const NodePtr& node() const;                 // acesso à árvore compartilhada
};

struct Node {                         // imutável após construção (shared_ptr<const Node>)
  NodeType type;
  Literal literal;            // quando type == Literal
  Identifier symbol_id;       // quando type == Symbol / Constant
  FnKind fn;                  // quando type == Fn
  std::vector<NodePtr> args;  // operandos; Pow usa exatamente 2
};
```

Accessors nunca lançam: devolvem o valor-neutro do seu tipo quando o Nó tem outra forma.
Isso mantém o uso funcional sem ramificação defensiva em todo chamada.

### 3.2 `NodeType`

| Valor | Significado | Exemplo de dump |
| --- | --- | --- |
| `Literal` | constante numérica exata | `3`, `1/2` |
| `Symbol` | variável | `x` |
| `Constant` | constante matemática identificada | `pi` |
| `Add` | soma n-ária | `add(x,1)` |
| `Mul` | produto n-ário | `mul(2,x)` |
| `Pow` | potenciação, 2 operandos | `pow(x,3)` |
| `Fn` | função elementar (`FnKind`) | `sin(x)` |
| `Lambda` | termo de função anônima | `lambda(x,add(pow(x,2),1))` |
| `Apply` | aplicação de termo a argumentos | `apply(lambda(...),3)` |
| `Hold` | argumento retido (modo tipado) | `hold(1,sin(x),0)` |
| `List` | sequência ordenada | `list(1,2,3)` |

Ordenação de operandos: **preservada como escrita**. Não há forma canônica ainda, portanto
`add(x,y) != add(y,x)` neste estágio (caveat relevante para o revisor — ver D3).

### 3.3 `Literal`

```cpp
Literal(long long numerator);
Literal(long long numerator, long long denominator);  // normaliza sinal e gcd
long long numerator() const; long long denominator() const;
bool is_zero/is_one/is_negative/is_integer() const;  int sign() const;
// operator== != <, std::hash, operator<<  ("3", "-7/2")
```

Não há aritmética (`+`, `*`, comparação de fração via `<` apenas). A aritmética exata
pertence ao Algebra Engine; a representação já é suficiente para carregar constantes.

### 3.4 `Identifier`

Token atômico: compara por conteúdo, ordena lexicograficamente, tem `std::hash`, mas
**nada o decompõe nem interpreta**. É o que garante `xy ≠ x*y`:

```cpp
Identifier id{"x"};                       // constrói de std::string_view
expr_equal(symbol("xy"), mul({symbol("x"), symbol("y")}));  // false
```

### 3.5 Formato (única fronteira textual)

```cpp
std::string format(const Expression&);     // dump prefixado determinístico
std::string format(const Assumption&);     // "positive(x)"
std::string format(const Assumptions&);    // "positive(x), nonzero(y)"
std::string format(const MatchResult&);    // "{x->3}" ou "<no-match>"
std::string join(init-list<Expression>, separador = "\n");
std::ostream& operator<<(std::ostream&, const Expression&);
template <typename... Args> void print(std::ostream&, Args&&...);
```

O dump é propositalmente prefixado (`add(x,mul(2,y))`) porque notação legível exige tabela
de precedência — decisão D4.

---

## 4. Referência — `core`

### 4.1 Construção (`core/expression.hpp`)

| Função | Assinatura | Observação |
| --- | --- | --- |
| `symbol` | `Expression symbol(std::string_view name)` | identificador atômico |
| `constant` | `Expression constant(std::string_view name)` | identidade sem valor |
| `number` | `Expression number(long long)` | → `Literal(n,1)` |
| `rational` | `Expression rational(long long, long long)` | normaliza; lança em denominador zero |
| `add` / `mul` | `(std::initializer_list<Expression>)`, `make_add/mul(vector)` | sem achatar nem combinar termos |
| operadores | `+ - * / ^` entre `Expression` | `a-b` → `add(a, mul(-1,b))`; `a/b` → `mul(a, pow(b,-1))` |
| operadores mistos | `long long` op `Expression` e vice-versa | açúcares inline (`1/x`, `3*x^2`) |
| `pow` | `(Expression, Expression)` e `(Expression, long long)` | forma da especificação original |
| `sqrt` | `Expression sqrt(const Expression&)` | → `pow(x, 1/2)` |
| funções | `sin cos tan exp log gamma abs` | → nó `Fn` com `FnKind` |
| `lambda` | `Expression lambda(vector<Identifier>, Expression body)` | função-valor; sem beta-redução |
| `apply_function` | `(Expression f, vector<Expression> args)` | nó `Apply` |
| `apply_to_args` | `(Expression f, Expression target)` | análogo a `f @@ expr` |
| `rebuild` | `(NodeType head, vector<Expression> args)` | troca de cabeçalho (`Apply[f,e,0]`) |
| `list` | `Expression list(init-list | vector<Expression>)` | resultados múltiplos |
| `hold` | `(HoldKind, vector<Expression>)` | retenção de avaliação |

Classificação e inspeção:

```cpp
bool is_symbol/is_constant/is_literal/is_operator/is_list/is_held(const Expression&);
Identifier symbol_of(const Expression&);          // vazio se não for símbolo
HoldKind hold_kind_of(const Expression&);
NodeType expression_head(const Expression&);
bool is_constant_named(const Expression&, std::string_view);
bool expr_equal(const Expression&, const Expression&);
std::size_t count_nodes(const Expression&);
const char* node_type_name(NodeType);  FnKind fn_kind_of(std::string_view);
std::string_view fn_kind_name(FnKind);  const char* hold_kind_name(HoldKind);
```

### 4.2 Endereços (`core/index.hpp`)

```cpp
enum class IndexKind { Position, FromEnd, All, Span };
struct Index { IndexKind kind; long long start; long long stop; };
Index position(long long n);        // Part[e, n], 1-based
Index from_end(long long n);        // Part[e, -n]
Index all();                        // Part[e, All]
Index span(long long from, long long to);   // inclusivo
bool index_equal(const Index&, const Index&);
```

O endereço não conhece o tamanho da expressão; validação pertence a quem extrai.

### 4.3 Hipóteses (`core/assumptions.hpp`)

```cpp
enum class PredicateKind { Real, Integer, Positive, Nonzero, Greater, Less, Equal };

struct Assumption { PredicateKind kind; Expression subject, lhs, rhs; };

class Assumptions {                       // IMUTÁVEL
  Assumptions(); explicit Assumptions(vector<Assumption>);
  Assumptions(std::initializer_list<Assumption>);
  Assumptions with(const Assumption&) const;          // novo valor
  bool has_real/has_integer/has_positive/has_nonzero(const Expression&) const;
  bool has_equal(const Expression& lhs, const Expression& rhs) const;
  bool implies_positive(const Expression&) const;     // delega ao declarado (sem inferência)
  const std::vector<Assumption>& items() const;  bool empty() const;  std::size_t size() const;
};

Assumption real/integer/positive/nonzero(const Expression&);
Assumption greater/less/equal(const Expression&, const Expression&);
Assumptions assumptions(std::initializer_list<Assumption>);
Assumptions conjunction(const Assumptions&, const Assumptions&);
Assumptions operator&&(const Assumptions&, const Assumptions&);
```

Estado: armazenamento + consulta sintática. **Não há motor de inferência** —
`implies_positive(x)` só vê `positive(x)` declarado diretamente. Isso é deliberado:
inferência é componente do Algebra Engine e precisa de uma representação de domínio.

### 4.4 Atributos (`core/attributes.hpp`)

```cpp
enum class Attribute { HoldAll, HoldFirst, HoldRest, SequenceHold, Protected,
                       Orderless, Flat, OneIdentity, NumericFunction, Listable };
class SymbolAttributes {                   // IMUTÁVEL
  bool has(Attribute) const;
  SymbolAttributes with(Attribute) const;      // no-op se já presente
  SymbolAttributes without(Attribute) const;
  const std::vector<Attribute>& attributes() const;
};
SymbolAttributes attributes(std::initializer_list<Attribute>);
const char* attribute_name(Attribute);
```

Os atributos existem como valor, mas **a avaliação ainda não os respeita** (decisão D5).

### 4.5 Complexidade (`core/complexity.hpp`)

```cpp
using ComplexityFunction = std::function<long long(const Expression&)>;
ComplexityFunction node_count_cost();     // nós da AST (baseline atual)
ComplexityFunction leaf_count_cost();     // hoje equivalente ao anterior
ComplexityFunction with_penalty(base, penalty);   // soma; resultado < 0 vira -1
long long evaluate_cost(const ComplexityFunction&, const Expression&);  // nullptr ⇒ 0
```

Modelagem importante: o critério é **valor injetável**, não heurística escondida.

---

## 5. Referência — `algebra`

Todas as funções desta seção retornam a entrada (stub). As assinaturas são as que o
Algebra Engine deverá honrar.

### 5.1 Expansão (`algebra/expand.hpp`)

```cpp
Expression expand(const Expression&);
Expression expand(const Expression&, const Assumptions&);
Expression expand_all(const Expression&);
Expression expand_all(const Expression&, const Assumptions&);
```
Alvo: `(x+1)^3 → x^3+3x^2+3x+1`; `expand` controlado vs `expand_all` recursivo.

### 5.2 Fatoração (`algebra/factor.hpp`)

```cpp
Expression factor(const Expression&);                    // x^2-5x+6 → (x-2)(x-3)
Expression factor(const Expression&, const Assumptions&);
Expression factor_terms(const Expression&, const Expression& variable);
struct FactorEntry { Expression base; long long exponent = 1; };
std::vector<FactorEntry> factor_list(const Expression&);         // incl. contentor
Expression factor_complete(const Expression&);                   // extensão algébrica
FactorTermsResult factor_terms_list(const Expression&);           // {content, primitive_part}
```

### 5.3 Simplificação (`algebra/simplify.hpp`)

```cpp
enum class TransformationScope { Automatic, Extended };
std::vector<ExprFunction> default_transformations(TransformationScope);

struct SimplifyOptions {
  ComplexityFunction cost = node_count_cost();
  std::vector<ExprFunction> transformations;   // vazio ⇒ preset do escopo
  ResourceLimits limits;                      // iterações + crescimento da AST
  std::chrono::milliseconds time_budget{0};   // 0 ⇒ sem limite temporal
  TransformationScope scope = TransformationScope::Automatic;
};

Expression simplify(const Expression&);
Expression simplify(const Expression&, const Assumptions&);
Expression simplify(const Expression&, const Assumptions&, const SimplifyOptions&);
Expression full_simplify(...same three shapes...);   // escopo Extended

std::vector<Expression> candidate_forms(const Expression&, const Assumptions&,
                                       const SimplifyOptions&);
Expression best_candidate(const Expression&, const Assumptions&, const SimplifyOptions&);
Expression refine(const Expression&, const Assumptions&);
```

`candidate_forms`/`best_candidate` existem para tornar auditável *por que* uma forma foi
escolhida — algo que o Wolfram esconde dentro de `Simplify`.

### 5.4 Expressões racionais (`algebra/rational.hpp`)

```cpp
Expression together(const Expression&);       // 1/x + 1/y → (x+y)/(x*y)
Expression apart(const Expression&);
Expression apart(const Expression&, const Expression& variable);   // frações parciais
Expression cancel(const Expression&);         // (x²-1)/(x-1) → x+1
struct DomainRestriction { Expression condition; std::string to_string() const; };
std::vector<DomainRestriction> domain_restrictions(const Expression& original);
```

Requisito de correção registrado no código: `cancel` deve preservar restrições de domínio
(`x ≠ 1` no exemplo), pois a forma simplificada é definida em mais pontos.

### 5.5 Polinômios (`algebra/polynomial.hpp`)

```cpp
Expression collect(const Expression&, const Expression& variable);
Expression collect(const Expression&, const std::vector<Expression>& variables);
Expression coefficient(const Expression&, const Expression&);                    // grau 1
Expression coefficient(const Expression&, const Expression&, long long n);
std::vector<Expression> coefficient_list(const Expression&, const Expression&);
struct CoefficientRule { std::vector<long long> exponents; Expression coefficient; };
std::vector<CoefficientRule> coefficient_rules(const Expression&);
std::vector<Expression> monomial_list(const Expression&);
std::vector<Expression> terms_list(const Expression&);
Expression exponent(const Expression&, const Expression&);
DegreeResult degree(const Expression&, const Expression&);   // {is_polynomial, is_zero, degree}
Expression polynomial_quotient(const Expression& num, const Expression& den, const Expression& var);
Expression polynomial_remainder(const Expression& num, const Expression& den, const Expression& var);
Expression polynomial_gcd(const Expression& a, const Expression& b);
```

Todas dependem de uma única peça: representação canônica polinômio→coeficiente racional.

### 5.6 Trigonometria e potências (`algebra/trigonometric.hpp`)

```cpp
Expression trig_expand(const Expression&);    // sin(x+y) → sin x cos y + cos x sin y
Expression trig_factor(const Expression&);
Expression trig_reduce(const Expression&);    // sin²x + cos²x → 1
Expression trig_to_exp(const Expression&);    // Euler direto
Expression exp_to_trig(const Expression&);
Expression function_expand(const Expression&);
Expression power_expand(const Expression&, const Assumptions&);
Expression power_expand(const Expression&, bool allow_conditional = false);
```

`power_expand` é o caso emblemático de transformação **validade-condicional**:
`(xy)^p → x^p y^p` falha em ℂ; a API exige hipóteses adequadas ou flag explícita.

### 5.7 Estrutura e avaliação (`algebra/structural.hpp`)

```cpp
Expression numerator(const Expression&);
Expression denominator(const Expression&);
Expression part(const Expression&, const Index&);
Expression first(const Expression&);                       // position(1)
Expression last(const Expression&);                        // from_end(1)
Expression part_path(const Expression&, std::initializer_list<Index>);
long long length(const Expression&);                       // REAL: conta operandos
struct Replacement { Expression from; Expression to; };
Expression substitute(const Expression&, std::initializer_list<Replacement>);   // análogo /.
Expression substitute(const Expression&, const Expression& from, const Expression& to);
Expression evaluate(const Expression&);                    // avaliação NUMÉRICA (futuro)
Expression evaluate(const Expression&, const Assumptions&);
```

Nota de nomenclatura deliberada: `evaluate` = substituição numérica; `rewrite` (§6.3) =
reescrita simbólica por padrões. No Wolfram as duas se fundem; aqui ficam rotuladas.

---

## 6. Referência — `engine`

### 6.1 Níveis e recursos

```cpp
// engine/traversal.hpp — única fonte de "onde aplicar"
struct LevelSpec { long long depth = -1; bool include_self = false; };
LevelSpec every_level();  including_root();  at_depth(long long);  first_level();
bool level_spec_equal(const LevelSpec&, const LevelSpec&);

// engine/limits.hpp
struct ResourceLimits {
  long long recursion_depth = 256;
  long long iterations = 32;
  std::size_t max_nodes = 1024;
  std::chrono::milliseconds time_budget{0};   // 0 => sem limite temporal
  bool exceeds(std::size_t nodes) const;
};
enum class LimitExceeded { None, RecursionDepth, Iterations, NodeBudget };
ResourceLimits default_limits();
```

### 6.2 Padrões (`engine/patterns.hpp`)

```cpp
enum class PatternKind { Any, OfType, Variable, Conditional, Alternative,
                         OptionalPart, SequenceAny, Satisfying };
using PatternTest = std::function<bool(const Expression&)>;
struct Pattern { PatternKind kind; NodeType target; Identifier name;
                 std::vector<Pattern> parts; PatternTest test; Expression fallback; };

Pattern any();                                        // _
Pattern of_type(NodeType);                            // _Add, _Literal
Pattern variable(Identifier);                         // x_
Pattern conditional(Pattern inner, PatternTest);      // x_ /; cond
Pattern alternative(std::initializer_list<Pattern>);  // p1 | p2
Pattern optional(Pattern, Expression fallback);       // p__:fallback
Pattern sequence_any();                              // ___
Pattern satisfying(PatternTest);                      // ?Positive
bool pattern_equal(const Pattern&, const Pattern&);

class MatchResult {                                  // imutável
  static MatchResult unmatched();
  bool matched() const;
  bool has(const Identifier&) const;
  Expression bound(const Identifier&) const;          // Expression() se ausente
  const std::vector<std::pair<Identifier, Expression>>& bindings() const;
};

bool match(const Expression&, const Pattern&);                     // sempre false no stub
MatchResult match_with_bindings(const Expression&, const Pattern&); // sempre unmatched()
bool match_q(const Expression&, const Pattern&);                    // predicado
```

O lado direito de uma regra nunca é texto: é `MatchResult -> Expression`, lendo as
ligacoes nominalmente. Não há interpolação de string em lugar nenhum do sistema.

### 6.3 Regras, definições e reescrita

```cpp
using RuleId = unsigned;

struct RewriteRule { RuleId id; Pattern left;
                     std::function<Expression(const MatchResult&)> right;
                     bool delayed = false; };
struct NamedPredicate { Identifier id; PatternTest test; };   // identidade comparável (D9)
RewriteRule rule_immediate(RuleId, Pattern left, const Expression& replacement);  // lhs -> rhs
RewriteRule rule_delayed(RuleId, Pattern left,
                         std::function<Expression(const MatchResult&)> builder);  // lhs :> rhs

class RewriteTable {                                // IMUTÁVEL (own/down-values)
  RewriteTable with_rule(const Identifier& subject, RewriteRule) const;
  std::vector<RewriteRule> rules_for(const Identifier&) const;   // ordem de tentativa
  bool empty() const;  std::size_t size() const;
};
RewriteTable definition_table(std::initializer_list<std::pair<const Identifier&, RewriteRule>>);

enum class EvaluationStrategy { Sequential, LeftmostOutermost, LeftmostInnermost };
struct RewriteOptions { EvaluationStrategy strategy; long long max_iterations = 32;
                        std::size_t max_nodes = 1024; bool stop_on_first_match = false; };
struct RewriteOutcome { Expression expression; std::vector<RuleId> applied;
                        long long iterations = 0; bool stabilized = false; };
RewriteOutcome rewrite(const Expression&, const RewriteTable&);
RewriteOutcome rewrite(const Expression&, const RewriteTable&, const RewriteOptions&);

// aplicações posicionais / por nível
Expression replace_all(const Expression&, std::initializer_list<RewriteRule>);   // análogo /.
Expression replace_part(const Expression&, long long index, const Expression&);
Expression apply_at_levels(const Expression& f, const Expression&, LevelSpec);
Expression replace_at_levels(const Expression&, std::initializer_list<RewriteRule>, LevelSpec);
```

### 6.4 Motor de baixo nível (`engine/rules.hpp`)

```cpp
struct TransformContext { Assumptions assumptions; long long iteration; std::size_t nodes; };
// Resultado de uma regra: distingue "nao aplicada" de "aplicada com resultado identico"
struct RuleResult {
  bool applied = false;
  Expression expression;
  static RuleResult not_applicable();
  static RuleResult produced(Expression value);
};

using RuleFunction = std::function<RuleResult(const Expression&, const TransformContext&)>;
struct Rule { RuleId id; RuleFunction apply; };   // devolve a entrada quando não se aplica

class RuleSet {                                   // IMUTÁVEL
  RuleSet with_rule(Rule) const;
  const std::vector<Rule>& rules() const;  std::size_t size() const;  bool empty() const;
};
RuleSet algebraic_rules(); polynomial_rules(); rational_rules();
RuleSet trigonometric_rules(); complex_rules(); special_function_rules();   // vazios
RuleSet union_of(const RuleSet&, const RuleSet&);  RuleSet operator|(const RuleSet&, const RuleSet&);
RuleSet transformation_rules(std::initializer_list<RuleSet>);

struct TransformOptions { long long max_iterations = 32; std::size_t max_nodes = 1024;
                          bool cycle_detection = true; };
enum class StopReason { FixedPoint, MaxIterations, NodeLimit, NoRules };
struct TransformResult { Expression expression; long long iterations;
                         std::size_t nodes; StopReason stop_reason;
                         std::vector<RuleId> applied; bool converged() const; };
TransformResult transform(const Expression&, const RuleSet&);
TransformResult transform(const Expression&, const RuleSet&, const TransformOptions&);
```

### 6.5 Composição (`engine/composition.hpp`)

```cpp
using ExprFunction       = std::function<Expression(const Expression&)>;
using ExpressionPredicate = std::function<bool(const Expression&)>;
using ExprBinary         = std::function<Expression(const Expression&, const Expression&)>;
using ExprMultiFunction  = std::function<Expression(const std::vector<Expression>&)>;

Expression map_terms(const Expression&, ExprFunction);                            // Map
Expression map_at_levels(const Expression&, ExprFunction, LevelSpec);             // Map[..., lvl]
Expression compose(const Expression&, std::initializer_list<ExprFunction>);
ExprFunction compose_functions(ExprFunction outer, ExprFunction inner);           // REAL
Expression nest(const Expression&, long long times, ExprFunction);
std::vector<Expression> nest_list(const Expression&, long long times, ExprFunction);
Expression nest_while(const Expression&, ExpressionPredicate keep_going, ExprFunction);
Expression fold_left(const Expression& initial, const std::vector<Expression>&, ExprBinary);
Expression fixed_point(const Expression&, ExprFunction);
std::vector<Expression> collect_subexpressions(const Expression&, ExpressionPredicate);
Expression map_thread(ExprMultiFunction, std::initializer_list<Expression>);      // MapThread
```

`compose_functions` é o único item realmente funcional daqui: devolve closure pura
`outer(inner(e))`, exercitando função-valor antes de existir traversal.

### 6.6 Diagnóstico (`engine/status.hpp`)

```cpp
enum class Operation { Expand, ExpandAll, Factor, FactorTerms, FactorList, FactorComplete,
  FactorTermsList, Simplify, Refine, CandidateForms, BestCandidate, FullSimplify, Together,
  Apart, Cancel, DomainRestrictions, Collect, Coefficient, CoefficientList, CoefficientRules,
  MonomialList, TermsList, Exponent, Degree, PolynomialQuotient, PolynomialRemainder,
  PolynomialGcd, Numerator, Denominator, Part, First, Last, PartPath, Length, Substitute,
  TrigExpand, TrigFactor, TrigReduce, TrigToExp, ExpToTrig, FunctionExpand, ComplexExpand,
  HeadOf, Hold, IsHeld, Evaluate, Transform };  // 63 itens enumerados

const char* symmath_version();               // "0.2.0-skeleton"
bool is_debug_stub_build();                  // true
std::vector<Operation> declared_operations();
const char* operation_name(Operation);
bool operation_is_stub(Operation);           // falso somente para Length
```

Isso dá ao harness de testes (e a ferramentas externas) uma introspecção enumerada do
build, sem depender de nomes em texto.

---

## 7. Exemplo completo (compilável: `examples/api_tour.cpp`)

```cpp
#include <symmath/symmath.hpp>
#include <chrono>
#include <iostream>

using namespace symmath;

int main() {
  auto x = symbol("x"), y = symbol("y");
  const Identifier u{"u"};

  // construcao (real)
  auto e = pow(x + 1, 3);                       // pow(add(x,1),3)
  auto frac = 1 / x;                            // mul(1,pow(x,-1))
  auto nums = list({number(1), rational(1, 2)});// list(1,1/2)

  // hipoteses imutaveis (real)
  Assumptions hyp = assumptions({positive(x)}) && assumptions({nonzero(y)});

  // regra atrasada: o RHS le as ligacoes nominalmente, sem texto
  RewriteRule rule = rule_delayed(1u, variable(u), [u](const MatchResult& m) {
    return pow(m.bound(u), 2);
  });
  RewriteTable table = RewriteTable().with_rule(Identifier{"f"}, rule);

  // funcao-valor: para virar ExprFunction passa por apply_function (ver D10)
  auto square = lambda({Identifier{"x"}}, pow(x, 2) + 1);
  auto applied = apply_to_args(square, add({x, y}));
  ExprFunction square_step = [square](const Expression& input) {
    return apply_function(square, {input});
  };
  ExprFunction step = compose_functions(square_step, square_step);

  // opcoes de simplificacao (valores reais; motor ainda stub)
  SimplifyOptions opts;
  opts.cost = with_penalty(node_count_cost(), [](const Expression& expression) {
    return expression.type() == NodeType::Pow ? 8 : 0;
  });
  opts.time_budget = std::chrono::milliseconds(50);
  opts.scope = TransformationScope::Extended;
  auto candidates = candidate_forms(e, hyp, opts);

  std::cout << format(e) << " | " << format(frac) << " | " << format(nums) << "\n"
            << "hyp: " << format(hyp) << " tabela: " << table.size()
            << " aplicada: " << format(applied) << " candidatas: " << candidates.size()
            << "\n";
}
```

Saída real de `build/symmath_api_tour.exe`:

```
pow(add(x,1),3) | mul(1,pow(x,-1)) | list(1,1/2)
hyp: positive(x), nonzero(y) tabela: 1 aplicada: apply(lambda(x,add(pow(x,2),1)),x,y) candidatas: 1
```

Dois atritos apareceram ao escrever esse exemplo (ver D10): regras precisam capturar
explicitamente os identificadores usados (`[u]`) porque não há ambiente implícito — correto
sob C1, porém verboso — e `compose_functions` aceita `ExprFunction`, não termos `Lambda`,
exigindo embrulho manual via `apply_function`.

---

## 8. Testes existentes (272 verificações)

| Grupo | O que fixa |
| --- | --- |
| `simbolos` | identidade atômica, `xy ≠ x*y`, determinismo de `symbol` |
| `numeros` | `Literal` normalizado, impressao `1/2`, `-7/2` |
| `construcao` | forma dos nós produzidos pelos operadores, `count_nodes` |
| `funcoes` | `FnKind`, `sqrt` como potência, constantes tipadas |
| `hipoteses` | armazenamento, consultas, imutabilidade (`with`, `&&`) |
| `contrato-stub` | todos os stubs devolvendo identidade/vazio |
| `estrutura` | `length` real, `part` nulo, `substitute` stub |
| `motor-e-status` | `RuleSet` imutável, `StopReason`, `Operation` |
| `pureza` | determinismo, ausência de efeito colateral sobre a origem |
| `semantica-tipada` | não há string na AST; acessores por tipo |
| `funcoes-e-composicao` | `lambda`/`apply_function` sem beta-redução; stubs funcionais |
| `padroes-e-regras` | fábricas de padrão, `replace_*` stubs, RHS puro |
| `definicoes-e-avaliacao` | imediato vs atrasado, imutabilidade da tabela |
| `avaliacao` | `expression_head`, `Hold`, atributos, `ResourceLimits` |
| `operacoes-funcionais` | nó `List`, `nest/fold/select` stubs |
| `apply` | `apply_to_args`, `rebuild` (troca de cabeçalho) |
| `map-por-niveis` | `LevelSpec`, `map_at_levels`, `map_thread` |
| `part-enderecos` | `Index` (posição, fim, All, span), `first/last/part_path` |
| `simplificacao-opcoes` | custo injetável, penalidade, escopos, orçamento temporal |

Validação é **estrutural e contratual**. A bateria matemática (~100 casos de equivalência,
domínio e preservação de restrições) entra junto do Algebra Engine.

---

## 9. Decisões em aberto (perguntas para o especialista)

**D1 — `Context` unificado.** Hoje `SimplifyOptions`, `TransformOptions` e
`RewriteOptions` carregam campos sobrepostos (`max_iterations`, `max_nodes`, orcamento) e
`SymbolAttributes`/`RewriteTable`/`Assumptions`/`ResourceLimits`/`LevelSpec` circulam
separadamente. Proposta: um `Context` imutável único, passado por `const&`, com
`with_*` retornando cópia. Pergunta: vale pagar o custo de propagar `Context` em todas as
assinaturas, ou manter listas de parâmetros curtas e resolver sobreposição só nos options?

**D2 — Beta-redução e renomeação.** `lambda`/`apply_function` existem, mas reduzir exige
evitar colisão entre parâmetros locais e símbolos livres. Opções: (a) Identifiers com
gerador explícito de locais (`x@1`) no próprio tipo; (b) escopo léxico em `Context`;
(c) conversão para formaSKI/combinação antes de reduzir. Impacta C1?

**D3 — Forma canônica e igualdade.** Enquanto não houver normalização, `add(x,y) !=
add(y,x)`. Para `simplify`/`solve` isso é inviável. Pergunta: qual forma canônica
(ordenação de operandos, tratamento de `Mul` com coeficiente negativo, fração implícita)?
E `operator==` deve continuar estrutural, ou introduzir `is_equivalent(a, b, hyp)`
explicitamente?

**D4 — Impressão.** Manter dump prefixado como única saida, ou adicionar formatador
matemático (precedência, `\frac`, `|x|`) mantendo-o estritamente na borda?

**D5 — Atributos na avaliação.** `Orderless`, `Flat`, `OneIdentity` afetam tanto a redução
quanto o casamento de padrões. Devem ser respeitados por `rewrite` (ordem canônica de
operandos) e por `match` (unificação módulo propriedades), ou tratados como metadados
documentados e não implementados?

**D6 — Cabeçalho tipado vs símbolo.** `expression_head` devolve `NodeType`. Heads de
usuário (`Plus`, `f[x_] := …`) exigem `Identifier` como cabeça. Migrar agora (`Head`
próprio) ou postergar até o Rule Engine?

**D7 — `Literal` sem aritmética.** Mantemos números exatos como pares de inteiros sem
operações. Confirmar se a aritmética exata deve viver em `core` (como classe `Rational`)
ou no Algebra Engine, e se overflow deve lançar ou degradar para ponto flutuante.

**D8 — Erros vs valores nulos.** Adotamos `Expression` nula para "sem resultado". Casos
de erro programador (denominador zero em `rational`, expoente negativo inválido) lançam
`std::domain_error`. Confirmar essa fronteira, ou padronizar `symmath::Result<T>`?

**D9 — `pattern_equal` e closures.** Predicados não têm identidade comparável. Aceitável
ignorar `test` na igualdade estrutural de padrões, ou exigir que regras sejam criadas por
fábrica nomeada (`RuleId` + registro imutável)?

**D10 — Ergonomia de função-valor.** `compose_functions` recebe `ExprFunction`, enquanto
`lambda` produz `Expression`; usar uma função-valor em pipelines exige embrulhar com
`apply_function`. Opções: (a) helper `ExprFunction apply_term(const Expression&)`;
(b) sobrecarga de `compose_functions` aceitando `Expression`; (c) unificar `Lambda` e
`ExprFunction` num único tipo de "código simbólico" — a opção mais profunda, e conectada a D2.

---

## 10. Roteiro de implementação sugerido

1. **Forma canônica de polinômio** (mapa monômio → coeficiente exato) — pré-requisito de
   `expand`, `collect`, `coefficient*`, `factor`, `polynomial_*`.
2. **`expand` / `expand_all`** sobre essa forma.
3. **`factor`** (raiz racional, leima de Gauss, quadráticos irredutiveis) e `factor_terms`.
4. **`together` / `cancel` / `apart`** com registro de restrições de domínio.
5. **Motor de padrões** (`match` completo, `OptionalPart`/`SequenceAny`, condições).
6. **`rewrite`/`transform`** com `LevelSpec`, `EvaluationStrategy` e limites; aí ligar
   `simplify`/`full_simplify` via `candidate_forms` + `ComplexityFunction`.
7. **Solver** e **Calculus** (dependem de 1–6).

Ordem motivada por dependência: quase todas as funções do §5 colapsam sobre a peça 1.
