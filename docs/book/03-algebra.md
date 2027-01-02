# Chapter 3 — Symbolic Algebra: Expand, Factor, Simplify, and Rational Forms

> *The symmath REPL (`smu_adapter`) — REPL syntax only. Every example in this
> chapter was captured by running the existing binary
> (`printf '...' | timeout 10 ./build/ui/smu_adapter`); nothing was built
> and no C++ API is used anywhere in this chapter.*

This chapter is about the algebra that happens *before* numbers are ever
involved: distributing, factoring, cancelling, putting fractions over a
common denominator, splitting them apart again, and reading off degrees
and coefficients. The functions are

```text
expand, factor, simplify, cancel, apart, together, texp, treduce,
gcd, numerator, denominator, degree, coefficient, collect, part,
groebner, at
```

`:help` groups the first eight under the heading `algebraica`:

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

The `:help` capture above is in full: 20 lines, from the
`comandos por familia` line through the final `nao suportado:` line.

The rest of this chapter treats `gcd`, `numerator`/`denominator`,
`degree`, `coefficient`, `collect`, `part`, `groebner`, and `at`
together with them, because in practice they are the inspection and
evaluation tools that go with the transformations. They all share one
habit worth learning first: they are *shape* operations. Each one looks
at the form of its argument, changes that form in one specific way, and
— if the form is not one it accepts — refuses, instead of guessing.
Most of this chapter is therefore a record of exactly which shapes
each function accepts, which shapes it leaves alone, and which shapes
make it refuse. The refusals are part of the documentation: a
`recusado` line tells you as much about the function as a successful
result does.

## 3.1 How to read an algebra result

A successful algebra call prints `[exato]` and a value, in the usual
captured form:

```text
> expand((x+1)^2)[exato] x^2 + 2 * x + 1

> factor(x^2-1)[exato] (x - 1) * (x + 1)

> cancel((x^2-1)/(x-1))[exato] x + 1
```

Three facts about this output recur through the whole chapter.

**First, term order is not a promise.** `expand((x+y)^2)` does not
come out in the order you might write it:

```text
> expand((x+y)^2)[exato] y^2 + x^2 + 2 * x * y

> expand((a+b)^3)[exato] b^3 + a^3 + 3 * a^2 * b + 3 * a * b^2

> expand((x+1)^2*(y+1))[exato] x^2 * y + x^2 + 2 * x * y + y + 2 * x + 1
```

The *set* of terms is the distributed form; the order in which they
are printed is the program's internal order, and it is not sorted by
degree and not sorted by the order in which the variables were
typed. The same holds for other functions: `expand((1+x)^2)` and
`expand((x+1)^2)` both print `x^2 + 2 * x + 1`, and
`expand((y+x)^2)` prints the same `y^2 + x^2 + 2 * x * y` as
`expand((x+y)^2)`. If you need to compare two forms, compare them
with `eq`, not by eye:

```text
> eq(expand((x+y)^2), x^2+2*x*y+y^2)[exato] <decidido> verdadeiro
```

**Second, a refusal comes in two grammatical families, and the
difference is informative.** A call with no argument at all, or with
too many arguments for a one-argument function, is rejected by the
parser before the function is even consulted:

```text
> expand()erro[sintaxe] coluna 7: empty argument in call
```

Note the absence of `[exato]`: a parser rejection carries no
result marker at all. Similarly,

```text
> expand(x,y)erro[aridade] coluna 7: wrong number of arguments for this command

> factor(x,y)erro[aridade] coluna 7: wrong number of arguments for this command

> simplify(x,y)erro[aridade] coluna 9: wrong number of arguments for this command

> cancel(x,y)erro[aridade] coluna 7: wrong number of arguments for this command

> together(x,y)erro[aridade] coluna 9: wrong number of arguments for this command

> texp(x,y)erro[aridade] coluna 5: wrong number of arguments for this command

> treduce(x,y)erro[aridade] coluna 8: wrong number of arguments for this command
```

A call with the right number of arguments but an *unacceptable
shape* is refused by the function itself, in Portuguese, with a
machine-readable tag in angle brackets:

```text
> apart(1/(x^2+1),x)recusado: entrada invalida para esta operacao <pole_shape_unsupported>

> gcd(x^2-1,x^2+1)recusado: entrada invalida para esta operacao <gcd_absent>

> factor(1/0)[exato] 0^(-1)
```

The first two are refusals; the third is not — `factor(1/0)`
passes through as `0^(-1)` (Section 3.1.1 and Section 3.3), and
the one-argument `apart(1/(x^2+1))` likewise passes through as
`(x^2 + 1)^(-1)` (Section 3.8). The tag (`<pole_shape_unsupported>`,
`<gcd_absent>`, and so on) is quoted verbatim in every section below.
Learn to read it: it names the *reason* the shape was rejected, and
often tells you which other function would accept the input instead.
A third, rarer form is a bare refusal with no tag at all —

```text
> at(x, solve(x+1==x+2,x))recusado: entrada invalida para esta operacao
```

— which happens when the refusal originates inside a nested call
(`solve` here) and propagates outward. Section 3.17 explains that
case.

The empty-call wording also differs between functions. The
one-argument transformers above report `erro[sintaxe] ... empty
argument in call`, while `gcd`, `numerator`, `denominator`,
`degree`, `coefficient`, `collect`, `part`, and `groebner` report
`erro[aridade] coluna N: function call needs at least one argument`
instead. For example:

```text
> gcd()erro[aridade] coluna 5: function call needs at least one argument

> numerator()erro[aridade] coluna 11: function call needs at least one argument

> part()erro[aridade] coluna 6: function call needs at least one argument
```

**Third, bindings are substituted before algebra runs.** If `x`
is bound in the session, `expand((x+1)^2)` is not an algebraic
identity at all — it is arithmetic on the bound value:

```text
> x = 3[exato] 3

> expand((x+1)^2)[exato] 16

> :clear
> expand((x+1)^2)[exato] x^2 + 2 * x + 1
```

Use fresh symbols for symbolic work, or `:clear` first. The same
warning applies to `factor`, `cancel`, and every other function in
this chapter: they see the session as it is, not the session as
you wish it were.

### 3.1.1 Division by zero: a cross-cutting warning

Chapter 2 showed that `1/0` is not refused at the parser level.
The algebra functions split sharply on it. Some rewrite it as a
power of zero and carry on; others refuse, each with its own tag:

```text
> expand(1/0)[exato] 0^(-1)

> simplify(1/0)[exato] 0^(-1)

> texp(1/0)[exato] 0^(-1)

> treduce(1/0)[exato] 0^(-1)

> collect(1/0,x)[exato] 0^(-1)

> factor(1/0)[exato] 0^(-1)

> degree(1/0,x)[exato] 0

> cancel(1/0)recusado: entrada invalida para esta operacao <not_rationalizable>

> apart(1/0)recusado: entrada invalida para esta operacao <not_rationalizable>

> together(1/0)recusado: entrada invalida para esta operacao <not_rationalizable>

> gcd(1/0,5)recusado: entrada invalida para esta operacao <gcd_absent>

> numerator(1/0)recusado: entrada invalida para esta operacao <fraction_part_absent>
```

Do not read `0^(-1)` as a computed value. It is the program's
way of saying "this was a division by zero, kept in symbolic form".
The functions that refuse are the ones that must actually *use*
the denominator — to cancel it or split it. `factor` rewrites
`1/0` as `0^(-1)` instead (Section 3.3), and `degree(1/0,x)`
returns `0` because there is no `x` in `1/0` (Section 3.12).

## 3.2 `expand`: distribute, and nothing more

**Input.** Exactly one argument, any expression. `expand(x,y)`
and `expand()` are arity/syntax errors (Section 3.1).

**Output.** A distributed (expanded) form: sums inside products
and integer powers are multiplied out, powers of products are
pushed onto the factors, and numeric powers are evaluated:

```text
> expand((x+1)^2)[exato] x^2 + 2 * x + 1

> expand((x+1)^3)[exato] x^3 + 3 * x^2 + 3 * x + 1

> expand((x-1)^2)[exato] x^2 - 2 * x + 1

> expand(2*(x+3))[exato] 2 * x + 6

> expand(x*(y+1))[exato] x * y + x

> expand((x+1)^2*(y+1))[exato] x^2 * y + x^2 + 2 * x * y + y + 2 * x + 1

> expand((x+1)^4)[exato] x^4 + 4 * x^3 + 6 * x^2 + 4 * x + 1

> expand((x+1)^5)[exato] x^5 + 5 * x^4 + 10 * x^3 + 10 * x^2 + 5 * x + 1

> expand((2*x+3*y)^2)[exato] 9 * y^2 + 4 * x^2 + 12 * x * y

> expand((x*y)^2)[exato] x^2 * y^2

> expand((x+1)/2)[exato] 1/2 * x + 1/2

> expand((1+2*I)*(3+4*I))[exato] 10 * I - 5

> expand(2^3)[exato] 8

> expand((x+1)^0)[exato] 1

> expand((x+1)^1)[exato] x + 1
```

**What `expand` does not do** is the interesting part. It does not
expand the *arguments* of functions, it does not expand negative or
fractional powers into sums, and it does not cancel fractions
generally (see the quotient examples below):

```text
> expand(sin(x+y))[exato] sin(x + y)

> expand(exp(x+y))[exato] exp(x + y)

> expand(log(x*y))[exato] log(x * y)

> expand((x+1)^-1)[exato] (x + 1)^(-1)

> expand(1/(x+1))[exato] (x + 1)^(-1)

> expand((x+1)^-2)[exato] (x^2 + 2 * x + 1)^(-1)

> expand((x+1)^(1/2))[exato] (x + 1)^(1/2)

> expand((x+1)^x)[exato] (x + 1)^x

> expand((x^2-1)/(x-1))[exato] (x - 1)^(-1) * x^2 - (x - 1)^(-1)
```

Note the asymmetry in the negative-power cases: for `(x+1)^-2`
the *base* is expanded first and only then raised to `-1`, while
for `(x+1)^-1` the base is left alone. This is one rule, not two:
`expand` expands the positive power `base^|n|` and then takes the
reciprocal — for `|n| = 1` there is nothing to expand, and the
result is the input's own reciprocal form. It matches the
standard `Expand` convention. And `expand((x+1)^(1/2))`
does not produce a square-root form at all; it leaves the exponent
as `1/2`, printing `(x + 1)^(1/2)`. If you want a sum or product
of sines and cosines, that is `texp` (Section 3.9), not `expand`.

Beyond the cases above, `expand` also splits an exponential of
a sum, cancels a pure power quotient, and expands the base of a
negative-integer power before reciprocating it. A fractional
power such as `(x+1)^(1/3)` is left with its exponent as `1/3`:

```text
> expand(2^(x+1))[exato] 2^x * 2

> expand(x^2/x)[exato] x

> expand((x+1)^-3)[exato] (x^3 + 3 * x^2 + 3 * x + 1)^(-1)

> expand((x+1)^-4)[exato] (x^4 + 4 * x^3 + 6 * x^2 + 4 * x + 1)^(-1)

> expand((x+1)^(1/3))[exato] (x + 1)^(1/3)
```

