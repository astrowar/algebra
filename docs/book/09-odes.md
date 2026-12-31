# Chapter 9 — Ordinary Differential Equations

> *The symmath REPL (`smu_adapter`) — REPL syntax only. Every example in this
> chapter was captured by running the existing binary
> (`printf '...' | timeout 10 ./build/ui/smu_adapter`); nothing was built
> and no C++ API is used anywhere in this chapter.*

---

An ordinary differential equation asks for a function, not a number.
The REPL answers that request in one of two dialects, and the whole
chapter is the story of when each dialect is used and what each one
promises:

- **The equation form** writes the equation the way it is usually
  written on paper, with `D(y,x,n)` for the $n$-th derivative of $y$
  with respect to $x$, and asks `dsolve` to solve it:
  `dsolve(D(y,x,2)+y==0, y)`. The engine recognises the *shape* of
  the equation — constant coefficients, a first-order linear
  equation, a separable equation, a Cauchy–Euler equation, a Bessel
  or Hermite equation — and reports which shape it used in an
  angle-bracket status: `<constcoef>`, `<direct>`, `<linear>`,
  `<separable>`, `<cauchy-euler>`, `<special-ode>`, and so on.
- **The class form** names the shape in advance and supplies its
  coefficients directly, without writing an equation at all:
  `dsolve(direct, x, 2)`, `dsolve(linear, 2/x, x^2)`,
  `dsolve(constcoef, [1,0,1], 0)`, `dsolve(exact, 2*x+y, 2*y+x)`,
  `dsolve(homog, (v^2+1)/v)`, `dsolve(bernoulli, 1/x, -x^2, 2)`.
  Class-form answers are always tagged `<generic>`: the engine did
  what the class asked, and the tag says nothing more.

Around those two forms sit three supporting commands. `fix` takes a
family containing arbitrary constants `C1`, `C2`, … — the output of a
`dsolve` — and initial data at one point, and returns the single
member of the family passing through that point (§9.7). `ode_series`
produces a power-series solution of a constant-coefficient equation
from its coefficients and initial values, without recognising any
closed form at all (§9.8). And `y = function(x)` declares a function
of one variable, after which `D(y(x), x)` is a legitimate derivative
of an unnamed function (§9.9).

The banner and the prompt are as in Chapter 1:

```text
sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'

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

The `edo` help block is the whole grammar in miniature — and, as with
the other help blocks in this book, it is a catalogue, not a
complete specification. It does not say what order the numbers in a
`constcoef` list go in (§9.3.3: lowest first), what `homog`'s `v`
means (§9.3.5: $v = y/x$), or which initial-value forms `dsolve`
itself accepts (§9.7.1: fewer than one would guess). The transcripts
below are the specification.

A word on language, as in every chapter: the program's own words —
`recusado`, `entrada invalida para esta operacao`, `condicoes`,
`solucoes_singulares` — are Portuguese and are quoted verbatim.
English is used for the explanation; the outputs are not translated,
because a mistranslated status tag is a wrong status tag.

## 9.1 Reading a `dsolve` answer

Every successful `dsolve` answer begins with `[exato]` and carries an
angle-bracket status. The status is the engine's report of *which
route it took*, and reading it is the first skill of this chapter:

```text
> dsolve(D(y,x,2)+y==0,y)[exato] <constcoef> cos(x) * C1 + sin(x) * C2

> dsolve(D(y,x,2)==x,y)[exato] <direct> 1/6 * x^3 + C2 * x + C1

> dsolve(D(y,x)+x*y==0,y)[exato] <linear> exp(-1/2 * x^2) * C1

> dsolve(D(y,x)==y^2,y)[exato] <separable> -y^(-1)==x + C1
condicoes:
nonzero(y)
  solucoes_singulares:0

> dsolve(x^2*D(y,x,2)+x*D(y,x)-y==0,y)[exato] <cauchy-euler> C1 * x^(-1) + C2 * x
condicoes:
nonzero(x)

> dsolve(D(y,x,2)+(1/x)*D(y,x)+(1-1/x^2)*y==0,y)[exato] <special-ode> BesselY(1,x) * C2 + BesselJ(1,x) * C1
condicoes:
greater(x,0)

> dsolve(D(y,x,2)+(1-x^2)*y==0,y)[exato] <hermite-eigenfunction> exp(-1/2 * x^2) * C1

> dsolve(direct,x,2)[exato] <generic> 1/6 * x^3 + C2 * x + C1
```

The statuses seen in this chapter, and where each is produced:

| Status | Produced by |
|---|---|
| `<constcoef>` | equation form, constant coefficients |
| `<direct>` | equation form, derivative only: `D(y,x,n) == f(x)` (or `D(y,x,n) + f(x) == 0`) |
| `<linear>` | equation form, first order, linear in $y$ and $y'$ |
| `<separable>` | equation form, first order, $y' = (\text{function of } x)(\text{function of } y)$ |
| `<cauchy-euler>` | equation form, $x^2 y'' + x p\, y' + q\, y = 0$ |
| `<parametric-coefficients>` | equation form, second order, constant coefficients involving symbols |
| `<special-ode>` | equation form, Airy or Bessel shape |
| `<airy-parametric>` | equation form, Airy shape with a symbolic coefficient |
| `<hermite-eigenfunction>` | equation form, Hermite eigenfunction gate (§9.5.3) |
| `<generic>` | every class-form call (§9.3) |
| `<determined>` | every successful `fix` (§9.7) |

Two facts about the statuses matter before any mathematics does.
First, the status is *not* a completeness claim of the kind
`<complete>` is in Chapter 8. A `<constcoef>` answer with two
constants is the general solution of that equation; a
`<hermite-eigenfunction>` answer with one constant is *not* — it is
one eigenfunction, and the second independent solution is simply
not given (§9.5.3). The status tells you what kind of object you
have been handed, not that nothing else exists. Second, the status
can change under an invisible-looking edit: `D(y,x,2)==0` is
`<direct>`, while `D(y,x,2)+0*y==0` is also `<direct>` (the zero
term is discarded), but `D(y,x,2)+y==0` is `<constcoef>`. The engine
looks at what survives, not at what you typed.

### 9.1.1 Constants: `C1`, `C2`, `C3`, in that order of appearance

A family of solutions is printed with arbitrary constants named
`C1`, `C2`, `C3`, … The numbering follows the order in which the
basis functions appear in the printed sum, which is *not* always
the order a textbook would use. For `y'' - 4y = 0` the answer is
`exp(2 * x) * C2 + exp(-2 * x) * C1`: the growing exponential
carries `C2`, the decaying one `C1`. Do not assume `C1` is "the
first basis function" in a mathematical sense; it is the first
constant *as printed*. What matters is that `fix` (§9.7) treats the
family as a whole and does not care about the numbering either:

```text
> dsolve(D(y,x,2)-4*y==0,y)[exato] <constcoef> exp(2 * x) * C2 + exp(-2 * x) * C1

> dsolve(D(y,x,2)+2*D(y,x)+y==0,y)[exato] <constcoef> exp(-x) * C2 * x + exp(-x) * C1

> dsolve(D(y,x,3)==x,y)[exato] <direct> 1/24 * x^4 + C3 * x^2 + C2 * x + C1
```

The number of constants equals the order of the equation, with two
exceptions worth remembering. A `<direct>` equation of order $n$
gives $n$ constants, one per integration (§9.2.1). A
`<hermite-eigenfunction>` answer gives exactly one constant
regardless of the order of the equation, because it is a single
eigenfunction (§9.5.3). A first-order equation always gives one
constant, whether the route was `<direct>`, `<constcoef>`,
`<linear>`, or `<separable>`.

### 9.1.2 `condicoes:` and `solucoes_singulares:`

Some answers carry a `condicoes:` block and some a
`solucoes_singulares:` line. Both are part of the answer, not
decoration. `condicoes:` states the assumptions under which the
printed family is the family:

```text
> dsolve(D(y,x,2)+(1/x)*D(y,x)+(1-1/x^2)*y==0,y)[exato] <special-ode> BesselY(1,x) * C2 + BesselJ(1,x) * C1
condicoes:
greater(x,0)

> dsolve(D(y,x,2)+k^2*y==0,y)[exato] <parametric-coefficients> cos(k * x) * C1 + sin(k * x) * C2
condicoes:
nonzero(k)

> dsolve(D(y,x,2)+(2*k+1)*y==0,y)[exato] <parametric-coefficients> cos((2 * k + 1)^(1/2) * x) * C1 + sin((2 * k + 1)^(1/2) * x) * C2
condicoes:
k != -1/2
```

`greater(x,0)` is the Bessel domain restriction: `BesselJ` and
`BesselY` as printed are functions of a positive argument. `k !=
-1/2` excludes the value that would collapse the frequency
`(2*k+1)^(1/2)` to zero. `solucoes_singulares:` lists the solutions
the general formula misses because a division by the dependent
variable (or by a factor of it) was made while separating
variables — the constant solutions of a separable equation:

```text
> dsolve(D(y,x)==y-y^2,y)[exato] <separable> log(abs(y)) - log(abs(-1 + y))==x + C1
condicoes:
nonzero(y), y != 1, y != 0
  solucoes_singulares:1,0
```

The general formula above cannot produce `y == 1` or `y == 0`,
because both sides pass through `log(abs(y))` and
`log(abs(-1 + y))`, which are undefined at those values; yet both
satisfy $y' = y - y^2$. The engine says so explicitly, in the
order `1,0`. A separable equation whose singular solution is just
$y = 0$ prints the same line in the shorter form
`solucoes_singulares:0`.

Note also the shape of a separable answer: it is a *relation*
between $x$ and $y$ with a constant, `...==... + C1`, not an
explicit function `y = ...`. Class-form answers for `homog` and
`exact` are relations too (§9.3.4, §9.3.5). `fix` (§9.7) works on
explicit families; it does not solve relations, which is why the
logistic family of §9.6 cannot be pinned by `fix` directly.

## 9.2 The equation form: `dsolve(D(y,x,n) ... , y)`

The equation form takes a relation built from `D(y,x[,n])` and a
second argument naming the dependent variable:

```text
dsolve(equation, y)          -- independent variable inferred: x
dsolve(equation, y, x)       -- independent variable named
```

The third argument is optional and, in the successful cases here,
does not change the answer. The dependent and independent
variables need not be `y` and `x`:

```text
> dsolve(D(z,t,2)+z==0,z)[exato] <constcoef> cos(t) * C1 + sin(t) * C2

> dsolve(D(u,s)+u==0,u)[exato] <constcoef> exp(-s) * C1

> dsolve(D(y,x,2)+y==0,y,x)[exato] <constcoef> cos(x) * C1 + sin(x) * C2
```

`D(y,x)` with no third argument is the first derivative; `D(y,x,2)`
the second; `D(y,x,3)` the third. The third argument must be a
positive integer, and the dependent variable must not be the
independent one:

```text
> dsolve(D(y,x,2)+y==0,y,y)recusado: entrada invalida para esta operacao <dependent_is_variable>

> D(y,x,1.5)recusado: entrada invalida para esta operacao <derivative_order_invalid>

> D(y,x,1,1)recusado: entrada invalida para esta operacao <derivative_arity>
```

### 9.2.1 `<direct>`: the derivative alone

When the equation contains only derivatives of $y$ and a function
of $x$ — no bare $y$ term — the answer is obtained by repeated
integration, and the status is `<direct>`:

```text
> dsolve(D(y,x)==x,y)[exato] <direct> 1/2 * x^2 + C1

> dsolve(D(y,x)==exp(x),y)[exato] <direct> C1 + exp(x)

