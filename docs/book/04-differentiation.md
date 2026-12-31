# Chapter 4 — Differentiation

> *The symmath REPL (`smu_adapter`) — REPL syntax only. Every example in this
> chapter was captured by running the existing binary
> (`printf '...' | timeout 10 ./build/ui/smu_adapter`); nothing was built
> and no C++ API is used anywhere in this chapter.*

---

Differentiation in the REPL has three faces, and most of the confusion in
this chapter comes from treating them as one. There is the *computed*
derivative, `diff(f, x[, n])`, which differentiates an expression and
prints an answer. There is the *formal* operator `D(f, x[, n])`, which
builds a derivative and — at the top level, for an expression it knows
how to differentiate — evaluates it immediately, but which stays formal
inside `dsolve` and inside `expand`. And there is the *inert* printed
form `derivative(f, list(...))`, which you can write back in with
square brackets as `derivative(f, [1])` but which never, by itself,
computes anything. The three faces agree whenever the answer is a
concrete function of the variable; they disagree — visibly, in the
transcripts below — as soon as the subject is an unknown function, an
order of zero, a bare symbol, or a derivative of a derivative.

This chapter takes them in turn: first `diff` and `D` side by side,
then the `derivative(f, [orders])` form, then the rules (sum, product,
chain, powers), then higher orders, then declared functions
(`y = function(x)`) and the dependency that a declaration records,
then special functions and constants, then series, and finally the
refusals. The refusals are not decoration: in this REPL a refusal with
a named reason (`<differentiate_absent>`,
`<function_status_undeclared>`, `<derivative_chain_undetermined>`, …)
is information about what the engine will and will not guess. Read
them as part of the language.

The banner and the prompt are as in Chapter 1:

```text
sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'

> diff(sin(x),x)[exato] cos(x)

> 
```

`:help` lists differentiation in two places — `diff(f,x[,n])` among
the calculus commands, and `D(f,x[,n])` as the formal-derivative
operator:

```text
> :helpcomandos por familia (catalogo confirmado):
  algebraica: simplify expand factor together apart cancel texp treduce numv
  calculo:    diff(f,x[,n]) intg(f,x[,a,b]) lim(f,x,a) taylor(f,x,x0,n)
  equacoes:   eq(l,r) solve(eq,x) solve([eq1,..],[x,y])
  listas:     list(a,b,..) map(f,[e1,..]) apply(g,[a1,..])  (docs/list_map_apply.md)
  edo:        dsolve(D(y,x,2)+y==0, y)    ou por classe: direct f,n |
              linear p,q | constcoef [p0..],q | exact M,N | homog F(v) |
              bernoulli P,Q,n   (classe fora do vocabulario: recusa lista)
              fix(family, x0, y0[, y'(x0)]) fixa as constantes apos dsolve;
              fix(family, x, x0, y0[, y'(x0)]) forma com variavel explicita
  avaliacao:  eval(e); linha isolada tambem avalia; 
lhs == rhs decide equivalencia
funcoes: sin cos tan exp log gamma abs arcsin arccos arctan ln sinh cosh tanh coth sech csch erf floor sign   |   operador: D(f,x[,n]) derivada formal
analise: analyze_rational(f,x) assintotas/buracos | recurrence([c..],[a0..][,[c,s]])
constantes: pi e i (simbolos; o motor decide valores)
sessao: help version format linear|2d|pretty|canonical|standard(=linear) precision N|off width N height N clear quit exit vars hist banner
formas com dois-pontos: :help :vars :hist :clear :quit ... equivalem sem ':'
atalhos: nome = expr vincula a sessao; '_' = ultimo resultado
exemplos: diff(sin(x),x) | intg(1/x,x) | solve(x^2-1==0,x) | simplify((x+1)^2) | texp(sin(x)) | det([[1,2],[3,4]])
nao suportado: := , funcao abstrata f(x):= 
```

Everything that follows is a consequence of that one line, tested
against the binary.

## 4.1 Two doors: `diff` and `D`

The two signatures are the same in shape:

```text
diff(f, x)        diff(f, x, n)        -- first, and n-th, derivative
D(f, x)           D(f, x, n)           -- first, and n-th, derivative
```

For an explicit expression they give the same answer:

```text
> diff(x^3-2*x,x)[exato] 3 * x^2 - 2

> D(x^3-2*x,x)[exato] 3 * x^2 - 2

> diff(sin(x)*cos(x),x)[exato] cos(x) * cos(x) - sin(x) * sin(x)

> D(sin(x)*cos(x),x)[exato] cos(x) * cos(x) - sin(x) * sin(x)

> diff(log(x),x)[exato] x^(-1)

> D(log(x),x)[exato] x^(-1)

> diff(x^2,x)[exato] 2 * x

> D(x^2,x)[exato] 2 * x

> diff(sin(x),x)[exato] cos(x)

> D(sin(x),x)[exato] cos(x)

> diff(x^2,x,2)[exato] 2

> D(x^2,x,2)[exato] 2

> diff(sin(x),x,2)[exato] -sin(x)

> D(sin(x),x,2)[exato] -sin(x)
```

The differences are in the edges, and the edges are where the two
doors lead to different rooms.

### 4.1.1 `diff` is a command; `D` is an operator

`diff` belongs to the command families of `:help`: it is evaluated as
a whole line, or inside another call (`eval`, `expand`, `simplify`,
`list`, …), or as a factor on the right of an operator. It is *not*
parsed as the leftmost factor of a product:

```text
> diff(sin(x),x)[exato] cos(x)

> 1+diff(sin(x),x)[exato] 1 + cos(x)

> 2*diff(sin(x),x)[exato] 2 * cos(x)

> -diff(sin(x),x)[exato] -cos(x)

> (diff(sin(x),x))[exato] cos(x)

> list(diff(sin(x),x),1)[exato] list(cos(x),1)

> eval(diff(sin(x),x)+1)[exato] cos(x) + 1

> diff(sin(x),x)+1erro[sintaxe] coluna 15: trailing input after call

> diff(sin(x),x)*2erro[sintaxe] coluna 15: trailing input after call
```

`D`, by contrast, is an ordinary operator call: it can be added to,
multiplied by, or raised to a power, and it can sit on the left of
anything:

```text
> D(sin(x),x)+1[exato] cos(x) + 1

> D(sin(x),x)*2[exato] cos(x) * 2

> 1+D(sin(x),x)[exato] 1 + cos(x)

> (D(sin(x),x))^2[exato] cos(x)^2

> eval(D(sin(x),x)+1)[exato] cos(x) + 1
```

Both can be chained with a semicolon on one line, and both can be
nested — `diff` inside `D` and `D` inside `diff` — but only when the
inner call is computed immediately. That nesting rule is §4.2.3.

### 4.1.2 Arity and order

`diff` takes exactly two or three arguments; a wrong count is a
plain arity error, before any mathematics is attempted:

```text
> diff()erro[sintaxe] coluna 5: empty argument in call

> diff(sin(x))erro[aridade] coluna 5: wrong number of arguments for this command

> diff(sin(x),x,1,1)erro[aridade] coluna 5: wrong number of arguments for this command
```

`D` takes two or three arguments too, but a wrong count is reported
as a refusal with a named reason, and a missing variable is its own
refusal:

```text
> D()erro[aridade] coluna 3: function call needs at least one argument

> D(sin(x))recusado: entrada invalida para esta operacao <derivative_missing_variable>

> D(sin(x),x,1,1)recusado: entrada invalida para esta operacao <derivative_arity>

> D(5)recusado: entrada invalida para esta operacao <derivative_missing_variable>
```

A bare `D` with no parentheses is not an error at all — it is the
symbol `D`, and `D y` is the product of the two symbols:

```text
> D[exato] D

> D y[exato] D * y
```

The order argument must be a positive integer for `diff`, and a
non-negative integer for `D` — the single most important asymmetry
between the two (§4.7.1):

```text
> diff(sin(x),x,0)recusado: entrada invalida para esta operacao <diff_order_not_positive_int>

> D(sin(x),x,0)[exato] sin(x)

> diff(sin(x),x,-1)recusado: entrada invalida para esta operacao <diff_order_not_positive_int>

> D(sin(x),x,-1)recusado: entrada invalida para esta operacao <derivative_order_invalid>

> diff(sin(x),x,1.5)recusado: entrada invalida para esta operacao <diff_order_not_positive_int>

> D(sin(x),x,1.5)recusado: entrada invalida para esta operacao <derivative_order_invalid>

> diff(x^2,x,pi)recusado: entrada invalida para esta operacao <diff_order_not_positive_int>

> D(sin(x),x,pi)recusado: entrada invalida para esta operacao <derivative_order_invalid>
```

A non-integer, a negative integer, a constant, or a symbol in the
order position is refused either way. Integer-valued decimals are
accepted as orders, though: `2.0` is the second derivative and
`0.0` is order `0` (for `D` only), while `1.5` still refuses:

```text
> diff(sin(x),x,2.0)[exato] -sin(x)

> D(sin(x),x,2.0)[exato] -sin(x)

> D(sin(x),x,0.0)[exato] sin(x)

> diff(sin(x),x,0.0)recusado: entrada invalida para esta operacao <diff_order_not_positive_int>
```

Order `0` is accepted by `D` (and by the inert `derivative`
form, §4.3), where for an *explicit expression* it means "the
subject itself". It is not universal: for a declared function,
`D(y,x,0)` (and `D(y(x),x,0)`) refuses with
`<differentiate_absent>`, and `D(x,x,0)` for a bare symbol
refuses with `<function_status_undeclared>` (see §4.7.1).

The second argument must be a plain variable *for `diff`*: a
constant, a number, a function call, or a compound expression
is refused, with a reason that names what was found instead:

```text
> diff(x^2,pi)recusado: entrada invalida para esta operacao <variable_expected_got_constant>

> diff(x^2,2)recusado: entrada invalida para esta operacao <variable_expected_got_value>

> diff(x^2,sin(x))recusado: entrada invalida para esta operacao <variable_expected_got_function>

> diff(x^2,x+1)recusado: entrada invalida para esta operacao <variable_expected_got_operator>
```

`D` does not refuse in the same cases — it returns `0` for
any non-symbol second argument:

```text
> D(x^2,pi)[exato] 0

> D(x^2,2)[exato] 0

> D(x^2,sin(x))[exato] 0

> D(x^2,x+1)[exato] 0

> D(sin(x),pi)[exato] 0
```

## 4.2 Computed versus formal

### 4.2.1 What "formal" means here

For an explicit function, `D` computes immediately: `D(sin(x),x)`
prints `cos(x)`, not a derivative atom. The formal form appears in
exactly three situations:

1. **The subject is a declared function** whose rule is unknown
   (§4.8): `D(y,x)` prints `derivative(y,list(1))`.
2. **Inside `dsolve`**, where the derivative of the unknown function
   is the whole point of the equation and must stay symbolic.
3. **Inside `expand`**, which deliberately does *not* evaluate the
   `D` it is given:

```text
> D(sin(x),x)[exato] cos(x)

> expand(D(sin(x),x))[exato] derivative(sin(x),list(1))

> simplify(D(sin(x),x))[exato] cos(x)

> eval(D(sin(x),x))[exato] cos(x)

> expand(D(x^2+3*x,x))[exato] derivative(x^2 + 3 * x,list(1))

> expand(diff(sin(x),x))[exato] cos(x)

> expand(derivative(sin(x),[1]))[exato] derivative(sin(x),list(1))

> simplify(derivative(sin(x),[1]))[exato] derivative(sin(x),list(1))

> eval(derivative(sin(x),[1]))[exato] derivative(sin(x),list(1))
```

So `expand` is the one face that treats `D` as purely formal — it
exposes the derivative atom that a top-level `D` would otherwise have
evaluated away. `simplify` and `eval` compute it. `diff`, by
contrast, computes even inside `expand`, because `diff` is a
command that differentiates, not an operator that builds an atom.

For a declared function, the containers do *not* all agree on
the printed subject. Only the top-level `D(y,x)` collapses to
`derivative(y,list(1))`; inside `expand` or `simplify` the
subject keeps its application, `y(x)` (the same preservation
Chapter 3 §3.2 records for `expand(f(x))`):

```text
> y = function(x)declared: y = function(x)

> D(y,x)[exato] derivative(y,list(1))

> expand(D(y,x))[exato] derivative(y(x),list(1))

> simplify(D(y,x))[exato] derivative(y(x),list(1))

> expand(diff(y,x))[exato] derivative(y(x),list(1))

> simplify(diff(y,x))[exato] derivative(y(x),list(1))

> eval(derivative(y,[1]))[exato] derivative(y,list(1))
```

The moral is that "computed" and "formal" are properties of the
*context*, not only of the head. The same `D(sin(x),x)` is a computed
`cos(x)` at the top level, a formal `derivative(sin(x),list(1))`
under `expand`, and a computed `cos(x)` again under `simplify` or
`eval`. `derivative(f,[orders])` is formal in every context.

### 4.2.2 The inert form never computes

`derivative(f,[orders])` (§4.3) is the printed form of a derivative
atom, written back in with square brackets. It never differentiates,
not even for `sin(x)` or `x^2`, and not even under `simplify`:

```text
> derivative(sin(x),[1])[exato] derivative(sin(x),list(1))

> derivative(x^2,[1])[exato] derivative(x^2,list(1))

> derivative(x^2,[2])[exato] derivative(x^2,list(2))

> derivative(y,[1])[exato] derivative(y,list(1))

> derivative(y,[2])[exato] derivative(y,list(2))

> simplify(derivative(x^2,[2]))[exato] derivative(x^2,list(2))
```

To compute, you must go back through `diff` or `D`:

```text
> diff(sin(x),x)[exato] cos(x)

> D(sin(x),x)[exato] cos(x)
```

### 4.2.3 Nesting: computed inside, formal outside