So `expand((x+1)^-3)` and `expand((x+1)^-4)` follow the
`(x+1)^-2` pattern (expand `base^|n|`, then take the reciprocal),
while `expand((x+1)^(1/3))` is left as `(x + 1)^(1/3)`, with the
exponent `1/3` unchanged, as with `1/2` above. And `expand(x^2/x)` cancels to
`x`, even though `expand((x^2-1)/(x-1))` above only distributes
the numerator over the negative power.

**Unit numerators print explicitly.** A unit numerator over a
binomial or trinomial denominator prints as `1 / (x^2 - 1)`,
with the `1` present. This occurs for `expand`, `cancel`, and
`together` alike; `factor` instead factors the denominator:

```text
> expand(1/(x^2-1))[exato] 1 / (x^2 - 1)

> expand(1/(x^2+1))[exato] 1 / (x^2 + 1)

> cancel(1/(x^2-1))[exato] 1 / (x^2 - 1)

> factor(1/(x^2-1))[exato] ((x - 1) * (x + 1))^(-1)

> together(1/(x^2-1))[exato] 1 / (x^2 - 1)
```

`numerator(1/(x^2-1))` also returns `1` (Section 3.11), matching
the printed unit numerator.

**Declared functions.** After `f = function(x)`, the one-argument
transforms preserve the application: `expand(f(x))` returns
`f(x)`, `simplify(f(x)^2)` returns `f(x)^2`, and `factor(f(x)^2-1)`
returns `(f(x) - 1) * (f(x) + 1)` — the header is never demoted
to a bare symbol `f`.

**Refusals.** In the probes for this chapter, `expand` refused
nothing except arity/syntax errors and unknown function names
(`expand(f(x))` is an `erro[nome-desconhecido]`). It passes
`1/0` through as `0^(-1)` (Section 3.1.1), leaves
`(x+1)^x` and `(x+1)^(1/2)` untouched, and never raises a
`<...>` refusal tag. That permissiveness is a feature and a trap:
a result that looks unchanged is not necessarily an error — it
means the input had no distribution to perform.

**Interactions.** `expand` and `factor` are near-inverses, but
only near. `factor(expand((x+1)^2))` returns `(x + 1)^2` and
`expand(factor(x^2-1))` returns `x^2 - 1`, and the round trip
also holds for two-variable squares now: `factor((x+y)^2)`
returns `(x + y)^2` (Section 3.3). `expand` and `simplify` differ in the other direction:
`simplify((x+1)^2)` keeps `(x + 1)^2`, while `expand` distributes
it. Choose `expand` when you want a polynomial in sum-of-monomials
form — for `degree` and `coefficient` (Sections 3.12–3.13), for
instance, feeding `expand((x+1)^2)` and feeding `(x+1)^2`
directly give the same answers, because those functions expand
internally.

## 3.3 `factor`: put the polynomial back into product form

**Input.** Exactly one argument. It is described below for
polynomials (rational coefficients are fine; Section 3.3.1),
but it does *not* refuse non-polynomial input: see **No
refusal for non-polynomial input** below.

**Output.** A product of factors, with repeated factors written
as powers and integer content pulled out front:

```text
> factor(x^2-1)[exato] (x - 1) * (x + 1)

> factor(x^2-4)[exato] (x - 2) * (x + 2)

> factor(x^2+2*x+1)[exato] (x + 1)^2

> factor(x^2-2*x+1)[exato] (x - 1)^2

> factor(x^3-1)[exato] (x - 1) * (x^2 + x + 1)

> factor(x^3+1)[exato] (x + 1) * (x^2 - x + 1)

> factor(x^3-3*x+2)[exato] (x - 1)^2 * (x + 2)

> factor(x^4-1)[exato] (x - 1) * (x + 1) * (x^2 + 1)

> factor(x^5-1)[exato] (x - 1) * (x^4 + x^3 + x^2 + x + 1)

> factor(2*x+2)[exato] 2 * (x + 1)

> factor(6*x^2+12*x)[exato] 6 * x * (x + 2)

> factor(2*x^2+4*x+2)[exato] 2 * (x + 1)^2

> factor(4*x^2-9)[exato] (2 * x - 3) * (2 * x + 3)

> factor(x^2-2*x)[exato] x * (x - 2)

> factor(x^3+3*x^2+3*x+1)[exato] (x + 1)^3

> factor(x^2-5*x+6)[exato] (x - 2) * (x - 3)
```

An already-factored input is returned unchanged:

```text
> factor((x+1)^2)[exato] (x + 1)^2

> factor(x)[exato] x

> factor(12)[exato] 12

> factor(5)[exato] 5
```

Note that integers are *not* factorised into primes: `factor(12)`
is `12`, not `2 * 2 * 3`. `factor` works on the polynomial
structure, not on the arithmetic of constants.

### 3.3.1 What `factor` does not factor

Three kinds of input come back unchanged, and none of them is a
refusal.

*Irreducible over the rationals (as this implementation sees it):*

```text
> factor(x^2+1)[exato] x^2 + 1

> factor(x^2-2)[exato] x^2 - 2

> factor(x^2+4)[exato] x^2 + 4

> factor(x^4-4)[exato] x^4 - 4
```

*Repeated-square and cube shapes do factor*, including
with symbolic (undefined) coefficients — the square-root
and cube routes see through the expanded form:

```text
> factor(x^4+2*x^2+1)[exato] (x^2 + 1)^2

> factor(x^2+2*x*y+y^2)[exato] (y + x)^2

> factor((x+y)^2)[exato] (x + y)^2

> factor(x^3-y^3)[exato] (-y + x) * (y^2 + x^2 + x * y)

> factor(x^3+y^3)[exato] (y + x) * (y^2 - y * x + x^2)
```

*Multivariate shapes in general.* Some multivariate inputs do
factor — `factor(x^2*y^2-1)` gives `(x * y + 1) * (x * y - 1)`
and `factor(x^2-y^2)` gives `(-y + x) * (y + x)` — but others
do not, and the pattern is not "all multivariate inputs fail":

```text
> factor(x^2*y^2-1)[exato] (x * y + 1) * (x * y - 1)

> factor(x^2-y^2)[exato] (-y + x) * (y + x)

> factor(x*y-3*x)[exato] x * y - 3 * x

> factor(2*x*y+4*x)[exato] 2 * (x * y + 2 * x)
```

The last example is the sharpest warning in this section: the
constant `2` is pulled out, but the common factor `x` is not,
leaving `2 * (x * y + 2 * x)` — a half-factorisation. Test the
shape you actually have; do not assume `factor` is complete
outside the univariate case. Rational coefficients, by contrast,
are handled:

```text
> factor(x^2/2+x/2)[exato] 1/2 * x * (x + 1)

> factor(3/4)[exato] 3 * 1/4
```

### 3.3.2 Partial factorisation and the residual cofactor

`factor` returns the *best factorisation it can find*, even
when the polynomial cannot be decomposed completely over
the rationals. The shape of the answer is always

```text
c * f1^m1 * ... * fn^mn * Q
```

where `c` is integer content pulled out front, the `fi`
are the irreducible factors found, and `Q` is the
**residual cofactor**: the part that was not resolved,
preserved exactly as a factor rather than dropped or
guessed. The invariant is always

```text
expand(factor(P)) == expand(P)
```

so a partial answer is never a wrong answer — it is the
same polynomial, with every factor that could be proved
written as a product and the rest carried along as `Q`.

```text
> factor(x^3+x^2+x+1)[exato] (x + 1) * (x^2 + 1)

> factor(x^3-3*x)[exato] x * (x^2 - 3)

> factor(x^5+x)[exato] x * (x^4 + 1)

> factor(6*x^2+9*x)[exato] 3 * x * (2 * x + 3)

> factor((x+y)^2-1)[exato] (y + x - 1) * (y + x + 1)
```

In the first two examples the residual cofactor is `1`:
`x^2 + 1` and `x^2 - 3` are irreducible over the
rationals, so the factorisation is complete. In
`x^5 + x` the factor `x` is proved by exact division
(`x^5 + x = x * (x^4 + 1)` with remainder `0`), but
`x^4 + 1` is left as the residual cofactor `Q` — the
program does not claim it is irreducible, only that it
did not resolve it. The same honesty applies when
nothing factors at all: the polynomial comes back
unchanged, with no error and no information lost.

```text
> factor(x^4+4)[exato] x^4 + 4

> factor(x^3+4*x^2-x-3)[exato] x^3 + 4 * x^2 - x - 3

> factor(x^2+1)[exato] x^2 + 1

> factor(cos(u+1)^3+4*cos(u+1)^2-cos(u+1)-3)[exato] cos(u + 1)^3 + 4 * cos(u + 1)^2 - cos(u + 1) - 3

> factor(cos(u+1)^3+4*cos(u+1)^2-cos(u+1)-4)[exato] (cos(u + 1) - 1) * (cos(u + 1) + 1) * (cos(u + 1) + 4)
```

`x^4 + 4` *does* factor over the rationals in a textbook
sense (Sophie Germain), but this implementation does
not find that factorisation, and it does not pretend
otherwise: unchanged output means "no factor was
found", not "proved irreducible". The two cubics
above differ only in the constant term: with `-4` the
three linear factors are found; with `-3` there is no
rational root, the search is complete, and the cubic
is irreducible over the rationals. The REPL shows
only the expression; distinguishing *irreducible* from
*unknown* and *partial* from *complete* requires the
library's `factor_details` face, which reports the
factors, the residual cofactor and a status for each
case.

### 3.3.3 `factor_complex`: factors over the Gaussian rationals

`factor` works over the rationals, so `x^2 + 1` comes
back unchanged. `factor_complex` first factors over
the rationals and then opens the remaining quadratic
and even-quartic factors in `Q(i)` — factors with
complex coefficients:

```text
> factor_complex(x^2+1)[exato] (x - I) * (x + I)

> factor_complex(x^4+1)[exato] (x^2 + I) * (x^2 - I)

> factor_complex(cos(u+1)^2+1)[exato] (cos(u + 1) - I) * (cos(u + 1) + I)

> factor_complex(x^2-3)[exato] x^2 - 3
```

`x^2 - 3` has no root in `Q(i)` (its discriminant
`-12` is not a square up to sign), so it stays
intact. A cubic irreducible over the rationals also
stays irreducible over `Q(i)` — a root in `Q(i)`
would have a minimal polynomial of degree at most
two over `Q`. The invariant is the same as for
`factor`: `expand(factor_complex(P)) == expand(P)`.

**Under the hood (C++ API).** `factor` (over Q) and
`factor_complex` (over Q(i)) are dispatched by one library entry,
`factor_call(expression, FactorDomain::Rational | FactorDomain::Complex)`,
so a caller choosing a domain never re-implements the branch.

**No refusal for non-polynomial input.** `factor` does not
raise `<outside_polynomial_domain>` (or any other `<...>`
tag) for non-polynomial input. It returns the normalised
input instead — for `1/0` and `x/0` that is the `0^(-1)`
pass-through of Section 3.1.1, for a quotient it is the
quotient written with a negative power, for a trigonometric
input it is the input reordered:

```text
> factor(1/0)[exato] 0^(-1)

> factor(x/0)[exato] x * 0^(-1)

> factor(0/0)[exato] 0 * 0^(-1)

> factor(1/x+1)[exato] x^(-1) + 1

> factor((x^2-1)/(x-1))[exato] (x^2 - 1) * (x - 1)^(-1)

> factor(1/(x^2-1))[exato] ((x - 1) * (x + 1))^(-1)

> factor(sin(x))[exato] sin(x)

> factor(x^(1/2))[exato] x^(1/2)

> factor(sin(x)^2+cos(x)^2)[exato] cos(x)^2 + sin(x)^2
```

So `factor` never *simplifies* a fraction — cancelling is
`cancel`'s job (Section 3.6) — but it does not reject one
either. The exception is a fraction written as a single
negative power, `1/(x^2 - 1)`, whose denominator is
factored in place. Arity and empty calls are parser
errors (Section 3.1).

**Negative leading coefficients and complex coefficients.**
A negative leading coefficient is pulled out front, including
for a term that does not factor further; complex-coefficient
and other irreducible cases are returned unchanged:

```text
> factor(-x^2+1)[exato] -(x - 1) * (x + 1)

> factor(-2*x-2)[exato] -2 * (x + 1)

> factor(-x^2-1)[exato] -(x^2 + 1)

> factor(-2*x^2-2)[exato] -2 * (x^2 + 1)

> factor(I*x^2+1)[exato] I * x^2 + 1

> factor(x^4+4)[exato] x^4 + 4

> factor(x^6+1)[exato] x^6 + 1
```

**Interactions.** `factor` is the inverse of `expand` for
univariate polynomials with rational roots (Section 3.2).
`factor` does *not* simplify fractions — `factor((x^2-1)/(x-1))`
returns `(x^2 - 1) * (x - 1)^(-1)`; cancelling belongs to
`cancel` (Section 3.6). And `simplify` sometimes factors and
sometimes expands (Section 3.4), so `factor` is the only one
of the three whose output form you can predict from its name
alone.

## 3.4 `simplify`: local folding, not a strategy

**Input.** Exactly one argument.

**Output.** This is the function whose behaviour is hardest to
summarise honestly, because it is not one algorithm with one
goal. What can be said from the captured outputs is that
`simplify` performs a bundle of *local* rewrites — numeric
folding, combining of like terms in some patterns, merging
powers, the Pythagorean identity, a few constant folds — and
leaves everything else alone. It does not expand, does not
factor in general, and does not cancel fractions:

```text
> simplify((x+1)^2-x^2-2*x)[exato] 1

> simplify(6/4)[exato] 3/2

> simplify((x-1)*(x+1))[exato] x^2 - 1

> simplify((x+1)*(x+1))[exato] (x + 1) * (x + 1)

> simplify(x^2+2*x+1)[exato] (x + 1)^2

> simplify(x^2-2*x+1)[exato] (x - 1)^2

> simplify(x^3+3*x^2+3*x+1)[exato] (x + 1)^3

> simplify((x+1)^3)[exato] (x + 1)^3

> simplify(x^2-1)[exato] x^2 - 1

> simplify(2*x+2*x)[exato] 4 * x

> simplify(x^2*x^3)[exato] x^5

> simplify(x^2/x)[exato] x

> simplify(x/x)[exato] 1

> simplify(sin(x)^2+cos(x)^2)[exato] 1

> simplify(exp(x)*exp(y))[exato] exp(x + y)

> simplify((2*x)/(4*x))[exato] 1/2

> simplify(cos(pi))[exato] -1

> simplify(I*I)[exato] -1

> simplify(log(-1))[exato] I * pi
```

The same examples show what it refuses to do:

```text
> simplify(x+x)[exato] x + x

> simplify(x+x+x)[exato] 3 * x

> simplify((x^2-1)/(x-1))[exato] (x^2 - 1) * (x - 1)^(-1)

> simplify((x+1)^2/(x+1))[exato] (x + 1)^2 * (x + 1)^(-1)

> simplify(sin(x+y))[exato] sin(x + y)

> simplify(log(x)+log(y))[exato] log(x) + log(y)

> simplify(x*x)[exato] x * x

> simplify(x^2+2*x*y+y^2)[exato] (y + x)^2

> simplify(sin(x)^2)[exato] sin(x)^2
```

Read those carefully. Only bare-symbol duplicates are left
alone: `x + x` and `y + y` stay as written, while `x + x + x`
becomes `3 * x`. Two summands of any other shape *do* combine:
`simplify(2*x+2*x)` is `4 * x`, `simplify(x^2+x^2)` is
`2 * x^2`, and `simplify(sin(x)+sin(x))` is `2 * sin(x)`.
So the exception is bare-symbol duplication, not "two
summands". `(x^2-1)/(x-1)` is *not* cancelled
(`cancel` does that); it is merely rewritten as a product with a
negative power. `sin(x)^2+cos(x)^2` collapses to `1`, but
`sin(x)^2` alone is untouched. Perfect squares are re-factored, univariate and
two-variable alike (`x^2+2*x+1` and `x^2+2*x*y+y^2`).
`simplify` is therefore best understood
as a set of opportunistic folds, not as "the shortest form".

One display effect is *not* `simplify`'s doing:

```text
> 3/2+1/3[exato] 11/6

> simplify(3/2+1/3)[exato] 11/6
```

The bare line prints `11/6` too — the same reduced fraction.
That is the display described in Chapter 2, not a numeric
approximation introduced by `simplify`.

**Refusals.** In these probes `simplify` refused nothing except
arity/syntax errors. It passes `1/0` through as `0^(-1)`,
`0/0` as `0 * 0^(-1)`, and `exp(infinity)` as `+infinity` —
it rewrites rather than refuses. Use that as a warning, not a
feature: a `[exato]` answer from `simplify` can still contain a
`0^(-1)`.

**Interactions.** Because `simplify` can move in both
directions —

```text
> simplify(expand((x+1)^2))[exato] (x + 1)^2

> simplify(factor(x^2-1))[exato] x^2 - 1
```

— it is the least predictable of the three. `expand` and
`factor` have stable output forms (distributed sum; product).
`simplify`'s output form depends on which local fold happens
to fire on the shape you gave it. When you need a specific
form, use the function named for that form, and use `simplify`
only as a finishing fold whose result you inspect.

## 3.5 Choosing between `expand`, `factor`, and `simplify`

| Goal | Use | Why (from the captures) |
|---|---|---|
| Sum of monomials | `expand` | `expand((x+1)^3)` → `x^3 + 3 * x^2 + 3 * x + 1` |
| Product of factors | `factor` | `factor(x^2-1)` → `(x - 1) * (x + 1)` |
| Cancel a common factor in a fraction | `cancel` | `cancel((x^2-1)/(x-1))` → `x + 1` |
| One-off local clean-up, form not critical | `simplify` | `simplify((x+1)^2-x^2-2*x)` → `1` |

The three functions agree on `2+3` (all give `5`) and disagree
on everything structural:

```text
> expand((x+1)^2)[exato] x^2 + 2 * x + 1

> factor((x+1)^2)[exato] (x + 1)^2

> simplify((x+1)^2)[exato] (x + 1)^2

> expand(x^2-1)[exato] x^2 - 1

> factor(x^2-1)[exato] (x - 1) * (x + 1)

> simplify(x^2-1)[exato] x^2 - 1

> expand((x^2-1)/(x-1))[exato] (x - 1)^(-1) * x^2 - (x - 1)^(-1)

> factor((x^2-1)/(x-1))[exato] (x^2 - 1) * (x - 1)^(-1)

> simplify((x^2-1)/(x-1))[exato] (x^2 - 1) * (x - 1)^(-1)
```

The last row is the lesson of the chapter so far: three
functions, three outcomes — and no refusal. `expand`
distributes the numerator and keeps the negative power,
`factor` and `simplify` both merely normalise the division to
`(x^2 - 1) * (x - 1)^(-1)` (neither cancels it). The function
you want is determined by the form you want, not by "simpler".

## 3.6 `cancel`: reduce a rational expression

**Input.** Exactly one argument, a rational expression (a ratio
of polynomials, or anything that rationalises to one).

**Output.** The fraction with common polynomial factors
cancelled, and numeric factors reduced:

```text
> cancel((x^2-1)/(x-1))[exato] x + 1

> cancel((x^2+2*x+1)/(x+1))[exato] x + 1

> cancel((x^2-5*x+6)/(x-2))[exato] x - 3

> cancel((x^3-1)/(x-1))[exato] x^2 + x + 1

> cancel((x^3-x)/(x-1))[exato] x^2 + x

> cancel((2*x+2)/(x+1))[exato] 2

> cancel((2*x)/(4*x))[exato] 1/2

> cancel((x^2-4)/(2*x+4))[exato] (x - 2) * 1/2

> cancel(x^2/x)[exato] x

> cancel(x/x)[exato] 1

> cancel((x*y)/(y))[exato] x

> cancel((pi/e)*(e/pi))[exato] 1

> cancel((x+1)/(x+1))[exato] 1

> cancel(1/x)[exato] x^(-1)

> cancel(x^2-1)[exato] x^2 - 1
```

A polynomial input is returned unchanged: `cancel` does not
factor. A trigonometric identity is not used:

```text
> cancel(sin(x)^2+cos(x)^2)[exato] cos(x)^2 + sin(x)^2
```

Non-polynomial numerators are passed through in power form,
and a pure power in the denominator is reduced by exponent
arithmetic rather than by a fraction:

```text
> cancel(sin(x)/x)[exato] sin(x) * x^(-1)

> cancel(x/x^2)[exato] x^(-1)
```

Constants reveal a display quirk that `numerator`/`denominator`
(Section 3.11) do not share:

```text
> cancel(6/4)[exato] 3 * 1/2

> cancel(3/4)[exato] 3 * 1/4

> cancel((x^2-1)/2)[exato] (x^2 - 1) * 1/2
```

`cancel(6/4)` *does* remove the common factor 2 from 6 and 4;
it just prints the reduced fraction as a product `3 * 1/2`
rather than as `3/2`. If you need the numerator and denominator
as separate values, ask for them separately.

**Refusals.** Anything with a zero denominator, and anything
that cannot be rationalised:

```text
> cancel(1/0)recusado: entrada invalida para esta operacao <not_rationalizable>

> cancel(x/0)recusado: entrada invalida para esta operacao <not_rationalizable>

> cancel(0/0)recusado: entrada invalida para esta operacao <not_rationalizable>
```

Arity and empty calls are parser errors (Section 3.1).

**Interactions.** `cancel` is the rational analogue of
`factor`: it removes exactly the factor that `gcd` would report
(Section 3.10). `cancel` and `apart` agree on already-cancellable
inputs — `apart((x^2-1)/(x-1))` also gives `x + 1` — but
`apart` goes further on a non-cancellable fraction. `cancel`
does *not* put sums over a common denominator; that is
`together` (next section), and `together` does *not* cancel.
The pair is used in the order `together` then `apart`, or
`together` then `cancel`, depending on whether you want partial
fractions or a single reduced fraction.

## 3.7 `together`: one fraction, no cancellation

