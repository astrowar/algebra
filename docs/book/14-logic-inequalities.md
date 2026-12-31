# Chapter 14 — Logic, Relations, Assumptions, and Inequalities

> *The symmath REPL (`smu_adapter`) — REPL syntax only. Every example in this
> chapter was captured by running the existing binary
> (`printf '...' | timeout 10 ./build/ui/smu_adapter`); nothing was built
> and no C++ API is used anywhere in this chapter.*

---

Logic in this REPL is not a separate language. There is no predicate
calculus, no prover you switch on, and no way to type a conjunction.
What there is, instead, is a set of *relations* — expressions built
with `==`, `!=`, `<`, `>`, `<=`, and `>=` — and three different
commands that do three different things with them:

- A **bare relation** on its own line is *decided or normalised*. The
  engine folds the constants, moves the variable to one side, and
  prints the relation in a canonical shape — or, if both sides are
  numbers, it decides it `verdadeiro` or `falso`.
- **`eq(l, r)`** asks whether two expressions are *the same for all
  values* of their symbols. It decides identities; it does not solve
  them.
- **`solve(rel, x)`** asks for the values of `x` that make a relation
  true. For inequalities it returns a list of interval relations, not
  a list of numbers.

Around those three sits **`assume`**, which records hypotheses for the
rest of the session, and two commands that turn logic into geometry:
**`analyze_rational(f, x)`**, which reports holes, poles, and
asymptotes of a rational function, and **`recurrence([c..], [a0..])`**,
which solves a linear recurrence with constant coefficients and
prints a closed form in `n`.

Four traps are worth stating before anything else, because each one
costs a reader ten minutes if met unannounced:

1. **`!=` cannot be typed as a bare relation.** `x != 0` is a syntax
   error. `!=` exists only inside `assume` (§14.4). The inequality
   sign that *does* work at top level is `==` for equality.
2. **`and`, `or`, and `not` are not commands.** `and(x>0, x<5)` is an
   *unknown function name*. `&&` is an unexpected character. The words
   `and` appear only in *output* — inside `solve` results and inside
   `piecewise_expand` — where you read them, not type them (§14.3).
3. **`assume` does not change everything.** It changes some
   `intg` and `refine` answers, and leaves `diff`, `eq`, `simplify`,
   `solve`, and `lim` untouched in every probe in this chapter
   (§14.5). An assumption that is even *unrelated* can break a
   computation that worked without it (§14.4.4).
4. **`condicoes:` is part of the answer, not an error.** Inequality
   `solve` always prints a `condicoes:` block naming its method;
   `intg(1/x, x)` prints `nonzero(x)`; and `verbose on` adds a proof
   trail to linear normalisation (§14.9).

The banner and the prompt are as in Chapter 1:

```text
sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'

> 2*k+1 > 0[exato] k > -1/2

>
```

`:help` introduces the families used in this chapter in three lines:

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

Read `lhs == rhs decide equivalencia` as the motto of §14.2, and the
`analise` line as the table of contents of §§14.7–14.8. The rest of
this chapter is the evidence behind those two lines.

## 14.1 Relations as expressions

### 14.1.1 The six operators

The six relation operators are `==`, `!=`, `<`, `>`, `<=`, and `>=`.
Five of them work as bare lines. The sixth, `!=`, does not — see
§14.1.4. A relation is an *expression*: it can appear inside
`piecewise`, inside `solve`, inside a list passed to `solve`, and as
an argument to `eq`. What a bare relation *does* on its own line
depends on what its sides are.

**Both sides numbers: the relation is decided.** The answer is
`<decidido> verdadeiro` or `<decidido> falso`, exactly as for `eq`
(§14.2):

```text
> 1 < 2[exato] <decidido> verdadeiro

> 1 > 2[exato] <decidido> falso

> 2 == 2[exato] <decidido> verdadeiro

> 2 == 3[exato] <decidido> falso

> 1 <= 1[exato] <decidido> verdadeiro

> 1 >= 2[exato] <decidido> falso

> 5 > 3[exato] <decidido> verdadeiro

> 3 > 2+1[exato] <decidido> falso
```

The last line folds `2+1` before deciding, which is why `3 > 2+1` is
false even though `3` and `2+1` look different on the page. Constants
are evaluated first; the comparison is second.

**A symbol on one side: the relation is returned, normalised.** The
engine collects the variable to one side, clears a common divisor,
and divides by the leading coefficient — flipping the sense when
that coefficient is negative:

```text
> x < 5[exato] x < 5

> 5 > x[exato] x < 5

> x == 1[exato] x==1

> x <= 1[exato] x <= 1

> x >= 1[exato] x >= 1

> x+1 > 3[exato] x > 2

> 2*x > 6[exato] x > 3

> 2*k+1 > 0[exato] k > -1/2

> 3*x <= 6[exato] x <= 2

> -2*x+6 >= 0[exato] x <= 3

> -k > 2[exato] k < -2

> - x/2 <= 3[exato] x >= -6

> x/2 > 1[exato] x > 2

> 2*(x+1) > 4[exato] x > 1

> 3*x+2 > x+4[exato] x > 1

> x >= 2*x[exato] x <= 0

> 1.5*x > 3[exato] x > 2
```

`5 > x` becomes `x < 5`: the engine does not merely print the
relation as typed, it puts the variable on the left and the constant
on the right. `x >= 2*x` becomes `x <= 0` — subtract `x` from both
sides, then divide by `-1`, flipping `>=` to `<=`. The two sign
flips in this chapter are the whole arithmetic of bare
normalisation: a negative divisor reverses the sense, a positive
divisor preserves it. §14.9 shows `verbose on` naming the rule for
each case.

**What normalisation does not do.** A relation whose sides are not
affine in the variable is printed essentially as typed, with only
folding applied:

```text
> x^2 > 1[exato] x^2 > 1

> x^2 + 1 >= 0[exato] x^2 + 1 >= 0

> sin(k) > 0[exato] sin(k) > 0

> cos(x) <= 1[exato] cos(x) <= 1

> x+1 > x[exato] x + 1 > x

> x > x+1[exato] x > x + 1

> x < x[exato] x < x

> x^2 > x[exato] x^2 > x

> 1/x > 0[exato] x^(-1) > 0

> 1/x > 2[exato] x^(-1) > 2
```

`x+1 > x` is *not* simplified to `1 > 0` (true); `x < x` is *not*
decided false. A bare relation is a normalisation, not a proof. If
you want a truth value for a non-affine relation, that is
`eq`'s or `solve`'s business (§§14.2, 14.6), and both have their
own limits. In particular `sin(k) > 0` comes back unchanged — a bare
relation is where the engine *stops*, not where it decides.

Fractions and decimals in the constant are handled exactly:

```text
> x > 1/2[exato] x > 1/2

> x/3 > 1[exato] x > 3

> x/4 >= 1[exato] x >= 4

> -1/2 < x[exato] x > -1/2

> x >= -1/2[exato] x >= -1/2
```

`1.5*x > 3` above normalises to `x > 2`: the decimal `1.5` is the
rational `3/2`, and dividing by it is exact. This is the same
exactness as Chapter 2's decimals-are-rationals rule, seen from the
relation side.

### 14.1.2 Bindings decide relations

A binding `x = 3` substitutes into a later bare relation, and then
the relation is decided as a numeric one:

```text
> x = 3[exato] 3

> x > 2[exato] <decidido> verdadeiro

> x > 5[exato] <decidido> falso

> x^2 > 8[exato] <decidido> verdadeiro

> x^2 > 10[exato] <decidido> falso

> x = 5[exato] 5

> x > 2[exato] <decidido> verdadeiro
```

`x^2 > 8` is decided because `x` is currently `3`, so the sides fold
to `9 > 8`. The binding is not a hypothesis (§14.4): it is a value,
and it is substituted *before* the relation is examined. Contrast
`lim` and `solve`, which treat their variable argument as a variable
whatever the binding says — §14.6.4 shows `solve(x^2-4>0, x)`
returning the two rays even after `x = 10`.

A binding does not survive `:clear`, but an `assume` does (§14.4.2).
The two are different kinds of session state, and the difference is
visible precisely here: clear the bindings and `x > 2` goes back to
being a symbolic relation.

```text
> clear
> x > 2[exato] x > 2
```

### 14.1.3 One relation at a time

A line holds exactly one relation. Chaining is trailing input:

```text
> x < y < zerro[sintaxe] coluna 7: trailing input after expression

> x > 0 > 1erro[sintaxe] coluna 7: trailing input after expression

> 1 < 2 < 3erro[sintaxe] coluna 7: trailing input after expression
```

There is no `0 < x < 5` in this syntax, and no `x < y < z`. To say
two things about one variable you use two lines, a `piecewise`
(§14.3.3), or a `solve` with a list (§14.6.3) — and the list form has
its own restrictions.

`==` chains are not even an error; they nest, in a way that is
unlikely to be what was intended:

```text
> x == x == x[exato] ==(x,==(x,x))
```

Read that as a warning label, not a feature: `==` nests to the right
in the parser, so `x == x == x` parses as `x == (x == x)` and prints
in constructor form. A single `==` is the relation; two in a row is
a relation *about* a relation, printed with `==` as a function name.
The same constructor form appears for `eq` of two different
relations (§14.2.4).

### 14.1.4 `!=`: the missing operator

`!=` is the only one of the six that cannot be typed as a bare
relation:

```text
> x != 0erro[sintaxe] coluna 4: '=' alone: use '==' for equations

> 2 != 3erro[sintaxe] coluna 4: '=' alone: use '==' for equations

> solve(x!=0,x)erro[sintaxe] coluna 9: '=' alone: use '==' for equations

> [x != 0, x > 0]erro[sintaxe] coluna 5: '=' alone: use '==' for equations

> piecewise(x != 0, 1/x, 0)erro[sintaxe] coluna 14: '=' alone: use '==' for equations
```

The parser reads `!=` as `!` followed by `=`, and the `=` alone
error fires before any mathematics. `!=` is *not* an infix
inequality in this syntax at all. It exists in exactly one place:
the right-hand side of an `assume` (§14.4), where `assume x != 0`
records the hypothesis that `x` is nonzero. Every `condicoes:` block
that mentions `x != 1` (§14.5, §14.9) is therefore written in the
engine's own output vocabulary, not in a syntax you can re-enter.

This asymmetry is easy to miss because `!=` *looks* like it belongs
with `<` and `>`. In this REPL it does not. "Not equal" as a
question is `==` plus `<decidido> falso`; "not equal" as a
hypothesis is `assume ... != ...`. There is no third form.

## 14.2 `eq(l, r)`: deciding equivalence

Chapter 8 introduced `eq`; this section takes the logic view of it.
`eq(l, r)` decides whether `l` and `r` denote the same value for
*all* values of their symbols — an identity, not a solution set.
It has three kinds of answer:

1. **`<decidido> verdadeiro`** — decided true. The sides are
   equivalent as identities.
2. **`<decidido> falso`** — decided false. They are not.
3. **A bare relation** `l==r` — *undecided*. The printed relation is
   the question handed back, not a verdict. It is not "false": it
   means the engine declined to decide.

```text
> eq((x+y)^2,x^2+2*x*y+y^2)[exato] <decidido> verdadeiro

> eq(x^2+1,(x+1)^2)[exato] x^2 + 1==(x + 1)^2

> eq(x,x+1)[exato] <decidido> falso

> eq(2*x+1,x+2)[exato] 2 * x + 1==x + 2
```