A nested `D(D(f,x),x)` works, because the inner `D` is computed
immediately and the outer `D` differentiates the result. The same
holds for `diff(diff(f,x),x)` and for the mixed `D(diff(f,x),x)`:

```text
> D(D(sin(x),x),x)[exato] -sin(x)

> D(D(x^3,x),x)[exato] 6 * x

> diff(diff(x^2,x),x)[exato] 2

> D(diff(x^2,x),x)[exato] 2

> diff(D(x^2,x),x)recusado: operacao nao suportada pelo motor <differentiate_absent>

> D(derivative(sin(x),[1]),x)recusado: entrada invalida para esta operacao <differentiate_absent>

> diff(derivative(sin(x),[1]),x)recusado: operacao nao suportada pelo motor <differentiate_absent>
```

The asymmetry in the last three lines is real and worth
memorising: `diff` of a `D(...)` is refused, while `D` of a
`diff(...)` computes. The reason is visible in §4.2.1: when `D`
appears as an argument, it is kept as a formal atom, and `diff`
refuses to differentiate a formal atom whose subject is an explicit
function — it has no recorded dependence to use. `D`, the formal
operator, can differentiate its own formal atom. Feeding a printed
`derivative(...)` back in is refused for explicit subjects for the
same reason, in both `D` and `diff`.

For a *declared* function the rule is the opposite, because the
declaration records the dependence (§4.9): nesting collapses
cleanly, and even a printed `derivative(y,[1])` can be differentiated
further:

```text
> y = function(x)declared: y = function(x)

> D(D(y,x),x)[exato] derivative(y,list(2))

> diff(D(y,x),x)[exato] derivative(y,list(2))

> D(diff(y,x),x)[exato] derivative(y,list(2))

> diff(diff(y,x),x)[exato] derivative(y,list(2))

> D(derivative(y,[1]),x)[exato] derivative(y,list(2))

> diff(derivative(y,[1]),x)[exato] derivative(y,list(2))

> expand(D(D(y,x),x))[exato] derivative(derivative(y(x),list(1)),list(1))
```

The last line shows the difference between computing a chain and
expanding it: `D(D(y,x),x)` collapses to the single atom
`derivative(y,list(2))`, while `expand(D(D(y,x),x))` shows the
un-collapsed nesting
`derivative(derivative(y(x),list(1)),list(1))`.
Both are the second derivative; one is the canonical form, the other
is the derivation kept visible.

## 4.3 `derivative(f, [orders])` — the printed form

The form printed by the REPL is `derivative(f,list(1))` — note
`list(...)` in the output. The form you type back in uses square
brackets, not `list`:

```text
> derivative(sin(x),[1])[exato] derivative(sin(x),list(1))

> derivative(y,[1,2])[exato] derivative(y,list(1,2))

> derivative(y,[1,1])[exato] derivative(y,list(1,1))

> derivative(y,[0])[exato] y

> derivative(y,[])erro[sintaxe] coluna 15: empty list not allowed

> derivative(y,[-1])recusado: entrada invalida para esta operacao <derivative_orders_invalid>

> derivative(y,[1.5])recusado: entrada invalida para esta operacao <derivative_orders_invalid>

> derivative(y,[x])recusado: entrada invalida para esta operacao <derivative_orders_invalid>

> derivative(y)erro[nome-desconhecido] coluna 1: unknown user function 'derivative': declare it first with 'NAME = function(v)' (or pass dep/var to dsolve: 'dsolve(eq, y, x)')

> derivative(y,[1],x)recusado: entrada invalida para esta operacao <derivative_arity>
```

Three facts follow. First, the orders list may contain several
entries and they are *preserved* — `derivative(y,[1,2])` prints as
`derivative(y,list(1,2))`, it is not collapsed to a single order
until something differentiates it (§4.9). Second, a list containing
only `0` collapses to the subject itself, just as `D(f,x,0)` does;
a mixed list such as `[1,0]` or `[0,1]` is preserved verbatim:

```text
> derivative(sin(x),[0])[exato] sin(x)

> derivative(x^2,[0])[exato] x^2

> derivative(y,[1,0])[exato] derivative(y,list(1,0))

> derivative(y,[0,1])[exato] derivative(y,list(0,1))
```

Third, the names that occur in some descriptions of this form —
`derivative_term` and `FunctionOf` — are not REPL input. Typing
them gives an unknown-function error, not a derivative:

```text
> derivative_term(y,1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> FunctionOf(y,x)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products
```

In this book, when we say "derivative term" we mean the printed
`derivative(f,list(...))` form above, and when we say "FunctionOf
dependency" we mean the dependence that a declaration
`y = function(x)` records (§4.9). Neither is a command you type.

## 4.4 Polynomials, powers, and constants

### 4.4.1 Powers of the variable

The power rule is exact and unadorned, for integer and fractional
exponents alike:

```text
> diff(x^3-2*x,x)[exato] 3 * x^2 - 2

> diff(x^4,x)[exato] 4 * x^3

> diff(x^3,x,2)[exato] 6 * x

> diff(x^3,x,3)[exato] 6

> diff(x^3,x,4)[exato] 0

> diff(x^(1/2),x)[exato] x^2^(-1) * 1/2 * x^(-1)

> diff(sqrt(x),x)[exato] 1/2 * x^(-1/2)

> diff(x^a,x)[exato] x^a * a * x^(-1)

> diff(x^pi,x)[exato] x^pi * pi * x^(-1)

> diff(x^e,x)[exato] x^e * e * x^(-1)

> diff(1/(x^2),x)[exato] -2 * x^(-3)

> diff(1/x,x)[exato] -x^(-2)
```

The derivative of `x^(1/2)` is printed in an unsimplified form,
`x^2^(-1) * 1/2 * x^(-1)`; `simplify` (or `expand`) cleans it to
`1/2 * x^(-1/2)`. Differentiation computes; simplification is a
separate step, and the REPL does not always perform it for you:

```text
> diff(x^(1/2),x)[exato] x^2^(-1) * 1/2 * x^(-1)

> simplify(diff(x^(1/2),x))[exato] 1/2 * x^(-1/2)

> expand(diff(x^(1/2),x))[exato] 1/2 * x^(-1/2)

> eval(diff(x^(1/2),x))[exato] x^2^(-1) * 1/2 * x^(-1)
```

### 4.4.2 Powers with the variable in the exponent

When the variable is in the exponent, the answer carries a logarithm
of the base; when both base and exponent are the variable, both
contribute:

```text
> diff(2^x,x)[exato] 2^x * log(2)

> diff(a^x,x)[exato] a^x * log(a)

> diff(e^x,x)[exato] e^x * log(e)

> diff(x^x,x)[exato] x^x * (log(x) + x * x^(-1))

> D(a^x,x)[exato] a^x * log(a)

> diff((x+1)^x,x)[exato] (x + 1)^x * (log(x + 1) + x * (x + 1)^(-1))

> diff((2*x)^x,x)[exato] (2 * x)^x * (log(2 * x) + x * 2 * (2 * x)^(-1))
```

