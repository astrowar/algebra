# SymMath — Referência da API

**Branch:** `v2` · **Versão declarada:** `symmath_version() == "0.2.0-skeleton"`
**Natureza do repositório:** esqueleto executável da superfície pública.
**Público:** implementação do Algebra Engine e revisão arquitetural.

Este documento descreve o estado **atual** da superfície: cada função aparece com sua
assinatura real, semântica pretendida e estado (`R` = comportamento implementado;
`S` = contrato fixado, corpo no-op). Não há changelog acumulado aqui — o histórico vive em
`git log` da branch `v2`; as decisões de projeto e sua origem (revisão arquitetural em
`docs/feedback.txt`) estão rastreadas na §9.

Correções já incorporadas desta revisão: detecção de overflow em `Literal` (Alta-1),
decisão sobre algoritmos diretos vs regras no roteiro (Alta-3), accessors defensivos
(`try_*`, Média-7), `pattern_equality` de três valores (Média-5), renomeações
`evaluate_numeric` e `select_subexpressions` (Baixa-10), política `NoRules` vs `NotSupported`
(Baixa-11) e plano de testes por propriedade (§10).

---

## 1. Como verificar tudo o que está escrito aqui

```sh
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build -j4
./build/symmath_api_test.exe     # 479 verificações de forma/tipo/pureza/contrato
./build/symmath_demo.exe         # esperado-vs-obtido por operação algébrica
./build/symmath_api_tour.exe     # percurso da API (§7)
cd build && ctest                # harness único registrado no CMake
```

Nenhuma afirmação deste documento é decorativa: toda assinatura citada existe nos headers
e todo comportamento afirmado é coberto por teste ou exemplificado no §7.

---

## 2. Contratos de projeto

### C1 — Puramente funcional

| Regra | Consequência prática |
| --- | --- |
| Sem estado global | não há registro de símbolos, contador de identificadores, cache nem singleton mutável |
| Sem parâmetros de saída | regras são `Expression -> RuleResult`; coleções se compõem por cópia |
| Imutabilidade | `RewriteTable`, `Assumptions`, `RuleSet`, `SymbolAttributes`, `IdentifierGenerator`, `Head` devolvem valores novos |
| Determinismo | mesma entrada ⇒ mesma saída, **válido com `time_budget = 0`**. Com orçamento de relógio o resultado pode variar entre execuções e deve reportar `StopReason::TimeBudget`; a escolha entre candidatas de `simplify` é determinística por construção |
| Ausência ≠ erro | resultado não produzido é `Expression()`; valor indeterminado é nó `Extended`; entrada inválida lança exceção na construção (ver Política de falhas) |
Consequências já aceitas: não existem `SetDelayed`, `$Pre`/`$Post` nem escopo implícito.
Definições, hipóteses, atributos e limites são **valores** passados às funções.

O que isso custa, explicitamente: regras precisam capturar nominalmente o que usam
(`[u](const MatchResult&)`), porque não há ambiente implícito. Verboso, mas previsível.

### C2 — Sem strings na semântica

| Conceito | Representação tipada | Onde o texto pode aparecer |
| --- | --- | --- |
| identidade de símbolo | `Identifier` | `debug_text()` (só formatação) |
| constante numérica | `Literal` | `operator<<` |
| função elementar | `FnKind` | `fn_kind_name()` |
| cabeçalho | `NodeType` / `Head` | `node_type_name()`, `head_kind_name()` |
| motivo de parada | `StopReason` | `stop_reason_name()` |
| motivo de falha | `FailureKind` | `failure_kind_name()` |
| operação registrada | `Operation` | `operation_name()` |
| regra/predicado identificado | `RuleId`, `NamedPredicate::id` | nada |
| endereço de parte | `Index` + `IndexKind` | `index_kind_name()` |

Igualdade é **estrutural** (`expr_equal`, `operator==`), nunca comparação de dump.
Exceção documentada: `pattern_equal` compara predicados pela identidade
(`NamedPredicate::id`), pois closures não têm identidade comparável.

### Política de falhas

Quatro situações distintas, com representações distintas — nenhuma vira silêncio:

| Situação | Representação | Exemplo |
| --- | --- | --- |
| nada foi produzido (motor não resolveu) | `Expression()` — `is_null()` | `find_instance` sem testemunha |
| valor existe mas **não é determinado** | nó `Extended`: `indeterminate()`, `complex_infinity()` | `Limit[1/x, x→0]` bilateral |
| matematicamente **não existe** | `LimitStatus::DoesNotExist` / `IntegrationStatus::Divergent` | limite oscilante → `Bounded` |
| entrada fora do domínio | exceção (`std::domain_error`) na construção | `rational(1,0)`, ordem negativa em `differentiate` |
| limite computacional atingido | resultado estruturado + `FailureKind::ResourceLimit` + `StopReason` | orçamento de nós estourado |
| operação sem implementação (estágio atual) | devolve a entrada/neutro **e** declara `FailureKind::NotSupported` | todos os stubs de cálculo |

Regra geral: todo **resultado estruturado** carrega `FailureKind`; operações que devolvem apenas
`Expression` usam identidade/nulo e se reportam pelo registro `Operation`.

Motivos de parada: `StopReason { FixedPoint, MaxIterations, NodeLimit, RecursionLimit,
Motivos de falha: `FailureKind { None, NotSupported, InvalidArgument, ResourceLimit }`.

Nenhum desses casos vira zero, lista vazia ou silêncio.

### Convenção dos stubs

| Retorno declarado | Comportamento do stub |
| --- | --- |
| `Expression` | devolve a própria entrada (`f(e) == e`) |
| `std::vector<Expression>` | `{}` — ou `{e}` quando a semântica é "candidata única" |
| escalares | `-1` para "sem resultado" (`degree().degree`), contagens triviais para `length` |
| `MatchResult` | `MatchResult::unmatched()` |
| structs de resultado | campos neutros + motivo explícito (`stop_reason`, `failure`) |

Isso permite escrever testes e exemplos agora e ligar o motor depois sem alterar
nenhuma chamada do usuário.

---

## 3. Modelo de dados

### 3.1 `Expression` e `Node`

```cpp
class Expression {                        // valor imutável, copiável
  bool is_null() const;
  explicit operator bool() const;
  NodeType type() const;                  // sempre definido (Literal quando nulo)
  Literal literal_value() const;          // Literal() quando não é Literal
  Identifier symbol_identity() const;     // Identifier() vazio caso contrário
  FnKind fn_kind() const;                 // FnKind::None caso contrário
  std::vector<Expression> args() const;
  bool operator==(const Expression&) const;   // igualdade estrutural
  const NodePtr& node() const;                // árvore compartilhada
};

struct Node {                             // imutável após construção
  NodeType type;
  Literal literal;            // quando type == Literal
  Identifier symbol_id;       // quando type == Symbol / Constant
  FnKind fn;                  // quando type == Fn
  std::vector<NodePtr> args;  // operandos; Pow usa exatamente 2
};
```

Accessors nunca lançam: devolvem o valor-neutro do seu tipo quando o nó tem outra forma. Para
quem não pode tolerar ambiguidade existem variantes defensivas:

```cpp
std::optional<Literal>    try_literal() const;
std::optional<Identifier> try_symbol_identity() const;
std::optional<FnKind>     try_fn_kind() const;
```

Racional para existirem: `literal_value()` devolvendo `Literal()` (zero) é indistinguível de um
zero legítimo — plausível demais para um CAS. Use `try_*` sempre que um erro de lógica tivesse
consequência matemática; reserve os neutros para casos explicitamente defensivos.

`shared_ptr<const Node>` dá compartilhamento estrutural: `auto s = pow(x,2); auto e = s + s;`
compartilha a subárvore. Ressalva registrada: imutabilidade não implica eficiência — a
implementação deve evitar cópias desnecessárias dos vetores de operandos.

### 3.2 `NodeType`

| Valor | Significado | Dump |
| --- | --- | --- |
| `Literal` | constante numérica exata | `3`, `1/2` |
| `Symbol` | variável | `x` |
| `Constant` | constante identificada | `pi` |
| `Add` | soma n-ária | `add(x,1)` |
| `Mul` | produto n-ário | `mul(2,x)` |
| `Pow` | potenciação (2 operandos) | `pow(x,3)` |
| `Fn` | função elementar | `sin(x)` |
| `Lambda` | termo de função anônima | `lambda(x,add(pow(x,2),1))` |
| `Apply` | aplicação a argumentos | `apply(lambda(...),3)` |
| `Hold` | argumento retido | `hold(1,sin(x),0)` |
| `List` | sequência ordenada | `list(1,2,3)` |
| `Derivative` | operador de derivação: função + lista de ordens | `derivative(f,list(1))` |
| `Extended` | valor estendido (±∞, ∞ complexo, indeterminado) | `+infinity`, `indeterminate` |
| `Piecewise` | pares (condição, valor) + padrão opcional | `piecewise(g(x,y),1,...)` |
| `Inactive` | forma inerte: nunca é avaliada | `inactive(add(x,1))` |
| `RootOf` | raiz algébrica por índice de um polinômio | `rootof(p,list(3))` |

Ordenação de operandos: **preservada como escrita**. Não há forma canônica ainda, logo
`add(x,y) != add(y,x)` neste estágio (ver D3).

Invariantes verificáveis via `node_invariants_hold()` / `invariant_violation()`:

| Nó | Invariante |
| --- | --- |
| `Pow` | exatamente 2 operandos |
| `Fn` | ao menos 1 argumento **e** (`FnKind != None` ou identidade de usuário não vazia) |
| `Symbol`/`Constant` | sem operandos; identidade não vazia |
| `Literal` | sem operandos |
| `Lambda` | ≥ 2 itens (parâmetros + corpo) |
| `Apply`/`Hold` | ≥ 2 itens (termo/modo + argumentos) |
| `Derivative` | 2 operandos, sendo o segundo uma `List` |
| `Extended` | zero operandos |
| `Inactive` | exatamente 1 operando |
| `RootOf` | exatamente 2 operandos (polinômio, índice) |
| `Piecewise` | ≥ 2 itens (ao menos um par) |
| `Add`/`Mul`/`List` | aridade livre neste estágio |

A mudança estrutural recomendada (internalizar `Node` atrás de fábricas validadas) está pendente
(ver D11).

### 3.3 `Literal`

```cpp
Literal();                                   // 0/1
explicit Literal(long long numerator);
Literal(long long numerator, long long denominator);   // normaliza sinal e gcd
long long numerator() const; long long denominator() const;
bool is_zero/is_one/is_negative/is_integer() const; int sign() const;
// operator== != < , std::hash, operator<< ("3", "-7/2")
```

Não há aritmética. Consequência assumida: coeficientes em `long long` limitam fatoração,
MDC e comparação cruzada — ver D7 antes de qualquer representação polinomial.

### 3.4 `Identifier` e `IdentifierGenerator`

```cpp
class Identifier {                    // token atômico; conteúdo só para impressão
  Identifier(std::string_view text);
  bool empty() const; const std::string& debug_text() const;
  // operator== != < , std::hash, operator<<
};