**Input.** Exactly one argument. There is no variable argument:
`together(expr, x)` is an arity error.

**Output.** A single fraction (or a single product with a
negative power), obtained by combining the terms over a common
denominator. It does not cancel:

```text
> together(1/x+1/y)[exato] (y + x) * (x * y)^(-1)

> together(1/(x+1)+1/(x-1))[exato] 2 * x / (x^2 - 1)

> together((x+1)/(x-1)+(x-1)/(x+1))[exato] (2 * x^2 + 2) / (x^2 - 1)

> together((x+1)/2+(x-1)/2)[exato] x

> together(1/(x*y)+1/(x*z))[exato] (x * z + x * y) * (x^2 * y * z)^(-1)

> together(1/(x+1)+1/(x+2))[exato] (2 * x + 3) / (x^2 + 3 * x + 2)

> together(1/x+1)[exato] (x + 1) * x^(-1)

> together(1/x)[exato] x^(-1)

> together(1/(x+1))[exato] (x + 1)^(-1)

> together((x^2-1)/(x-1))[exato] (x^2 - 1) * (x - 1)^(-1)

> together(1/x-1/x)[exato] 0
```

Two behaviours deserve emphasis. First, `together` *does*
combine terms whose denominators are mere constants, when the
terms are in the same variable:

```text
> together(x/2+x/3)[exato] 5/6 * x

> together(2*x/3+4*x/3)[exato] 2 * x

> together(1/2+1/3)[exato] 5/6
```

What it does not combine is terms in *different* variables
with constant denominators:

```text
> together(x/2+y/3)[exato] 1/3 * y + 1/2 * x

> together((x^2-1)/2+(x-1)/2)[exato] 1/2 * x^2 + 1/2 * x - 1

> together(2/x+3/x)[exato] 5 * x * x^(-2)
```

The last line is again a display quirk: `2/x + 3/x` becomes
`5 * x * x^(-2)`, not `5/x` or `5 * x^(-1)`. And second, the
output sometimes uses `A / B` and sometimes `A * B^(-1)` — for
squared denominators and function numerators it is the
`A * B^(-1)` form, not a single fraction:

```text
> together(1/x^2+1/x)[exato] (x^2 + x) * x^(-3)

> together(sin(x)/x+1/x)[exato] (sin(x) * x + x) * x^(-2)

> together(1/(x^2-1))[exato] 1 / (x^2 - 1)

> together(1/(x^2+1))[exato] 1 / (x^2 + 1)

> together(2/(x^2-1))[exato] 2 / (x^2 - 1)

> together(x/(x^2-1))[exato] x / (x^2 - 1)
```

Compare `together(1/(x+1))`, which stays in power form
`(x + 1)^(-1)`. The unit numerator in `1 / (x^2 - 1)` is printed
explicitly, as described in Section 3.2 (`expand`, `cancel`,
`factor`, and `together` all print it this way):
`numerator(1/(x^2-1))` also returns `1` (Section 3.11).

**Refusals.** Zero denominators and non-rationalisable
inputs, with the same tag as `cancel`:

```text
> together(1/0)recusado: entrada invalida para esta operacao <not_rationalizable>

> together(x/0)recusado: entrada invalida para esta operacao <not_rationalizable>

> together(0/0)recusado: entrada invalida para esta operacao <not_rationalizable>
```

**Interactions.** `together` is the preparatory step for
`apart`: the one-argument `apart(1/(x+1)+1/(x-1))` passes
through unsplit, the two-argument `apart(..., x)` refuses
with `<denominator_base_not_matched>`, but
`apart(together(1/(x+1)+1/(x-1)))` succeeds (Section 3.8).
`together` is the opposite of `cancel` on the one point that
matters most: `together((x^2-1)/(x-1))` keeps both factors,
`cancel((x^2-1)/(x-1))` removes them. Do not chain them in
the wrong order expecting either result.

## 3.8 `apart`: partial fractions

**Input.** One argument, or two arguments: `apart(expr)` or
`apart(expr, variable)`. The two-argument form is the one to
use whenever the expression mentions more than one symbol, or
when you want to be explicit. The two-argument form is not an
arity error — unlike the other one-argument functions, `apart`
accepts it by design.

**Output.** A polynomial part (if the numerator degree is at
least the denominator degree) plus a sum of *simple* terms,
each a constant times a distinct linear factor raised to `-1`:

```text
> apart((3*x+5)/(x^2-x-2))[exato] 11/3 * (x - 2)^(-1) - 2/3 * (x + 1)^(-1)

> apart(1/(x^2-1))[exato] 1/2 * (x - 1)^(-1) - 1/2 * (x + 1)^(-1)

> apart(1/(x*(x+1)))[exato] x^(-1) - (x + 1)^(-1)

> apart(1/(x^2-x))[exato] -x^(-1) + (x - 1)^(-1)

> apart((2*x+1)/(x^2-3*x+2))[exato] -3 * (x - 1)^(-1) + 5 * (x - 2)^(-1)

> apart((x^2+1)/(x^2-1))[exato] 1 + (x - 1)^(-1) - (x + 1)^(-1)

> apart((x^2+1)/(x-1))[exato] x + 1 + 2 * (x - 1)^(-1)

> apart((x^3)/(x-1))[exato] x^2 + x + 1 + (x - 1)^(-1)

> apart((3*x+5)/(x^2-x-2),x)[exato] 11/3 * (x - 2)^(-1) - 2/3 * (x + 1)^(-1)

> apart(1/(x^2-1),x)[exato] 1/2 * (x - 1)^(-1) - 1/2 * (x + 1)^(-1)

> apart(1/x)[exato] x^(-1)

> apart(1/(x+1))[exato] (x + 1)^(-1)

> apart(3/(2*x+2))[exato] 3 * (2 * x + 2)^(-1)

> apart((x^2-1)/(x-1))[exato] x + 1
```

The last examples show the edges of the definition. A
denominator that is already linear is not split further:
`apart(3/(2*x+2))` leaves `2 * x + 2` as a single base rather
than extracting the factor 2. An input that `cancel` would
reduce is reduced first: `apart((x^2-1)/(x-1))` gives `x + 1`.

**Refusals and the one-argument fallback.** The
one-argument form is lenient: when it cannot split the
input it returns the normalised input instead of refusing.
Every example below passes through; the only one-argument
refusal observed is `<not_rationalizable>` (for `1/0`):

```text
> apart(5)[exato] 5

> apart(1/(x*y))[exato] (x * y)^(-1)

> apart((x+y)/(x*y))[exato] (x + y) * (x * y)^(-1)

> apart(x)[exato] x

> apart(1/(x^2+2*x+1))[exato] (x^2 + 2 * x + 1)^(-1)

> apart(1/(x^2+1))[exato] (x^2 + 1)^(-1)

> apart(1/(x^3-1))[exato] (x^3 - 1)^(-1)

> apart(1/(x^4-1))[exato] (x^4 - 1)^(-1)

> apart(1/(2*x))[exato] (2 * x)^(-1)

> apart(1/((x-1)^2))[exato] (x - 1)^(-2)

> apart(1/(x+1)+1/(x-1))[exato] (x + 1)^(-1) + (x - 1)^(-1)

> apart(sin(x)/x)[exato] sin(x) * x^(-1)

> apart(1/0)recusado: entrada invalida para esta operacao <not_rationalizable>
```

The refusals live in the two-argument form `apart(expr,
variable)`, which has the richest refusal vocabulary in this
chapter. Each tag corresponds to a different way the input
can fail to be a univariate rational function with simple
distinct linear poles:

```text
> apart(5,x)recusado: entrada invalida para esta operacao <variable_absent_from_denominator>

> apart((3*x+5)/(x^2-x-2),y)recusado: entrada invalida para esta operacao <variable_absent_from_denominator>

> apart(1/(x+1),y)recusado: entrada invalida para esta operacao <variable_absent_from_denominator>

> apart(1/(x*y),x)recusado: entrada invalida para esta operacao <pole_shape_unsupported>

> apart(1/(x^2+2*x+1),x)recusado: entrada invalida para esta operacao <pole_shape_unsupported>

> apart(1/(x^2+1),x)recusado: entrada invalida para esta operacao <pole_shape_unsupported>

> apart(1/(x^3-1),x)recusado: entrada invalida para esta operacao <pole_shape_unsupported>

> apart(1/(x^4-1),x)recusado: entrada invalida para esta operacao <pole_shape_unsupported>

> apart(1/(2*x),x)recusado: entrada invalida para esta operacao <pole_shape_unsupported>

> apart(1/((x-1)^2),x)recusado: entrada invalida para esta operacao <denominator_base_not_matched>

> apart(1/(x+1)+1/(x-1),x)recusado: entrada invalida para esta operacao <denominator_base_not_matched>

> apart(sin(x)/x,x)recusado: entrada invalida para esta operacao <numerator_not_univariate>

> apart((x+y)/(x*y),x)recusado: entrada invalida para esta operacao <numerator_not_univariate>

> apart((1/x+1/y),x)recusado: entrada invalida para esta operacao <numerator_not_univariate>
```

In words: `<variable_absent_from_denominator>` means the
named variable does not occur in a denominator (including
the constant case `apart(5,x)`); `<pole_shape_unsupported>`
means the denominator has a repeated root, an irreducible
quadratic, a higher-degree factor, a scaled linear factor
such as `2 * x`, or a second variable in the denominator —
the scaled-linear case is surprising, and worth testing
before you rely on it; `<denominator_base_not_matched>`
means the denominator is a repeated power or the input is a
sum of fractions rather than one fraction (run `together`
first); `<numerator_not_univariate>` means the numerator
contains a function or a second variable. No probe produced
`<no_unique_symbol>`: the one-argument form does not refuse
for that reason, it passes through. A third argument is an
arity error:

```text
> apart((3*x+5)/(x^2-x-2),x,2)erro[aridade] coluna 6: wrong number of arguments for this command
```

**Interactions.** `apart` is `cancel` followed by splitting,
but only for simple poles. `apart(together(1/(x+1)+1/(x-1)))`
gives `(x - 1)^(-1) + (x + 1)^(-1)`, where the direct
two-argument call refuses and the one-argument call passes
through unsplit. Conversely, `together(apart(1/(x^2-1)))`
gives `1 / (x^2 - 1)`, with the unit numerator printed
explicitly as in Sections 3.2 and 3.7. And the one-argument `apart(1/(x*y))` passes
through as `(x * y)^(-1)`, while the two-argument form
refuses with `<pole_shape_unsupported>`: `together` is
multi-variable, `apart` is not.

## 3.9 `texp` and `treduce`: trigonometric expansion and reduction

These two are a matched pair, both taking exactly one
argument. `texp` expands a trigonometric function of a sum
into a combination of functions of the separate parts;
`treduce` rewrites powers of sine and cosine into double-angle
form, and collapses Pythagorean combinations. They are not
interchangeable, and neither one is `expand` or `simplify`.

### 3.9.1 `texp`

**Output.** Addition and subtraction formulas, applied
recursively, with integer multiples treated as repeated
addition:

```text
> texp(sin(x+y))[exato] sin(x) * cos(y) + cos(x) * sin(y)

> texp(cos(x+y))[exato] cos(x) * cos(y) - sin(x) * sin(y)

> texp(sin(2*x))[exato] sin(x) * cos(x) + cos(x) * sin(x)

> texp(cos(2*x))[exato] cos(x) * cos(x) - sin(x) * sin(x)

> texp(sin(x-y))[exato] sin(x) * cos(-y) + cos(x) * sin(-y)

> texp(sin(x+y+z))[exato] (sin(x) * cos(y) + cos(x) * sin(y)) * cos(z) + (cos(x) * cos(y) - sin(x) * sin(y)) * sin(z)

> texp(tan(x+y))[exato] (tan(x) + tan(y)) * (1 - tan(x) * tan(y))^(-1)

> texp(sin(x+1))[exato] sin(x) * cos(1) + cos(x) * sin(1)
```

The same addition formulas apply to the hyperbolic functions
and to `sec`, and integer multiples such as `3*x` are
repeated addition (the `sin(3*x)` output below was
re-captured verbatim — every term is in `x`):

```text
> texp(sinh(x+y))[exato] sinh(x) * cosh(y) + cosh(x) * sinh(y)

> texp(cosh(x+y))[exato] cosh(x) * cosh(y) + sinh(x) * sinh(y)

> texp(sec(x+y))[exato] (cos(x) * cos(y) - sin(x) * sin(y))^(-1)

> texp(tanh(x+y))[exato] (tanh(x) + tanh(y)) * (1 + tanh(x) * tanh(y))^(-1)

> texp(coth(x+y))[exato] (cosh(x) * cosh(y) + sinh(x) * sinh(y)) * (sinh(x) * cosh(y) + cosh(x) * sinh(y))^(-1)

> texp(sin(3*x))[exato] (sin(x) * cos(x) + cos(x) * sin(x)) * cos(x) + (cos(x) * cos(x) - sin(x) * sin(x)) * sin(x)

> texp(cos(3*x))[exato] (cos(x) * cos(x) - sin(x) * sin(x)) * cos(x) - (sin(x) * cos(x) + cos(x) * sin(x)) * sin(x)
```

Note what the expansion does *not* clean up. `texp(sin(2*x))`
does not become `2 * sin(x) * cos(x)`; the two identical
products are printed separately. `texp(sin(x-y))` keeps
`cos(-y)` and `sin(-y)` rather than rewriting the sign. And
`texp` is confined to trigonometric and hyperbolic functions:

```text
> texp(sin(x))[exato] sin(x)

> texp(exp(x+y))[exato] exp(x + y)

> texp(log(x+y))[exato] log(x + y)

> texp(x+y)[exato] x + y

> texp(5)[exato] 5
```

**Refusals.** None besides arity/syntax. `texp(1/0)` passes
through as `0^(-1)` (Section 3.1.1).

**Interactions.** `expand(sin(x+y))` leaves `sin(x + y)`
unchanged; `texp` expands it. `expand(texp(sin(x+y)))`
reorders the two products but does not combine them.
`treduce(texp(sin(x+y)))` leaves the expansion untouched —
`treduce` acts on squares, not on products of distinct
functions.

### 3.9.2 `treduce`

**Output.** Powers of `sin` and `cos` rewritten through the
double-angle identities, and `sin^2 + cos^2` collapsed:

```text
> treduce(sin(x)^2+cos(x)^2)[exato] 1

> treduce(sin(x)^2)[exato] 1/2 * (1 - cos(2 * x))

> treduce(cos(x)^2)[exato] 1/2 * (1 + cos(2 * x))

> treduce(1+sin(x)^2)[exato] -1/2 * cos(2 * x) + 3/2

> treduce(sin(x)^4)[exato] (1/2 * (1 - cos(2 * x)))^2

> treduce(sin(2*x)^2+cos(2*x)^2)[exato] 1

> treduce(sin(x)^2+cos(x)^2+1)[exato] 2

> treduce(sin(x)^2+cos(x)^2+x)[exato] x + 1
```

The rewrite is *local to each square*, and integer
coefficients *are* folded into the `1/2`: `treduce(2*sin(x)^2)`
gives `1 - cos(2 * x)`, `treduce(2*cos(x)^2)` gives
`cos(2 * x) + 1`, and `treduce(3*sin(x)^2)` gives
`3/2 * (1 - cos(2 * x))`. The only unfolded case probed was
a `1/2` coefficient, which stays as `1/2 * (1 - cos(2 * x))/2`:

```text
> treduce(2*sin(x)^2)[exato] 1 - cos(2 * x)

> treduce(2*cos(x)^2)[exato] cos(2 * x) + 1

> treduce(3*sin(x)^2)[exato] 3/2 * (1 - cos(2 * x))

> treduce(1/2*sin(x)^2)[exato] 1/2 * (1 - cos(2 * x))/2
```

Scaled arguments are doubled in place, odd powers are left
untouched, sums in different variables are reduced
independently, and `csc`/`sec` normalise to powers of
`sin`/`cos`:

```text
> treduce(sin(2*x)^2)[exato] 1/2 * (1 - cos(2 * 2 * x))

> treduce(sin(3*x)^2)[exato] 1/2 * (1 - cos(2 * 3 * x))

> treduce(sin(x)^3)[exato] sin(x)^3

> treduce(cos(x)^3)[exato] cos(x)^3

> treduce(sin(x)^2+sin(y)^2)[exato] -1/2 * cos(2 * y) - 1/2 * cos(2 * x) + 1

> treduce(csc(x))[exato] sin(x)^(-1)
```

Higher powers are squared *after* the first rewrite, not
expanded further: `sin(x)^4` becomes `(1/2 * (1 - cos(2 * x)))^2`.
And
`treduce` does not touch products of distinct functions or
the tangent identity:

```text
> treduce(sin(x)*cos(x))[exato] sin(x) * cos(x)

> treduce(tan(x)^2+1)[exato] tan(x)^2 + 1

> treduce(sin(2*x))[exato] sin(2 * x)

> treduce(sin(x)+cos(x))[exato] sin(x) + cos(x)

> treduce(sec(x))[exato] cos(x)^(-1)

> treduce(csc(x))[exato] sin(x)^(-1)

> treduce(exp(x))[exato] exp(x)

> treduce(5)[exato] 5
```

**Refusals.** None besides arity/syntax. `treduce(1/0)` passes
through as `0^(-1)`.

**Interactions.** `simplify(sin(x)^2+cos(x)^2)` also gives
`1`, so for that one expression three routes agree. They
diverge on `sin(x)^2` alone: `simplify` leaves `sin(x)^2`,
`texp` leaves it, and only `treduce` rewrites it. If your
goal is a double-angle form, `treduce` is the only choice;
if your goal is a sum formula, `texp` is.

## 3.10 `gcd`: greatest common divisor, with a twist

**Input.** Two or more arguments. `gcd` is variadic: only a
single argument refuses with `<gcd_arity>`; `gcd()` is the
parser-level "needs at least one argument" error
(Section 3.1):

```text
> gcd(12)recusado: entrada invalida para esta operacao <gcd_arity>

> gcd(8,12,16)[exato] 4

> gcd(12,18,30)[exato] 6

> gcd(2*x,4*x,6*x)[exato] x
```

The variadic form takes the gcd of all the arguments, in
the same sense as the two-argument form below.

**Output.** For integers, the ordinary greatest common
divisor, independent of order and sign, with `gcd(0,0) = 0`:

```text
> gcd(12,18)[exato] 6

> gcd(18,12)[exato] 6

> gcd(7,13)[exato] 1

> gcd(17,5)[exato] 1

> gcd(-12,18)[exato] 6

> gcd(0,5)[exato] 5

> gcd(5,0)[exato] 5

> gcd(0,0)[exato] 0

> gcd(100,10)[exato] 10
```

For polynomials, the greatest common polynomial factor —
but with integer coefficients discarded, so the result is
monic in the sense that no constant factor survives:

```text
> gcd(x^2-1,x-1)[exato] x - 1

> gcd(x^2-1,x^2-1)[exato] x^2 - 1

> gcd(x^3-1,x-1)[exato] x - 1

> gcd(x^2-2*x+1,x-1)[exato] x - 1

> gcd(2*x,4*x^2)[exato] x

> gcd(6*x,4*x)[exato] x

> gcd(3*x^2, x^2)[exato] x^2

> gcd(x^2-y^2,x-y)[exato] y - x
```

`gcd(2*x,4*x^2)` is `x`, not `2*x`; `gcd(6*x,4*x)` is `x`,
not `2*x`. The numeric gcd of the leading coefficients is
dropped. (Contrast the integer case, where the numeric gcd
*is* the answer.) The sign in `gcd(x^2-y^2,x-y)` — `y - x`
rather than `x - y` — is the internal order again; use `eq`
if the sign matters to you.

**Constants, zero, and rational coefficients.** Identical
constants are their own gcd, zero against a polynomial gives
the polynomial, and a rational polynomial coefficient is
discarded just as an integer coefficient is. Decimal inputs
refuse with `<gcd_absent>`, like the other absent cases
below:

```text
> gcd(pi,pi)[exato] pi

> gcd(e,e)[exato] e

> gcd(0,x^2-1)[exato] x^2 - 1

> gcd(1/2*x,x)[exato] x

> gcd(12.5,5)recusado: entrada invalida para esta operacao <gcd_absent>
```

**Refusals — the twist.** When the two polynomials have no
common factor, `gcd` does *not* return `1`. It refuses:

```text
> gcd(x^2-1,x^2+1)recusado: entrada invalida para esta operacao <gcd_absent>

> gcd(x^2+1,x+1)recusado: entrada invalida para esta operacao <gcd_absent>

> gcd(x+1,x+2)recusado: entrada invalida para esta operacao <gcd_absent>

> gcd(x^2-1,1)recusado: entrada invalida para esta operacao <gcd_absent>

> gcd(1,x)recusado: entrada invalida para esta operacao <gcd_absent>

> gcd(12,x)recusado: entrada invalida para esta operacao <gcd_absent>

> gcd(x,y)recusado: entrada invalida para esta operacao <gcd_absent>

> gcd(x^2-1,y^2-1)recusado: entrada invalida para esta operacao <gcd_absent>

> gcd(pi,2)recusado: entrada invalida para esta operacao <gcd_absent>

> gcd(6/4,10/8)recusado: entrada invalida para esta operacao <gcd_absent>

> gcd(1/0,5)recusado: entrada invalida para esta operacao <gcd_absent>
```

This is an asymmetry you must not paper over: `gcd(7,13)`
returns `1` (two coprime integers have gcd 1), but
`gcd(x^2-1,x^2+1)` refuses instead of returning the
polynomial `1`. A `<gcd_absent>` refusal therefore means
"no non-trivial common factor", not "the call was ill-formed".
Rational inputs (`6/4`, `10/8`) and mixed inputs (`12,x`) are
also `<gcd_absent>`, not arity errors.

**Interactions.** `gcd` tells you what `cancel` will remove:
`gcd(x^2-1,x-1) = x - 1` is exactly the factor cancelled by
`cancel((x^2-1)/(x-1))`. If `gcd` refuses with
`<gcd_absent>`, `cancel` on the corresponding fraction will
leave it (in power form) unchanged.