A base that is not just the variable contributes its own
logarithm and chain factor: `(x+1)^x` gives
`log(x+1) + x * (x+1)^(-1)`, not just `log(x+1)`.

### 4.4.3 Constants, and symbols treated as constants

Numbers, `pi`, `e`, `I`, and `inf` differentiate to `0`. A symbol
that is not the differentiation variable is treated as a constant
*inside a composite expression*: `a`, `b`, `y`, `k`, `i` and `j` do
not move when you differentiate with respect to `x`.

```text
> diff(5,x)[exato] 0

> diff(pi,x)[exato] 0

> diff(e,x)[exato] 0

> diff(I,x)[exato] 0

> diff(2.5,x)[exato] 0

> diff(inf,x)[exato] 0

> diff(a*b,x)[exato] 0

> diff(exp(a),x)[exato] 0

> diff(pi*x,x)[exato] pi

> diff(a*x+b,x)[exato] a

> diff(x+a,x)[exato] 1

> diff(a*x,a)[exato] x

> diff(sin(a*x),x)[exato] cos(a * x) * a

> diff(exp(x),a)[exato] 0

> diff(x^2,i)[exato] 0

> diff(i^2,i)[exato] 2 * i
```

Differentiating with respect to a variable that does not occur
gives `0`, not a refusal:

```text
> diff(sin(x),y)[exato] 0

> D(sin(x),y)[exato] 0

> diff(x^2,k)[exato] 0

> D(x^2,i)[exato] 0

> diff(x^k,k)[exato] x^k * log(x)

> diff(k^x,x)[exato] k^x * log(k)
```

The exception — a *bare* symbol as the whole subject — is a
refusal, and it is the subject of §4.12.2.

## 4.5 Sums, products, quotients

The sum rule is transparent: each term is differentiated and the
results are added, in the order given:

```text
> diff(x^2+3*x+1,x)[exato] 2 * x + 3

> diff(3*x^2-2*x+5,x)[exato] 6 * x - 2

> diff(x*sin(x)+cos(x),x)[exato] sin(x) + x * cos(x) - sin(x)

> diff(log(x)+x^2,x)[exato] x^(-1) + 2 * x

> diff(sin(x)^2+cos(x)^2,x)[exato] 2 * sin(x) * cos(x) - 2 * cos(x) * sin(x)
```

The product rule is the Leibniz rule, and its output is often left
unsimplified — terms are written out, not collected:

```text
> diff(sin(x)*cos(x),x)[exato] cos(x) * cos(x) - sin(x) * sin(x)

> diff(x*sin(x),x)[exato] sin(x) + x * cos(x)

> diff(x^2*sin(x),x)[exato] 2 * x * sin(x) + x^2 * cos(x)

> diff(exp(2*x)*sin(3*x),x)[exato] exp(2 * x) * 2 * sin(3 * x) + exp(2 * x) * cos(3 * x) * 3

> diff(exp(x)*x,x)[exato] exp(x) * x + exp(x)

> D(exp(x)*x,x)[exato] exp(x) * x + exp(x)

> diff(sin(x)*cos(x),x,2)[exato] -sin(x) * cos(x) - cos(x) * sin(x) - cos(x) * sin(x) - sin(x) * cos(x)

> simplify(diff(sin(x)*cos(x),x,2))[exato] -4 * sin(x) * cos(x)
```

Quotients are handled by rewriting them as powers, so the
denominator's derivative appears as a negative power rather than
as a fraction:

```text
> diff(1/(x+1),x)[exato] -(x + 1)^(-2)

> diff(1/(x^2),x)[exato] -2 * x^(-3)

> diff(x/y,x)[exato] y^(-1)

> diff(x^2*y,x)[exato] 2 * x * y

> diff(x^2*y,y)[exato] x^2
```

## 4.6 The chain rule

The chain rule multiplies by the derivative of the inner expression.
For `sin(2*x)` the factor `2` is appended; for `sin(x^2)` the factor
`2*x` is; for `log(x^2)` the factor appears as `2*x` times the
power `x^(-2)`:

```text
> diff(sin(2*x),x)[exato] cos(2 * x) * 2

> diff(sin(pi*x),x)[exato] cos(pi * x) * pi

> diff(sin(x^2),x)[exato] cos(x^2) * 2 * x

> diff(exp(x^2),x)[exato] exp(x^2) * 2 * x

> diff(log(x^2),x)[exato] 2 * x * x^(-2)

> diff(sqrt(2*x),x)[exato] (2 * x)^(-1/2)

> diff(sin(x+a),x)[exato] cos(x + a)

> diff(sin(a*x),x)[exato] cos(a * x) * a

> diff((x+1)^3,x)[exato] 3 * (x + 1)^2

> diff((x+1)^2,x)[exato] 2 * (x + 1)

> diff(1/(x+1),x)[exato] -(x + 1)^(-2)
```

Compositions of compositions go through in one step:

```text
> diff(sin(x)^2,x)[exato] 2 * sin(x) * cos(x)

> diff(sinh(x)^2,x)[exato] 2 * sinh(x) * cosh(x)

> diff(exp(log(x)),x)[exato] exp(log(x)) * x^(-1)

> diff(log(abs(x)),x)[exato] x^(-1)
```

The chain rule is where the difference between "inside" and
"outside" first becomes visible in the *printed* form: the inner
derivative is multiplied on, but the result is not re-simplified —
`diff(log(2*x),x)` prints `2 * (2*x)^(-1)`, not `x^(-1)`:

```text
> diff(log(2*x),x)[exato] 2 * (2 * x)^(-1)

> diff(log(x)*2,x)[exato] x^(-1) * 2

> diff(sin(x)*2,x)[exato] cos(x) * 2
```

## 4.7 Higher orders

### 4.7.1 The `n` argument versus nesting

The third argument and nesting agree:

```text
> diff(x^4,x)[exato] 4 * x^3

> diff(x^4,x,2)[exato] 12 * x^2

> diff(x^4,x,3)[exato] 24 * x

> diff(x^4,x,4)[exato] 24

> diff(x^4,x,5)[exato] 0

> D(x^4,x,4)[exato] 24

> D(x^4,x,5)[exato] 0

> D(D(x^4,x),x)[exato] 12 * x^2

> diff(sin(x),x)[exato] cos(x)

> diff(sin(x),x,2)[exato] -sin(x)

> diff(sin(x),x,3)[exato] -cos(x)

> diff(sin(x),x,4)[exato] sin(x)

> diff(sin(x),x,5)[exato] cos(x)

> diff(exp(x),x,3)[exato] exp(x)

> diff(log(x),x,2)[exato] -x^(-2)

> diff(log(x),x,3)[exato] 2 * x^(-3)

> diff(1/x,x,2)[exato] 2 * x^(-3)
```

A polynomial of degree `d` differentiates to `0` at order `d+1` and
beyond; the trigonometric functions cycle with period 4. Note that
`diff(x^(1/2),x,2)` is again printed unsimplified — the two terms
`-1/4` and `-1/2` are *not* combined:

```text
> diff(x^(1/2),x,2)[exato] 1/4 * x^(-3/2) - 1/2 * x^(-3/2)

> diff(sqrt(x),x,2)[exato] -1/4 * x^(-3/2)
```

The order-0 asymmetry from §4.1.2 is the one place where `n`
cannot be traded for nesting: `D(f,x,0)` is `f` for an
explicit expression, while `diff(f,x,0)` is a refusal. For a
declared function order `0` does not give the subject back:

```text
> y = function(x)declared: y = function(x)

> D(y,x,0)recusado: entrada invalida para esta operacao <differentiate_absent>

> D(y(x),x,0)recusado: entrada invalida para esta operacao <differentiate_absent>

> D(D(y,x),x,0)[exato] derivative(y,list(1))

> D(x,x,0)recusado: entrada invalida para esta operacao <function_status_undeclared>
```

(`D(D(y,x),x,0)` above is order `0` of an already-formed
derivative, and returns that derivative.) Integer-valued
decimal orders such as `2.0` and `0.0` are accepted as
orders, as in §4.1.2.

### 4.7.2 Higher orders of a declared function

For a declared function, `n` and nesting also agree, and both
collapse to a single `derivative(y,list(n))`:

```text
> y = function(x)declared: y = function(x)

> D(y,x,2)[exato] derivative(y,list(2))

> D(D(y,x),x)[exato] derivative(y,list(2))

> diff(y,x,2)[exato] derivative(y,list(2))

> diff(diff(y,x),x)[exato] derivative(y,list(2))

> diff(y,x,3)[exato] derivative(y,list(3))

> D(y,x,3)[exato] derivative(y,list(3))

> D(D(D(y,x),x),x)[exato] derivative(y,list(3))
```

The Leibniz rule then applies to products involving a derivative
of a declared function — `D(sin(x)*D(y,x),x)` differentiates
`D(y,x)` to `derivative(y,list(2))` and multiplies by `sin(x)`:

```text
> y = function(x)declared: y = function(x)

> D(sin(x)*D(y,x),x)[exato] cos(x) * derivative(y,list(1)) + sin(x) * derivative(y,list(2))

> D(x*D(y,x),x)[exato] derivative(y,list(1)) + x * derivative(y,list(2))

> diff(sin(x)*D(y,x),x)[exato] cos(x) * derivative(y,list(1)) + sin(x) * derivative(y,list(2))

> D(D(y,x)*D(y,x),x)[exato] derivative(y,list(2)) * derivative(y,list(1)) + derivative(y,list(1)) * derivative(y,list(2))

> diff(D(y,x)*x,x)[exato] derivative(y,list(2)) * x + derivative(y,list(1))

> D(k*D(y,x),x)[exato] k * derivative(y,list(2))
```

## 4.8 Declared functions: `y = function(x)`

An unknown function is introduced by a declaration, not by an
assignment of a value:

```text
> y = function(x)declared: y = function(x)

> :varsbindings de sessao:
  y = function(x)

> y(x)[exato] y

> y[exato] y

> D(y,x)[exato] derivative(y,list(1))

> D(y(x),x)[exato] derivative(y,list(1))

> diff(y,x)[exato] derivative(y,list(1))

> diff(y(x),x)[exato] derivative(y,list(1))
```

Two things are worth noticing. First, the application `y(x)` prints
as the bare name `y`: the declaration says *which variable* the
function depends on, and the printed form drops the argument.
Second, the bare name `y` differentiates exactly as the application
does. There is no distinction between "the function" and "the
function applied" once it is declared.

A declaration binds the function to *one* variable. Differentiating
with respect to any other variable gives `0`, and applying the
function to any other argument is a syntax error:

```text
> y = function(x)declared: y = function(x)

> D(y,t)[exato] 0

> diff(y,t)[exato] 0

> D(y(x),t)[exato] 0

> y(z)erro[sintaxe] coluna 1: function application must match its declaration ('name = function(v)': only the declared variable is accepted)

> y(x+1)erro[sintaxe] coluna 1: function application must match its declaration ('name = function(v)': only the declared variable is accepted)
```

Without a declaration, an application is an unknown-function error,
and a bare name as a differentiation subject is a refusal
(§4.12.2):

```text
> f(x)erro[nome-desconhecido] coluna 1: unknown user function 'f': declare it first with 'NAME = function(v)' (or pass dep/var to dsolve: 'dsolve(eq, y, x)')

> diff(f(x),x)erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> D(f(x),x)erro[nome-desconhecido] coluna 3: unknown user function 'f': declare it first with 'NAME = function(v)' (or pass dep/var to dsolve: 'dsolve(eq, y, x)')

> D(f,x)recusado: entrada invalida para esta operacao <function_status_undeclared>
```

With a declaration, the unknown function behaves as an unknown
*rule* with a known *dependence*: products, chains, and sums are
differentiated, and every occurrence of the unknown derivative
appears as a formal `derivative(...)`:

```text
> y = function(x)declared: y = function(x)

> diff(y(x)*x,x)[exato] derivative(y,list(1)) * x + y

> D(y(x)*x,x)[exato] derivative(y,list(1)) * x + y

> D(sin(y),x)[exato] cos(y) * derivative(y,list(1))

> diff(sin(y),x)[exato] cos(y) * derivative(y,list(1))

> D(sin(y(x)),x)[exato] cos(y) * derivative(y,list(1))

> D(y+x,x)[exato] derivative(y,list(1)) + 1

> D(y(x)*y(x),x)[exato] derivative(y,list(1)) * y + y * derivative(y,list(1))
```

Note the chain rule again: `sin(y(x))` prints as `sin(y)`, and its
derivative is `cos(y) * derivative(y,list(1))`. The argument is
always shown in its collapsed, bare-name form.

### 4.8.1 Several declared functions

Each declaration records its own variable, and differentiating
with respect to one leaves the others constant:

```text
> f = function(x)declared: f = function(x)

> g = function(y)declared: g = function(y)

> D(f(x)+g(y),x)[exato] derivative(f,list(1))

> D(f(x)+g(y),y)[exato] derivative(g,list(1))

> diff(f(x)*g(y),x)[exato] derivative(f,list(1)) * g

> diff(f(x)*g(y),y)[exato] f * derivative(g,list(1))

> D(f(x),y)[exato] 0

> D(g(y),x)[exato] 0

> D(sin(f(x)),x)[exato] cos(f) * derivative(f,list(1))

> D(f(x)*x+g(y)*y,x)[exato] derivative(f,list(1)) * x + f
```

### 4.8.2 Redeclaration, rebinding, and `clear`

A declaration can be replaced by another declaration with a
different variable, and the new dependence takes effect at once.
Rebinding a name to a number destroys its function status, and
`clear` removes declarations altogether:

```text
> y = function(t)declared: y = function(t)

> D(y,x)[exato] 0

> diff(y,x)[exato] 0

> D(y,t)[exato] derivative(y,list(1))

> diff(y,t)[exato] derivative(y,list(1))

> D(y(t),x)[exato] 0

> D(y(t),t)[exato] derivative(y,list(1))

> y = function(x)declared: y = function(x)

> D(y,x)[exato] derivative(y,list(1))

> D(y,t)[exato] 0
```

```text
> z = function(w)declared: z = function(w)

> D(z,w)[exato] derivative(z,list(1))

> D(z,x)[exato] 0

> diff(z,x)[exato] 0

> z(w)[exato] z

> z(x)erro[sintaxe] coluna 1: function application must match its declaration ('name = function(v)': only the declared variable is accepted)

> D(sin(z),w)[exato] cos(z) * derivative(z,list(1))

> D(z(w)*w,w)[exato] derivative(z,list(1)) * w + z
```

```text
> k = 3[exato] 3

> k[exato] 3

> k = function(t)declared: k = function(t)

> k[exato] k

> k(t)[exato] k

> D(k(t),t)[exato] derivative(k,list(1))

> D(k,x)[exato] 0

> sin = function(x)erro[sintaxe] coluna 1: reserved name 'sin': cannot bind over catalog names or commands
```

Catalog names cannot be redeclared as functions; `sin` is reserved.
The multi-command form `y = function(x); D(y,x)` is also accepted
and prints the declaration first, then the result:

```text
> y = function(x); D(y,x)declared: y = function(x)
[exato] derivative(y,list(1))

> y = function(x); diff(y,x)declared: y = function(x)
[exato] derivative(y,list(1))

> y = function(x); D(y,x,2)declared: y = function(x)
[exato] derivative(y,list(2))

> clear
> D(y,x)recusado: entrada invalida para esta operacao <function_status_undeclared>
```

After `clear`, `y` is no longer a declared function and the formal
derivative is refused again — the dependence was in the session,
not in the expression.

## 4.9 The dependency a declaration records

The printed form `derivative(y,list(1))` does *not* record the
variable it was taken with respect to. It records only the subject
`y` and the order `1`. The dependence on `x` lives in the session,
in the declaration `y = function(x)`. This is the one place where
the REPL's formal derivative differs from an ordinary mathematical
derivative symbol, and it is observable:

```text
> derivative(y,[1])[exato] derivative(y,list(1))

> D(derivative(y,[1]),x)recusado: entrada invalida para esta operacao <differentiate_absent>

> diff(derivative(y,[1]),x)recusado: operacao nao suportada pelo motor <differentiate_absent]

> y = function(x)declared: y = function(x)

> derivative(y,[1])[exato] derivative(y,list(1))

> D(derivative(y,[1]),x)[exato] derivative(y,list(2))

> diff(derivative(y,[1]),t)recusado: operacao nao suportada pelo motor <derivative_chain_undetermined>

> D(derivative(y,[1]),t)recusado: entrada invalida para esta operacao <derivative_chain_undetermined>
```

Before the declaration, differentiating the atom is refused: the
engine cannot tell whether `y` is a function of `x` at all. After
the declaration, differentiating with respect to `x` adds one to
the order; differentiating with respect to `t` — a variable the
declaration does not mention — is refused with the named reason
`<derivative_chain_undetermined>`: the chain is undetermined, not
assumed to be zero.

A multi-entry order list is summed when it is differentiated, and
the result is a single order:

```text
> y = function(x)declared: y = function(x)

> derivative(y,[1,2])[exato] derivative(y,list(1,2))

> D(derivative(y,[1,2]),x)[exato] derivative(y,list(4))

> derivative(y,[2,1])[exato] derivative(y,list(2,1))

> D(derivative(y,[2,1]),x)[exato] derivative(y,list(4))

> derivative(y,[3])[exato] derivative(y,list(3))

> D(derivative(y,[3]),x)[exato] derivative(y,list(4))

> D(derivative(y,[0]),x)[exato] derivative(y,list(1))
```

`[1,2]` differentiates to `list(4)` because the orders are added
together and one more is taken: `1 + 2 + 1 = 4`. The order of the
entries does not matter — `[2,1]` also gives `list(4)`. This is the
canonical collapsing rule for a derivative atom that is
differentiated again under a known dependence. And the zero case
confirms the reading: `derivative(y,[0])` *is* `y`, so
differentiating it with respect to `x` gives the first derivative.

Contrast with §4.2.3: `D(D(y,x),x)` also gives `derivative(y,list(2))`,
but there the inner `D` was computed in context and the collapse
happened at build time. `D(derivative(y,[1]),x)` starts from a
printed atom and collapses it by the rule above. The results agree;
the routes differ.

## 4.10 Special functions and constants

### 4.10.1 Trigonometric and hyperbolic functions

```text
> diff(sin(x),x)[exato] cos(x)

> diff(cos(x),x)[exato] -sin(x)

> diff(tan(x),x)[exato] cos(x)^(-2)

> diff(sec(x),x)[exato] cos(x)^(-2) * sin(x)

> diff(csc(x),x)[exato] -sin(x)^(-2) * cos(x)

> diff(sinh(x),x)[exato] cosh(x)

> diff(cosh(x),x)[exato] sinh(x)

> diff(tanh(x),x)[exato] cosh(x)^(-2)

> diff(coth(x),x)[exato] sinh(x) * sinh(x)^(-1) - cosh(x) * sinh(x)^(-2) * cosh(x)

> diff(sech(x),x)[exato] -cosh(x)^(-2) * sinh(x)

> diff(csch(x),x)[exato] -sinh(x)^(-2) * cosh(x)

> cot(x)[exato] cos(x) * sin(x)^(-1)

> diff(cot(x),x)[exato] -sin(x) * sin(x)^(-1) - cos(x) * sin(x)^(-2) * cos(x)

> D(cot(x),x)[exato] -sin(x) * sin(x)^(-1) - cos(x) * sin(x)^(-2) * cos(x)
```

`cot` *is* in the confirmed catalogue (it appears in the
`:help` `funcoes:` line): `cot(x)` is `cos(x) * sin(x)^(-1)`
and its derivative is the unsimplified form above. The
inverse functions use the `arc` names, not the abbreviated
ones. `asin`, `acos`, and `atan` are not in the confirmed
catalogue — typing them is an unknown-function error, not a
differentiation refusal:

```text
> diff(arcsin(x),x)[exato] (1 - x^2)^(-1/2)

> diff(arccos(x),x)[exato] -(1 - x^2)^(-1/2)

> diff(arctan(x),x)[exato] (1 + x^2)^(-1)

> diff(arcsinh(x),x)[exato] (1 + x^2)^(-1/2)

> diff(arccosh(x),x)[exato] (x^2 - 1)^(-1/2)

> diff(arctanh(x),x)[exato] (1 - x^2)^(-1)

> asin(x)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'sin'?

> diff(asin(x),x)erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products (sin)
```

### 4.10.2 Logarithms, exponentials, roots

`ln` is an alias of `log`: `ln(x)` prints as `log(x)` and
differentiates the same way.

