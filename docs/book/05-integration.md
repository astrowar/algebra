# Chapter 5 — Integration

> *The symmath REPL (`smu_adapter`) — REPL syntax only. Every example in this
> chapter was captured by running the existing binary
> (`printf '...' | timeout 10 ./build/ui/smu_adapter`); nothing was built
> and no C++ API is used anywhere in this chapter.*

---

Integration in this REPL is one word with two signatures, and the
difference between the two signatures is the whole chapter:

```text
intg(f, x)          -- indefinite integral: an antiderivative, plus C
intg(f, x, a, b)    -- definite integral: a value, no C
```

The indefinite form asks for a function whose derivative is `f`. The
definite form asks for a number (or a closed expression in the
symbols occurring in `a` and `b`) between the two bounds. Everything
else in this chapter — the `<closed>` tag, the `condicoes:` blocks,
the fraction `1/3` (not a two-decimal `0.33`), the special
functions `si`, `ci`, `erf`, `erfi` and `W`, and the refusals — is a
consequence of those two questions being answered by a single engine
that verifies each antiderivative before it prints it, and that says
so, in Portuguese, when it cannot.

That verification matters for how you should read the answers. A
result marked `<closed>` is not a guess or a pattern-match: it is a
primitive the engine has checked (Chapter 4's `diff` recovers the
integrand from it in the simple cases, as §5.11 shows). A refusal
marked `<no_verified_primitive>` does not mean the integral does not
exist — several of the integrals refused here are perfectly good
mathematics whose antiderivative the engine has no verified route to,
and one of them, `intg(e^(-x^2), x)`, is the same integral that
closes one spelling over, as `intg(exp(-x^2), x)`. And an
`ausente: ... <divergent>` line is different from a refusal again:
the engine is reporting that there is no finite mathematical result
to print, not that it declined to compute one. Keeping those three
kinds of "no answer" apart — refused, absent, and
`<estado-desconhecido>` — is most of learning to read this chapter.

The banner and the prompt are as in Chapter 1:

```text
sm-ui 0.1 (rev a358a6d8) | nucleo C99 puro | catalogo confirmado: 174 funcs, 3 consts | digite ':help'

> intg(x^2, x)[exato] <closed> 1/3 * x^3 + C

> 
```

`:help` lists integration once, among the calculus commands:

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

Note what the help does *not* advertise: there is no separate
`integrate`, no `integral`, and no `nintegrate` in the calculus line.
The numeric cousin of `intg` is called `n_integrate`, and it is a
different command with a different contract (§5.9.1). The ranges-list
form `intg(f, [x, a, b], [y, c, d])` for iterated integrals (§5.10)
is likewise not in the help line; it is discovered from use, like
many of the behaviours below.

## 5.1 The two signatures

Indefinite first. The result always carries `+ C`, always carries
the `<closed>` tag when it succeeds, and never carries a value:

```text
> intg(exp(x), x)[exato] <closed> exp(x) + C

> intg(x^2, x)[exato] <closed> 1/3 * x^3 + C

> intg(sin(x), x)[exato] <closed> -cos(x) + C

> intg(1/x, x)[exato] <closed> log(abs(x)) + C
condicoes:
nonzero(x)
```

Definite second. No `C` ever appears; the answer is a value, which
may still be symbolic in `pi`, `e`, `cos(1)`, or in a symbol you
passed as a bound:

```text
> intg(exp(x), x, 0, 1)[exato] <closed> -1 + e

> intg(x^2, x, 0, 3)[exato] <closed> 9

> intg(u^2, u, 0, x)[exato] <closed> 1/3 * x^3

> intg(sin(u), u, 0, x)[exato] <closed> 1 - cos(x)
```

Three things are worth fixing in memory before any family is
discussed. First, the variable of integration is an argument, not a
convention: `intg(x^2, y)` integrates `x^2` as a constant with
respect to `y`, and `intg(y^2, y)` does the obvious other thing:

```text
> intg(x^2, y)[exato] <closed> x^2 * y + C

> intg(y^2, y)[exato] <closed> 1/3 * y^3 + C

> intg(x^2, x)[exato] <closed> 1/3 * x^3 + C

> intg(a^2, a)[exato] <closed> 1/3 * a^3 + C
```

Second, the dummy variable in a definite integral need not be `x`.
Using `u` for the dummy and `x` for the bound is the idiom that
makes `intg(u^2, u, 0, x)` unambiguous, and it is the idiom the
Fundamental Theorem checks in §5.11 use. Third, arity is strict.
Two arguments or four arguments are the command; one, three, five,
or six are not:

```text
> intg(x)erro[aridade] coluna 5: wrong number of arguments for this command

> intg(x, x, 0)recusado: entrada invalida para esta operacao

> intg(x, x, 0, 1, 2)recusado: entrada invalida para esta operacao

> intg(x, x, 0, 1, 2, 3)erro[aridade] coluna 5: wrong number of arguments for this command

> intg()erro[sintaxe] coluna 5: empty argument in call
```

(The ranges-list form of §5.10 is the exception that proves the
rule: there the extra arguments are ranges, not bare bounds.)

The variable position is also strict, in the same way as for
`lim` and `taylor` (§6.1): a constant, a number, a function,
or an expression there is refused before any mathematics is
attempted:

```text
> intg(x^2, pi)recusado: entrada invalida para esta operacao <variable_expected_got_constant>

> intg(x^2, 2)recusado: entrada invalida para esta operacao <variable_expected_got_value>

> intg(x^2, sin(x))recusado: entrada invalida para esta operacao <variable_expected_got_function>

> intg(x^2, x+1)recusado: entrada invalida para esta operacao <variable_expected_got_operator>

> taylor(exp(x), sin(x), 0, 3)recusado: entrada invalida para esta operacao <variable_expected_got_function>
```

## 5.2 Reading a result: `<closed>`, `+ C`, and `condicoes:`

A successful indefinite result has a fixed shape. The block
below is a schema, not a literal transcript — typing
`intg(f, x)` treats `f` as a symbol and returns
`f * x + C`:

```text
intg(<integrand>, x)[exato] <closed> <antiderivative> + C
```

The tag `[exato]` says the answer is exact, not a decimal
approximation: the printed body is an exact value such as `1/3`
(§5.9), and a decimal in the body is a decimal literal carried
through the computation, not an approximation of a fraction. The word `<closed>` says the engine closed the integral:
it found and verified a primitive, rather than returning a formal
or unevaluated expression. A successful definite result has the
same tag and no `+ C`:

```text
> intg(x^2, x, 0, 3)[exato] <closed> 9

> intg(exp(x), x, 0, 1)[exato] <closed> -1 + e
```

### 5.2.1 The conditions block

Many closed results are followed, on the next lines, by a
`condicoes:` block:

```text
> intg(1/x, x)[exato] <closed> log(abs(x)) + C
condicoes:
nonzero(x)
```

The block is not decoration and it is not a warning about the
answer; it is part of the answer. The antiderivative `log(abs(x))`
is only a primitive of `1/x` where the logarithm and the division
are defined, and the engine says so. Two spellings of condition
occur, and the choice between them is informative:

* `nonzero(...)` for a factor that must not vanish inside a
  logarithm, an `abs`, a power, or a special function;
* `x != <value>` for a pole of the integrand — the zero of a
  denominator factor.

```text
> intg(1/(x + 1), x)[exato] <closed> log(abs(1 + x)) + C
condicoes:
x != -1

> intg(1/(2 * x + 1), x)[exato] <closed> 1/2 * log(abs(1/2 + x)) + C
condicoes:
x != -1/2

> intg(1/(x^2 - 1), x)[exato] <closed> 1/2 * log(abs(-1 + x)) - 1/2 * log(abs(1 + x)) + C
condicoes:
x != 1, x != -1

> intg(1/(x^2 - 4), x)[exato] <closed> 1/4 * log(abs(-2 + x)) - 1/4 * log(abs(2 + x)) + C
condicoes:
x != 2, x != -2
```

Multiple conditions are comma-separated on one line, in the order
the engine encounters the factors:

```text
> intg(1/tan(x), x)[exato] <closed> log(abs(sin(x))) + C
condicoes:
nonzero(sin(x)), nonzero(cos(x))

> intg(tan(x), x)[exato] <closed> -log(abs(cos(x))) + C
condicoes:
nonzero(cos(x))

> intg(coth(x), x)[exato] <closed> log(abs(sinh(x))) + C
condicoes:
nonzero(sinh(x))

> intg(1/sqrt(1 - x^2), x)[exato] <closed> arcsin(x) + C
condicoes:
x != 1, x != -1
```

The engine enumerates factors mechanically, which occasionally
produces conditions that a human would not bother stating. The
logarithm of `pi * x` collects both factors:

```text
> intg(log(pi * x), x)[exato] <closed> log(pi * x) * x - x + C
condicoes:
nonzero(pi), nonzero(x)
```

while `log(999 * x)` collects only the variable:

```text
> intg(log(999 * x), x)[exato] <closed> log(999 * x) * x - x + C
condicoes:
nonzero(x)
```

Read the block as "the primitive as printed is valid under these
hypotheses"; the engine does not silently restrict the domain for
you, and it does not drop a condition because a constant happens to
be nonzero. Conversely, the absence of a block is also information.
Polynomials, `exp`, `sin`, `cos`, and `1/(1 + x^2)` print no
conditions at all:

```text
> intg(1/(1 + x^2), x)[exato] <closed> arctan(x) + C

> intg(x^2 + 3 * x + 1, x)[exato] <closed> 1/3 * x^3 + 3/2 * x^2 + x + C

> intg(exp(x), x)[exato] <closed> exp(x) + C
```

Definite `<closed>` results print no `condicoes:` block in the
captures, because the bounds have already fixed the domain
question — but definite `<estado-desconhecido>`
`<formal_substitution>` results of §5.7.3 do append a
`condicoes:` block that says, in Portuguese, that realness on the
interval was not proven. That block is a different animal from the
`nonzero(x)` block above, and §5.7.3 keeps them separate.

## 5.3 Polynomials and powers

The power rule is implemented in full generality for the exponent,
not just for integer exponents. The exponent may be negative,
fractional, symbolic, or a constant such as `pi` or `e`:

```text
> intg(1, x)[exato] <closed> x + C

> intg(x, x)[exato] <closed> 1/2 * x^2 + C

> intg(x^2, x)[exato] <closed> 1/3 * x^3 + C

> intg(x^3, x)[exato] <closed> 1/4 * x^4 + C

> intg(x^(-1), x)[exato] <closed> log(abs(x)) + C
condicoes:
nonzero(x)

> intg(x^(-2), x)[exato] <closed> -x^(-1) + C
condicoes:
nonzero(x)

> intg(x^(-3), x)[exato] <closed> -1/2 * x^(-2) + C
condicoes:
nonzero(x)

> intg(x^(1/2), x)[exato] <closed> 2/3 * x^(3/2) + C

> intg(sqrt(x), x)[exato] <closed> 2/3 * x^(3/2) + C

> intg(x^pi, x)[exato] <closed> x^(1 + pi) * (1 + pi)^(-1) + C

> intg(x^e, x)[exato] <closed> x^(1 + e) * (1 + e)^(-1) + C

> intg(x^a, x)[exato] <closed> x^(1 + a) * (1 + a)^(-1) + C

> intg(x^0, x)[exato] <closed> x + C
```

Only the exponent `-1` produces the logarithm (and its
`nonzero(x)` condition). Every other exponent, including
symbolic `a`, uses the form `x^(1 + n) * (1 + n)^(-1)`. Note that
the engine does not simplify `x^(1 + pi) * (1 + pi)^(-1)` into a
fraction; that un-simplified shape is the printed form, and it
reappears, verbatim, in the definite integral of §5.7.

Indefinite and definite exponents are not quite symmetric.
A free-symbol exponent `a` closes indefinitely, as above,
but in a definite integral it gives
`<estado-desconhecido> <formal_substitution>` — the same
substitution, flagged as unverified — whereas the known
constants `pi` and `e` give `<closed>`:

```text
> intg(x^a, x, 0, 1)[estado-desconhecido] <formal_substitution> 1^(1 + a) * (1 + a)^(-1) - 0^(1 + a) * (1 + a)^(-1)
condicoes:
dominio_real_nao_provedo (substituicao formal; o integrando pode nao ser real na faixa)

> intg(x^a, x, 1, 2)[estado-desconhecido] <formal_substitution> 2^(1 + a) * (1 + a)^(-1) - 1^(1 + a) * (1 + a)^(-1)
condicoes:
dominio_real_nao_provedo (substituicao formal; o integrando pode nao ser real na faixa)

> intg(x^pi, x, 0, 1)[exato] <closed> 1^(1 + pi) * (1 + pi)^(-1) - 0^(1 + pi) * (1 + pi)^(-1)

> intg(x^e, x, 0, 1)[exato] <closed> 1^(1 + e) * (1 + e)^(-1) - 0^(1 + e) * (1 + e)^(-1)
```

Polynomials are integrated term by term, with coefficients — and
other symbols — treated as constants with respect to the variable
of integration:

```text
> intg(2 * x, x)[exato] <closed> x^2 + C

> intg(a * x, x)[exato] <closed> 1/2 * a * x^2 + C

> intg(a * x + b, x)[exato] <closed> 1/2 * a * x^2 + b * x + C

> intg(x^2 + 3 * x + 1, x)[exato] <closed> 1/3 * x^3 + 3/2 * x^2 + x + C

> intg(3 * x^2 - 2 * x + 5, x)[exato] <closed> x^3 - x^2 + 5 * x + C

> intg(x^2 + 2 * x + 1, x)[exato] <closed> 1/3 * x^3 + x^2 + x + C

> intg(5, x)[exato] <closed> 5 * x + C

> intg(a, x)[exato] <closed> a * x + C
```

A shifted power is recognised as a power of the shifted argument,
rather than expanded first:

```text
> intg((x + 1)^2, x)[exato] <closed> 1/3 * (1 + x)^3 + C
```

Symbols that do not depend on the variable of integration pass
through untouched, and mixed expressions split accordingly:

```text
> intg(x + y, x)[exato] <closed> 1/2 * x^2 + y * x + C

> intg(x * y, x)[exato] <closed> 1/2 * y * x^2 + C

> intg(x * y, y)[exato] <closed> 1/2 * x * y^2 + C

> intg(sin(x) * y, x)[exato] <closed> -y * cos(x) + C

> intg(1/y, x)[exato] <closed> y^(-1) * x + C

> intg(pi, x)[exato] <closed> pi * x + C

> intg(e, x)[exato] <closed> e * x + C
```

Session bindings are evaluated when the integral is called, so a
rebinding changes the answer — there is no caching of the
previous primitive:

```text
> a = 2[exato] 2

> intg(a * x, x)[exato] <closed> x^2 + C

> intg(a * x, x, 0, 1)[exato] <closed> 1

> a = 3[exato] 3

> intg(a * x, x)[exato] <closed> 3/2 * x^2 + C

> intg(x^a, x)[exato] <closed> 1/4 * x^4 + C
```

Declared functions are the opposite case: `f = function(x)`
declares a function whose values the engine does not know, and
integrals involving it are refused (§5.11). The polynomial
machinery never guesses a form for an unknown function.

## 5.4 Trigonometric and hyperbolic functions

The elementary trigonometric pair, and their scaled versions,
follow the obvious rule, with the reciprocal of the scale printed
in the engine's style:

```text
> intg(sin(x), x)[exato] <closed> -cos(x) + C

> intg(cos(x), x)[exato] <closed> sin(x) + C

> intg(sin(2 * x), x)[exato] <closed> -1/2 * cos(2 * x) + C

> intg(cos(2 * x), x)[exato] <closed> 1/2 * sin(2 * x) + C

> intg(sin(pi * x), x)[exato] <closed> -pi^(-1) * cos(pi * x) + C

> intg(cos(pi * x), x)[exato] <closed> pi^(-1) * sin(pi * x) + C
```

Definite trigonometric integrals are the friendliest answers in
the chapter — short, exact, and often a small integer:

```text
> intg(sin(x), x, 0, pi)[exato] <closed> 2

> intg(cos(x), x, 0, pi)[exato] <closed> 0

> intg(sin(x), x, 0, pi/2)[exato] <closed> 1

> intg(cos(x), x, 0, pi/2)[exato] <closed> 1

> intg(sin(x), x, 0, 1)[exato] <closed> 1 - cos(1)

> intg(sin(x), x, 0, 2 * pi)[exato] <closed> 0

> intg(sin(x)^2, x, 0, pi)[exato] <closed> 1/2 * pi
```

Products and squares are reduced before integration, again with
the result printed in the engine's own (unsimplified) shape:

```text
> intg(sin(x) * cos(x), x)[exato] <closed> 1/2 * sin(x)^2 + C

> intg(sin(x)^2, x)[exato] <closed> -1/2 * sin(x) * cos(x) + 1/2 * x + C

> intg(cos(x)^2, x)[exato] <closed> 1/2 * sin(x) * cos(x) + 1/2 * x + C

> intg(x * sin(x), x)[exato] <closed> -cos(x) * x + sin(x) + C

> intg(x * cos(x), x)[exato] <closed> sin(x) * x + cos(x) + C

> intg(sin(x)^3, x)[exato] <closed> -1/3 * sin(x)^2 * cos(x) - 2/3 * cos(x) + C

> intg(cos(x)^3, x)[exato] <closed> 1/3 * sin(x) * cos(x)^2 + 2/3 * sin(x) + C

> intg(sin(x)^4, x)[exato] <closed> -1/4 * sin(x)^3 * cos(x) - 3/8 * sin(x) * cos(x) + 3/8 * x + C

> intg(cos(x)^4, x)[exato] <closed> 1/4 * sin(x) * cos(x)^3 + 3/8 * sin(x) * cos(x) + 3/8 * x + C

> intg(exp(x) * sin(x), x)[exato] <closed> sin(x) * exp(x) - 1/2 * exp(x) * cos(x) - 1/2 * sin(x) * exp(x) + C

> intg(exp(x) * cos(x), x)[exato] <closed> exp(x) * cos(x) - 1/2 * exp(x) * cos(x) + 1/2 * sin(x) * exp(x) + C
```

The reciprocal trigonometric functions go through logarithms of
absolute values, with the conditions block recording which
argument must not vanish:

```text
> intg(tan(x), x)[exato] <closed> -log(abs(cos(x))) + C
condicoes:
nonzero(cos(x))

> intg(tan(2 * x), x)[exato] <closed> -1/2 * log(abs(cos(2 * x))) + C
condicoes:
nonzero(cos(2 * x))

> intg(1/tan(x), x)[exato] <closed> log(abs(sin(x))) + C
condicoes:
nonzero(sin(x)), nonzero(cos(x))

> intg(1/sin(x), x)[exato] <closed> log(abs(sin(x)^(-1) - cos(x) * sin(x)^(-1))) + C
condicoes:
nonzero(sin(x))

> intg(1/cos(x), x)[exato] <closed> log(abs(cos(x)^(-1) + tan(x))) + C
condicoes:
nonzero(cos(x))
```

The aliases `cot`, `sec`, and `csc` give the same primitives
as `1/tan`, `1/cos`, and `1/sin` respectively, but the
`cot` block drops the `nonzero(cos(x))` condition that
`1/tan` carries:

```text
> intg(cot(x), x)[exato] <closed> log(abs(sin(x))) + C
condicoes:
nonzero(sin(x))

> intg(sec(x), x)[exato] <closed> log(abs(cos(x)^(-1) + tan(x))) + C
condicoes:
nonzero(cos(x))

> intg(csc(x), x)[exato] <closed> log(abs(sin(x)^(-1) - cos(x) * sin(x)^(-1))) + C
condicoes:
nonzero(sin(x))
```

The `1/sin(x)` and `1/cos(x)` primitives look unwieldy — they
are the engine's verified forms, printed as found, and the
conditions block still tells you exactly where they apply.
Definite versions do *not* always substitute the bounds into
the same forms. `tan` and `1/cos` do:

```text
> intg(tan(x), x, 0, 1)[exato] <closed> -log(abs(cos(1))) + log(abs(1))

> intg(1/cos(x), x, 0, 1)[exato] <closed> log(abs(cos(1)^(-1) + tan(1))) - log(abs(1))
```

but the reciprocal and hyperbolic definite forms at `0`
refuse, although all four indefinite integrals close:

```text
> intg(1/sin(x), x, 0, 1)recusado: operacao nao suportada pelo motor

> intg(1/tan(x), x, 0, 1)recusado: operacao nao suportada pelo motor

> intg(cot(x), x, 0, 1)recusado: operacao nao suportada pelo motor

> intg(coth(x), x, 0, 1)recusado: operacao nao suportada pelo motor <closed_form_not_certified>
```

The hyperbolic family mirrors the trigonometric one, with one
asymmetry worth remembering: `tanh` and `coth` produce
logarithms, `sech` produces an arctangent, and `csch` is refused
(§5.12):

```text
> intg(sinh(x), x)[exato] <closed> cosh(x) + C

> intg(cosh(x), x)[exato] <closed> sinh(x) + C

> intg(sinh(2 * x), x)[exato] <closed> 1/2 * cosh(2 * x) + C

> intg(cosh(2 * x), x)[exato] <closed> 1/2 * sinh(2 * x) + C

> intg(tanh(x), x)[exato] <closed> log(cosh(x)) + C

> intg(tanh(x), x, 0, 1)[exato] <closed> log(cosh(1))

> intg(sinh(x), x, 0, 1)[exato] <closed> -1 + cosh(1)

> intg(coth(x), x)[exato] <closed> log(abs(sinh(x))) + C
condicoes:
nonzero(sinh(x))

> intg(sech(x), x)[exato] <closed> 2 * arctan(exp(x)) + C

> intg(sech(2 * x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(csch(x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>
```

Note that `log(cosh(x))` is printed without `abs`, while
`log(abs(sinh(x)))` keeps it. The engine prints the form it
verified; do not assume every logarithm in an antiderivative
carries an `abs`, or that every one does not.

## 5.5 Exponentials

The exponential of a linear argument, the exponential of a
quadratic, and powers of a constant base are three different rows
in this engine, and they behave differently. The linear case is
unconditional and exact:

```text
> intg(exp(x), x)[exato] <closed> exp(x) + C

> intg(exp(2 * x), x)[exato] <closed> 1/2 * exp(2 * x) + C

> intg(exp(-x), x)[exato] <closed> -exp(-x) + C

> intg(exp(-2 * x), x)[exato] <closed> -1/2 * exp(-2 * x) + C

> intg(exp(pi * x), x)[exato] <closed> pi^(-1) * exp(pi * x) + C

> intg(exp(a * x), x)[exato] <closed> a^(-1) * exp(a * x) + C

> intg(exp(x), x, 0, 1)[exato] <closed> -1 + e

> intg(exp(x), x, 0, 2)[exato] <closed> -1 + exp(2)

> intg(exp(x), x, 1, 2)[exato] <closed> exp(2) - e
```

Polynomials times exponentials are integrated by parts, in the
closed form, with no integration-by-parts table exposed:

```text
> intg(x * exp(x), x)[exato] <closed> exp(x) * x - exp(x) + C

> intg(x * exp(-x), x)[exato] <closed> -exp(-x) * x - exp(-x) + C

> intg(x^2 * exp(x), x)[exato] <closed> exp(x) * x^2 - 2 * exp(x) * x + 2 * exp(x) + C
```

A constant base `b` integrates as `b^x / log(b)`, again with
the engine's printing habits:

```text
> intg(2^x, x)[exato] <closed> 2^x * log(2)^(-1) + C

> intg(pi^x, x)[exato] <closed> pi^x * log(pi)^(-1) + C

> intg(e^x, x)[exato] <closed> e^x + C

> intg(1/2^x, x)[exato] <closed> 2^(-x) * (-log(2))^(-1) + C

> intg(3^x, x)[exato] <closed> 3^x * log(3)^(-1) + C

> intg(10^x, x)[exato] <closed> 10^x * log(10)^(-1) + C

> intg(2^x, x, 0, 1)[exato] <closed> log(2)^(-1)

> intg(2^x, x, 0, 2)[exato] <closed> 3 * log(2)^(-1)
```

The degenerate bases `0` and `1` are refused, not answered with
a division by `log(0)` or `log(1)`:

```text
> intg(0^x, x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(1^x, x)recusado: operacao nao suportada pelo motor <no_verified_primitive>
```

The quadratic exponentials `exp(x^2)` and `exp(-x^2)` are *not*
elementary, but they close through the special functions `erfi`
and `erf`; they belong to §5.8, not to this row. What is
elementary here is the exponential of a quadratic times `x`
itself, which falls to substitution:

```text
> intg(x * exp(-x^2), x)[exato] <closed> -1/2 * exp(-x^2) + C

> intg(x * exp(-x^2), x, 0, 1)[exato] <closed> 1/2 - 1/2 * exp(-1)
```

And the spelling `e^(...)` is a trap of its own. The constant `e`
is a symbol in this REPL; `exp` is the function. The Gaussian
written with the function closes, the same Gaussian written with
the constant in the exponent refuses:

```text
> intg(exp(-x^2), x)[exato] <closed> 1/2 * pi^(1/2) * erf(x) + C

> intg(e^(-x^2), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(e^(x^2), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>
```

This is the single most important spelling lesson in the
chapter. When a Gaussian refuses, check the spelling before
concluding anything about the mathematics.

## 5.6 Logarithms and rational functions

The logarithm integrates by parts, with a `nonzero(x)`
condition:

```text
> intg(log(x), x)[exato] <closed> log(x) * x - x + C
condicoes:
nonzero(x)

> intg(log(2 * x), x)[exato] <closed> log(2 * x) * x - x + C
condicoes:
nonzero(x)

> intg(x * log(x), x)[exato] <closed> 1/2 * log(x) * x^2 - 1/4 * x^2 + C
condicoes:
nonzero(x)

> intg(log(x)/x, x)[exato] <closed> 1/2 * log(x)^2 + C
condicoes:
nonzero(x)

> intg(log(x), x, 1, 2)[exato] <closed> -1 + 2 * log(2)

> intg(log(x), x, 0, 1)[exato] <closed> -1

> intg(log(1 + x), x)[exato] <closed> log(1 + x) * x - x + log(abs(1 + x)) + C
condicoes:
x != -1
```

Definite `log(x)` from `0` is answered (the antiderivative's
`x * log(x)` term vanishes at `0`), while the indefinite form
still reports its condition. Contrast the pole case in §5.7.2:
`intg(1/x, x, 0, 1)` diverges, because there the integrand
itself is singular. The engine distinguishes a removable
singularity of the *antiderivative expression* from a genuine
divergence of the integral.

Rational functions are where the `log(abs(...))` and
`arctan(...)` forms appear, together with the `x != <pole>`
conditions of §5.2. Simple linear denominators:

```text
> intg(1/x, x)[exato] <closed> log(abs(x)) + C
condicoes:
nonzero(x)

> intg(2/x, x)[exato] <closed> 2 * log(abs(x)) + C
condicoes:
nonzero(x)

> intg(1/(2 * x), x)[exato] <closed> 1/2 * log(abs(x)) + C
condicoes:
nonzero(x)

> intg(1/(x + 1), x)[exato] <closed> log(abs(1 + x)) + C
condicoes:
x != -1

> intg(1/(x - 1), x)[exato] <closed> log(abs(-1 + x)) + C
condicoes:
x != 1

> intg(1/(1 - x), x)[exato] <closed> -log(abs(-1 + x)) + C
condicoes:
x != 1

> intg(1/(2 * x + 1), x)[exato] <closed> 1/2 * log(abs(1/2 + x)) + C
condicoes:
x != -1/2
```

Quadratic denominators split into the two classical cases.
Irreducible quadratics give `arctan`; factorable ones give
differences of logarithms:

```text
> intg(1/(1 + x^2), x)[exato] <closed> arctan(x) + C

> intg(1/(x^2 + 4), x)[exato] <closed> 1/2 * arctan(1/2 * x) + C

> intg(1/(1 + x^2), x, 0, 1)[exato] <closed> 1/4 * pi

> intg(1/(1 + x^2), x, 0, 2)[exato] <closed> arctan(2)

> intg(1/(x^2 + 1), x, 0, oo)[exato] <closed> 1/2 * pi

> intg(1/(x^2 - 1), x)[exato] <closed> 1/2 * log(abs(-1 + x)) - 1/2 * log(abs(1 + x)) + C
condicoes:
x != 1, x != -1

> intg(1/(x^2 - 4), x)[exato] <closed> 1/4 * log(abs(-2 + x)) - 1/4 * log(abs(2 + x)) + C
condicoes:
x != 2, x != -2
```

More general rational functions mix the two, and shift the
argument:

```text
> intg(x/(x + 1), x)[exato] <closed> x - log(abs(1 + x)) + C
condicoes:
x != -1

> intg((x + 1)/(x^2 + 1), x)[exato] <closed> 1/2 * log(1 + x^2) + arctan(x) + C

> intg(x/(1 + x^2), x)[exato] <closed> 1/2 * log(1 + x^2) + C

> intg(1/(x^2 + 2 * x + 2), x)[exato] <closed> arctan(1 + x) + C
```

Note again the missing `abs` in `log(1 + x^2)`: the argument is
positive everywhere, and the printed primitive says so by
omission. The engine's `log` and `log(abs(...))` forms are not
interchangeable decorations; they are the verified forms.

Rational functions of exponentials show the same asymmetry as
the trigonometric reciprocals — one direction closes, the other
does not:

```text
> intg(exp(x)/(1 + exp(x)), x)[exato] <closed> log(1 + exp(x)) + C

> intg(1/(1 + exp(x)), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(1/(1 + exp(-x)), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(exp(-x)/(1 + exp(-x)), x)[exato] <closed> -log(1 + exp(-x)) + C
```

The inverse trigonometric functions integrate directly:

```text
> intg(arcsin(x), x)[exato] <closed> arcsin(x) * x + (1 - x^2)^(1/2) + C

> intg(arctan(x), x)[exato] <closed> arctan(x) * x - 1/2 * log(1 + x^2) + C

> intg(arccos(x), x)[exato] <closed> arccos(x) * x - (1 - x^2)^(1/2) + C

> intg(arcsin(2 * x), x)[exato] <closed> arcsin(2 * x) * x + 1/2 * (1 - 4 * x^2)^(1/2) + C

> intg(arctan(2 * x), x)[exato] <closed> arctan(2 * x) * x - 1/4 * log(1 + 4 * x^2) + C

> intg(1/sqrt(1 - x^2), x)[exato] <closed> arcsin(x) + C
condicoes:
x != 1, x != -1

> intg(1/sqrt(1 + x^2), x)[exato] <closed> log(x + (1 + x^2)^(1/2)) + C
```

## 5.7 Definite integrals: bounds, symbols, and infinity

A definite integral is the antiderivative evaluated at the
bounds and subtracted. The engine often shows the subtraction,
and often collapses it; both behaviours occur:

```text
> intg(x^(-1), x, 1, 2)[exato] <closed> log(abs(2)) - log(abs(1))

> intg(x^pi, x, 0, 1)[exato] <closed> 1^(1 + pi) * (1 + pi)^(-1) - 0^(1 + pi) * (1 + pi)^(-1)

> intg(x^3, x, 1, 2)[exato] <closed> 15/4

> intg(exp(x), x, 1, 2)[exato] <closed> exp(2) - e

> intg(2^x, x, 0, 1)[exato] <closed> log(2)^(-1)
```

The `x^pi` transcript is the un-collapsed form: the engine
substituted `0` and `1` into the indefinite primitive and
printed the difference as it stands. Do not "simplify" the
printed form by hand when quoting it; `0^(1 + pi)` is part of
the output.

### 5.7.1 The dummy variable and symbolic bounds

The dummy variable may differ from the bound symbols, and
symbolic bounds are substituted as written:

```text
> intg(u^2, u, 0, x)[exato] <closed> 1/3 * x^3

> intg(u^2, u, 0, a)[exato] <closed> 1/3 * a^3

> intg(u, u, a, b)[exato] <closed> 1/2 * b^2 - 1/2 * a^2

> intg(sin(u), u, 0, x)[exato] <closed> 1 - cos(x)

> intg(exp(u), u, 0, x)[exato] <closed> -1 + exp(x)

> intg(u^2, u, 0, pi)[exato] <closed> 1/3 * pi^3

> intg(u^2, u, a, 2)[exato] <closed> 8/3 - 1/3 * a^3
```

The dummy variable must also differ from the bounds:
a bound equal to the integration variable always refuses
with `<symbolic_bounds_not_rational>`, even for integrands
that close or give formal substitution with a different
bound symbol:

```text
> intg(u^2, u, 0, u)recusado: operacao nao suportada pelo motor <symbolic_bounds_not_rational>

> intg(exp(u), u, 0, u)recusado: operacao nao suportada pelo motor <symbolic_bounds_not_rational>

> intg(sin(u), u, 0, u)recusado: operacao nao suportada pelo motor <symbolic_bounds_not_rational>

> intg(log(u), u, 0, u)recusado: operacao nao suportada pelo motor <symbolic_bounds_not_rational>
```

Reversed bounds give the negative of the forward integral, and
equal bounds give `0`:

```text
> intg(u^2, u, x, 0)[exato] <closed> -1/3 * x^3

> intg(u^2, u, 1, 0)[exato] <closed> -1/3

> intg(u^2, u, 2, 1)[exato] <closed> -7/3

> intg(x^2, x, 2, 1)[exato] <closed> -7/3

> intg(sin(u), u, pi, 0)[exato] <closed> -2

> intg(exp(x), x, 1, 0)[exato] <closed> 1 - e

> intg(x^2, x, 1, 1)[exato] <closed> 0

> intg(exp(u), u, x, x)[exato] <closed> 0
```

Reversed bounds give the exact negative: `intg(u^2, u, 1, 0)` is `<closed> -1/3`, the negative of the forward `1/3`; see §5.9.

### 5.7.2 Infinite bounds: `oo` and `inf`

Infinite bounds are written `oo` or `inf`, and both spellings
are accepted by `intg` (unlike `n_integrate`, §5.9.1):

```text
> intg(u^2, u, 0, oo)ausente: o motor nao produziu resultado matematico <divergent>

> intg(u^2, u, 0, inf)ausente: o motor nao produziu resultado matematico <divergent>

> intg(exp(-x^2), x, 0, oo)[exato] <closed> 1/2 * pi^(1/2)

> intg(1/(x^2 + 1), x, 0, oo)[exato] <closed> 1/2 * pi

> intg(1/(1 + u^2), u, 0, oo)[exato] <closed> 1/2 * pi

> intg(exp(-u^2), u, -oo, oo)[exato] <closed> pi^(1/2)

> intg(exp(-u^2), u, -inf, inf)[exato] <closed> pi^(1/2)

> intg(exp(-x), x, 0, oo)[exato] <closed> 1

> intg(exp(x), x, 0, oo)ausente: o motor nao produziu resultado matematico <divergent>

> intg(exp(x), x, 0, inf)ausente: o motor nao produziu resultado matematico <divergent>
```

The three outcomes for an infinite bound are `<closed>`
(convergent, with the limit evaluated), `ausente ... <divergent>`
(the integral diverges and there is no number to print), and
`recusado` (the engine has no verified route to the limit, as
with `sin(x)` over `[0, oo]`, where the antiderivative is
bounded but oscillatory):

```text
> intg(sin(x), x, 0, inf)recusado: operacao nao suportada pelo motor

> intg(cos(x), x, 0, inf)recusado: operacao nao suportada pelo motor

> intg(exp(x^2), x, 0, oo)recusado: operacao nao suportada pelo motor

> intg(sin(x), x, 0, oo)recusado: operacao nao suportada pelo motor
```

Finite poles inside the interval are `ausente ... <divergent>`
when the singularity is one-sided, and a special status when
the interval straddles a symmetric pole:

```text
> intg(1/x, x, 0, 1)ausente: o motor nao produziu resultado matematico <divergent>

> intg(1/x, x, 1, oo)ausente: o motor nao produziu resultado matematico <divergent>

> intg(1/x, x, -1, 1)[estado-desconhecido] <principal-value-only> 0

> intg(cos(x)/x, x, 0, 1)ausente: o motor nao produziu resultado matematico <divergent>

> intg(1/(x^2 - 1), x, 0, 2)ausente: o motor nao produziu resultado matematico <divergent>
```