class IdentifierGenerator {           // imutável e determinístico (D2)
  explicit IdentifierGenerator(Identifier base, unsigned long long counter = 0);
  const Identifier& base() const; unsigned long long counter() const;
  Identifier generate() const;             // x#<counter>, sem consumir
  IdentifierGenerator advance() const;     // sucessor novo; original intacto
};
```

É o que garante `xy ≠ x*y`: nada no núcleo decompõe ou interpreta nomes. O gerador serve à
renomeação alfa da beta-redução sem contador global mutável.

### 3.5 Cabeçalhos: `expression_head` e `Head`

```cpp
NodeType expression_head(const Expression&);   // classificação estrutural fechada

enum class HeadKind { Structural, Symbolic, Functional };
class Head {
  static Head structural(NodeType);      // Add, Mul, Pow, List, ...
  static Head symbolic(Identifier);      // definições do usuário (Plus, f)
  static Head functional(Expression);    // termo aplicado / função elementar
  HeadKind kind() const;
  NodeType structural_type() const; Identifier symbolic_name() const; Expression functional_term() const;
  bool operator==(const Head&) const;
};
Head head(const Expression&);            // Apply→termo aplicado; Symbol/Constant→identidade
```

As duas coexistem de propósito: `expression_head` responde "que espécie de nó é",
`head` responde "sob qual identidade está". Definições do usuário dependem desta segunda.

### 3.6 Endereços: `Index`

```cpp
enum class IndexKind { Position, FromEnd, All, Span };
struct Index { IndexKind kind; long long start; long long stop; };
Index position(long long n);   Index from_end(long long n);
Index all();                   Index span(long long from, long long to);
bool index_equal(const Index&, const Index&);
```

Casos extremos, contratos já escritos antes da implementação:

| Caso | Contrato |
| --- | --- |
| `position(0)` | inválido (base 1) |
| `position(n < 0)` | inválido; use `from_end(-n)` |
| `from_end(0)` | inválido |
| `span(a, b)` com `a > b` | seleção vazia, não erro |
| índice válido fora do alvo | `Expression()` |
| `all()` em nó atômico | `Expression()` |

A ambiguidade de índice negativo é eliminada **por tipo**, não por sinal.

### 3.7 Formatação — única fronteira textual

```cpp
std::string format(const Expression&);      // dump prefixado determinístico
std::string format(const Assumption&);      // "positive(x)"
std::string format(const Assumptions&);     // "positive(x), nonzero(y)"
std::string format(const MatchResult&);     // "{u->3}" ou "<no-match>"
std::string join(init-list<Expression>, separador = "\n");
std::ostream& operator<<(std::ostream&, const Expression&);
template <typename... Args> void print(std::ostream&, Args&&...);
```

O formato é prefixado (`add(x,mul(2,y))`) porque notação legível exige tabela de precedência.
Deve permanecer estável entre versões: é usado por testes, logs e ferramentas externas.
Notação matemática/LaTeX ficam para uma API separada (`format_pretty`/`format_latex`, ver D4).

---

## 4. Referência — `core`

Legenda de estado: **R** = implementado, **S** = stub.

### 4.1 Construção (`core/expression.hpp`)

| Função | Assinatura | Estado | Nota |
| --- | --- | --- | --- |
| `symbol` | `Expression symbol(std::string_view)` | R | identificador atômico |
| `constant` | `Expression constant(std::string_view)` | R | identidade sem valor |
| `number` | `Expression number(long long)` | R | → `Literal(n,1)` |
| `rational` | `Expression rational(long long, long long)` | R | normaliza; lança em denominador zero |
| `add`/`mul` | `(init-list)` e `make_add/mul(vector)` | R | sem achatar nem combinar termos |
| operadores | `+ - * / ^` entre `Expression` | R | `a-b`→`add(a,mul(-1,b))`; `a/b`→`mul(a,pow(b,-1))` |
| operadores mistos | `long long` ↔ `Expression` | R | açúcares inline (`1/x`, `3*x^2`) |
| `pow` | `(Expression, Expression)` / `(Expression, long long)` | R | forma da especificação |
| `sqrt` | `Expression sqrt(const Expression&)` | R | → `pow(x, 1/2)` |
| funções | `sin cos tan exp log gamma abs` | R | nó `Fn` com `FnKind` |
| `lambda` | `(vector<Identifier>, Expression body)` | R | função-valor; sem beta-redução |
| `apply_function` | `(Expression f, vector<Expression> args)` | R | nó `Apply` |
| `apply_to_args` | `(Expression f, Expression target)` | R | análogo a `f @@ expr` |
| `rebuild` | `(NodeType head, vector<Expression> args)` | R | troca de cabeçalho (`Apply[f,e,0]`) |
| `list` | `init-list` / `vector<Expression>` | R | resultados múltiplos |
| `hold` | `(HoldKind, vector<Expression>)` | R | retenção de avaliação |

Classificação e inspeção (todos **R**):

```cpp
bool is_symbol/is_constant/is_literal/is_operator/is_list/is_held(const Expression&);
Identifier symbol_of(const Expression&);        // Identifier() se não for símbolo
HoldKind hold_kind_of(const Expression&);
NodeType expression_head(const Expression&);
Head head(const Expression&);
bool is_constant_named(const Expression&, std::string_view);
bool expr_equal(const Expression&, const Expression&);
std::size_t count_nodes(const Expression&);
bool node_invariants_hold(const Expression&); const char* invariant_violation(const Expression&);
const char* node_type_name(NodeType);  std::string_view fn_kind_name(FnKind);
FnKind fn_kind_of(std::string_view);   const char* hold_kind_name(HoldKind);
```

### 4.2 Hipóteses (`core/assumptions.hpp`) — todos **R**

```cpp
enum class PredicateKind { Real, Integer, Positive, Nonzero, Greater, Less, Equal };
struct Assumption { PredicateKind kind; Expression subject, lhs, rhs; };

class Assumptions {                       // IMUTÁVEL
  Assumptions(); explicit Assumptions(vector<Assumption>); Assumptions(init-list);
  Assumptions with(const Assumption&) const;                 // valor novo
  bool has_real/has_integer/has_positive/has_nonzero(const Expression&) const;
  bool has_equal(const Expression& lhs, const Expression& rhs) const;
  bool implies_positive(const Expression&) const;            // só o declarado
  const std::vector<Assumption>& items() const; bool empty() const; std::size_t size() const;
};

Assumption real/integer/positive/nonzero(const Expression&);
Assumption greater/less/equal(const Expression&, const Expression&);
Assumptions assumptions(init-list<Assumption>);
Assumptions conjunction(const Assumptions&, const Assumptions&);
Assumptions operator&&(const Assumptions&, const Assumptions&);
```

Sem motor de inferência: `implies_positive(x)` vê apenas `positive(x)` declarado. Inferência
pertence ao Algebra Engine e precisa de representação de domínio.

### 4.3 Atributos (`core/attributes.hpp`) — **R**

```cpp
enum class Attribute { HoldAll, HoldFirst, HoldRest, SequenceHold, Protected,
                       Orderless, Flat, OneIdentity, NumericFunction, Listable };
class SymbolAttributes {                  // IMUTÁVEL
  bool has(Attribute) const;
  SymbolAttributes with(Attribute) const;       // no-op se já presente
  SymbolAttributes without(Attribute) const;
  const std::vector<Attribute>& attributes() const; bool empty() const; std::size_t size() const;
};
SymbolAttributes attributes(init-list<Attribute>);
const char* attribute_name(Attribute);
```

Armazenados como valor, mas **a avaliação ainda não os respeita** (ver D5).

### 4.4 Complexidade (`core/complexity.hpp`) — **R**

```cpp
using ComplexityFunction = std::function<long long(const Expression&)>;
ComplexityFunction node_count_cost();      // nós da AST (baseline)
ComplexityFunction leaf_count_cost();      // hoje equivalente
ComplexityFunction with_penalty(base, penalty);   // soma; < 0 vira -1
long long evaluate_cost(const ComplexityFunction&, const Expression&);   // nullptr ⇒ 0
```

Critério é **valor injetável**, não heurística escondida no algoritmo — isso torna a escolha
entre formas auditável e testável.

### 4.5 Equivalência (`core/equivalence.hpp`) — interface **R**, prova **S**

```cpp
struct EquivalenceQuery { Assumptions assumptions; std::size_t max_nodes = 4096; };
bool equivalent(const Expression& left, const Expression& right);
bool equivalent(const Expression& left, const Expression& right, const Assumptions&);
bool equivalent(const Expression& left, const Expression& right, const EquivalenceQuery&);
```

Hoje só prova igualdade estrutural. Distinção fundamental (D3): `operator==` é estrutural,
forma canônica é interna, equivalência é consulta cara dependente de domínio. `operator==`
jamais deve executar simplificação.

Teste que fixa o comportamento atual: `!equivalent(x+y, y+x)` — comutatividade **não** é
provada enquanto não houver forma canônica.

---

### 4.6 Constantes (`core/constants.hpp`) — **R**

```cpp
Expression pi();  Expression euler();  Expression imaginary_unit();   // nós Constant
bool is_constant_named(const Expression&, std::string_view);          // comparação estrutural
```

Constantes são identidade tipada, sem valor numérico: `pi()` não se avalia contra `Literal`.

### 4.7 Valores estendidos, funções indefinidas e formas inertes (`core/expression.hpp`) — **R**

```cpp
// valores fora de Literal
Expression positive_infinity(); negative_infinity(); complex_infinity(); indeterminate();
bool is_extended(const Expression&); ExtendedKind extended_kind_of(const Expression&);

// funções indefinidas do usuário (identidade atômica, nunca texto)
Expression custom_function(Identifier name, const std::vector<Expression>& args);
bool is_custom_function(const Expression&); Identifier custom_function_name(const Expression&);

// forma inerte (≠ Hold): preserva a estrutura para inspeção
Expression inactive(const Expression&); bool is_inactive(const Expression&);

// casos condicionais
Expression piecewise(const std::vector<Expression>& condition_value_pairs,
                     const Expression& otherwise = Expression());
bool is_piecewise(const Expression&);

// relacionais/lógicos em nível Expression (D15 parcial)
Expression cond_equal/cond_not_equal/cond_less/cond_greater(...);
Expression cond_and/cond_or(init-list<Expression>); Expression cond_not(const Expression&);
bool is_conditional(const Expression&);