The second line is mathematically false as an identity — the sides
agree only at `x = 0` — and the engine says so only by silence.
The fourth line is also false as an identity (the sides agree only
at `x = 1`), and likewise undecided. Silence is not a third truth
value; it is the boundary of what `eq` decides.

### 14.2.1 What `eq` decides true

Polynomial normalisation is the workhorse: expansion, collection,
and folding make the two sides the same polynomial.

```text
> eq((x+y)^2,x^2+2*x*y+y^2)[exato] <decidido> verdadeiro

> eq(x^2-1,(x-1)*(x+1))[exato] <decidido> verdadeiro

> eq(2*x, x+x)[exato] <decidido> verdadeiro

> eq(1/2+1/3,5/6)[exato] <decidido> verdadeiro

> eq(factor(x^2-4),(x-2)*(x+2))[exato] <decidido> verdadeiro

> eq(2^10,1024)[exato] <decidido> verdadeiro

> eq(1/2,0.5)[exato] <decidido> verdadeiro

> eq(sqrt(4),2)[exato] <decidido> verdadeiro
```

`eq` decides through the calculus and algebra commands, because it
decides the *values* of its arguments:

```text
> eq(intg(exp(u),u,0,x),exp(x)-1)[exato] <decidido> verdadeiro

> eq(grad(x^2+y^2,[x,y]),list(2*x,2*y))[exato] <decidido> verdadeiro

> eq(list(2*x,2*y),list(2*x,2*y))[exato] <decidido> verdadeiro
```

Trigonometric identities decide when the engine has a reduction for
them:

```text
> eq(sin(x)^2+cos(x)^2,1)[exato] <decidido> verdadeiro

> eq(cos(x)^2,1-sin(x)^2)[exato] <decidido> verdadeiro
```

Note what is *not* in this list: `eq(sin(2*x), 2*sin(x)*cos(x))` is
undecided (§14.2.3). The double-angle formula is true, but `eq` has
no reduction for it in this build; the Pythagorean identity does
have one. Deciding is a matter of which reductions exist, not of
which identities are true.

### 14.2.2 What `eq` decides false — and the pattern behind it

Every `falso` in the captures for this chapter has the same shape:
after folding, the two sides differ by a *nonzero real constant*.

```text
> eq(x,x+1)[exato] <decidido> falso

> eq(x^2+1,x^2)[exato] <decidido> falso

> eq(x^2-1,x^2)[exato] <decidido> falso

> eq(2*x+1,2*x+2)[exato] <decidido> falso

> eq(1/3,0.333)[exato] <decidido> falso
```

`x` versus `x+1`, `x^2+1` versus `x^2`, `2*x+1` versus `2*x+2` — the
difference is a constant in each case, and the engine folds it and
decides false. Contrast the near-identical pairs it does *not*
decide:

```text
> eq(2*x+1,x+2)[exato] 2 * x + 1==x + 2

> eq(x^2,x+1)[exato] x^2==x + 1

> eq(x^2+2*x+1,x^2)[exato] x^2 + 2 * x + 1==x^2
```

Here the difference is a nonconstant polynomial (`x-1`,
`x^2-x-1`, `2*x+1`, …), and the engine declines. The practical rule
the captures suggest is therefore narrow: **if `eq` returns a bare
relation, do not read it as false; read it as "the difference is not
a constant the engine folds in one step."** To decide such a case,
rewrite one side first (`expand`, `factor`, `diff`, `intg`) and call
`eq` on the rewritten forms — as in §14.2.1 — or settle for knowing
the identity is not obvious to this engine.

Decimals are exact rationals, not approximations:
`eq(1/3, 0.333)` is false because `0.333` is `333/1000`, not because
the engine was picky. `eq(1/2, 0.5)` is true for the same reason.

The constant-difference pattern is real-only. Distinct Gaussian
rationals whose difference is a nonzero *complex* constant come
back undecided, even though they are mathematically false:

```text
> eq(I,-I)[exato] I==-I

> eq(1+I,1-I)[exato] 1 + I==1 - I

> eq(2*I,4*I)[exato] 2 * I==4 * I

> eq(I*I,-1)[exato] <decidido> verdadeiro
```

`eq(I, -I)`, `eq(1+I, 1-I)`, and `eq(2*I, 4*I)` all differ by a
complex constant (`2I`, `2I`, `2I`), yet `eq` returns the bare
relation. The last line decides because `I*I` folds to the real
`-1` first. So the practical rule above is narrower than it looks:
`falso` requires a real-constant difference in the probes; a
complex-constant difference is handed back undecided.

### 14.2.3 What `eq` does not decide

The undecided list is long, and it is the honest boundary of the
command:

```text
> eq(log(exp(x)),x)[exato] log(exp(x))==x

> eq(exp(log(x)),x)[exato] exp(log(x))==x

> eq(sqrt(x^2),x)[exato] (x^2)^(1/2)==x

> eq(sin(x+pi), -sin(x))[exato] sin(x + pi)==-sin(x)

> eq(log(x*y),log(x)+log(y))[exato] log(x * y)==log(x) + log(y)

> eq(1/x,x^(-1))[exato] x^(-1)==x^(-1)

> eq(2^x,x^2)[exato] 2^x==x^2
```

Several of these are true identities in the right domain
(`log(exp(x))==x`, `log(x*y)==log(x)+log(y)`), and one is false in
general (`sqrt(x^2)==x` fails for negative `x`). `eq` decides none
of them. The engine makes no domain assumptions here: it will not
assume `x > 0` to cancel `log` and `exp`, and it will not drop an
absolute value. That restraint is a feature when you are proving,
and a nuisance when you are checking — and §14.5 shows that even
*recording* `x > 0` with `assume` does not change `eq`'s answer.
`refine` is the command that uses the hypothesis (§14.5.1); `eq`
does not.

`eq(1/x, x^(-1))` deserves a second look: the printed relation is
`x^(-1)==x^(-1)`, identical on both sides, and still undecided.
Even syntactic identity after folding is not always enough — the
decision is made by the engine's normal form, not by eyeballing the
printed line. If a form matters, decide through a closed form `eq`
*does* fold, as in §14.2.1.

### 14.2.4 Bare `==`, and `eq` of relations

A bare `==` line decides exactly as `eq` does, because `:help` says
`lhs == rhs decide equivalencia`:

```text
> x^2+2*x+1 == (x+1)^2[exato] <decidido> verdadeiro

> x == x+1[exato] <decidido> falso

> x^2 == x+1[exato] x^2==x + 1

> 1+1 == 2[exato] <decidido> verdadeiro

> 2 == 3[exato] <decidido> falso

> x == 1[exato] x==1
```

`eq` takes exactly two arguments. A one-argument or three-argument
call never reaches the mathematics:

```text
> eq(1)erro[aridade] coluna 3: wrong number of arguments for this command

> eq(1,2,3)erro[aridade] coluna 3: wrong number of arguments for this command
```

`eq` can also be given *relations* as its arguments. Identical
relations decide true; different ones come back undecided in
constructor form:

```text
> eq(x>0, x>0)[exato] <decidido> verdadeiro

> eq(x>0, y>0)[exato] ==(>(x,0),>(y,0))

> eq(x<5, x<5)[exato] <decidido> verdadeiro

> eq(x<5, x<6)[exato] ==(<(x,5),<(x,6))

> eq(1<2, 2<3)[exato] ==(<(1,2),<(2,3))

> eq(1<2, 3<2)[exato] ==(<(1,2),<(3,2))
```

`eq(1<2, 2<3)` is undecided even though both relations are true:
`eq` compares the *relations*, not their truth values, and two
different relations are not decided equal. The constructor printing
`==(>(x,0),>(y,0))` is the same shape as the chained-`==` print of
§14.1.3 — a relation about relations, printed with the operator as
a function name. Do not try to re-enter it: `>(x,0)` is output
vocabulary, not input syntax.

## 14.3 `and`, `or`, `not`: reading output, not typing input

### 14.3.1 The input side: nothing to type

The logical connectives do not exist in the input syntax:

```text
> x > 0 && x < 5erro[sintaxe] coluna 7: unexpected character

> and(x>0,x<5)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> or(x<0,x>1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> not(x>0)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'dot'?

> and(1<2, 2<3)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products
```

`&&` fails at the character level; `and`, `or`, and `not` parse as
function names and are refused because they are not in the
confirmed catalogue (the `not` error even helpfully suggests `dot`,
which is not what was meant). Even re-entering a *result* fails:

```text
> list(and((x > -2),(x < 2)))erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products
```

The output of `solve` cannot be fed back into `solve` or into
`list`. It is a printed answer, and the `and` in it is a printed
word. This is the single most common false expectation about this
REPL's logic: there is no boolean algebra to *use*, only boolean
*shapes* to *read*.

### 14.3.2 The output side: `and` as one interval

Where `and` appears in output is inside `solve` results for
inequalities (§14.6). A single bounded interval is printed as one
`and(...)` entry: both bounds must hold at once.

```text
> solve(x^2-4<0,x)[exato] <complete> list(and((x > -2),(x < 2)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x^2-4<=0,x)[exato] <complete> list(and((x >= -2),(x <= 2)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(1-x^2>0,x)[exato] <complete> list(and((x > -1),(x < 1)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver
```

An unbounded answer is not one `and` but a list of separate rays,
one per entry — the list itself is the disjunction:

```text
> solve(x^2-4>0,x)[exato] <complete> list((x < -2),(x > 2))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver
```

There is no `or(...)` constructor anywhere in the captures: the
list *is* the `or`. Each entry is one connected piece of the
solution set; `and` joins the two bounds of a single piece. A
solution set with three pieces has three entries, exactly one of
which may be an `and`:

```text
> solve(x^3-x<0,x)[exato] <complete> list((x < -1),and((x > 0),(x < 1)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x^4-5*x^2+4>0,x)[exato] <complete> list((x < -2),and((x > -1),(x < 1)),(x > 2))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver
```

The whole real line, when it is the answer, is printed as an
`and` of two infinities:

```text
> solve(5>3,x)[exato] <complete> list(and(>(x,-infinity),<(x,+infinity)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x^2>=0,x)[exato] <complete> list(and(>(x,-infinity),<(x,+infinity)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver
```

Note the constructor spelling here — `>(x,-infinity)` and
`<(x,+infinity)`, operator-first — against the infix spelling
`(x > -2)` used for finite bounds. The engine prints the whole-line
answer in its internal form and finite bounds in infix form. Both
mean the same kind of thing: a relation. §14.7's pole entries use
the same bare `+infinity` / `-infinity` tokens.

An isolated point is printed as an equality entry, not an `and`:

```text
> solve((x-1)^2<=0,x)[exato] <complete> list((x==1))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver
```

No `not(...)` constructor appeared in any output captured for this
chapter — not in `solve`, not in `piecewise_expand`, not anywhere.
Negation is expressed by choosing the complementary operator
(`x < -2` instead of `x >= -2`), never by wrapping a relation in
`not`. If you find yourself wanting `not`, the tool you want is
probably `solve` with the opposite operator.

### 14.3.3 `and` in `piecewise_expand`

