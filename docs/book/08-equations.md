# Chapter 8 — Solving Equations

> *The symmath REPL (`smu_adapter`) — REPL syntax only. Every example in this
> chapter was captured by running the existing binary
> (`printf '...' | timeout 10 ./build/ui/smu_adapter`); nothing was built
> and no C++ API is used anywhere in this chapter.*

---

Solving is where the REPL stops being a calculator and starts being an
argument. Three commands carry the chapter, and they ask three different
questions:

- `eq(l, r)` asks whether two expressions are *the same* — and, unusually,
  it is allowed to say that it does not know. A decided answer is
  `<decidido> verdadeiro` or `<decidido> falso`; an undecided answer is
  the relation `l==r` printed back, unchanged in meaning, with no verdict
  at all.
- `solve(eq, x)` asks for the values of `x` that make a relation true.
  `solve([eq1, ...], [x, y])` asks the same question of a system. A
  successful answer carries a status — most often `<complete>` — and a
  list of solutions, or a proof that there are none.
- `at(expr, solutions)` substitutes a solution list produced by
  `solve` into a fresh expression, one value per solution.

Around those three sits `fix`, which does not solve an equation but
fixes the arbitrary constants of a *family* produced by `dsolve` (Chapter
4's differential equations, used here only as the source of families):
give it the value and, when needed, the derivative of a family at one
point, and it returns the single member of the family that passes
through that point.

The banner and prompt are as in Chapter 1, and `:help` introduces the
family in one line:

```text
sm-ui 0.1 (rev a358a6d8) | nucleo C99 puro | catalogo confirmado: 174 funcs, 3 consts | digite ':help'

> :helpcomandos por familia (catalogo confirmado):
  algebraica: simplify expand factor together apart cancel texp treduce numv
  calculo:    diff(f,x[,n]) intg(f,x[,a,b]) lim(f,x,a) taylor(f,x,x0,n)
  equacoes:   eq(l,r) solve(eq,x) solve([eq1,..],[x,y])
  ...
  edo:        dsolve(D(y,x,2)+y==0, y)    ou por classe: direct f,n |
              ...
              fix(family, x0, y0[, y'(x0)]) fixa as constantes apos dsolve;
              fix(family, x, x0, y0[, y'(x0)]) forma com variavel explicita
  ...
lhs == rhs decide equivalencia
```

The line `lhs == rhs decide equivalencia` is the whole theory of `==`
in one sentence. A bare `==` line and an `eq(l, r)` call decide the
*same* equivalence, and this chapter uses them interchangeably except
where the difference matters — which is exactly where `solve` enters:
`eq(2*x+3, 0)` does not decide anything, but `solve(2*x+3==0, x)` does.
The distinction between deciding an identity and solving a relation is
the subject of §8.2; everything after it assumes you have it.

A word on language. The program's own words — `verdadeiro`, `falso`,
`sem solucoes (conjunto vazio provado)`, `condicoes`, `recusado`,
`ausente` — are Portuguese and are quoted verbatim. English is used for
the explanation; the outputs are not translated, because a mistranslated
status tag is a wrong status tag.

## 8.1 Reading a solution: `<complete>`, lists, and `condicoes`

Start with the smallest possible questions and read the shape of the
answer before worrying about its content:

```text
> solve(2*x+3==0,x)[exato] <complete> x=-3/2

> solve(x^2-5*x+6==0,x)[exato] <complete> resultados:
1) x=2
2) x=3

> solve(x+1==x+2,x)[exato] <complete> sem solucoes (conjunto vazio provado)

> solve(x==x,x)[exato] <complete> x: qualquer valor

> solve(x==y,x)[exato] <complete> x=y
```

Four shapes, four meanings:

1. **One solution** is printed bare after `<complete>`: `x=-3/2`.
   No `resultados:` header, no numbering.
2. **Several solutions** are printed as a numbered `resultados:` list,
   one `x=<value>` per line. Multiplicity is *not* reported: a double
   root appears once (§8.3.1).
3. **No solution** is a proof, not a failure: `sem solucoes (conjunto
   vazio provado)` — "no solutions (empty set proved)". The `[exato]`
   tag and the `<complete>` status mean the engine has shown the set to
   be empty, for example `x+1==x+2` (which reduces to `1==2`). The
   claim is over the engine's full domain, including complex values
   (for polynomial and rational routes — §8.7's trigonometric route
   is real), which is why `x^2+1==0` is *not* empty (§8.3.1): it has
   the solutions `x=I` and `x=0-1I`. `<complete>` is completeness
   *under the conditions presented*: a parametric answer such as
   `x=-b/a` (§8.4) is complete only under `nonzero(a)`, and the
   excluded case (`a=0`) is a different problem, not a gap in the
   list.
4. **Every value** is `x: qualquer valor` — "any value". This is the
   identity case: `x==x`, `1==1`, `0*x==0`, `sin(x)==sin(x)` (§8.7).
   `x==y` is the parametric cousin: every `x`, because `x` is expressed
   through the free symbol `y`.

The `[exato]` prefix is the precision claim: exact, symbolic values,
no rounding. The angle-bracket word is the completeness claim. In the
bulk of this chapter they travel together — `[exato] <complete>` — but
§8.7 and §8.8 show `<branch-limited>` and `<unknown>` answers wearing
`[estado-desconhecido]` instead, and §8.6 shows the `[aproximado]`
answers of `roots` and `find_root`. Never read `[exato]` alone as "this
list is exhaustive"; read the angle bracket for that.

### 8.1.1 `condicoes:` — part of the answer, not decoration

Some `<complete>` answers carry a `condicoes:` block. It states the
assumptions under which the printed solutions are the solutions:

```text
> solve(a*x+b==0,x)[exato] <complete> x=-b * a^(-1)
condicoes:
nonzero(a)

> solve(1/(x-1)==2,x)[exato] <complete> x=3/2
condicoes:
x != 1

> solve(1/(x^2-1)==1,x)[exato] <complete> resultados:
1) x=2^(1/2)
2) x=-2^(1/2)
condicoes:
x != 1, x != -1

> solve(sin(x)==1/2,x)[exato] <complete> resultados:
1) x=1/6 * pi + 2 * pi * k
2) x=5/6 * pi + 2 * pi * k
condicoes:
integer(k)
```

Three kinds recur, but they are not all the same kind of thing.
Separate them:

| Information | Example | What to do with it |
|---|---|---|
| Input hypothesis | `a > 0` | Use it to deduce `a != 0`. |
| Original domain | `x != 1` | Preserve even after clearing denominators. |
| Case condition | `nonzero(a)` | Attach it to the formula `x=-b/a`; treat `a=0` separately. |
| Generated parameter | `integer(k)` | Keep it with the periodic family; it indexes the family, it does not restrict the parameter. |
| Method information | `metodo:...` | Display separately; it does not restrict the solution. |

`nonzero(a)` says the derivation divided by `a`: if `a` is zero the
equation is `b==0`, a different problem, and the full classification
is: `a != 0` gives `x = -b/a`; `a == 0` and `b == 0` gives any `x`
in the domain; `a == 0` and `b != 0` gives the empty set (§8.4).
`x != 1` says the equation was a rational expression with a pole
there (for `(x^2-1)/(x-1)` at `x=1` it is a *removable*
singularity, §8.3.4), and the point is excluded even though the
cleared polynomial would accept it. `integer(k)` says the solution
is a periodic family indexed by an integer (§8.7). Inequality
answers carry a fourth kind — a `metodo:` line (§8.9). The rule is
absolute: **a solution printed with `condicoes:` is conditional, and
quoting it without the condition changes its meaning.**
`solve(a*x+b==0,x)` is not "the solution is `-b/a`"; it is "if `a`
is nonzero, the solution is `-b * a^(-1)`." The same applies to the
quadratic formula of §8.4: with `a=0` it does not apply — the
equation falls back to the linear case `b*x + c == 0`.

### 8.1.2 The pretty form and the list form

A top-level `solve` prints the pretty form above. The same call, bound
to a name or wrapped in `eval`, prints the *list form* — a flat list
of `(variable == value)` rules, in the same order as the `resultados:`:

```text
> solve(x^2-2==0,x)[exato] <complete> resultados:
1) x=-2^(1/2)
2) x=2^(1/2)

> s = solve(x^2-2==0,x)[exato] list((x==-2^(1/2)),(x==2^(1/2)))

> s[exato] list((x==-2^(1/2)),(x==2^(1/2)))

> eval(solve(x^2-2==0,x))[exato] list((x==-2^(1/2)),(x==2^(1/2)))

> eval(solve(x^3-2==0,x))[exato] list((x==rootof(-2 + x^3,0)),(x==rootof(-2 + x^3,1)),(x==rootof(-2 + x^3,2)))
```

The mathematics of the *solutions* is identical; the presentation is
not the only difference. **The list form does not carry
`condicoes:`** — a binding drops them. The list form is the one `at`
consumes (§8.10), and it is the form that survives in a binding, but
a stored `s` no longer says `nonzero(a)`, `x != 1`, or `integer(k)`.
Three consequences follow. First, `eval(solve(...))` is not a second
solver — it is the same solver with the pretty printer switched off,
and it can expose internal spellings such as
`rootof(-2 + x^3, 0)`. Second, a binding does not re-solve: `s` above
is a stored list, and `at(x, s)` substitutes from it (§8.10) without
re-checking the original conditions. Third, to recover the conditions
after `s = solve(...)`, re-run the call in the pretty form (top-level
`solve`, not `eval`): only that form prints `condicoes:`. The same
applies to an identity family: `s = solve(x+1==x+2,x)` is refused
(`<solve_no_solutions>`, §8.10.1), so no binding is ever made.

The pretty form is the default display. Changing the display mode
changes the notation of the same values, as one capture shows:

```text
> format canonical
> solve(x^2-2==0,x)[exato] <complete> resultados:
1) x=mul(-1,pow(2,1/2))
2) x=pow(2,1/2)

> format pretty
> solve(x^2-2==0,x)[exato] <complete> resultados:
1) x=-2^(1/2)
2) x=2^(1/2)
```

All transcripts in this chapter are in the default (infix) display,
except the two lines above, which are there precisely to show what
`format` does and does not change: the solutions, the order, and the
`<complete>` status are untouched.

Stored hypotheses (Chapter 6, §6.12.1) interact with this section
through `assuming(H, solve(...))` and `assuming(H, refine(...))`:
the evaluation uses `H` (e.g. `assuming(assumptions(a>b),
refine(sqrt((a-b)^2)))` gives `a - b`), but the resulting list form
carries no conditions, exactly as with a plain `solve`. The
conditions of the original call are only recoverable by re-running
it in the pretty form.

### 8.1.3 `=` binds, `==` relates

A session remembers bindings, but `solve` does not consult them for the
unknown — the unknown is the second argument, and bindings of that name
are irrelevant to it:

```text
> solve(x==1,x)[exato] <complete> x=1

> x=3[exato] 3

> solve(x==1,x)[exato] <complete> x=1

> x+1[exato] 4

> clear
> x+1[exato] x + 1
```

After `x=3`, ordinary evaluation uses `3` (`x+1` gives `4`), but
`solve(x==1,x)` still gives `x=1`: solving is about the symbol, not
about its current value. `clear` forgets the binding, and `x+1` is
symbolic again. Confusing the two equals signs is the commonest
beginner error in this chapter: `x = 3` *stores* a value, `x == 3`
*asserts a relation*, and `solve(x==3,x)` *finds* the value that makes
the assertion true. `:vars` lists the bindings; `solve` never appears
there.

## 8.2 `eq(l, r)` and bare `==`: deciding equivalence

`eq(l, r)` takes two expressions and decides whether they denote the
same value for all values of their symbols. It has exactly three
kinds of answer, and the third is the one beginners miss:

```text
> eq(x^2+2*x+1,(x+1)^2)[exato] <decidido> verdadeiro

> eq(x+1,x+2)[exato] <decidido> falso

> eq(x^2+1,(x+1)^2)[exato] x^2 + 1==(x + 1)^2
```

1. **`<decidido> verdadeiro`** — decided true. The two sides are
   equivalent as identities.
2. **`<decidido> falso`** — decided false. They are not equivalent.
3. **A bare relation** `l==r` — *undecided*. The engine has not
   decided, and the printed relation is not a verdict. It is the
   question, handed back. In particular it is not "false": the third
   line above is mathematically false as an identity (the sides agree
   only at `x=0`), and the engine says so only by silence.

A bare `==` line decides exactly the same way, because `:help` says
`lhs == rhs decide equivalencia`:

```text
> x == x[exato] <decidido> verdadeiro

> 1 == 2[exato] <decidido> falso

> x == 1[exato] x==1

> sin(x) == cos(x)[exato] sin(x)==cos(x)

> 2*x+3 == 0[exato] 2 * x + 3==0

> eq(2*x+3,0)[exato] 2 * x + 3==0

> eq(2*x+3,2*x+3)[exato] <decidido> verdadeiro
```

Note the last two: `eq(2*x+3, 0)` is undecided, while
`eq(2*x+3, 2*x+3)` is decided true. `eq` decides *identities*, not
*satisfiability*: "is `2*x+3` identically `0`?" is decidable only
trivially, but "for which `x` is it `0`?" is `solve`'s question. This
is the chapter's central division of labour.

### 8.2.1 What `eq` decides true

Polynomial normalisation is the workhorse. Expansion, collection, and
folding make the two sides the same polynomial, and the answer is
`verdadeiro`:

```text
> eq((x+y)^2,x^2+2*x*y+y^2)[exato] <decidido> verdadeiro

> eq(x^2-1,(x-1)*(x+1))[exato] <decidido> verdadeiro

> eq(2*x, x+x)[exato] <decidido> verdadeiro

> eq(x/2,1/2*x)[exato] <decidido> verdadeiro

> eq(1/2+1/3,5/6)[exato] <decidido> verdadeiro

> eq(expand((x+1)^2),x^2+2*x+1)[exato] <decidido> verdadeiro

> eq(factor(x^2-4),(x-2)*(x+2))[exato] <decidido> verdadeiro
```

`eq` also decides through the calculus and algebra commands, because
it decides the *values* of its arguments:

```text
> eq(intg(sin(u),u,0,x),1-cos(x))[exato] <decidido> verdadeiro

> eq(diff(intg(sin(u),u,0,x),x),sin(x))[exato] <decidido> verdadeiro

> eq(intg(exp(u),u,0,x),exp(x)-1)[exato] <decidido> verdadeiro

> eq(grad(x^2+y^2,[x,y]),list(2*x,2*y))[exato] <decidido> verdadeiro

> eq(n_sum(k,k,1,4),10)[exato] <decidido> verdadeiro
```

Trigonometric and exponential identities are decided when the engine
has a reduction for them:

```text
> eq(sin(x)^2+cos(x)^2,1)[exato] <decidido> verdadeiro

> eq(cos(x)^2,1-sin(x)^2)[exato] <decidido> verdadeiro

> eq(exp(x)*exp(y), exp(x+y))[exato] <decidido> verdadeiro

> eq(exp(2*x),exp(x)^2)[exato] <decidido> verdadeiro

> eq(log(e),1)[exato] <decidido> verdadeiro

> eq(exp(1),e)[exato] <decidido> verdadeiro
```

And plain numbers, including a decimal that is exactly a rational:

```text
> eq(2^10,1024)[exato] <decidido> verdadeiro

> eq(1/2,0.5)[exato] <decidido> verdadeiro

> eq(sqrt(4),2)[exato] <decidido> verdadeiro

> eq(4^(1/2),2)[exato] <decidido> verdadeiro

> eq(pi,pi)[exato] <decidido> verdadeiro
```

### 8.2.2 What `eq` decides false — and the pattern behind it

Every `falso` example captured for this chapter has the same shape:
after folding, the two sides differ by a *nonzero constant*:

```text
> eq(x,x+1)[exato] <decidido> falso

> eq(x^2+1,x^2)[exato] <decidido> falso

> eq(x^2-1,x^2)[exato] <decidido> falso

> eq(2*x+1,2*x+2)[exato] <decidido> falso

> eq(1/2+1/3,4/5)[exato] <decidido> falso

> eq(sqrt(4),-2)[exato] <decidido> falso

> eq(1/3,0.333)[exato] <decidido> falso
```

`x` versus `x+1`, `x^2+1` versus `x^2`, `2*x+1` versus `2*x+2` — the
difference is `∓1` in each case. The engine folds the difference, sees
a nonzero constant, and decides false. Contrast the near-identical
pairs it does *not* decide:

```text
> eq(2*x+1,x+2)[exato] 2 * x + 1==x + 2

> eq(x^2,x+1)[exato] x^2==x + 1

> eq(x-y,y-x)[exato] x - y==y - x

> eq(x^2+2*x+1,x^2)[exato] x^2 + 2 * x + 1==x^2
```

Here the difference is a nonconstant polynomial (`x-1`, `x^2-x-1`,
`2*x+1`, …), and the engine declines to decide. Do not read a pattern
into this beyond what the captures show — but do use the practical
rule it suggests: **if `eq` returns a bare relation, the difference of
the two sides is not a constant (or not a difference the engine folds
in one step).** To decide such a case, either rewrite one side first
(`expand`, `factor`, `treduce`, `diff`, `intg`) and call `eq` on the
rewritten forms — as in the decided examples above — or settle for
knowing that the identity is *not* obvious to this engine.

Two further cautions. First, decimals are exact rationals, not
approximations, and `eq` decides them: `eq(pi, 3.141592653589793)`
decides `<decidido> falso` — it does not say "close enough" — and
likewise `eq(2^(1/2), 1.4142135623730951)` decides `falso`:

```text
> eq(pi, 3.141592653589793)[exato] <decidido> falso

> eq(2^(1/2),1.4142135623730951)[exato] <decidido> falso
```

Second, a radical written two ways is decided, in either order:

```text
> eq(sqrt(2),2^(1/2))[exato] <decidido> verdadeiro

> eq(2^(1/2),sqrt(2))[exato] <decidido> verdadeiro
```

`sqrt(2)` and `2^(1/2)` are the same value, and `eq` decides
both spellings `<decidido> verdadeiro`. Other closed forms fold
the same way — `eq(sqrt(4),2)` decides true, and
`eq(sqrt(2)^2,2)` decides true — so if a root matters, `eq` on
these spellings is enough; `solve` (§8.3) is the route for
finding roots, not for deciding this identity.

### 8.2.3 What `eq` does not decide

The undecided list is long, and it is the honest boundary of the
command:

```text
> eq(log(exp(x)),x)[exato] log(exp(x))==x

> eq(exp(log(x)),x)[exato] exp(log(x))==x

> eq(sqrt(x^2),x)[exato] (x^2)^(1/2)==x

> eq(sin(2*x),2*sin(x)*cos(x))[exato] sin(2 * x)==2 * sin(x) * cos(x)

> eq(sin(x+pi), -sin(x))[exato] sin(x + pi)==-sin(x)

> eq(log(x*y),log(x)+log(y))[exato] log(x * y)==log(x) + log(y)

> eq(2^x,x^2)[exato] 2^x==x^2

> eq(1/x,x^(-1))[exato] x^(-1)==x^(-1)
```

Several of these are true identities in the right domain
(`log(exp(x))==x`, `log(x*y)==log(x)+log(y)`, the double-angle
formula), and one is false in general (`sqrt(x^2)==x` fails for
negative `x`). `eq` decides none of them. The engine makes no domain
assumptions here: it will not assume `x>0` to cancel `log` and `exp`,
and it will not assume `x` real to drop an absolute value. That
restraint is a feature when you are proving, and a nuisance when you
are checking — and it is why §8.10's `at` is the right tool for
"does this hold at *these* values?": `eq` decides identities for all
values, `at` checks values at specific solutions.

Arity is strict:

```text
> eq(1)erro[aridade] coluna 3: wrong number of arguments for this command

> eq(1,2,3)erro[aridade] coluna 3: wrong number of arguments for this command
```

`eq` takes exactly two arguments. (A one-argument or three-argument
call never reaches the mathematics.)

## 8.3 One variable: polynomials, rationals, and the shape of a root set

The single-variable form is `solve(relation, variable)`, where the
relation is an `==` (or, in §8.9, an inequality) and the variable is a
symbol. The relation may have `x` on both sides; `solve` moves it.
It may be given as a product, a quotient, or a nested call; `solve`
normalises first.

### 8.3.1 Linear and quadratic equations

```text
> solve(2*x+3==0,x)[exato] <complete> x=-3/2

> solve(3*x-6==0,x)[exato] <complete> x=2

> solve(x/2==3,x)[exato] <complete> x=6

> solve(2*x+3==5,x)[exato] <complete> x=1

> solve(x^2-5*x+6==0,x)[exato] <complete> resultados:
1) x=2
2) x=3

> solve(x^2-1==0,x)[exato] <complete> resultados:
1) x=-1
2) x=1

> solve(x^2-2*x+2==0,x)[exato] <complete> resultados:
1) x=1+1I
2) x=1-1I

> solve(2*x^2-3*x+1==0,x)[exato] <complete> resultados:
1) x=1/2
2) x=1
```

Three things to notice. First, complex roots are ordinary roots:
`x^2+1==0` gives `x=I` and `x=0-1I` (order: positive imaginary part
first in this capture), and `x^2-2*x+2==0` gives `1±I`. The engine
works over the complex numbers by default; "no real solution" is not
a refusal here (§8.3.2). Second, the order of `resultados:` is the
engine's, not sorted order: `solve(-x^2+1==0,x)` prints `x=1` then
`x=-1`, and `solve(2*x^2-3*x+1==0,x)` prints `1/2` then `1`. Do not
sort the list in your head and then quote it; quote the capture.
Third, multiplicity collapses for numeric repeated roots:

```text
> solve(x^2==0,x)[exato] <complete> x=0

> solve(x^2+2*x+1==0,x)[exato] <complete> x=-1

> solve(2*x^2-4*x+2==0,x)[exato] <complete> x=1

> solve(x^3-3*x^2+3*x-1==0,x)[exato] <complete> x=1
```

`(x-1)^2==0`, `(x-1)^2` scaled, and `(x-1)^3` all give the single
line `x=1` — one entry per *distinct* root. The parametric analogue
behaves differently (§8.4): `solve(x^2-2*a*x+a^2==0,x)` prints `x=a`
twice. The safe statement is that `<complete>` lists distinct roots
when the coefficients are numeric, and that you must read the
transcript rather than assume a multiplicity convention for
parametric equations.

The degenerate cases are decided, not refused:

```text
> solve(0*x==1,x)[exato] <complete> sem solucoes (conjunto vazio provado)

> solve(0*x==0,x)[exato] <complete> x: qualquer valor

> solve(0*x+2*x+1==0,x)[exato] <complete> x=-1/2

> solve(1==2,x)[exato] <complete> sem solucoes (conjunto vazio provado)

> solve(1==1,x)[exato] <complete> x: qualquer valor
```

A leading coefficient of `0` is folded away before solving
(`0*x+2*x+1==0` above is solved as the linear equation it is); a fully
constant relation is either `qualquer valor` or proved empty. The
only "underdetermined" single-variable cases are the parametric ones
of §8.4, where a free symbol remains in the answer — and those are
answers, not refusals.

### 8.3.2 Cubics and quartics: closed forms, `rootof`, and trig forms

Cubic and quartic polynomials are solved exactly, in three different
spellings depending on the coefficients:

```text
> solve(x^3-6*x^2+11*x-6==0,x)[exato] <complete> resultados:
1) x=1
2) x=2
3) x=3

> solve(x^3-x-1==0,x)[exato] <complete> resultados:
1) x=(1/2 + 1/18 * 69^(1/2))^(1/3) + (1/2 - 1/18 * 69^(1/2))^(1/3)
2) x=-1/2 * ((1/2 + 1/18 * 69^(1/2))^(1/3) + (1/2 - 1/18 * 69^(1/2))^(1/3)) + 1/2 * 3^(1/2) * ((1/2 + 1/18 * 69^(1/2))^(1/3) - (1/2 - 1/18 * 69^(1/2))^(1/3)) * I
3) x=-1/2 * ((1/2 + 1/18 * 69^(1/2))^(1/3) + (1/2 - 1/18 * 69^(1/2))^(1/3)) - 1/2 * 3^(1/2) * ((1/2 + 1/18 * 69^(1/2))^(1/3) - (1/2 - 1/18 * 69^(1/2))^(1/3)) * I

> solve(x^3-3*x+1==0,x)[exato] <complete> resultados:
1) x=2 * cos(2/9 * pi)
2) x=2 * cos(8/9 * pi)
3) x=2 * cos(14/9 * pi)
```

`x^3-x-1` is Cardano's formula, with both cube roots written out and
the two complex roots carrying `I` explicitly. `x^3-3*x+1` has three
real roots and is printed in trigonometric form, at the three
fixed angles `2/9`, `8/9`, and `14/9` of `pi` (the three lines
above) — the casus irreducibilis, where real roots are most
naturally written through `cos`, with no index `k`. There is no decimal
approximation anywhere in these lines; the exact form *is* the
answer, and `numv` can be applied to a single value afterwards
(§8.6).

When no such closed form is used, the roots are named by `rootof`:

```text
> solve(x^3-2==0,x)[exato] <complete> resultados:
1) x=rootof(-2 + x^3,0)
2) x=rootof(-2 + x^3,1)
3) x=rootof(-2 + x^3,2)

> solve(x^5-2==0,x)[exato] <complete> resultados:
1) x=rootof(-2 + x^5,0)
2) x=rootof(-2 + x^5,1)
3) x=rootof(-2 + x^5,2)
4) x=rootof(-2 + x^5,3)
5) x=rootof(-2 + x^5,4)
```

`rootof(poly, n)` means "the `n`-th root of `poly`", indexed from `0`.
It is an exact *name*, not an approximation: `solve` is `<complete>`
with these labels, and the count is right (three for a cubic, five
for a quintic). The label is descriptive, not evaluable by the other
commands — `numv(rootof(...))` is an unknown-function error (§8.6) —
so if you need a decimal, use `roots` or `find_root`, not `numv` on
the label.

Biquadratics and factored forms reduce to quadratics in a square:

```text
> solve(x^4-4*x^2+2==0,x)[exato] <complete> resultados:
1) x=(2 - 2^(1/2))^(1/2)
2) x=-(2 - 2^(1/2))^(1/2)
3) x=(2 + 2^(1/2))^(1/2)
4) x=-(2 + 2^(1/2))^(1/2)

> solve(x^6-1==0,x)[exato] <complete> resultados:
1) x=-1
2) x=1
3) x=(1 + 3^(1/2) * I) * 1/2
4) x=(1 - 3^(1/2) * I) * 1/2
5) x=(-1 + 3^(1/2) * I) * 1/2
6) x=(-1 - 3^(1/2) * I) * 1/2

> solve((x-1)*(x+2)==0,x)[exato] <complete> resultados:
1) x=-2
2) x=1
```

Powers with a constant right-hand side get the complex roots in
closed form:

```text
> solve(x^3==8,x)[exato] <complete> resultados:
1) x=2
2) x=-1+pow(3,1/2)I
3) x=-1-pow(3,1/2)I

> solve(x^4==16,x)[exato] <complete> resultados:
1) x=-2
2) x=2
3) x=0+2I
4) x=0-2I
```

Note the spelling `pow(3,1/2)I` and `0+2I` in the first two lines:
these are the engine's ways of writing `sqrt(3)*I` and `2I` in
particular contexts. The value is exact; the typography varies.

### 8.3.3 Solving for a root of a square root, and other one-step forms

```text
> solve(sqrt(x)==2,x)[exato] <complete> x=4

> solve(x^(1/2)==2,x)[exato] <complete> x=4

> solve(sqrt(x)==-2,x)[exato] <complete> x=4

> solve(sqrt(x)==I,x)[exato] <complete> x=-1

> solve(sqrt(x)==1+I,x)[exato] <complete> x=0+2I

> solve(abs(x)==2,x)[exato] <complete> resultados:
1) x=2
2) x=-2

> solve(abs(x)==-2,x)[exato] <complete> sem solucoes (conjunto vazio provado)
```

Squaring `sqrt(x)==2` is legitimate, and `x=4` is returned. The
mirror image `sqrt(x)==-2` also squares to `x=4`: the engine works
in the complex domain with the power read multivalued, so a negative
or complex right-hand side is computed as `x = c^q` (for `sqrt`,
`c^2`) — `sqrt(x)==1+I` gives the complex number `x=0+2I`. `abs`
*splits* instead of squaring: `abs(x)==2` offers both outputs
(`x=2` and `x=-2`), `abs(x)==0` gives `x=0`, and `abs(x)==-2` is a
proved empty set, since `abs` is never negative.

### 8.3.4 Rational equations: clearing denominators, then checking poles

```text
> solve(1/x==2,x)[exato] <complete> x=1/2
condicoes:
nonzero(x)

> solve(x/(x-1)==2,x)[exato] <complete> x=2
condicoes:
x != 1

> solve((2*x)/(x+1)==1,x)[exato] <complete> x=1
condicoes:
x != -1

> solve(1/(x^2-1)==1,x)[exato] <complete> resultados:
1) x=2^(1/2)
2) x=-2^(1/2)
condicoes:
x != 1, x != -1

> solve((x^2-1)/(x-1)==2,x)[exato] <complete> sem solucoes (conjunto vazio provado)
condicoes:
x != 1
```

Clearing a denominator multiplies both sides by it, which can
introduce the excluded point as a spurious root. The engine reports
the point in `condicoes:` and, in the last example, shows the extreme
case: `(x^2-1)/(x-1)` simplifies to `x+1` for `x != 1`, so `==2`
would need `x=1` — exactly the excluded point, which for this
function is a *removable* singularity (the limit `x+1` exists), not
a pole — and the answer is a proved empty set *with* the condition
`x != 1` attached. The condition is not decoration: it is what makes
the empty-set claim true. (For `1/x` and `1/(x-1)`, by contrast, the
excluded point is a genuine pole.) Contrast `solve(x/x==2,x)`,
which *is* empty but only with `nonzero(x)`, and `solve(x/x==1,x)`:

```text
> solve(x/x==2,x)[exato] <complete> sem solucoes (conjunto vazio provado)
condicoes:
nonzero(x)

> solve(x/x==1,x)ausente: o motor nao produziu resultado matematico <unknown> equal(mul(x,pow(x,-1))==1), nonzero(x)
```

`x/x==1` is `ausente` — "the engine produced no mathematical result"
— rather than `<complete>`: it is the one channel in this chapter
where a well-formed equation has no verdict, and it is distinguished
from `recusado` (§8.12). The difference between the two `x/x` lines
is the difference between "false for every nonzero `x`" (proved) and
"true for every nonzero `x`" (not proved by this route).

## 8.4 Parametric families: other symbols stay in the answer

When the equation contains symbols other than the unknown, `solve`
treats them as parameters and returns a family in those symbols. This
is not underdetermination in the system sense (§8.5); it is a
one-variable equation whose coefficients happen to be symbolic.

```text
> solve(a*x+b==0,x)[exato] <complete> x=-b * a^(-1)
condicoes:
nonzero(a)

> solve(a*x^2+b*x+c==0,x)[exato] <complete> resultados:
1) x=(-b - (b * b - 4 * a * c)^(1/2)) * (2 * a)^(-1)
2) x=(-b + (b * b - 4 * a * c)^(1/2)) * (2 * a)^(-1)
condicoes:
nonzero(a)

> solve(x^2-a==0,x)[exato] <complete> resultados:
1) x=-a^(1/2)
2) x=a^(1/2)

> solve(x^3==a,x)[exato] <complete> resultados:
1) x=a^(1/3)
2) x=a^(1/3) * (-1/2 + I * sin(2/3 * pi))
3) x=a^(1/3) * (-1/2 + I * sin(4/3 * pi))

> solve(k*x^2+1==0,x)[exato] <complete> resultados:
1) x=-(-4 * k)^(1/2) * (2 * k)^(-1)
2) x=(-4 * k)^(1/2) * (2 * k)^(-1)
condicoes:
nonzero(k)
```

The general quadratic formula is returned literally, with
`(b*b - 4*a*c)^(1/2)` for the discriminant and `nonzero(a)` as the
only condition. The cubic root `a^(1/3)` is accompanied by the two
complex cube-root factors written through `I * sin(2/3 * pi)` and
`I * sin(4/3 * pi)` — a reminder that a real-looking radical hides
three complex roots, and the engine prints all three. `solve(a*x^3-b==0,x)`
similarly prints three roots with `nonzero(a)`.

Powers of a parameter introduce `abs`: for a real parameter `a`,
`x^2==a^2` has roots `±|a|`, not `±a` — no sign assumption on `a`
is needed, since `±|a|` is the same set for either sign (possibly in
a different order). The symbolic presentation treats a free parameter
as real for this face; bound to a concrete complex value first, the
engine substitutes and returns the complex roots instead (see below):

```text
> solve(x^2==a^2,x)[exato] <complete> resultados:
1) x=-abs(a)
2) x=abs(a)

> solve(x^2-a*x==0,x)[exato] <complete> resultados:
1) x=1/2 * (a - abs(a))
2) x=1/2 * (a + abs(a))

> solve(x^2-2*a*x+a^2==0,x)[exato] <complete> resultados:
1) x=a
2) x=a
```

The last line is the parametric double root of §8.3.1: here the root
`x=a` is printed *twice*, one per occurrence in the quadratic
formula, whereas the numeric `(x-1)^2==0` collapsed to one line. Do
not generalise from either example to a multiplicity rule; read the
capture. The `abs` forms are the engine's real-parameter presentation,
not the complex solution set: `x=±a` would be wrong for real `a`
without a sign, and `±abs(a)` is the sign-free way to write the
real roots. Bound to a concrete value the engine substitutes
first and returns the roots in that domain instead (for `a=I`,
`±I`, not `±abs(I) = ±1`):

```text
> a=I[exato] I

> solve(x^2==a^2,x)[exato] <complete> resultados:
1) x=I
2) x=0-1I
```

Solving for one variable while another stays free is the same
mechanism, and it is how "implicit" relations are read:

```text
> solve(x+y==3,x)[exato] <complete> x=-y + 3

> solve(x+y==3,y)[exato] <complete> y=-x + 3

> solve(x^2+y==0,y)[exato] <complete> y=-x^2

> solve(x^2+y==0,x)[exato] <complete> resultados:
1) x=-(-y)^(1/2)
2) x=(-y)^(1/2)

> solve(x==a+y,x)[exato] <complete> x=y + a
```

The second argument selects the unknown; the other symbols are
parameters. `solve(x==1,y)` — asking for `y` in an equation that does
not contain `y` — is refused (§8.12), while `solve(x==y,x)` is the
parametric answer `x=y`.

## 8.5 Systems: `solve([eq1, ...], [x, y])`

The system form takes a list of `==` equations and a list of
variables, in the same order. A one-element variable list `[x]`,
and a list equation with a bare `x` (instead of `[x]`), are also
accepted and print the same form:

```text
> solve(x^2-2==0,[x])[exato] <complete> resultados:
1) x=-2^(1/2)
2) x=2^(1/2)

> solve([x^2-2==0],x)[exato] <complete> resultados:
1) x=-2^(1/2)
2) x=2^(1/2)

> solve([x^2-2==0],[x])[exato] <complete> resultados:
1) x=-2^(1/2)
2) x=2^(1/2)
```

```text
> solve([x+y==3,x-y==1],[x,y])[exato] <complete> x=2, y=1

> solve([x==1,y==2],[x,y])[exato] <complete> x=1, y=2

> solve([x+y+z==6,x==1,y==2],[x,y,z])[exato] <complete> x=1, y=2, z=3

> solve([3/5*T1+T2==0, 4/5*T1==100],[T1,T2])[exato] <complete> T1=125, T2=-75
```

One solution prints as a comma-separated assignment in the order the
variables were listed. Several solutions print as `resultados:`,
one line per solution, each line a comma-separated assignment:

```text
> solve([x^2==1,y^2==4],[x,y])[exato] <complete> resultados:
1) x=-1, y=-2
2) x=1, y=-2
3) x=-1, y=2
4) x=1, y=2

> solve([x*y==1,x+y==3],[x,y])[exato] <complete> resultados:
1) x=(5^(1/2) + 3) * 1/2, y=3/2 - 1/2 * 5^(1/2)
2) x=(-5^(1/2) + 3) * 1/2, y=3/2 + 1/2 * 5^(1/2)

> solve([x^2+y^2==5,x*y==2],[x,y])[exato] <complete> resultados:
1) x=-1, y=-2
2) x=-2, y=-1
3) x=2, y=1
4) x=1, y=2
```

`[x^2==1, y^2==4]` enumerates with the first variable changing
fastest (`-1,-2` then `1,-2` then `-1,2` then `1,2`). The
`[x^2+y^2==5, x*y==2]` list is *not* a Cartesian enumeration — it is
the four integer solutions in the order the engine finds them. Quote
the order as captured; it is not a promise of sorting.

A system with parameters is solved parametrically, with the usual
`condicoes:`:

```text
> solve([x+y==a,x-y==b],[x,y])[exato] <complete> x=(b + a) * 1/2, y=-(b - a) * 1/2

> solve([a*x+b==0,x-y==1],[x,y])[exato] <complete> x=b * (-a)^(-1), y=(b + a) * (-a)^(-1)
condicoes:
nonzero(a)
```

And the list form, via `eval`, makes the structure explicit — one
inner list per solution, one `(variable == value)` per variable:

```text
> eval(solve([x+y==3,x-y==1],[x,y]))[exato] list(list((x==2),(y==1)))

> eval(solve([x^2+y^2==5,x*y==2],[x,y]))[exato] list(list((x==-1),(y==-2)),list((x==-2),(y==-1)),list((x==2),(y==1)),list((x==1),(y==2)))
```

The nested-list shape matters for §8.10: `at` wants a *flat* list of
rules, and a system result is not one.

### 8.5.1 Inconsistent systems: proved empty

```text
> solve([x+y==1,x+y==2],[x,y])[exato] <complete> sem solucoes (conjunto vazio provado)

> solve([x*y==1,y==0],[x,y])[exato] <complete> sem solucoes (conjunto vazio provado)

> solve([x+y==3,x-y==1,y==2],[x,y])[exato] <complete> sem solucoes (conjunto vazio provado)
```

Contradictory equations — `x+y` equal to both `1` and `2`, or
`x*y==1` with `y==0` — give the proved-empty answer, not a refusal.
The third line has more equations than variables and is still
decided: overdetermined systems are decided too — solved if
consistent, proved empty if not. The deciding factor is
consistency, not the equation count. What is *not* decided is a
dependent consistent system:

```text
> solve([x+y==3,2*x+2*y==6],[x,y])recusado: operacao nao suportada pelo motor
```

The second equation is twice the first, so the system has a whole
line of solutions, and the engine refuses rather than print a
parametric family — while the inconsistent twin, `2*x+2*y==7`, is
proved empty. The asymmetry is a fact of the implementation, and the
safe reading is: **a system that determines finitely many solutions
is solved; a system with a free variable is refused, in one of the
three spellings below.**

### 8.5.2 Underdetermined systems: three spellings of "no finite list"

A system with fewer independent equations than listed variables has
infinitely many solutions, and the REPL refuses — but the tag depends
on which route the system takes:

```text
> solve([x+y==1],[x,y])recusado: operacao nao suportada pelo motor

> solve([x^2+y^2==1],[x,y])recusado: entrada invalida para esta operacao <groebner_not_zero_dimensional>

> solve([x*y==1],[x,y])recusado: entrada invalida para esta operacao <groebner_not_zero_dimensional>

> solve([x+y+z==1,x==1],[x,y,z])recusado: operacao nao suportada pelo motor

> solve([x+y==a],[x,y])recusado: entrada invalida para esta operacao <nonlinear_system_out_of_slice>

> solve([x^2+y^2==a,x*y==b],[x,y])recusado: entrada invalida para esta operacao <nonlinear_system_out_of_slice>
```

The bare `recusado: operacao nao suportada pelo motor` is the linear
route: the equations are linear, the variable count exceeds the
equation count, and the engine does not parametrise. A nonlinear
system whose solution set is not finite is
`<groebner_not_zero_dimensional>` — the solution set is not
zero-dimensional, i.e. it is a curve or a surface, not a finite set
of points. A symbolic-coefficient system that falls outside the
supported slice is `<nonlinear_system_out_of_slice>` — and that is a
different fact: the set *is* finite, but the engine has no route to
it. For example `x^2+y^2==a, x*y==b` has at most four pairs `(x,y)`
for fixed `a, b` (since `(x+y)^2 = a+2b` and `(x-y)^2 = a-2b`), so
the refusal is lack of support, not evidence of indeterminacy. None
of the three is a licence to invent a parametric answer by hand in
the transcript. (Contrast §8.4: `solve(x+y==3,x)`
with a *single* variable in the second argument is parametric and
allowed; `solve([x+y==1],[x,y])` with *two* variables listed is
underdetermined and refused. The difference is what the second
argument asks for.)

Variable-count mismatches in the other direction are refused too:

```text
> solve([x^2-2==0],[x,y])recusado: entrada invalida para esta operacao <groebner_not_zero_dimensional>

> solve([x+y==3,x-y==1],[x])recusado: operacao nao suportada pelo motor

> solve([x==1,y==2],[x])recusado: operacao nao suportada pelo motor
```

Listing a variable that no equation constrains, or omitting a
variable that the equations mention, is not solved by dropping it.
The list of variables must match the system.

### 8.5.3 A worked system: nodal equations

The shapes above are enough to solve a small circuit. With the node
voltages `V1`, `V2` and the source and resistors bound first, the
nodal equations are a linear system in two unknowns:

```text
> Vs=12[exato] 12

> R1=2[exato] 2

> R2=3[exato] 3

> R3=1[exato] 1

> R4=6[exato] 6

> solve([(V1-Vs)/R1+V1/R2+(V1-V2)/R3==0, (V2-V1)/R3+V2/R4==0],[V1,V2])[exato] <complete> V1=252/41, V2=216/41
```

The answer is exact — fractions, not `6.15` and `5.27` — because the
inputs were exact integers. Bindings are substituted before solving,
exactly as in §8.1.3, and the `condicoes:` are empty because no
division by a parameter occurs. (If a resistor were a symbol, the
answer would be parametric with `nonzero(...)` conditions, as in
§8.5.)

## 8.6 Exact versus numeric roots

`solve` is exact. Its outputs are symbolic values — `-2^(1/2)`,
`rootof(-2 + x^3, 0)`, `2 * cos(2/9 * pi)` — and the `[exato]` tag
promises no rounding. Three other commands produce numbers, and
keeping them distinct is essential.

### 8.6.1 `numv`: numeric value of an *expression*, not of a solution

```text
> numv(2^(1/2))[aproximado] 1.414214 ± 0.000001

> numv(-2^(1/2))[aproximado] -1.414214 ± 0.000001

> numv(2 * cos(2/9 * pi))[aproximado] <machine-approximation> 1.532089 ± 0.000001
condicoes:
metodo:produto_valores_parciais
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.0e-15

> numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16
```

`numv` evaluates *one expression* to a decimal, printed as
`value ± 0.000001` with no `~` prefix, with `[aproximado]`
and, for constants, a `<machine-approximation>` provenance block
naming the method and the error bound. It does not accept a `solve`
result:

```text
> numv(solve(x^2-2==0,x))recusado: operacao nao suportada pelo motor

> numv(at(x,solve(x^2-2==0,x)))recusado: operacao nao suportada pelo motor
```

Nor does it accept `rootof` labels:

```text
> numv(rootof(-2 + x^3,0))erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products (roots)
```

The error message even hints at the right command: `roots`. To get a
decimal for a root, ask a numeric root-finder, not `numv` on a
`solve` output. (The converse is fine: `numv` of a *value* that
`solve` printed — `numv(2^(1/2))`, `numv(2 * cos(2/9 * pi))` — works,
because it is just an expression.)

### 8.6.2 `roots`: numeric roots, with a completeness flag

`roots(poly, x)` returns roots numerically, in `[aproximado]`
(or `[exato]` when the roots are exactly representable), with a
`<converged>` status and a `completude:` condition:

```text
> roots(x^3-3*x+1,x)[aproximado] <converged> resultados:
1) -1.88
2) 0.35
3) 1.53
condicoes:
completude:completa

> roots(x^3-2*x-2,x)[aproximado] <converged> 1.77
condicoes:
completude:parcial

> roots(x^5-2,x)[aproximado] <converged> 1.15
condicoes:
completude:parcial

> roots(x^3-2,x)[aproximado] <converged> 1.26
condicoes:
completude:parcial

> roots(x^2+1,x)[exato] <converged> resultados:
1) I
2) -I
condicoes:
completude:completa

> roots(x^2-4,x)[exato] <converged> resultados:
1) -2
2) 2
condicoes:
completude:completa
```

`completude:completa` means every root was found (three real roots
of `x^3-3*x+1`, both roots of `x^2+1`). `completude:parcial` means
only *some* roots were found — for `x^5-2` and `x^3-2*x-2` the one
real root, and the complex roots are silently absent. This is the
numeric analogue of the `<complete>` distinction of §8.1: `solve`
prints all roots in exact form; `roots` prints decimal roots and
tells you, via `completude`, whether the list is exhaustive.
`roots(exp(x)-2,x)` and `roots(sin(x)-1/2,x)` are refused with
`<not-supported>`: `roots` is a polynomial command.

Compare the two faces of the same cubic:

```text
> solve(x^3-3*x+1==0,x)[exato] <complete> resultados:
1) x=2 * cos(2/9 * pi)
2) x=2 * cos(8/9 * pi)
3) x=2 * cos(14/9 * pi)

> roots(x^3-3*x+1,x)[aproximado] <converged> resultados:
1) -1.88
2) 0.35
3) 1.53
condicoes:
completude:completa
```

The `roots` values are the decimals of the `solve` values (check:
`numv(2 * cos(2/9 * pi))` gives `1.532089 ± 0.000001`, matching the third
`roots` entry `1.53`). Exact and numeric are two presentations of one
root set; neither replaces the other.

### 8.6.3 `find_root`: one root, by bisection, in a bracket

`find_root(f, x, a, b)` finds *one* root of `f` in the interval
`[a, b]` by bisection, and requires a sign change in the bracket:

```text
> find_root(x^2-2,x,0,3)[aproximado] <converged> 1.41
condicoes:
metodo:bissecao_racional

> find_root(x^3-3*x+1,x,-2,0)[aproximado] <converged> -1.88
condicoes:
metodo:bissecao_racional

> find_root(x^2-2,x,0,1)recusado: operacao nao suportada pelo motor <no_sign_change_in_bracket>

> find_root(x^3-3*x+1,x,0,2)recusado: operacao nao suportada pelo motor <no_sign_change_in_bracket>

> find_root(exp(x)-2,x,0,2)recusado: operacao nao suportada pelo motor <not-supported>

> find_root(sin(x)-1/2,x,0,1)recusado: operacao nao suportada pelo motor <not-supported>
```

`x^2-2` has no sign change on `[0,1]` (the endpoints are `-2` and
`-1`, both negative), so the bracket is refused with
`<no_sign_change_in_bracket>` — the method's precondition, not a
claim that no root exists. `x^3-3*x+1` on `[0,2]` is the sharper
version: the endpoints are `1` and `3`, both positive, yet the
function changes sign twice inside the bracket (it is `-1` at
`x=1`) — the bracket test only looks at the endpoints. Transcendental
subjects are refused outright with `<not-supported>`, even though
`exp(x)-2` has the obvious root `x=log(2)` and `sin(x)-1/2` has
`x=pi/6`. `find_root` is a polynomial bisection tool: one bracket,
one root, one decimal. For transcendental equations, `solve` (§8.7,
§8.8) is the route; for all roots of a polynomial, `solve` or
`roots` is the route.

## 8.7 Trigonometric equations: families indexed by `k`

Trigonometric equations have infinitely many solutions, and the
engine prints them as a family indexed by an integer `k`, with
`integer(k)` under `condicoes:`. The trigonometric solver works over
the *reals*: `sin(x)==2` is proved empty because `|sin(x)| <= 1`
for real `x` (§8.7, below), not because no complex solution exists
(`x = pi/2 + I * log(2 + 2^(1/2))` gives `sin(x) = 2`). For a real
`sin(x)==a`, the range condition is `-1 <= a <= 1`; `integer(k)`
restricts the family index, never the parameter `a`.

```text
> solve(sin(x)==0,x)[exato] <complete> resultados:
1) x=2 * pi * k
2) x=pi + 2 * pi * k
condicoes:
integer(k)

> solve(cos(x)==0,x)[exato] <complete> resultados:
1) x=1/2 * pi + 2 * pi * k
2) x=-1/2 * pi + 2 * pi * k
condicoes:
integer(k)

> solve(sin(x)==1/2,x)[exato] <complete> resultados:
1) x=1/6 * pi + 2 * pi * k
2) x=5/6 * pi + 2 * pi * k
condicoes:
integer(k)

> solve(cos(x)==1,x)[exato] <complete> x=2 * pi * k
condicoes:
integer(k)

> solve(tan(x)==1,x)[exato] <complete> x=1/4 * pi + pi * k
condicoes:
integer(k)
```

Two spellings again: when the two families collapse into one
(`sin(x)==1`, `cos(x)==1`, `tan(x)==1`), the single line
`x=<value> + <period> * k` is printed bare after `<complete>`, with
`condicoes: integer(k)` below it. When there are two distinct
families, the numbered `resultados:` list is used. The period is
`2 * pi * k` for `sin`/`cos` and `pi * k` for `tan`. Arguments with
coefficients and shifts are handled by the same method:

```text
> solve(sin(2*x)==0,x)[exato] <complete> resultados:
1) x=pi * k
2) x=pi * k + 1/2 * pi
condicoes:
integer(k)

> solve(sin(2*x+1)==0,x)[exato] <complete> resultados:
1) x=pi * k - 1/2
2) x=pi * k + 1/2 * pi - 1/2
condicoes:
integer(k)

> solve(cos(2*x)==0,x)[exato] <complete> resultados:
1) x=pi * k + 1/4 * pi
2) x=pi * k - 1/4 * pi
condicoes:
integer(k)

> solve(cos(x+1)==0,x)[exato] <complete> resultados:
1) x=2 * pi * k + 1/2 * pi - 1
2) x=2 * pi * k - 1/2 * pi - 1
condicoes:
integer(k)

> solve(tan(2*x)==1,x)[exato] <complete> x=1/2 * pi * k + 1/8 * pi
condicoes:
integer(k)
```

Coefficients on the function and identities between functions are
reduced first:

```text
> solve(2*cos(x)==0,x)[exato] <complete> resultados:
1) x=1/2 * pi + 2 * pi * k
2) x=-1/2 * pi + 2 * pi * k
condicoes:
integer(k)

> solve(0==cos(x),x)[exato] <complete> resultados:
1) x=1/2 * pi + 2 * pi * k
2) x=-1/2 * pi + 2 * pi * k
condicoes:
integer(k)

> solve(cos(x)+sin(x)==0,x)[exato] <complete> x=-1/4 * pi + pi * k
condicoes:
integer(k)

> solve(sin(x)==cos(x),x)[exato] <complete> x=1/4 * pi + pi * k
condicoes:
integer(k)

> solve(2*sin(x)==3,x)[exato] <complete> sem solucoes (conjunto vazio provado)

> solve(sin(x)==2,x)[exato] <complete> sem solucoes (conjunto vazio provado)
```

`2*sin(x)==3` and `sin(x)==2` are proved empty *over the reals*:
`|sin(x)| <= 1` is a decidable bound here, and the answer is
`<complete>` with the empty-set proof, not a refusal. The proof is
about the real domain of the trigonometric solver; the complex
solutions of `sin(x)==2` are not in scope of this face.

### 8.7.1 `<branch-limited>`: inverse-trig families the engine will not vouch for

When the right-hand side is not a recognised multiple of `pi` or a
simple radical, the engine still gives a family — through the
inverse functions — but downgrades the status:

```text
> solve(sin(x)==a,x)[estado-desconhecido] <branch-limited> resultados:
1) x=arcsin(a) + 2 * pi * k
2) x=2 * pi * k + pi - arcsin(a)
condicoes:
integer(k)

> solve(cos(x)==sqrt(2)/2,x)[estado-desconhecido] <branch-limited> resultados:
1) x=arccos(2^(-1/2)) + 2 * pi * k
2) x=-arccos(2^(-1/2)) + 2 * pi * k
condicoes:
integer(k)

> solve(sin(x)==sin(1),x)[estado-desconhecido] <branch-limited> resultados:
1) x=arcsin(sin(1)) + 2 * pi * k
2) x=2 * pi * k + pi - arcsin(sin(1))
condicoes:
integer(k)
```

The tag is `[estado-desconhecido]` ("unknown state") and the status
is `<branch-limited>`, not `<complete>`. The family is correct in
form — `arcsin(a)` and `pi - arcsin(a)` are the two families — but
the engine will not certify the branch structure for a symbolic `a`
or for `sqrt(2)/2` written as `2^(-1/2)`. The family is stated over
the reals, so it presupposes `-1 <= a <= 1`; `integer(k)` indexes
the family and does not add that range condition. Contrast `solve(sin(x)==1/2,x)`,
which *is* `<complete>`, because `1/2` is recognised as `sin(pi/6)`.
The practical rule: **an inverse-trig answer is a family you may use,
but its `<branch-limited>` status means the engine has not proved
there are no further families.** Do not upgrade it to `<complete>`
in your notes, and do not feed it to `at` expecting `at` to check
branches (§8.10: `at` substitutes, it does not verify).

### 8.7.2 `<unknown>`: a root found, completeness not claimed

A third status appears when the engine finds *a* root but cannot
prove the list is exhaustive:

```text
> solve(sin(x)==x,x)[estado-desconhecido] <unknown> x=0

> solve(2*x*cos(x)==0,x)[estado-desconhecido] <unknown> x=0

> solve(exp(x)+x==1,x)[estado-desconhecido] <unknown> x=0
```

`x=0` is indeed a root of each, and it is the only one printed. But
`<unknown>` with `[estado-desconhecido]` means exactly that: the
engine reports a candidate and disclaims completeness. `2*x*cos(x)==0`
in fact has the whole `cos(x)==0` family as well, which this answer
does not show; `exp(x)+x==1` is a transcendental equation whose
full solution set is not claimed. Treat every `<unknown>` answer as
"a root, not the root set". This is the third status of the chapter,
after `<complete>` (proved exhaustive) and `<branch-limited>`
(family given, branches uncertified).

## 8.8 Exponential, logarithmic, and power equations

The `exp`/`log` family is solved in closed form, but the closed form
is the engine's, and it is often less simplified than a textbook's:

```text
> solve(exp(x)==2,x)[exato] <complete> x=2 * I * pi * k + log(2)
condicoes:
integer(k)

> solve(exp(x)==1,x)[exato] <complete> x=2 * I * pi * k
condicoes:
integer(k)

> solve(exp(2*x)==1,x)[exato] <complete> x=I * pi * k
condicoes:
integer(k)

> solve(log(x)==1,x)[exato] <complete> x=e

> solve(log(x)==0,x)[exato] <complete> x=1

> solve(log(x)==-2,x)[exato] <complete> x=exp(-2)

> solve(log(2*x)==1,x)[exato] <complete> x=e * 1/2
```

`exp(x)==c` gives `x=log(c)` plus the imaginary period `2 * I * pi * k`,
with `integer(k)`. The engine does not restrict to real `x`: the
family includes the complex solutions, and `integer(k)` is the
condition that makes the list exhaustive over the complexes.
`log(x)==c` gives `x=exp(c)` with no family (the complex logarithm
has one value in this engine's presentation), and `log(2*x)==1` gives
`x=e * 1/2` — the factor `2` is divided out, not left inside a
logarithm.

Power equations are solved through `log`, and the answer keeps the
logarithms explicit rather than collapsing them:

```text
> solve(2^x==8,x)[exato] <complete> x=(log(8) + 2 * I * pi * k) * log(2)^(-1)
condicoes:
integer(k)

> solve(2^x==4,x)[exato] <complete> x=(log(4) + 2 * I * pi * k) * log(2)^(-1)
condicoes:
integer(k)

> solve(3^x==27,x)[exato] <complete> x=(log(27) + 2 * I * pi * k) * log(3)^(-1)
condicoes:
integer(k)
```

`2^x==8` is `x=3`, but the engine prints
`(log(8) + 2 * I * pi * k) * log(2)^(-1)`, with the imaginary period
attached. This is exact — `log(8)/log(2)` is `3` — and it is
`<complete>`, but it is not simplified. Neither `simplify` nor
`eq` recovers `3` from it in this engine (verified):

```text
> simplify(log(8) * log(2)^(-1))[exato] log(8) * log(2)^(-1)

> eq(log(8)*log(2)^(-1),3)[exato] log(8) * log(2)^(-1)==3
```

`simplify` returns the value unchanged and `eq` returns the bare,
undecided relation. The refusal to simplify is consistent: `solve`
returns the form produced by its logarithmic route, and no
`simplify`/`eq` probe found recovers the simplified value.

`exp` and `log` composed are not always reduced:

```text
> solve(log(exp(x))==1,x)[estado-desconhecido] <unknown> x=1

> solve(exp(x)==exp(1),x)[exato] <complete> x=1 + 2 * I * pi * k
condicoes:
integer(k)
```

`exp(x)==exp(1)` is a clean family (`x=1` plus imaginary periods).
`log(exp(x))==1` is only `<unknown> x=1`: the engine finds the root
and does not return the family. With the principal branch of `log`,
`log(exp(x))==1` has the whole family `x = 1 + 2 * I * pi * k` —
`log(exp(x))==x` is *not* a global identity over the complexes, so
there is no identity for the engine to prove; what is missing is
branch analysis, not a lemma. This is §8.2.3's undecided
`eq(log(exp(x)),x)` returning in solving form.

### 8.8.1 `W` and `Wm1`: the Lambert branches, as `<unknown>`

Equations of the form `x == log(x)` and `x == exp(x)` are answered
through the Lambert `W` function — in `<unknown>` status:

```text
> solve(x==log(x),x)[estado-desconhecido] <unknown> resultados:
1) x=-W(-1)
2) x=-Wm1(-1)

> solve(x==exp(x),x)[estado-desconhecido] <unknown> resultados:
1) x=-W(-1)
2) x=-Wm1(-1)

> solve(log(x)==x,x)[estado-desconhecido] <unknown> resultados:
1) x=-W(-1)
2) x=-Wm1(-1)
```

`W` and `Wm1` are the principal and `-1` branches of the Lambert
function. The two printed values are complex branch values, not
real solutions: `-1` lies past the branch point `-1/e`, so
`W(-1)` and `Wm1(-1)` are complex, and `x==log(x)` and `x==exp(x)`
have no real solutions at all (for real `x > 0`, `log(x) < x`, so
`x==log(x)` is impossible; `exp(x) > x` always). The status
is `<unknown>`, not `<complete>`: the engine presents the two
branches and does not certify exhaustiveness. Note what does *not*
work: `W` is an output spelling, not an input function you can
evaluate — `numv(W(-1))` is `ausente`, and `solve(x*exp(x)==1,x)`,
the equation whose textbook answer is `x=W(1)`, is refused below.

### 8.8.2 Transcendental refusals: `<transcendental_unsolved>`

The boundary of the `exp`/`log` family is sharp. These are all
refused with the same tag:

```text
> solve(x*exp(x)==1,x)recusado: operacao nao suportada pelo motor <transcendental_unsolved>

> solve(x*exp(x)==-1,x)recusado: operacao nao suportada pelo motor <transcendental_unsolved>

> solve(x^2==exp(x),x)recusado: operacao nao suportada pelo motor <transcendental_unsolved>

> solve(gamma(x)==1,x)recusado: operacao nao suportada pelo motor <transcendental_unsolved>

> solve(erf(x)==1/2,x)recusado: operacao nao suportada pelo motor <transcendental_unsolved>

> solve(sinh(x)==1,x)recusado: operacao nao suportada pelo motor <transcendental_unsolved>

> solve(cosh(x)==2,x)recusado: operacao nao suportada pelo motor <transcendental_unsolved>

> solve(tanh(x)==1/2,x)recusado: operacao nao suportada pelo motor <transcendental_unsolved>

> solve(arcsin(x)==1/2,x)recusado: operacao nao suportada pelo motor <transcendental_unsolved>

> solve(arctan(x)==1,x)recusado: operacao nao suportada pelo motor <transcendental_unsolved>

> solve(exp(x)==-1,x)recusado: operacao nao suportada pelo motor <transcendental_unsolved>

> solve(exp(x)==I,x)recusado: operacao nao suportada pelo motor <transcendental_unsolved>
```

Three observations. First, `x*exp(x)==1` is refused even though
`x*exp(x)==-1`'s cousins are answered through `W` in §8.8.1: the
`W` answers come from the `x==log(x)` / `x==exp(x)` routes, not from
the product route, and `x*exp(x)==1` (answer `W(1)`) is not reached.
Do not assume a textbook form has a route in this engine; check the
capture. Second, `exp(x)==-1` and `exp(x)==I` are refused while
`exp(x)==2` is a clean family — the engine's `log` route handles
positive real right-hand sides and declines negative or imaginary
ones. Third, the special functions (`gamma`, `erf`, `sinh`, `cosh`,
`tanh`, `arcsin`, `arctan`) have no solving route at all, even when
a root is obvious: `sinh(x)==0` and `cosh(x)==1` are `<unknown> x=0`
(the engine finds the trivial root) rather than `<complete>`, and
`arcsin(x)==0` is likewise `<unknown> x=0`. Bare refusals with no tag
complete the picture:

```text
> solve(x^x==1,x)recusado: operacao nao suportada pelo motor

> solve(2^x==x,x)recusado: operacao nao suportada pelo motor

> solve(x==W(x),x)recusado: operacao nao suportada pelo motor
```

`x^x` is not a power equation in the engine's sense. `2^x==x`
does have a closed form, through the Lambert `W` of §8.8.1:
`x = -W_k(-log(2)) / log(2)` for the branches `k` — but the engine
has no route to that form for this shape, so the bare refusal is
the honest answer *for this engine*, not a claim that no closed
form exists.

## 8.9 Inequalities: `solve` with `>`, `>=`, `<`, `<=`

`solve` also accepts inequalities, and the answers are not
assignments but lists of interval relations. `!=` is not a
relation the parser accepts — inequalities must be written with
`>`, `>=`, `<`, or `<=`:

```text
> solve(x!=1,x)erro[sintaxe] coluna 9: '=' alone: use '==' for equations
```

```text
> solve(x^2-4>0,x)[exato] <complete> list((x < -2),(x > 2))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x^2-4>0,[x])[exato] <complete> list((x < -2),(x > 2))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x^2-4<0,x)[exato] <complete> list(and((x > -2),(x < 2)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x^2-4>=0,x)[exato] <complete> list((x <= -2),(x >= 2))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x^2-4<=0,x)[exato] <complete> list(and((x >= -2),(x <= 2)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(-2*x+6>=0,x)[exato] <complete> list((x <= 3))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x^2-2>0,x)[exato] <complete> list((x < -2^(1/2)),(x > 2^(1/2)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver
```

The `condicoes:` line names the method: exact sampling between
criticals, with the criticals enumerated completely by the solver.
Disjunctions of intervals are separate list entries; conjunctions
(a single bounded interval) are wrapped in `and(...)`. Degenerate
cases are decided:

```text
> solve((x-1)^2<=0,x)[exato] <complete> list((x==1))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x^2>0,x)[exato] <complete> list((x < 0),(x > 0))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(5>3,x)[exato] <complete> list(and(>(x,-infinity),<(x,+infinity)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(5<3,x)[exato] <complete> sem solucoes (conjunto vazio provado)
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver
```

Inequalities filter equations in a list system — the first form
that mixes `==` and `>`:

```text
> solve([x^2-2==0, x>0], x)[exato] <complete> x=2^(1/2)

> solve([x^2-4==0, x>0],x)[exato] <complete> x=2

> solve([x^2-4==0, x>3],x)[exato] <complete> sem solucoes (conjunto vazio provado)
```

The equation gives both `±2^(1/2)`; the inequality `x>0` keeps only
the positive one, and the answer is a single assignment (not a
list). A list containing only inequalities, or a system with two
inequalities, is refused:

```text
> solve([x^2-4>0,x>1],[x])recusado: operacao nao suportada pelo motor <inequality_system_unsupported>

> solve(sin(x)>0,x)recusado: operacao nao suportada pelo motor <non_polynomial_inequality>
```

Non-polynomial inequalities are refused with
`<non_polynomial_inequality>`; the inequality method needs polynomial
criticals. Inequality answers are lists of *relations*, not rules,
so `at` refuses them (§8.10) — filtering is done inside `solve`,
not after it.

## 8.10 `at`: applying a solution rule

`at(expression, solutions)` substitutes a solution list into an
expression, one result per solution, in the order of the list,
duplicates preserved:

```text
> at(x, solve(x^2-2==0,x))[exato] list(-2^(1/2),2^(1/2))

> at(x^2+1, solve(x^2-2==0,x))[exato] list(3,3)

> at(x^2-5*x+6, solve(x^2-5*x+6==0,x))[exato] list(0,0)

> at(x+1, solve(x^2-1==0,x))[exato] list(0,2)

> at(5, solve(x-1==0,x))[exato] list(5)

> at(sin(x), solve(x-1==0,x))[exato] list(sin(1))
```

The third line is the point of the command: substituting the roots
of `x^2-5*x+6==0` into the polynomial itself gives `list(0,0)` — a
check that the solutions are roots, performed by substitution, not
by trust. Duplicates are preserved: `at(x^2+1, ...)` gives `list(3,3)`,
one `3` per root, because `at` maps over the list, it does not
deduplicate. Symbols the rules do not mention pass through, and
`at` does not simplify what it produces:

```text
> at(y, solve(x-1==0,x))[exato] list(y)

> at(x+y, solve(x-1==0,x))[exato] list(1 + y)

> at(x^3, solve(x^3-2==0,x))[exato] list(rootof(-2 + x^3,0)^3,rootof(-2 + x^3,1)^3,rootof(-2 + x^3,2)^3)

> at(sin(x), solve(sin(x)==1/2,x))[exato] list(sin(1/6 * pi + 2 * pi * k),sin(5/6 * pi + 2 * pi * k))
```

`at(sin(x), solve(x-1==0,x))` gives `list(sin(1))`, not a decimal —
substitution only. `at` on a `rootof` label gives powers of the label,
not numbers: `at` is symbolic substitution, and §8.6's numeric
routes are separate commands.

A binding holding the list works as well as the inline call, and the
binding's list form (§8.1.2) is exactly what `at` wants:

```text
> sol = solve(x^2-2==0,x)[exato] list((x==-2^(1/2)),(x==2^(1/2)))

> at(x^2+1, sol)[exato] list(3,3)

> at(x, sol)[exato] list(-2^(1/2),2^(1/2))
```

The last result is also reachable through `_`, once `_` has been
established by `eval(solve(...))` — a bare top-level `solve` does
not set `_` (verified: `_` then reports "has no value yet"):

```text
> eval(solve(x^2-2==0,x))[exato] list((x==-2^(1/2)),(x==2^(1/2)))

> at(x, _)[exato] list(-2^(1/2),2^(1/2))

> _[exato] list((x==-2^(1/2)),(x==2^(1/2)))
```

Periodic families substitute as families, with `k` intact:

```text
> q = solve(sin(x)==1/2,x)[exato] list((x==1/6 * pi + 2 * pi * k),(x==5/6 * pi + 2 * pi * k))

> at(x+1, q)[exato] list(2 * pi * k + 1/6 * pi + 1,2 * pi * k + 5/6 * pi + 1)

> at(x, solve(a*x+b==0,x))[exato] list(-b * a^(-1))

> at(a*x+b, solve(a*x+b==0,x))[exato] list(0)
```

`at(a*x+b, solve(a*x+b==0,x))` gives `list(0)` — the parametric
analogue of the `list(0,0)` check, and it needs no `nonzero(a)`
condition to be *substituted*: `at` substitutes the rule; whether the
rule is valid depends on `a`, which is the `condicoes:` of the
original `solve`. The transcription alone does not show whether the
condition was discarded or only omitted from the print — §8.1.2
settles it: the bound list carries no conditions, so `at` checks
nothing about `a` (with `a=0, b=1` bound first, this call refuses
only because `-b/a` is not formed). The `list(0)` above is a formal
substitution under `nonzero(a)`, not a proof that `a*x+b` is `0`
for every `a`.

### 8.10.1 `at` refusals: not a list, not a rule

`at` checks its second argument in two steps, and the two refusal
tags correspond to the two steps:

```text
> at(x, 1)recusado: entrada invalida para esta operacao <at_sol_not_a_list>

> at(x, [1,2])recusado: entrada invalida para esta operacao <at_rule_not_equation>

> at(x, [[1]])recusado: entrada invalida para esta operacao <at_rule_not_equation>

> at(x, solve([x+y==3,x-y==1],[x,y]))recusado: entrada invalida para esta operacao <at_rule_not_equation>

> at(x, solve(x^2-4>0,x))recusado: entrada invalida para esta operacao <at_rule_not_equation>
```

`<at_sol_not_a_list>` means the second argument is not a list at all.
`<at_rule_not_equation>` means it *is* a list, but its elements are
not `(variable == value)` rules — bare numbers, a nested list, the
nested-list result of a system `solve`, or the relation list of an
inequality `solve`. If the inner `solve` itself refuses, `at`
propagates a bare refusal with no tag:

```text
> at(x, solve(x+1==x+2,x))recusado: entrada invalida para esta operacao

> at(x, solve(x^2-2==0,y))recusado: entrada invalida para esta operacao

> at(x, eval(solve(x^2-2==0,x)))recusado: entrada invalida para esta operacao
```

And if the binding was never made because `solve` refused, the name
is unbound and `at` reports it as not-a-list:

```text
> vazio = solve(x+1==x+2,x)recusado: entrada invalida para esta operacao <solve_no_solutions>

> at(x+1, vazio)recusado: entrada invalida para esta operacao <at_sol_not_a_list>
```

`at` on an identity solution (`x: qualquer valor`) is likewise a bare
refusal — there is no rule to substitute. Two further forms are
parser-level: `at(x)` and `at(x, ..., 2)` are arity errors, as in
§8.2. The practical summary: **use `at` only with a single-variable
`==` `solve` result (inline, bound, or `_`); systems, inequalities,
and identities have no flat rule list to apply.**

## 8.11 `fix`: fixing the constants of a family

`fix` takes a family containing arbitrary constants `C1`, `C2`, …
and data at one point — the value `y0`, and for a second-order
family the derivative `y'(x0)` — and returns the single member of
the family through that point, tagged `<determined>`:

```text
> dsolve(D(y,x,2)+y==0,y)[exato] <constcoef> cos(x) * C1 + sin(x) * C2

> fix(_, 0, 1, 0)[exato] <determined> cos(x)

> dsolve(D(y,x,2)==0,y)[exato] <direct> C2 * x + C1

> fix(_, 0, 2, 3)[exato] <determined> 3 * x + 2

> fix(_, x, 0, 2, 3)[exato] <determined> 3 * x + 2

> fix(C1*x+C2, 0, 2, 3)[exato] <determined> 3 * x + 2

> fix(sin(x)*C1+cos(x)*C2, 0, 1, 0)[exato] <determined> cos(x)

> fix(C1*x+C2, 0, 0, 0)[exato] <determined> 0
```

The signature has two forms. `fix(family, x0, y0[, y'(x0)])` uses the
family explicitly. `fix(family, x, x0, y0[, y'(x0)])` adds the
independent variable as a second argument — useful when the family
mentions a variable other than `x`. The `_` form refers to the last
result (the `dsolve` family), which is the form in most transcripts
above; `fix(_, 0, 1, 0)` means "take the family just produced,
evaluate it at `x0=0` to `y0=1`, with derivative `y'(0)=0`".
One constant needs one datum:

```text
> dsolve(D(y,x)+1==0,y)[exato] <direct> -x + C1

> fix(_, 0, 5)[exato] <determined> -x + 5

> fix(exp(x)*C1, 0, 2)[exato] <determined> exp(x) * 2

> fix(C1, 0, 5)[exato] <determined> 5
```

Two constants need two data — value *and* derivative. Supplying only
the value is underdetermined, even when the family is written
explicitly:

```text
> dsolve(D(y,x,2)+y==0,y)[exato] <constcoef> cos(x) * C1 + sin(x) * C2

> fix(_, 0, 1)recusado: operacao nao suportada pelo motor <fix_underdetermined>

> fix(C1*x+C2, 0, 2)recusado: operacao nao suportada pelo motor <fix_underdetermined>

> fix(C1*x^2+C2*x+C3, 0, 1, 2)recusado: operacao nao suportada pelo motor <fix_underdetermined>
```

The three-constant family is underdetermined with `x0`, `y0`, and
`y'(x0)` supplied, because the signature has no slot for a second
derivative — a fourth numeric argument is not accepted as one:

```text
> fix(C1*x^2+C2*x+C3, 0, 1, 2, 0)recusado: entrada invalida para esta operacao <fix_variable_not_symbol>
```

The extra number is read as the *variable* slot (the form
`fix(family, x, x0, ...)`), and `0` is not a symbol. Inconsistent
data are refused, not fitted:

```text
> dsolve(D(y,x)+y==0,y)[exato] <constcoef> exp(-x) * C1

> fix(_, 0, 1, 5)recusado: operacao nao suportada pelo motor <fix_inconsistent>

> fix(C1*x, 0, 2)recusado: operacao nao suportada pelo motor <fix_inconsistent>

> fix(5, 0, 1, 0)recusado: operacao nao suportada pelo motor <fix_inconsistent>
```

`exp(-x)*C1` has derivative `-C1*exp(-x)`, so `y(0)=1` forces
`y'(0)=-1`; asking for `y'(0)=5` is inconsistent. The point `x0` and
the data must be rational (or recognised constants): `pi/2` is
accepted, a bare symbol `a` is not:

```text
> dsolve(D(y,x,2)+y==0,y)[exato] <constcoef> cos(x) * C1 + sin(x) * C2

> fix(_, pi/2, 0, -1)[exato] <determined> cos(x)

> fix(C1*x+C2, a, 2, 3)recusado: entrada invalida para esta operacao <fix_non_rational_coefficient>

> fix(C1*x+C2, 0, a, 3)recusado: entrada invalida para esta operacao <fix_non_rational_coefficient>
```

(Here `_` is the `cos(x)*C1 + sin(x)*C2` family from the
`dsolve` immediately above; at `x0=pi/2`, `y=0` and `y'=-1`
selects `cos(x)`.)
Constants must enter linearly:

```text
> fix(C1^2*sin(x)+C2*cos(x), 0, 1, 0)recusado: operacao nao suportada pelo motor <fix_nonlinear_constant>
```

`C1^2` makes the system for the constants nonlinear, and `fix`
declines. Results are not always simplified: `fix(2*C1, 0, 3)` gives
`<determined> 2 * 3/2`, not `3`. And `_` has its own lifetime:
`fix` never establishes `_` — an
explicit-family `fix` in a fresh session leaves `_` unset, and
even `fix(_, ...)` leaves `_` as the `dsolve` family that
established it. An explicit-family `fix` also does not clear a
previous `_`: after `dsolve(D(y,x,2)+y==0,y)` then
`fix(C1*x+C2, 0, 2, 3)`, `_` still gives
`cos(x) * C1 + sin(x) * C2` and `fix(_, 0, 1, 0)` gives `cos(x)`.
Only `dsolve` (or `eval(solve(...))`) establishes `_`; a bare
top-level `solve` does not. Use `_` immediately after the
`dsolve` (or `eval(solve(...))`) that produced the family.
In short, `fix` is a
small solver for constants: it needs exactly as many independent
data as the family has constants, it checks consistency, and it
says so when the data are insufficient, contradictory, or
nonlinear.

## 8.12 Refusals and error channels, collected

Every refusal in this chapter falls into one of five channels, and
the channel tells you whether to change the input, the mathematics,
or your expectations:

| Channel | Example | Meaning |
|---|---|---|
| `erro[sintaxe]` | `solve(x^2-4>,x)` | The line does not parse. |
| `erro[aridade]` | `solve(x==1)` | Wrong number of arguments. |
| `recusado` with a tag | `solve(x*exp(x)==1,x)` → `<transcendental_unsolved>` | The engine diagnoses *why* it refuses. |
| `recusado` bare | `solve([x+y==3,2*x+2*y==6],[x,y])`; `solve(0*x==a,x)` | The engine refuses without a named reason. |
| `ausente` | `solve(x/x==1,x)` → `<unknown>` | Well-formed, but no result produced. |

The parse and arity channels come before any mathematics:

```text
> solve(x==1)erro[aridade] coluna 6: wrong number of arguments for this command

> solve()erro[sintaxe] coluna 6: empty argument in call

> solve(x^2-4>,x)erro[sintaxe] coluna 13: unexpected token

> solve(x!=1,x)erro[sintaxe] coluna 9: '=' alone: use '==' for equations

> solve([], [x])erro[sintaxe] coluna 8: empty list not allowed
```

The semantic refusals are the named tags collected through the
chapter: `<solve_requires_relation>` (no `==` in the first
argument), `<solve_arity>` (the variable argument is not a single
symbol or a matching list), `<variable_expected_got_value>`,
`<groebner_not_zero_dimensional>`, `<nonlinear_system_out_of_slice>`,
`<non_polynomial_inequality>`, `<inequality_system_unsupported>`,
`<transcendental_unsolved>`, `<no_sign_change_in_bracket>`, and
the `at`/`fix` tags of §8.10–§8.11:

```text
> solve(x,y)recusado: entrada invalida para esta operacao <solve_requires_relation>

> solve(1,x)recusado: entrada invalida para esta operacao <solve_requires_relation>

> solve(x==1,x,y)recusado: entrada invalida para esta operacao <solve_arity>

> solve(x==1,1)recusado: entrada invalida para esta operacao <variable_expected_got_value>

> solve(x==1,y)recusado: operacao nao suportada pelo motor

> solve(0*x==a,x)recusado: operacao nao suportada pelo motor
```

The last-but-one line is the useful contrast with §8.3.1: `solve(0*x==1,x)`
is proved empty (constant, no variable), but `solve(0*x==a,x)` is
refused, because `a` might be `0` (identity) or not (empty) and the
engine will not guess. Refusals are not "the equation has no
solution": `<complete> sem solucoes (conjunto vazio provado)` is a
proved empty set, `recusado` is a declined request, and `ausente`
is a well-formed request with no result. Keep the three apart, and
the tags in §8.12's table are the chapter's diagnostic index.

## 8.13 A worked session, and a quick reference

Put the pieces together in one continuous session — decide, solve,
check by substitution, solve a system, solve a family, fix a family,
and take one numeric value:

```text
> eq(x^2+2*x+1,(x+1)^2)[exato] <decidido> verdadeiro

> eq(x^2+1,(x+1)^2)[exato] x^2 + 1==(x + 1)^2

> solve(x^2-5*x+6==0,x)[exato] <complete> resultados:
1) x=2
2) x=3

> at(x^2-5*x+6, solve(x^2-5*x+6==0,x))[exato] list(0,0)

> solve([x+y==3,x-y==1],[x,y])[exato] <complete> x=2, y=1

> solve(sin(x)==1/2,x)[exato] <complete> resultados:
1) x=1/6 * pi + 2 * pi * k
2) x=5/6 * pi + 2 * pi * k
condicoes:
integer(k)

> dsolve(D(y,x,2)+y==0,y)[exato] <constcoef> cos(x) * C1 + sin(x) * C2

> fix(_, 0, 1, 0)[exato] <determined> cos(x)

> eq(fix(_, 0, 1, 0), cos(x))[exato] <decidido> verdadeiro

> numv(2^(1/2))[aproximado] 1.414214 ± 0.000001
```

Read the session as a loop: `eq` decides an identity and declines a
near-identity; `solve` finds the roots; `at` verifies them by
substitution (`list(0,0)`); `solve` handles the system; `fix` pins
the `dsolve` family to `cos(x)`, and `eq` confirms the pinned family
is `cos(x)`. The final `numv` is the only decimal in the session,
and it is applied to a value, not to a solution.

### Quick reference

| Command | Input | Success | Refuses / other status |
|---|---|---|---|
| `eq(l, r)` | two expressions | `[exato] <decidido> verdadeiro` / `falso` | bare `l==r` = undecided |
| `l == r` (bare) | relation line | same as `eq` | same as `eq` |
| `solve(eq, x)` | one `==` (or inequality), one symbol | `[exato] <complete>` + `x=...` or `resultados:` | `<solve_requires_relation>`, `<solve_arity>`, `<transcendental_unsolved>`, bare refusals, `ausente` |
| `solve([eq1,...], [x,y])` | lists of `==` | `[exato] <complete>` + assignments | `<groebner_not_zero_dimensional>`, `<nonlinear_system_out_of_slice>`, bare refusals |
| `solve(ineq, x)` | `>`, `>=`, `<`, `<=` | `[exato] <complete> list(...)` with `metodo:` | `<non_polynomial_inequality>` |
| `solve([eq, ineq], x)` | one equation, one filter | filtered single assignment | as above |
| `roots(f, x)` | polynomial | `[aproximado]`/`[exato] <converged>`, `completude:` | `<not-supported>` |
| `find_root(f, x, a, b)` | polynomial, bracket with sign change | `[aproximado] <converged>` | `<no_sign_change_in_bracket>`, `<not-supported>` |
| `numv(expr)` | one expression | `[aproximado] value ± 0.000001` | refuses `solve`/`at` results |
| `at(expr, solve(...))` | expression, flat rule list | `list(...)`, one value per rule | `<at_sol_not_a_list>`, `<at_rule_not_equation>` |
| `fix(family, x0, y0[, y'(x0)])` | family, data at `x0` | `[exato] <determined>` | `<fix_underdetermined>`, `<fix_inconsistent>`, `<fix_nonlinear_constant>`, `<fix_non_rational_coefficient>` |

### Summary

- `eq(l, r)` and bare `l == r` decide *identities*: `<decidido>
  verdadeiro`, `<decidido> falso`, or the bare relation `l==r`
  when undecided. Undecided is not false, and `eq` does not solve:
  `eq(2*x+3, 0)` is undecided, `solve(2*x+3==0, x)` is `x=-3/2`.
- `solve(eq, x)` returns `<complete>` answers in three shapes:
  one bare `x=...`, a numbered `resultados:` list, `sem solucoes
  (conjunto vazio provado)`, or `x: qualquer valor`. `condicoes:`
  (`nonzero(a)`, `x != 1`, `integer(k)`) are part of the answer.
  Bound or `eval`'d, the same answer prints as a flat `list` of
  `(x == value)` rules.
- Polynomials are solved exactly, in closed form or as `rootof`
  labels; complex roots are ordinary roots; parametric equations
  keep the other symbols and may print `abs(a)`. Systems with a
  finite solution set are solved; underdetermined systems are
  refused in three spellings (`groebner_not_zero_dimensional`,
  `nonlinear_system_out_of_slice`, bare).
- `solve` is exact. Decimals come from `numv` (one expression),
  `roots` (all roots, with `completude:completa`/`parcial`), or
  `find_root` (one bracketed root by bisection). None of them
  accepts a `solve` result.
- Trigonometric answers are periodic families with `integer(k)`;
  recognised multiples of `pi` give `<complete>`, generic
  right-hand sides give `[estado-desconhecido] <branch-limited>`
  inverse-trig families, and a found-but-unproved root gives
  `<unknown>`. `exp`/`log` equations give `log(c) + 2*I*pi*k` and
  `exp(c)` families; `x==log(x)` and `x==exp(x)` give the `W`/`Wm1`
  branches in `<unknown>` status; most other transcendental
  equations refuse with `<transcendental_unsolved>`.
- `at(expr, solve(...))` substitutes a flat rule list into an
  expression, one value per rule, without simplifying. `fix`
  pins a `dsolve` family to data at a point, needing as many data
  as there are constants, and refusing underdetermined,
  inconsistent, nonlinear, or non-rational inputs by name.

With `eq` deciding identities, `solve` finding values, `at`
checking them, and `fix` pinning families, the REPL covers the
full arc of an equation: decide it, solve it, verify it, and
instantiate it.