// raízes algébricas acima do grau 4
Expression root_of(const Expression& polynomial, long long index);
bool is_root_object(const Expression&);
```

Os relacionais usam `FnKind` com prefixo `Ev_`, que **nunca pode aparecer** no texto de
`fn_kind_name()` — os nomes expostos são `==`, `!=`, `<`, `>`, `and`, `or`, `not`.

### 4.8b Inteiros arbitrários (`core/integer.hpp`) — D7

```cpp
class Integer {                       // imutável: nenhuma operação altera operandos
  static Integer from_decimal(std::string_view digits);   // borda de parsing
  bool fits_long_long() const; long long to_long_long() const;  // lança fora do intervalo
  Integer operator+(const Integer&) const;                // idem -, *
  IntegerDivision divmod(const Integer&) const;           // resto com o sinal do dividendo
  int bit_length() const; std::string to_decimal() const;
};
IntegerDivision{quotient, remainder};  Integer gcd(Integer, Integer);
std::size_t hash_integer(const Integer&);   // usado por std::hash<Integer>
```

Representação: sinal separado + palavras de 32 bits (pequena-endiana), aritmética acumulada em
64 bits — o que nunca transborda. `Literal` passa a guardar dois `Integer` normalizados
(denominador > 0, mdc 1), então **o teto de 64 bits desapareceu**: `rational(LLONG_MIN, -1)` agora
é `2^63`, e não mais uma exceção. A única entrada que ainda lança é inválida de verdade:
denominador zero.

Divergência deliberada da Wolfram: nada aqui conhece notação decimal como semântica — `to_decimal()`
e `from_decimal()` são bordas de impressão/parsing, coerente com C2.


### 4.10b Custo de binário medido (bloaty)

Medido com bloaty sobre builds MinSizeRel no Linux (alvo real de MCU):

| Artefato | Tamanho | Observação |
| --- | --- | --- |
| `libsymmath.a` | 414 KB | biblioteca estática, sem debug |
| executável de exemplo | 132 KB | link padrão |
| mesmo executável + `-ffunction-sections -fdata-sections -Wl,--gc-sections` | **80 KB** | **−40%**: stubs não usados saem do binário |

Decomposição do executável de 132 KB: `.text` 53 KiB, `.eh_frame` 13,7 KiB, `.gcc_except_table` —
ou seja, ~15% do binário é **infraestrutura de exceção**, consequência direta da política D8/D17
(entrada inválida lança). Tentar `-fno-exceptions` hoje **não compila**: as fábricas lançam
`std::domain_error`, então o modo sem exceções exige trocar contrato, não apenas flag.

Maiores unidades de compilação em código próprio (`.text`, MinSizeRel):

```
21.2 KB  expression.cpp     ← constructors/fábricas e o grafo de nós
 7.5 KB  integer.cpp        ← aritmética arbitrária (D7)
 3.4 KB  format.cpp         ← dump; usa ostringstream
 3.1 KB  patterns.cpp
```

Tabela completa (MinSizeRel, Ubuntu/WSL, após tornar exception-free o padrão):

| Artefato | sem exceções | + `--gc-sections` | com exceções (referência) |
| --- | --- | --- | --- |
| `symmath_demo` | 112 KB | **69 KB** | 133 KB |
| `symmath_usage_test` | 164 KB | 116 KB | 202 KB |
| `symmath_api_test` | 262 KB | 262 KB | 350 KB |

Leitura: nos binários de exemplo o gc-sections corta 39% porque a maior parte dos stubs não é
referenciada; nos binários de teste ele quase não age — os testes exercitam tudo por construção,
que é exatamente o papel deles. Comparando as duas colunas extremas, tirar exceções e RTTI vale
~24% do executável.

**O que ainda sobra e por quê:** `.eh_frame` continua presente (6,3 KiB em vez de 13,8 KiB). Nosso
código já não gera unwind tables; o resíduo vem do próprio libstdc++, que é compilado com exceções
e entra por `std::iostream`/`std::string`. Eliminá-lo de vez exige retirar `ostringstream` do caminho
de formatação (`format_into` já existe para isso) — registrado como próximo passo da D25.
**De quem é o peso? Medido por símbolo (`nm --size-sort` no executável de 69 KB):**

| Origem | Bytes | Fatia |
| --- | --- | --- |
| Código próprio (símbolos `symmath::`) | 30.971 | ~45% |
| Runtime C++ (CRT, template instantiations, wrapper de alocação) | 38.044 | ~55% |

Ou seja: a maior parte **não é o SymMath**. Entre os nossos, os maiores contribuintes são
`expression.cpp` (17,5 KB), `integer.cpp` (7,0 KB — aritmética de D7) e `definitions/patterns`
(~8,8 KB). O corpo do exemplo em si mede 4,9 KB.

Dois experimentos de controle fecham o diagnóstico:

* `<iostream>` não é o vilão neste link: um programa mínimo com `format_into` mede 41.736 bytes e
  outro idêntico usando `std::cout`/`format` mede 41.856 — diferença de 120 bytes, porque libstdc++
  entra dinamicamente e o custo real está fora do executável;
* `strip` leva o arquivo de 68.928 para 51.400 bytes — sintaxe de símbolos e tabelas, que ocupam flash
  mas nenhuma RAM. Para embarcado, `-s` é ganho imediato.

Conclusão prática: flags ajudam até um teto (~51 KB sem símbolos); reduzir de verdade exige mexer na
representação e no uso de `<vector>/<string>/<functional>` na API pública — que é exatamente a D11.
Com `-DSYMMATH_NO_EXCEPTIONS` (D26) o mesmo executável cai para **68.928 bytes** — mais 13,7% sobre o
ganho do gc-sections.

Conclusões práticas para alvo restrito, em ordem de retorno:

1. **`--gc-sections` é grátis e vale 40%** — nenhuma mudança de código;
2. **RAM pesa mais que flash**: cada nó custa ~192 B na representação vigente; compactar o nó
   (D11/D25) reduz memória viva, enquanto flags de link só reduzem o espaço em flash;
3. exceções custam ~15% do binário — decisão consciente, não regressão acidental;
4. `format()` usa `ostringstream`: é o candidato natural para o caminho sem alocação
   (`format_into` já existe, D25).

Reprodutível com `tools/size_report.sh` (usa bloaty quando disponível; cai para `size` caso contrário).
**Custo das verificações (medido):** os testes em si levam ~0,3 s; o que pesava eram as
checagens de consistência. Otimizadas — cobertura passou de 4,5 s para 0,7 s (extração única em vez
de um grep por símbolo) e a varredura de prosa de 8,4 s para 0,24 s (o awk rodava por símbolo).
`clang-tidy` custa ~12 s por natureza, então saiu do ctest padrão: rode com
`clang-tidy` custa ~12 s por natureza, então saiu do ctest padrão: rode com
`-DSYMMATH_STRICT_CHECKS=ON` ou diretamente `tools/static_analysis.sh`. O `--check` do inventário
ganhou caminho rápido por hash (headers e script inalterados ⇒ nada a regerar). Suíte padrão:
**~1 s** de testes + verificações.




### 4.10 Orçamento de recursos e alvo embarcado (D25)

`ResourceLimits` cobre nós, iterações, profundidade e tempo — e passou a cobrir **bytes**:

```cpp
struct ResourceLimits {
  long long recursion_depth = 256;
  long long iterations = 32;
  std::size_t max_nodes = 1024;
  std::chrono::milliseconds time_budget{0};   // 0 => sem relógio (determinismo garantido)
  std::size_t memory_budget_bytes = 0;        // 0 => sem teto (comportamento desktop)
  bool exceeds_memory(std::size_t estimated_bytes) const;
};
enum class LimitExceeded { None, RecursionDepth, Iterations, NodeBudget, MemoryBudget };

std::size_t estimate_footprint(const Expression&);   // estimativa da representação vigente
```

Medição feita nesta base: `sizeof(Node)` = 192 bytes em x86-64, nó atômico ≈ 210 bytes com o bloco
de controle, polinômio de 5 nós ≈ 1 KB. Um literal além de 64 bits cobra as palavras excedentes —
o custo é visível *antes* da alocação, que é exatamente onde um MCU precisa saber.

O que ainda NÃO existe e é pré-requisito para ESP32 (registrado como D25):

| Item | Por quê | Onde se encaixa |
| --- | --- | --- |
| Alocador injetado (arena/pool) | `make_shared<Node>` por nó fragmenta heap pequeno | fábricas validadas (D11) |
| Nó compacto + identificadores internados | 192 B/nó carrega campos de todos os tipos; `Identifier` guarda string | D11 |
| Traversal iterativo com pilha limitada | recursão estoura pilha de tarefa (~4–8 KB) | motor (`rewrite`/`transform`) |
| Relógio injetado | `time_budget` pressupõe clock global, incompatível com C1 | driver do motor |
| ~~Impressão sem `std::string`~~ | **feito**: `format_into` escreve em buffer do chamador e recusa output parcial | `core/format.hpp` |
| `-fno-exceptions` opcional | exceções custam flash | fronteira das fábricas |


### 4.9 Utilitários transversais e diagnósticos

Funções que existem para inspeção, formatação e comparação de valores auxiliares — não fazem
parte da semântica algébrica, mas são API pública e por isso estão listadas. Todas **R**.

| Grupo | Símbolos | Observação |
| --- | --- | --- |
| nomes diagnósticos | `node_type_name`, `fn_kind_name`, `hold_kind_name`, `extended_kind_name`, `head_kind_name`, `index_kind_name`, `pattern_kind_name`, `predicate_kind_name`, `failure_kind_name`, `condition_policy_name`, `constant_policy_name`, `antiderivative_domain_name`, `solve_domain_name`, `solve_status_name`, `limit_status_name`, `direction_kind_name`, `integration_status_name`, `closed_form_policy_name`, `stop_reason_name`, `transformation_scope_name`, `evaluation_strategy_name`, `limit_exceeded_name` | devolvem texto apenas para relatórios; nada os consome semanticamente |
| predicação | `is_failure`, `is_derivative`, `index_equal`, `level_spec_equal`, `pattern_equal`/`pattern_equality`, `expr_equal`, `count_nodes` | comparações puras |
| entrada inválida | `reject`, `reject_overflow` (via `core/trap.hpp`) | ponto único: exceção no desktop, trap no embarcado |
| introspecção de nomes | `catalog_fn_names`, `fn_kind_of` | base para recusar colisões em `custom_function` |
| constructores de baixo nível | `make_add`, `make_mul`, `make_pow`, `make_fn`, `derivative_term` | usados pelas fábricas públicas; mantêm as invariantes dos nós |
| aritmética auxiliar | `igcd`; ordenação completa de `Literal` (`< <= > >=`) | simétrica à de `Integer` — só ter `<` é onde nasce erro de sinal trocado |
| endereços | `position`, `from_end`, `span`, `all` (fábricas de `Index`) | ver §3.6 para os casos extremos |
| formatação | `join`, `format` (todas as sobrecargas), `format_into` | única fronteira textual; `format_into(expr, buffer, capacity)` imprime SEM alocação e devolve o tamanho exigido — capacidade 0 sonda o tamanho antes de reservar (D25) |
| numérico isolado | `numeric::bounded_roots`, `numeric::bracketed_root`, `numeric::definite_integral`, `numeric::BoundedValue` | ver §6.9 |
| solver | `find_instance`, `reduce_equations`, `ReductionResult` | ver §6.8 |

A exceção listada aqui é intencional: se um símbolo aparecer no Apêndice D sem ter seção de
referência, `tools/regen_api_inventory.sh --gaps` falha — e essa lista é o lugar certo para
documentá-lo.

## 5. Referência — `algebra`

Todas as funções matemáticas desta seção são **S**: devolvem a entrada ou valor neutro.
As assinaturas abaixo são as que o Algebra Engine deverá honrar.

### 5.1 Expansão (`algebra/expand.hpp`) — **S**

```cpp
Expression expand(const Expression&);
Expression expand(const Expression&, const Assumptions&);
Expression expand_all(const Expression&);
Expression expand_all(const Expression&, const Assumptions&);
```
Alvo: `(x+1)^3 → x^3+3x^2+3x+1`; `expand` controlado vs `expand_all` recursivo.

### 5.2 Fatoração (`algebra/factor.hpp`) — **S**

```cpp
Expression factor(const Expression&);                     // x^2-5x+6 → (x-2)(x-3)
Expression factor(const Expression&, const Assumptions&);
Expression factor_terms(const Expression&, const Expression& variable);
struct FactorEntry { Expression base; long long exponent = 1; };
std::vector<FactorEntry> factor_list(const Expression&);          // inclui contentor
Expression factor_complete(const Expression&);                    // extensão algébrica
struct FactorTermsResult { Expression content; Expression primitive_part; };
FactorTermsResult factor_terms_list(const Expression&);
```

`FactorTermsResult` existe porque conteúdo e parte primitiva são dois papéis distintos;
reusar `FactorEntry` seria abuso de abstração.

### 5.3 Simplificação (`algebra/simplify.hpp`) — options **R**, motor **S**

```cpp
enum class TransformationScope { Automatic, Extended };
std::vector<ExprFunction> default_transformations(TransformationScope);   // vazio no skeleton