The other place `and` appears in output is `piecewise_expand`,
which multiplies out products of `piecewise` conditions. The
conditions are relations, and a product of two conditionals needs
the *conjunction* of their conditions:

```text
> piecewise(x>0,x,x<=0,-x)[exato] piecewise((x > 0),x,(x <= 0),-x)

> piecewise_expand(2*piecewise(x>0,x,x<=0,-x))[exato] piecewise((x > 0),2 * x,(x <= 0),-2 * x)

> piecewise_expand(piecewise(x>0,x,x<=0,-x)*piecewise(x>0,1,x<=0,2))[exato] piecewise(and((x > 0),(x > 0)),x,and((x > 0),(x <= 0)),2 * x,and((x <= 0),(x > 0)),-x,and((x <= 0),(x <= 0)),-2 * x)
```

A `piecewise` line is itself a relation-bearing expression: the
conditions print parenthesised — `piecewise((x > 0),x,(x <= 0),-x)`
— and `piecewise_expand` combines them with `and`. The redundant
`and((x > 0),(x > 0))` is printed as written, not simplified: the
engine builds the conjunction mechanically from the two factors.
Relations as *conditions* are the one input form where several
relations coexist on one line, and they do so as alternating
condition/value pairs, not as a logical formula.

## 14.4 `assume`: session hypotheses

### 14.4.1 The narrow syntax

`assume` records a relation for the rest of the session. The form
is, and is only:

```text
assume <name> >  <term>
assume <name> <  <term>
assume <name> != <term>
```

where `<term>` is a number (including a decimal literal) or a single
name. The response lists
*all* hypotheses recorded so far, in the order they were given,
indented two spaces:

```text
> assume x > 0hipoteses:
  x > 0

> assume y < 3hipoteses:
  x > 0
  y < 3

> assumehipoteses:
  x > 0
  y < 3
```

Bare `assume` with no argument lists the current hypotheses.
`assume clear` removes them all:

```text
> assume clearhipoteses limpas
hipoteses: nenhuma declarada
```

The syntax is strict, and the errors say what is allowed. Only
`>`, `<`, and `!=` — not `>=`, `<=`, or `==` (the `==` error
distinguishes a *binding* `a = 1` from an assumption):

```text
> assume x >= 0erro[sintaxe] coluna 8: unexpected trailing text after the assumption

> assume x <= 5erro[sintaxe] coluna 8: unexpected trailing text after the assumption

> assume x == 1erro[sintaxe] coluna 8: '=' fixes a value: use 'a = 1' (binding); assume declares relations only

> assume 0 < xerro[sintaxe] coluna 8: left side must be a name (letter or '_' first, then letters/digits/'_')

> assume sin(x) > 0erro[sintaxe] coluna 8: left side must be a name (letter or '_' first, then letters/digits/'_')

> assume x > 2*3erro[sintaxe] coluna 8: right-hand side must be a number or a name (arithmetic is not part of this slice)

> assume xerro[sintaxe] coluna 8: assume expects 'nome > 0', 'nome < termo' ou 'nome != 0' (use 'assume clear')

> assume x > 0 > 1erro[sintaxe] coluna 8: unexpected trailing text after the assumption
```

The left side must be a single name; the right side a number or a
single name, not an arithmetic expression. `assume x > -1`,
`assume x < y`, `assume x > y`, and `assume x != 2` are all
accepted. `assume a > x` is accepted and recorded verbatim, as a
relation between two names — whether any engine *uses* a
name-to-name hypothesis is a separate question (§14.5). A decimal
literal is a number, but a fraction expression is not:

```text
> assume x > 2.5hipoteses:
  x > 2.5

> assume x != 0.5hipoteses:
  x > 2.5
  x != 0.5

> assume x > 1/2erro[sintaxe] coluna 8: right-hand side must be a number or a name (arithmetic is not part of this slice)
```

So `2.5` and `0.5` are accepted as numbers, while `1/2` is rejected
with the same "right-hand side must be a number or a name" error
as `2*3` above.

### 14.4.2 Hypotheses are not bindings

`:vars` lists *bindings* — `name = expr` lines — and never lists
hypotheses. The two kinds of session state live side by side and
are reported by different commands:

```text
> assume x > 0hipoteses:
  x > 0

> :varssem bindings de sessao (use 'nome = expressao')

> x = 3[exato] 3

> :varsbindings de sessao:
  x = 3

> assume y > 0hipoteses:
  x > 0
  y > 0

> :varsbindings de sessao:
  x = 3
```

The `assume y > 0` listing still shows the earlier `x > 0` first —
hypotheses accumulate in the order given. The `:vars` output after
`assume y > 0` still shows only `x = 3`.
To see the hypotheses you ask `assume` itself. `assume` and `:vars`
are the two windows into the session, and neither shows the other's
contents.

Hypotheses are not checked for consistency and not deduplicated:

```text
> assume x > 0hipoteses:
  x > 0

> assume x < 0hipoteses:
  x > 0
  x < 0

> assume x > 0hipoteses:
  x > 0
  x < 0
  x > 0
```

`x > 0` and `x < 0` coexist silently, and the repeated `x > 0` is
recorded a second time. An inconsistent hypothesis set is not an
error; it is a list.

Hypotheses survive `:clear` — they are not bindings, and `:clear`
clears bindings only. Only `assume clear` (or a fresh process)
removes them:

```text
> assume x > 0hipoteses:
  x > 0

> clear
> :varssem bindings de sessao (use 'nome = expressao')

> assumehipoteses:
  x > 0
```

### 14.4.3 What `assume` records is a relation, not a value

`assume x > 0` does not bind `x` to anything. The next bare
relation is still symbolic, and `refine`'s use of the hypothesis
(§14.5.1) does not make `x` a number:

```text
> assume x > 0hipoteses:
  x > 0

> x > 0[exato] x > 0

> x < 0[exato] x < 0
```

Both relations print back unchanged. The hypothesis is consulted
only by commands that ask "do I know the sign?" — and only in the
shapes those commands recognise (§14.5). A binding, by contrast,
substitutes (§14.1.2). Keeping the two apart is most of keeping
`assume` straight.

### 14.4.4 The `!=` poisoning quirk

`assume ... != 0` is safe. `assume ... != <nonzero number>` is
not, at least not for every command. Captured in a fresh session:

```text
> assume b != 2hipoteses:
  b != 2

> intg(1/x,x)recusado: entrada invalida para esta operacao

> intg(1/(x^2+a),x)recusado: entrada invalida para esta operacao

> refine(abs(x))recusado: entrada invalida para esta operacao
```

The same `intg(1/x, x)` without the assumption is
`<closed> log(abs(x)) + C`. The refusal has no angle-bracket tag —
a bare `recusado: entrada invalida para esta operacao` — which is
itself a signal that this is not an ordinary, diagnosed refusal.
The poisoning is command-dependent, not total:

```text
> assume x != 2hipoteses:
  x != 2

> diff(x^2,x)[exato] 2 * x

> eq(x,x)[exato] <decidido> verdadeiro

> simplify(x+x)recusado: entrada invalida para esta operacao

> 1+1recusado: entrada invalida para esta operacao
```

`diff` and `eq` still work under `x != 2`; `simplify` and even the
bare arithmetic `1+1` refuse. `assume clear` restores normal
behaviour:

```text
> assume clearhipoteses limpas
hipoteses: nenhuma declarada

> diff(x^2,x)[exato] 2 * x
```

By contrast `assume b != 0` and `assume x != 0` behave innocuously
in the same probes:

```text
> assume x != 0hipoteses:
  x != 0

> intg(1/x,x)[exato] <closed> log(abs(x)) + C
condicoes:
nonzero(x)

> refine(abs(x))[exato] abs(x)
```

The honest summary is: **`!= 0` is the usable form of `!=` in
`assume`; `!=` with a nonzero right-hand side is recorded and
printed, but it poisons some evaluation paths in a
command-dependent way that this chapter does not pretend to have a
rule for.** Chapter 6 (§6.12) reached the same conclusion from
`intg`; the captures here extend it to `simplify` and bare
arithmetic. When a session starts refusing things that worked
before, `assume` is the first thing to check, and `assume clear`
the first thing to try.

### 14.4.5 Guardable hypotheses: `assumptions`, `ask`, `assuming`

`assume` (§14.4) records hypotheses in the session. The three
commands in this subsection do something narrower and safer: they
build a *scoped* set of hypotheses, use it for one operation, and
discard it. Nothing persists, and nothing is read from the session
state.

`assumptions(rel, ...)` collects relational hypotheses into a
list. Only relations are accepted — `integer(n)`, `real(x)`, and
other non-relational facts are refused in this first cut:

```text
> assumptions(a>b, b>0)[exato] list((a > b),(b > 0))
```

`ask(pred, H)` checks a predicate against a hypothesis set built
by `assumptions`. The answer is one of `true`, `false`, or
`unknown` — never a guess:

```text
> ask(a>b, assumptions(a>b))[exato] true
> ask(x>z, assumptions(x>y, y>z))[exato] true
> ask(z>0, assumptions(x>y, y>z, z>=0))[exato] unknown
> ask(a>b, assumptions(b>a))[exato] false
```

The second line is transitivity: `x > y` and `y > z` give `x > z`.
The third is the honest case: `z >= 0` does not prove `z > 0`, so
the answer is `unknown`, not `true`. The implementation is a
difference graph over the atoms, with a three-bit mask for
less-than / equal / greater-than and transitive composition;
`ask` decides only what the graph proves.

`assuming(H, expr)` evaluates `expr` under the hypothesis set `H`
for exactly one call, then restores the previous context:

```text
> assuming(assumptions(a>b), refine(sqrt((a-b)^2)))[exato] a - b
> refine(sqrt((a-b)^2))[exato] ((a - b)^2)^(1/2)
```