The `<principal-value-only>` answer `0` for `[-1, 1]` is
explicitly *not* `<closed>`: it is the symmetric (Cauchy
principal value) of a divergent integral, and the status says
so. Quote it with its status, not as if it were an ordinary
closed integral.

### 5.7.3 `<estado-desconhecido>` and formal substitution

Some definite integrals with symbolic bounds are answered by
substituting the bounds into the antiderivative anyway, but
flagged as unverified on the interval:

```text
> intg(log(u), u, 0, x)[estado-desconhecido] <formal_substitution> log(x) * x - x
condicoes:
dominio_real_nao_provedo (substituicao formal; o integrando pode nao ser real na faixa)

> intg(exp(a * x), x, 0, 1)[estado-desconhecido] <formal_substitution> a^(-1) * exp(a) - a^(-1)
condicoes:
dominio_real_nao_provedo (substituicao formal; o integrando pode nao ser real na faixa)

> intg(sin(u), u, 0, pi)[exato] <closed> 2
```

The conditions block here is Portuguese and different in kind:
`dominio_real_nao_provedo (substituicao formal; o integrando pode nao ser real na faixa)`
— "real domain not proven (formal substitution; the integrand
may not be real on the range)". Contrast `intg(u^2, u, 0, x)`,
which is `<closed>`: the engine proves realness for the
polynomial case and substitutes formally only when it cannot.
And the pole case `intg(1/u, u, 0, x)` does not even get formal
substitution:

```text
> intg(1/u, u, 0, x)recusado: operacao nao suportada pelo motor <symbolic_bounds_not_rational>
```

That refusal tag, `<symbolic_bounds_not_rational>`, is not
tied to poles: formal substitution is still given for
singular integrands with other symbolic bounds, and the
pole-free `intg(u^2, u, 0, u)` is refused for a different
reason — the upper bound is the dummy itself (§5.7.1):

```text
> intg(1/u, u, a, b)[estado-desconhecido] <formal_substitution> log(abs(b)) - log(abs(a))
condicoes:
dominio_real_nao_provedo (substituicao formal; o integrando pode nao ser real na faixa)

> intg(1/(u-1), u, 0, x)[estado-desconhecido] <formal_substitution> log(abs(-1 + x)) - log(abs(-1))
condicoes:
dominio_real_nao_provedo (substituicao formal; o integrando pode nao ser real na faixa)
```

Describe the tag empirically, then: lower bound `0` with a
symbolic upper bound for certain singular integrands (such as
`1/u`), and a bound equal to the dummy variable. It is not
the only bound-related refusal in the chapter — the
ranges-list forms of §5.10 have their own shape tags.

## 5.8 Special functions: Si, Ci, Ei, Erfi, erf, and Lambert W

The catalog contains the special functions `si`, `ci`, `ei`,
`erf`, `erfi`, and `W` (capital `W` only). Their derivatives
are known to the engine — Chapter 4's `diff` gives them in one
line each — and that is what makes several of them usable as
antiderivatives:

```text
> diff(si(x), x)[exato] sin(x) * x^(-1)

> diff(ci(x), x)[exato] cos(x) * x^(-1)

> diff(ei(x), x)[exato] exp(x) * x^(-1)

> diff(erf(x), x)[exato] 2 * pi^(-1/2) * exp(-x^2)

> diff(erfi(x), x)[exato] 2 * pi^(-1/2) * exp(x^2)

> diff(W(x), x)[exato] W(x) * x^(-1) * (1 + W(x))^(-1)
```

The integral rows that use them are narrower than the
derivative rows. Documenting them honestly — including the
one that does not exist — is the point of this section.

### 5.8.1 Sine and cosine integrals: Si and Ci

`sin(x)/x` and `cos(x)/x` integrate to `si(x)` and `ci(x)`,
with the usual `nonzero(x)` condition:

```text
> intg(sin(x)/x, x)[exato] <closed> si(x) + C
condicoes:
nonzero(x)

> intg(cos(x)/x, x)[exato] <closed> ci(x) + C
condicoes:
nonzero(x)

> intg(sin(x)/x, x, 0, 1)[exato] <closed> si(1)

> intg(cos(x)/x, x, 1, 2)[exato] <closed> ci(2) - ci(1)
```

The definite form `si(1)` for `[0, 1]` is the limit value:
`si(x)` as printed tends to `0` at `0`, and the engine prints
just the upper term, as it does for `W` in §5.8.4. Scaling
the argument closes when the denominator carries the same
numeric scale, and refuses when it does not:

```text
> intg(sin(2 * x)/(2 * x), x)[exato] <closed> 1/2 * si(2 * x) + C
condicoes:
nonzero(x)

> intg(cos(2 * x)/(2 * x), x)[exato] <closed> 1/2 * ci(2 * x) + C
condicoes:
nonzero(x)

> intg(sin(x/2)/(x/2), x)[exato] <closed> 2 * si(1/2 * x) + C
condicoes:
nonzero(x)

> intg(sin(2 * x)/x, x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(sin(x/2)/x, x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(2 * sin(x)/x, x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(sin(x)/(2 * x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(cos(2 * x)/x, x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(sin(pi * x)/(pi * x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>
```

Matched numeric scales `sin(k*x)/(k*x)` close; unmatched or
symbolic (`pi`) scales refuse.

The substitution `sin(exp(x))` *does* close, through the same
Si row with `exp(x)` in place of `x`:

```text
> intg(sin(exp(x)), x)[exato] <closed> si(exp(x)) + C

> intg(cos(exp(x)), x)[exato] <closed> ci(exp(x)) + C

> intg(sin(exp(x)), x, 0, 1)[exato] <closed> si(e) - si(1)

> intg(sin(exp(2 * x)), x)[exato] <closed> 1/2 * si(exp(2 * x)) + C
```

And `si` and `ci` themselves, as integrands, are refused:
integrating a special function does not compose with itself
here.

```text
> intg(si(x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(ci(x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>
```

Definite Si over `[0, pi]` is formal substitution for the
`sin(u)/u` integrand (the bare `sin(u)` integral over the
same interval is the closed `2` already given in §5.4):

```text
> intg(sin(u)/u, u, 0, pi)[estado-desconhecido] <formal_substitution> si(pi)
condicoes:
dominio_real_nao_provedo (substituicao formal; o integrando pode nao ser real na faixa)

> intg(sin(u), u, 0, pi)[exato] <closed> 2
```

### 5.8.2 The exponential integral Ei: a derivative without an integral row

`ei(x)` is a perfectly good catalog function: `ei(1)` prints
as `ei(1)`, `numv(ei(1))` approximates it, and its derivative
is `exp(x)/x`. But in this build, `intg(exp(x)/x, x)` — the
integral that the derivative suggests — is refused, in every
spelling tried, and `intg(ei(x), x)` is refused as well:

```text
> intg(exp(x)/x, x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(exp(x) * x^(-1), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(x^(-1) * exp(x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(exp(2 * x)/x, x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(exp(x)/(2 * x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(exp(x)/x, x, 1, 2)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(ei(x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> ei(1)[exato] ei(1)

> numv(ei(1))[aproximado] 1.895118 ± 0.000001
```

Do not write `intg(exp(x)/x, x) = ei(x) + C` in this book: the
binary does not print it. The numeric value of the definite
integral over `[1, 2]` is available from `n_integrate`
(§5.9.1), but the symbolic row is absent. This is the
sharpest example in the chapter of "the derivative exists, the
integral row does not".

### 5.8.3 The Gaussian: `erf` and `erfi`

The non-elementary Gaussian integrals close through `erf`
(negative square) and `erfi` (positive square):

```text
> intg(exp(-x^2), x)[exato] <closed> 1/2 * pi^(1/2) * erf(x) + C

> intg(exp(x^2), x)[exato] <closed> 1/2 * pi^(1/2) * erfi(x) + C

> intg(exp(-2 * x^2), x)[exato] <closed> 1/2 * pi^(1/2) * 2^(-1/2) * erf(2^(1/2) * x) + C

> intg(exp(-x^2/2), x)[exato] <closed> 1/2 * pi^(1/2) * (1/2)^(-1/2) * erf((1/2)^(1/2) * x) + C

> intg(exp(-x^2), x, 0, 1)[exato] <closed> 1/2 * pi^(1/2) * erf(1)

> intg(exp(x^2), x, 0, 1)[exato] <closed> 1/2 * pi^(1/2) * erfi(1)

> intg(exp(-x^2), x, 0, oo)[exato] <closed> 1/2 * pi^(1/2)

> intg(exp(-x^2), x, -oo, oo)[exato] <closed> pi^(1/2)

> intg(exp(-(x+1)^2), x)[exato] <closed> 1/2 * pi^(1/2) * erf(1 + x) + C

> intg(exp(-a * x^2), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(exp(-pi * x^2), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>
```

A shifted Gaussian closes (with the shift carried into
`erf`); a symbolic or `pi` coefficient of `x^2` refuses.

The definite value `1/2 * pi^(1/2) * erf(1)` is left symbolic;
its decimal approximation is a separate step:

```text
> numv(erf(1))[aproximado] 0.842701 ± 0.000001

> numv(intg(exp(-x^2), x, 0, 1))[aproximado] <machine-approximation> 0.746824 ± 0.000001
condicoes:
metodo:produto_valores_parciais
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=6.8e-16
```

`erf` and `erfi` as integrands integrate by parts, but the
scaling is selective — numeric (rational/decimal) scalings
close, symbolic scalings (`pi`, `e`, `a`, `sqrt(2)`) refuse:

```text
> intg(erf(x), x)[exato] <closed> erf(x) * x + exp(-x^2) * pi^(-1/2) + C

> intg(erf(2 * x), x)[exato] <closed> 1/2 * (2 * erf(2 * x) * x + exp(-(2 * x)^2) * pi^(-1/2)) + C

> intg(erfi(x), x)[exato] <closed> erfi(x) * x - exp(x^2) * pi^(-1/2) + C

> intg(erfi(2 * x), x)[exato] <closed> 1/2 * (2 * erfi(2 * x) * x - exp((2 * x)^2) * pi^(-1/2)) + C

> intg(erf(pi * x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(erf(e * x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(erf(999 * x), x)[exato] <closed> 1/999 * (999 * erf(999 * x) * x + exp(-(999 * x)^2) * pi^(-1/2)) + C

> intg(erf(3 * x), x)[exato] <closed> 1/3 * (3 * erf(3 * x) * x + exp(-(3 * x)^2) * pi^(-1/2)) + C

> intg(erf(1/2 * x), x)[exato] <closed> 2 * (1/2 * erf(1/2 * x) * x + exp(-(1/2 * x)^2) * pi^(-1/2)) + C

> intg(erf(-2 * x), x)[exato] <closed> -1/2 * (-2 * erf(-2 * x) * x + exp(-(-2 * x)^2) * pi^(-1/2)) + C

> intg(erf(1.5 * x), x)[exato] <closed> 2/3 * (3/2 * erf(3/2 * x) * x + exp(-(3/2 * x)^2) * pi^(-1/2)) + C

> intg(erfi(3 * x), x)[exato] <closed> 1/3 * (3 * erfi(3 * x) * x - exp((3 * x)^2) * pi^(-1/2)) + C

> intg(erf(a * x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(erf(sqrt(2) * x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(erf(2 * pi * x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(erf(pi/2 * x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(erf(x), x, 0, 1)[exato] <closed> erf(1) + exp(-1) * pi^(-1/2) - pi^(-1/2)

> intg(erfi(x), x, 0, 1)[exato] <closed> erfi(1) - e * pi^(-1/2) + pi^(-1/2)
```

The observed rule is numeric versus symbolic, not
"integer versus `pi`/`e`": `3`, `1/2`, `-2`, `1.5`, and
`999` close, while `pi`, `e`, `a`, `sqrt(2)`, `2 * pi`, and
`pi/2` refuse. Try the scaling you need; if it refuses, the
refusal is the answer this build gives.

### 5.8.4 Lambert W

Lambert's function is spelled `W(x)` — capital `W`, no
underscore. `lambert(x)`, `lambert_w(x)`, and `w(x)` are
unknown names, not aliases:

```text
> intg(W(x), x)[exato] <closed> x * W(x)^(-1) * (1 + W(x)^2 - W(x)) + C

> intg(W(2 * x), x)[exato] <closed> x * W(2 * x)^(-1) * (1 + W(2 * x)^2 - W(2 * x)) + C

> intg(lambert(x), x)erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> intg(lambert_w(x), x)erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> W(1)[exato] W(1)

> W(0)[exato] 0
```

The definite form drops the lower term at `0`, since
`W(0) = 0`:

```text
> intg(W(x), x, 0, 1)[exato] <closed> W(1)^(-1) * (1 + W(1)^2 - W(1))

> intg(W(x), x, 1, 2)[exato] <closed> 2 * W(2)^(-1) * (1 + W(2)^2 - W(2)) - W(1)^(-1) * (1 + W(1)^2 - W(1))
```

Other W-integrals are refused:

```text
> intg(1/W(x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(x * W(x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(W(x)^2, x)recusado: operacao nao suportada pelo motor <no_verified_primitive>
```

The W antiderivative is also the hardest to verify by
differentiating back (§5.11): `diff` of the printed primitive
expands into a long, unsimplified expression. That is a
printing property of the derivative engine, not evidence that
the integral is wrong — but it does mean the usual
"differentiate it back" check is not as clean here as for
`x^2` or `sin(x)`.

## 5.9 How definite values are presented: exact fractions

Definite integrals print rational results as fractions in the
default format. The first block shows the familiar cases:

```text
> intg(x, x, 0, 1)[exato] <closed> 1/2

> intg(x^3, x, 0, 1)[exato] <closed> 1/4

> intg(x^4, x, 0, 1)[exato] <closed> 1/5

> intg(x^3, x, 1, 2)[exato] <closed> 15/4

> intg(x, x, 0, 3)[exato] <closed> 9/2

> intg(x^3, x, 0, 3)[exato] <closed> 81/4

> intg(1/10, x, 0, 1)[exato] <closed> 0.1

> intg(1/100, x, 0, 1)[exato] <closed> 0.01
```

The second block shows the same fraction form for denominators
that a two-decimal rule used to round — thirds, sixths,
sevenths, eighths, and the like:

```text
> intg(x^2, x, 0, 1)[exato] <closed> 1/3

> intg(x^2, x, 0, 2)[exato] <closed> 8/3

> intg(x^2, x, 0, 10)[exato] <closed> 1000/3

> intg(x^2, x, 0, 4)[exato] <closed> 64/3

> intg(x^2, x, 0, 1/2)[exato] <closed> 1/24

> intg(x^2, x, 0, 1/3)[exato] <closed> 1/81

> intg(x^5, x, 0, 1)[exato] <closed> 1/6

> intg(x^6, x, 0, 1)[exato] <closed> 1/7

> intg(1/6, x, 0, 1)[exato] <closed> 1/6

> intg(1/7, x, 0, 1)[exato] <closed> 1/7

> intg(1/8, x, 0, 1)[exato] <closed> 1/8

> intg(3/8, x, 0, 1)[exato] <closed> 3/8

> intg(1/16, x, 0, 1)[exato] <closed> 1/16
```

This is a property of the *printer*, not of `intg`: the same
fractions typed as bare arithmetic print the same way.

```text
> 1/3[exato] 1/3

> 1/6[exato] 1/6

> 1/8[exato] 1/8

> 1/10[exato] 0.1

> 1/12[exato] 1/12

> 1/2[exato] 1/2
```

The only decimals in these examples are the decimal-preserving
cases `1/10` → `0.1` and `1/100` → `0.01` (in the second block);
a typed decimal literal such as `0.33` is likewise preserved.
Every other rational prints as a fraction. What matters
operationally is:

1. the tag remains `[exato]` in both cases — `1/3` is the
exact rational, printed as a fraction, not `0.33` and not a
numerical approximation;
2. the presentation loses no information for small values:
`intg(x^2, x, 0, 1/8)` prints `1/1536` and `intg(x^2, x, 0, 1/5)`
prints `1/375` — neither is printed as `0.00`;
3. `precision` does not change it. Setting `precision 10`
(or `precision 2`) leaves `intg(x^2, x, 0, 1)` printing
`1/3`; `precision` governs `numv` without explicit
digits, not the exact printer.

`format canonical` prints the same fractions for these
integrals:

```text
> format canonical

> intg(x^2, x, 0, 1)[exato] <closed> 1/3

> intg(x^2, x, 0, 2)[exato] <closed> 8/3

> intg(x^2, x, 0, 10)[exato] <closed> 1000/3

> intg(x^5, x, 0, 1)[exato] <closed> 1/6

> intg(x^2, x, 0, 1/2)[exato] <closed> 1/24
```

`format linear`, `format pretty`, `format 2d`, and
`format standard` all print the same fraction as the default
format — `intg(x^2, x, 0, 1)` prints `1/3` in every one of
them, including `canonical`. So: in the default session,
quote `1/3` as printed; no format switch is needed to recover
the exact rational. `eval` and `simplify` of a definite
result keep the fraction (`eval(intg(x^2, x, 0, 1))` prints
`1/3`), while `numv` gives a genuine approximation, with the
`[aproximado]` tag and a conditions block:

```text
> numv(intg(x^2, x, 0, 1))[aproximado] <machine-approximation> 0.333333 ± 0.000001
condicoes:
metodo:folha_exata
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00
```

The distinction to keep: `[exato] <closed> 1/3` (exact
rational, printed as a fraction) versus
`[aproximado] 0.333333 ± 0.000001` (a computed approximation,
no `~` prefix). Multi-range integrals (§5.10) print in the
same fraction style — `1/8`, `1/4`, `1/15`.

### 5.9.1 What `n_integrate` is for, and what it is not

`n_integrate(f, x, a, b)` is the numeric counterpart. It
answers integrals that `intg` refuses, with the
`[aproximado] <converged>` tag and a conditions block.
Non-integral results answer in two decimal places, but
integer-valued results print without decimals (`2`, `1`):