struct SimplifyOptions {
  ComplexityFunction cost = node_count_cost();
  std::vector<ExprFunction> transformations;   // vazio ⇒ preset do escopo
  ResourceLimits limits;                      // iterações, nós e tempo
  TransformationScope scope = TransformationScope::Automatic;
};

Expression simplify(const Expression&);
Expression simplify(const Expression&, const Assumptions&);
Expression simplify(const Expression&, const Assumptions&, const SimplifyOptions&);
Expression full_simplify(/* mesmas três formas */);   // escopo Extended

std::vector<Expression> candidate_forms(const Expression&, const Assumptions&,
                                       const SimplifyOptions&);   // {e} no stub
Expression best_candidate(const Expression&, const Assumptions&, const SimplifyOptions&);
Expression refine(const Expression&, const Assumptions&);
```

`simplify` e `full_simplify` compartilham critério, limites e hipóteses; diferem apenas pelo
escopo das transformações — a distinção documentada no Wolfram ("mais regras, muito mais
lento, sem garantia de forma mínima"). `candidate_forms`/`best_candidate` existem para tornar
auditável *por que* uma forma venceu, algo opaco no Wolfram.

### 5.4 Expressões racionais (`algebra/rational.hpp`) — **S**

```cpp
Expression together(const Expression&);       // 1/x + 1/y → (x+y)/(x*y)
Expression apart(const Expression&);
Expression apart(const Expression&, const Expression& variable);   // frações parciais
Expression cancel(const Expression&);         // (x²-1)/(x-1) → x+1
struct DomainRestriction { Expression condition; std::string to_string() const; };
struct GuardedExpression { Expression expression; Assumptions conditions; };
GuardedExpression cancel_with_domain(const Expression& expression);
std::vector<DomainRestriction> domain_restrictions(const Expression& original);
```

Requisito de correção: a forma simplificada de `cancel` é definida em mais pontos que a
original, portanto `x ≠ 1` precisa viajar junto — daí `GuardedExpression`.

### 5.5 Polinômios (`algebra/polynomial.hpp`) — **S**

```cpp
Expression collect(const Expression&, const Expression& variable);
Expression collect(const Expression&, const std::vector<Expression>& variables);
Expression coefficient(const Expression&, const Expression&);                 // grau 1
Expression coefficient(const Expression&, const Expression&, long long n);
std::vector<Expression> coefficient_list(const Expression&, const Expression&);
struct CoefficientRule { std::vector<long long> exponents; Expression coefficient; };
std::vector<CoefficientRule> coefficient_rules(const Expression&);
std::vector<Expression> monomial_list(const Expression&);
std::vector<Expression> terms_list(const Expression&);
Expression exponent(const Expression&, const Expression&);
struct DegreeResult { bool is_polynomial = false; bool is_zero = false; long long degree = -1; };
DegreeResult degree(const Expression&, const Expression&);
Expression polynomial_quotient(const Expression& num, const Expression& den, const Expression& var);
Expression polynomial_remainder(const Expression& num, const Expression& den, const Expression& var);
Expression polynomial_gcd(const Expression& a, const Expression& b);
```

`DegreeResult` evita sobrecarregar um inteiro com três significados (não-polinomial, polinômio
zero, grau n). Tudo nesta seção colapsa sobre uma única peça: representação canônica
polinômio → coeficiente racional.

### 5.6 Trigonometria e potências (`algebra/trigonometric.hpp`) — **S**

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

`power_expand` é o caso emblemático de transformação validade-condicional: `(xy)^p → x^p y^p`
falha em ℂ. A API exige hipóteses adequadas ou flag explícita.

### 5.7 Estrutura e avaliação (`algebra/structural.hpp`) — **S**, exceto `length` (**R**)

```cpp
Expression numerator(const Expression&);
Expression denominator(const Expression&);
Expression part(const Expression&, const Index&);
Expression first(const Expression&);                     // position(1)
Expression last(const Expression&);                      // from_end(1)
Expression part_path(const Expression&, init-list<Index>);
long long length(const Expression&);                     // R: conta operandos
struct Replacement { Expression from; Expression to; };
Expression substitute(const Expression&, init-list<Replacement>);    // análogo /.
Expression substitute(const Expression&, const Expression& from, const Expression& to);
Expression evaluate_numeric(const Expression&);                  // avaliação NUMÉRICA (futuro)
Expression evaluate_numeric(const Expression&, const Assumptions&);
```

Separação de nomenclatura deliberada e renomeada na revisão: `evaluate_numeric` = substituição
numérica; `rewrite` (§6.3) = reescrita simbólica por padrões. O nome antigo (`evaluate`) colidia
com a expectativa de quem vem do Wolfram, onde avaliar *é* reescrever.
---
### 5.8 Expansão complexa (`algebra/complex.hpp`) — **S**

```cpp
Expression complex_expand(const Expression&);
Expression complex_expand(const Expression&, const Assumptions&);
```

Alvo: tratar variáveis reais quando as hipóteses o indicarem e aplicar o ciclo de potências de
`i`. Hoje devolve a entrada; é a única função deste módulo além das trigonométricas.


## 6. Referência — `engine`

### 6.1 Níveis e recursos

```cpp
// engine/traversal.hpp — única fonte de "onde aplicar"          [R]
struct LevelSpec { long long depth = -1; bool include_self = false; };
LevelSpec every_level();  including_root();  at_depth(long long);  first_level();
bool level_spec_equal(const LevelSpec&, const LevelSpec&);

// engine/limits.hpp                                                  [R]
struct ResourceLimits {
  long long recursion_depth = 256;
  long long iterations = 32;
  std::size_t max_nodes = 1024;
  std::chrono::milliseconds time_budget{0};   // 0 ⇒ sem limite
  bool exceeds(std::size_t nodes) const;
};
enum class LimitExceeded { None, RecursionDepth, Iterations, NodeBudget };
ResourceLimits default_limits();
```

`LevelSpec` é compartilhado por `map_at_levels`, `apply_at_levels`, `replace_all`,
`replace_at_levels` e `rewrite`: separa "quais regras" de "onde aplicar".

### 6.2 Padrões (`engine/patterns.hpp`) — fábricas **R**, casamento **S**

```cpp
enum class PatternKind { Any, OfType, Variable, Conditional, Alternative,
                         OptionalPart, SequenceAny, Satisfying };
using PatternTest = std::function<bool(const Expression&)>;
struct NamedPredicate { Identifier id; PatternTest test; };   // identidade comparável

struct Pattern {
  PatternKind kind; NodeType target; Identifier name;
  std::vector<Pattern> parts; PatternTest test; Identifier predicate_id; Expression fallback;
};

Pattern any();                                        // _
Pattern of_type(NodeType target);                     // _Add, _Literal
Pattern variable(Identifier name);                    // x_
Pattern conditional(Pattern inner, const NamedPredicate&);   // x_ /; cond
Pattern alternative(init-list<Pattern>);              // p1 | p2
Pattern optional(Pattern inner, Expression fallback);// p__:fallback
Pattern sequence_any();                              // ___
Pattern satisfying(const NamedPredicate&);            // ?Positive
bool pattern_equal(const Pattern&, const Pattern&);

enum class PatternEquality { Equal, Different, Indeterminate };
const char* pattern_equality_name(PatternEquality);
PatternEquality pattern_equality(const Pattern&, const Pattern&);

class MatchResult {                                  // imutável
  static MatchResult unmatched();
  bool matched() const;
  bool has(const Identifier&) const;
  Expression bound(const Identifier&) const;          // Expression() se ausente
  const std::vector<std::pair<Identifier, Expression>>& bindings() const;
};

bool match(const Expression&, const Pattern&);                      // sempre false
MatchResult match_with_bindings(const Expression&, const Pattern&); // sempre unmatched()
bool match_q(const Expression&, const Pattern&);
std::string format(const MatchResult&);                             // borda textual
```

Não existe `satisfying(PatternTest)` anônimo: predicado sem identidade expressa-se como
`NamedPredicate{{}, test}`.

Divisão de responsabilidades na comparação (revisão, item Média-5):

- `pattern_equal` é **estrutural e reflexivo** — ignora predicados por completo;
- `pattern_equality` é a decisão de três valores usada por cache/deduplicação: retorna
  `Indeterminate` quando algum dos lados tem predicado sem identidade, `Different` quando as
  estruturas ou identidades de predicado divergem, `Equal` caso contrário.

Assim ninguém usa "diferente" como sinônimo de "não sei", que era o risco da versão anterior.

### 6.3 Regras, definições e reescrita

```cpp
using RuleId = unsigned;
struct RuleResult {                       // distingue aplicada de não-aplicada
  bool applied = false; Expression expression;
  static RuleResult not_applicable();
  static RuleResult produced(Expression value);
};
using RuleFunction = std::function<RuleResult(const Expression&, const TransformContext&)>;

struct RewriteRule { RuleId id; Pattern left;
                     std::function<Expression(const MatchResult&)> right;
                     bool delayed = false; };
RewriteRule rule_immediate(RuleId, Pattern left, const Expression& replacement);  // lhs -> rhs
RewriteRule rule_delayed(RuleId, Pattern left,
                         std::function<Expression(const MatchResult&)> builder);  // lhs :> rhs