> dsolve(D(y,x)==sin(x),y)[exato] <direct> C1 - cos(x)

> dsolve(D(y,x)==1/x,y)[exato] <direct> C1 + log(abs(x))
condicoes:
nonzero(x)

> dsolve(D(y,x,2)==x,y)[exato] <direct> 1/6 * x^3 + C2 * x + C1

> dsolve(D(y,x,2)==sin(x),y)[exato] <direct> C2 * x + C1 - sin(x)

> dsolve(D(y,x,2)==0,y)[exato] <direct> C2 * x + C1

> dsolve(D(y,x)==0,y)[exato] <direct> C1

> dsolve(D(y,x,2)+1==0,y)[exato] <direct> -1/2 * x^2 + C2 * x + C1
```

The sign convention is the one you expect: `D(y,x,2)+1==0` is
$y'' = -1$, integrated twice to $-1/2\,x^2 + C_2 x + C_1$. A zero
coefficient on $y$ or on a derivative does not change the route:

```text
> dsolve(D(y,x,2)+0*y==0,y)[exato] <direct> C2 * x + C1

> dsolve(D(y,x,2)+0*x*y==0,y)[exato] <direct> C2 * x + C1

> dsolve(D(y,x,1)+0*y==0,y)[exato] <direct> C1
```

But a *nonzero* bare $y$ term takes the equation out of `<direct>`
and into `<constcoef>` or `<linear>` (§9.2.2, §9.4.1), even if the
equation would otherwise be trivial:

```text
> dsolve(D(y,x,2)+y==0,y)[exato] <constcoef> cos(x) * C1 + sin(x) * C2
```

### 9.2.2 `<constcoef>`: constant coefficients

The workhorse of the chapter. A linear equation with constant
coefficients and a right-hand side that is a function of $x$ only
gives `<constcoef>`:

```text
> dsolve(D(y,x)+y==0,y)[exato] <constcoef> exp(-x) * C1

> dsolve(D(y,x)+2*y==0,y)[exato] <constcoef> exp(-2 * x) * C1

> dsolve(D(y,x,2)+y==0,y)[exato] <constcoef> cos(x) * C1 + sin(x) * C2

> dsolve(D(y,x,2)+4*y==0,y)[exato] <constcoef> cos(2 * x) * C1 + sin(2 * x) * C2

> dsolve(D(y,x,2)-4*y==0,y)[exato] <constcoef> exp(2 * x) * C2 + exp(-2 * x) * C1

> dsolve(D(y,x,2)+1/4*y==0,y)[exato] <constcoef> cos(1/2 * x) * C1 + sin(1/2 * x) * C2

> dsolve(D(y,x,2)+0.4*y==0,y)[exato] <constcoef> cos((2/5)^(1/2) * x) * C1 + sin((2/5)^(1/2) * x) * C2
```

The three characteristic cases are all present, with exact
arithmetic throughout: distinct real roots give exponentials
(`y'' - 4y = 0`); complex roots give `cos`/`sin` (`y'' + 4y = 0`);
and a repeated root gives the extra factor of `x`
(`y'' + 2y' + y = 0`). A decimal coefficient is not treated as an
approximation — `0.4` becomes the exact fraction `2/5`, and the
frequency is printed as `(2/5)^(1/2)`, not as a decimal:

```text
> dsolve(D(y,x,2)+2*D(y,x)+y==0,y)[exato] <constcoef> exp(-x) * C2 * x + exp(-x) * C1

> dsolve(D(y,x,2)-2*D(y,x)+y==0,y)[exato] <constcoef> exp(x) * C2 * x + exp(x) * C1
```

Higher order works the same way, with `C3` appearing for a third
constant:

```text
> dsolve(D(y,x,3)+y==0,y)[exato] <constcoef> exp(1/2 * x) * cos(1/2 * 3^(1/2) * x) * C2 + sin(1/2 * 3^(1/2) * x) * exp(1/2 * x) * C3 + exp(-x) * C1
```

Right-hand sides are handled by the same route, including
resonance — a right-hand side whose shape already appears in the
homogeneous solution gets an extra factor of `x`, as it should:

```text
> dsolve(D(y,x,2)+y==sin(x),y)[exato] <constcoef> -1/2 * cos(x) * x + cos(x) * C1 + sin(x) * C2

> dsolve(D(y,x,2)+y==cos(x),y)[exato] <constcoef> cos(x) * C1 + 1/2 * sin(x) * x + sin(x) * C2

> dsolve(D(y,x,2)+y==1,y)[exato] <constcoef> cos(x)^2 + cos(x) * C1 + sin(x)^2 + sin(x) * C2

> dsolve(D(y,x,2)+y==exp(x),y)[exato] <constcoef> 1/2 * exp(x) * cos(x)^2 + 1/2 * sin(x)^2 * exp(x) + cos(x) * C1 + sin(x) * C2

> dsolve(D(y,x,2)+y==x,y)[exato] <constcoef> cos(x)^2 * x + sin(x)^2 * x + cos(x) * C1 + sin(x) * C2

> dsolve(D(y,x,2)+2*D(y,x)+y==exp(-x),y)[exato] <constcoef> 1/2 * exp(-x) * x^2 + exp(-x) * C2 * x + exp(-x) * C1
```

Read the non-resonant particular solutions as written. The engine
does not simplify `cos(x)^2 + sin(x)^2` to `1`, nor
`cos(x)^2 * x + sin(x)^2 * x` to `x`: the `1` and `x` above are
printed in the un-simplified form, and the `exp(x)` particular
solution is split as `1/2 * exp(x) * cos(x)^2 + 1/2 * sin(x)^2 *
exp(x)`. The mathematics is right; the cosmetics are the engine's.
First-order right-hand sides print in a factored form with an
integrating factor hidden inside:

```text
> dsolve(D(y,x)+y==x,y)[exato] <constcoef> exp(-x) * (exp(x) * x + C1 - exp(x))

> dsolve(D(y,x)+y==sin(x),y)[exato] <constcoef> exp(-x) * (-1/2 * exp(x) * cos(x) + 1/2 * sin(x) * exp(x) + C1)

> dsolve(D(y,x)+2*y==x,y)[exato] <constcoef> exp(-2 * x) * (1/2 * exp(2 * x) * x + C1 - 1/4 * exp(2 * x))
```

Equations that only *look* non-constant-coefficient can still be
`<constcoef>` if they rearrange: `D(y,x,2)+y==y` is $y'' = 0$,
and `D(y,x,2)+y==D(y,x)` is $y'' - y' + y = 0$:

```text
> dsolve(D(y,x,2)+y==y,y)[exato] <constcoef> C2 * x + C1

> dsolve(D(y,x,2)+y==D(y,x),y)[exato] <constcoef> exp(1/2 * x) * cos((3/4)^(1/2) * x) * C1 + sin((3/4)^(1/2) * x) * exp(1/2 * x) * C2
```

When the coefficients involve symbols that do not depend on `x`,
the status becomes `<parametric-coefficients>` (§9.4.3). When a
coefficient depends on `x` in a form the engine does not
recognise, the answer is a refusal, not a guess (§9.10).

## 9.3 The class forms: naming the shape in advance

Every class form is `dsolve(<class>, <its arguments>)` and every
successful answer is tagged `<generic>`. The signatures are those
of the `edo` help block, plus an optional trailing independent
variable in each case — and three further classes that do not
appear in the help block at all, `bessel` and `riccati`
(§9.3.8) and `parabolic_cylindrical` (§9.5.3):

```text
dsolve(direct, f, n)                 -- y^(n) = f(x)
dsolve(linear, p, q)                 -- y' + p(x) y = q(x)
dsolve(constcoef, [p0, p1, ...], q)  -- p0 y + p1 y' + ... = q(x)
dsolve(exact, M, N)                  -- M dx + N dy = 0
dsolve(homog, F)                     -- y' = F(y/x), with v = y/x
dsolve(bernoulli, P, Q, n)           -- y' + P(x) y = Q(x) y^n
dsolve(separable, A, B)              -- y' = A(x) B(y)
dsolve(bessel, nu)                   -- Bessel equation, order nu
dsolve(riccati, A, B, C, particular)  -- y' = A + B y + C y^2
```

The class names are case-sensitive and the vocabulary is closed.
Anything outside it — `talmint`, `laplace`, `foo`, `Direct` — is
refused with a named refusal that *lists seven names* (§9.10.1);
that list omits `bessel`, `riccati` and `parabolic_cylindrical`,
so it is not the full vocabulary. The trailing argument of a
class form is at most one independent-variable name, and class
forms take no initial data (unlike the equation form, §9.7.1):

```text
> dsolve(direct,x,2,0,1,2)ausente: o motor nao produziu resultado matematico <not-proven>

> dsolve(linear,1,1,0,1)ausente: o motor nao produziu resultado matematico <not-proven>

> dsolve(constcoef,[1,0,1],0,0,1,0)recusado: operacao nao suportada pelo motor <not-supported>
```
Within the vocabulary, a missing argument gives the
`<dsolve_equation_form_requires_relation>` refusal rather than an
arity error, as §9.3.1 shows; a single-argument call such as
`dsolve(homog)` is the arity error. The class forms are worth
learning even though the equation form covers most of the same
ground, because some equations are easier to state by class —
a `constcoef` list, for example, is shorter than writing out
`D(y,x,2) + 2*D(y,x) + y == 0`.

### 9.3.1 `direct`: `dsolve(direct, f, n)`

`f` is the right-hand side, `n` the order of the derivative:

```text
> dsolve(direct,x,2)[exato] <generic> 1/6 * x^3 + C2 * x + C1

> dsolve(direct,sin(x),1)[exato] <generic> C1 - cos(x)

> dsolve(direct,exp(x),1)[exato] <generic> C1 + exp(x)

> dsolve(direct,1,2)[exato] <generic> 1/2 * x^2 + C2 * x + C1

> dsolve(direct,x,3)[exato] <generic> 1/24 * x^4 + C3 * x^2 + C2 * x + C1

> dsolve(direct,x,1,x)[exato] <generic> 1/2 * x^2 + C1
```

The fourth argument, when present, is the independent variable;
`dsolve(direct, x, 1, x)` and `dsolve(direct, x, 1)` agree. The
order must be a positive integer, and the call needs both `f` and
`n`:

```text
> dsolve(direct,x,0)recusado: entrada invalida para esta operacao <invalid-argument>

> dsolve(direct,x)recusado: entrada invalida para esta operacao <dsolve_equation_form_requires_relation>
```

### 9.3.2 `linear`: `dsolve(linear, p, q)`

First-order linear, $y' + p(x)\,y = q(x)$:

```text
> dsolve(linear,2/x,x^2)[exato] <generic> x^(-2) * (1/5 * x^5 + C1)
condicoes:
nonzero(x)

> dsolve(linear,1,0)[exato] <generic> exp(-x) * C1

> dsolve(linear,2,1)[exato] <generic> exp(-2 * x) * (C1 + 1/2 * exp(2 * x))

> dsolve(linear,0,exp(x))[exato] <generic> C1 + exp(x)

> dsolve(linear,1/x,1/x)[exato] <generic> x^(-1) * (x + C1)
condicoes:
nonzero(x)

> dsolve(linear,2/x,x^2,x)[exato] <generic> x^(-2) * (1/5 * x^5 + C1)
condicoes:
nonzero(x)
```

The answer is printed in integrating-factor form: the homogeneous
factor `x^(-2)` (from $-\int 2/x\,dx$) multiplies a bracket
containing the integrated particular solution and `C1`. The
optional fourth argument names the independent variable, as in
`dsolve(linear, 2/t, 1, t)`:

```text
> dsolve(linear,2/t,1,t)[exato] <generic> t^(-2) * (1/3 * t^3 + C1)
condicoes:
nonzero(t)
```

### 9.3.3 `constcoef`: `dsolve(constcoef, [p0, p1, ...], q)`

The list gives the coefficients **lowest power first**: `[p0, p1,
p2]` means $p_0\,y + p_1\,y' + p_2\,y'' = q(x)$. This is the one
place in the chapter where the order of a list is not the order of
the derivatives, and it is easy to get backwards. The check is
arithmetic: `[0,1,1]` is $y' + y'' = 0$, whose solutions are
$e^{-x}$ and $1$:

```text
> dsolve(constcoef,[0,1,1],0)[exato] <generic> exp(-x) * C1 + C2

> dsolve(constcoef,[1,2,3],0)[exato] <generic> exp(-1/3 * x) * cos(1/3 * 2^(1/2) * x) * C1 + sin(1/3 * 2^(1/2) * x) * exp(-1/3 * x) * C2

> dsolve(constcoef,[0,0,1],0)[exato] <generic> C2 * x + C1

> dsolve(constcoef,[0,1],0)[exato] <generic> C1

> dsolve(constcoef,[1,0],0)[exato] <generic> 0
```

`[1,2,3]` is $y + 2y' + 3y'' = 0$, with roots $-1/3 \pm i\sqrt{2}/3$,
and the printed `cos`/`sin` factors confirm the reading. `[1,0]`
is $y = 0$, and the engine prints the unique solution `0` — no
constant at all, because a zero-order "equation" has no freedom.
Degenerate lists behave the same way:

```text
> dsolve(constcoef,[1],0)[exato] <generic> 0

> dsolve(constcoef,[2],4)[exato] <generic> 2

> dsolve(constcoef,[0,0,1],1)[exato] <generic> 1/2 * x^2 + C2 * x + C1

> dsolve(constcoef,[0,0,1],exp(x))[exato] <generic> C2 * x + C1 + exp(x)

> dsolve(constcoef,[1,0,1],sin(x))[exato] <generic> -1/2 * cos(x) * x + cos(x) * C1 + sin(x) * C2
```

The second argument `q` is the right-hand side, and an optional
trailing argument names the independent variable:

```text
> dsolve(constcoef,[0,0,1],0,t)[exato] <generic> C2 * t + C1

> dsolve(constcoef,[1,0,1],0,x)[exato] <generic> cos(x) * C1 + sin(x) * C2
```

Two cautions, both verified. First, the class form is not
complete for repeated roots: `[1,2,1]` ($y + 2y' + y'' = 0$, the
repeated-root case that works fine in equation form, §9.2.2) is
refused here, as is `[4,4,1]`:

```text
> dsolve(constcoef,[1,2,1],0)recusado: operacao nao suportada pelo motor <not-supported>

> dsolve(constcoef,[4,4,1],0)recusado: operacao nao suportada pelo motor <not-supported>
```

Second, the right-hand-side handling is uneven in the class form.
`y'' = x^2` and `y'' = 1` work, but bare `y'' = x` does not, even
though the equation form `dsolve(D(y,x,2)==x, y)` gives
`<direct> 1/6 * x^3 + C2 * x + C1` (§9.2.1):

```text
> dsolve(constcoef,[0,0,1],x^2)[exato] <generic> 1/12 * x^4 + C2 * x + C1

> dsolve(constcoef,[0,0,1],x)recusado: operacao nao suportada pelo motor <not-supported>
```

The remedy, when a class form refuses, is usually to rewrite the
same equation in the equation form. The all-zero list is not an
equation at all:

```text
> dsolve(constcoef,[0,0],0)recusado: entrada invalida para esta operacao <dsolve_equation_form_requires_relation>

> dsolve(constcoef,[0,0],x,x)recusado: entrada invalida para esta operacao
```

### 9.3.4 `exact`: `dsolve(exact, M, N)`

For $M(x,y)\,dx + N(x,y)\,dy = 0$, the engine looks for a
potential $\varphi$ with $\varphi_x = M$ and $\varphi_y = N$, and
prints $\varphi == C1$:

```text
> dsolve(exact,2*x+y,2*y+x)[exato] <generic> y^2 + x^2 + x * y==C1

> dsolve(exact,1,0)[exato] <generic> x==C1

> dsolve(exact,0,1)[exato] <generic> y==C1

> dsolve(exact,exp(x),0)[exato] <generic> exp(x)==C1

> dsolve(exact,cos(x),0)[exato] <generic> sin(x)==C1

> dsolve(exact,x,1)[exato] <generic> 1/2 * x^2 + y==C1
```

The potential for `M = 2*x+y`, `N = 2*y+x` is $x^2 + xy + y^2$:
$\partial_x = 2x + y = M$ and $\partial_y = x + 2y = N$. When the
exactness condition $\partial_y M = \partial_x N$ fails, the call
is refused rather than answered with a wrong potential:

```text
> dsolve(exact,1,exp(x))recusado: operacao nao suportada pelo motor <not-supported>

> dsolve(exact,2*y,0)recusado: operacao nao suportada pelo motor <not-supported>

> dsolve(exact,sin(y),cos(x))recusado: operacao nao suportada pelo motor <not-supported>
```

In `M = 1, N = exp(x)`, $\partial_y M = 0$ but $\partial_x N =
\exp(x)$; in `M = 2*y, N = 0`, $\partial_y M = 2$ but
$\partial_x N = 0$. The optional third argument names the
independent variable, as elsewhere.

### 9.3.5 `homog`: `dsolve(homog, F)`

Here `F` is a function of a single symbol `v`, standing for
$v = y/x$, and the equation is $y' = F(y/x)$. With the
substitution $v = y/x$ the equation separates, and the answer is
an implicit relation between $x$ and $v$ (written back in terms
of $y$ and $x$):

```text
> dsolve(homog,(v^2+1)/v)[exato] <generic> 1/2 * (y * x^(-1))^2==log(abs(x)) + C1
condicoes:
nonzero(x), nonzero(v)

> dsolve(homog,v)[exato] <generic> x^1 * C1
condicoes:
nonzero(x)

> dsolve(homog,1/v)[exato] <generic> -1/2 * (log(abs(1 + y * x^(-1))) + log(abs(-1 + y * x^(-1))))==log(abs(x)) + C1
condicoes:
v != 1, v != -1, nonzero(x), nonzero(v)
  solucoes_singulares:mul(1,x),mul(-1,x)
```

`F(v) = v` is $y' = y/x$, whose solution is $y = C_1 x$ — printed
as `x^1 * C1`, the engine's spelling. `F(v) = 1/v` is $y' = x/y$,
whose singular solutions are the lines $y = x$ and $y = -x$, hence
`solucoes_singulares:mul(1,x),mul(-1,x)`. A few more, to calibrate
what the form can do:

```text
> dsolve(homog,(v^2-1)/v)[exato] <generic> -1/2 * (y * x^(-1))^2==log(abs(x)) + C1
condicoes:
nonzero(v), nonzero(x)

> dsolve(homog,2*v)[exato] <generic> log(abs(y * x^(-1)))==log(abs(x)) + C1
condicoes:
nonzero(v), nonzero(x)
  solucoes_singulares:mul(0,x)

> dsolve(homog,v+1)[exato] <generic> y * x^(-1)==log(abs(x)) + C1
condicoes:
nonzero(x)

> dsolve(homog,v^2)[exato] <generic> log(abs((-1 + y * x^(-1)) * y^(-1) * x))==log(abs(x)) + C1
condicoes:
nonzero(v), v != 1, nonzero(x), v != 0
  solucoes_singulares:mul(0,x),mul(1,x)

> dsolve(homog,(v^2+1)/v,t)[exato] <generic> 1/2 * (y * t^(-1))^2==log(abs(t)) + C1
condicoes:
nonzero(t), nonzero(v)
```

The optional second argument renames the independent variable
(`t` above) — for the $F$ values shown, and for `2*v`, `v+1`,
`v^2` and `1/v` as well. There is one verified exception, a
known engine bug recorded in
`docs/book/audits/engine-bugs-09-10.md`: renaming does not work
for $F(v) = v$ itself, where the engine prints a function of
the old variable $x$ instead of $t^1 \cdot C_1$:

```text
> dsolve(homog,v,x)[exato] <generic> x^1 * C1
condicoes:
nonzero(x)

> dsolve(homog,v,t)[exato] <generic> exp(t^(-1) * x) * C1
```

`exp(x/t) \cdot C_1` is not a solution of $y' = y/t$ (the
$t$-renamed form should be $t \cdot C_1$), and the renamed call
carries no `condicoes:` block. Do not use the renamed form for
$F(v) = v$; use `dsolve(homog, v, x)` or the equation form.
Not every $F$ is within reach: `F(v) = (v+1)/v` hits
a resource limit rather than returning a formula:

```text
> dsolve(homog,(v+1)/v)parcial: limite de recurso do motor atingido (resultado nao garantido) <resource-limit>
```

A `parcial:` answer is not a solution. It means the engine
exhausted its resource budget, and the result is not guaranteed;
treat it as a refusal with a different word.

### 9.3.6 `bernoulli`: `dsolve(bernoulli, P, Q, n)`

For $y' + P(x)\,y = Q(x)\,y^n$, the substitution $u = y^{1-n}$
linearises the equation for $n \ne 1$:

```text
> dsolve(bernoulli,1/x,-x^2,2)[exato] <generic> (x * (1/2 * x^2 + C1))^(-1)
condicoes:
nonzero(x)

> dsolve(bernoulli,0,1,2)[exato] <generic> (-x + C1)^(-1)

> dsolve(bernoulli,1,1,2)[exato] <generic> (exp(x) * (C1 + exp(-x)))^(-1)

> dsolve(bernoulli,1/x,1,2)[exato] <generic> (x * (C1 - log(abs(x))))^(-1)
condicoes:
nonzero(x)

> dsolve(bernoulli,0,1,3)[exato] <generic> (-2 * x + C1)^(-1/2)

> dsolve(bernoulli,0,0,2)[exato] <generic> C1^(-1)
```

The outer power is $1 - n$ in every case: $-1$ for $n = 2$, $-1/2$
for $n = 3$, $1/2$ for $n = -1$ (verified below). The degenerate
exponents collapse to the cases you already know: $n = 0$ is
linear, $n = 1$ is homogeneous linear:

```text
> dsolve(bernoulli,1,1,0)[exato] <generic> exp(-x) * (C1 + exp(x))

> dsolve(bernoulli,1,1,1)[exato] <generic> C1

> dsolve(bernoulli,0,1,-1)[exato] <generic> (2 * x + C1)^(1/2)
```

`n = 0` with `P = 1, Q = 1` is exactly `dsolve(linear, 1, 1)`; `n =
1` with the same coefficients is $y' + y = y$, i.e. $y' = 0$. The
substitution is not universal: with an exponential coefficient
the `n = 3` case exhausts the resource budget:

```text
> dsolve(bernoulli,1,1,3)parcial: limite de recurso do motor atingido (resultado nao garantido) <resource-limit>
```

### 9.3.7 `separable`: `dsolve(separable, A, B)`

The vocabulary includes one more class, between `direct` and
`linear` in the refusal list. `dsolve(separable, A, B)` integrates
$\int A\,dx = \int dy / B(y)$, i.e. it solves $y' = A(x)\,B(y)$:

```text
> dsolve(separable,1,y)[exato] <generic> log(abs(y))==x + C1
condicoes:
nonzero(y)
  solucoes_singulares:0

> dsolve(separable,x,y)[exato] <generic> log(abs(y))==1/2 * x^2 + C1
condicoes:
nonzero(y)
  solucoes_singulares:0

> dsolve(separable,1,1)[exato] <generic> y==x + C1

> dsolve(separable,2*x,3*y)[exato] <generic> 1/3 * log(abs(y))==x^2 + C1
condicoes:
nonzero(y)
  solucoes_singulares:0
```

The engine infers the integration variable from the argument
itself, so the swapped-looking call `dsolve(separable, y, x)`
integrates $y$ against $x$ and $1/x$ against $x$, printing
`log(abs(x))==1/2 * y^2 + C1`. The logistic equation of §9.6 is
the separable call `dsolve(separable, 1, y-y^2)`. In practice the
equation form finds separable equations on its own (§9.4.2), and
the class form is mostly useful when you want the integrated
relation without writing `D(y,x)` at all.

### 9.3.8 Two further classes: `bessel` and `riccati`

Two classes work but appear neither in the `edo` help block nor
in the refusal list of §9.10.1. `dsolve(bessel, nu[, var])`
returns the Bessel equation's general solution directly, with
the order read from the argument and an optional trailing
variable name:

```text
> dsolve(bessel,1)[exato] <generic> BesselY(1,x) * C2 + BesselJ(1,x) * C1
condicoes:
greater(x,0)

> dsolve(bessel,1,t)[exato] <generic> BesselY(1,t) * C2 + BesselJ(1,t) * C1
condicoes:
greater(t,0)

> dsolve(bessel,1/2)[exato] <generic> BesselY(2^(-1),x) * C2 + BesselJ(2^(-1),x) * C1
condicoes:
greater(x,0)
```

The third line prints the order $1/2$ as `2^(-1)`. This is the
class-form counterpart of the `<special-ode>` Bessel gate of
§9.5.2, but tagged `<generic>` like every class form. The
capitalised `BesselJ`/`BesselY` in the output are the engine's
print names; they are parse errors as typed input (Chapter 10,
§10.10).

`dsolve(riccati, A, B, C, particular)` solves
$y' = A + B y + C y^2$ by reducing it with a constant
particular solution. The fourth argument is used as that
particular solution when $C \ne 0$: it must satisfy
$A + B \cdot \text{particular} + C \cdot \text{particular}^2 = 0$,
so for $y' = y + y^2$ both `0` and `-1` work, while `1` hits a
resource limit:

```text
> dsolve(riccati,0,1,1,0)[exato] <generic> (exp(-x) * C1 - exp(-x) * exp(x))^(-1)

> dsolve(riccati,0,1,1,-1)[exato] <generic> -1 + (exp(x) * C1 + exp(-x) * exp(x))^(-1)

> dsolve(riccati,0,0,1,0)[exato] <generic> (-x + C1)^(-1)

> dsolve(riccati,0,1,1,1)parcial: limite de recurso do motor atingido (resultado nao garantido) <resource-limit>
```

The three-argument form is refused with no status tag at all:

```text
> dsolve(riccati,1,1,1)recusado: entrada invalida para esta operacao
```

The third hidden class, `parabolic_cylindrical`, is documented
in §9.5.3.

## 9.4 Routes in the equation form, beyond `<constcoef>`

The equation form is the only entry point that *chooses* a route.
The rest of this section collects the routes that appear once the
equation is first order, or second order with $x$-dependent
coefficients.

### 9.4.1 `<linear>`: first order, linear in $y$

A first-order equation that is linear in $y$ and $y'$ but whose
coefficients depend on $x$ gives `<linear>`, the equation-form
cousin of the `linear` class (§9.3.2):

```text
> dsolve(D(y,x)+x*y==0,y)[exato] <linear> exp(-1/2 * x^2) * C1

> dsolve(D(y,x)==x*y,y)[exato] <linear> exp(1/2 * x^2) * C1

> dsolve(D(y,x)+sin(x)*y==0,y)[exato] <linear> exp(cos(x)) * C1

> dsolve(D(y,x)==sin(x)*y,y)[exato] <linear> exp(-cos(x)) * C1
```

The two last lines are different equations, and the sign of the
coefficient matters: $y' + \sin x\,y = 0$ gives
$\exp(\cos x)$, while $y' = \sin x\,y$ gives
$\exp(-\cos x)$. The engine distinguishes them by which side of
the relation the coefficient is on; write the equation you mean.

### 9.4.2 `<separable>`: first order, product form

A first-order equation $y' = A(x)\,B(y)$ is separated and
integrated, giving a relation with `condicoes:` and
`solucoes_singulares:`:

```text
> dsolve(D(y,x)==y^2,y)[exato] <separable> -y^(-1)==x + C1
condicoes:
nonzero(y)
  solucoes_singulares:0

> dsolve(D(y,x)==x/y,y)[exato] <separable> 1/2 * y^2==1/2 * x^2 + C1
condicoes:
nonzero(y)

> dsolve(D(y,x)==y^2/x,y)[exato] <separable> -y^(-1)==log(abs(x)) + C1
condicoes:
nonzero(y), nonzero(x)
  solucoes_singulares:0
```

`y' = x/y` is the circle family $y^2 - x^2 = 2C_1$, printed as
`1/2 * y^2==1/2 * x^2 + C1`. `y' = y^2/x` separates as
$-1/y = \log|x| + C_1$. The logistic equation (§9.6) is the
separable case $y' = y - y^2 = y(1 - y)$.

### 9.4.3 `<cauchy-euler>`: $x^2 y'' + x p\, y' + q\, y = 0$

The Cauchy–Euler (equidimensional) form — every term the same
total degree in $x$ and differentiation — is reduced to constant
coefficients by $x = e^t$:

```text
> dsolve(x^2*D(y,x,2)+x*D(y,x)-y==0,y)[exato] <cauchy-euler> C1 * x^(-1) + C2 * x
condicoes:
nonzero(x)

> dsolve(x^2*D(y,x,2)+x*D(y,x)==0,y)[exato] <cauchy-euler> C1 + C2 * log(abs(x))
condicoes:
nonzero(x)

> dsolve(x^2*D(y,x,2)-y==0,y)[exato] <cauchy-euler> C1 * abs(x)^(1/2 - 1/2 * 5^(1/2)) + C2 * abs(x)^(1/2 + 1/2 * 5^(1/2))
condicoes:
nonzero(x)

> dsolve(x^2*D(y,x,2)==0,y)[exato] <cauchy-euler> C1 + C2 * x
condicoes:
nonzero(x)
```

The repeated-root case $x^2 y'' + x y' = 0$ gives the logarithmic
term `C2 * log(abs(x))`, exactly as a repeated root should. The
`abs(x)` powers appear when the exponents are not integers, and
`nonzero(x)` is the price of dividing by $x$. Not every
Cauchy–Euler-looking equation is within reach:

```text
> dsolve(x^2*D(y,x,2)+2*x*D(y,x)+y==0,y)[exato] <cauchy-euler> C1 * abs(x)^(-1/2) * cos(1/2 * 3^(1/2) * log(abs(x))) + C2 * abs(x)^(-1/2) * sin(1/2 * 3^(1/2) * log(abs(x)))
condicoes:
nonzero(x)

> dsolve(x*D(y,x,2)+y==0,y)recusado: operacao nao suportada pelo motor <coefficient_unsupported_form>
```

The first equation now solves: its characteristic equation is
$r^2 + r + 1 = 0$, with distinct complex roots
$-1/2 \pm i\sqrt{3}/2$ (not a repeated root), so the answer is
$|x|^{-1/2}$ times a cosine and a sine of
$(\sqrt{3}/2)\log|x|$. The second is not equidimensional at
all — the $x\,y''$ term breaks the pattern — and is refused
by name.

### 9.4.4 `<parametric-coefficients>`: symbols in the coefficients

A second-order equation whose coefficients are constants *as
functions of $x$* but contain other symbols gives
`<parametric-coefficients>`, with `condicoes:` excluding the
values that would degenerate the frequency:

```text
> dsolve(D(y,x,2)+k^2*y==0,y)[exato] <parametric-coefficients> cos(k * x) * C1 + sin(k * x) * C2
condicoes:
nonzero(k)

> dsolve(D(y,x,2)+(2*k+1)*y==0,y)[exato] <parametric-coefficients> cos((2 * k + 1)^(1/2) * x) * C1 + sin((2 * k + 1)^(1/2) * x) * C2
condicoes:
k != -1/2

> dsolve(D(y,x,2)+sin(k)*y==0,y)[exato] <parametric-coefficients> cos(sin(k)^(1/2) * x) * C1 + sin(sin(k)^(1/2) * x) * C2
condicoes:
nonzero(sin(k))

> dsolve(D(y,x,2)-(q*V-E)*y==0,y)[exato] <parametric-coefficients> cos((-V * q + E)^(1/2) * x) * C1 + sin((-V * q + E)^(1/2) * x) * C2
condicoes:
nonzero(-V * q + E)
```

The last is the Schrödinger-like form $y'' - (qV - E)y = 0$ with
symbols `q`, `V`, `E`; the frequency is $\sqrt{E - qV}$, printed
as `(-V * q + E)^(1/2)`. The route requires a *homogeneous*
equation: a right-hand side involving the same symbols is
refused:

```text
> dsolve(D(y,x,2)+k^2*y==sin(k),y)recusado: operacao nao suportada pelo motor <coefficient_unsupported_form>
```

## 9.5 Special families: Airy, Bessel, and the Hermite gate

Three families of special functions appear as equation-form
routes. They are recognisers, not general solvers: each fires
only on a precise shape, and each refuses nearby shapes by name.
The refusals are as informative as the successes — they mark the
boundary of the recogniser.

### 9.5.1 Airy: $y'' - x\,y = 0$ and its scalings

The Airy equation $y'' - x y = 0$ and its sign-flipped twin
$y'' + x y = 0$ give `<special-ode>`:

```text
> dsolve(D(y,x,2)-x*y==0,y)[exato] <special-ode> AiryBi(x) * C2 + AiryAi(x) * C1

> dsolve(D(y,x,2)+x*y==0,y)[exato] <special-ode> AiryBi(-x) * C2 + AiryAi(-x) * C1
```

The sign flip moves into the argument of both functions.
With a symbolic coefficient $k$ the status becomes
`<airy-parametric>`:

```text
> dsolve(D(y,x,2)+k*x*y==0,y)[exato] <airy-parametric> AiryBi(-k^(1/3) * x) * C2 + AiryAi(-k^(1/3) * x) * C1
condicoes:
nonzero(k)

> dsolve(D(y,x,2)-k*x*y==0,y)[exato] <airy-parametric> AiryBi(-(-k)^(1/3) * x) * C2 + AiryAi(-(-k)^(1/3) * x) * C1
condicoes:
nonzero(k)

> dsolve(D(y,x,2)-2*x*y==0,y)[exato] <airy-parametric> AiryBi(-(-2)^(1/3) * x) * C2 + AiryAi(-(-2)^(1/3) * x) * C1

> dsolve(D(y,x,2)+2*x*y==0,y)[exato] <airy-parametric> AiryBi(-2^(1/3) * x) * C2 + AiryAi(-2^(1/3) * x) * C1
```

The scaling is the cube root of the coefficient, with a sign that
depends on which side of the equation the term sits. Numeric
coefficients carry no `condicoes:` block; symbolic ones carry
`nonzero(k)`. The degenerate case with a zero coefficient falls
back to `<direct>`:

```text
> dsolve(D(y,x,2)+0*x*y==0,y)[exato] <direct> C2 * x + C1
```

A coefficient of $x^2$ or a right-hand side takes the equation
outside the recogniser:

```text
> dsolve(D(y,x,2)+x^2*y==0,y)recusado: operacao nao suportada pelo motor <coefficient_unsupported_form>

> dsolve(D(y,x,2)-x*y==1,y)recusado: operacao nao suportada pelo motor <coefficient_unsupported_form>
```

### 9.5.2 Bessel: the order is read off the $1/x^2$ term

Bessel's equation in standard form,
$y'' + \frac{1}{x} y' + \left(1 - \frac{\nu^2}{x^2}\right) y = 0$,
gives `<special-ode>`, with the order $\nu$ read off the
coefficient of $1/x^2$ and `BesselJ` carrying `C1`, `BesselY`
carrying `C2`:

```text
> dsolve(D(y,x,2)+(1/x)*D(y,x)+(1-1/x^2)*y==0,y)[exato] <special-ode> BesselY(1,x) * C2 + BesselJ(1,x) * C1
condicoes:
greater(x,0)

> dsolve(D(y,x,2)+(1/x)*D(y,x)+(1-4/x^2)*y==0,y)[exato] <special-ode> BesselY(2,x) * C2 + BesselJ(2,x) * C1
condicoes:
greater(x,0)

> dsolve(D(y,x,2)+(1/x)*D(y,x)+(1-9/x^2)*y==0,y)[exato] <special-ode> BesselY(3,x) * C2 + BesselJ(3,x) * C1
condicoes:
greater(x,0)

> dsolve(D(y,x,2)+(1/x)*D(y,x)+y==0,y)[exato] <special-ode> BesselY(0,x) * C2 + BesselJ(0,x) * C1
condicoes:
greater(x,0)

> dsolve(D(y,x,2)+(1/x)*D(y,x)+(1-k^2/x^2)*y==0,y)[exato] <special-ode> BesselY(k,x) * C2 + BesselJ(k,x) * C1
condicoes:
greater(x,0)
```

The order may be a symbol. The writing of the first-derivative
term is flexible — `(1/x)*D(y,x)` and `D(y,x)/x` both work:

```text
> dsolve(D(y,x,2)+D(y,x)/x+(1-1/x^2)*y==0,y)[exato] <special-ode> BesselY(1,x) * C2 + BesselJ(1,x) * C1
condicoes:
greater(x,0)
```

The gate is strict about the rest of the shape. Dropping the
$(1/x) y'$ term, writing the $1/x^2$ term with the wrong sign
structure, changing the first-derivative coefficient, or adding
a right-hand side all refuse:

```text
> dsolve(D(y,x,2)+(1-1/x^2)*y==0,y)recusado: operacao nao suportada pelo motor <coefficient_unsupported_form>

> dsolve(D(y,x,2)+(1/x)*D(y,x)+(k^2-1/x^2)*y==0,y)recusado: operacao nao suportada pelo motor <coefficient_unsupported_form>

> dsolve(D(y,x,2)+(2/x)*D(y,x)+(1-1/x^2)*y==0,y)recusado: operacao nao suportada pelo motor <coefficient_unsupported_form>

> dsolve(D(y,x,2)+(1/x)*D(y,x)+(1-1/x^2)*y==1,y)recusado: operacao nao suportada pelo motor <coefficient_unsupported_form>
```

And a half-integer order written as `1/(4*x^2)` — $\nu = 1/2$ —
is refused with the plainer `<not-supported>`:

```text
> dsolve(D(y,x,2)+(1/x)*D(y,x)+(1-1/(4*x^2))*y==0,y)recusado: operacao nao suportada pelo motor <not-supported>
```

### 9.5.3 The Hermite eigenfunction gate

The Hermite equation $y'' + (2n+1 - x^2)\,y = 0$ is recognised
only for the eigenvalues $2n+1$, $n = 0, 1, 2, \ldots$, and only
the eigenfunction is returned — one constant, `C1`, times a
polynomial times $\exp(-x^2/2)$:

```text
> dsolve(D(y,x,2)+(1-x^2)*y==0,y)[exato] <hermite-eigenfunction> exp(-1/2 * x^2) * C1

> dsolve(D(y,x,2)+(3-x^2)*y==0,y)[exato] <hermite-eigenfunction> 2 * exp(-1/2 * x^2) * C1 * x

> dsolve(D(y,x,2)+(5-x^2)*y==0,y)[exato] <hermite-eigenfunction> 4 * exp(-1/2 * x^2) * C1 * x^2 - 2 * exp(-1/2 * x^2) * C1

> dsolve(D(y,x,2)+(7-x^2)*y==0,y)[exato] <hermite-eigenfunction> 8 * exp(-1/2 * x^2) * C1 * x^3 - 12 * exp(-1/2 * x^2) * C1 * x

> dsolve(D(y,x,2)+(9-x^2)*y==0,y)[exato] <hermite-eigenfunction> 16 * exp(-1/2 * x^2) * C1 * x^4 - 48 * exp(-1/2 * x^2) * C1 * x^2 + 12 * exp(-1/2 * x^2) * C1
```

The polynomials are the Hermite polynomials $H_n(x)$ ($1, 2x,
4x^2-2, 8x^3-12x, 16x^4-48x^2+12$), each factored as
`exp(-1/2 * x^2) * C1 * <power>` term by term. The gate is the
point of the section: a coefficient that is not an odd integer
refuses, and so does a right-hand side:

```text
> dsolve(D(y,x,2)+(2-x^2)*y==0,y)recusado: operacao nao suportada pelo motor <coefficient_unsupported_form>

> dsolve(D(y,x,2)+(4-x^2)*y==0,y)recusado: operacao nao suportada pelo motor <coefficient_unsupported_form>

> dsolve(D(y,x,2)+(1-x^2)*y==x,y)recusado: operacao nao suportada pelo motor <coefficient_unsupported_form>

> dsolve(D(y,x,2)-x^2*y==0,y)recusado: operacao nao suportada pelo motor <coefficient_unsupported_form>
```

`2` and `4` are the even integers next to the eigenvalues; they
are exactly the values for which no polynomial eigenfunction
exists, and the engine refuses rather than returning a partial
answer. Remember also what the successful answers are *not*:
they are one solution of the equation, not the general
solution. There is a second, non-polynomial independent solution
for every $n$, and the `<hermite-eigenfunction>` status is the
engine's way of saying "here is the eigenfunction; the general
solution is not being claimed".

A second special-function family appears by class name, outside
the `:help` vocabulary list: `dsolve(parabolic_cylindrical, a)`
returns a pair of `ParabolicCylindrical` functions:

```text
> dsolve(parabolic_cylindrical,1)[exato] <generic> ParabolicCylindrical(1,x) * C1 + ParabolicCylindrical(-2,I * x) * C2

> dsolve(parabolic_cylindrical,2)[exato] <generic> ParabolicCylindrical(2,x) * C1 + ParabolicCylindrical(-3,I * x) * C2

> dsolve(parabolic_cylindrical,k)[exato] <generic> ParabolicCylindrical(k,x) * C1 + ParabolicCylindrical(-k - 1,I * x) * C2
```

The second argument is the parameter minus one, with the
imaginary argument `I * x`. A numeric parameter must be a
non-negative integer — symbols such as `k` are allowed — and
both a non-integer and a negative numeric parameter are refused
with `<invalid-argument>`:

```text
> dsolve(parabolic_cylindrical,0)[exato] <generic> ParabolicCylindrical(0,x) * C1 + ParabolicCylindrical(-1,I * x) * C2

> dsolve(parabolic_cylindrical,3)[exato] <generic> ParabolicCylindrical(3,x) * C1 + ParabolicCylindrical(-4,I * x) * C2

> dsolve(parabolic_cylindrical,1/2)recusado: entrada invalida para esta operacao <invalid-argument>

> dsolve(parabolic_cylindrical,-1)recusado: entrada invalida para esta operacao <invalid-argument>
```

A numeric second argument is not treated as an arity error:
`dsolve(parabolic_cylindrical,1,2)` gives
`parcial: ... <resource-limit>`. This is a niche recogniser,
included here only so that a reader who types it is not
surprised by either the success or the refusal.

## 9.6 The logistic equation

The logistic equation $y' = y(1 - y)$ is the separable case of
§9.4.2 with $A = 1$ and $B = y - y^2$:

```text
> dsolve(D(y,x)==y-y^2,y)[exato] <separable> log(abs(y)) - log(abs(-1 + y))==x + C1
condicoes:
nonzero(y), y != 1, y != 0
  solucoes_singulares:1,0
```

The implicit answer is the integrated form
$\log|y| - \log|1 - y| = x + C_1$, equivalently
$y/(1 - y) = C\, e^x$. The parameters scale as they should:
doubling the growth rate doubles the right-hand side, changing
the carrying capacity moves the singular solution, and a
parameterised rate stays symbolic:

```text
> dsolve(D(y,x)==2*y*(1-y),y)[exato] <separable> log(abs(y)) - log(abs(-1 + y))==2 * x + C1
condicoes:
nonzero(y), y != 1, y != 0
  solucoes_singulares:1,0

> dsolve(D(y,x)==y*(1-y/2),y)[exato] <separable> log(abs(y)) - log(abs(-2 + y))==x + C1
condicoes:
nonzero(y), y != 2, y != 0
  solucoes_singulares:2,0

> dsolve(D(y,x)==k*y*(1-y),y)[exato] <separable> log(abs(y)) - log(abs(-1 + y))==k * x + C1
condicoes:
nonzero(y), y != 1, y != 0
  solucoes_singulares:1,0

> dsolve(D(y,x)==-y*(1-y),y)[exato] <separable> log(abs(y)) - log(abs(-1 + y))==-x + C1
condicoes:
nonzero(y), y != 1, y != 0
  solucoes_singulares:1,0
```

The singular solutions are the two equilibria: $y = 0$ (always)
and $y = 1$, or $y = 2$ for the carrying capacity $2$. The
general formula is undefined at both, and `solucoes_singulares:`
lists them.

There is no `logistic` class. `dsolve(logistic, 1, 1, 1, y)` is
refused with the vocabulary list, and the equation form does
not accept initial values for this route (§9.7.1):

```text
> dsolve(logistic,1,1,1,y)recusado: entrada invalida para esta operacao <classes:direct,separable,linear,constcoef,exact,homog,bernoulli>

> dsolve(D(y,x)==y-y^2,y,x,0,1)recusado: entrada invalida para esta operacao <dsolve_arg_count>
```

Nor can `fix` pin the implicit family: `fix` expects an explicit
family in `C1, C2`, and the logistic answer is a relation:

```text
> dsolve(D(y,x)==y-y^2,y)[exato] <separable> log(abs(y)) - log(abs(-1 + y))==x + C1
condicoes:
nonzero(y), y != 1, y != 0
  solucoes_singulares:1,0

> fix(_,0,1/2)recusado: entrada invalida para esta operacao <fix_variable_ambiguous>
```

To get an explicit logistic solution you must solve the relation
yourself, by hand or with `solve` from Chapter 8; the `dsolve`
output is the integral, in the form the engine can certify.

## 9.7 Initial values: `dsolve` arguments and `fix`

A general solution with constants is a family. There are two
ways to pick one member. `dsolve` itself accepts trailing
initial data, and `fix` pins a family after the fact. They have
different strengths: `dsolve` initial values work only for some
routes, while `fix` works on any explicit family — but only up
to two constants, and only at points where the family evaluates
to rational coefficients. The two mechanisms are presented in
turn, and then compared.