The second line is the same expression without `assuming`: the
context is gone, and `refine` leaves the square root alone. The
injection reaches only `simplify`, `full_simplify`, `refine`, and
`solve` in this first cut — other commands ignore `H` entirely.
And `simplify` still does not fold `abs` under hypotheses (that
is `refine`'s job):

```text
> assuming(assumptions(a>b), simplify(abs(a-b)))[exato] abs(a - b)
> assuming(assumptions(a>b), solve((a-b)*x==1,x))[exato] list((x==(-b + a)^(-1)))
```

Unlike `assume`, `assuming` never poisons a session: a refused or
malformed call leaves nothing behind. What is not yet available:
chains like `0 < b < a`, facts such as `integer(n)` or `real(x)`,
negations and disjunctions, and `consistent()` / `implies()` /
`reduce(H)` queries. Those are documented as future work, not
silently approximated.

## 14.5 How assumptions affect other commands

The effect of an assumption is operation-specific. This section
goes command by command, with and without the assumption, in the
same session where that matters.

### 14.5.1 `refine`: the one command that reads `> 0`

`refine` simplifies an expression *using* the hypotheses. In the
probes, it fires for exactly three inner shapes — `abs`, `sqrt` of a
square, and `exp(log(...))` — and only when the argument *inside*
that shape is a hypothesis of the form `<name> > 0` on that exact
name. It does, however, rewrite such subterms inside larger
expressions:

```text
> refine(abs(x))[exato] abs(x)

> refine(sqrt(x^2))[exato] (x^2)^(1/2)

> refine(exp(log(x)))[exato] exp(log(x))

> assume x > 0hipoteses:
  x > 0

> refine(abs(x))[exato] x

> refine(sqrt(x^2))[exato] x

> refine((x^2)^(1/2))[exato] x

> refine(exp(log(x)))[exato] x

> refine(abs(-x))[exato] abs(-x)

> refine(abs(2*x))[exato] abs(2 * x)

> refine(sqrt(x*y))[exato] (x * y)^(1/2)

> refine(log(exp(x)))[exato] log(exp(x))
```

Under `x > 0`: `abs(x)` becomes `x`, `sqrt(x^2)` becomes `x`,
`exp(log(x))` becomes `x`, and so do `abs(x)+1`, `sqrt(x^2)+1`,
`abs(x)^2`, and `2*abs(x)` — the surrounding expression is
traversed, and the matching subterm is rewritten:

```text
> refine(abs(x)+1)[exato] x + 1

> refine(sqrt(x^2)+1)[exato] x + 1

> refine(abs(x)^2)[exato] x^2

> refine(2*abs(x))[exato] 2 * x
```

But `abs(-x)` stays, `abs(2*x)` stays, `sqrt(x*y)` stays, and
`log(exp(x))` stays — the restriction is on the argument *inside*
`abs`/`sqrt`/`exp(log(...))`: it must be the hypothesised bare
name, not a compound expression. `refine` also does not cancel
`log` and `exp` in the other order. Surrounding a bare-name
subterm in a larger expression is fine; hiding a compound
argument inside the shape is not.

The name must match. `assume a > 0` refines `abs(a)`, `sqrt(a^2)`,
and `exp(log(a))`, and leaves `abs(x)` alone; `assume y > 0` adds
`refine(abs(y))` → `y` without disturbing `a`'s:

```text
> assume a > 0hipoteses:
  a > 0

> refine(abs(a))[exato] a

> refine(sqrt(a^2))[exato] a

> refine(exp(log(a)))[exato] a

> refine(abs(x))[exato] abs(x)

> assume y > 0hipoteses:
  a > 0
  y > 0

> refine(abs(y))[exato] y

> refine(sqrt(y^2))[exato] y

> refine(sqrt(x*y))[exato] (x * y)^(1/2)
```

And `< 0` does nothing at all in these probes. `assume x < 0`
leaves `refine(abs(x))`, `refine(sqrt(x^2))`, and
`refine(exp(log(x))` exactly as they were without any hypothesis.
`refine` knows "positive", and in this build it does not know
"negative" — `abs(x)` under `x < 0` is not rewritten to `-x`. The
asymmetry is real, and it is the reason `refine` answers with the
hypothesis only in the strict-positive direction.

`simplify` never uses hypotheses, in either direction:

```text
> simplify(sqrt(x^2))[exato] abs(x)

> assume x > 0hipoteses:
  x > 0

> simplify(sqrt(x^2))[exato] abs(x)
```

`simplify(sqrt(x^2))` is `abs(x)` with or without `x > 0`. The
two commands differ precisely here: `simplify` gives the
sign-neutral form, `refine` gives the hypothesis-committed form.

### 14.5.2 `intg`: the sign of the logarithm, and the sign of `a`

`intg(1/x, x)` is the textbook case. Without a hypothesis the
answer is the sign-neutral `log(abs(x)) + C`, with a `condicoes:`
block stating the side condition the formula needs:

```text
> intg(1/x,x)[exato] <closed> log(abs(x)) + C
condicoes:
nonzero(x)

> assume x > 0hipoteses:
  x > 0

> intg(1/x,x)[exato] <closed> log(x) + C
condicoes:
nonzero(x)

> assume clearhipoteses limpas
hipoteses: nenhuma declarada

> assume x < 0hipoteses:
  x < 0

> intg(1/x,x)[exato] <closed> log(-x) + C
condicoes:
nonzero(x)
```

`x > 0` drops the `abs`; `x < 0` replaces it with `-x`. The
`assume clear` between the two cases is essential: without it the
second `assume` would accumulate after the first (§14.4.2), and the
retained `x > 0` would still give `log(x) + C`. Note that
the `condicoes:` block `nonzero(x)` is present in *all three*
cases — the hypothesis changes the *form* of the logarithm, not
whether the antiderivative needs `x ≠ 0`. The condition is part of
the answer, not a leftover from the no-hypothesis case.

A name-to-name hypothesis does not do this. `assume a > x` leaves
`intg(1/x, x)` as `log(abs(x)) + C`, because the hypothesis does
not fix the sign of `x` alone:

```text
> assume a > xhipoteses:
  a > x

> intg(1/x,x)[exato] <closed> log(abs(x)) + C
condicoes:
nonzero(x)
```

And an unrelated `!= 0` hypothesis does not change the form either:
`assume b != 0` leaves `log(abs(x)) + C` and the `nonzero(x)`
condition, exactly as with no hypothesis. Only a `> 0` or `< 0`
hypothesis *on the integration variable itself* selects the
logarithm's argument.

The second `intg` effect is the quadratic denominator. Without a
hypothesis the sign of the parameter is undetermined and the
integral is refused:

```text
> intg(1/(x*x+a),x)recusado: operacao nao suportada pelo motor <quadratic_sign_undetermined>

> assume a > 0hipoteses:
  a > 0

> intg(1/(x*x+a),x)[exato] <closed> arctan(a^(-1/2) * x) * a^(-1/2) + C

> intg(1/(x^2-a),x)[exato] <closed> 1/2 * a^(-1/2) * (log(abs(x - a^(1/2))) - log(abs(x + a^(1/2)))) + C
```

`a > 0` unlocks *both* `x^2 + a` (arctan form) and `x^2 - a`
(logarithm form), and `assume clear` restores the refusal for
both. The hypothesis `a > 0` is a fact about `a`'s sign; the engine
uses it to pick the antiderivative family, and prints no
`condicoes:` block for the unlocked answers — the condition is
discharged by the hypothesis, silently.

`a < 0` unlocks only one of the two:

```text
> assume a < 0hipoteses:
  a < 0

> intg(1/(x*x+a),x)[exato] <closed> 1/2 * (-a)^(-1/2) * (log(abs(x - (-a)^(1/2))) - log(abs(x + (-a)^(1/2)))) + C

> intg(1/(x^2-a),x)recusado: operacao nao suportada pelo motor <negative_parameter_branch>
```

With `a < 0`, `x^2 + a` is `x^2 - |a|`, so the logarithm form
unlocks; `x^2 - a` is `x^2 + |a|`, which should be the arctan
form, but it is refused with `<negative_parameter_branch>` instead.
The `a < 0` case is partial, not symmetric with `a > 0`.

By contrast, denominators whose poles are *numbers* carry their
conditions explicitly, hypothesis or not:

```text
> intg(1/(x-1),x)[exato] <closed> log(abs(-1 + x)) + C
condicoes:
x != 1

> intg(1/(x^2-1),x)[exato] <closed> 1/2 * log(abs(-1 + x)) - 1/2 * log(abs(1 + x)) + C
condicoes:
x != 1, x != -1

> intg(1/(x^2+2*x+1),x)[exato] <closed> -(1 + x)^(-1) + C
condicoes:
x != -1

> intg(1/sqrt(x),x)[exato] <closed> 2 * x^(1/2) + C
condicoes:
nonzero(x)
```

`x != 1, x != -1` is the output-vocabulary form of §14.1.4: the
engine states the excluded points in the same `!=` notation that
you cannot type as a bare relation, but only inside a `condicoes:`
block. `intg(1/(x^2-1), x)` needs no hypothesis to succeed — the
poles are at `±1`, not at a parameter of unknown sign — and it
carries its conditions openly instead.

`diff` never uses hypotheses, and never prints `condicoes:`:

```text
> diff(1/(x^2+a),x)[exato] -(x^2 + a)^(-2) * 2 * x

> assume a > 0hipoteses:
  a > 0

> diff(1/(x^2+a),x)[exato] -(x^2 + a)^(-2) * 2 * x

> diff(sqrt(x^2),x)[exato] (x^2)^(-1/2) * x

> assume x > 0hipoteses:
  a > 0
  x > 0

> diff(sqrt(x^2),x)[exato] (x^2)^(-1/2) * x

> diff(log(x),x)[exato] x^(-1)
```

Differentiation is formal: `diff(sqrt(x^2), x)` is the chain-rule
form `(x^2)^(-1/2) * x` whether or not `x > 0` is recorded, and
`diff(abs(x), x)` is refused as `<differentiate_absent>` under
every hypothesis. The sign hypotheses that so visibly change
`intg` and `refine` leave `diff` untouched.

### 14.5.3 `eq`, `solve`, and `lim`: no effect at all

`eq` ignores hypotheses, including the ones that change `refine`:

```text
> eq(sqrt(x^2),x)[exato] (x^2)^(1/2)==x

> assume x > 0hipoteses:
  x > 0

> eq(sqrt(x^2),x)[exato] (x^2)^(1/2)==x

> eq(log(exp(x)),x)[exato] log(exp(x))==x

> refine(sqrt(x^2))[exato] x
```

The last two lines are the whole story in miniature: in the same
session, with `x > 0` recorded, `eq` still declines
`sqrt(x^2) == x` while `refine` rewrites it to `x`. `eq` decides
identities without domain help; `refine` rewrites with domain
help. `solve` ignores hypotheses too — §14.6.4 shows
`solve(x^2-4==0, x)` returning both `±2` under `x > 0`:

```text
> assume x > 0hipoteses:
  x > 0

> solve(x^2-4==0,x)[exato] <complete> resultados:
1) x=-2
2) x=2

> solve(x^2-4>0,x)[exato] <complete> list((x < -2),(x > 2))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver
```

And `lim` ignores them, as Chapter 6 (§6.12) found:

```text
> lim(1/(x*x+a),x,0)recusado: operacao nao suportada pelo motor <unknown>

> assume a > 0hipoteses:
  a > 0

> lim(1/(x*x+a),x,0)recusado: operacao nao suportada pelo motor <unknown>
```

| Command | Effect of `assume x > 0` (probes) |
|---|---|
| `refine` | Fires for `abs(x)`, `sqrt(x^2)`, `exp(log(x))`, and such subterms inside larger expressions |
| `intg(1/x, x)` | `log(abs(x))` → `log(x)` |
| `intg(1/(x^2±a), x)` | Refusal → closed form, if `a > 0`; if `a < 0`, only `x^2 + a` unlocks |
| `simplify` | None |
| `diff` | None |
| `eq` | None |
| `solve` | None |
| `lim` | None |

The table is the chapter's practical rule for assumptions:
**check the transcript with and without the hypothesis, and
believe the transcript.** `assume` is recorded faithfully and
printed faithfully; whether it matters is a property of the
command, not of the hypothesis.

## 14.6 `solve` of inequalities

### 14.6.1 The shape of an inequality answer

`solve(rel, x)` with a relation whose operator is `<`, `<=`, `>`,
or `>=` returns a list of interval relations, marked
`<complete>`, always followed by a `condicoes:` block naming the
method:

```text
> solve(x^2-1>0,x)[exato] <complete> list((x < -1),(x > 1))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x^2-1<0,x)[exato] <complete> list(and((x > -1),(x < 1)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x^2-1>=0,x)[exato] <complete> list((x <= -1),(x >= 1))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x^2-1<=0,x)[exato] <complete> list(and((x >= -1),(x <= 1)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver
```

The four strict/non-strict variants of the same quadratic are the
cleanest way to learn the reading. `>` and `<` give open bounds;
`>=` and `<=` include the critical point. The two rays of an
exterior answer are separate list entries; the single bounded
interval of an interior answer is one `and(...)` entry (§14.3.2).
The `condicoes:` block says, in the engine's own words, that the
method is *exact sampling between criticals*, with the criticals
enumerated completely by the solver. Read it as the engine's
claim that the critical-point list is complete — that is what
`<complete>` rests on.

Linear inequalities are the degenerate case with one critical:

```text
> solve(2*x+3>0,x)[exato] <complete> list((x > -3/2))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(-2*x+6>=0,x)[exato] <complete> list((x <= 3))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x>=1,x)[exato] <complete> list((x >= 1))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(0<x,x)[exato] <complete> list((x > 0))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver
```

The sign flip of §14.1.1 reappears here: `-2*x+6>=0` is `x <= 3`,
not `x >= 3`. And the bare-relation printing of §14.1.1 and the
`solve` answer agree on the bound, because both normalise the same
affine relation — `2*x+3>0` as a bare line is `x > -3/2`, and
`solve` returns exactly that, wrapped in a list.

### 14.6.2 Critical points: multiplicities, degrees, and rationals

The engine finds the critical points — the zeros of the
expression, and the poles of a rational expression — and samples
the sign between them. Multiplicities matter only for the
boundaries, not for the shape:

```text
> solve(x^2>0,x)[exato] <complete> list((x < 0),(x > 0))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x^2>=0,x)[exato] <complete> list(and(>(x,-infinity),<(x,+infinity)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve((x-1)^2<=0,x)[exato] <complete> list((x==1))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve((x^2-2)^2>0,x)[exato] <complete> list((x < -2^(1/2)),and((x > -2^(1/2)),(x < 2^(1/2))),(x > 2^(1/2)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver
```

The double root at `0` in `x^2>0` does not split the line into a
bounded piece and two rays — the sign is positive on both sides,
so the answer is two rays meeting at the excluded point `0`.
`(x-1)^2<=0` holds only at the point itself, printed as the
equality entry `(x==1)`. Higher degrees simply have more
critical points:

```text
> solve(x^3-x<0,x)[exato] <complete> list((x < -1),and((x > 0),(x < 1)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x^4-5*x^2+4>0,x)[exato] <complete> list((x < -2),and((x > -1),(x < 1)),(x > 2))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve((2*x-3)*(x+1)<0,x)[exato] <complete> list(and((x > -1),(x < 3/2)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver
```

Irrational critical points print in exact radical form, with the
exponent written `2^(1/2)`:

```text
> solve(x^2-2>0,x)[exato] <complete> list((x < -2^(1/2)),(x > 2^(1/2)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver
```

Rational expressions are *not* refused, despite the corpus file
name that says otherwise in Portuguese. The pole at `0` is a
critical point like any zero:

```text
> solve(1/x>2,x)[exato] <complete> list(and((x > 0),(x < 1/2)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(1/x>0,x)[exato] <complete> list((x > 0))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(1/x<0,x)[exato] <complete> list((x < 0))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x/(x-1)>1,x)[exato] <complete> list((x > 1))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver
```

`1/x>2` is the instructive one: the solution is the bounded
interval `0 < x < 1/2`, printed as a single `and`, because the
pole at `0` excludes the left side and the zero of `1/x - 2` at
`1/2` excludes the right. A rational inequality is solved by its
zeros *and* its poles; forgetting the pole is the classic error,
and the engine does not make it.

Constants and polynomials with no real criticals are decided
without any sampling:

```text
> solve(5>3,x)[exato] <complete> list(and(>(x,-infinity),<(x,+infinity)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(5<3,x)[exato] <complete> sem solucoes (conjunto vazio provado)
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x^2+1>0,x)[exato] <complete> list(and(>(x,-infinity),<(x,+infinity)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x^2+1<0,x)[exato] <complete> sem solucoes (conjunto vazio provado)
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver
```

The whole line prints in the constructor form
`and(>(x,-infinity),<(x,+infinity))` (§14.3.2), and the empty set
prints as `sem solucoes (conjunto vazio provado)` — *proved*
empty, not merely "no solutions found". One printing oddity to
record verbatim — for the literal input `x >= -1/2` only: the
bound comes out as `-2^(-1)`:

```text
> solve(x >= -1/2,x)[exato] <complete> list((x >= -2^(-1)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(-x > -2,x)[exato] <complete> list((x < 2))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(2*x>=-1,x)[exato] <complete> list((x >= -1/2))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve(x>=-3/2,x)[exato] <complete> list((x >= -3 * 2^(-1)))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver
```

`-2^(-1)` is `-1/2` written as a reciprocal power. The value is
right; the spelling is the engine's, and it is worth recognising
so that `x >= -2^(-1)` is not misread as `x >= -2^...` anything
else. Other input forms do not use it: `2*x>=-1` prints the bound
as `-1/2`, and `x>=-3/2` prints `-3 * 2^(-1)`. The oddity is a
property of the literal `x >= -1/2` input, not a general rule for
negative-half bounds.

### 14.6.3 Filtering equations with inequalities

A list mixing `==` and inequalities works: the equation gives
candidate values, the inequalities keep the ones that satisfy
them. The answer is a single assignment, not a list:

```text
> solve([x^2-2==0, x>0], x)[exato] <complete> x=2^(1/2)

> solve([x^2-4==0, x>0],x)[exato] <complete> x=2

> solve([x^2-4==0, x>3],x)[exato] <complete> sem solucoes (conjunto vazio provado)

> solve([x>0, x^2-4==0],x)[exato] <complete> x=2

> solve([x^2-4==0, x>=2],x)[exato] <complete> x=2

> solve([x^2-4==0, x<=0],x)[exato] <complete> x=-2
```

Order does not matter, and the boundary cases respect strictness:
`x>=2` keeps `2`, `x>0` keeps `2` and drops `-2`, `x>3` keeps
neither and the empty set is proved. Compare the bare equation
answer, which is a numbered list:

```text
> solve(x^2-4==0,x)[exato] <complete> resultados:
1) x=-2
2) x=2
```

The filtered answer collapses to one assignment precisely
because exactly one root survives. Filtering is done *inside*
`solve`; there is no second step. (Chapter 8's `at` refuses
inequality lists with `<at_rule_not_equation>` — §14.6.4.)

Filtering is limited to linear and quadratic equations with real
roots in the probes. Higher-degree and complex-root equations are
refused, without a tag:

```text
> solve([2*x-4==0, x>0],x)[exato] <complete> x=2

> solve([x^2-2==0, x>0],x)[exato] <complete> x=2^(1/2)

> solve([x^3-1==0, x>0],x)recusado: operacao nao suportada pelo motor

> solve([x^2+1==0, x>0],x)recusado: operacao nao suportada pelo motor
```

The equation must supply real candidate values for the inequality
to filter; `x^3-1==0` (degree three) and `x^2+1==0` (no real
roots) are outside the slice, and neither refusal carries an
angle-bracket tag.

A list of *only* inequalities is refused when it has two or more
entries — but a single inequality, and an equation plus any
number of inequalities, is accepted:

```text
> solve([x^2-4>0,x>1],[x])recusado: operacao nao suportada pelo motor <inequality_system_unsupported>

> solve([x>0,x<5],x)recusado: operacao nao suportada pelo motor <inequality_system_unsupported>

> solve([x>0],x)[exato] <complete> list((x > 0))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve([x^2-4==0, x>0, x<5],x)[exato] <complete> x=2

> solve([x^2-4==0, x>0, x<1],x)[exato] <complete> sem solucoes (conjunto vazio provado)
```

The conjunction `x>0` and `x<5` that you would naturally write as
a list of two inequalities is exactly the form refused. A lone
inequality is accepted (and returns itself in a list, with the
usual `condicoes:` block), and `x>0` together with `x<5` filters
the equation `x^2-4==0` fine when the equation is present.
To express a conjunction of inequalities alone you solve one
inequality (which returns `and(...)` intervals) — there is no
two-inequality list form.

### 14.6.4 Bindings, `eval`, and the refusals

Inequality answers are lists of relations, not rules, so they
behave differently from equation answers in three ways.

First, `eval` strips the `<complete>` tag and the `condicoes:`
block:

```text
> eval(solve(x^2-4>0,x))[exato] list((x < -2),(x > 2))
```

Second, a binding stores the list, and `:vars` shows the binding
in its source form:

```text
> q = solve(x^2-4>0,x)[exato] list((x < -2),(x > 2))

> q[exato] list((x < -2),(x > 2))

> :varsbindings de sessao:
  q = solve(x^2-4>0,x)
  _ = (solve(x^2-4>0,x))
```

Third, `at` refuses it, because there is no equation rule to
substitute:

```text
> at(1,solve(x^2-4>0,x))recusado: entrada invalida para esta operacao <at_rule_not_equation>
```

And `solve` ignores session bindings and hypotheses for its
variable, as promised in §14.1.2 and §14.5.3:

```text
> x = 10[exato] 10

> x > 2[exato] <decidido> verdadeiro

> solve(x^2-4>0,x)[exato] <complete> list((x < -2),(x > 2))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver
```

The second argument of `solve` is a *variable to solve for*, not
a value. A binding with the same name is simply not consulted.

The refusals of inequality `solve`, collected:

```text
> solve(sin(x)>0,x)recusado: operacao nao suportada pelo motor <non_polynomial_inequality>

> solve(exp(x)>1,x)recusado: operacao nao suportada pelo motor <non_polynomial_inequality>

> solve(log(x)>0,x)recusado: operacao nao suportada pelo motor <non_polynomial_inequality>

> solve(sqrt(x)>1,x)recusado: operacao nao suportada pelo motor <non_polynomial_inequality>

> solve(x*y>0,x)recusado: operacao nao suportada pelo motor <sample_sign_not_decidable>

> solve(x*y>0,[x,y])recusado: operacao nao suportada pelo motor <solve_needs_single_variable>

> solve(x>0,y)recusado: operacao nao suportada pelo motor <variable_not_in_relation>

> solve(x^2-4>0)erro[aridade] coluna 6: wrong number of arguments for this command

> solve(x^2-4>0, x, 1)recusado: entrada invalida para esta operacao <solve_arity>

> solve(x^2-4>,x)erro[sintaxe] coluna 13: unexpected token
```

The method needs polynomial criticals, so transcendental
inequalities — `sin`, `exp`, `log`, `sqrt` — are refused with
`<non_polynomial_inequality>`. Note that `sqrt` is refused here
even though `sqrt(x)>1` is a polynomial inequality in disguise
(`x>1`): the engine works on the expression as written, not on a
squared rearrangement. The variable must be single and present:
a list `[x,y]` is `<solve_needs_single_variable>`, and a variable
absent from the relation is `<variable_not_in_relation>`. A
single-variable product such as `solve(x*y>0,x)` is a different
refusal, `<sample_sign_not_decidable>`: with one variable named,
the sign of the other factor cannot be decided by sampling.
Arity
is strict in both spellings — a missing argument is
`erro[aridade]`, an extra argument is `<solve_arity>`.

## 14.7 `analyze_rational(f, x)`

### 14.7.1 The format of an answer

`analyze_rational(f, x)` takes a rational function and returns a
`list` of entries, one per feature, in the order: holes, poles
(left to right), then the asymptote entry. Each entry is itself a
`list` with a tag word first:

```text
> analyze_rational((x^2-1)/(x^2-x-2),x)[exato] list(list(hole,list(-1,2/3)),list(pole,2,1,+infinity,-infinity),list(horizontal_asymptote,1))
```

Read the entries:

- **`list(hole, list(a, v))`** — a removable singularity at
  `x = a`, where the *limit* (the value after cancelling the
  common factor) is `v`. Here `(x^2-1)/(x^2-x-2)` is
  `(x-1)/(x-2)` once `x+1` is cancelled, so the hole at `-1` has
  value `(-1-1)/(-1-2) = 2/3`.
- **`list(pole, a, order, right, left)`** — a pole at `x = a` of
  the given order, with the one-sided limits. The order of the
  two limit entries is **right limit first, then left limit**:
  `1/x` prints `list(pole,0,1,+infinity,-infinity)` because the
  right-hand limit is `+infinity` and the left-hand limit is
  `-infinity`, and `1/(x^2-1)` at `-1` prints
  `list(pole,-1,1,-infinity,+infinity)` because the right-hand
  limit there is `-infinity`. Getting the order right matters:
  it is not "positive then negative".
- **`list(horizontal_asymptote, y)`** — the horizontal asymptote,
  or **`list(no_horizontal_asymptote)`** when the degrees force
  none.

```text
> analyze_rational(1/x,x)[exato] list(list(pole,0,1,+infinity,-infinity),list(horizontal_asymptote,0))

> analyze_rational(1/(x^2-1),x)[exato] list(list(pole,-1,1,-infinity,+infinity),list(pole,1,1,+infinity,-infinity),list(horizontal_asymptote,0))

> analyze_rational(1/(x-1)^2,x)[exato] list(list(pole,1,2,+infinity,+infinity),list(horizontal_asymptote,0))
```

An even-order pole has the same sign on both sides —
`+infinity,+infinity` or `-infinity,-infinity`. The order-`2`
pole of `1/(x-1)^2` above is the first case; `(x^2-1)/x^2`
reduces to `1 - 1/x^2`, whose order-`2` pole at `0` is the
second:

```text
> analyze_rational((x^2-1)/x^2,x)[exato] list(list(pole,0,2,-infinity,-infinity),list(horizontal_asymptote,1))
```

A pole of order `1` has opposite signs, and the tuple tells you
which side is which. One entry per feature is the rule — also
when the numerator and denominator share a factor whose
denominator multiplicity exceeds the numerator's: after
partial cancellation the surviving denominator factor is a
pole, not a hole:

```text
> analyze_rational((x^2-1)/(x-1)^2,x)[exato] list(list(pole,1,1,+infinity,-infinity),list(horizontal_asymptote,1))

> analyze_rational((x-1)/(x-1)^2,x)[exato] list(list(pole,1,1,+infinity,-infinity),list(horizontal_asymptote,0))
```

### 14.7.2 Holes, slant asymptotes, and crossings

When the numerator and denominator share a factor, the
singularity is a hole, and the answer gives its limit value:

```text
> analyze_rational((x-1)/(x-1),x)[exato] list(list(hole,list(1,1)),list(horizontal_asymptote,1))

> analyze_rational((x^2-1)/(x-1),x)[exato] list(list(hole,list(1,2)),list(no_horizontal_asymptote))

> analyze_rational((x^2)/(x),x)[exato] list(list(hole,list(0,0)),list(no_horizontal_asymptote))

> analyze_rational((x^2-4)/(x-2),x)[exato] list(list(hole,list(2,4)),list(no_horizontal_asymptote))
```

`(x^2-1)/(x-1)` is `x+1` with a hole at `1` of value `2`; the
reduced function is a polynomial, so there is no horizontal
asymptote. A hole is a point where the *formula* fails but the
*function* has a limit — the distinction `classify_continuity_at`
names `removable` (§14.7.4).

When the numerator's degree exceeds the denominator's by exactly
one, the answer has a **`slant_asymptote`** instead of a
horizontal one. With a linear denominator it is printed in
unexpanded constructor form:

```text
> analyze_rational((x^2+1)/(x-1),x)[exato] list(list(pole,1,1,+infinity,-infinity),list(slant_asymptote,add(1,x)))

> analyze_rational((x^2+2*x+1)/(x-1),x)[exato] list(list(pole,1,1,+infinity,-infinity),list(slant_asymptote,add(3,x)))

> analyze_rational((x^2+1)/(2*x),x)[exato] list(list(pole,0,1,+infinity,-infinity),list(slant_asymptote,mul(1/2,x)))

> analyze_rational((x^3-3*x^2+2*x)/(x^2+1),x)[exato] list(list(slant_asymptote,-3 + x),list(crosses_asymptote,list(-3)))
```

`add(1,x)` is `x+1`, `add(3,x)` is `x+3`, `mul(1/2,x)` is `x/2`.
The linear-denominator examples do not print the slant line in
infix form; the constructor leaks through, and it is worth
recognising. A quadratic denominator, however, gives infix form:
the last example's slant asymptote is `-3 + x` (which is also
where the graph meets it, hence `crosses_asymptote`). The
printing depends on the denominator's shape, not on a uniform
"constructor only" rule. When the degree difference is two or
more, no slant entry appears:

```text
> analyze_rational((x^3)/(x-1),x)[exato] list(list(pole,1,1,+infinity,-infinity),list(no_horizontal_asymptote))
```

A **`crosses_asymptote`** entry lists the `x`-values where the
graph meets its horizontal asymptote:

```text
> analyze_rational((2*x^2+x)/(x^2+1),x)[exato] list(list(horizontal_asymptote,2),list(crosses_asymptote,list(2)))

> analyze_rational(x^3/(x^2-1),x)[exato] list(list(pole,-1,1,+infinity,-infinity),list(pole,1,1,+infinity,-infinity),list(slant_asymptote,x),list(crosses_asymptote,list(0)))
```

`(2*x^2+x)/(x^2+1) = 2` exactly when `x = 2`; `x^3/(x^2-1) = x`
exactly when `x = 0`. When the equation has no solution, the
entry is absent — `(x^2+1)/(x^2-1)` has horizontal asymptote `1`
and no `crosses_asymptote`, because `x^2+1 = x^2-1` has no
solution:

```text
> analyze_rational((x^2+1)/(x^2-1),x)[exato] list(list(pole,-1,1,-infinity,+infinity),list(pole,1,1,+infinity,-infinity),list(horizontal_asymptote,1))
```

The remaining shapes are the quiet ones — no poles, no holes,
just the asymptote:

```text
> analyze_rational(x/(x^2+1),x)[exato] list(list(horizontal_asymptote,0))

> analyze_rational(3,x)[exato] list(list(horizontal_asymptote,3))

> analyze_rational(x^2+1,x)[exato] list(list(no_horizontal_asymptote))

> analyze_rational(x, x)[exato] list(list(no_horizontal_asymptote))
```

A constant function has its own horizontal asymptote; a
polynomial has none. `analyze_rational(x, x)` still answers —
`x` is a rational function — and says so in the only way it
can.

> **Known engine bug (not fixed in this chapter).** When the
> numerator and denominator share a factor whose denominator
> multiplicity exceeds the numerator's, `analyze_rational`
> drops the resulting pole from its output. `(x^2-1)/(x-1)^2`
> reduces to `(x+1)/(x-1)`, a pole of order `1` at `x=1`, yet:
>
> ```text
> > analyze_rational((x^2-1)/(x-1)^2,x)[exato] list(list(horizontal_asymptote,1))
> > classify_continuity_at((x^2-1)/(x-1)^2,x,1)[exato] infinite
> > analyze_rational((x-1)/(x-1)^2,x)[exato] list(list(horizontal_asymptote,0))
> ```
>
> Only the horizontal asymptote is reported; the pole (and any
> hole) is missing, although `classify_continuity_at` correctly
> reports `infinite` at `x=1`. Equal multiplicities give a hole
> as expected (§14.7.2 above), and `1/(x-1)^2` gives its pole —
> the drop happens only after partial cancellation. Recorded as
> EB-13-14-1 in `docs/book/audits/engine-bugs-13-14.md`; the
> transcript above is verbatim from the binary, and the engine
> was not changed. Do not read a missing pole entry as "no pole"
> for this shape.

### 14.7.3 Refusals and the precedence trap

```text
> analyze_rational(sin(x)/x,x)recusado: entrada invalida para esta operacao <not_a_rational_ratio>

> analyze_rational(exp(x)/x,x)recusado: entrada invalida para esta operacao <not_a_rational_ratio>

> analyze_rational(x, y)recusado: entrada invalida para esta operacao <not_a_rational_ratio>

> analyze_rational(1/x)recusado: entrada invalida para esta operacao <analyze_rational_arity>

> analyze_rational(1/x, x, 1)recusado: entrada invalida para esta operacao <analyze_rational_arity>
```

The input must be a ratio of polynomials in the named variable,
with exactly two arguments. `analyze_rational(x, y)` fails
because the second argument does not occur in the first in the
required way — the command wants the variable of the function,
not any symbol.

One parsing trap, because it changes the mathematics: `*` and
`/` are left-associative, so `1/(x-1)*(x-2)` is
`(1/(x-1))*(x-2)`, not `1/((x-1)*(x-2))`:

```text
> analyze_rational(1/(x-1)*(x-2),x)[exato] list(list(pole,1,1,-infinity,+infinity),list(horizontal_asymptote,1))
```

Only the pole at `1` appears, with horizontal asymptote `1`
(from the factor `x-2` over `x-1`). If you wanted two poles,
write the parentheses.

### 14.7.4 From holes and poles to continuity

`classify_continuity_at(f, x, a)` names what a hole or pole
*means* at a point, and it agrees with `analyze_rational`:

```text
> classify_continuity_at((x^2-1)/(x^2-x-2),x,-1)[exato] removable

> classify_continuity_at((x^2-1)/(x^2-x-2),x,2)[exato] infinite

> classify_continuity_at(x^2,x,1)[exato] continuous
```

`removable` is the hole, `infinite` is the pole, `continuous` is
an ordinary point. The two commands answer different questions —
`analyze_rational` surveys the whole function, `classify`
inspects one point — but the vocabulary is shared, and a hole
found by the first is a `removable` for the second.

## 14.8 `recurrence([c..], [a0..])`

### 14.8.1 The signature and the characteristic equation

`:help` gives the signature as

```text
recurrence([c..],[a0..][,[c,s]])
```

The first list holds the recurrence coefficients, the second the
initial values, and the optional third list a forcing term. For
coefficients `[c1, c2, ...]`, the recurrence is

$$a_n = c_1 a_{n-1} + c_2 a_{n-2} + \cdots$$

and the closed form is built from the roots of the characteristic
equation $r^k = c_1 r^{k-1} + \cdots + c_k$, with the initial
values `[a0, a1, ...]` fixing the constants. The answer is a
closed form in the free symbol `n`. First order is the template:

```text
> recurrence([3],[2])[exato] 2 * 3^n

> recurrence([1],[5])[exato] 5

> recurrence([0],[3])[exato] 3 * 0^n

> recurrence([2],[0])[exato] 0
```

`a_n = 3 a_{n-1}` with `a_0 = 2` is `2 * 3^n`; `a_n = a_{n-1}`
with `a_0 = 5` is the constant `5`. The engine prints the form
mechanically — `3 * 0^n` rather than `0` for the degenerate
`a_n = 0 * a_{n-1}` — which is a reminder that the output is a
formula, not a simplification.

Second order with distinct rational roots is the textbook case:

```text
> recurrence([1,6],[1,8])[exato] -(-2)^n + 2 * 3^n

> recurrence([2,-1],[0,1])[exato] n

> recurrence([2,-1],[1,2])[exato] 1 + n

> recurrence([2,-1],[3,5])[exato] 3 + 2 * n
```

The characteristic equation for `[1,6]` is $r^2 = r + 6$, with
roots $3$ and $-2$; the initial values $a_0 = 1$, $a_1 = 8$
give coefficients $-1$ and $2$, and indeed $-(-2)^0 + 2\cdot
3^0 = 1$ and $-(-2)^1 + 2\cdot 3^1 = 8$. For `[2,-1]` the
characteristic equation is $r^2 = 2r - 1$, i.e. $(r-1)^2 = 0$ —
a *double* root at $1$ — and the closed form carries the
characteristic $n \cdot 1^n$ term: `n`, `1 + n`, `3 + 2*n`
for the initial pairs `[0,1]`, `[1,2]`, `[3,5]`. A repeated
root is not a refusal; it is the `n` factor.

Irrational roots print in exact radical form, with the
discriminant factored out of the coefficients:

```text
> recurrence([1,1],[0,1])[exato] 5^(-1/2) * (1/2 + 1/2 * 5^(1/2))^n - 1/5 * 5^(1/2) * (1/2 - 1/2 * 5^(1/2))^n

> recurrence([1,1],[1,1])[exato] (1/2 + 1/10 * 5^(1/2)) * (1/2 + 1/2 * 5^(1/2))^n + (1/2 - 1/10 * 5^(1/2)) * (1/2 - 1/2 * 5^(1/2))^n

> recurrence([2,1],[0,1])[exato] 8^(-1/2) * (1 + 1/2 * 8^(1/2))^n - 1/8 * 8^(1/2) * (1 - 1/2 * 8^(1/2))^n
```

The first is the Fibonacci sequence ($a_0 = 0$, $a_1 = 1$) in
Binet form, with the roots written as $1/2 \pm 1/2\sqrt5$ rather
than $\varphi$ and $\psi$ — the engine has no golden-ratio
symbol, so the radicals are explicit. Complex roots print as a
trigonometric form in `n`:

```text
> recurrence([1,-1],[1,1])[exato] cos(1/3 * pi * n) + 3^(-1/2) * sin(1/3 * pi * n)

> recurrence([0,-1],[1,1])[exato] cos(1/2 * pi * n) + sin(1/2 * pi * n)

> recurrence([0,1],[1,2])[exato] -1/2 * (-1)^n + 3/2
```

For `[1,-1]` the characteristic equation is $r^2 = r - 1$, with
roots of modulus $1$ at angles $\pm\pi/3$ — hence the period-$6$
trigonometric form. For `[0,1]` the roots are $\pm1$, and the
answer is the alternating combination $-1/2\cdot(-1)^n + 3/2$,
which gives $1, 2, 1, 2, \dots$ as required. The engine chooses
the representation by the roots: rational roots as powers,
irrational roots as radical powers, complex roots of modulus
$1$ as `cos`/`sin` in `n`.

Complex roots of modulus *not* $1$ use an `arccos` form instead
of a rational multiple of $\pi$:

```text
> recurrence([1,-2],[0,1])[exato] 2/7 * 7^(1/2) * (2^(1/2))^n * sin(n * arccos(2^(-3/2)))

> recurrence([2,-2],[0,1])[exato] (2^(1/2))^n * sin(n * arccos(2^(-1/2)))
```

For `[1,-2]` the characteristic roots are
$(1 \pm \sqrt{-7})/2$, of modulus $\sqrt{2}$ and real part
$1/2$, so $\cos\theta = (1/2)/\sqrt{2} = 2^{-3/2}$; for
`[2,-2]` the roots have modulus $\sqrt{2}$ and real part $1$,
so $\cos\theta = 2^{-1/2}$. The `arccos` argument is the
normalised real part, and the `(2^(1/2))^n` factor carries the
modulus. The `cos`/`sin`-in-$n$ form above is the modulus-$1$
case only.

### 14.8.2 The forcing term

The optional third list `[c, s]` adds a forcing term $c \cdot
s^n$ to the recurrence: $a_n = c_1 a_{n-1} + \cdots + c\, s^n$.
First-order forcing works:

```text
> recurrence([2],[0],[1,1])[exato] 2^n - 1

> recurrence([2],[0],[2,1])[exato] 2 * 2^n - 2

> recurrence([1],[0],[1,2])[exato] -2 + 2 * 2^n
```

`recurrence([2],[0],[1,1])` is $a_n = 2a_{n-1} + 1$ with
$a_0 = 0$, whose solution is $2^n - 1$ — the Tower of Hanoi
count. `recurrence([1],[0],[1,2])` is $a_n = a_{n-1} + 2^n$
with $a_0 = 0$, whose solution is $-2 + 2\cdot 2^n$.

Forcing fails in the resonant and higher cases probed here:

```text
> recurrence([2],[0],[1,2])recusado: entrada invalida para esta operacao <linear_system_undetermined>

> recurrence([1],[1],[1,1])recusado: entrada invalida para esta operacao <linear_system_undetermined>

> recurrence([1,1],[0,1],[1,1])recusado: entrada invalida para esta operacao <characteristic_roots_incomplete>
```

`recurrence([2],[0],[1,2])` forces with $s = 2$, which *is* the
characteristic root of $[2]$ — resonance — and the engine
refuses with `<linear_system_undetermined>` rather than
supplying the $n\cdot 2^n$ particular solution. Second-order
forcing is not refused in general: it works for rational-root
cases such as `[1,6]` and is refused for the irrational-root
`[1,1]` case:

```text
> recurrence([1,6],[1,8],[1,1])[exato] -14/15 * (-2)^n + 21/10 * 3^n - 1/6

> recurrence([1,6],[1,8],[1,2])[exato] -4/5 * (-2)^n + 14/5 * 3^n - 2^n

> recurrence([1,1],[0,1],[1,1])recusado: entrada invalida para esta operacao <characteristic_roots_incomplete>
```

So the forcing boundary is the characteristic roots (rational
vs irrational), not the order: `[1,6]` with a forcing term
solves, `[1,1]` with the same forcing term is refused even
though its unforced closed form works (§14.8.1).

### 14.8.3 Refusals

```text
> recurrence([1,6])recusado: entrada invalida para esta operacao <recurrence_arity>

> recurrence([1,6],[1])recusado: entrada invalida para esta operacao <initial_count_mismatch>

> recurrence([1,6],[1,8,9])recusado: entrada invalida para esta operacao <initial_count_mismatch>

> recurrence([1,6],[1,8],[1])recusado: entrada invalida para esta operacao <recurrence_forcing_requires_pair>

> recurrence([1,6],[1,8],[1,2,3])recusado: entrada invalida para esta operacao <recurrence_forcing_requires_pair>

> recurrence(x,[1,8])recusado: entrada invalida para esta operacao <recurrence_requires_coeff_list>

> recurrence([1,6],x)recusado: entrada invalida para esta operacao <recurrence_requires_initial_list>

> recurrence([1,6],[a,b])recusado: entrada invalida para esta operacao <non_rational_initial_value>

> recurrence([2],[1/2])recusado: entrada invalida para esta operacao <non_rational_initial_value>

> recurrence([1,1,1],[0,0,1])recusado: entrada invalida para esta operacao <characteristic_roots_incomplete>

> recurrence([1/2],[4])recusado: entrada invalida para esta operacao <characteristic_roots_incomplete>

> recurrence([0,0],[1,2])recusado: entrada invalida para esta operacao <linear_system_undetermined>
```

The length of the initial list must match the length of the
coefficient list (`<initial_count_mismatch>`); both must be
lists; the forcing list must be a pair. Initials and first
coefficients are not integer-only, but the spelling matters:

```text
> recurrence([2],[0.5])[exato] 1/2 * 2^n

> recurrence([1,6],[0.5,8])[exato] -13/10 * (-2)^n + 9/5 * 3^n

> recurrence([2],[1/2])recusado: entrada invalida para esta operacao <non_rational_initial_value>

> recurrence([1/2,1],[0,1])[exato] 4/17 * (17/4)^(1/2) * (1/4 + 1/2 * (17/4)^(1/2))^n - 4/17 * (17/4)^(1/2) * (1/4 - 1/2 * (17/4)^(1/2))^n

> recurrence([1/2],[4])recusado: entrada invalida para esta operacao <characteristic_roots_incomplete>
```

Decimal initial values (`0.5`) are accepted — they are
rationals in decimal spelling — while fraction-syntax
initials (`1/2`, `3/2`) are refused as
`<non_rational_initial_value>`, as is a symbolic initial. A
fractional first coefficient works in second order
(`[1/2,1]` solves), but a first-order fractional coefficient
(`[1/2]`) is refused as `<characteristic_roots_incomplete>`.
Order three (`[1,1,1]`) is refused on the same tag. The
engine's slice is therefore first- and second-order, with the
initial/coefficient restrictions above — not "integer
coefficients and integer initials". The all-zero coefficient
list `[0,0]` has no characteristic root to work with, hence
`<linear_system_undetermined>`.

Checking a closed form is by hand, at the initial values. For
`recurrence([1,6],[1,8])` the answer $-(-2)^n + 2\cdot 3^n$
gives $1$ at $n=0$ and $8$ at $n=1$; for
`recurrence([0,1],[1,2])` the answer $-1/2\cdot(-1)^n + 3/2$
gives $1$ at $n=0$ and $2$ at $n=1$. The symbol `n` stays free
in the output — `recurrence` does not substitute a value for
it, and binding `n` afterwards does not re-evaluate the stored
result. The closed form is a formula to evaluate, and the
initial values are the check.

## 14.9 `condicoes:` blocks, and `verbose`

### 14.9.1 Three provenances

A `condicoes:` block is a second, indented part of the answer.
In this chapter it comes from exactly three places:

1. **Inequality `solve` always.** The block names the method
   (§14.6.1):

   ```text
   > solve(x^2-4<0,x)[exato] <complete> list(and((x > -2),(x < 2)))
   condicoes:
   metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver
   ```

2. **`intg` side conditions.** The block states what the
   antiderivative needs (§14.5.2):

   ```text
   > intg(1/x,x)[exato] <closed> log(abs(x)) + C
   condicoes:
   nonzero(x)

   > intg(1/(x^2-1),x)[exato] <closed> 1/2 * log(abs(-1 + x)) - 1/2 * log(abs(1 + x)) + C
   condicoes:
   x != 1, x != -1
   ```