```

`RewriteTable` — semântica de despacho formalizada:

```cpp
class RewriteTable {                        // IMUTÁVEL
  RewriteTable with_rule(const Identifier& subject, RewriteRule) const;
  std::vector<RewriteRule> rules_for(const Identifier&) const;   // ordem de tentativa
  bool empty() const; std::size_t size() const;
};
RewriteTable definition_table(init-list<pair<const Identifier&, RewriteRule>>);
```

- `subject` identifica UMA definição associada a símbolo/cabeçalho (own/down-values);
- tentativa em **ordem de inserção**, salvo `stop_on_first_match = true`;
- **percurso não pertence à tabela**: vem do `LevelSpec` passado em `rewrite(...)`;
- `RewriteTable` (definições) e `RuleSet` (§6.4, transformações gerais) são mecanismos
  distintos e não se misturam.

```cpp
enum class EvaluationStrategy { Sequential, LeftmostOutermost, LeftmostInnermost };
struct RewriteOptions { EvaluationStrategy strategy; long long max_iterations = 32;
                        std::size_t max_nodes = 1024; bool stop_on_first_match = false; };
struct RewriteOutcome { Expression expression; std::vector<RuleId> applied;
                        long long iterations = 0; bool stabilized = false;
                        FailureKind failure = FailureKind::None;
                        bool failed() const; };

RewriteOutcome rewrite(const Expression&, const RewriteTable&);
RewriteOutcome rewrite(const Expression&, const RewriteTable&, const RewriteOptions&);
RewriteOutcome rewrite(const Expression&, const RewriteTable&, const RewriteOptions&, LevelSpec);
```

O stub devolve a entrada com `failure = FailureKind::NotSupported` — honestidade em vez de
simular sucesso.

Aplicações posicionais e por nível (todas **S**):

```cpp
Expression replace_all(const Expression&, init-list<RewriteRule>);       // análogo /.
Expression replace_part(const Expression&, long long index, const Expression&);
Expression apply_at_levels(const Expression& f, const Expression&, LevelSpec);
Expression replace_at_levels(const Expression&, init-list<RewriteRule>, LevelSpec);
```

### 6.4 Motor de baixo nível (`engine/rules.hpp`)

```cpp
struct TransformContext { Assumptions assumptions; long long iteration; std::size_t nodes; };
struct Rule { RuleId id; RuleFunction apply; };

class RuleSet {                            // IMUTÁVEL
  RuleSet with_rule(Rule) const;
  const std::vector<Rule>& rules() const; std::size_t size() const; bool empty() const;
};
RuleSet algebraic_rules(); polynomial_rules(); rational_rules();
RuleSet trigonometric_rules(); complex_rules(); special_function_rules();   // vazios
RuleSet union_of(const RuleSet&, const RuleSet&);
RuleSet operator|(const RuleSet&, const RuleSet&);
RuleSet transformation_rules(init-list<RuleSet>);

struct TransformOptions { long long max_iterations = 32; std::size_t max_nodes = 1024;
                          bool cycle_detection = true; };
enum class StopReason { FixedPoint, MaxIterations, NodeLimit, RecursionLimit,
                        CycleDetected, TimeBudget, NoRules };
struct TransformResult { Expression expression; long long iterations; std::size_t nodes;
                         StopReason stop_reason; FailureKind failure;
                         std::vector<RuleId> applied; bool converged() const; bool failed() const; };
TransformResult transform(const Expression&, const RuleSet&);
TransformResult transform(const Expression&, const RuleSet&, const TransformOptions&);
```

### 6.5 Composição (`engine/composition.hpp`)

```cpp
using ExprFunction        = std::function<Expression(const Expression&)>;
using ExpressionPredicate = std::function<bool(const Expression&)>;
using ExprBinary          = std::function<Expression(const Expression&, const Expression&)>;
using ExprMultiFunction   = std::function<Expression(const std::vector<Expression>&)>;

ExprFunction apply_term(const Expression& function_term);   // R: embrulha termo como função
ExprFunction compose_functions(ExprFunction outer, ExprFunction inner);   // R: closure pura

Expression map_terms(const Expression&, ExprFunction);                     // Map      [S]
Expression map_at_levels(const Expression&, ExprFunction, LevelSpec);      //          [S]
Expression compose(const Expression&, init-list<ExprFunction>);            //          [S]
Expression nest(const Expression&, long long times, ExprFunction);         // Nest     [S]
std::vector<Expression> nest_list(const Expression&, long long, ExprFunction);  //      [S]
Expression nest_while(const Expression&, ExpressionPredicate, ExprFunction);    //      [S]
Expression fold_left(const Expression& initial, const std::vector<Expression>&, ExprBinary);  // [S]
Expression fixed_point(const Expression&, ExprFunction);                   //          [S]
std::vector<Expression> select_subexpressions(const Expression&, ExpressionPredicate);  // Select [S]
Expression map_thread(ExprMultiFunction, init-list<Expression>);           // MapThread [S]
```

`apply_term` mantém a distinção entre dado simbólico (`Lambda`) e código executável
(`ExprFunction`) — decisão D10, alternativa A.

### 6.6 Diagnóstico (`engine/status.hpp`) — **R**

```cpp
enum class Operation { /* 90 itens: Expand … Transform */ };
const char* symmath_version();               // "0.2.0-skeleton"
bool is_debug_stub_build();                  // true
std::vector<Operation> declared_operations();
const char* operation_name(Operation);
bool operation_is_stub(Operation);           // falso somente para Length
```

Introspecção enumerada do build, sem depender de nomes em texto. `operation_is_stub` devolve falso apenas para `Length`; as construções reais novos (`big_o`, `limit_point`, `derivative_of`, `cond_*`) não são *operações* registradas e por isso não alteram essa resposta.

### 6.7 Cálculo (`calculus/`) — superfície **R**, cálculo **S**

Este módulo cobre as quatro páginas verificadas de cálculo (`D`/`Derivative`, `Integrate`,
`Limit`, `Series`). Nenhuma rotina calcula nada: o que existe é a forma tipada dos conceitos.

```cpp
// differentiate.hpp — duas visões: expressão e operador
struct DiffVar { Expression variable; Expression order; };        // ordem simbólica aceita
DiffVar diff_var(const Expression& variable, const Expression& order = Expression());

Expression differentiate(const Expression&, const Expression& variable);              // D[f,x]
Expression differentiate(const Expression&, const Expression&, const Assumptions&);   // |x| sob real(x)
Expression differentiate(const Expression&, const Expression&, long long order);      // 0 ⇒ identidade
                                                                     // negativo ⇒ domain_error
Expression differentiate(const Expression&, std::initializer_list<DiffVar>);          // parciais mistas
Expression differentiate(const Expression&, const Expression&, const RewriteTable&);  // regras do usuário

Expression derivative_of(const Expression& function_term, const std::vector<long long>& orders);
bool is_derivative_operator(const Expression&);
std::vector<long long> derivative_orders(const Expression&);
long long total_order(const Expression& operator_expression);
ExprFunction operator_form(const Expression& operator_expression);       // análogo de OperatorForm

// limit.hpp — três modos que a Wolfram mistura, separados por tipo e nome
enum class DirectionKind { TwoSided, FromAbove, FromBelow, Complex, Angle };
struct Direction { DirectionKind kind; Expression angle; };
struct LimitPoint { Expression variable; Expression target; Direction direction; };
LimitPoint limit_point(const Expression& variable, const Expression& target, Direction = {});

enum class LimitStatus { Exists, DoesNotExist, Bounded, Unknown };
struct LimitResult { Expression value; LimitStatus status; Assumptions conditions;
                     FailureKind failure; bool resolved() const; };
struct LimitOptions { ConditionPolicy conditions; ResourceLimits limits; };

LimitResult limit(const Expression&, const LimitPoint&, const Assumptions& = {}, const LimitOptions& = {});
LimitResult limit_nested(const Expression&, const std::vector<LimitPoint>&, ...);     // ordem importa
LimitResult limit_multivariate(const Expression&, const std::vector<LimitPoint>&, ...);  // simultâneo

// integrate.hpp — opções da referência (verificadas no conteúdo real da página)
enum class ConstantPolicy { NamedConstant, IndexedConstants, None };         // GeneratedParameters
enum class AntiderivativeDomain { Complex, Real };                          // escolha explícita
enum class IntegrationStatus { Unresolved, Closed, Conditional, ConditionalUnchecked,
                               PrincipalValueOnly, Divergent, ProvenNonElementary, Unevaluated };
struct IntegrateOptions {
  ConditionPolicy conditions = ConditionPolicy::Automatic;   // Automatic|Always|Never|RejectConditional
  ConstantPolicy constants = ConstantPolicy::NamedConstant;
  AntiderivativeDomain domain = AntiderivativeDomain::Complex;
  bool principal_value = false;                              // PrincipalValue
  Assumptions assumptions;
  ResourceLimits limits;
};
struct IteratedRange { Expression variable; Expression lower; Expression upper; };
                            // ORDEM: a primeira entrada é a MAIS EXTERNA
struct IntegrationResult {
  Expression value; IntegrationStatus status; Assumptions conditions;
  bool has_free_constant = false; IdentifierGenerator next_generator;
  FailureKind failure;                       // todo resultado estruturado carrega motivo
  bool resolved() const; bool needs_conditions() const; bool unverified() const;
};
IntegrationResult integrate(const Expression&, const Expression& variable, const IntegrateOptions& = {});
IntegrationResult integrate_definite(const Expression&, const IteratedRange&, const IntegrateOptions& = {});
IntegrationResult integrate_iterated(const Expression&, const std::vector<IteratedRange>&, const IntegrateOptions& = {});
// o caminho numérico NÃO vive aqui: ver solver/numeric.hpp

// series.hpp — ponto arbitrário e residual visível na árvore
struct SeriesData {
  Expression expression;                 // termos conhecidos + residual O(...)^order
  Expression variable;
  Expression expansion_point;            // Expression() == 0; aceita positive_infinity()
  long long order = 0;                   // primeiro expoente OMITIDO (limite exclusivo)
  bool at_infinity() const;
};
SeriesData series(const Expression&, const Expression& variable, long long order,
                  const Expression& expansion_point = Expression());