### 9.7.1 Initial values inside `dsolve`

The trailing form is `dsolve(eq, y, x, x0, y0)` for first order,
`dsolve(eq, y, x, x0, y0, y'(x0))` for second order, and the same
without the explicit `x`:

```text
> dsolve(D(y,x)+y==0,y,x,0,1)[exato] <constcoef> exp(-x)

> dsolve(D(y,x)+y==0,y,0,1)[exato] <constcoef> exp(-x)

> dsolve(D(y,x,2)+y==0,y,x,0,1,0)[exato] <constcoef> cos(x)

> dsolve(D(y,x,2)+y==0,y,0,1,0)[exato] <constcoef> cos(x)

> dsolve(D(y,x,2)+y==0,y,0,0,1)[exato] <constcoef> sin(x)

> dsolve(D(y,x,2)==0,y,0,2,3)[exato] <direct> 3 * x + 2

> dsolve(D(y,x,2)==0,y,1,2,3)[exato] <direct> 3 * x - 1

> dsolve(D(y,x,2)==x,y,1,1,2)[exato] <direct> 1/6 * x^3 + 3/2 * x - 2/3
```

The `<direct>` (polynomial) families accept initial values at any
$x_0$, as the last three lines show. The `<constcoef>` families
accept them, in the captures here, only at $x_0 = 0$: at
$x_0 = 1$ the call is refused with `<dsolve_arg_count>`, because
evaluating `cos(1)` and `sin(1)` produces coefficients the
initial-value machinery does not handle. Initial values are
route-specific well beyond `<direct>` and `<constcoef>`:

| Route | Initial values | Captured behaviour |
|---|---|---|
| `<direct>` | any $x_0$ | `dsolve(D(y,x,2)==0,y,1,2,3)` gives `3 * x - 1` |
| `<constcoef>` | $x_0 = 0$ only | at $x_0 = 1$: `<dsolve_arg_count>` |
| `<linear>` | $x_0 = 0$ only | `dsolve(D(y,x)+x*y==0,y,0,1)` gives `exp(-1/2 * x^2)`; at $x_0 = 1$: `<dsolve_arg_count>` |
| `<cauchy-euler>` | $x_0 \ne 0$ | `dsolve(x^2*D(y,x,2)+x*D(y,x)-y==0,y,1,1,0)` gives `1/2 * x^(-1) + 1/2 * x` with `nonzero(x)`; at $x_0 = 0$: `<dsolve_arg_count>` |
| `<hermite-eigenfunction>` | $x_0 = 0$ only | `dsolve(D(y,x,2)+(1-x^2)*y==0,y,0,1,0)` gives `exp(-1/2 * x^2)`; at $x_0 = 1$: `<dsolve_arg_count>` |
| `<special-ode>` / `<airy-parametric>` | refused | Airy and Bessel equations with data at $x_0 = 0$: `<not-supported>` |
| `<parametric-coefficients>` | refused | `dsolve(D(y,x,2)+k^2*y==0,y,0,1,0)` and at $x_0 = 1$: `<dsolve_arg_count>` |
| `<separable>` | refused | `dsolve(D(y,x)==y-y^2,y,0,1/2)`: `<dsolve_arg_count>` |

Class forms take no initial data at all (§9.3). Verbatim:

```text
> dsolve(D(y,x)+x*y==0,y,0,1)[exato] <linear> exp(-1/2 * x^2)

> dsolve(D(y,x)+x*y==0,y,1,1)recusado: entrada invalida para esta operacao <dsolve_arg_count>

> dsolve(x^2*D(y,x,2)+x*D(y,x)-y==0,y,1,1,0)[exato] <cauchy-euler> 1/2 * x^(-1) + 1/2 * x
condicoes:
nonzero(x)

> dsolve(x^2*D(y,x,2)+x*D(y,x)-y==0,y,0,1,0)recusado: entrada invalida para esta operacao <dsolve_arg_count>

> dsolve(D(y,x,2)+(1-x^2)*y==0,y,0,1,0)[exato] <hermite-eigenfunction> exp(-1/2 * x^2)

> dsolve(D(y,x,2)-x*y==0,y,0,1,0)recusado: operacao nao suportada pelo motor <not-supported>

> dsolve(D(y,x,2)+(1/x)*D(y,x)+(1-1/x^2)*y==0,y,0,1,0)recusado: operacao nao suportada pelo motor <not-supported>
```

```text
> dsolve(D(y,x,2)+y==0,y,1,0,-1)recusado: entrada invalida para esta operacao <dsolve_arg_count>

> dsolve(D(y,x)+y==0,y,x,1,1)recusado: entrada invalida para esta operacao <dsolve_arg_count>
```

Too few data are refused as underdetermined, and contradictory
data as inconsistent:

```text
> dsolve(D(y,x,2)+y==0,y,x,0,1)recusado: operacao nao suportada pelo motor <dsolve_ivp_underdetermined>

> dsolve(D(y,x)+y==0,y,x,0,1,5)recusado: operacao nao suportada pelo motor <dsolve_ivp_inconsistent>
```

A first-order equation given a derivative datum is inconsistent
by construction — $y' = -y$ forces $y'(0) = -y(0)$. And a
single trailing number after the variable is an arity error, not
a value:

```text
> dsolve(D(y,x,2)+y==0,y,x,0)recusado: entrada invalida para esta operacao <dsolve_arg_count>
```

### 9.7.2 `fix`: fixing constants after `dsolve`

`fix` takes a family and data at one point and returns the single
member through that point, tagged `<determined>`:

```text
> dsolve(D(y,x,2)+y==0,y)[exato] <constcoef> cos(x) * C1 + sin(x) * C2

> fix(_,0,1,0)[exato] <determined> cos(x)

> dsolve(D(y,x,2)+y==0,y)[exato] <constcoef> cos(x) * C1 + sin(x) * C2

> fix(_,0,0,1)[exato] <determined> sin(x)

> dsolve(D(y,x,2)==0,y)[exato] <direct> C2 * x + C1

> fix(_,0,2,3)[exato] <determined> 3 * x + 2

> fix(_,1,2,3)[exato] <determined> 3 * x - 1

> fix(_,2,5,1)[exato] <determined> x + 3
```

The `_` form refers to the last result — the family just produced
by `dsolve`. Not every `dsolve` route binds `_`, however:
`<special-ode>` (Airy and Bessel) and `<airy-parametric>`
answers, and the `dsolve(bessel, 1)` class form, do not set `_`
— a following `fix(_, ...)` or bare `_` reports that `_` has no
value yet, even though the `dsolve` just succeeded:

```text
> dsolve(D(y,x,2)-x*y==0,y)[exato] <special-ode> AiryBi(x) * C2 + AiryAi(x) * C1

> fix(_,0,1,0)erro[nome-desconhecido] coluna 5: '_' has no value yet (nothing evaluated in this session)

> dsolve(bessel,1)[exato] <generic> BesselY(1,x) * C2 + BesselJ(1,x) * C1
condicoes:
greater(x,0)

> fix(_,0,1,0)erro[nome-desconhecido] coluna 5: '_' has no value yet (nothing evaluated in this session)
```

By contrast, `<constcoef>`, `<parametric-coefficients>` and
`<separable>` results do bind `_` (the latter two then refuse
`fix(_, ...)` with `<fix_variable_ambiguous>`, because the
family is not an explicit one-constant family in the required
form). Pin a `<special-ode>` family by typing it explicitly,
not via `_`. The explicit form names the family directly, and
the explicit-variable form adds the independent variable as the
second argument:

```text
> fix(C1*x+C2,0,2,3)[exato] <determined> 3 * x + 2

> fix(C1*x+C2,x,0,2,3)[exato] <determined> 3 * x + 2

> fix(C1*cos(x)+C2*sin(x),0,1,0)[exato] <determined> cos(x)

> fix(C1*cos(x)+C2*sin(x),0,0,1)[exato] <determined> sin(x)
```

One constant needs one datum; two constants need the value and
the derivative:

```text
> dsolve(D(y,x)+y==0,y)[exato] <constcoef> exp(-x) * C1

> fix(_,0,2)[exato] <determined> exp(-x) * 2

> fix(C1*exp(x),0,2)[exato] <determined> 2 * exp(x)

> fix(C1*exp(x),0,2,2)[exato] <determined> 2 * exp(x)
```

Supplying only the value for a two-constant family is
underdetermined, even though the data look plausible:

```text
> dsolve(D(y,x,2)+y==0,y)[exato] <constcoef> cos(x) * C1 + sin(x) * C2

> fix(_,0,1)recusado: operacao nao suportada pelo motor <fix_underdetermined>

> fix(C1*x+C2,0,2)recusado: operacao nao suportada pelo motor <fix_underdetermined>
```

Inconsistent data are refused, not fitted. For `exp(-x)*C1`, the
value `y(0) = 1` forces `y'(0) = -1`; asking for `y'(0) = 5` is
contradictory:

```text
> dsolve(D(y,x)+y==0,y)[exato] <constcoef> exp(-x) * C1

> fix(_,0,1,5)recusado: operacao nao suportada pelo motor <fix_inconsistent>

> fix(C1*exp(x),0,1,5)recusado: operacao nao suportada pelo motor <fix_inconsistent>
```

The point `x0` and the data must evaluate to rational
coefficients. This is the same boundary seen in §9.7.1: at
$x_0 = 1$, `cos(1)` and `sin(1)` are not rational, and `fix`
refuses by name, whether the family came from `dsolve` or was
typed by hand:

```text
> dsolve(D(y,x,2)+y==0,y)[exato] <constcoef> cos(x) * C1 + sin(x) * C2

> fix(_,1,0,0)recusado: entrada invalida para esta operacao <fix_non_rational_coefficient>

> fix(C1*exp(x),1,1)recusado: entrada invalida para esta operacao <fix_non_rational_coefficient>

> fix(C1*x+C2,a,2,3)recusado: entrada invalida para esta operacao <fix_non_rational_coefficient>
```

The constants must enter linearly:

```text
> fix(C1^2*sin(x)+C2*cos(x),0,1,0)recusado: operacao nao suportada pelo motor <fix_nonlinear_constant>
```

`C1^2` makes the system for the constants nonlinear, and `fix`
declines. Finally, `fix` handles at most two constants. A
third-order family has three, and the signature has no slot for
a second derivative; supplying one more number is read as the
variable slot and refused:

```text
> dsolve(D(y,x,3)==0,y)[exato] <direct> C3 * x^2 + C2 * x + C1

> fix(_,0,1,2)recusado: operacao nao suportada pelo motor <fix_underdetermined>

> fix(C1+C2*x+C3*x^2,0,1,2)recusado: operacao nao suportada pelo motor <fix_underdetermined>

> fix(C1+C2*x+C3*x^2,x,0,1,2,3)erro[aridade] coluna 4: wrong number of arguments for this command

> fix(_,0,1,2,3)recusado: entrada invalida para esta operacao <fix_variable_not_symbol>

> fix(C1+C2*x+C3*x^2,0,1,2,3)recusado: entrada invalida para esta operacao <fix_variable_not_symbol>
```

The four-number form (family, then four numbers, with no
variable named) is read as the variable-slot form and refused
with `<fix_variable_not_symbol>`, distinct from the
`<fix_underdetermined>` of the three-number form above.

The repeated-root families show the value of the derivative
datum. For $y'' + 2y' + y = 0$, the data $y(0) = 1$, $y'(0) = 0$
select $(1 + x)e^{-x}$, while $y(0) = 1$, $y'(0) = -1$ select
$e^{-x}$ alone:

```text
> dsolve(D(y,x,2)+2*D(y,x)+y==0,y)[exato] <constcoef> exp(-x) * C2 * x + exp(-x) * C1

> fix(_,0,1,0)[exato] <determined> exp(-x) * x + exp(-x)

> dsolve(D(y,x,2)+2*D(y,x)+y==0,y)[exato] <constcoef> exp(-x) * C2 * x + exp(-x) * C1

> fix(_,0,1,-1)[exato] <determined> exp(-x)
```

In short: `dsolve` with trailing data is convenient only for
some routes — `<direct>` at any point, `<constcoef>` /
`<linear>` / `<hermite-eigenfunction>` at $x_0 = 0$, and
`<cauchy-euler>` at $x_0 \ne 0$ (§9.7.1 table); `fix` is the
general tool for one- and two-constant families at rational
points. Neither fixes a three-constant family, and neither
fixes an implicit relation.

## 9.8 `ode_series`: power series without a closed form

`ode_series` solves a constant-coefficient equation by series,
from its coefficients and initial values, without recognising
any special function:

```text
ode_series([a_0, ..., a_m], [y(x0), y'(x0), ...], [x0, n])
```

The coefficient list is in **lowest-power first** order, like
`constcoef` (§9.3.3): `[a_0, a_1, a_2]` means
$a_0 y + a_1 y' + a_2 y'' = 0$. Thus `[1,0,1]` is $y'' + y = 0$
and `[1,1]` is $y' + y = 0$ — both palindromic, so they do not
by themselves show the order. An asymmetric list does:
`[2,0,1]` is $y'' + 2y = 0$ (the $\cos(\sqrt{2}\,x)$ expansion)
and `[2,1]` is $y' + 2y = 0$ (the $e^{-2x}$ expansion):

```text
> ode_series([2,0,1],[1,0],[0,5])[exato] 1/6 * x^4 - x^2 + 1

> ode_series([2,1],[1],[0,5])[exato] 2/3 * x^4 - 4/3 * x^3 + 2 * x^2 - 2 * x + 1
```

The initial-value list has one entry per
derivative of the equation: two for a second-order equation,
one for a first-order. The third argument is an optional pair
`[x0, n]`, the centre and the number of terms; it defaults to
`[0, 6]`. The answer has no status tag, just `[exato]` and the
polynomial:

```text
> ode_series([1,0,1],[1,0],[0,5])[exato] 1/24 * x^4 - 1/2 * x^2 + 1

> ode_series([1,0,1],[1,0],[0,6])[exato] 1/24 * x^4 - 1/2 * x^2 + 1

> ode_series([1,0,1],[1,0],[0,7])[exato] -1/720 * x^6 + 1/24 * x^4 - 1/2 * x^2 + 1

> ode_series([1,1],[2],[0,4])[exato] -1/3 * x^3 + x^2 - 2 * x + 2

> ode_series([1,1],[1],[0,6])[exato] -1/120 * x^5 + 1/24 * x^4 - 1/6 * x^3 + 1/2 * x^2 - x + 1

> ode_series([1,0,1],[1,0])[exato] 1/24 * x^4 - 1/2 * x^2 + 1
```

The first line is $\cos x$ to five terms, the second is the same
polynomial because the sixth term of $\cos x$ is zero, and the
third exposes it. `ode_series([1,1],[2],[0,4])` is $2e^{-x}$ to
four terms. The initial values matter, as they should:

```text
> ode_series([1,0,1],[0,1],[0,5])[exato] -1/6 * x^3 + x

> ode_series([1,0,1],[1,1],[0,5])[exato] 1/24 * x^4 - 1/6 * x^3 - 1/2 * x^2 + x + 1

> ode_series([1,2,1],[1,0],[0,5])[exato] -1/8 * x^4 + 1/3 * x^3 - 1/2 * x^2 + 1

> ode_series([0,0,1],[1,0],[0,5])[exato] 1
```

`[0,1]` is $\sin x$ to five terms. `[1,2,1]` is
$y'' + 2y' + y = 0$ with $y(0) = 1$, $y'(0) = 0$, whose closed
form is $(1 + x)e^{-x}$; the series is its expansion, and the
reader can check the coefficients against $e^{-x}$ term by
term. `[0,0,1]` is $y'' = 0$, whose solution with those data is
the constant $1$ — the series is exact, not truncated.

A non-zero centre expands about that point, in powers of
`x - x0`:

```text
> ode_series([1,0,1],[1,0],[1,5])[exato] -1/2 * x^2 + x + 1/2 + 1/24 * (x - 1)^4

> ode_series([1,0,1],[1,0],[2,5])[exato] -1/2 * x^2 + 2 * x - 1 + 1/24 * (x - 2)^4
```

Note the mixed printing: the low-degree part is written in
powers of `x`, and only the highest term appears as a power of
`(x - 1)` or `(x - 2)`. The value at the centre is not the
first term; check `ode_series([1,0,1],[1,0],[1,5])` at `x = 1`:
$-1/2 + 1 + 1/2 = 1$, as required.

The shape of the call is checked strictly. The initial-value
list must match the order, the count must be positive, and
the coefficients and the centre must be integer-valued:
decimal literals are converted to the integer they denote
(`[0.5,0,1]` and `[1.5,0,1]` work), but fraction literals and
non-integer centres are refused with `<not-supported>`. The
third argument, when present, must be a pair; a one- or
three-element third argument gives
`<ode_series_options_requires_pair>`. The malformed calls
refuse by name:

```text
> ode_series([1,0,1],[1])recusado: entrada invalida para esta operacao <invalid-argument>

> ode_series([1,0,1],[1,0],[0,-1])recusado: entrada invalida para esta operacao <invalid-argument>

> ode_series([1],[1],[0,5])recusado: entrada invalida para esta operacao <invalid-argument>

> ode_series([1,0],[1],[0,5])recusado: entrada invalida para esta operacao <not-supported>

> ode_series([pi,1],[1])recusado: entrada invalida para esta operacao <not-supported>

> ode_series([1,0,1],[1,0],[0,5],x)recusado: entrada invalida para esta operacao <ode_series_arity>

> ode_series([1/2,0,1],[1,0],[0,5])recusado: entrada invalida para esta operacao <not-supported>

> ode_series([0.5,0,1],[1,0],[0,5])[exato] 1/96 * x^4 - 1/4 * x^2 + 1

> ode_series([1,0,1],[1,0],[1/2,5])recusado: entrada invalida para esta operacao <not-supported>

> ode_series([1,0,1],[1,0],[0])recusado: entrada invalida para esta operacao <ode_series_options_requires_pair>
```

The `[pi,1]` case shows that `pi` is accepted as an initial
value but not as a coefficient: `ode_series([1,0,1],[pi,0],
[0,5])` gives the `pi`-scaled series `1/24 * pi * x^4 - 1/2 *
pi * x^2 + pi`. Use `ode_series` when you need the first terms
of a solution at a point — for example to seed a numerical
method — rather than when a closed form is wanted; when a
closed form exists, `dsolve` finds it and `ode_series` only
reproduces its Taylor coefficients.

## 9.9 Declared functions: `y = function(x)` and `D(y(x), x)`

Most of this chapter used `D(y,x)` for the derivative of a
symbol $y$ that was never defined. That works inside `dsolve`
and `diff`, because the engine treats an undeclared symbol as a
formal function of the differentiation variable. Outside those
contexts the engine is stricter: to speak about `y(x)` as an
application of a function, declare it first:

```text
> y = function(x)declared: y = function(x)

> D(y,x)[exato] derivative(y,list(1))

> D(y(x),x)[exato] derivative(y,list(1))

> diff(y(x),x)[exato] derivative(y,list(1))

> dsolve(D(y(x),x)+1==0,y)[exato] <direct> -x + C1

> y(x)[exato] y
```

The declaration binds the name `y` to a one-variable function
of `x`. After it, `D(y,x)` and `D(y(x),x)` are interchangeable,
and both print the formal derivative as
`derivative(y,list(1))` — the engine's spelling for $y'$ when
the function itself is unknown. `y(x)` alone prints as `y`.
The declaration is a session binding, visible in `:vars`:

```text
> y = function(x)declared: y = function(x)

> :varsbindings de sessao:
  y = function(x)
```

Before the declaration, an application of an undeclared name is
an error, and after the declaration an application with the
wrong argument is a syntax error. The block begins with the
declaration itself, so the two `y(...)` lines are the
*after*-declaration cases (in a fresh session, without it,
they would be `erro[nome-desconhecido]`, not `erro[sintaxe]`):

```text
> y = function(x)declared: y = function(x)

> f(x)erro[nome-desconhecido] coluna 1: unknown user function 'f': declare it first with 'NAME = function(v)' (or pass dep/var to dsolve: 'dsolve(eq, y, x)')

> y(z)erro[sintaxe] coluna 1: function application must match its declaration ('name = function(v)': only the declared variable is accepted)

> y(x+1)erro[sintaxe] coluna 1: function application must match its declaration ('name = function(v)': only the declared variable is accepted)
```

The declared-variable restriction is strict: only the exact
declared variable, not a multiple of it or an expression in it,
may be applied. An undeclared symbol in `D` is refused with
the named tag `<function_status_undeclared>`:

```text
> D(q,x)recusado: entrada invalida para esta operacao <function_status_undeclared>
```

With a declaration in place, the product and chain rules apply
to the formal derivative, and repeated differentiation nests
correctly:

```text
> y = function(x); D(D(y,x),x)declared: y = function(x)
[exato] derivative(y,list(2))

> y = function(x); D(sin(y)*x,x)declared: y = function(x)
[exato] cos(y) * derivative(y,list(1)) * x + sin(y)

> y = function(x); D(x*D(y,x),x)declared: y = function(x)
[exato] derivative(y,list(1)) + x * derivative(y,list(2))

> y = function(x); diff(y(x)*x,x)declared: y = function(x)
[exato] derivative(y,list(1)) * x + y

> z = function(w); D(z,w)declared: z = function(w)
[exato] derivative(z,list(1))
```

The semicolon form `y = function(x); D(y,x)` declares and
differentiates in one line; the declaration takes effect for
the second command. `clear` removes the declaration, and the
name is undeclared again:

```text
> y = function(x)declared: y = function(x)

> D(y,x)[exato] derivative(y,list(1))

> clear

> D(y,x)recusado: entrada invalida para esta operacao <function_status_undeclared>
```

Declarations do not overwrite the catalog or existing values
silently. `k = 3` followed by `k = function(t)` rebinds `k` as
a function (the numeric binding is replaced, and `k(t)`
prints as `k`), but `sin = function(x)` is refused because
`sin` is reserved:

```text
> k = 3[exato] 3

> k = function(t)declared: k = function(t)

> k(t)[exato] k

> sin = function(x)erro[sintaxe] coluna 1: reserved name 'sin': cannot bind over catalog names or commands
```

For `dsolve`, the declaration is a convenience, not a
requirement: `dsolve(D(y,x,2)+y==0, y)` works without it, and
`dsolve(D(y(x),x)+1==0, y)` works with it. The declaration
matters when the derivative itself is the object of study —
differentiating a product involving an unknown function, or
writing a derivative in the form `D(y(x), x)` rather than the
shorthand `D(y, x)`.

## 9.10 Refusals, collected

Every refusal in this chapter falls into one of four channels,
and the channel tells you whether to change the input, the
mathematics, or your expectations:

| Channel | Example | Meaning |
|---|---|---|
| `recusado: entrada invalida para esta operacao <...>` | `<dsolve_equation_form_requires_relation>`, `<invalid-argument>` | the call is malformed for this command |
| `recusado: operacao nao suportada pelo motor <...>` | `<nonlinear_dependent_term>`, `<coefficient_unsupported_form>` | well-formed, but outside the recognised routes |
| `parcial: limite de recurso do motor atingido ... <resource-limit>` | `dsolve(homog,(v+1)/v)` | resource budget exhausted; no result is guaranteed |
| `erro[...]` | `erro[aridade]`, `erro[nome-desconhecido]` | parser/session error, before any mathematics |

### 9.10.1 Unknown classes: the refusal lists seven names

An unknown class name is refused with seven class names, in
fixed order — useful, but not the full vocabulary: the list
omits the three working classes `bessel`, `riccati` and
`parabolic_cylindrical` (§9.3.8, §9.5.3), so do not read it as
an exhaustive catalogue:

```text
> dsolve(talmint,void,1)recusado: entrada invalida para esta operacao <classes:direct,separable,linear,constcoef,exact,homog,bernoulli>

> dsolve(foo,1)recusado: entrada invalida para esta operacao <classes:direct,separable,linear,constcoef,exact,homog,bernoulli>

> dsolve(Direct,x,2)recusado: entrada invalida para esta operacao <classes:direct,separable,linear,constcoef,exact,homog,bernoulli>
```

Class names are case-sensitive: `Direct` is not `direct`.
`laplace` is refused differently, with its own tag, because it
names a transform the engine knows about but does not provide:

```text
> dsolve(laplace,1)recusado: operacao nao suportada pelo motor <no_laplace_transform>
```

### 9.10.2 Malformed calls

A missing dependent variable, a missing relation, or a wrong
number of trailing arguments all refuse by name:

```text
> dsolve(D(y,x)==y)erro[aridade] coluna 7: wrong number of arguments for this command

> dsolve(y+y,y)recusado: entrada invalida para esta operacao <dsolve_equation_form_requires_relation>

> dsolve(D(y,x,2)+y==0,y,x,0)recusado: entrada invalida para esta operacao <dsolve_arg_count>

> dsolve(D(y,x,2)+y==0,y,y)recusado: entrada invalida para esta operacao <dependent_is_variable>

> dsolve(direct,x)recusado: entrada invalida para esta operacao <dsolve_equation_form_requires_relation>

> dsolve(bernoulli,1,1,2,3)ausente: o motor nao produziu resultado matematico <not-proven>
```

The last line is a fourth, rarer channel: `ausente`, "absent" —
the engine produced no result at all, tagged
`<not-proven>`. Do not confuse it with a refusal of the input;
the input was accepted, and the engine simply did not prove
anything.

### 9.10.3 Equations outside the routes

Nonlinear dependent terms, and $x$-dependent coefficients in
unrecognised forms, refuse with the two tags that cover most
of the chapter's failures:

```text
> dsolve(D(y,x)^2+y==0,y)recusado: operacao nao suportada pelo motor <nonlinear_dependent_term>

> dsolve(D(y,x,2)+D(y,x)^2==0,y)recusado: operacao nao suportada pelo motor <nonlinear_dependent_term>

> dsolve(D(y,x,2)+y^2==0,y)recusado: operacao nao suportada pelo motor <nonlinear_dependent_term>

> dsolve(D(y,x,2)+sin(y)==0,y)recusado: operacao nao suportada pelo motor <nonlinear_dependent_term>

> dsolve(D(y,x,2)+x^2*y==0,y)recusado: operacao nao suportada pelo motor <coefficient_unsupported_form>

> dsolve(D(y,x,2)+x*D(y,x)+y==0,y)recusado: operacao nao suportada pelo motor <coefficient_unsupported_form>
```

Note the first-order exception: `D(y,x)+y^2==0` is separable and
is solved (§9.4.2); `D(y,x,2)+y^2==0` is second order and is
refused. The `D` operator itself refuses with its own tags
when the variable or the order is missing or invalid:

```text
> D(sin(x))recusado: entrada invalida para esta operacao <derivative_missing_variable>

> D(y,x,0)recusado: entrada invalida para esta operacao <function_status_undeclared>

> D(y,x,1.5)recusado: entrada invalida para esta operacao <derivative_order_invalid>
```

## 9.11 A worked session, and a quick reference

A complete session: solve the oscillator, pin it to data,
series-expand the same equation, and check a special-function
gate. Each step uses a different tool from the chapter, and
each answer is read by its status:

```text
> dsolve(D(y,x,2)+y==0,y)[exato] <constcoef> cos(x) * C1 + sin(x) * C2

> fix(_,0,1,0)[exato] <determined> cos(x)

> ode_series([1,0,1],[1,0],[0,5])[exato] 1/24 * x^4 - 1/2 * x^2 + 1

> dsolve(D(y,x,2)+(1/x)*D(y,x)+(1-1/x^2)*y==0,y)[exato] <special-ode> BesselY(1,x) * C2 + BesselJ(1,x) * C1
condicoes:
greater(x,0)

> dsolve(D(y,x,2)+(2-x^2)*y==0,y)recusado: operacao nao suportada pelo motor <coefficient_unsupported_form>
```

The `fix` answer is `cos(x)`; the series is its Taylor
expansion to five terms; the Bessel call succeeds because its
shape matches the gate exactly; and the Hermite call with
coefficient `2` refuses because `2` is not an eigenvalue. Four
different outcomes, four different reasons — all of them
readable from the status line alone.

### Quick reference

| Command | Input | Success | Refuses / other status |
|---|---|---|---|
| `dsolve(eq, y)` | relation in `D(y,x[,n])` | `[exato] <constcoef>` / `<direct>` / `<linear>` / `<separable>` / `<cauchy-euler>` / `<parametric-coefficients>` / `<special-ode>` / `<hermite-eigenfunction>` | `<nonlinear_dependent_term>`, `<coefficient_unsupported_form>`, `<dsolve_equation_form_requires_relation>` |
| `dsolve(eq, y, x, x0, y0[, y'])` | initial data | same statuses, constants gone | `<dsolve_ivp_underdetermined>`, `<dsolve_ivp_inconsistent>`, `<dsolve_arg_count>` |
| `dsolve(direct, f, n)` | right-hand side, order | `[exato] <generic>` | `<invalid-argument>`, `<dsolve_equation_form_requires_relation>` |
| `dsolve(linear, p, q)` | $y' + p\,y = q$ | `[exato] <generic>` | as above |
| `dsolve(constcoef, [p0..], q)` | lowest-first coefficients, RHS | `[exato] <generic>` | `<not-supported>` (repeated roots, some RHS), `<dsolve_equation_form_requires_relation>` |
| `dsolve(exact, M, N)` | $M\,dx + N\,dy = 0$ | `[exato] <generic>` $\varphi == C1$ | `<not-supported>` if not exact |
| `dsolve(homog, F)` | $y' = F(y/x)$ | `[exato] <generic>` | `<resource-limit>` |
| `dsolve(bernoulli, P, Q, n)` | $y' + P\,y = Q\,y^n$ | `[exato] <generic>` | `<resource-limit>` |
| `dsolve(separable, A, B)` | $y' = A(x) B(y)$ | `[exato] <generic>` | — |
| `dsolve(bessel, nu[, var])` | order, optional variable | `[exato] <generic>`, `greater(var,0)` | — |
| `dsolve(riccati, A, B, C, particular)` | $y' = A + B y + C y^2$, constant particular | `[exato] <generic>` | `<resource-limit>` for a non-particular constant; tag-less refusal if `particular` omitted |
| `dsolve(parabolic_cylindrical, a)` | non-negative integer, or symbol | `[exato] <generic>` | `<invalid-argument>` for non-integer / negative numeric `a` |
| `fix(family, x0, y0[, y'])` | family, data | `[exato] <determined>` | `<fix_underdetermined>`, `<fix_inconsistent>`, `<fix_nonlinear_constant>`, `<fix_non_rational_coefficient>`, `<fix_variable_not_symbol>` |
| `ode_series([a..], [y..], [x0, n])` | coefficients lowest-first, integer-valued, initials | `[exato]` polynomial, 6 terms by default | `<invalid-argument>`, `<not-supported>`, `<ode_series_arity>`, `<ode_series_options_requires_pair>` |
| `y = function(x)` | declaration | `declared: y = function(x)` | `erro[sintaxe]` for reserved names |
| `D(y(x), x)` | after declaration | `derivative(y,list(1))` | `<function_status_undeclared>`, `<derivative_missing_variable>` |

### Summary

- `dsolve` has two forms: the equation form, which recognises
  the route and reports it as `<constcoef>`, `<direct>`,
  `<linear>`, `<separable>`, `<cauchy-euler>`,
  `<parametric-coefficients>`, `<special-ode>`,
  `<hermite-eigenfunction>`; and the class form, which names
  the route and always reports `<generic>`. The `constcoef`
  list and the `ode_series` list are both lowest-power first.
  Three further classes — `bessel`, `riccati` and
  `parabolic_cylindrical` — work but are absent from both the
  `edo` help block and the seven-name refusal list. Class forms
  take at most one trailing variable name and no initial data.
- Constant-coefficient equations are solved exactly, including
  repeated roots (extra factor of `x`), irrational and decimal
  frequencies (printed exactly), and resonant right-hand sides.
  The printed form is the engine's, not always simplified.
- First-order equations route to `<linear>` or `<separable>`
  by shape; separable answers are relations with
  `condicoes:` and `solucoes_singulares:`. The logistic
  equation is the separable case $y' = y - y^2$.
- Special families are recognisers with gates: Airy on
  $y'' \pm x y = 0$ (and its $k^{1/3}$ scalings), Bessel on
  $y'' + y'/x + (1 - \nu^2/x^2)y = 0$ with `greater(x,0)`,
  and the Hermite eigenfunction gate on $y'' + (2n+1 - x^2)y =
  0$ only — returning one eigenfunction, not a general
  solution. Nearby shapes refuse by name.
- `fix` pins a one- or two-constant family to data at a
  rational point; `dsolve` trailing initial data are
  route-specific — `<direct>` at any $x_0$, `<constcoef>` and
  `<linear>` and `<hermite-eigenfunction>` at $x_0 = 0$,
  `<cauchy-euler>` at $x_0 \ne 0$, and `<special-ode>` /
  `<airy-parametric>` / `<parametric-coefficients>` /
  `<separable>` refused. `<special-ode>` and `<airy-parametric>`
  answers (and `dsolve(bessel, ...)` class answers) do not bind
  `_`. Neither `dsolve` data nor `fix` fixes a three-constant
  family or an implicit relation.
- `ode_series` expands a constant-coefficient equation at a
  centre to a chosen number of terms, defaulting to six terms
  at `0`, with no closed form claimed.
- `y = function(x)` declares a function; `D(y(x), x)` then
  differentiates it formally, printing `derivative(y,list(1))`
  and applying the product and chain rules to that symbol.
- Unknown classes refuse with the vocabulary listed:
  `direct,separable,linear,constcoef,exact,homog,bernoulli`
  (seven names only — `bessel`, `riccati` and
  `parabolic_cylindrical` are omitted). The refusal names the failure — nonlinear term, unsupported
  coefficient form, underdetermined or inconsistent data,
  non-rational coefficient — and that name is usually the
  whole diagnosis.

With `dsolve` choosing its route, `fix` pinning the family,
and `ode_series` expanding what cannot be closed, the REPL
covers the ordinary differential equation in three registers:
the closed form, the particular solution, and the series.