```text
> n_integrate(exp(-x^2), x, 0, 1)[aproximado] <converged> 0.75
condicoes:
aviso:goal-above-working-precision

> n_integrate(sin(x^2), x, 0, 1)[aproximado] <converged> 0.31
condicoes:
aviso:goal-above-working-precision

> n_integrate(x^2, x, 0, 1)[aproximado] <converged> 0.33
condicoes:
aviso:goal-above-working-precision

> n_integrate(exp(x)/x, x, 1, 2)[aproximado] <converged> 3.06
condicoes:
aviso:goal-above-working-precision

> n_integrate(sin(x), x, 0, pi)[aproximado] <converged> 2.00
condicoes:
aviso:goal-above-working-precision
  aviso:boundary-digitized

> n_integrate(x, x, 0, 2)[aproximado] <converged> 2
condicoes:
aviso:goal-above-working-precision

> n_integrate(1, x, 0, 1)[aproximado] <converged> 1
condicoes:
aviso:goal-above-working-precision
```

The `sin(x^2)` and `exp(x)/x` values above are ones `intg`
refuses symbolically; `n_integrate` supplies the number, not
a formula. Its limits are the mirror image of `intg`'s:
symbolic bounds and infinite bounds are refused, and a pole
inside the interval is an invalid argument. Reversed bounds,
a negative upper bound, and `2 * pi` (unlike `pi`) are also
refused with `<not-supported>`:

```text
> n_integrate(u^2, u, 0, x)recusado: operacao nao suportada pelo motor <not-supported>

> n_integrate(exp(-x^2), x, 0, oo)recusado: operacao nao suportada pelo motor <not-supported>

> n_integrate(1/x, x, 0, 1)recusado: entrada invalida para esta operacao <invalid-argument>

> n_integrate(x^2, x, 1, 0)recusado: operacao nao suportada pelo motor <not-supported>

> n_integrate(x, x, 0, -1)recusado: operacao nao suportada pelo motor <not-supported>

> n_integrate(x, x, 0, 2 * pi)recusado: operacao nao suportada pelo motor <not-supported>

> n_integrate(x, x, 0, pi)[aproximado] <converged> 4.93
condicoes:
aviso:goal-above-working-precision
  aviso:boundary-digitized
```

Rule of thumb: use `intg` when you want the antiderivative
or a closed form; use `n_integrate` when you want a
number (two-decimal for non-integral values) and `intg`
refused; use `numv` on a closed `intg`
result when you want a more precise decimal of a value you
already know exactly.

## 5.10 Iterated integrals: the ranges-list form

Beyond `intg(f, x, a, b)`, `intg` accepts a list of ranges,
each of the form `[variable, lower, upper]`, and integrates
successively, innermost range last in the list:

```text
> intg(x * y, [x, 0, 1], [y, 0, x])[exato] <closed> 1/8

> intg(x * y, [x, 0, 1], [y, 0, 1])[exato] <closed> 1/4

> intg(x * y, x, [0, 1], y, [0, x])[exato] <closed> 1/8

> intg(x * y^2, [x, 0, 1], [y, 0, x])[exato] <closed> 1/15

> intg(x * y * z, [z, 0, 1], [y, 0, 1], [x, 0, y])[exato] <closed> 1/16

> intg(x + y, [x, 0, 1], [y, 0, 1])[exato] <closed> 1

> intg(1, [x, 0, 1], [y, 0, 1])[exato] <closed> 1

> intg(x, [x, 0, 1])[exato] <closed> 1/2

> intg(x^2, [x, 0, 1])[exato] <closed> 1/3
```

Two forms are equivalent *only when used uniformly*: the
bracketed triple `[y, 0, x]` and the pair form `y, [0, x]`.
Mixing them refuses. The first range in the list is the
outermost integral; a bound may depend on a variable
integrated earlier (outer) in the list, as `[y, 0, x]`
depends on `x`. The results print as exact fractions, as
ordinary definite integrals do — `1/8`, `1/4`, `1/15`:

```text
> intg(x * y, [x, 0, 1], y, [0, x])recusado: entrada invalida para esta operacao <intg_range_shape_invalid>

> intg(x * y, x, [0, 1], [y, 0, x])recusado: entrada invalida para esta operacao <intg_range_shape_invalid>
```

When the integrand does not depend on the range variable,
the range form gives `<estado-desconhecido>`
`<formal_substitution>`: the (constant) integrand, unintegrated:

```text
> intg(x, [y, 0, 1])[estado-desconhecido] <formal_substitution> x
condicoes:
dominio_real_nao_provedo (substituicao formal; o integrando pode nao ser real na faixa)

> intg(y, [x, 0, 1])[estado-desconhecido] <formal_substitution> y
condicoes:
dominio_real_nao_provedo (substituicao formal; o integrando pode nao ser real na faixa)
```

Order matters, and the engine checks it:

```text
> intg(x * y, [y, 0, x], [x, 0, 1])recusado: operacao nao suportada pelo motor <iter_range_inverted>

> intg(x * y, [x, 0, 1], [x, 0, 2])recusado: entrada invalida para esta operacao <duplicate_range_variable>

> intg(x * y, [x, 0])recusado: entrada invalida para esta operacao <intg_range_shape_invalid>

> intg(x * y, x, [0, 1], [y, 0, x])recusado: entrada invalida para esta operacao <intg_range_shape_invalid>

> intg(x * y, [x, 0, 1], [y, 0, 2])[exato] <closed> 1
```

A single range `[y, 1, x]` also goes through the formal
substitution path when the integrand is `log(y)`:

```text
> intg(log(y), [y, 1, x])[estado-desconhecido] <formal_substitution> 1 + log(x) * x - x
condicoes:
dominio_real_nao_provedo (substituicao formal; o integrando pode nao ser real na faixa)
```

`eval` of a ranges-list integral strips the `<closed>`
status, leaving the bare value:

```text
> eval(intg(x * y, [x, 0, 1], [y, 0, x]))[exato] 1/8
```

**Under the hood (C++ API).** All three shapes — indefinite,
single definite, and iterated — are dispatched by one library
entry point, `integrate_call(IntegrateCall)`: an empty `ranges`
list means indefinite, one range means definite, and more than
one means iterated. The REPL forms above only build the
`IntegrateCall`; the indefinite/definite/iterated decision lives
in the library, not in the front end.

## 5.11 The Fundamental Theorem in this REPL

The two halves of integration and differentiation meet in
three ways: differentiating a definite integral with respect
to its upper bound, testing an antiderivative with `eq`, and
solving equations built from integrals. All three work, and
all three are worth doing when you are not sure an answer is
right.

Differentiating with respect to the upper bound recovers
the integrand, with the dummy variable replaced by the bound
variable:

```text
> diff(intg(u^2, u, 0, x), x)[exato] x^2

> diff(intg(sin(u), u, 0, x), x)[exato] sin(x)

> diff(intg(exp(u), u, 0, x), x)[exato] exp(x)

> intg(sin(u), u, 0, x)[exato] <closed> 1 - cos(x)

> diff(intg(sin(x), x), x)[exato] sin(x)

> diff(intg(x^2, x), x)[exato] x^2
```

Note the last two lines: differentiating an *indefinite*
integral also recovers the integrand, with the `+ C`
differentiating away. This is the check used below for
`1/x`, `sin(x)/x`, and `exp(-x^2)`:

```text
> intg(x^2 + 3 * x + 1, x)[exato] <closed> 1/3 * x^3 + 3/2 * x^2 + x + C

> diff(intg(x^2 + 3 * x + 1, x), x)[exato] x^2 + 3 * x + 1

> diff(intg(1/x, x), x)[exato] x^(-1)

> diff(intg(sin(x)/x, x), x)[exato] sin(x) * x^(-1)

> diff(intg(exp(-x^2), x), x)[exato] pi^(1/2) * pi^(-1/2) * exp(-x^2)
```

The Gaussian check returns `exp(-x^2)` times
`pi^(1/2) * pi^(-1/2)` — unsimplified, but recognisably
`1 * exp(-x^2)`. The engine verifies its primitives; it
does not always tidy the verification. `eq` decides
antiderivative claims directly:

```text
> eq(intg(exp(u), u, 0, x), exp(x) - 1)[exato] <decidido> verdadeiro

> eq(intg(sin(u), u, 0, x), 1 - cos(x))[exato] <decidido> verdadeiro

> eq(intg(u^2, u, 0, x), 1/3 * x^3)[exato] <decidido> verdadeiro

> eq(diff(intg(sin(u), u, 0, x), x), sin(x))[exato] <decidido> verdadeiro
```

And `solve` can invert a definite integral:

```text
> solve(intg(u, u, 0, x) == 2, x)[exato] <complete> resultados:
1) x=-2
2) x=2

> solve(intg(u^2, u, 0, x) == 9, x)[exato] <complete> resultados:
1) x=3
2) x=(-3 + 3 * 3^(1/2) * I) * 1/2
3) x=(-3 - 3 * 3^(1/2) * I) * 1/2

> solve(intg(sin(u), u, 0, x) == 1, x)[exato] <complete> resultados:
1) x=1/2 * pi + 2 * pi * k
2) x=-1/2 * pi + 2 * pi * k
condicoes:
integer(k)
```

Declared functions, by contrast, do not participate: the
engine will not integrate an unknown function, and will not
differentiate it beyond the formal `derivative(f,list(1))`
form (Chapter 4):