## 3.11 `numerator` and `denominator`: split after cancelling

**Input.** Exactly one argument each. Two arguments refuse
with `<numerator_arity>` / `<denominator_arity>` respectively
(not the parser-level arity error).

**Output.** The numerator and denominator of the rational
function *after* common factors have been cancelled — the
same cancellation as `cancel`, but split into two values
instead of one fraction:

```text
> numerator((x^2-1)/(x-1))[exato] x + 1

> denominator((x^2-1)/(x-1))[exato] 1

> numerator(6/4)[exato] 3

> denominator(6/4)[exato] 2

> numerator(3)[exato] 3

> denominator(3)[exato] 1

> numerator(-5/2)[exato] -5

> denominator(-5/2)[exato] 2

> numerator(1/x)[exato] 1

> denominator(1/x)[exato] x

> numerator((2*x)/(4*x))[exato] 1

> numerator((2*x+2)/4)[exato] x + 1

> denominator((2*x+2)/4)[exato] 2

> numerator(1.5)[exato] 3

> denominator(1.5)[exato] 2

> numerator(x+1)[exato] x + 1

> denominator(x+1)[exato] 1

> numerator(0)[exato] 0

> denominator(0)[exato] 1
```

The coefficient reduction in `numerator((2*x+2)/4)` →
`x + 1` over `2` is the same phenomenon as `cancel`'s
`3 * 1/2`, but here the two parts are returned separately.
A whole *polynomial* (or constant) expression has denominator
`1` and numerator itself. The decimal literal `1.5` is the
exact rational `3/2` (Chapter 2), hence numerator `3` and
denominator `2`:

```text
> numerator(sin(x))recusado: entrada invalida para esta operacao <fraction_part_absent>

> numerator(exp(x))recusado: entrada invalida para esta operacao <fraction_part_absent>

> denominator(sin(x))recusado: entrada invalida para esta operacao <fraction_part_absent>

> numerator(pi)[exato] pi
```

In other words, the whole expression must be a polynomial
(or a constant such as `pi`); a function call such as
`sin(x)` or `exp(x)` is `<fraction_part_absent>`, not its
own numerator.

**Refusals.** Both functions refuse, with the same tag, when
there is no rational numerator/denominator to extract:

```text
> numerator(1/0)recusado: entrada invalida para esta operacao <fraction_part_absent>

> denominator(1/0)recusado: entrada invalida para esta operacao <fraction_part_absent>

> numerator(x/0)recusado: entrada invalida para esta operacao <fraction_part_absent>

> denominator(x/0)recusado: entrada invalida para esta operacao <fraction_part_absent>

> numerator(0/0)recusado: entrada invalida para esta operacao <fraction_part_absent>

> numerator(sin(x)/x)recusado: entrada invalida para esta operacao <fraction_part_absent>

> denominator(sin(x)/x)recusado: entrada invalida para esta operacao <fraction_part_absent>
```

`sin(x)/x` is a perfectly good fraction, but its numerator is
not a polynomial, so it is `<fraction_part_absent>` rather
than `sin(x)`. Contrast `cancel(6/4)`, which prints
`3 * 1/2`: `numerator`/`denominator` are the way to get the
two parts as separate, single values.

**Interactions.** `numerator(together(1/x+1))` gives `x + 1`
and `denominator(together(1/x+1))` gives `x` — the split of
`together`'s single fraction. And `numerator(1/(x^2-1))`
gives `1`, matching the unit numerator that `together`
prints explicitly (Section 3.7).

## 3.12 `degree`: the net exponent of one variable

**Input.** Exactly two arguments: an expression and a
symbol. One or three arguments refuse with `<degree_arity>`;
a non-symbol second argument refuses with
`<degree_variable_not_symbol>`:

```text
> degree(x^2+1)recusado: entrada invalida para esta operacao <degree_arity>

> degree(x^2+1,x,y)recusado: entrada invalida para esta operacao <degree_arity>

> degree(x^2+1,5)recusado: entrada invalida para esta operacao <degree_variable_not_symbol>
```

**Output.** The *net* integer exponent of the named
variable — the highest minus the lowest exponent that
occurs — after expansion if needed. Negative exponents
and quotients are allowed, so `degree` is not confined to
polynomials: `degree(1/x,x)` is `-1`, not a refusal. A
variable that does not occur gives degree `0`, as does a
constant:

```text
> degree(x^3+1,x)[exato] 3

> degree(2*x^2+1,x)[exato] 2

> degree(x^2+1,x)[exato] 2

> degree((x+1)^2,x)[exato] 2

> degree(x^3*y^2,x)[exato] 3

> degree(x^3*y^2,y)[exato] 2

> degree(x^2+1,y)[exato] 0

> degree(y^2,x)[exato] 0

> degree(x^3*y^2,z)[exato] 0

> degree(5,x)[exato] 0

> degree(2*x+3,x)[exato] 1

> degree(1/x,x)[exato] -1

> degree(x^-1,x)[exato] -1

> degree((x^2)/(x),x)[exato] 1

> degree(1/(x^2-1),x)[exato] -2

> degree((x+1)^-1,x)[exato] -1

> degree(1/0,x)[exato] 0
```

`degree((x^2)/(x),x)` is `1`: the quotient contributes
`x^2` over `x^1`, a net exponent of `1` — `degree` takes
the net exponent of the form as given, and `degree(1/0,x)`
is `0` because there is no `x` in `1/0`. `degree(factor(x^2-1),x)`
gives `2`, because `factor`'s output is a product of
polynomials and `degree` multiplies the degrees.

**Refusals.** The zero polynomial has no degree, and a
non-integer exponent has no integer degree:

```text
> degree(0,x)recusado: entrada invalida para esta operacao <degree_zero_polynomial>

> degree(sin(x),x)recusado: entrada invalida para esta operacao <degree_not_polynomial>

> degree(x^a,x)recusado: entrada invalida para esta operacao <degree_not_polynomial>

> degree(x^pi,x)recusado: entrada invalida para esta operacao <degree_not_polynomial>
```

Negative and quotient exponents do not refuse (see the
`degree(1/x,x)` examples above); `<degree_not_polynomial>`
now marks non-integer exponents such as `x^a` and `x^pi`,
and function inputs such as `sin(x)`.

## 3.13 `coefficient`: the coefficient of one power

**Input.** Three arguments: `coefficient(expr, variable,
power)`. The arity behaviour is irregular and worth stating
exactly. One argument refuses with `<coefficient_arity>`,
four arguments refuse with `<coefficient_arity>`, but *two*
arguments refuse with `<coefficient_absent>` — the missing
power is treated as "no such coefficient" rather than as a
wrong number of arguments:

```text
> coefficient(x^2+1)recusado: entrada invalida para esta operacao <coefficient_arity>

> coefficient(x^2+1,x,1,2)recusado: entrada invalida para esta operacao <coefficient_arity>

> coefficient(x^2+1,x)recusado: entrada invalida para esta operacao <coefficient_absent>

> coefficient(x^2+1,5,1)recusado: entrada invalida para esta operacao <coefficient_variable_not_symbol>
```

**Output.** The coefficient of `variable^power`, after
expansion if needed. Other variables remain *inside* the
coefficient:

```text
> coefficient(x^3+2*x,x,1)[exato] 2

> coefficient(x^3+2*x,x,3)[exato] 1

> coefficient(x^2+1,x,2)[exato] 1

> coefficient(x^2+1,x,0)[exato] 1

> coefficient(5,x,0)[exato] 5

> coefficient((x+1)^2,x,1)[exato] 2

> coefficient((x+1)^3,x,2)[exato] 3

> coefficient(x^3*y,x,3)[exato] y

> coefficient(x^3*y,y,1)[exato] x^3

> coefficient(x^2*y+ x*y, x,1)[exato] y

> coefficient(x^2*y+ x*y, x,2)[exato] y

> coefficient(expand((x+1)^2),x,1)[exato] 2
```

**Refusals.** If the requested power does not occur, the
function refuses with `<coefficient_absent>` — *even when
the coefficient would mathematically be zero*. That is the
sharpest distinction in this section: `coefficient(x^2+1,x,0)`
gives `1` because the constant term is present, but
`coefficient(x^3+2*x,x,0)` refuses because the constant
term is absent, and `coefficient(x,x,0)` refuses for the
same reason:

```text
> coefficient(x^2+1,x,1)recusado: entrada invalida para esta operacao <coefficient_absent>

> coefficient(x^3+2*x,x,0)recusado: entrada invalida para esta operacao <coefficient_absent>

> coefficient(x^3+2*x,x,2)recusado: entrada invalida para esta operacao <coefficient_absent>

> coefficient(x,x,0)recusado: entrada invalida para esta operacao <coefficient_absent>

> coefficient(0,x,0)recusado: entrada invalida para esta operacao <coefficient_absent>

> coefficient(x^2+1,x,3)recusado: entrada invalida para esta operacao <coefficient_absent>

> coefficient(x^3+2*x,y,1)recusado: entrada invalida para esta operacao <coefficient_absent>

> coefficient(sin(x),x,1)recusado: entrada invalida para esta operacao <coefficient_absent>

> coefficient(1/x,x,1)recusado: entrada invalida para esta operacao <coefficient_absent>

> coefficient(x^2+1,x,-1)recusado: entrada invalida para esta operacao <coefficient_absent>
```

`<coefficient_absent>` therefore means "that power is not
present in the expansion", not "the coefficient is zero".
Do not use `coefficient` as a test for vanishing; use it to
read a coefficient you have reason to believe is present.

Three further power behaviours were probed. A non-integer
power refuses with its own tag, `<coefficient_power_not_integer>`;
an integer-valued decimal such as `2.0` is accepted as an
integer power. Negative powers always refuse with
`<coefficient_absent>`, even for `1/x` and `x^-1` at power
`-1`. And `coefficient(sin(x),x,0)` returns `sin(x)` itself —
the whole expression at power `0`, an oddity worth recording
rather than relying on:

```text
> coefficient(x^2,x,1.5)recusado: entrada invalida para esta operacao <coefficient_power_not_integer>

> coefficient(x^2,x,0.5)recusado: entrada invalida para esta operacao <coefficient_power_not_integer>

> coefficient(x^2,x,2.0)[exato] 1

> coefficient(1/x,x,-1)recusado: entrada invalida para esta operacao <coefficient_absent>

> coefficient(x^-1,x,-1)recusado: entrada invalida para esta operacao <coefficient_absent>

> coefficient(x^2,x,-2)recusado: entrada invalida para esta operacao <coefficient_absent>

> coefficient(sin(x),x,0)[exato] sin(x)
```

**Interactions.** `coefficient` and `degree` answer
complementary questions: `degree(x^3+2*x,x)` gives `3` (the
highest power), `coefficient(x^3+2*x,x,3)` gives `1` (its
coefficient). `coefficient` expands its first argument
internally, so `coefficient((x+1)^2,x,1)` and
`coefficient(expand((x+1)^2),x,1)` both give `2`.

## 3.14 `collect`: gather terms by a variable

**Input.** Exactly two arguments: `collect(expr, variable)`.
One or three arguments refuse with `<collect_arity>`.