SeriesData taylor(const Expression&, const Expression& variable, long long order);   // em 0
Expression normal_series(const SeriesData&);            // análogo de Normal (descarta o residual)
Expression compose_series(const Expression& outer, const Expression& inner);    // ComposeSeries
Expression truncate_to_order(const Expression&, const Expression& variable, long long order);
Expression big_o(const Expression& term, long long order);          // R: nó Fn(BigO)
bool has_residual_term(const Expression&);                            // R: percorre a árvore
```

Sete decisões de modelagem, sendo a primeira corrigida com base no conteúdo real da página
(obtido por `curl`, não inferido):

1. **`GenerateConditions` é tri-estado.** A documentação declara default `Automatic`; `bool` não
   expressa "ainda não decidir", daí `ConditionPolicy { Automatic, Always, Never, RejectConditional }`. E a opção que
   eu havia inferido como `Analytic` **não existe** em `Integrate` — removida; no lugar entrou
   `ConstantPolicy`, mapeando `GeneratedParameters -> C | C[i] | None`.
2. **Convergência pode ser assumida, não verificada.** A própria página avisa que "the condition
   that the integral is divergent was lost"; `ConditionalUnchecked` + `unverified()` tornam essa
   diferença explícita em vez de implícita no resultado.
3. **Divergência tem estado próprio.** `IntegrationStatus::Divergent` substitui a ausência
   silenciosa: integral que diverge não chega como `Expression()`.
4. **`LimitPoint` como valor.** `Limit[1/x, x → 0]` não tem valor único sem lado; passar
   `(expr, x, 0, direction)` solto esconderia isso na assinatura.
5. **Constante livre não é número.** `has_free_constant` evita tratar `+C` como `Literal`, e
   `ConstantPolicy` decide quando ela aparece.
6. **Residual `O(x)ⁿ` na AST.** `FnKind::BigO` mantém o truncamento verificável por igualdade
   estrutural, em vez de convenção textual.
7. **Operador ≠ derivada.** `Derivative[n][f]` é nó `NodeType::Derivative` (função + lista de
   ordens), guardável e comparável; `Derivative[0][f] == f` vale por construção, não por cálculo.

Estas operações dependem dos passos 1–4 do §10 (forma canônica, `expand`, `factor`, racionais)
e do motor de padrões; ficam depois do Algebra Engine.

---
### 6.8 Solver (`solver/`) — superfície **R**, resolver **S**

A página de *Equation Solving* é um **índice**: lista ~25 funções sem contratos nem opções.
Dela se extrai a taxonomia (exato / numérico / assintótico) e o formato de retorno; as páginas
individuais confirmam os dois pontos que sustentam o design:

- `Solve` devolve "replacement rules … directly used for substitution" e tem a seção **"Generic
  and Non-Generic Solutions"** — soluções genéricas podem omitir valores especiais de parâmetro;
- `Reduce` devolve **combinação lógica completa**, com condições.

Por isso há **um núcleo** (`solve`, devolvendo `SolutionSet`) e projeções finas, em vez de quatro
algoritmos. As opções reais de `Solve`/`Reduce` (`Cubics`, `Quartics`, `Modulus`, `Method`,
`Assumptions`) mapeiam para `ClosedFormPolicy`, `SolveDomain` e `Assumptions`.

```cpp
enum class SolveMode { Generic, Complete };          // Solve vs Reduce
enum class SolveDomain { Complex, Real, Integer };
enum class SolveStatus { Complete, Generic, BranchLimited, Unknown };
enum class ClosedFormPolicy { Radicals, RootObjects };   // Cubics/Quartics do Wolfram

struct SolveOptions {
  SolveMode mode = SolveMode::Complete;   // Complete ⇒ busca valores especiais também
  SolveDomain domain = SolveDomain::Complex;
  ClosedFormPolicy closed_form = ClosedFormPolicy::RootObjects;
  ResourceLimits limits;
};                                       // `assume_generic_parameters` foi removido: `mode` é o único controle

struct SolutionSet {                          // Reuse Replacement{from, to} de substitute()
  std::vector<std::vector<Replacement>> solutions;
  SolveStatus status; Assumptions conditions; FailureKind failure;
  bool empty() const; std::size_t size() const; bool is_generic() const;
};

SolutionSet solve(const std::vector<Expression>& equations,
                  const std::vector<Expression>& unknowns, const Assumptions& = {},
                  const SolveOptions& = {});
std::vector<std::vector<Expression>> solve_values(...);            // projeção (lista vazia no stub)
std::optional<std::vector<Replacement>> find_instance(...);        // uma testemunha

// Reduce devolve AFIRMAÇÃO LÓGICA, não lista de soluções: a justificativa da D15 exige retorno
// booleano. É por isso que o tipo existe à parte de SolutionSet.
struct ReductionResult { Expression statement; SolveStatus status; Assumptions conditions;
                         FailureKind failure; };
ReductionResult reduce_equations(...);

