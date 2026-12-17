# core/expression.hpp — a AST tipada

Fonte: `include/symmath/core/expression.hpp`. Contrato: toda operação é função pura sobre valores
imutáveis; resultado ausente é `Expression` nula (`is_null()`). A AST não carrega strings na
semântica: números são literais (`NumericValue` na união do nó), símbolos são `Identifier`, funções
elementares são `FnKind`. Texto só existe no formatador.

## Espécies de nó (`NodeType`) e variantes

`Rational, Symbol, Constant, Add, Mul, Pow, Fn, Lambda, Apply, Hold, List, Derivative, Extended,
Piecewise, Inactive, RootOf, Complex, Numeric`.

- O nó guarda UMA união anônima (`Node::value`: `NumericValue` para Rational/Numeric;
  `symbol_id`; `fn_payload{kind,identity}`; `extended`). Ler campo fora do tipo ativo é reler bytes
  alheios — use sempre os portões por tipo (`try_*`).
- `numeric_payload()`: valor double do nó `Numeric`; **0.0 defensivo** para qualquer outro tipo
  (zero-mágico conhecido). Para distinguir "não é Numeric" de "payload zero legítimo", use
  `try_numeric_payload()` (`std::optional<double>`; presente ⇔ `type()==Numeric`).
- Nós são imutáveis após adoção (`operator=` deletado em `Node`).

### Nomes diagnósticos

| Função | O que faz | Saída |
|---|---|---|
| `node_type_name(NodeType)` | nome ASCII do tipo de nó | `"add"` etc. |
| `extended_kind_name(ExtendedKind)` | nome dos 4 estendidos | `"positive-infinity"`… (via tour: `+infinity` é o formato) |
| `fn_kind_of(std::string_view)` | borda de parsing nome→enum | `FnKind::Sin` para `"sin"`; **`FnKind::None` para fora do catálogo** (ausência tipada, não lança) |
| `fn_kind_name(FnKind)` | enum→nome ASCII | `"cos"` etc.; nunca é semântica |
| `catalog_fn_names()` | nomes das 24 funções nativas | vetor de `string_view` (gate anti-colisão de `custom_function`) |

`FnKind` cobre trig/hiperbólicas/arco-tangentes/exp/log/gamma/abs/erf/floor/sign, relacionais e
lógicos `Ev*` (equações são Expressions, não Assumptions) e `BigO` (residual de séries é nó, não string).

## `class Expression` — acessores

| Método | O que devolve | Recusa/domínio |
|---|---|---|
| `is_null()` / `operator bool` | se a árvore existe | — |
| `type()` | `NodeType` ativo |表达式 nula → comportamento é do accessor; checar `is_null()` antes |
| `rational_value()` | `Rational` quando é Rational | outros tipos devolvem `Rational()` (=zero!) — ambiguidade conhecida; prefira `try_rational()` |
| `numeric_payload()` | double do nó Numeric | 0.0 defensivo em qualquer outro tipo |
| `try_rational()` / `try_symbol_identity()` / `try_fn_kind()` / `try_numeric_payload()` | `std::optional` do payload | distinguem "não é desse tipo" de "valor neutro legítimo" |
| `symbol_identity()` | `Identifier` se Symbol/Constant | `Identifier()` vazio caso contrário |
| `args()` | cópia vetorial dos operandos diretos | — |
| `operator==` / `expr_equal` | igualdade ESTRUTURAL (tipo+payload+filhos) | não executa simplificação: `expr_equal(x+y, y+x)` é false; equivalência matemática vive em `equivalent()` |
| `node()` | ponteiro interno compartilhado | — |

`count_nodes(e)`: total de nós da floresta (raiz incluída); expressão nula conta 0.

## Fábricas de construção

Todas constroem a árvore SEM simplificar nem avaliar (`sin(number(0))` permanece a árvore, não 0).

### Átomos

| Função | Entrada aceita | Observações |
|---|---|---|
| `symbol(name)` / `symbol(Identifier)` | texto não-vazio SEM `'#'` | pré-condição violada = `reject()` (exceção), nunca valor silencioso; mesmo nome ⇒ mesma identidade estrutural |
| `constant(name)` | `"pi"`, `"e"`, `"i"` | identidade tipada, SEM valor numérico no núcleo exato |
| `number(long long)` / `number(Integer)` | inteiro arbitrário | nó Rational denominador 1 |
| `rational(p,q)` | `q != 0`; Integer ou long long | normalizado na construção; q=0 é entrada inválida (reject) |
| `complex_number(re, im)` | dois operandos REAIS informados | D28: não há prova de realidade; ordenação recusa complexos |
| `approximate(Numeric)` | única porta opt-in de double | expressões exatas nunca aceitam double implicitamente |
| `is_approximate(e)` / `numeric_value_of(e)` | — | `numeric_value_of` devolve `Numeric()` (zero) se não for aproximado |
| `complex_real_part` / `complex_imaginary_part` | Complex | `Expression()` nulo se não for Complex |
| `is_complex_number(e)` | predicado puro | — |

Predicados de espécie (`core/symbol.hpp`): `is_symbol`, `is_constant`, `is_rational` (inclui inteiros),
`is_operator` (Add/Mul/Pow). `symbol_of(e)`: `Identifier` vazio para qualquer tipo não-Symbol
(inclusive Constant — ausência tipada).

### Estruturais