**Output.** Like terms in the named variable are combined,
and the result is ordered by decreasing power of that
variable — in many cases. The behaviour is partial, and the
captures show exactly where:

```text
> collect(2*x+3*x^2,x)[exato] 3 * x^2 + 2 * x

> collect(3*x^2+x+2*x^2,x)[exato] 5 * x^2 + x

> collect(x+2*x,x)[exato] 3 * x

> collect(x^2+x^2,x)[exato] 2 * x^2

> collect(x^2+x+1,x)[exato] x^2 + x + 1

> collect(2*x+3*y,x)[exato] 2 * x + 3 * y

> collect(x^2+y,x)[exato] x^2 + y

> collect(expand((x+1)^2),x)[exato] x^2 + 2 * x + 1

> collect(2*x+6,x)[exato] 2 * x + 6
```

Sometimes `collect` does more than combine — it factors the
common variable out of the collected terms:

```text
> collect(x*y+x*z,x)[exato] (z + y) * x
```

But the same input collected in the other variable is left
alone:

```text
> collect(x*y+x*z,y)[exato] x * y + x * z
```

And negative powers are not combined:

```text
> collect(1/x+1/x,x)[exato] x^(-1) + x^(-1)

> collect(sin(x)+cos(x),x)[exato] cos(x) + sin(x)

> collect(x^2+x, y)[exato] x^2 + x
```

`simplify(1/x+1/x)` gives `2 * x^(-1)`, but `collect`
leaves the two `x^(-1)` terms separate; `collect` is not
`simplify` with a variable. A variable that does not occur
(`collect(x^2+x, y)`) leaves the input unchanged, rather
than refusing. `collect` also does not extract a common
factor in `2*x+2*y` (it returns `2 * x + 2 * y` unchanged),
and it does not combine distinct negative powers:

```text
> collect(2*x+2*y,x)[exato] 2 * x + 2 * y

> collect(1/x+2/x,x)[exato] x^(-1) + 2 * x^(-1)
```

**Refusals.** Arity/syntax, plus a non-symbol variable: a
second argument that is not a symbol refuses with
`<collect_variable_not_symbol>`. `collect(1/0,x)` passes
through as `0^(-1)` (Section 3.1.1):

```text
> collect(x^2+2*x,5)recusado: entrada invalida para esta operacao <collect_variable_not_symbol>
```

**Interactions.** `collect(expand((x+1)^2),x)` is a no-op
because `expand` already produced collected form.
`collect(2*x+6,x)` does not factor out the `2` — that is
`factor`'s job. Use `collect` to *read* a polynomial by
powers (and then `coefficient` to extract one), not to
factor it.

## 3.15 `part`: index into a list — or into an expression's structure

The name in the task list is `part (Index)`: the second
argument is an *Index*, and what it indexes depends on the
first argument. There are two quite different behaviours,
and conflating them is the easiest mistake in this chapter.

**Input.** Exactly two arguments: `part(value, Index)`.
One or three arguments refuse with `<part_arity>`:

```text
> part([10,20,30])recusado: entrada invalida para esta operacao <part_arity>

> part([[1,2],[3,4]],1,2)recusado: entrada invalida para esta operacao <part_arity>
```

### 3.15.1 `part` on a list: 1-based element selection

On a list, the Index is an ordinary 1-based position, and
the result is the element at that position:

```text
> part([10,20,30],1)[exato] 10

> part([10,20,30],2)[exato] 20

> part([10,20,30],3)[exato] 30

> part([x,y],2)[exato] y
```

A nested list is returned whole, not drilled into:

```text
> part([[1,2],[3,4]],1)[exato] list(1,2)

> part([[1,2],[3,4]],2)[exato] list(3,4)
```

To drill down, nest the calls:

```text
> part(part([[1,2],[3,4]],1),2)[exato] 2

> part(part([[1,2],[3,4]],2),1)[exato] 3
```

There is no two-Index form: `part([[1,2],[3,4]],1,2)` is
`<part_arity>`.

### 3.15.2 `part` on an expression: left and right subexpression

On a non-list expression, the Index is only ever `1` or
`2`, and it selects the *left* or *right* subexpression of
the outermost operation — not the first term or factor in
mathematical terms. This is structural indexing, and it
surprises in exactly the places where a sum is built from
two halves:

```text
> part(x+1,1)[exato] x

> part(x+1,2)[exato] 1

> part(2*x+3,1)[exato] 2 * x

> part(2*x+3,2)[exato] 3

> part(a+b+c,1)[exato] a + b

> part(a+b+c,2)[exato] c

> part(x^2+x+1,1)[exato] x^2 + x

> part(x^2+x+1,2)[exato] 1

> part(x*y*z,1)[exato] x * y

> part(x*y*z,2)[exato] z

> part(x^2*y,1)[exato] x^2

> part(x^2*y,2)[exato] y

> part(2*x,1)[exato] 2

> part(2*x,2)[exato] x

> part(x/2,1)[exato] x

> part(x/2,2)[exato] 1/2

> part(-x,1)[exato] -1

> part(-x,2)[exato] x

> part(sin(x)+cos(x),1)[exato] sin(x)

> part(sin(x)+cos(x),2)[exato] cos(x)
```

`part(x^2+x+1,1)` is `x^2 + x`, not `x^2`: the first half of
the tree is `x^2 + x`, and `1` is the second half. Division
is multiplication by an inverse, so `part(x/2,2)` is
`1/2`, not `2`. A function call has exactly one part —
its argument — and a power has two parts, base and exponent:

```text
> part(sin(x),1)[exato] x

> part(sin(x),2)recusado: entrada invalida para esta operacao <invalid-argument>

> part(exp(x+y),1)[exato] x + y

> part(exp(x+y),2)recusado: entrada invalida para esta operacao <invalid-argument>

> part(x^2,1)[exato] x

> part(x^2,2)[exato] 2
```

An integer-valued decimal such as `1.0` is accepted as an
index, as in `part([10,20],1.0)` → `10` (and `2.0` → `20`).
A single atom has no subexpression:

```text
> part(5,1)recusado: entrada invalida para esta operacao <invalid-argument>

> part(x,1)recusado: entrada invalida para esta operacao <invalid-argument>

> part(pi,1)recusado: entrada invalida para esta operacao <invalid-argument>
```

**Refusals.** The Index itself is checked, with three
distinct outcomes depending on how it is wrong:

```text
> part([10,20,30],0)recusado: entrada invalida para esta operacao <part_index_out_of_range>

> part([10,20,30],-1)recusado: entrada invalida para esta operacao <part_index_out_of_range>

> part(x+1,0)recusado: entrada invalida para esta operacao <part_index_out_of_range>

> part([10,20,30],4)recusado: entrada invalida para esta operacao <invalid-argument>

> part([10],2)recusado: entrada invalida para esta operacao <invalid-argument>

> part(x+1,3)recusado: entrada invalida para esta operacao <invalid-argument>

> part([10,20,30],2.5)recusado: entrada invalida para esta operacao <part_index_not_integer>

> part([10,20,30],x)recusado: entrada invalida para esta operacao <part_index_not_integer>
```

Zero and negative indices are `<part_index_out_of_range>`.
An index that is merely *too large* — `4` in a three-element
list, `2` in a one-element list, `3` in a two-part
expression — is `<invalid-argument>`, a different tag.
A non-integer index is `<part_index_not_integer>`. An
empty list, `[]`, is a syntax error before `part` is
reached. Remember the asymmetry: `0` and `-1` are
out-of-range; `too big` is invalid-argument.

## 3.16 `groebner`: solve a polynomial system, return assignments

**Input.** Exactly two *lists*: `groebner(equations,
variables)`. The first list contains polynomial
*expressions* (set to zero implicitly) *or* `==` equations,
which are accepted and solved as equations. The second
lists the variables. The shapes are checked separately:

```text
> groebner(x^2-1)recusado: entrada invalida para esta operacao <groebner_arity>

> groebner([x^2-1, x-1])recusado: entrada invalida para esta operacao <groebner_arity>

> groebner([x^2-1], [x], [x])recusado: entrada invalida para esta operacao <groebner_arity>

> groebner(x^2-1, [x])recusado: entrada invalida para esta operacao <groebner_equations_required>

> groebner([x^2-1], x)recusado: entrada invalida para esta operacao <groebner_variables_required>
```

**Output.** Despite the name, the output is not a Groebner
basis of polynomials. It is a list of *solutions*: one
inner list per solution, each inner list holding one
`(variable == value)` pair per variable, in the order the
variables were listed:

```text
> groebner([x^2-1, x-1], [x])[exato] list(list((x==1)))

> groebner([x^2-1], [x])[exato] list(list((x==-1)),list((x==1)))

> groebner([x^2-4, x-2], [x])[exato] list(list((x==2)))

> groebner([x^2-1, y^2-1], [x, y])[exato] list(list((x==-1),(y==-1)),list((x==1),(y==-1)),list((x==-1),(y==1)),list((x==1),(y==1)))

> groebner([x^2-1, y^2-4], [x, y])[exato] list(list((x==-1),(y==-2)),list((x==1),(y==-2)),list((x==-1),(y==2)),list((x==1),(y==2)))

> groebner([x-1, y-2], [x, y])[exato] list(list((x==1),(y==2)))

> groebner([x*y-1, x-2], [x, y])[exato] list(list((x==2),(y==1/2)))

> groebner([x^2+y^2-1, x-y], [x, y])[exato] list(list((x==-2^(-1/2)),(y==-2^(-1/2))),list((x==2^(-1/2)),(y==2^(-1/2))))

> groebner([x^2-2], [x])[exato] list(list((x==-2^(1/2))),list((x==2^(1/2))))

> groebner([x^3-2*x], [x])[exato] list(list((x==0)),list((x==-2^(1/2))),list((x==2^(1/2))))

> groebner([x-1==2], [x])[exato] list(list((x==3)))

> groebner([x^2-1==0], [x])[exato] list(list((x==-1)),list((x==1)))

> groebner([x-1==2, y+1==3], [x, y])[exato] list(list((x==3),(y==2)))
```

**Known display defect — complex roots (engine bug, not
fixed here).** For complex roots the pair is printed
transposed and malformed, as `==(x, I)` instead of the
`(x==I)` form used for real roots:

```text
> groebner([x^2+1], [x])[exato] list(list(==(x,I)),list(==(x,0-1I)))

> groebner([x^2+4], [x])[exato] list(list(==(x,0+2I)),list(==(x,0-2I)))

> groebner([x^2+2*x+2], [x])[exato] list(list(==(x,-1+1I)),list(==(x,-1-1I)))
```

Do not parse or rely on this printing; the values `I`,
`0-1I`, `0+2I`, `-1+1I` are the intended roots. This is
recorded as an engine bug in
`docs/book/audits/engine-bugs-03-04.md` (C18), not as the
normal `(variable == value)` form.

The two-variable examples show the enumeration order: in
`groebner([x^2-1, y^2-1], [x, y])` the first-listed variable
changes fastest — `(-1,-1)`, then `(1,-1)`, then
`(-1,1)`, then `(1,1)`. With the variables listed as
`[y, x]`, the pairs are printed `y` first and the
enumeration is in `y` first: `list(list((y==-1),(x==-1)),
list((y==1),(x==-1)), list((y==-1),(x==1)),
list((y==1),(x==1)))`.