```text
> f = function(x)declared: f = function(x)

> intg(f(x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(x + f(x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> diff(f(x), x)[exato] derivative(f,list(1))
```

Bindings, on the other hand, *do* participate: a value bound
to a name is substituted into the integrand before
integration, including a value that was itself a derivative
(Chapter 4, §4.1):

```text
> a = D(D(u * x^3, x), u)[exato] 3 * x^2

> intg(a * x - b, x)[exato] <closed> 3/4 * x^4 - b * x + C

> intg(a - b, x)[exato] <closed> x^3 - b * x + C
```

## 5.12 Refusals: what `intg` will not do

Refusals are information. They do not come in one of three
shapes: the common forms below are joined by untagged
refusals and by several other named tags, and they mean
different things:

* `recusado: operacao nao suportada pelo motor
  <no_verified_primitive>` — the engine has no verified
  primitive for this integrand. The overwhelming majority of
  refusals in this chapter have this tag.
* `ausente: o motor nao produziu resultado matematico
  <divergent>` — there is no finite result; the integral
  diverges. This is a mathematical report, not a refusal.
* `recusado: ... <symbolic_bounds_not_rational>` — a
  bounds problem (§5.7.1, §5.7.3): a bound equal to the
  dummy, or certain symbolic-bound cases.
* Untagged `recusado: operacao nao suportada pelo motor`
  (no angle-bracket tag), e.g. `intg(sin(x), x, 0, oo)` and
  `intg(1/sin(x), x, 0, 1)`.
* Other named tags, e.g. `<closed_form_not_certified>`
  (`intg(coth(x), x, 0, 1)`), `<quadratic_sign_undetermined>`
  (`intg(1/(x*x+a), x)`), and the `n_integrate` / ranges tags
  `<not-supported>`, `<invalid-argument>`,
  `<intg_range_shape_invalid>`, `<duplicate_range_variable>`,
  and `<iter_range_inverted>` (§5.9.1, §5.10).

The non-elementary integrals are the classic
`<no_verified_primitive>` cases. `sin(x^2)` and `cos(x^2)`
(Fresnel-type integrals, with no Fresnel functions in the
catalog) refuse, in both indefinite and definite form:

```text
> intg(sin(x^2), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(cos(x^2), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(sin(x^2), x, 0, 1)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(sin(1/x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(x^x, x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(log(sin(x)), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(exp(sin(x)), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>
```

The Gaussian reminder belongs here too, because it is the
refusal a reader is most likely to misread as "Gaussian
integrals are non-elementary, full stop". The mathematics is
non-elementary; the engine's answer depends on the spelling
and on the special-function row it has:

```text
> intg(exp(x^2), x)[exato] <closed> 1/2 * pi^(1/2) * erfi(x) + C

> intg(exp(-x^2), x)[exato] <closed> 1/2 * pi^(1/2) * erf(x) + C

> intg(e^(-x^2), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(e^(x^2), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>
```

Discrete, discontinuous, and special functions as integrands
refuse uniformly:

```text
> intg(abs(x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(sign(x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(floor(x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(gamma(x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(si(x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(ei(x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(ci(x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(csch(x), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(1/(x * exp(x)), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>
```

And the Ei row is absent entirely (§5.8.2):

```text
> intg(exp(x)/x, x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(exp(x)/x, x, 1, 2)recusado: operacao nao suportada pelo motor <no_verified_primitive>
```

Malformed calls are reported before any mathematics:

```text
> intg(x, x, 0)recusado: entrada invalida para esta operacao

> intg(x, 0, 1)recusado: entrada invalida para esta operacao

> intg(x, x, 0, 1, 2)recusado: entrada invalida para esta operacao

> intg(unknownfn(x), x)erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products
```

When an integral refuses, the available fallbacks are, in
order: `n_integrate` for a number (§5.9.1);
`numv` on a closed form you already have; and, for
`exp(x)/x` specifically, the fact that `ei(x)` exists as a
catalog function whose derivative is `exp(x)/x` — but do
not print the integral as `ei(x) + C`, because this build
does not. A refusal is the engine's answer; record it as
such, with its tag.

## 5.13 A worked session

Putting the pieces together — indefinite, conditions,
definite, exact-fraction presentation, canonical, and a refusal —
in one session:

```text
sm-ui 0.1 (rev a358a6d8) | nucleo C99 puro | catalogo confirmado: 174 funcs, 3 consts | digite ':help'

> intg(x^2 + 3 * x + 1, x)[exato] <closed> 1/3 * x^3 + 3/2 * x^2 + x + C

> intg(1/(x^2 - 1), x)[exato] <closed> 1/2 * log(abs(-1 + x)) - 1/2 * log(abs(1 + x)) + C
condicoes:
x != 1, x != -1

> intg(sin(x)/x, x)[exato] <closed> si(x) + C
condicoes:
nonzero(x)

> intg(exp(-x^2), x, 0, 1)[exato] <closed> 1/2 * pi^(1/2) * erf(1)

> intg(x^2, x, 0, 1)[exato] <closed> 1/3

> intg(sin(x^2), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> n_integrate(sin(x^2), x, 0, 1)[aproximado] <converged> 0.31
condicoes:
aviso:goal-above-working-precision

> intg(sin(x), x, 0, pi)[exato] <closed> 2

> intg(e^(-x^2), x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(exp(-x^2), x)[exato] <closed> 1/2 * pi^(1/2) * erf(x) + C

> 

> 

> 
```

Every line in this session is a captured output, not an
illustration: the exact fraction `1/3` for
`intg(x^2, x, 0, 1)`, the `si` and `erf` rows, the
`condicoes:` blocks, the refusal, and its numeric fallback.
If `format canonical` had been issued before the
`intg(x^2, x, 0, 1)` line, that line would still have printed
`1/3` — the fraction is the default presentation, not a
canonical-only escape hatch.

## 5.14 Summary

* `intg(f, x)` gives an antiderivative plus `+ C`; `intg(f, x, a, b)`
  gives a value. Successful results carry `[exato] <closed>`;
  definite results never carry `C`.
* Conditions follow as a `condicoes:` block: `nonzero(...)` for
  factors that must not vanish, `x != <value>` for poles. The
  block is part of the answer; do not complete it by analogy.
  Definite `<closed>` results print no block in the
  captures; definite `<estado-desconhecido>`
  `<formal_substitution>` results append the Portuguese
  block.
* Polynomials and powers use the general power rule,
  including `x^(-1) -> log(abs(x)) + C` and symbolic exponents.
  Trig, hyperbolic, exponential, and `a^x` rows are exact and
  scaled by reciprocals. Rational functions give
  `log(abs(...))` differences and `arctan(...)` forms.
* Special functions appear both as antiderivatives
  (`sin(x)/x -> si(x)`, `cos(x)/x -> ci(x)`,
  `exp(-x^2) -> erf`, `exp(x^2) -> erfi`) and, for
  `erf`/`erfi`/`W`, as integrands (`intg(erf(x), x)`,
  `intg(W(x), x)` close; §5.8.3, §5.8.4). `Ei` is the
  exception: `diff(ei(x), x)` is `exp(x)/x`, but
  `intg(exp(x)/x, x)` refuses.
* Definite integrals substitute the antiderivative at the
  bounds, accept symbolic bounds and reversed bounds, and
  accept `oo`/`inf`. The outcomes include `<closed>`,
  `ausente ... <divergent>`, `recusado`, and
  `<estado-desconhecido> <formal_substitution>` (e.g.
  `intg(log(u), u, 0, x)`; §5.7.3). The spelling
  `e^(-x^2)` refuses where `exp(-x^2)` closes.
* In the default format, rational definite results print as
  exact fractions (`1/3`, `8/3`, `1/24`) — not two-decimal
  values. Decimal-preserving cases such as `1/10` → `0.1`
  are the exception. `format canonical` prints the same
  fractions here; `precision` does not affect this.
  `n_integrate`
  is the numeric command, for numbers `intg` will not
  symbolically produce.
* Iterated integrals use ranges: `intg(f, [x, a, b], [y, c, d])`,
  outer range first. Malformed ranges refuse with
  `<intg_range_shape_invalid>`, `<duplicate_range_variable>`,
  or `<iter_range_inverted>`.
* Verify with the Fundamental Theorem: `diff(intg(u^2, u, 0, x), x)`
  is `x^2`, and `eq` and `solve` accept integrals as inputs.
  Refusals with `<no_verified_primitive>` mean "no verified
  primitive in this build" — record the tag, and use
  `n_integrate` only when a number, not a formula, is enough.

### Quick reference

```text
intg(f, x)                indefinite: <closed> ... + C
intg(f, x, a, b)          definite: <closed> value (no C)
intg(f, [x, a, b], ...)   iterated: outer range first
n_integrate(f, x, a, b)   numeric: [aproximado] <converged> 0.33 style
numv(intg(...))           decimal approximation of a closed result
diff(intg(f, u, a, x), x) = f(x)     (Fundamental Theorem check)
format canonical          tree form (mul/add/pow) instead of infix
```

The next chapter takes up limits, which complete the picture
`intg` starts: improper integrals, principal values, and the
limits of the special functions that appear as antiderivatives
here.