3. **Verbose linear normalisation.** With `verbose on`, a bare
   linear relation prints the rule that normalised it, and the
   fact that the condition was discharged by an internal proof:

   ```text
   > verbose onverbose ligado: trilhas de prova visiveis em avaliacoes

   > 2*k+1 > 0[exato] k > -1/2
   condicoes:
   regra:normalize_linear; divide pelo lider positivo preserva o sentido; condicao discharged por prova interna (traço consultavel via trace)

   > -k > 2[exato] k < -2
   condicoes:
   regra:normalize_linear; divide pelo lider negativo e INVERTE o sentido; condicao discharged por prova interna (traço consultavel via trace)

   > verbose offverbose desligado: saida limpa (padrao)

   > 2*k+1 > 0[exato] k > -1/2
   ```

   The two rules are the two sign cases of §14.1.1, named in
   Portuguese: dividing by a positive leader *preserves* the
   sense; dividing by a negative leader *INVERTE* (inverts) it —
   the word is capitalised in the output, and it is the only
   capitalised Portuguese word in this chapter's captures. `trace`
   is named as the way to consult the proof trail, but `trace`
   itself answers only `[exato] trace` in the probes; the trail
   lives in the `condicoes:` line, not behind a command.

`verbose` does not add `condicoes:` to everything. `diff`,
`intg(exp(x), x)`, `simplify`, `eq`, `solve` of an equation,
`analyze_rational`, and `recurrence` print identically with
`verbose on` and `verbose off` in the probes. The `condicoes:`
block for inequality `solve` and for `intg` appears with
`verbose off` too — it is part of the answer, not a verbosity
setting. Verbose only *adds* the linear-normalisation rule
trail.

### 14.9.2 The other `intg` conditions: formal, principal value, divergent

Beyond the `nonzero(x)` family, `intg` prints `condicoes:` for
answers that are conditional in a stronger sense:

```text
> intg(log(u),u,0,x)[estado-desconhecido] <formal_substitution> log(x) * x - x
condicoes:
dominio_real_nao_provedo (substituicao formal; o integrando pode nao ser real na faixa)
```

The status is `[estado-desconhecido]` (unknown state) and the
tag `<formal_substitution>`: the engine substituted the
antiderivative formally, and the condition says the integrand
may not be real on the interval. This is not a proof that the
substitution is wrong — it is a flag that the domain was not
verified. Contrast the principal-value case:

```text
> intg(1/x,x,-1,1)[estado-desconhecido] <principal-value-only> 0

> intg(1/x,x,0,1)ausente: o motor nao produziu resultado matematico <divergent>
```

`intg(1/x, x, -1, 1)` is `0` *only* as a principal value, and
the tag says so; `intg(1/x, x, 0, 1)` is `ausente` (absent) as
`<divergent>` — the engine reports that there is no finite
mathematical result to print. The three channels —
`recusado` (the request is refused), `ausente` (no result
exists), and `[estado-desconhecido]` with a `condicoes:` flag
(a formal result, conditionally valid) — are kept apart
throughout this book, and `condicoes:` is the marker of the
third.

## 14.10 A worked session, and a quick reference

### 14.10.1 One session, all of the chapter

```text
> 2*k+1 > 0[exato] k > -1/2

> eq((x+y)^2,x^2+2*x*y+y^2)[exato] <decidido> verdadeiro

> eq(sqrt(x^2),x)[exato] (x^2)^(1/2)==x

> assume x > 0hipoteses:
  x > 0

> refine(sqrt(x^2))[exato] x

> eq(sqrt(x^2),x)[exato] (x^2)^(1/2)==x

> intg(1/x,x)[exato] <closed> log(x) + C
condicoes:
nonzero(x)

> solve(x^2-1>0,x)[exato] <complete> list((x < -1),(x > 1))
condicoes:
metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver

> solve([x^2-4==0, x>0],x)[exato] <complete> x=2

> analyze_rational((x^2-1)/(x^2-x-2),x)[exato] list(list(hole,list(-1,2/3)),list(pole,2,1,+infinity,-infinity),list(horizontal_asymptote,1))

> recurrence([1,6],[1,8])[exato] -(-2)^n + 2 * 3^n

> assume clearhipoteses limpas
hipoteses: nenhuma declarada

> refine(sqrt(x^2))[exato] (x^2)^(1/2)
```

Read the session as the chapter in miniature. The bare relation
normalises; `eq` decides the polynomial identity and declines
the square-root one; `assume x > 0` makes `refine` commit where
`eq` still declines; `intg` drops the `abs`; `solve` answers
inequalities with a method block and filters an equation with
an inequality; `analyze_rational` and `recurrence` survey a
function and a sequence; `assume clear` restores the
sign-neutral world, and `refine` goes back to refusing the
square root. Nothing in the session contradicts anything
else — the commands simply consult different parts of the
state.

### 14.10.2 Pitfalls, collected

- **`!=` is not typable.** `x != 0` is a syntax error at
  column 4. `!=` lives only in `assume` (and in `condicoes:`
  output). "Not equal" as a question is `==` with
  `<decidido> falso`.
- **`and`/`or`/`not` are not input.** `&&`, `and(...)`, `or(...)`,
  `not(...)` all fail. Read `and(...)` in `solve` output as
  "one bounded interval"; read separate list entries as the
  disjunction. There is no `or(...)` constructor in the
  captures.
- **Bare relations normalise, they do not prove.** `x+1 > x`
  and `x < x` come back as typed. Use `solve` for the solution
  set and `eq` for identities; neither is a bare relation.
- **`eq`'s silence is not false.** A bare `l==r` from `eq`
  means undecided. Every `falso` in the probes had a nonzero
  *real* constant difference after folding; a complex-constant
  difference (distinct Gaussian rationals) is undecided, not
  disproved.
- **`assume` is not a general switch.** `refine` uses `> 0`
  only, for exact inner shapes (but rewrites such subterms
  inside larger expressions); `intg` uses sign and `a > 0`
  (and partly `a < 0`); `diff`,
  `eq`, `simplify`, `solve`, and `lim` ignore it. `!=` with a
  nonzero right-hand side poisons some commands. `assume
  clear` is the reset; `:clear` does not touch hypotheses, and
  `:vars` does not list them.
- **`solve` of inequalities is polynomial only.** `sin`, `exp`,
  `log`, and `sqrt` are `<non_polynomial_inequality>`. A
  rational expression is *not* refused — its poles are
  critical points. A list of two or more inequalities alone
  is `<inequality_system_unsupported>`; a single inequality,
  or an equation plus any number of inequalities, works.
  Equation filtering needs linear/quadratic equations with
  real roots.
- **Pole tuples are right limit first.** `list(pole,a,order,
  +infinity,-infinity)` means the right-hand limit is
  `+infinity`. An even-order pole has the same sign on both
  sides. The `hole` entry gives the cancelled limit
  value, not the original expression's value. One known
  engine bug drops a pole when a shared factor's denominator
  multiplicity exceeds the numerator's (§14.7.2).
- **`recurrence` is first- and second-order here.** Order
  three is refused; a first-order fractional coefficient is
  refused but a fractional first coefficient works in second
  order, and decimal (not fraction-syntax) initials are
  accepted. Second-order forcing works for rational roots
  and is refused for irrational roots. The closed form is in
  the free symbol `n`; check it at the initial values by hand.

### Quick reference

| Want | Type | Answer shape |
|---|---|---|
| Decide a numeric relation | `1 < 2` | `[exato] <decidido> verdadeiro` |
| Normalise a linear relation | `2*k+1 > 0` | `[exato] k > -1/2` |
| Decide an identity | `eq((x+y)^2, x^2+2*x*y+y^2)` | `[exato] <decidido> verdadeiro` |
| Decide an identity (bare) | `x^2+2*x+1 == (x+1)^2` | `[exato] <decidido> verdadeiro` |
| Record a hypothesis | `assume x > 0` | `hipoteses: x > 0` |
| List hypotheses | `assume` | `hipoteses:` list |
| List bindings only | `:vars` | `bindings de sessao:` list |
| Clear hypotheses | `assume clear` | `hipoteses limpas` |
| Rewrite using `> 0` | `refine(abs(x))` | `[exato] x` (under `x > 0`) |
| Solve an inequality | `solve(x^2-1>0, x)` | `<complete> list(...)` + `condicoes:` |
| Filter roots | `solve([x^2-4==0, x>0], x)` | `<complete> x=2` |
| Survey a rational function | `analyze_rational((x^2-1)/(x^2-x-2), x)` | `list(hole/pole/asymptote ...)` |
| Solve a recurrence | `recurrence([1,6], [1,8])` | `-(-2)^n + 2 * 3^n` |
| See proof trails | `verbose on` | `condicoes:` rule trail for linear relations |

### Summary

- The six relation operators decide numeric relations
  (`<decidido> verdadeiro` / `falso`), normalise linear
  relations by moving the variable to the left and flipping
  the sense on a negative divisor, and return non-affine
  relations essentially as typed. `!=` is the exception: it
  cannot be typed as a bare relation at all.
- `eq(l, r)` decides identities — `verdadeiro`, `falso`, or a
  bare undecided relation — through polynomial normalisation
  and the calculus commands. `falso` in the probes always had
  a nonzero *real* constant difference; `log(exp(x))`, `sqrt(x^2)`,
  and the double-angle formula are undecided. `eq` of two
  relations decides only identical ones.
- `and`, `or`, and `not` are output vocabulary, not input:
  `&&` and `and(...)` fail. `and(...)` in a `solve` answer
  means one bounded interval; separate list entries are the
  disjunction; `or` and `not` constructors do not appear.
- `assume` records `>`, `<`, and `!=` relations between a
  name and a number or name, lists them on every call, and
  survives `:clear`. `:vars` lists bindings only. Only
  `refine` (strict `> 0`, exact inner shapes, rewritten
  inside larger expressions) and `intg` (sign of the
  variable, `a > 0` — and partly `a < 0` — for quadratics)
  consult hypotheses;
  `diff`, `eq`, `simplify`, `solve`, and `lim` ignore them.
  `!=` with a nonzero right-hand side poisons some commands.
- `solve` of an inequality returns `<complete>` plus a list
  of interval relations, always with a `condicoes:` block
  naming exact sampling between criticals. It works for
  polynomials and rationals (poles are critical points),
  refuses transcendental inequalities, and filters equations
  when a list mixes `==` with one or more inequalities
  (linear/quadratic equations with real roots only).
- `analyze_rational(f, x)` returns holes (with cancelled
  limit values), poles (order, then right limit, then left
  limit), horizontal and slant asymptotes, and
  `crosses_asymptote` points — except for the known engine
  bug that drops a pole after partial cancellation (§14.7.2).
  `recurrence([c..], [a0..])` returns a closed form in `n`
  from the characteristic roots — powers for rational roots,
  radical powers for irrational roots, `cos`/`sin` in `n` for
  complex roots of modulus $1$, and an `arccos` form for
  complex roots of modulus $\ne 1$ — and refuses order
  three, first-order fractional coefficients, and resonant
  forcing.
- `condicoes:` is part of the answer in three cases:
  inequality `solve` (always), `intg` (side conditions), and
  verbose linear normalisation (the proof rule). It is a flag
  or a method statement, never an error.

With relations, hypotheses, and interval answers in hand, the
logic of the REPL is complete as far as it goes: a small set
of operators, three commands that decide, normalise, or solve
them, and a disciplined refusal to say more than the engine
has verified.