// solver/numeric.hpp — FORA do núcleo exato, deliberadamente
namespace numeric { struct BoundedValue { Expression midpoint, lower, upper; bool converged; };
std::vector<BoundedValue> bounded_roots(...);   // análogo de NSolve
BoundedValue bracketed_root(...);               // análogo de FindRoot
BoundedValue definite_integral(...);            // análogo de NIntegrate }
```

Três decisões que valem destaque:

1. **`status` substitui mensagens.** O que no Wolfram aparece como aviso ("solução genérica",
   "válida só no ramo principal") vira dado tipado, coerente com a política de falhas.
2. **Equações são `Expression`.** `cond_equal`/`cond_and`/… existem desde esta revisão (D15),
   porque `Reduce` devolve combinações booleanas — `Assumption` não serve para isso.
3. **Raízes acima do grau 4 precisam de nó próprio.** `root_of(p, k)` (`NodeType::RootOf`) fecha o
   que radicais não fecham; é independente do bloqueio de D7.

O caminho numérico fica isolado em `solver/numeric.hpp`: `limit` e `integrate` recusam
aproximações por contrato, então contaminar `solve()` com `NSolve` quebraria essa simetria.

### 6.9 Numérico isolado (`solver/numeric.hpp`) — **S**

O caminho aproximado vive fora do núcleo exato, com incerteza expressa no **tipo**:

```cpp
namespace numeric {
struct BoundedValue {
  Expression midpoint;   // expressão racional representativa
  Expression lower;      // cota inferior
  Expression upper;      // cota superior
  bool converged = false; // false quando o método não estabilizou a cota
};
std::vector<BoundedValue> bounded_roots(...);        // análogo de NSolve
BoundedValue bracketed_root(...);                    // análogo de FindRoot
BoundedValue definite_integral(...);                 // análogo de NIntegrate
}
```

Divergência deliberada em relação à Wolfram: nada de ponto flutuante solto. Sem tipo de
aproximação no núcleo, a incerteza viaja em `[lower, upper]` com `converged` explícito — assim um
resultado numérico nunca é confundido com um resultado exato por comparação estrutural.


## 7. Exemplo completo

Código real em `examples/api_tour.cpp` (compila e executa no build):

```cpp
#include <symmath/symmath.hpp>
#include <iostream>

using namespace symmath;

int main() {
  auto x = symbol("x"), y = symbol("y");
  const Identifier u{"u"};

  auto e    = pow(x + 1, 3);                        // pow(add(x,1),3)
  auto frac = 1 / x;                               // mul(1,pow(x,-1))
  auto nums = list({number(1), rational(1, 2)});   // list(1,1/2)

  Assumptions hyp = assumptions({positive(x)}) && assumptions({nonzero(y)});

  // regras capturam explicitamente o que usam: não há ambiente implícito
  RewriteRule rule = rule_delayed(1u, variable(u), [u](const MatchResult& m) {
    return pow(m.bound(u), 2);
  });
  RewriteTable table = RewriteTable().with_rule(Identifier{"f"}, rule);

  auto square = lambda({Identifier{"x"}}, pow(x, 2) + 1);
  auto applied = apply_to_args(square, add({x, y}));
  ExprFunction square_step = [square](const Expression& input) {
    return apply_function(square, {input});
  };
  ExprFunction step = compose_functions(square_step, square_step);

  SimplifyOptions opts;
  opts.cost = with_penalty(node_count_cost(), [](const Expression& expression) {
    return expression.type() == NodeType::Pow ? 8 : 0;
  });
  opts.limits.time_budget = std::chrono::milliseconds(50);
  opts.scope = TransformationScope::Extended;
  auto candidates = candidate_forms(e, hyp, opts);

  std::cout << format(e) << " | " << format(frac) << " | " << format(nums) << "\n"
            << "hyp: " << format(hyp) << " tabela: " << table.size()
            << " aplicada: " << format(applied) << " candidatas: " << candidates.size() << "\n";
}
```

Saída observada:

```
pow(add(x,1),3) | mul(1,pow(x,-1)) | list(1,1/2)
hyp: positive(x), nonzero(y) tabela: 1 aplicada: apply(lambda(x,add(pow(x,2),1)),x,y) candidatas: 1
```

Dois atritos reais ficaram visíveis escrevendo-o: regras exigem captura nominal explícita
(`[u]`), e funções-valor precisam de `apply_term`/`apply_function` para entrar em pipelines.

---

## 8. O que os testes garantem (479 verificações)

| Grupo | Garante |
| --- | --- |
| `simbolos`, `semantica-tipada` | identidade atômica, `xy ≠ x*y`, ausência de string na AST |
| `numeros` | `Literal` normalizado, impressão `1/2`, `-7/2` |
| `construcao`, `funcoes` | forma dos nós produzidos por operadores e funções |
| `hipoteses` | armazenamento, consultas, imutabilidade (`with`, `&&`) |
| `contrato-stub` | todos os stubs devolvem identidade/vazio documentado |
| `pureza` | determinismo e ausência de efeito colateral sobre a origem |
| `funcoes-e-composicao` | `lambda`/`apply_function` sem beta-redução; stubs funcionais |
| `padroes-e-regras` | fábricas de padrão, igualdade por identidade de predicado, `replace_*` stubs |
| `definicoes-e-avaliacao` | imediato vs atrasado, imutabilidade da tabela |
| `avaliacao` | cabeçalhos, `Hold`, atributos, `ResourceLimits` |
| `operacoes-funcionais` | nó `List`; `nest`/`fold`/`select` stubs |
| `apply`, `map-por-niveis` | `apply_to_args`, `rebuild`, `LevelSpec`, `map_thread` |
| `part-enderecos` | `Index` (posição, fim, All, span), `first/last/part_path` |
| `simplificacao-opcoes` | custo injetável, penalidade, escopos, orçamento temporal |
| `contratos-feedback` | `RuleResult`, `Head`, `equivalent`, `apply_term`, `GuardedExpression`, invariantes |
| `contratos-pendentes-feedback` | `FailureKind`, despacho da `RewriteTable`, `IdentifierGenerator` |
| `correcoes-da-revisao` | overflow detectado em `Literal`, accessors `try_*` defensivos |
| `calculus-superficie` | assinaturas de derivação/integração/limite/serie, operadores `Derivative`, residual `O` tipado |
| `lacunas-do-nucleo` | valores estendidos, funções indefinidas, forma inerte, `piecewise`, cobertura de `FnKind` |
| `solver-superficie` | relacionais em `Expression`, `RootOf`, `SolutionSet` e suas projeções |
| `cobertura-simbolos` | catálogo de funções fecha ida-e-volta; classificadores, constantes, stubs remanescentes |

Validação é estrutural e contratual. A bateria matemática (~100 casos de equivalência,
domínio e preservação de restrições) entra junto do Algebra Engine.

---

## 9. Decisões em aberto

Recomendações resumidas da revisão arquitetural (`docs/feedback.txt`).

| # | Tema | Recomendação adotada como direção | Status no código |
| --- | --- | --- | --- |
| D1 | Contexto unificado | **não** criar contexto universal; componentes reutilizáveis (`EvaluationContext` interno + options específicos) | pendente |
| D2 | Beta-redução e renomeação | escopo léxico com identificadores internos determinísticos (`x#1`), sem contador global | `IdentifierGenerator` pronto; redução pendente |
| D3 | Canonicidade e igualdade | separar igualdade estrutural / canônica / `equivalent(a,b,hyp)` | `equivalent` declarado; forma canônica pendente |
| D4 | Impressão | manter dump estável; adicionar `format_pretty`/`format_latex` separados | pendente |
| D5 | Atributos | implementar gradualmente com semântica formal (`Flat` no achatamento, `Orderless` no casamento); adiar `NumericFunction`/`Listable` | valores armazenados; sem efeito |
| D6 | Cabeçalhos | `Head` extensível antes do Rule Engine | feito |
| D7 | Corpo de `Literal` | **resolvido (opção B)**: `Integer` próprio, base 2^32, imutável e sem dependência externa; `Literal` guarda dois `Integer` normalizados. O teto de 64 bits acabou — `rational(LLONG_MIN,-1)` é `2^63`. Validado contra oráculo `__int128` e sob ASan/UBSan no WSL | feito |
| D8 | Erros | exceções para entrada inválida, resultados estruturados para limites | feito (`FailureKind`) |
| D9 | Closures em padrões | identidade explícita via `NamedPredicate`; nunca comparar comportamento | feito |
| D10 | Ergonomia de função-valor | alternativa A: `apply_term` | feito |
| D11 | Invariantes do `Node` | internalizar `Node` + fábricas validadas em `detail::` (ou `std::variant`) — **antes** de escrever qualquer algoritmo, pois cada algoritmo novo cria código dependente da representação | parcial: verificador explícito |
| D12 | Normalização na construção | decidir se identidades triviais (`mul(1, x)`, achatar `Add`/`Mul` aninhados) são aplicadas na construção ou sob demanda via `canonicalize()`; afeta casamento de padrões e todos os testes de forma | pendente |
| D13 | Estado do laço em `TransformContext` | `iteration`/`nodes` fazem a regra depender de *quando* é chamada; considerar mover limites para o driver e manter só hipóteses no contexto | registrado |
| D14 | `StopReason::NoRules` vs `FailureKind::NotSupported` | política: `NoRules` = motor existe mas nenhuma regra instalada; `NotSupported` = operação sem implementação. Hoje os stubs usam `NotSupported` | feito (política escrita) |
| D15 | relacionais/lógicos em nível `Expression` | **resolvido parcialmente**: `cond_equal/cond_not_equal/cond_less/cond_greater/cond_and/cond_or/cond_not` existem como `FnKind` (prefixo Ev_ evita colisão com as fábricas de Assumption); falta semântica de verdade/domínio e impressão matemática | feito (construção) |
| D16 | Caminho de cálculo para limites | recomendação da revisão: série/assintótica sobre exp-log (Gruntz/MRV), não L'Hôpital isolado — exige `series` como operação declarada | registrado (`series` já declarado) |
| D17 | Operandos nulos em construtores | resolvido: `add/mul/pow/list/fn/lambda/apply_function/hold/inactive/piecewise/custom_function/root_of` lançam `std::domain_error` com operando nulo. Ausência é coisa de RETORNO (`Expression()`), nunca de operando — fecha a regra "entrada inválida lança na construção" | feito |
| D18 | Colisão de nomes gerados | resolvido: `Identifier` carrega `Origin::{User,Generated}` e participa da igualdade/ordem; `symbol(Identifier)` aceita tokens sem ida-e-volta por texto; `symbol("x#1")` é recusado porque o marcador pertence ao gerador (renomeação alfa, `C#N`) | feito |
| D19 | Nomes reservados em `custom_function` | resolvido: nomes do catálogo nativo, das construções estruturais e contendo o marcador são recusados — `custom_function("sin", {x})` seria indistinguível de `sin(x)` no dump, que alimenta testes e ferramentas | feito |
| D20 | Precedência entre `stop_reason` e `failure` | resolvido: quando `failure != None`, só ele é significativo; `stop_reason` descreve por que o MOTOR parou, e motor inexistente não "parou por falta de regras"; `converged()` respeita isso | feito |
| D21 | Validação em fábricas de `Index` | resolvido: `position(n<=0)` e `from_end(n<=0)` lançam; `span(a,b)` continua permissivo (a > b seleciona vazio) | feito |
| D22 | Tamanho base dos enums | adiado: clang-tidy aponta que ~27 enums usam `int` quando bastaria 1 byte. Mudar a base altera suposições de serialização/`static_cast<int>` espalhadas; revisitamos quando existirem algoritmos reais e houver medição | registrado |
| D23 | Parâmetros simétricos trocáveis | aceito conscientemente: 13 funções têm dois `const Expression&` adjacentes (`make_pow`, `conjunction`, `compose_series`, ...). Tipá-los exige os tipos da forma canônica — é o passo 1 do roadmap (§10), não um detalhe de assinatura | registrado |
| D24 | Cobertura de memória sem sanitizers | **resolvido via WSL**: MinGW/GCC não traz runtimes de ASan/UBSan e clang só os tem para MSVC — mas `tools/sanitize_wsl.sh` compila e roda tudo no Ubuntu do WSL com `-fsanitize=address,undefined`, incluindo LeakSanitizer. Ativo por opção `SYMMATH_SANITIZED_WSL` (teste `sanitize_wsl`). A detecção foi PROVADA com bug injetado: UBSan reportou "store ... with insufficient space" e o binário saiu 1 — exit code limpo aqui significa cobertura real, não sanitizer desligado | feito |
| D25 | Orçamento para ambiente restrito (ESP32 etc.) | parcial: existem tetos de nós/iterações/profundidade/tempo e agora `memory_budget_bytes` + `LimitExceeded::MemoryBudget` + `estimate_footprint()` (medição: ~210 B por nó atômico). Faltam alocador injetado, nó compacto com identificadores internados, traversal iterativo, relógio injetado e impressão sem alocação — tudo dependente de D11 | registrado |
| D25b | Precedente embarcado (CAS de calculadora) | revisado: o código analisado confirma a direção da D25 e lista as armadilhas que viram garantia testada aqui — símbolo em buffer fixo truncava/estourava, ordenação usava `double`, predicado comparava com efeito colateral de propriedade de memória (`persistent`) e normalização era destrutiva. Correspondentes nossos cobertos pelo cenário 18; nenhuma linha de código foi copiada (MIT exige aviso para derivação, não para ideias) | registrado |
| D26 | Exceções e RTTI removíveis em tempo de compilação | resolvido com mecanismo, não com flag: todos os 19 sítios de validação passaram por `core/trap.hpp` (`reject`, `reject_overflow`). Com `-DSYMMATH_NO_EXCEPTIONS` compilam sem unwind nem typeinfo e a entrada inválida vira **trap** (abort ou gancho `SYMMATH_TRAP` da plataforma). Medido: 79.888 → **68.928 bytes** (−13,7%). Recuperabilidade preservada via acessores defensivos; suíte de contratos fica fora nesse modo porque asserta CAPTURA por design | feito |
| D27 | `Identifier` sem heap e com limite explícito | resolvido parcialmente: o tipo passou a guardar o nome em buffer fixo (`char[max_length+1]`, terminador incluído), eliminando a alocação por símbolo e o `<string>` do cabeçalho. Comprimento máximo é **recusado** na construção — nunca truncado (armadilha de CAS embarcado). Marcador '#' agora é recusado no construtor, não só em `symbol()`. Falta tirar `<sstream>` do formatador e encolher `vector`/`shared_ptr` da representação (D11) | feito (parcial) |


Pendências da D15, registradas nesta revisão e ainda **não implementadas**:

1. **Valores `True`/`False` como nós.** Hoje `cond_and({})` não tem representação do booleano
   vazio; falta nó (ou convenção) para verdade/falsidade em nível `Expression`.
2. **Dobra de relações entre literais.** `cond_less(number(1), number(2))` deveria colapsar para
   verdadeiro; sem isso o simplificador carrega condições decidíveis.
3. **Normalização mínima de `and`/`or`/`not`.** Pelo menos: achatar `and(and(a,b),c)` e elimininar
   `not(not(a))`, antes que `reduce_equations` devolva árvores inutilizáveis.
4. **Regra de nomenclatura `Ev_`.** O prefixo existe só nos enumeradores; `fn_kind_name()` nunca
   pode expor `EvEqual` — os nomes são operadores (`==`, `<`, …). Vale como invariante testável.

A impressão matemática (`x = y` em vez de `==(x,y)`) permanece fora de `format()`, conforme D4.
**D7 em detalhe** — direção aprovada, implementação fora do escopo deste estágio:

```text
direcao:    Integer/Rational de precisao arbitraria antes de representacao polinomial
motivacao:  coeficientes em long long limitam fatoracao, MDC e comparacao cruzada;
            normalizacao de fracao e abs tambem transbordam (LLONG_MIN)
fronteira:  aritmetica exata pertence a modulo numerico de baixo nivel, nao a
            expansao/fatoracao
pendencia:  boost::multiprecision indisponivel offline -> vendorizar ou escrever
            Integer proprio (base 2^32: paridade, deslocamento e divisao binaria triviais)
situação atual: Literal permanece par de long long, MAS overflow deixou de ser silencioso:
magnitudes irrepresentáveis lançam std::overflow_error e a ordenação usa 128 bits quando
disponível (revisão, item Alta-1)
```

---

## 10. Roteiro de implementação

Decisão de mecanismo (resolve a ambiguidade apontada na revisão): **`expand`, `factor` e
`polynomial_*` são algoritmos diretos sobre a forma canônica de polinômio, não regras do
`RuleSet`.** O motor de padrões existe para reescrita genérica (`rewrite`, `simplify`), não
para implementar aritmética polinomial. Isso remove a dependência circular que o roteiro
anterior sugeria.

Ordem:

0. **Precisão arbitrária** (`Integer`/`Rational`, D7) — bloqueia a peça 1; enquanto isso,
   overflow é detectado e lança exceção (§2).
1. **Forma canônica de polinômio** (mapa monômio → coeficiente exato) — pré-requisito de
   `expand`, `collect`, `coefficient*`, `factor`, `polynomial_*`.
2. **`expand` / `expand_all`** — algoritmo direto sobre a peça 1.
3. **`factor`** (raiz racional, lema de Gauss, quadráticos irredutíveis) e `factor_terms` —
   também direto.
4. **`together` / `cancel` / `apart`** com registro de restrições (`GuardedExpression`).
5. **Motor de padrões** (`match` completo, `OptionalPart`/`SequenceAny`, condições nomeadas)
   — consumido apenas pelo passo 6.
6. **`rewrite` / `transform`** com `LevelSpec`, `EvaluationStrategy`, `ResourceLimits`; aí
   `simplify`/`full_simplify` usam `candidate_forms` + `ComplexityFunction`, chamando os
   algoritmos dos passos 2–4 como transformações candidatas.
7. **Solver** e **Calculus**, divididos em sub-passos porque "um passo" era grande demais:
   - **7a `differentiate`** — pode vir logo após o passo 5: depende só de cadeia/produto/soma,
     não da forma canônica; saída "suja" comparada por equivalência.
   - **7b `series`** — passa a ser operação declarada e é pré-requisito dos limites.
   - **7c `limit`** — sobre `series`, com `Direction` tipado e `LimitStatus` distinguindo
     "não existe" de "não consegui".
   - **7d `integrate`** — primeiro racionais (via `apart` + mdc de polinômios, depende de D7),
     depois exp-log heurístico (Risch-Norman), depois definida/imprópria como primitiva + `limit`.