```text
> ln(x)[exato] log(x)

> diff(ln(x),x)[exato] x^(-1)

> diff(log(x),x)[exato] x^(-1)

> diff(exp(x),x)[exato] exp(x)

> diff(sqrt(x),x)[exato] 1/2 * x^(-1/2)

> diff(exp(-x),x)[exato] -exp(-x)

> diff(exp(log(x)),x)[exato] exp(log(x)) * x^(-1)
```

### 4.10.3 `erf`, `si`, `ei`, `ci`, and `zeta`

The error function and the sine and exponential integrals
differentiate to elementary forms, with the chain factor when the
argument is scaled:

```text
> diff(erf(x),x)[exato] 2 * pi^(-1/2) * exp(-x^2)

> diff(erf(2*x),x)[exato] 4 * pi^(-1/2) * exp(-(2 * x)^2)

> diff(erf(x),x,2)[exato] -4 * pi^(-1/2) * exp(-x^2) * x

> diff(si(x),x)[exato] sin(x) * x^(-1)

> diff(si(2*x),x)[exato] sin(2 * x) * (2 * x)^(-1) * 2

> diff(si(x),x,2)[exato] cos(x) * x^(-1) - sin(x) * x^(-2)

> diff(ei(x),x)[exato] exp(x) * x^(-1)

> diff(ei(2*x),x)[exato] exp(2 * x) * (2 * x)^(-1) * 2

> diff(ci(x),x)[exato] cos(x) * x^(-1)

> diff(ci(2*x),x)[exato] cos(2 * x) * (2 * x)^(-1) * 2

> diff(ei(x),x,2)[exato] exp(x) * x^(-1) - exp(x) * x^(-2)

> diff(ci(x),x,2)[exato] -sin(x) * x^(-1) - cos(x) * x^(-2)
```

The zeta function differentiates to a *formal* derivative of
itself, `zeta_deriv(1,x)` — the first derivative is a named
function, not an elementary expression, and the second derivative
simply increments the index:

```text
> diff(zeta(x),x)[exato] zeta_deriv(1,x)

> diff(zeta(2*x),x)[exato] zeta_deriv(1,2 * x) * 2

> diff(zeta(x),x,2)[exato] zeta_deriv(2,x)

> diff(zeta(x),x,3)[exato] zeta_deriv(3,x)

> diff(zeta(2*x),x,2)[exato] zeta_deriv(2,2 * x) * 4
```

Higher orders simply increment the index, including for a
scaled argument (`zeta(2*x)` at order `2` picks up the
chain factor `4`).

### 4.10.4 Scaled arguments

The chain factor is the derivative of the argument, whether the
argument is `2*x`, `pi*x`, or the argument is multiplied by a
constant outside the function:

```text
> diff(sin(2*x),x)[exato] cos(2 * x) * 2

> diff(sin(pi*x),x)[exato] cos(pi * x) * pi

> diff(exp(2*x),x)[exato] exp(2 * x) * 2

> diff(sinh(2*x),x)[exato] cosh(2 * x) * 2

> diff(sin(x)*2,x)[exato] cos(x) * 2

> diff(exp(x)*2,x)[exato] exp(x) * 2

> diff(log(x)*2,x)[exato] x^(-1) * 2

> diff(erf(x)*2,x)[exato] 4 * pi^(-1/2) * exp(-x^2)
```

### 4.10.5 Constants again

`pi`, `e`, and `I` are constants for differentiation, and powers
of them keep the constant in the coefficient:

```text
> diff(pi*x,x)[exato] pi

> diff(pi*x,x,2)[exato] 0

> diff(x^pi,x)[exato] x^pi * pi * x^(-1)

> diff(x^e,x)[exato] x^e * e * x^(-1)

> D(x^pi,x)[exato] x^pi * pi * x^(-1)

> diff(e^x,x)[exato] e^x * log(e)
```

## 4.11 Differentiating series

`diff` differentiates a `taylor` expansion term by term and drops
the order of the remainder by one:

```text
> taylor(exp(x),x,0,4)[exato] 1 + x + 1/2 * x^2 + 1/6 * x^3 + O(x^4)

> diff(taylor(exp(x),x,0,4),x)[exato] 1 + x + 1/2 * x^2 + O(x^3)

> diff(taylor(sin(x),x,0,6),x)[exato] 1 - 1/2 * x^2 + 1/24 * x^4 + O(x^5)

> diff(taylor(exp(x),x,0,4),x,2)[exato] 1 + x + O(x^2)

> diff(taylor(cos(x),x,0,4),x)[exato] -x + O(x^3)
```

The formal operator does not do this — `D` of a series is a
refusal — and a series of order 1 has nothing to differentiate
into:

```text
> D(taylor(exp(x),x,0,4),x)recusado: entrada invalida para esta operacao <differentiate_absent>

> diff(taylor(exp(x),x,0,1),x)recusado: operacao nao suportada pelo motor <series_differentiate_absent>
```

## 4.12 Refusals

Refusals come in three shapes, and the shape tells you which
layer rejected the input:

- `erro[...]` — a syntax, arity, or unknown-name error, before
  differentiation is attempted.