| Função | Semântica |
|---|---|
| `add{...}` / `make_add(vec)` | nó Add, aridade ≥ 1 exigida (`make_add({})` é violação reportável por `node_invariants_hold`, DEC-52); sem achatamento |
| `mul{...}` / `make_mul(vec)` | idem para fatores |
| `pow(base, exp)` / `base ^ exp` / `make_pow` | exatamente 2 operandos; NÃO valida domínio (`pow(x,1/2)` ≡ sqrt canônica); `pow(b, long long)` delega |
| `make_fn(FnKind, args)` | aplicação de função do catálogo; aridade validada pelo núcleo da espécie |
| `lambda(params, body)` + `apply_function(term, args)` | termo funcional; redução beta pertence ao Algebra Engine/engine |
| `list{...}` / `is_list` | sequência ordenada (hosts de resultados múltiplos) |
| `rebuild(NodeType, args)` | troca só o cabeçalho estrutural preservando operands |
| `expression_head(e)` | o próprio enumerador de tipo (visão extensível: `head()` em core/head.hpp) |

Operadores mistos `long long ◊ Expression` e `Expression ◊ long long` existem inline para todos
(`+ - * /`), convertendo via `number()`.

Unários: `-e` (negação) recebe `const Expression&`; `+e` permanece POR VALOR de propósito —
move-sink puro, assimetria registrada no header (ac65a4d, varredura const-ref).

### Avaliação segura e inertidão

| Função | O que faz |
|---|---|
| `hold(HoldKind::{All,First,Rest}, args)` | argumento preservado; `hold_kind_name`, `hold_kind_of`, `is_held` completam o trio |
| `inactive(e)` / `is_inactive` | forma inerte: nunca calcula, mas permite inspecionar estrutura (≠ hold: não segura args) |
| `piecewise(pares_condicao_valor, otherwise=null)` | pares literais em ordem + default opcional; sem avaliação das condições; `is_piecewise` |

Saída real (tour): `format(hold(HoldKind::All,{x+1})) == "hold(1,add(x,1))"`,
`format(piecewise(...)) == "piecewise(gt(x,0),1,0)"` para \|x\|.

### Estendidos, RootOf, derivada como valor, condicionais

| Função | O que devolve |
|---|---|
| `positive_infinity()` / `negative_infinity()` / `complex_infinity()` / `indeterminate()` | nós `Extended`; `Indeterminate` é RESULTADO legítimo (0/0, ∞−∞), não ausência — ausência é `Expression()` |
| `is_extended(e)` / `extended_kind_of(e)` | discriminador; qualquer tipo não-Extended devolve `Indeterminate` (defensivo — cheque `is_extended` antes) |
| `root_of(pol, k)` / `is_root_object` | k-ésima raiz algébrica sem radical (Solve fecha até grau 4 com radicais; acima, RootOf) |
| `derivative_term(f, ordens)` / `is_derivative` | operador `Derivative[n][f]` como nó: `args[0]`=função, `args[1]`=List de ordens; `Derivative[0][f]` devolve f |
| `cond_equal/cond_not_equal/cond_less/cond_greater/cond_and/cond_or/cond_not` | relacionais/lógicos NÍVEL EXPRESSION (o que solve/reduce devolvem); distintos dos predicados `greater/less/equal` de assumptions |
| `is_conditional(e)` | relacional ou lógico |
| `custom_function(Identifier, args)` / `is_custom_function` / `custom_function_name` | função indefinida; colisões com o catálogo nativo são RECUSADAS (gate de nome) |
| `abstract_function(name)` | Fn com identidade e ZERO args (assento p/ regra da cadeia); mesmo gate de nome |
| `apply_to_args(term, target)` | `Apply[f, expr]`: usa os ARGUMENTOS de expr como entrada |

## Fábricas elementares

`sin cos tan exp log gamma abs sinh cosh tanh arcsin arccos arctan` — cada uma constrói o nó Fn,
sem avaliar nem verificar domínio.

- `sqrt(x)` ≡ `pow(x, 1/2)` por construção (não há Kind dedicado).
- **Recíprocos são açúcar estrutural** (DEC-06=B): `sec(x)` é POR CONSTRUÇÃO `pow(cos(x),-1)`,
  idem `csc/sech/csch`. Consequências documentadas: `"sec"` não é nome de catálogo; patterns veem
  um Pow e não distinguem sec(x) de qualquer `cos(u)^{-1}` estruturalmente igual; o formatador
  imprime `pow(cos(x),-1)` sem sugar. Saída real: `sec(x) => pow(cos(x),-1)`.

## Exemplos reais (tour gravado)

```
(x+1)^3        => pow(add(x,1),3)
1/x            => mul(1,pow(x,-1))
lista          => list(1,1/2)
lambda/aplica  => apply(lambda(u,pow(u,2)),x,y)
funcao propria => f(x)
extremos       => +infinity | indeterminate
cabeca/head    => structural/functional     // head(sin(x)).kind() == Functional
AST condicional=> and(==(x,1),not(<(x,0)))
cond_or (AST)  => or(==(x,1),==(x,2))
```

## Notas do auditor

1. `rational_value()` devolve `Rational()` (=zero) para QUALQUER tipo não-Rational — a variante
   defensiva `try_rational()` existe exatamente para isso;文档ar sempre o par juntos.
2. `extended_kind_of` tem default silencioso `Indeterminate` para tipos não-Extended: usar sem
   `is_extended` antes produz leitura enganosa. Está declarado no header, mas é pegadinha.
3. Makefile/tour mostra `pow(mul(x,x),1/2)` para `sqrt(x*x)`: `sqrt` NÃO canonicaliza produto
   dentro de potências — a forma crua preserva a estrutura de entrada.
4. `Node` exige aridade ≥1 para Add/Mul no lado estrutural, enquanto poly_canon trata soma vazia
   como 0 e produto vazio como 1 (DEC-52): as duas verdades convivem por design — não é bug, mas
   confunde quem lê invariantes vs canonicalização.