   Propriedades de teste junto de cada sub-passo: `diff(integrate(f, x), x) ≡ f` e o teorema
   fundamental com limite superior variável.

8. **Solver**, em quatro sub-passos (taxonomia da página de índice):
   - **8a linear exato** — sistema de equações racionais por eliminação gaussiana; exige nós de
     equação (prontos: `cond_equal`) e aritmética exata (**D7**);
   - **8b polinomial univariada** — `factor`, raízes racionais, fórmulas fechadas até grau 4 e
     `root_of` acima disso;
   - **8c sistemas polinomiais** — resultantes ou Gröbner, com `polynomial_gcd` pronto;
   - **8d transcendentais** — funções inversas com condições de ramo, devolvendo `BranchLimited`
     quando aplicável.

   `DSolve`/`RSolve` só depois de `diff`, `integrate` e `series` reais. O eixo numérico (`NSolve`,
   `FindRoot`, `NDSolve`) e as assintóticas ficam fora deste estágio.

   Oráculo de teste para 8a–8d: substituir cada solução de volta na equação e verificar resíduo
   zero por equivalência; nas polinomiais, contar raízes reais por Sturm para checar completude.

Testes de propriedade entram junto do primeiro algoritmo real (passo 2), não depois:
`expand(factor(p)) ≡ p`, `degree(add(p,q)) ≤ max(...)`, equivalência numérica amostrada entre
`e` e `simplify(e)` sob hipóteses. É o padrão-ouro para CAS e mais informativo que contagem
de verificações contratuais.

---

## Apêndice A — Mapeamento Wolfram → SymMath

| Wolfram | SymMath |
| --- | --- |
| expressão como valor imutável | `Expression` com `shared_ptr<const Node>` |
| símbolo distinto de produto (`xy` vs `x*y`) | `Identifier` atômico |
| `Expand`, `ExpandAll` | `expand`, `expand_all` |
| `Factor`, `FactorTerms`, `FactorList` | `factor`, `factor_terms`, `factor_list`, `factor_complete`, `factor_terms_list` |
| `Simplify`, `FullSimplify`, `Refine` | `simplify`, `full_simplify`, `refine` + `ComplexityFunction` |
| `Together`, `Apart`, `Cancel` | `together`, `apart`, `cancel` (+ `cancel_with_domain`) |
| `Collect`, `Coefficient*`, `Exponent`, `Degree` | `collect`, `coefficient*`, `exponent`, `degree` |
| `Map`, `Apply`, `MapThread`, `Nest`, `Fold` | `map_terms`, `apply_to_args`, `map_thread`, `nest*`, `fold_left` |
| `_`, `_Symbol`, `x_`, `/:/`, `?test`, `___` | `any()`, `of_type()`, `variable()`, `conditional()`, `satisfying()`, `sequence_any()` |
| `lhs -> rhs`, `lhs :> rhs` | `rule_immediate`, `rule_delayed` |
| down/own-values | `RewriteTable::with_rule(subject, rule)` |
| `Head[e]` | `head(e)` (`Head`) e `expression_head(e)` |
| atributos (`HoldAll`, `Orderless`, `Flat`) | `Attribute` + `SymbolAttributes` + nó `Hold` |
| `$RecursionLimit`, `$IterationLimit` | `ResourceLimits`, `LimitExceeded` |
| `$Pre`/`$Post` | **não portado** (estado global); vira hook explícito em configuração |
| níveis de traversal (`{2}`, `Infinity`) | `LevelSpec` |
| `D[f,x]`, `Derivative[n][f]` | `differentiate`, `derivative_of` (operador é nó próprio) |
| `Limit[f, x → a, Direction -> ...]` | `limit(expr, LimitPoint{...})` com `DirectionKind` tipado |
| `Integrate[f, {x,a,b}]` | `integrate_definite(expr, IteratedRange{...})` + `IntegrationStatus` |
| `Series[f, {x,x0,n}]` | `series`, `taylor`, `normal_series`, `compose_series` |
| `Solve` / `Reduce` / `FindInstance` | `solve`, `reduce_equations` (retorno booleano), `find_instance` |
| `NIntegrate`, `NSolve`, `FindRoot` | isolados em `solver/numeric.hpp` como `BoundedValue` (intervalos racionais) |
| `Part[expr, -n]`, `All`, `;;` | `Index` (`from_end`, `all`, `span`) |

## Apêndice B — Inventário

```
include/symmath/core/    expression identifier literal symbol attributes constants
                         assumptions format index complexity equivalence head failure
                         identifier_generator node_invariants
include/symmath/algebra/ expand factor simplify rational polynomial
                         trigonometric complex structural
include/symmath/calculus/ differentiate integrate limit series
include/symmath/engine/  patterns definitions rules composition traversal limits status
include/symmath/solver/  solve.hpp  numeric.hpp
include/symmath/         symmath.hpp (guarda-chuva)
src/{core,algebra,engine,calculus,solver}/   corpos no-op com TODO indicando o modulo dono
tests/api_shape_test.cpp     479 verificações
| `tests/usage_scenarios_test.cpp` | cenários de uso (15 fluxos completos): cinemática, pipeline de fração, expand∘factor como gate futuro, regras de usuário com LevelSpec, padrões de três valores, renomeação alfa, caminhos de erro, formas inertes, inteiros grandes, caminho numérico, séries e projeções do solver; harness compartilhado em `tests/harness.hpp` |
examples/demo.cpp            esperado-vs-obtido por operação
examples/api_tour.cpp        percurso da API
| `examples/physics_throw.cpp` | exemplo de física (cinemática 1D): formula lançamento vertical com a API e confere a resposta por aritmética independente; ligado ao ctest como `physics_example` |
docs/API.md                  este documento
docs/feedback.txt            revisão arquitetural de entrada
```

---

## Apêndice C — Proveniência das superfícies

As primeiras rodadas deste projeto derivaram assinaturas do conhecimento de memória sobre o
Wolfram Language. Depois de confirmar que há acesso à rede, cada alegação relevante foi
verificada contra a página oficial (`curl` + remoção de marcação). Registro aqui o resultado,
para distinguir o verificado do inferido.

| Afirmação da API | Fonte | Situação |
| --- | --- | --- |
| `Map` usa `levelspec` padrão `{1}` | `ref/Map.html` ("levelspec in Map is {1}") | confirmado → `first_level()` |
| `Apply[f, expr, 0]` atua no todo da expressão (cabeça) | `ref/Apply.html` ("Level 0 corresponds to the whole expression") | confirmado → `rebuild()` |
| `Part` aceita índice a partir do fim (`expr[[-i]]`), `All` e `Span` | `ref/Part.html` | confirmado; **divergência deliberada**: exigimos `from_end(n)` em vez de negativo em `position(n)` |
| `Simplify` expõe `Assumptions`, `ComplexityFunction`, `TransformationFunctions`, `TimeConstraint` | `ref/Simplify.html` | confirmado → `SimplifyOptions` (o tempo mora em `ResourceLimits`) |
| `Limit` usa `Direction -> "FromAbove"` / `"FromBelow"` | `ref/Limit.html` | confirmado → `Direction`/`DirectionKind` |
| `Integrate`: `GenerateConditions` tri-estado (`Automatic`), `PrincipalValue`, `GeneratedParameters -> C\|None\|f`, regiões aninhadas, aviso de perda da condição de divergência | `ref/Integrate.html` | confirmado → correção do commit `b64e507` |
| A opção `Analytic` **não** existe em `Integrate` | `ref/Integrate.html` | inferência anterior descartada |
| `Solve` devolve regras prontas para substituição; existe a seção "Generic and Non-Generic Solutions" | `ref/Solve.html` | confirmado → `SolutionSet` + `SolveStatus::Generic` |
| `Reduce` devolve combinação lógica completa com condições | `ref/Reduce.html` | confirmado → `reduce_equations` + `cond_and/or/not` |
| opções reais de `Solve`/`Reduce`: `Assumptions`, `Cubics`, `Quartics`, `Modulus`, `Method`, `WorkingPrecision`, `Backsubstitution` | `ref/Solve.html`, `ref/Reduce.html` | parcialmente mapeadas → `ClosedFormPolicy`, `SolveDomain`; `Modulus` (corpo finito) fora de escopo |
| `Series[f, {x, x0, n}]` aceita ponto **no infinito** (`{n, Infinity, 5}`) e devolve `O[x]^n`; existem `Normal` e `ComposeSeries` | `ref/Series.html` | confirmado → `expansion_point` como `Expression`, `taylor`, `normal_series`, `compose_series`, `has_residual_term`; semântica de `order` corrigida para limite exclusivo |
| `FindRoot` é numerico por natureza | `ref/FindRoot.html` | confirmado → isolado em `solver/numeric.hpp` |
| a página de *Equation Solving* é um índice sem contratos | `guide/EquationSolving.html` | registrado: taxonomia, não contratos |

Consequência metodológica: páginas obtidas por `curl` substituem memória neste projeto. Quando
alguma superfície futura for derivada sem fonte, ela deve vir marcada como *inferida* até alguém
conferir.

---


---


---


---


---


---


---


---


---


---


---


---


---


---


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
equivalent
```

`core/expression.hpp`

```
abs add apply_function apply_to_args catalog_fn_names complex_infinity cond_and cond_equal 
cond_greater cond_less cond_not cond_not_equal cond_or constant cos count_nodes 
custom_function custom_function_name derivative_term exp expr_equal expression_head 
extended_kind_name extended_kind_of fn_kind_name fn_kind_of gamma hold hold_kind_name 
hold_kind_of inactive indeterminate is_conditional is_custom_function is_derivative 
is_extended is_held is_inactive is_list is_piecewise is_root_object lambda list log 
make_add make_fn make_mul make_pow mul negative_infinity node_type_name number piecewise 
positive_infinity pow rational rebuild root_of sin sqrt symbol tan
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

`core/literal.hpp`

```
igcd
```

`core/node_invariants.hpp`

```
invariant_violation node_invariants_hold
```

`core/symbol.hpp`

```
is_constant is_literal is_operator is_symbol symbol_of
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

_Total de funções livres listadas: 249._