- `recusado: entrada invalida para esta operacao <...>` — the
  arguments are invalid for this operation (`D`'s phrasing).
- `recusado: operacao nao suportada pelo motor <...>` — the engine
  has no rule for this subject (`diff`'s phrasing).

### 4.12.1 Non-differentiable subjects

`abs`, `sign`, and `floor` have no derivative in this REPL, and
neither do `gamma` or the Bessel functions, in `diff` or in `D`,
at any order:

```text
> diff(abs(x),x)recusado: operacao nao suportada pelo motor <differentiate_absent>

> diff(abs(x^2),x)recusado: operacao nao suportada pelo motor <differentiate_absent>

> diff(abs(x+1),x)recusado: operacao nao suportada pelo motor <differentiate_absent>

> diff(sign(x),x)recusado: operacao nao suportada pelo motor <differentiate_absent>

> diff(floor(x),x)recusado: operacao nao suportada pelo motor <differentiate_absent>

> diff(gamma(x),x)recusado: operacao nao suportada pelo motor <differentiate_absent>

> diff(besselj(1,x),x)recusado: operacao nao suportada pelo motor <differentiate_absent>

> diff(abs(x),x,2)recusado: operacao nao suportada pelo motor <differentiate_absent>

> D(abs(x),x)recusado: entrada invalida para esta operacao <differentiate_absent>

> D(gamma(x),x)recusado: entrada invalida para esta operacao <differentiate_absent>

> eval(diff(abs(x),x))recusado: entrada invalida para esta operacao <differentiate_absent>
```

The underlying reason is the same — `<differentiate_absent>` —
but the sentence differs: `diff` says the operation is not
supported by the engine, `D` says the input is invalid for the
operation, and `eval(diff(...))` takes `D`'s phrasing. The
difference is presentational; the refusal is the same.

Contrast `log(abs(x))`, which *does* differentiate (to `x^(-1)`),
because the `abs` there is inside a logarithm whose derivative is
a power: the engine differentiates the logarithm and does not
need a derivative of `abs` itself.

### 4.12.2 Abstract subjects: the bare symbol

A bare symbol as the whole subject is refused, in both `diff`
and `D`, with `<function_status_undeclared>`:

```text
> diff(x,x)recusado: operacao nao suportada pelo motor <function_status_undeclared>

> diff(y,x)recusado: operacao nao suportada pelo motor <function_status_undeclared>

> diff(a,x)recusado: operacao nao suportada pelo motor <function_status_undeclared>

> diff(x,y)recusado: operacao nao suportada pelo motor <function_status_undeclared>

> diff(q,x)recusado: operacao nao suportada pelo motor <function_status_undeclared>

> D(x,x)recusado: entrada invalida para esta operacao <function_status_undeclared>

> D(y,x)recusado: entrada invalida para esta operacao <function_status_undeclared>

> D(y,y)recusado: entrada invalida para esta operacao <function_status_undeclared>
```

The engine will not guess whether a bare `x` is a constant, a
function of something, or the variable itself — `diff(x,x)` is
*not* `1` in this REPL. As soon as the symbol occurs inside a
composite expression, the guess is no longer needed and the
derivative is computed:

```text
> diff(x+1,x)[exato] 1

> diff(2*x,x)[exato] 2

> diff(x*y,x)[exato] y

> diff(x*y,y)[exato] x

> diff(a*x,x)[exato] a

> diff(exp(a),x)[exato] 0

> diff(a*b,x)[exato] 0
```

Binding `x` to a number in the session does not change this:
`diff(x,x)` is still refused after `x = 3`, while `diff(x^2,x)`
still prints `2 * x`. The derivative is computed from the
expression, not from the current binding. Declaring `y` as a
function (§4.8) is the only way to make a bare `y` differentiable,
and then it differentiates formally.

### 4.12.3 Bad variables, bad orders, and unknown names

```text
> diff(x^2,pi)recusado: entrada invalida para esta operacao <variable_expected_got_constant>

> diff(x^2,2)recusado: entrada invalida para esta operacao <variable_expected_got_value>

> diff(x^2,sin(x))recusado: entrada invalida para esta operacao <variable_expected_got_function>

> diff(x^2,x+1)recusado: entrada invalida para esta operacao <variable_expected_got_operator>

> diff(sin(x),x,0)recusado: entrada invalida para esta operacao <diff_order_not_positive_int>

> D(sin(x),x,0)[exato] sin(x)

> D(sin(x),x,-1)recusado: entrada invalida para esta operacao <derivative_order_invalid>

> D(sin(x),x,1.5)recusado: entrada invalida para esta operacao <derivative_order_invalid>

> derivative(y,[-1])recusado: entrada invalida para esta operacao <derivative_orders_invalid>

> derivative(y,[1.5])recusado: entrada invalida para esta operacao <derivative_orders_invalid>

> D(x^2,pi)[exato] 0

> D(x^2,2)[exato] 0

> D(x^2,sin(x))[exato] 0

> D(x^2,x+1)[exato] 0
```

The last four lines are the `D` side of the asymmetry in
§4.1.2: `diff` refuses a non-symbol variable with the
`variable_expected_got_*` tags above, while `D` returns `0`.
Unknown function names are a different failure from a refusal to
differentiate: `asin`, `digamma`, `polylog`, and `airy` are not
in the confirmed catalogue, so the parser rejects them before
differentiation is considered (`cot` is *not* in this list —
it is in the catalogue and differentiates, §4.10.1):

```text
> diff(asin(x),x)erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products (sin)

> diff(digamma(x),x)erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products (gamma)

> diff(polylog(2,x),x)erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> diff(airy(1,x),x)erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products
```

Use `arcsin`, `arccos`, `arctan` (and `arcsinh`, `arccosh`,
`arctanh`) for the inverses. A name that is in the catalogue but
has no derivative rule (`gamma`, `besselj`) gives
`<differentiate_absent>`; a name that is not in the catalogue
gives `erro[nome-desconhecido]`. The distinction is diagnostic:
the first says "known, not differentiable here", the second says
"not a name this REPL knows".

## 4.13 A worked check: verifying a solution

The formal derivative earns its keep inside `dsolve`. A second
derivative of a candidate solution can be checked directly:

```text
> y = function(x)declared: y = function(x)

> dsolve(D(y,x,2)+y==0,y)[exato] <constcoef> cos(x) * C1 + sin(x) * C2

> diff(cos(x)*C1+sin(x)*C2,x,2)[exato] -cos(x) * C1 - sin(x) * C2

> simplify(diff(cos(x)*C1+sin(x)*C2,x,2)+(cos(x)*C1+sin(x)*C2))[exato] 0
```

The second derivative of the proposed solution is the negative of
the solution itself, as the equation `D(y,x,2)+y==0` requires.
`dsolve` also accepts `diff` for the derivative term once `y` is
declared:

```text
> y = function(x)declared: y = function(x)

> dsolve(D(y(x),x)+1==0,y)[exato] <direct> -x + C1

> dsolve(diff(y,x)+1==0,y)[exato] <direct> -x + C1

> dsolve(D(y(x),x,2)+1==0,y)[exato] <direct> -1/2 * x^2 + C2 * x + C1
```

## 4.14 Summary

- `diff(f, x[, n])` computes the derivative, for `n` a positive
  integer; `diff` is a command, so put it inside another call or
  after an operator, not on the left of a product.
- `D(f, x[, n])` builds a formal derivative that computes
  immediately at the top level, stays formal under `expand` and
  inside `dsolve`, and accepts order `0` for an explicit
  expression (the subject itself; not for a declared function).
  A non-symbol second argument returns `0` under `D`, whereas
  `diff` refuses it. Integer-valued decimals (`2.0`, `0.0`)
  are accepted as orders.
- `derivative(f, [orders])` is the inert printed form: type it
  with square brackets, read it back as `list(...)`, and expect
  it never to compute by itself. A `[0]` entry collapses to the
  subject; several entries are preserved until something
  differentiates the atom, when they are summed with one more.
- Declare unknown functions with `y = function(x)`. The bare
  name and the application `y(x)` then both differentiate to
  `derivative(y, list(1))`, and the declaration — not the printed
  atom — is what records the dependence on `x`. Differentiating
  a printed `derivative(y, [1])` with respect to a variable the
  declaration does not mention is refused as
  `<derivative_chain_undetermined>`.
- Chain, product, and power rules apply as expected, but the
  result is not always simplified: `simplify` or `expand` will
  clean up forms such as `diff(x^(1/2), x)` and
  `diff(sin(x)*cos(x), x, 2)`.
- A bare symbol, a non-differentiable function (`abs`, `sign`,
  `floor`, `gamma`, `besselj`), and a name outside the confirmed
  catalogue are three different refusals. The reason printed —
  `<function_status_undeclared>`, `<differentiate_absent>`, or
  `erro[nome-desconhecido]` — tells you which one you hit.