An inconsistent system gives the empty list, not a
refusal:

```text
> groebner([x+1, x+2], [x])[exato] list()

> groebner([x^2-2, x^2-1], [x])[exato] list()

> groebner([1], [x])[exato] list()
```

Duplicate equations are harmless:

```text
> groebner([x^2-1, x^2-1], [x])[exato] list(list((x==-1)),list((x==1)))
```

**Refusals.** Two families. First, anything that is not a
polynomial in exactly the listed variables:

```text
> groebner([sin(x)], [x])recusado: entrada invalida para esta operacao <groebner_absent>

> groebner([x^2-1, y^2-1], [x])recusado: entrada invalida para esta operacao <groebner_absent>

> groebner([x^2-1], [y])recusado: entrada invalida para esta operacao <groebner_absent>

> groebner([x^2-1, z-1], [x, y])recusado: entrada invalida para esta operacao <groebner_absent>

> groebner([1/x-1], [x])recusado: entrada invalida para esta operacao <groebner_absent>

> groebner([x^2-1, x-1], [1])recusado: entrada invalida para esta operacao <groebner_absent>

> groebner([x^2-1], [x, x])recusado: entrada invalida para esta operacao <groebner_absent>
```

A repeated variable in the variables list (`[x, x]`) is
`<groebner_absent>` as well.

Second, a system that does not determine finitely many
solutions — a free variable remains:

```text
> groebner([x^2-1], [x, y])recusado: entrada invalida para esta operacao <groebner_not_zero_dimensional>

> groebner([x^2-1, x-1], [x, y])recusado: entrada invalida para esta operacao <groebner_not_zero_dimensional>

> groebner([0], [x])recusado: entrada invalida para esta operacao <groebner_not_zero_dimensional>
```

`groebner([x^2-1],[x])` succeeds and `groebner([x^2-1],
[x, y])` refuses, because with `y` listed but unconstrained
the solution set is infinite. `groebner([0],[x])` refuses
for the same reason: `0` constrains nothing. Contrast
`groebner([1],[x])`, which is inconsistent and gives
`list()`.

**Interactions.** `groebner`'s output is *not* directly
usable by `at` (Section 3.17): `at(x, groebner([x^2-1],
[x]))` refuses with `<at_rule_not_equation>`, because
`groebner` returns a list of lists of equations, not a flat
list of equations. `groebner` is the multi-variable
counterpart of the single-variable `solve`, but its output
format is its own.

## 3.17 `at`: evaluate an expression at the solutions of an equation

**Input.** Exactly two arguments: `at(expression,
solutions)`. The second argument must be a *flat* list of
`(variable == value)` rules — the output shape of a
single-variable `solve`, or a binding holding such a list.
One or three arguments are parser-level arity errors:

```text
> at(x)erro[aridade] coluna 3: wrong number of arguments for this command

> at(x, solve(x-1==0,x), 2)erro[aridade] coluna 3: wrong number of arguments for this command
```

**Output.** A list with one substituted value per rule,
in the order of the rules, duplicates preserved:

```text
> at(x, solve(x^2-2==0,x))[exato] list(-2^(1/2),2^(1/2))

> at(x^2+1, solve(x^2-2==0,x))[exato] list(3,3)

> at(x^2-5*x+6, solve(x^2-5*x+6==0,x))[exato] list(0,0)

> at(x^2, solve(x^2-2==0,x))[exato] list(2,2)

> at(x+1, solve(x^2-1==0,x))[exato] list(0,2)

> at(1/x, solve(x^2-1==0,x))[exato] list(-1,1)

> at(x, solve(x-1==0,x))[exato] list(1)

> at(5, solve(x-1==0,x))[exato] list(5)

> at(sin(x), solve(x-1==0,x))[exato] list(sin(1))
```

`at` substitutes and stops. `at(sin(x), solve(x-1==0,x))`
gives `list(sin(1))`, not a number — there is no
simplification step, and `sin(1)` stays symbolic. Symbols that the rules do not mention pass
through:

```text
> at(y, solve(x-1==0,x))[exato] list(y)

> at(x+y, solve(x-1==0,x))[exato] list(1 + y)
```

A binding holding the solution list works as well as the
inline call:

```text
> sol = solve(x^2-2==0,x)[exato] list((x==-2^(1/2)),(x==2^(1/2)))

> at(x^2+1, sol)[exato] list(3,3)

> at(x, sol)[exato] list(-2^(1/2),2^(1/2))

> s = solve(x^2-1==0,x)[exato] list((x==-1),(x==1))

> at(x+10, s)[exato] list(9,11)
```

**Refusals.** The second argument is checked in two steps:

```text
> at(x, 1)recusado: entrada invalida para esta operacao <at_sol_not_a_list>

> at(x, [1,2])recusado: entrada invalida para esta operacao <at_rule_not_equation>

> at(x, [[1,2]])recusado: entrada invalida para esta operacao <at_rule_not_equation>

> at(x, solve([x+y-1==0, x-y==0],[x,y]))recusado: entrada invalida para esta operacao <at_rule_not_equation>

> at(x, groebner([x^2-1], [x]))recusado: entrada invalida para esta operacao <at_rule_not_equation>
```

`<at_sol_not_a_list>` means the second argument is not a
list at all. `<at_rule_not_equation>` means it is a list,
but its elements are not `(variable == value)` rules — a
list of bare numbers, a nested list, the multi-variable
`solve` result (which is printed as a `<complete>`
statement, not a list of rules), or a `groebner` result
(Section 3.16). If the inner `solve` itself refuses,
`at` propagates a bare refusal with no tag:

```text
> at(x, solve(x+1==x+2,x))recusado: entrada invalida para esta operacao

> at(x, solve(x^2-1==0,y))recusado: entrada invalida para esta operacao
```

And if the binding was never made because `solve` refused,
the name is unbound and `at` reports it as not-a-list:

```text
> vazio = solve(x+1==x+2,x)recusado: entrada invalida para esta operacao <solve_no_solutions>

> at(x+1, vazio)recusado: entrada invalida para esta operacao <at_sol_not_a_list>
```

**Interactions.** `at` is evaluation, not solving: it
assumes the solutions are already in hand. Use it to test a
candidate expression at the roots of an equation, to check
that a polynomial vanishes there (`at(x^2-5*x+6, ...)` →
`list(0,0)`), or to tabulate a function at those roots —
and use `solve` or `groebner` first, with their own output
formats respected.

## 3.18 A worked session, and a quick reference

Put together, the chapter's functions form a small
pipeline: expand to see the polynomial, factor to see its
structure, `cancel` or `together`/`apart` to work with
fractions, `degree`/`coefficient` to read the result, and
`at`/`groebner` to evaluate or solve. This session is one
continuous capture:

```text
> expand((x+1)^3)[exato] x^3 + 3 * x^2 + 3 * x + 1

> factor(x^3-1)[exato] (x - 1) * (x^2 + x + 1)

> simplify((x+1)^2-x^2-2*x)[exato] 1

> cancel((x^2-1)/(x-1))[exato] x + 1

> apart(1/(x^2-1))[exato] 1/2 * (x - 1)^(-1) - 1/2 * (x + 1)^(-1)

> together(1/(x+1)+1/(x-1))[exato] 2 * x / (x^2 - 1)

> degree(x^3+2*x,x)[exato] 3

> coefficient(x^3+2*x,x,1)[exato] 2

> gcd(x^3-1,x-1)[exato] x - 1

> at(x^2, solve(x^2-2==0,x))[exato] list(2,2)

> groebner([x^2-1, x-1], [x])[exato] list(list((x==1)))
```

Note the last three lines: `gcd` reports the common factor
`x - 1` that `factor(x^3-1)` displays; `at` evaluates
`x^2` at both roots of `x^2-2==0` and preserves the
duplicate `2`; `groebner` returns only the common root
`x == 1` of the two equations, not both roots of `x^2-1`.

### Quick reference

| Function | Input shape | Output shape | Refuses (tag) |
|---|---|---|---|
| `expand(e)` | one expression | distributed sum of monomials | — (arity/syntax only) |
| `factor(e)` | one expression | product of factors (polynomial case); non-polynomial input returned normalised | — (arity/syntax only; no `<...>` refusal) |
| `simplify(e)` | one expression | locally folded form | — (arity/syntax only) |
| `cancel(e)` | one rational expression | reduced fraction | `<not_rationalizable>` |
| `apart(e)` / `apart(e, v)` | one rational function, one variable | polynomial part + simple terms | two-arg form: `<pole_shape_unsupported>`, `<variable_absent_from_denominator>`, `<denominator_base_not_matched>`, `<numerator_not_univariate>`, `<not_rationalizable>`; one-arg form passes through (except `<not_rationalizable>`) |
| `together(e)` | one expression | single fraction | `<not_rationalizable>` |
| `texp(e)` | one expression | sum formula for trig/hyperbolic functions | — (arity/syntax only) |
| `treduce(e)` | one expression | double-angle form | — (arity/syntax only) |
| `gcd(a, b, ...)` | two or more integers or polynomials | gcd of all arguments (polynomial case: no constant factor) | `<gcd_absent>` when there is no common factor; `<gcd_arity>` for one argument |
| `numerator(e)` / `denominator(e)` | one polynomial / rational expression | numerator / denominator after cancellation | `<fraction_part_absent>` (incl. function inputs) |
| `degree(e, v)` | expression, symbol | net (highest-minus-lowest) integer exponent of `v` | `<degree_zero_polynomial>`, `<degree_not_polynomial>`, `<degree_variable_not_symbol>` |
| `coefficient(e, v, n)` | expression, symbol, power | coefficient of `v^n` | `<coefficient_absent>` if the power is absent; `<coefficient_power_not_integer>` for a non-integer power |
| `collect(e, v)` | expression, symbol | terms combined by powers of `v` | `<collect_variable_not_symbol>`; arity/syntax otherwise |
| `part(v, i)` | list or expression, integer index | element, or left/right subexpression | `<part_index_out_of_range>`, `<part_index_not_integer>`, `<invalid-argument>` |
| `groebner(eqns, vars)` | list of polynomial expressions or `==` equations, list of symbols | list of solution assignments (complex roots print malformed — see §3.16) | `<groebner_absent>`, `<groebner_not_zero_dimensional>`, `<groebner_arity>` |
| `at(e, rules)` | expression, flat list of `var == value` rules | list of substituted values | `<at_sol_not_a_list>`, `<at_rule_not_equation>` |

The one-sentence summary of the chapter: `expand` distributes,
`factor` factorises, `cancel` cancels, `together` joins,
`apart` splits, `texp` expands the trigonometric functions
and `treduce` reduces their powers, `gcd`/`numerator`/
`denominator` inspect the rational structure, `degree`/
`coefficient`/`collect` read a polynomial, `part` indexes a
structure, `groebner` solves a system, and `at` evaluates at
solutions — and when an input does not fit the shape a
function accepts, most functions say so, with a tag,
instead of guessing (`factor` and one-argument `apart`
pass through instead).
