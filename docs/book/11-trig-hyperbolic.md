# Chapter 11 — Trigonometric and Hyperbolic Functions

> *The symmath REPL (`smu_adapter`) — REPL syntax only. Every example in this
> chapter was captured by running the existing binary
> (`printf '...' | timeout 10 ./build/ui/smu_adapter`); nothing was built
> and no C++ API is used anywhere in this chapter.*

---

This chapter is about two families that look alike and behave
differently. The circular functions — `sin`, `cos`, `tan`, and the
reciprocals `sec`, `csc` and `cot` — are periodic, bounded, and built on
`pi`. The hyperbolic functions — `sinh`, `cosh`, `tanh`, and the
reciprocals `coth`, `sech`, `csch` — are unbounded, exponential in
spirit, and built on `e` without ever spelling `e` in a closed form
here. Both families have inverses: `arcsin`, `arccos`, `arctan` and
`arcsinh`, `arccosh`, `arctanh`. The chapter follows the same arc
for both: what the names are, what values they take exactly, what
they leave inert, what their derivatives and integrals are, and
where the engine refuses.

The reader should not assume that the REPL behaves like a
calculator textbook. A textbook table gives `sin(pi/6) = 1/2`,
`cos(pi/6) = sqrt(3)/2`, `tan(pi/6) = 1/sqrt(3)`, `sin(pi/4) =
sqrt(2)/2`, and so on, symmetrically, for every multiple of `pi/12`.
This REPL does not. It evaluates a small, irregular set of angles
exactly — including the `sin`/`cos` values at the `pi/12` multiples,
in radical form such as `(6^(1/2) - 2^(1/2)) * 1/4` — and leaves
the rest of the table inert, to be recovered through `numv` if a
decimal is wanted:

```text
> sin(pi/6)[exato] 1/2

> cos(pi/6)[exato] cos(pi * 1/6)

> sin(pi/4)[exato] sin(pi * 1/4)

> cos(pi/4)[exato] cos(pi * 1/4)

> tan(pi/4)[exato] 1

> sin(pi/3)[exato] sin(pi * 1/3)

> cos(pi/3)[exato] 1/2

> tan(pi/3)[exato] tan(pi * 1/3)
```

Read the first line as a value and the second as a refusal to
value, politely printed back. Both are marked `[exato]`: the tag
says the answer is exact (as opposed to `[aproximado]`, the tag of
`numv`), not that it is a number. `cos(pi/6)` is an exact
expression — it has not been approximated — but it is not `1/2`
either. The distinction between *evaluated*, *inert*, *unfolded*,
and *refused* is therefore the real subject of this chapter, and
it is introduced first, before any table.

Angles are in radians, implicitly and always. There is no degree
unit, no `deg` mode, and no `sin(30)` meaning 30 degrees: `sin(30)`
is the sine of the radian number `30`, left inert:

```text
> sin(30)[exato] sin(30)

> cos(60)[exato] cos(60)
```

The constant `pi` is a symbol. It is not replaced by a decimal
unless `numv` is asked, and it participates in exact arithmetic
before any function sees it: `sin(6*pi/12)` reduces the argument
to `pi/2` first, and only then evaluates:

```text
> sin(6*pi/12)[exato] 1

> sin(1/2*pi)[exato] 1

> sin(pi*0.5)[exato] 1

> sin(pi*1/2)[exato] 1
```

A decimal argument, by contrast, is converted to an exact rational
and *not* digitised. `sin(0.5)` is `sin(1/2)`, inert; it is not
`0.479426`. And a long decimal is kept as a fraction with a
fifteen-digit denominator:

```text
> sin(0.5)[exato] sin(1/2)

> cos(3.141592653589793)[exato] cos(3141592653589793/1000000000000000)
```

To get a decimal you must ask for one, with `numv`. That is the
contract of the whole chapter: exact mode prints a value when it
has a verified closed form, prints the call back when it does
not, and `numv` prints a decimal (with a `condicoes:` block, in
the cases where a method and an error bound are being reported)
when it can digitise the call. Everything else — poles, out-of
domain arguments, missing names — is handled in §11.12, after the
families themselves.

## 11.1 How to read a trigonometric answer

Every bare line is evaluated, and `eval(...)` gives the same
answer as the bare line. The first question to ask of any output
is which of five outcomes it is:

| Outcome | Looks like | Means |
|---|---|---|
| Evaluated | `sin(pi/2)[exato] 1` | A verified closed form exists for this argument. |
| Inert | `sin(1)[exato] sin(1)` | No closed form is claimed. The call is printed back, argument normalised. |
| Unfolded | `sec(x)[exato] cos(x)^(-1)` | The name is defined as a reciprocal (or a quotient) and the engine prints the definition. |
| Approximate | `numv(sin(1))[aproximado] 0.841471 ± 0.000001` | A decimal, requested explicitly (real values carry no `~`; complex values keep one per component). |
| Refused / unknown | `sen(x)erro[...]` or `...recusado: ...` | The name is not in the catalog, or the operation has no verified route. |

The `:help` output lists the families and, on its `funcoes:` line,
the trig and hyperbolic names that exist. The excerpt below
is abbreviated with `...`, so it is not the whole `:help`
output, but it is worth reading once: it both confirms the
catalog and misleads by omission — it lists `coth`, `sech`
and `csch`, but it does not
list `sec` or `csc`, which work, and it does not mention the
inverse hyperbolic functions, which also work:

```text
> :helpcomandos por familia (catalogo confirmado):
  algebraica: simplify expand factor together apart cancel texp treduce numv
  calculo:    diff(f,x[,n]) intg(f,x[,a,b]) lim(f,x,a) taylor(f,x,x0,n)
  equacoes:   eq(l,r) solve(eq,x) solve([eq1,..],[x,y])
  ...
  avaliacao:  eval(e); linha isolada tambem avalia;
lhs == rhs decide equivalencia
funcoes: sin cos tan exp log gamma abs arcsin arccos arctan ln sinh cosh tanh coth sech csch erf floor sign   |   operador: D(f,x[,n]) derivada formal
```

The banner makes the same point from the other side:

```text
sm-ui 0.1 (rev a358a6d8) | nucleo C99 puro | catalogo confirmado: 174 funcs, 3 consts | digite ':help'
```

"Catalogo confirmado" is the authority: 174 functions, and names
outside the set are errors, not approximations. `cot` is a
definitional alias, exactly like `sec` and `csc` — `cot(x)` unfolds
immediately to `cos(x) * sin(x)^(-1)`:

```text
> cot(x)[exato] cos(x) * sin(x)^(-1)

> cot(pi/2)[exato] 0

> diff(cot(x),x)[exato] -sin(x) * sin(x)^(-1) - cos(x) * sin(x)^(-2) * cos(x)
```

Note that the derivative of `cot` comes out unsimplified — it is
`-csc(x)^2` in factored form, but the engine prints the raw
quotient rule. And `cot(0)` stays inert as `0^(-1)`: the pole at
the origin is preserved, never evaluated to a fabricated value.

The quotient spelling `cos(x)/sin(x)` remains equivalent, and
the engine prints both in its own normalised form:

```text
> 1/tan(pi/4)[exato] 1

> 1/tan(pi/2)[exato] tan(pi * 1/2)^(-1)

> cos(x)/sin(x)[exato] cos(x) * sin(x)^(-1)

> cos(pi/2)/sin(pi/2)[exato] 0
```

Note the last line: `cos(pi/2)/sin(pi/2)` is `0/1`, and it
evaluates to `0` because both factors evaluate. `1/tan(pi/2)`
does not evaluate, because `tan(pi/2)` itself is inert (§11.2).
Writing the cotangent as a quotient of `cos` and `sin` is
therefore not merely a workaround for a missing name; it changes
what can be evaluated. The same lesson recurs for `sec` and
`csc`, which are not independent functions at all in this REPL:
they unfold immediately, on every call, to reciprocals:

```text
> sec(x)[exato] cos(x)^(-1)

> csc(x)[exato] sin(x)^(-1)

> sec(pi/6)[exato] cos(pi/6)^(-1)

> csc(pi/6)[exato] sin(pi/6)^(-1)
```

And the unfoldings survive `eval`:

```text
> eval(sec(x))[exato] cos(x)^(-1)

> eval(csc(x))[exato] sin(x)^(-1)

> eval(coth(x))[exato] cosh(x) * sinh(x)^(-1)

> eval(sech(x))[exato] cosh(x)^(-1)

> eval(csch(x))[exato] sinh(x)^(-1)
```

So the "six" trigonometric functions in this REPL are really
three: `sin`, `cos`, and `tan`, with `sec`, `csc` and `cot` as
shorthand for reciprocals and quotients. The hyperbolic family
(§11.4) has the same shape: `sinh`, `cosh`, `tanh` are primitive,
`coth`, `sech`, `csch` unfold, and all six hyperbolic names are
accepted, as are all six circular names.

One more general habit before the tables. `simplify` and `eval`
are not the same, and the difference shows up exactly on
identities. `eval` normalises but does not prove; `simplify`
and `treduce` do:

```text
> eval(sin(x)^2+cos(x)^2)[exato] sin(x)^2 + cos(x)^2

> simplify(sin(x)^2+cos(x)^2)[exato] 1

> treduce(sin(x)^2+cos(x)^2)[exato] 1
```

And `expand` does not expand trig sums at all — that is the job
of `texp`, introduced in §11.7:

```text
> expand(sin(x+y))[exato] sin(x + y)

> expand(cos(2*x))[exato] cos(2 * x)
```

Keep these three tools separate in mind: `eval` to normalise,
`texp` to expand angle sums and multiples, `treduce` to reduce
squares and prove identities. Sections 11.6 and 11.7 are devoted
to the last two.

## 11.2 The circular functions: `sin`, `cos`, `tan`, `sec`, `csc`

The primitive circular functions take one argument and return
themselves, inert, for a symbolic or generic numeric argument:

```text
> sin(x)[exato] sin(x)

> cos(x)[exato] cos(x)

> tan(x)[exato] tan(x)

> sin(2*x)[exato] sin(2 * x)

> sin(1)[exato] sin(1)

> sin(2)[exato] sin(2)

> cos(1)[exato] cos(1)
```

No angle-doubling, no parity folding, no reduction happens at
this level: `sin(-x)` stays `sin(-x)`, and `simplify` and
`treduce` leave it alone too:

```text
> sin(-x)[exato] sin(-x)

> simplify(sin(-x))[exato] sin(-x)

> treduce(sin(-x))[exato] sin(-x)

> cos(-x)[exato] cos(-x)

> tan(-x)[exato] tan(-x)
```

That the evenness of `cos` and oddness of `sin` are not folded
is a fact to remember when reading derivatives and integrals:
the engine differentiates `sin(-x)` by the chain rule, it does
not first rewrite it as `-sin(x)`. Numerically, parity is of
course respected by `numv`:

```text
> numv(sin(-1))[aproximado] -0.841471 ± 0.000001

> numv(cos(-1))[aproximado] 0.540302 ± 0.000001
```

### 11.2.1 Notable values: a sparse table

The exact evaluation table is small and, crucially, asymmetric.
The values that do evaluate are these:

| Input | Output | Input | Output |
|---|---|---|---|
| `sin(0)` | `0` | `cos(0)` | `1` |
| `tan(0)` | `0` | `sin(pi/6)` | `1/2` |
| `sin(5*pi/6)` | `1/2` | `sin(7*pi/6)` | `-1/2` |
| `sin(11*pi/6)` | `-1/2` | `sin(pi/2)` | `1` |
| `sin(-pi/2)` | `-1` | `sin(3*pi/2)` | `-1` |
| `sin(pi)` | `0` | `sin(2*pi)` | `0` |
| `cos(pi/2)` | `0` | `cos(pi)` | `-1` |
| `cos(2*pi)` | `1` | `cos(3*pi/2)` | `0` |
| `cos(2*pi/3)` | `-1/2` | `cos(pi/3)` | `1/2` |
| `tan(pi/4)` | `1` | `tan(3*pi/4)` | `-1` |
| `tan(pi)` | `0` | `tan(5*pi/4)` | `1` |
| `tan(7*pi/4)` | `-1` | `sin(-pi/6)` | `-1/2` |
| `sin(5*pi/2)` | `1` | `cos(4*pi/3)` | `-1/2` |
| `cos(5*pi/3)` | `1/2` | `sin(pi/12)` | `(6^(1/2) - 2^(1/2)) * 1/4` |
| `cos(pi/12)` | `(6^(1/2) + 2^(1/2)) * 1/4` | `tan(pi/12)` | `2 - 3^(1/2)` |
| `sin(5*pi/12)` | `(6^(1/2) + 2^(1/2)) * 1/4` | `cos(5*pi/12)` | `(6^(1/2) - 2^(1/2)) * 1/4` |
| `tan(5*pi/12)` | `2 + 3^(1/2)` | `sin(7*pi/12)` | `(6^(1/2) + 2^(1/2)) * 1/4` |
| `cos(7*pi/12)` | `(-6^(1/2) + 2^(1/2)) * 1/4` | `sin(11*pi/12)` | `(6^(1/2) - 2^(1/2)) * 1/4` |
| `cos(11*pi/12)` | `1/4 * (-6^(1/2) - 2^(1/2))` | | |

Every entry in that table was captured verbatim. The transcript
that fills it in is:

```text
> sin(0)[exato] 0

> cos(0)[exato] 1

> tan(0)[exato] 0

> sin(pi/6)[exato] 1/2

> sin(5*pi/6)[exato] 1/2

> sin(7*pi/6)[exato] -1/2

> sin(11*pi/6)[exato] -1/2

> sin(pi/2)[exato] 1

> cos(pi/2)[exato] 0

> sin(-pi/2)[exato] -1

> sin(3*pi/2)[exato] -1

> cos(3*pi/2)[exato] 0

> sin(pi)[exato] 0

> cos(pi)[exato] -1

> tan(pi)[exato] 0

> sin(2*pi)[exato] 0

> cos(2*pi)[exato] 1

> cos(2*pi/3)[exato] -1/2

> tan(3*pi/4)[exato] -1

> tan(5*pi/4)[exato] 1

> tan(7*pi/4)[exato] -1

> sin(-pi/6)[exato] -1/2

> sin(5*pi/2)[exato] 1

> cos(4*pi/3)[exato] -1/2

> cos(5*pi/3)[exato] 1/2

> sin(pi/12)[exato] (6^(1/2) - 2^(1/2)) * 1/4

> cos(pi/12)[exato] (6^(1/2) + 2^(1/2)) * 1/4

> tan(pi/12)[exato] 2 - 3^(1/2)

> sin(5*pi/12)[exato] (6^(1/2) + 2^(1/2)) * 1/4

> cos(5*pi/12)[exato] (6^(1/2) - 2^(1/2)) * 1/4

> tan(5*pi/12)[exato] 2 + 3^(1/2)

> sin(7*pi/12)[exato] (6^(1/2) + 2^(1/2)) * 1/4

> cos(7*pi/12)[exato] (-6^(1/2) + 2^(1/2)) * 1/4

> sin(11*pi/12)[exato] (6^(1/2) - 2^(1/2)) * 1/4

> cos(11*pi/12)[exato] 1/4 * (-6^(1/2) - 2^(1/2))
```

The `pi/12` family is the one place where radical values do
appear in exact output, in `2^(1/2)`, `3^(1/2)` and `6^(1/2)`
form. It is not complete, though: `tan(7*pi/12)` and
`tan(11*pi/12)` stay inert, as the next transcript shows.
The values that a textbook would put next to these stay inert.
`pi/4` is the best illustration: `tan(pi/4) = 1` evaluates, but
`sin(pi/4)` and `cos(pi/4)` do not, and neither do `sin(pi/3)`
or `tan(pi/3)`:

```text
> sin(pi/4)[exato] sin(pi * 1/4)

> cos(pi/4)[exato] cos(pi * 1/4)

> tan(pi/6)[exato] tan(pi * 1/6)

> tan(pi/3)[exato] tan(pi * 1/3)

> sin(pi/3)[exato] sin(pi * 1/3)

> cos(pi/6)[exato] cos(pi * 1/6)

> cos(5*pi/6)[exato] cos(5/6 * pi)

> tan(5*pi/6)[exato] tan(5/6 * pi)

> sin(2*pi/3)[exato] sin(2/3 * pi)

> tan(7*pi/12)[exato] tan(7/12 * pi)

> tan(11*pi/12)[exato] tan(11/12 * pi)

> cos(-pi/6)[exato] cos(-1/6 * pi)
```

There is no `sqrt(2)/2` or `sqrt(3)/2` spelling in exact output
anywhere in this chapter: radical values, where they occur (the
`pi/12` family above), are printed with `^(1/2)` powers. The
`pi/4` and `pi/6` values that a textbook would write as
`sqrt(2)/2` and `sqrt(3)/2` are `numv` values:

```text
> numv(sin(pi/4))[aproximado] <machine-approximation> 0.707107 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=7.1e-16

> numv(cos(pi/4))[aproximado] <machine-approximation> 0.707107 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=7.1e-16

> numv(cos(pi/6))[aproximado] <machine-approximation> 0.866025 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=5.6e-16

> numv(sin(pi/3))[aproximado] <machine-approximation> 0.866025 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=9.3e-16

> numv(tan(pi/3))[aproximado] <machine-approximation> 1.732051 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=3.3e-15

> numv(cos(5*pi/6))[aproximado] <machine-approximation> -0.866025 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.6e-15

> numv(tan(pi/6))[aproximado] <machine-approximation> 0.577350 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=6.2e-16
```

Note the `condicoes:` block: for digitised function values it
reports the method (`fn_digitizada`), the requested and
effective precision, the rounding mode, and an error bound.
Plain `numv(sin(1))` prints no such block, just the decimal:

```text
> numv(sin(1))[aproximado] 0.841471 ± 0.000001

> numv(cos(1))[aproximado] 0.540302 ± 0.000001

> numv(tan(1))[aproximado] 1.557408 ± 0.000001

> numv(sin(pi/6))[aproximado] <machine-approximation> 0.500000 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=4.8e-16
```

The difference is not important mathematically; it is a
reminder that `numv` is a digitisation engine with its own
reporting, not "the answer, rounded". The exact table and the
decimal table are two different layers, and this chapter keeps
them apart throughout.

Two consequences of the sparse table are worth stating plainly,
because they surprise every first reader. First, `sec(pi/2)`
does not evaluate to infinity, and `csc(pi/2)` does not evaluate
to `1`, even though both are elementary:

```text
> sec(pi/2)[exato] cos(pi/2)^(-1)

> csc(pi/2)[exato] sin(pi/2)^(-1)

> sec(pi/4)[exato] cos(pi/4)^(-1)

> csc(pi/4)[exato] sin(pi/4)^(-1)
```

The same non-evaluation happens even when the inner value is
one the table *does* know. `sec` and `csc` do not evaluate
the reciprocal even when `sin`/`cos` would: `sec(0)` stays
`cos(0)^(-1)` (not `1`), and `sec(pi)` and `csc(pi)` stay
reciprocals of evaluated `cos`/`sin` calls. `cot` partially
evaluates, through `sin` only, while leaving `cos` inert:
`cot(pi/6)` uses `sin(pi/6) = 1/2` to give `* 2`, but keeps
`cos(pi * 1/6)`; at a pole of `sin` it prints a `0^(-1)` form.

```text
> sec(0)[exato] cos(0)^(-1)

> sec(pi)[exato] cos(pi)^(-1)

> csc(pi)[exato] sin(pi)^(-1)

> cot(pi/6)[exato] cos(pi * 1/6) * 2

> cot(pi/3)[exato] 1/2 * sin(pi * 1/3)^(-1)

> cot(pi)[exato] -0^(-1)

> cot(2*pi)[exato] 0^(-1)
```

`csc(pi/2)` *is* recoverable numerically — `numv(csc(pi/2))`
is `1.000000 ± 0.000001` — while `sec(pi/2)` is refused, as a pole
should be, but only in `numv` (§11.12):

```text
> numv(csc(pi/2))[aproximado] <machine-approximation> 1.000000 ± 0.000001
condicoes:
metodo:potencia_inteira_iterada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.8e-15

> numv(sec(pi/2))recusado: operacao nao suportada pelo motor <denominator_near_zero>
```

Second, `tan(pi/2)` stays inert in exact mode, and `numv`
refuses it with a different code:

```text
> tan(pi/2)[exato] tan(pi * 1/2)

> numv(tan(pi/2))recusado: operacao nao suportada pelo motor <transcendent_not_digitized>
```

Exact mode never claims a value at a pole. It prints the call
back. The refusal, when it comes, is a `numv` refusal. This
pattern — inert in exact mode, refused under `numv` — is the
engine's uniform treatment of poles, and it reappears for the
hyperbolic reciprocals in §11.4 and for out-of-domain inverses
in §11.3 and §11.5.

Finally, the circular functions compose with `map` without
evaluating, element by element:

```text
> map(sin,[1,4,9])[exato] list(sin(1),sin(4),sin(9))
```

The list is notation, not a table of values. `numv` applied to
the list elements, one at a time, is how a decimal table is
actually built in this REPL.

## 11.3 Inverse circular functions: `arcsin`, `arccos`, `arctan`

The three inverses are present under their `arc`-prefixed
names. The short names do not exist:

```text
> asin(x)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'sin'?
> acos(x)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'cos'?
> atan(x)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'tan'?
```

### 11.3.1 Evaluated values

`arcsin` and `arccos` evaluate on a handful of rational
arguments — the ones whose sines and cosines are in the sparse
table of §11.2.1 — and `arctan` evaluates only at `0` and
`±1`:

```text
> arcsin(0)[exato] 0

> arcsin(1)[exato] 1/2 * pi

> arcsin(-1)[exato] -1/2 * pi

> arcsin(1/2)[exato] 1/6 * pi

> arcsin(-1/2)[exato] -1/6 * pi

> arccos(0)[exato] 1/2 * pi

> arccos(1)[exato] 0

> arccos(-1)[exato] pi

> arccos(1/2)[exato] 1/3 * pi

> arccos(-1/2)[exato] 2/3 * pi

> arctan(0)[exato] 0

> arctan(1)[exato] 1/4 * pi

> arctan(-1)[exato] -1/4 * pi
```

An argument that is a sum that reduces to one of these values
evaluates through the reduction:

```text
> arcsin(1/2+1/2)[exato] 1/2 * pi
```

But the evaluation table is not closed under the usual
textbook values. `arcsin(1/3)`, `arctan(2)`, `arctan(1/2)` and
`arctan(pi)` are all inert, and so are the values that would
need a `sqrt(2)/2` or `sqrt(3)/2` argument:

```text
> arcsin(1/3)[exato] arcsin(1/3)

> arcsin(x)[exato] arcsin(x)

> arctan(2)[exato] arctan(2)

> arctan(-2)[exato] arctan(-2)

> arctan(1/2)[exato] arctan(1/2)

> arctan(x)[exato] arctan(x)

> arctan(pi)[exato] arctan(pi)

> arcsin(sqrt(2)/2)[exato] arcsin(2^(-1/2))

> arccos(sqrt(3)/2)[exato] arccos(3^(1/2) * 1/2)

> arcsin(3/5)[exato] arcsin(3/5)

> arccos(3/5)[exato] arccos(3/5)

> arctan(3/4)[exato] arctan(3/4)
```

Note the argument normalisation in the `sqrt(2)/2` line: the
engine prints `arcsin(2^(-1/2))`, not `arcsin(sqrt(2)/2)`. As
with `sin(0.5)` becoming `sin(1/2)`, the argument is put in
canonical form before the call is printed back. The decimal
values are `numv` values:

```text
> numv(arcsin(3/5))[aproximado] 0.643501 ± 0.000001

> numv(arccos(2))[aproximado] <machine-approximation> ~0.000000+~1.316958I
condicoes:
metodo:fn_complexa_ramo_principal
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=5.1e-16

> numv(arctan(2))[aproximado] 1.107149 ± 0.000001
```

### 11.3.2 Domain restrictions: `|x| <= 1`

Mathematically, `arcsin` and `arccos` are real only for
`|x| <= 1`, and `arctan` is real for all `x`. The REPL enforces
this in a subtler way than a textbook: in exact mode it does
not refuse out-of-domain arguments at all. It leaves them
inert, indistinguishable from ordinary unevaluated calls:

```text
> arcsin(2)[exato] arcsin(2)

> arcsin(-2)[exato] arcsin(-2)

> arcsin(3/2)[exato] arcsin(3/2)

> arccos(2)[exato] arccos(2)

> simplify(arcsin(2))[exato] arcsin(2)

> eval(arcsin(2))[exato] arcsin(2)
```

There is no error, no `ausente`, no warning. `arcsin(2)` is
exactly as much an expression as `arcsin(x)`. The domain
restriction becomes visible only under `numv`, where the
engine digitises on the principal branch and returns a
complex value:

```text
> numv(arcsin(2))[aproximado] <machine-approximation> ~1.570796+~-1.316958I
condicoes:
metodo:fn_complexa_ramo_principal
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=6.8e-16

> numv(arcsin(1/2))[aproximado] 0.523599 ± 0.000001
```

The `metodo:fn_complexa_ramo_principal` tag is the engine
saying, in its own vocabulary, "this is a complex principal
branch value". For a real argument inside the domain the
answer is a plain decimal with no `condicoes:` block, as the
second line shows. The lesson for the reader is that the
domain `|x| <= 1` is a property of the real function, and the
REPL marks it only when a decimal is demanded. In exact mode,
an inert `arcsin(2)` should be read as "not evaluated", not as
"the real arcsine of 2".

The same caution applies to compositions. The engine
recognises some inverse-then-function compositions at
notable arguments, and none in general:

```text
> sin(arcsin(1/2))[exato] 1/2

> cos(arccos(1/2))[exato] 1/2

> arctan(tan(pi/4))[exato] 1/4 * pi

> arccos(cos(pi/3))[exato] 1/3 * pi

> arcsin(sin(pi/6))[exato] 1/6 * pi

> arcsin(sin(x))[exato] arcsin(sin(x))

> sinh(arcsinh(1))[exato] sinh(arcsinh(1))
```

The last line is hyperbolic, but it makes the point: `sinh`
and `arcsinh` are not folded into each other even at `1`,
because `arcsinh(1)` itself is inert (§11.5). A composition
evaluates only when the inner call evaluates to a value the
outer call knows. `arcsin(sin(x))` stays as written, with no
branch discussion and no simplification to `x`. A radical
inner value does not help either: `sin(pi/12)` and
`cos(pi/12)` evaluate to radicals (§11.2.1), but
`arcsin`/`arccos` do not invert those radical values, and
`cos(arcsin(1/2))` stays as `cos(1/6 * pi)` because `cos` of
that angle is inert:

```text
> arcsin(sin(pi/12))[exato] arcsin((6^(1/2) - 2^(1/2)) * 1/4)

> arccos(cos(pi/12))[exato] arccos((6^(1/2) + 2^(1/2)) * 1/4)

> cos(arcsin(1/2))[exato] cos(1/6 * pi)
```

## 11.4 The hyperbolic functions: `sinh`, `cosh`, `tanh`, `coth`, `sech`, `csch`

The hyperbolic functions take one argument, and for a
symbolic argument they return themselves:

```text
> sinh(x)[exato] sinh(x)

> cosh(x)[exato] cosh(x)

> tanh(x)[exato] tanh(x)

> sinh(2*x)[exato] sinh(2 * x)
```

The reciprocals unfold immediately, exactly as `sec`, `csc`
and `cot` do. `coth` is a real catalog name here, as is
`cot` in §11.1:

```text
> coth(x)[exato] cosh(x) * sinh(x)^(-1)

> sech(x)[exato] cosh(x)^(-1)

> csch(x)[exato] sinh(x)^(-1)

> coth(1)[exato] cosh(1) * sinh(1)^(-1)

> sech(1)[exato] cosh(1)^(-1)

> csch(1)[exato] sinh(1)^(-1)
```

### 11.4.1 Notable values

The hyperbolic evaluation table is even sparser than the
circular one. Only `sinh(0)`, `cosh(0)` and `tanh(0)` evaluate,
and `sech(0)` and `csch(0)` unfold without evaluating:

```text
> sinh(0)[exato] 0

> cosh(0)[exato] 1

> tanh(0)[exato] 0

> coth(0)[exato] 0^(-1)

> sech(0)[exato] cosh(0)^(-1)

> csch(0)[exato] sinh(0)^(-1)

> sinh(1)[exato] sinh(1)

> cosh(1)[exato] cosh(1)

> tanh(1)[exato] tanh(1)

> sinh(-1)[exato] sinh(-1)

> tanh(-1)[exato] tanh(-1)

> cosh(2)[exato] cosh(2)

> sinh(pi/2)[exato] sinh(pi * 1/2)

> cosh(pi/2)[exato] cosh(pi * 1/2)

> tanh(pi/2)[exato] tanh(pi * 1/2)
```

Three things deserve emphasis. First, `coth(0)` prints as
`0^(-1)`, the reciprocal of the unfolded `sinh(0) = 0`. The
engine does not refuse it in exact mode, any more than it
refused `tan(pi/2)`. Second, `sinh(1)`, `cosh(1)` and `tanh(1)`
are inert: there is no `e` closed form offered in exact mode.
Third, `pi/2` has no special hyperbolic meaning — `sinh(pi/2)`
is printed with its argument normalised to `pi * 1/2` and left
inert, where `sin(pi/2)` evaluated to `1`. The hyperbolic
functions live on the exponential scale, not the circular one.

Parity is not folded either: `sinh(-x)` and `tanh(-x)` stay
as written, `cosh(-x)` stays as written, and `numv` respects
the signs:

```text
> sinh(-x)[exato] sinh(-x)

> cosh(-x)[exato] cosh(-x)

> tanh(-x)[exato] tanh(-x)

> numv(sinh(-1))[aproximado] -1.175201 ± 0.000001

> numv(cosh(-1))[aproximado] 1.543081 ± 0.000001
```

Decimals come from `numv`:

```text
> numv(sinh(1))[aproximado] 1.175201 ± 0.000001

> numv(cosh(1))[aproximado] 1.543081 ± 0.000001

> numv(tanh(1))[aproximado] 0.761594 ± 0.000001

> numv(coth(1))[aproximado] 1.313035 ± 0.000001

> numv(sech(1))[aproximado] 0.648054 ± 0.000001

> numv(csch(1))[aproximado] 0.850918 ± 0.000001

> numv(tanh(2))[aproximado] 0.964028 ± 0.000001

> numv(cosh(2))[aproximado] 3.762196 ± 0.000001
```

And the poles behave exactly as the circular poles do: inert
in exact mode, refused under `numv` with
`<denominator_near_zero>`:

```text
> numv(csch(0))recusado: operacao nao suportada pelo motor <denominator_near_zero>

> numv(coth(0))recusado: operacao nao suportada pelo motor <denominator_near_zero>

> numv(csch(1))[aproximado] 0.850918 ± 0.000001

> numv(sec(0))[aproximado] 1.000000 ± 0.000001
```

The last line is a control: `sec(0)` is `1`, and `numv`
agrees. `csch` and `coth` have their poles at `0` (where
`sinh` vanishes), where `sec` has no pole. The refusal code
names the denominator, not the function.

The hyperbolic Pythagorean identity is where the family
first earns its keep, and it is proved by `treduce` in §11.6:
`cosh(x)^2 - sinh(x)^2 = 1`. Numerically it checks out at
`x = 1`, where both sides are inert exact expressions:

```text
> numv(cosh(1)^2-sinh(1)^2)[aproximado] 1.000000 ± 0.000001

> numv(sin(1)^2+cos(1)^2)[aproximado] 1.000000 ± 0.000001
```

The second line is the circular counterpart. Neither is a
proof — `treduce` proves both (§11.6) — but it is the first
sanity check a reader should run.

## 11.5 Inverse hyperbolic functions: `arcsinh`, `arccosh`, `arctanh`

The inverse hyperbolic names are `arcsinh`, `arccosh` and
`arctanh`. The abbreviated spellings do not exist, and the
engine suggests the long ones:

```text
> arsinh(1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'arcsinh'?
> arcosh(2)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'arccosh'?
> artanh(1/2)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'arctanh'?
> asinh(1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'sinh'?
> acosh(2)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'cosh'?
> atanh(1/2)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'tanh'?
```

### 11.5.1 Evaluated values: almost none

Unlike the circular inverses, the hyperbolic inverses
essentially never evaluate. Only the zeros of the two
odd-symmetric functions evaluate, and even `arccosh(1)`,
which is mathematically `0`, is inert:

```text
> arcsinh(0)[exato] 0

> arctanh(0)[exato] 0

> arcsinh(1)[exato] arcsinh(1)

> arcsinh(-1)[exato] arcsinh(-1)

> arcsinh(2)[exato] arcsinh(2)

> arcsinh(x)[exato] arcsinh(x)

> arccosh(0)[exato] arccosh(0)

> arccosh(1)[exato] arccosh(1)

> arccosh(2)[exato] arccosh(2)

> arccosh(-1)[exato] arccosh(-1)

> arccosh(x)[exato] arccosh(x)

> arctanh(1/2)[exato] arctanh(1/2)

> arctanh(-1/2)[exato] arctanh(-1/2)

> arctanh(1)[exato] arctanh(1)

> arctanh(2)[exato] arctanh(2)

> arctanh(-2)[exato] arctanh(-2)

> arctanh(x)[exato] arctanh(x)
```

This is the starkest asymmetry in the chapter. `arcsin(1/2)`
is `1/6 * pi`; `arcsinh(1)` is `arcsinh(1)`. `arccos(1)` is
`0`; `arccosh(1)` is `arccosh(1)`. The hyperbolic inverses
are notation in exact mode and decimals under `numv`:

```text
> numv(arcsinh(1))[aproximado] 0.881374 ± 0.000001

> numv(arcsinh(2))[aproximado] 1.443635 ± 0.000001

> numv(arcsinh(-1))[aproximado] -0.881374 ± 0.000001

> numv(arccosh(2))[aproximado] 1.316958 ± 0.000001

> numv(arccosh(3))[aproximado] 1.762747 ± 0.000001

> numv(arctanh(1/2))[aproximado] 0.549306 ± 0.000001

> numv(arccosh(5/4))[aproximado] 0.693147 ± 0.000001
```

(`arccosh(5/4)` digitises to the decimal `log(2)`,
`0.693147 ± 0.000001`; the exact-mode call `arccosh(5/4)` is inert,
§11.5.1.)

### 11.5.2 Domain restrictions

The three inverse hyperbolic functions have three different
domains, and the REPL marks all three only under `numv`:

- `arcsinh` is real for all real `x`. `numv(arcsinh(2))` is a
  plain decimal, and `numv(arcsinh(-1))` is its negative.
- `arccosh` is real only for `x >= 1`. `arccosh(0)` and
  `arccosh(-1)` are inert in exact mode; under `numv`,
  `arccosh(0)` digitises on the principal branch to a complex
  value:

```text
> numv(arccosh(0))[aproximado] <machine-approximation> ~0.000000+~1.570796I
condicoes:
metodo:fn_complexa_ramo_principal
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=5.7e-16
```

- `arctanh` is real only for `|x| < 1`. `arctanh(1)`,
  `arctanh(2)` and `arctanh(-2)` are inert in exact mode.
  Under `numv`, `arctanh(2)` digitises to a complex principal
  branch value, while `arctanh(1)` is refused outright:

```text
> numv(arctanh(2))[aproximado] <machine-approximation> ~0.549306+~1.570796I
condicoes:
metodo:fn_complexa_ramo_principal
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=5.9e-16

> numv(arctanh(1))recusado: operacao nao suportada pelo motor <magnitude_outside_double>

> numv(arctanh(-1))recusado: operacao nao suportada pelo motor <magnitude_outside_double>

> numv(arccos(-2))[aproximado] <machine-approximation> ~3.141593+~-1.316958I
condicoes:
metodo:fn_complexa_ramo_principal
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=9.8e-16
```

The `arctanh(±1)` refusal, with its `<magnitude_outside_double>`
code, is the engine reporting that the value is infinite (a
logarithmic singularity) and cannot be represented. Both poles
of `arctanh` refuse this way. The other domain violations in
this section digitise complexly instead — `arccosh(0)` and,
for the circular inverse, `arccos(-2)` above. The contrast is
instructive: `arcsin(2)` and `arccosh(0)` get complex
principal-branch decimals, `arctanh(±1)` get a refusal, and
all three are inert in exact mode. Domain restrictions in
this REPL are a `numv` phenomenon, not an exact-mode one.

The hyperbolic inverses also do not fold with their
functions, as noted in §11.3.2:

```text
> sinh(arcsinh(1))[exato] sinh(arcsinh(1))

> tanh(arctanh(1/2))[exato] tanh(arctanh(1/2))
```

No log form is offered either: `arcsinh(x)` is not rewritten
as a logarithm of `x + sqrt(x^2+1)`, and `arccosh(x)` is not
rewritten as a logarithm. The names are the notation.

## 11.6 Identities: `treduce`, `simplify`, and the Pythagorean identities

The Pythagorean identities are the first thing a reader tests,
and they are the one place where the engine's symbolic
machinery is fully cooperative:

```text
> treduce(sin(x)^2+cos(x)^2)[exato] 1

> treduce(cos(x)^2+sin(x)^2)[exato] 1

> treduce(sin(x)^2+cos(x)^2+1)[exato] 2

> simplify(sin(x)^2+cos(x)^2)[exato] 1

> treduce(cosh(x)^2-sinh(x)^2)[exato] 1

> treduce(sinh(x)^2-cosh(x)^2)[exato] -1

> treduce(cosh(x)^2-sinh(x)^2+1)[exato] 2
```

The decision procedure `eq` agrees, and this is worth noting
because `eq` is what a reader uses to *check* an identity
rather than to reduce one:

```text
> eq(sin(x)^2+cos(x)^2,1)[exato] <decidido> verdadeiro

> eq(cosh(x)^2-sinh(x)^2,1)[exato] <decidido> verdadeiro
```

But `treduce` does not prove every identity a textbook lists.
The `sec`/`tan` and `csc`/`cot` Pythagorean identities are
*not* reduced, and the engine prints the unfolded form
instead:

```text
> treduce(sec(x)^2-tan(x)^2)[exato] cos(x)^(-2) - tan(x)^2

> treduce(1+tan(x)^2)[exato] 1 + tan(x)^2

> treduce(1+1/tan(x)^2)[exato] 1 + tan(x)^(-2)

> treduce(sec(x)^2)[exato] cos(x)^(-2)

> treduce(csc(x)^2)[exato] sin(x)^(-2)

> treduce(csc(x)^2-1)[exato] sin(x)^(-2) - 1

> treduce(1+cot(x)^2)[exato] 1 + (cos(x) * sin(x)^(-1))^2
```

The third line is the `1 + cot^2 = csc^2` identity, written
with `1/tan`. It is not reduced either: the engine leaves
`1 + tan(x)^(-2)` as written, and the `cot` spelling above
is likewise left unfolded as
`1 + (cos(x) * sin(x)^(-1))^2`. The `cot` name itself
works (§11.1); it is the identity that `treduce` does not
prove. The
difference between the first Pythagorean identity (proved)
and the reciprocal ones (not proved) is exactly the
difference between `sin`/`cos` and the unfolded
`cos(x)^(-1)` / `sin(x)^(-1)`. `treduce` works on the
primitive functions; once a name unfolds to a reciprocal, the
identity machinery no longer recognises the pattern.

The hyperbolic reciprocal identities behave the same way:

```text
> treduce(1-sech(x)^2)[exato] 1 - cosh(x)^(-2)

> treduce(tanh(x)^2+sech(x)^2)[exato] tanh(x)^2 + cosh(x)^(-2)

> treduce(1-csch(x)^2)[exato] 1 - sinh(x)^(-2)

> treduce(coth(x)^2-1)[exato] (cosh(x) * sinh(x)^(-1))^2 - 1

> treduce(1+sech(x)^2)[exato] 1 + cosh(x)^(-2)
```

`treduce(tanh(x)^2+sech(x)^2)` should be `1`; the engine
prints `tanh(x)^2 + cosh(x)^(-2)`. The reader should therefore
not write `treduce` expecting a general trig simplifier. It
reduces squares of the primitive functions and proves the two
fundamental Pythagorean identities; it does not chase
reciprocal identities.

What `treduce` does do with squares is the half-angle
reduction (§11.7.2): a square of `sin` or `cos` becomes a
cosine of the double angle:

```text
> treduce(sin(x)^2)[exato] 1/2 * (1 - cos(2 * x))

> treduce(cos(x)^2)[exato] 1/2 * (1 + cos(2 * x))

> treduce(1-sin(x)^2)[exato] 1/2 * cos(2 * x) + 1/2

> treduce(1-cos(x)^2)[exato] -1/2 * cos(2 * x) + 1/2

> treduce(cos(x)^2-sin(x)^2)[exato] cos(2 * x)

> treduce(2*cos(x)^2-1)[exato] cos(2 * x)
```

Two cautions. First, the reduction is per-variable: mixing
`x` and `y` does not collapse, because `sin(x)^2 + cos(y)^2`
is not a Pythagorean identity:

```text
> treduce(sin(x)^2+cos(y)^2)[exato] 1/2 * cos(2 * y) - 1/2 * cos(2 * x) + 1
```

Each square is reduced independently, and the result is a sum
of two half-angle terms. Second, `treduce` does not undo its
own reductions: `treduce(sin(2*x))` and `treduce(cos(2*x))`
return the double angle unchanged, and `treduce(2*sin(x)*cos(x))`
returns the product unchanged. The reduction goes one way,
from squares to double angles, and `texp` (§11.7) goes the
other way, from double angles to products. A reader who wants
`2*sin(x)*cos(x) = sin(2*x)` must use `texp(sin(2*x))`, not
`treduce` on the product.

The hyperbolic squares reduce analogously, with the sign
pattern of `cosh^2 - sinh^2 = 1`:

```text
> treduce(cosh(x)^2)[exato] 1/2 * (1 + cosh(2 * x))

> treduce(sinh(x)^2)[exato] 1/2 * (cosh(2 * x) - 1)
```

## 11.7 Angle addition, doubling, and halving: `texp`

`texp` expands angle sums and multiples into products of
single-angle functions. It is the only tool in this chapter
that does this, and its behaviour on sums and differences is
worth reading carefully, because the difference case exposes
how little normalisation happens inside `texp`:

```text
> texp(sin(x+y))[exato] sin(x) * cos(y) + cos(x) * sin(y)

> texp(cos(x+y))[exato] cos(x) * cos(y) - sin(x) * sin(y)

> texp(sin(x-y))[exato] sin(x) * cos(-y) + cos(x) * sin(-y)

> texp(cos(x-y))[exato] cos(x) * cos(-y) - sin(x) * sin(-y)
```

The difference formulas print `cos(-y)` and `sin(-y)`, not
`cos(y)` and `-sin(y)`. `texp` rewrites the angle `x - y` as
a sum with `-y`, and does not apply the parity rules to the
result. This is consistent with §11.2.1, where `sin(-x)` and
`cos(-x)` are inert: the engine simply does not fold negated
angles anywhere in exact mode. A reader who needs
`sin(x-y) = sin(x)cos(y) - cos(x)sin(y)` must fold the signs
by hand; `texp` gives the unfolded version.

### 11.7.1 Doubling

Doubling is the special case of addition with `y = x`, and
`texp` prints it *without* simplifying the duplicated terms.
`texp(sin(2*x))` is `sin(x) * cos(x) + cos(x) * sin(x)`, not
`2 * sin(x) * cos(x)`, and `texp(cos(2*x))` is
`cos(x) * cos(x) - sin(x) * sin(x)`, not `cos(x)^2 - sin(x)^2`:

```text
> texp(sin(2*x))[exato] sin(x) * cos(x) + cos(x) * sin(x)

> texp(cos(2*x))[exato] cos(x) * cos(x) - sin(x) * sin(x)

> texp(tan(2*x))[exato] (tan(x) + tan(x)) * (1 - tan(x) * tan(x))^(-1)

> texp(sin(3*x))[exato] (sin(x) * cos(x) + cos(x) * sin(x)) * cos(x) + (cos(x) * cos(x) - sin(x) * sin(x)) * sin(x)
```

The `sin(3*x)` line shows `texp` recursing: `sin(3*x)` is
`sin(2*x + x)`, expanded by the sum formula, with `sin(2*x)`
and `cos(2*x)` themselves left in the duplicated, unsimplified
form. `texp` expands `2*x` and `3*x` (and sums) but stops at
multiples of `4` and above: it only normalises the argument
and prints the call back:

```text
> texp(sin(4*x))[exato] sin(4 * x)

> texp(cos(4*x))[exato] cos(4 * x)

> texp(tan(4*x))[exato] tan(4 * x)

> texp(sinh(4*x))[exato] sinh(4 * x)

> texp(sin(5*x))[exato] sin(5 * x)
```

`texp` expands; it does not collect, factor, or combine.
That is its job, and the reader who wants the collected form
must combine the terms by hand or use `treduce` on the
reverse direction.

The tangent doubling formula does not collect either: the
numerator is `tan(x) + tan(x)`, not `2 * tan(x)`. The same
applies to the hyperbolic doubling formulas below. This is
not a bug in the sense of a wrong answer — the expressions
are correct — but it is a style the reader must learn to
recognise, because it looks unfinished if one expects a
textbook right-hand side.

### 11.7.2 Halving

Halving goes the other way, and `treduce` does it through
squares: §11.6 showed `treduce(sin(x)^2) = 1/2 * (1 -
cos(2*x))` and `treduce(cos(x)^2) = 1/2 * (1 + cos(2*x))`.
Those are the half-angle formulas, read backwards: replace
`x` by `x/2` and `sin(x/2)^2 = 1/2 * (1 - cos(x))`. But there
is no direct half-angle expansion of `sin(x/2)` or
`cos(x/2)`: `texp` leaves `sin(x/2)` and `cos(x/2)` as printed
and stops:

```text
> texp(sin(x/2))[exato] sin(x/2)

> treduce(sin(x/2))[exato] sin(x/2)

> texp(cos(x/2))[exato] cos(x/2)
```

No square-root formula, no sign discussion. The half-angle
information is available only through the squared forms of
§11.6, and only when a square is present in the input. A
reader who needs `sin(x/2)` in radicals must derive it from
`treduce(sin(x/2)^2)` by hand; the engine will not do it.

### 11.7.3 Hyperbolic addition and doubling

The hyperbolic addition formulas have the same shape as the
circular ones, with the sign of the product term flipped
for `cosh`, and `texp` prints them in the same uncollected
style:

```text
> texp(sinh(x+y))[exato] sinh(x) * cosh(y) + cosh(x) * sinh(y)

> texp(cosh(x+y))[exato] cosh(x) * cosh(y) + sinh(x) * sinh(y)

> texp(sinh(x-y))[exato] sinh(x) * cosh(-y) + cosh(x) * sinh(-y)

> texp(cosh(x-y))[exato] cosh(x) * cosh(-y) + sinh(x) * sinh(-y)

> texp(sinh(2*x))[exato] sinh(x) * cosh(x) + cosh(x) * sinh(x)

> texp(cosh(2*x))[exato] cosh(x) * cosh(x) + sinh(x) * sinh(x)

> texp(tanh(x+y))[exato] (tanh(x) + tanh(y)) * (1 + tanh(x) * tanh(y))^(-1)

> texp(tanh(2*x))[exato] (tanh(x) + tanh(x)) * (1 + tanh(x) * tanh(x))^(-1)
```

The contrast with the circular case is exactly the sign in
`cosh(x+y) = cosh(x)cosh(y) + sinh(x)sinh(y)` (plus, where
`cos(x+y)` has minus) and in `tanh(x+y)` (denominator
`1 + tanh(x)tanh(y)`, where `tan(x+y)` has `1 - tan(x)tan(y)`).
The doubling formulas are likewise uncollected, and
`treduce` leaves `sinh(2*x)` and `cosh(2*x)` unchanged, just
as it leaves `sin(2*x)` and `cos(2*x)` unchanged.

### 11.7.4 The reciprocal functions

`texp` also expands `cot`, `sec`, `csc`, `coth`, `sech` and
`csch` on sums and doubles, by unfolding them to the
quotient or reciprocal of the expanded `sin`/`cos` (or
`sinh`/`cosh`) formulas first. The results are again
uncollected, and `texp(cot(x-y))` prints the `cos(-y)` /
`sin(-y)` forms of the difference case:

```text
> texp(cot(x+y))[exato] (cos(x) * cos(y) - sin(x) * sin(y)) * (sin(x) * cos(y) + cos(x) * sin(y))^(-1)

> texp(cot(2*x))[exato] (cos(x) * cos(x) - sin(x) * sin(x)) * (sin(x) * cos(x) + cos(x) * sin(x))^(-1)

> texp(sec(x+y))[exato] (cos(x) * cos(y) - sin(x) * sin(y))^(-1)

> texp(sec(2*x))[exato] (cos(x) * cos(x) - sin(x) * sin(x))^(-1)

> texp(csc(x+y))[exato] (sin(x) * cos(y) + cos(x) * sin(y))^(-1)

> texp(csc(2*x))[exato] (sin(x) * cos(x) + cos(x) * sin(x))^(-1)

> texp(coth(x+y))[exato] (cosh(x) * cosh(y) + sinh(x) * sinh(y)) * (sinh(x) * cosh(y) + cosh(x) * sinh(y))^(-1)

> texp(coth(2*x))[exato] (cosh(x) * cosh(x) + sinh(x) * sinh(x)) * (sinh(x) * cosh(x) + cosh(x) * sinh(x))^(-1)

> texp(sech(x+y))[exato] (cosh(x) * cosh(y) + sinh(x) * sinh(y))^(-1)

> texp(sech(2*x))[exato] (cosh(x) * cosh(x) + sinh(x) * sinh(x))^(-1)

> texp(csch(x+y))[exato] (sinh(x) * cosh(y) + cosh(x) * sinh(y))^(-1)

> texp(csch(2*x))[exato] (sinh(x) * cosh(x) + cosh(x) * sinh(x))^(-1)
```

As with the primitives, multiples of `4` and above are
normalised only (for example, `texp(sec(4*x))` is
`cos(4 * x)^(-1)`), so the reciprocal cases inherit the
`2*x`/`3*x` limit of §11.7.1.

## 11.8 Derivatives: `diff`

`diff(f, x)` differentiates with respect to `x`, and
`diff(f, x, n)` differentiates `n` times. The primitive
circular derivatives are the textbook ones, printed in the
engine's normalised form. `tan` differentiates to
`cos(x)^(-2)`, not to `1 + tan(x)^2` — the engine prints the
reciprocal of the square of `cos`, which is the unfolded
form of `sec^2`:

```text
> diff(sin(x),x)[exato] cos(x)

> diff(cos(x),x)[exato] -sin(x)

> diff(tan(x),x)[exato] cos(x)^(-2)

> diff(sec(x),x)[exato] cos(x)^(-2) * sin(x)

> diff(csc(x),x)[exato] -sin(x)^(-2) * cos(x)

> diff(1/tan(x),x)[exato] -tan(x)^(-2) * cos(x)^(-2)
```

The `1/tan(x)` spelling gives the derivative in terms of
`tan` and `cos`. The `cot` spelling gives the unsimplified
quotient-rule form, verified here:

```text
> diff(cot(x),x)[exato] -sin(x) * sin(x)^(-1) - cos(x) * sin(x)^(-2) * cos(x)
```

Both are the derivative of the cotangent, `-csc^2`, printed
without simplification. The reader who wants the compact
form must recognise `tan(x)^(-2) * cos(x)^(-2)` (from the
`1/tan` spelling) or the quotient-rule terms above as
`sin(x)^(-2)`.

The inverse circular derivatives are the textbook formulas,
printed as powers:

```text
> diff(arcsin(x),x)[exato] (1 - x^2)^(-1/2)

> diff(arccos(x),x)[exato] -(1 - x^2)^(-1/2)

> diff(arctan(x),x)[exato] (1 + x^2)^(-1)
```

The hyperbolic derivatives mirror the circular ones, with
the sign pattern of the Pythagorean identity:

```text
> diff(sinh(x),x)[exato] cosh(x)

> diff(cosh(x),x)[exato] sinh(x)

> diff(tanh(x),x)[exato] cosh(x)^(-2)

> diff(sech(x),x)[exato] -cosh(x)^(-2) * sinh(x)

> diff(csch(x),x)[exato] -sinh(x)^(-2) * cosh(x)
```

and the inverse hyperbolic derivatives:

```text
> diff(arcsinh(x),x)[exato] (1 + x^2)^(-1/2)

> diff(arccosh(x),x)[exato] (x^2 - 1)^(-1/2)

> diff(arctanh(x),x)[exato] (1 - x^2)^(-1)
```

Note `diff(arccosh(x),x)`: the engine prints `(x^2 - 1)^(-1/2)`,
not `(1 - x^2)^(-1/2)`. The sign of the inside reflects the
domain `x >= 1`, and it is the only place in this chapter
where the domain shows up in an exact-mode derivative. The
derivative of `arctanh` is `(1 - x^2)^(-1)`, reflecting the
domain `|x| < 1`. The derivatives encode the domains, even
though the functions themselves do not refuse outside them
(§11.5.2).

The derivative of `coth` is the one place where the engine
does not print a compact formula. Because `coth` unfolds to
`cosh(x) * sinh(x)^(-1)` first, `diff` differentiates the
unfolded quotient by the product and power rules and prints
the unsimplified result:

```text
> diff(coth(x),x)[exato] sinh(x) * sinh(x)^(-1) - cosh(x) * sinh(x)^(-2) * cosh(x)
```

That expression is `-1/sinh(x)^2` — the reader can verify:
`sinh(x) * sinh(x)^(-1)` is `1`, and
`cosh(x) * sinh(x)^(-2) * cosh(x)` is `cosh(x)^2 / sinh(x)^2`,
so the difference is `1 - cosh(x)^2/sinh(x)^2 = -1/sinh(x)^2`.
But the engine does not combine it. The same thing happens
with `diff(sin(x)^2+cos(x)^2, x)`: the derivative is printed
as `2 * sin(x) * cos(x) - 2 * cos(x) * sin(x)`, which is `0`,
but the engine does not simplify it to `0`:

```text
> diff(sin(x)^2+cos(x)^2, x)[exato] 2 * sin(x) * cos(x) - 2 * cos(x) * sin(x)
```

`diff` differentiates and prints; it does not prove the
result is zero. To get `0` the reader must apply
`simplify` or `treduce` to the derivative.

### 11.8.1 Higher orders and the chain rule

Higher orders cycle for `sin` and `cos`, as they must, and
the engine gets the cycle right:

```text
> diff(sin(x),x,2)[exato] -sin(x)

> diff(cos(x),x,2)[exato] -cos(x)

> diff(sin(x),x,3)[exato] -cos(x)

> diff(sin(x),x,4)[exato] sin(x)

> diff(cos(x),x,4)[exato] cos(x)
```

`diff(sin(x), y)` is `0`, because `sin(x)` does not depend
on `y`:

```text
> diff(sin(x), y)[exato] 0
```

The chain rule is applied with the inner derivative printed
explicitly, and no constant is absorbed:

```text
> diff(sin(2*x),x)[exato] cos(2 * x) * 2

> diff(sin(x^2),x)[exato] cos(x^2) * 2 * x

> diff(cos(x^2),x)[exato] -sin(x^2) * 2 * x

> diff(sinh(2*x),x)[exato] cosh(2 * x) * 2

> diff(cosh(x^2),x)[exato] sinh(x^2) * 2 * x

> diff(arcsin(2*x),x)[exato] 2 * (1 - (2 * x)^2)^(-1/2)

> diff(arctan(x^2),x)[exato] 2 * x / (1 + x^4)

> diff(tan(3*x),x)[exato] 3 * cos(3 * x)^(-2)
```

The product rule is likewise uncollected:

```text
> diff(sin(x)*cos(x),x)[exato] cos(x) * cos(x) - sin(x) * sin(x)

> diff(sinh(x)*cosh(x),x)[exato] cosh(x) * cosh(x) + sinh(x) * sinh(x)

> diff(sin(x)^2, x)[exato] 2 * sin(x) * cos(x)

> diff(tan(x)^2, x)[exato] 2 * tan(x) * cos(x)^(-2)

> diff(sin(x*y),x)[exato] cos(x * y) * y

> diff(cos(x*y),y)[exato] -sin(x * y) * x
```

The first line is the derivative that proves
`treduce(cos(x)^2 - sin(x)^2) = cos(2*x)` in reverse:
differentiating `sin(x)*cos(x)` gives `cos(x)^2 - sin(x)^2`,
which `treduce` reduces to `cos(2*x)`. The hyperbolic
product rule gives `cosh(x)^2 + sinh(x)^2`, which
`treduce(cosh(x)^2)` and `treduce(sinh(x)^2)` reduce to
`cosh(2*x)` by §11.6 — the reader can see the doubling
formula emerge from the derivative. And `grad` handles the
two-variable case:

```text
> grad(sin(x*y),[x,y])[exato] list(cos(x * y) * y,cos(x * y) * x)

> grad(x^2*y + sin(x*y),[x,y])[exato] list(2 * x * y + cos(x * y) * y,x^2 + cos(x * y) * x)
```

The `arctanh` second derivative is a good example of the
engine not simplifying powers:

```text
> diff(arctanh(x),x,2)[exato] (1 - x^2)^(-2) * 2 * x

> diff(tan(x),x,2)[exato] 2 * cos(x)^(-3) * sin(x)

> diff(sech(x),x,2)[exato] 2 * cosh(x)^(-3) * sinh(x) * sinh(x) - cosh(x)^(-2) * cosh(x)
```

The second derivatives of the inverses and of the remaining
reciprocals follow the same unsimplified pattern:

```text
> diff(arcsin(x),x,2)[exato] (1 - x^2)^(-3/2) * x

> diff(arccos(x),x,2)[exato] -(1 - x^2)^(-3/2) * x

> diff(arctan(x),x,2)[exato] -(1 + x^2)^(-2) * 2 * x

> diff(arcsinh(x),x,2)[exato] -(1 + x^2)^(-3/2) * x

> diff(arccosh(x),x,2)[exato] -(x^2 - 1)^(-3/2) * x

> diff(sec(x),x,2)[exato] 2 * cos(x)^(-3) * sin(x) * sin(x) + cos(x)^(-2) * cos(x)

> diff(csc(x),x,2)[exato] 2 * sin(x)^(-3) * cos(x) * cos(x) + sin(x)^(-2) * sin(x)

> diff(coth(x),x,2)[exato] cosh(x) * sinh(x)^(-1) - sinh(x) * sinh(x)^(-2) * cosh(x) - sinh(x) * sinh(x)^(-2) * cosh(x) + cosh(x) * 2 * sinh(x)^(-3) * cosh(x) * cosh(x) - cosh(x) * sinh(x)^(-1)

> diff(csch(x),x,2)[exato] 2 * sinh(x)^(-3) * cosh(x) * cosh(x) - sinh(x)^(-2) * sinh(x)
```

`diff(f, x, 0)` is refused, because the order must be a
positive integer:

```text
> diff(sin(x),x,0)recusado: entrada invalida para esta operacao <diff_order_not_positive_int>

> diff(sinh(x),x,0)recusado: entrada invalida para esta operacao <diff_order_not_positive_int>
```

## 11.9 Integrals: `intg`

`intg(f, x)` gives an indefinite integral with a trailing
`+ C`, tagged `<closed>`, and `intg(f, x, a, b)` gives a
definite integral with no `+ C`. The primitive circular
integrals are:

```text
> intg(sin(x),x)[exato] <closed> -cos(x) + C

> intg(cos(x),x)[exato] <closed> sin(x) + C

> intg(tan(x),x)[exato] <closed> -log(abs(cos(x))) + C
condicoes:
nonzero(cos(x))

> intg(1/tan(x),x)[exato] <closed> log(abs(sin(x))) + C
condicoes:
nonzero(sin(x)), nonzero(cos(x))

> intg(cot(x),x)[exato] <closed> log(abs(sin(x))) + C
condicoes:
nonzero(sin(x))

> intg(sec(x),x)[exato] <closed> log(abs(cos(x)^(-1) + tan(x))) + C
condicoes:
nonzero(cos(x))

> intg(csc(x),x)[exato] <closed> log(abs(sin(x)^(-1) - cos(x) * sin(x)^(-1))) + C
condicoes:
nonzero(sin(x))
```

The `condicoes:` blocks are part of the answer. `intg(tan(x),x)`
is valid only where `cos(x)` is nonzero, and the engine
says so. `intg(1/tan(x),x)` — the integral of the cotangent
written as a reciprocal — carries two conditions,
`nonzero(sin(x))` and `nonzero(cos(x))`, because `1/tan(x)`
is `cos(x)/sin(x)` and both factors matter. The `cot`
spelling itself, `intg(cot(x),x)`, gives the same closed
form with only the single condition `nonzero(sin(x))`, and
`intg(cot(x)^2,x)` likewise carries only that one condition:

```text
> intg(cot(x)^2,x)[exato] <closed> -x - cos(x) * sin(x)^(-1) + C
condicoes:
nonzero(sin(x))
```

The `sec` and
`csc` integrals are printed in unfolded form, with
`cos(x)^(-1)` and `sin(x)^(-1)` inside the logarithm. They
are the standard `log|sec(x) + tan(x)|` and
`log|tan(x/2)|`-type forms, but the engine prints them in
terms of the unfolded reciprocals, not in terms of `sec` and
`csc` themselves.

The inverse circular integrals are by parts, printed
uncollected:

```text
> intg(arcsin(x),x)[exato] <closed> arcsin(x) * x + (1 - x^2)^(1/2) + C

> intg(arccos(x),x)[exato] <closed> arccos(x) * x - (1 - x^2)^(1/2) + C

> intg(arctan(x),x)[exato] <closed> arctan(x) * x - 1/2 * log(1 + x^2) + C
```

The hyperbolic integrals mirror these:

```text
> intg(sinh(x),x)[exato] <closed> cosh(x) + C

> intg(cosh(x),x)[exato] <closed> sinh(x) + C

> intg(tanh(x),x)[exato] <closed> log(cosh(x)) + C

> intg(coth(x),x)[exato] <closed> log(abs(sinh(x))) + C
condicoes:
nonzero(sinh(x))

> intg(sech(x),x)[exato] <closed> 2 * arctan(exp(x)) + C

> intg(arcsinh(x),x)[exato] <closed> x * arcsinh(x) - (1 + x^2)^(1/2) + C

> intg(arccosh(x),x)[exato] <closed> x * arccosh(x) - (x^2 - 1)^(1/2) + C
```

`intg(sech(x),x)` is `2 * arctan(exp(x)) + C`, and the same
answer is given for `intg(1/cosh(x),x)` — the unfolded form
is recognised as the same integral:

```text
> intg(1/cosh(x),x)[exato] <closed> 2 * arctan(exp(x)) + C
```

But two hyperbolic integrals are refused, and they are
refused with the same code that refuses `intg(sin(x^2),x)`:

```text
> intg(csch(x),x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(arctanh(x),x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(coth(x)^2,x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(sin(x^2),x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(cos(x^2),x)recusado: operacao nao suportada pelo motor <no_verified_primitive>
```

The refusal means the engine has no verified primitive for
the integrand, not that the integral does not exist. The
`csch` integral is `log|tanh(x/2)| + C` in a textbook, and
the `arctanh` integral is `x * arctanh(x) + 1/2 * log(1 -
x^2) + C` (compare `intg(arctan(x),x)` above, with the sign
pattern of the domain `|x| < 1`). Neither is offered here.
A reader should treat `<no_verified_primitive>` as "not in
this engine's verified table", and check a refused integral
by differentiating a candidate, not by trusting the refusal
to be a mathematical statement.

### 11.9.1 Squares, products, and scaled arguments

Squares reduce through the half-angle forms of §11.6, and
the results are printed in the `sin(x) * cos(x)` form:

```text
> intg(sin(x)^2,x)[exato] <closed> -1/2 * sin(x) * cos(x) + 1/2 * x + C

> intg(cos(x)^2,x)[exato] <closed> 1/2 * sin(x) * cos(x) + 1/2 * x + C

> intg(sin(x)*cos(x),x)[exato] <closed> 1/2 * sin(x)^2 + C

> intg(2*sin(x)*cos(x),x)[exato] <closed> sin(x)^2 + C

> intg(sin(2*x),x)[exato] <closed> -1/2 * cos(2 * x) + C

> intg(cos(2*x),x)[exato] <closed> 1/2 * sin(2 * x) + C

> intg(tan(2*x),x)[exato] <closed> -1/2 * log(abs(cos(2 * x))) + C
condicoes:
nonzero(cos(2 * x))

> intg(sec(x)^2,x)[exato] <closed> tan(x) + C
condicoes:
nonzero(cos(x))

> intg(csc(x)^2,x)[exato] <closed> -cos(x) * sin(x)^(-1) + C
condicoes:
nonzero(sin(x))

> intg(sech(x)^2,x)[exato] <closed> tanh(x) + C

> intg(tan(x)^2,x)[exato] <closed> -x + tan(x) + C
condicoes:
nonzero(cos(x))
```

The hyperbolic squares have the opposite sign pattern, as
the Pythagorean identity requires:

```text
> intg(sinh(x)^2,x)[exato] <closed> 1/2 * sinh(x) * cosh(x) - 1/2 * x + C

> intg(cosh(x)^2,x)[exato] <closed> 1/2 * sinh(x) * cosh(x) + 1/2 * x + C

> intg(sinh(x)*cosh(x),x)[exato] <closed> 1/2 * sinh(x)^2 + C

> intg(sinh(2*x),x)[exato] <closed> 1/2 * cosh(2 * x) + C

> intg(cosh(2*x),x)[exato] <closed> 1/2 * sinh(2 * x) + C

> intg(tanh(x)^2,x)[exato] <closed> x - tanh(x) + C
```

`intg(sin(x)^2, x)` has `+ 1/2 * x` and
`intg(sinh(x)^2, x)` has `- 1/2 * x`, because
`1 - cos(2*x)` and `cosh(2*x) - 1` integrate with opposite
signs. The reader who checks the square integrals by
differentiating will find §11.8's results confirm them:
`diff(-1/2 * sin(x) * cos(x) + 1/2 * x, x)` is
`sin(x)^2` after the product rule and the Pythagorean
identity.

A few mixed integrals show the engine handling exponential
and polynomial factors:

```text
> intg(x*sin(x),x)[exato] <closed> -cos(x) * x + sin(x) + C

> intg(x*cos(x),x)[exato] <closed> sin(x) * x + cos(x) + C

> intg(exp(x)*sin(x),x)[exato] <closed> sin(x) * exp(x) - 1/2 * exp(x) * cos(x) - 1/2 * sin(x) * exp(x) + C
```

And the integral of `sin(x)/x` closes into the sine integral
`si`, a special function of its own chapter:

```text
> intg(sin(x)/x,x)[exato] <closed> si(x) + C
condicoes:
nonzero(x)
```

### 11.9.2 Definite integrals

Definite integrals with rational bounds evaluate for the
`sin`/`cos`/`tan`/`sec`/`sinh`/`cosh`/`tanh` examples shown
below — not for every integrand. The `cot`, `csc` and
`coth` definite integrals are refused even with rational
bounds:

```text
> intg(cot(x),x,0,1)recusado: operacao nao suportada pelo motor

> intg(csc(x),x,0,1)recusado: operacao nao suportada pelo motor

> intg(coth(x),x,0,1)recusado: operacao nao suportada pelo motor <closed_form_not_certified>
```

The canonical checks are:

```text
> intg(sin(x),x,0,pi)[exato] <closed> 2

> intg(cos(x),x,0,pi/2)[exato] <closed> 1

> intg(cos(x),x,0,2*pi)[exato] <closed> 0

> intg(sin(x),x,0,1)[exato] <closed> 1 - cos(1)

> intg(cos(x),x,0,1)[exato] <closed> sin(1)

> intg(sin(x)^2,x,0,pi)[exato] <closed> 1/2 * pi

> intg(sin(x)^2,x,0,pi/2)[exato] <closed> 1/4 * pi

> intg(sin(x),x,0,pi/2)[exato] <closed> 1

> intg(sinh(x),x,0,1)[exato] <closed> -1 + cosh(1)

> intg(cosh(x),x,0,1)[exato] <closed> sinh(1)
```

The `intg(sin(x),x,0,1)` and `intg(cos(x),x,0,1)` answers
leave `cos(1)` and `sin(1)` inert, because those values are
inert (§11.2.1). The definite integral is exact, but its
value contains an unevaluated function call. `numv` applied
to the whole integral would digitise it.

One definite integral with a symbolic bound works only if
the integration variable is a dummy distinct from the bound
variable. The engine refuses `intg(sin(x),x,0,x)`, because
the bound `x` collides with the integration variable, with
a code that names the problem:

```text
> intg(sin(x),x,0,x)recusado: operacao nao suportada pelo motor <symbolic_bounds_not_rational>

> intg(sin(u),u,0,x)[exato] <closed> 1 - cos(x)
```

The second line is the Fundamental Theorem of Calculus in
this REPL: `intg(sin(u),u,0,x) = 1 - cos(x)`, and
`diff` recovers the integrand from the indefinite form:

```text
> diff(intg(sin(x),x),x)[exato] sin(x)
```

The reader should always rename the dummy when the upper
bound is a symbol. And one definite integral that a reader
expects to work does not: `intg(tan(x),x,0,pi/4)` is refused
with no code at all:

```text
> intg(tan(x),x,0,pi/4)recusado: operacao nao suportada pelo motor
```

The indefinite `intg(tan(x),x)` works (§11.9), but the
definite version with a `pi` bound does not. The reader who
needs `intg(tan(x),x,0,pi/4) = -log(abs(cos(pi/4)))` must
evaluate the antiderivative at the bounds by hand, using
`numv(cos(pi/4))` for the decimal.

Numerical integration is a separate command, `n_integrate`,
and it is less reliable than the exact `intg` on these
integrands:

```text
> n_integrate(sin(x),x,0,pi)[aproximado] <converged> 2.00
condicoes:
aviso:goal-above-working-precision
  aviso:boundary-digitized

> n_integrate(cos(x),x,0,pi/2)recusado: operacao nao suportada pelo motor <not-supported>

> n_integrate(sin(x^2),x,0,1)[aproximado] <converged> 0.31
condicoes:
aviso:goal-above-working-precision

> n_integrate(sinh(x),x,0,1)[aproximado] <converged> 0.54
condicoes:
aviso:goal-above-working-precision
```

`n_integrate(sin(x),x,0,pi)` agrees with the exact `2`, and
`n_integrate(sin(x^2),x,0,1)` gives the Fresnel-type decimal
`0.31` for an integral whose antiderivative `intg` refused.
But `n_integrate(cos(x),x,0,pi/2)` is refused with
`<not-supported>`, even though the exact `intg` gives `1`.
Numerical integration is a fallback, not a replacement, and
its refusals do not track the exact engine's capabilities.

## 11.10 Limits, series, and numerical evaluation

The standard limits below are decided, including the
inverse-function ratios, which also tend to `1`:

```text
> lim(sin(x)/x,x,0)[exato] <exists> 1

> lim((1-cos(x))/x,x,0)[exato] <exists> 0

> lim(sin(x)^2/x,x,0)[exato] <exists> 0

> lim(sin(2*x)/x,x,0)[exato] <exists> 2

> lim((cos(x)-1)/x,x,0)[exato] <exists> 0

> lim(tan(x)/x,x,0)[exato] <exists> 1

> lim(sinh(x)/x,x,0)[exato] <exists> 1

> lim((cosh(x)-1)/x,x,0)[exato] <exists> 0

> lim(sin(x),x,0)[exato] <exists> 0

> lim(sinh(x),x,0)[exato] <exists> 0

> lim(sin(x)/sinh(x),x,0)[exato] <exists> 1

> lim(arcsin(x)/x,x,0)[exato] <exists> 1

> lim(arctan(x)/x,x,0)[exato] <exists> 1

> lim(arcsinh(x)/x,x,0)[exato] <exists> 1

> lim(arctanh(x)/x,x,0)[exato] <exists> 1
```

Pole limits are not decided: `cot`, `csc`, `tan` and `sec`
at their poles return `ausente ... <unknown>`, not a value
or a refusal:

```text
> lim(cot(x),x,0)ausente: o motor nao produziu resultado matematico <unknown>

> lim(csc(x),x,0)ausente: o motor nao produziu resultado matematico <unknown>

> lim(tan(x),x,pi/2)ausente: o motor nao produziu resultado matematico <unknown>

> lim(sec(x),x,pi/2)ausente: o motor nao produziu resultado matematico <unknown>

> lim(coth(x),x,0)ausente: o motor nao produziu resultado matematico <unknown>
```

The hyperbolic limits mirror the circular ones: `sinh(x)/x`
and `sin(x)/x` both tend to `1`, and `(cosh(x)-1)/x` tends
to `0` just as `(1-cos(x))/x` does. The last line,
`sin(x)/sinh(x)`, tends to `1` because both functions are
asymptotically `x` near `0`.

`numv` is the numerical evaluation layer, and §11.2.1 and
§11.4.1 showed its `condicoes:` reporting. A few more
values, to complete the picture of what digitises:

```text
> numv(sin(1))[aproximado] 0.841471 ± 0.000001

> numv(cos(1))[aproximado] 0.540302 ± 0.000001

> numv(tan(1))[aproximado] 1.557408 ± 0.000001

> numv(sec(pi/6))[aproximado] <machine-approximation> 1.154701 ± 0.000001
condicoes:
metodo:potencia_inteira_iterada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.3e-15

> numv(csc(pi/6))[aproximado] <machine-approximation> 2.000000 ± 0.000001
condicoes:
metodo:potencia_inteira_iterada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.8e-15

> numv(arcsin(1))[aproximado] 1.570796 ± 0.000001

> numv(arccosh(3))[aproximado] 1.762747 ± 0.000001
```

The `potencia_inteira_iterada` method tag on `sec` and `csc`
reflects that they are evaluated by unfolding to a power of
a digitised `cos` or `sin`, not by a direct digitisation.
The tag is a window into the engine's method, and it is
reported only when a method and error bound are being
claimed.

### 11.10.1 Taylor series

`taylor(f, x, x0, n)` gives the power series about `x0` to
order `n`. For the trig and hyperbolic functions at `0`,
the series are the textbook ones, printed with the
remainder as `O(x^n)`:

```text
> taylor(sin(x),x,0,5)[exato] x - 1/6 * x^3 + O(x^5)

> taylor(cos(x),x,0,6)[exato] 1 - 1/2 * x^2 + 1/24 * x^4 + O(x^6)

> taylor(tan(x),x,0,5)[exato] x + 1/3 * x^3 + O(x^5)

> taylor(sinh(x),x,0,5)[exato] x + 1/6 * x^3 + O(x^5)

> taylor(cosh(x),x,0,6)[exato] 1 + 1/2 * x^2 + 1/24 * x^4 + O(x^6)

> taylor(tanh(x),x,0,5)[exato] x - 1/3 * x^3 + O(x^5)

> taylor(arcsin(x),x,0,5)[exato] x + 1/6 * x^3 + O(x^5)

> taylor(arctan(x),x,0,5)[exato] x - 1/3 * x^3 + O(x^5)

> taylor(cot(x),x,0,5)[exato] x^(-1) - 1/3 * x - 1/45 * x^3 + O(x^5)

> taylor(sec(x),x,0,6)[exato] 1 + 1/2 * x^2 + 5/24 * x^4 + O(x^6)

> taylor(csc(x),x,0,5)[exato] x^(-1) + 1/6 * x + 7/360 * x^3 + O(x^5)

> taylor(coth(x),x,0,5)[exato] x^(-1) + 1/3 * x - 1/45 * x^3 + O(x^5)

> taylor(sech(x),x,0,6)[exato] 1 - 1/2 * x^2 + 5/24 * x^4 + O(x^6)

> taylor(csch(x),x,0,5)[exato] x^(-1) - 1/6 * x + 7/360 * x^3 + O(x^5)

> taylor(arcsinh(x),x,0,5)[exato] x - 1/6 * x^3 + O(x^5)

> taylor(arctanh(x),x,0,5)[exato] x + 1/3 * x^3 + O(x^5)

> taylor(arccosh(x),x,0,5)ausente: o motor nao produziu resultado matematico
```

The sign pattern is the whole story of this section:
`sinh` has `+ 1/6 * x^3` where `sin` has `- 1/6 * x^3`;
`tanh` has `- 1/3 * x^3` where `tan` has `+ 1/3 * x^3`;
`arcsin` has `+ 1/6 * x^3` where `arctan` has `- 1/3 * x^3`.
The series of `cos` and `cosh` are identical at this order,
as they must be, since `cos(x) = cosh(ix)` in the complex
sense and the even Taylor coefficients agree. The order
parameter controls which terms appear: `taylor(sin(x),x,0,5)`
stops at `x^3` with remainder `O(x^5)`, because the `x^5`
term itself would be the next odd term. A reader who wants
the `x^5` coefficient must ask for order `6` or higher —
order `6` gives `x - 1/6 * x^3 + 1/120 * x^5 + O(x^6)`.
The reciprocal series above start with `x^(-1)` where the
function has a pole at `0`, and `taylor(arccosh(x),x,0,5)`
is `ausente`, as shown.

## 11.11 Solving trigonometric equations

`sin`, `cos` and `tan` equations are solved by `solve`, and
the answers come in three grades. The first grade is
`<complete>`: the engine claims a complete solution set,
parameterised by an integer `k`:

```text
> solve(sin(x)==1/2,x)[exato] <complete> resultados:
1) x=1/6 * pi + 2 * pi * k
2) x=5/6 * pi + 2 * pi * k
condicoes:
integer(k)

> solve(cos(x)==0,x)[exato] <complete> resultados:
1) x=1/2 * pi + 2 * pi * k
2) x=-1/2 * pi + 2 * pi * k
condicoes:
integer(k)

> solve(tan(x)==1,x)[exato] <complete> x=1/4 * pi + pi * k
condicoes:
integer(k)

> solve(sin(x)==1,x)[exato] <complete> x=1/2 * pi + 2 * pi * k
condicoes:
integer(k)

> solve(cos(x)==1/2,x)[exato] <complete> resultados:
1) x=1/3 * pi + 2 * pi * k
2) x=-1/3 * pi + 2 * pi * k
condicoes:
integer(k)

> solve(sin(x)==0,x)[exato] <complete> resultados:
1) x=2 * pi * k
2) x=pi + 2 * pi * k
condicoes:
integer(k)

> solve(sin(x)==-1,x)[exato] <complete> x=-1/2 * pi + 2 * pi * k
condicoes:
integer(k)

> solve(sin(x)==-1/2,x)[exato] <complete> resultados:
1) x=-1/6 * pi + 2 * pi * k
2) x=7/6 * pi + 2 * pi * k
condicoes:
integer(k)

> solve(cos(x)==-1,x)[exato] <complete> x=pi + 2 * pi * k
condicoes:
integer(k)

> solve(cos(x)==-1/2,x)[exato] <complete> resultados:
1) x=2/3 * pi + 2 * pi * k
2) x=-2/3 * pi + 2 * pi * k
condicoes:
integer(k)

> solve(tan(x)==0,x)[exato] <complete> x=pi * k
condicoes:
integer(k)

> solve(tan(x)==-1,x)[exato] <complete> x=-1/4 * pi + pi * k
condicoes:
integer(k)

> solve(tan(x)==2,x)[exato] <complete> x=arctan(2) + pi * k
condicoes:
integer(k)
```

The second grade is `<branch-limited>`: the engine gives a
solution in terms of `arcsin` or `arccos` of the right-hand
side, and marks the status `[estado-desconhecido]` — the
state is unknown, because the branch depends on whether the
right-hand side is in `[-1, 1]`. `solve(cos(x)==sqrt(2)/2, x)`
is branch-limited even though the textbook answer is
`±pi/4`, because the engine does not evaluate
`arccos(sqrt(2)/2)` (§11.3.1):

```text
> solve(sin(x)==a,x)[estado-desconhecido] <branch-limited> resultados:
1) x=arcsin(a) + 2 * pi * k
2) x=2 * pi * k + pi - arcsin(a)
condicoes:
integer(k)

> solve(cos(x)==pi/2,x)[estado-desconhecido] <branch-limited> resultados:
1) x=arccos(1/2 * pi) + 2 * pi * k
2) x=-arccos(1/2 * pi) + 2 * pi * k
condicoes:
integer(k)

> solve(cos(x)==sqrt(2)/2,x)[estado-desconhecido] <branch-limited> resultados:
1) x=arccos(2^(-1/2)) + 2 * pi * k
2) x=-arccos(2^(-1/2)) + 2 * pi * k
condicoes:
integer(k)

> solve(cos(x)==2*pi,x)[estado-desconhecido] <branch-limited> resultados:
1) x=arccos(2 * pi) + 2 * pi * k
2) x=-arccos(2 * pi) + 2 * pi * k
condicoes:
integer(k)

> solve(tan(x)==a,x)[estado-desconhecido] <branch-limited> x=arctan(a) + pi * k
condicoes:
integer(k)
```

The third grade is the empty set, proved:

```text
> solve(sin(x)==2,x)[exato] <complete> sem solucoes (conjunto vazio provado)

> solve(2*sin(x)==3,x)[exato] <complete> sem solucoes (conjunto vazio provado)
```

`sin(x) = 2` has no solution, and the engine proves it
rather than returning a branch-limited form with
`arcsin(2)`. This is the one place in the chapter where the
domain `|sin(x)| <= 1` is enforced as a mathematical fact,
and it is enforced by `solve`, not by evaluation. The
contrast with §11.3.2, where `arcsin(2)` is inert, is
sharp: evaluation is lazy about domains, solving is not.

One equation is only partially solved, and the engine says
so:

```text
> solve(2*x*cos(x)==0,x)[estado-desconhecido] <unknown> x=0
```

The answer `x=0` is one solution; the zeros of `cos(x)` are
not listed. `<unknown>` is the engine declining to claim
completeness. The reader should not read `x=0` as the
complete solution set.

The reciprocal and hyperbolic equations are mostly outside
the solved classes. `sec(x)==1` and `cosh(x)==1` return a
single `<unknown>` solution, `x=0`, without claiming
completeness; `csc`, `cot` and `sinh`/`cosh` equations are
refused:

```text
> solve(sec(x)==1,x)[estado-desconhecido] <unknown> x=0

> solve(csc(x)==1,x)recusado: operacao nao suportada pelo motor

> solve(cot(x)==1,x)recusado: operacao nao suportada pelo motor

> solve(sinh(x)==1,x)recusado: operacao nao suportada pelo motor <transcendental_unsolved>

> solve(cosh(x)==1,x)[estado-desconhecido] <unknown> x=0
```

And inequalities are refused outright:

```text
> solve(sin(x)>0,x)recusado: operacao nao suportada pelo motor <non_polynomial_inequality>
```

The engine solves polynomial equations and a limited class
of trig equations. It does not solve trig inequalities.
The condition `sin(x) > 0` is a statement about intervals,
and the engine has no interval output for it. A reader who
needs `sin(x) > 0` must reason about the sign chart by hand,
using the zeros found by `solve(sin(x)==0, x)`.

## 11.12 Refusals and absent names, collected

The refusals in this chapter fall into five groups, and
keeping them apart is the difference between reading the
REPL correctly and misreading it.

1. **Unknown names.** A name outside the catalog is a
   parse error, `erro[nome-desconhecido]`, with a
   suggestion. `cot(x)` is not among them — it unfolds to
   `cos(x) * sin(x)^(-1)` (§11.1). The absent names in this
   chapter are:

```text
> sen(x)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'sin'?
> asin(x)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'sin'?
> acos(x)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'cos'?
> atan(x)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'tan'?
> arsinh(1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'arcsinh'?
> arcosh(2)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'arccosh'?
> artanh(1/2)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'arctanh'?
> asinh(1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'sinh'?
> acosh(2)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'cosh'?
> atanh(1/2)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'tanh'?
> cotan(x)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'tan'?
> cosec(x)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'cos'?
> sinhh(x)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'sinh'?
```

   Two other absent spellings fail differently, as
   *unknown user functions* — the engine treats them as
   names a user might have declared, and suggests declaring
   them:

```text
> coseno(x)erro[nome-desconhecido] coluna 1: unknown user function 'coseno': declare it first with 'NAME = function(v)' (or pass dep/var to dsolve: 'dsolve(eq, y, x)')

> tg(x)erro[nome-desconhecido] coluna 1: unknown user function 'tg': declare it first with 'NAME = function(v)' (or pass dep/var to dsolve: 'dsolve(eq, y, x)')

> secante(x)erro[nome-desconhecido] coluna 1: unknown user function 'secante': declare it first with 'NAME = function(v)' (or pass dep/var to dsolve: 'dsolve(eq, y, x)')
```

   The difference between the two error wordings is an
   implementation detail of the parser; both mean the name
   is not in the catalog. The Portuguese word *sen* (sine in
   Portuguese) is not accepted, even though the program's
   own messages are in Portuguese: the catalog is in English
   spellings only.

2. **Arity.** A call with the wrong number of arguments is
   refused before evaluation:

```text
> sin()erro[aridade] coluna 5: function call needs at least one argument

> sinh()erro[aridade] coluna 6: function call needs at least one argument

> sin(x,y)recusado: entrada invalida para esta operacao <fn_arity_invalid>
```

   `arcsin` alone, with no parentheses, prints back as the
   bare symbol `arcsin` — a reminder that a bare name is an
   expression, not a call:

```text
> arcsin[exato] arcsin
```

3. **Poles under `numv`.** Exact mode prints poles inert
   (`tan(pi/2)`, `sec(pi/2)`, `csch(0)`, `coth(0)`); `numv`
   refuses them, with codes that name the cause:

```text
> numv(tan(pi/2))recusado: operacao nao suportada pelo motor <transcendent_not_digitized>

> numv(sec(pi/2))recusado: operacao nao suportada pelo motor <denominator_near_zero>

> numv(csc(0))recusado: operacao nao suportada pelo motor <denominator_near_zero>

> numv(csch(0))recusado: operacao nao suportada pelo motor <denominator_near_zero>

> numv(coth(0))recusado: operacao nao suportada pelo motor <denominator_near_zero>

> numv(arctanh(1))recusado: operacao nao suportada pelo motor <magnitude_outside_double>
```

   `numv(csc(0))` is refused but `numv(sec(0))` is
   `1.000000 ± 0.000001`, because `csc` has a pole at `0` and `sec`
   does not. The refusal is about the argument, not the
   family.

4. **Missing primitives.** `intg` refuses integrands for
   which it has no verified primitive, `diff` refuses
   order `0`, and `intg` refuses symbolic bounds that
   collide with the integration variable:

```text
> intg(csch(x),x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(arctanh(x),x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(coth(x)^2,x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(sin(x^2),x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(sin(x),x,0,x)recusado: operacao nao suportada pelo motor <symbolic_bounds_not_rational>

> intg(tan(x),x,0,pi/4)recusado: operacao nao suportada pelo motor

> diff(sin(x),x,0)recusado: entrada invalida para esta operacao <diff_order_not_positive_int>
```

5. **Unsupported operations.** Solving trig inequalities
   and numerically integrating `cos` over a `pi` bound are
   refused with codes that name the operation:

```text
> solve(sin(x)>0,x)recusado: operacao nao suportada pelo motor <non_polynomial_inequality>

> n_integrate(cos(x),x,0,pi/2)recusado: operacao nao suportada pelo motor <not-supported>
```

A refusal is never a value. In particular, `<no_verified_primitive>`
does not mean the integral diverges or does not exist, and
`recusado` does not mean the expression is wrong. The
engine is reporting the boundary of its verified table,
and the reader's job is to work around it — rename the
dummy variable, use `numv` for a decimal, or differentiate
a candidate antiderivative by hand — rather than to assume
the mathematics fails.

## Quick reference

| Command | Evaluated | Inert | Refused / absent |
|---|---|---|---|
| `sin`, `cos`, `tan` | `sin(0)`, `sin(pi/2)`, `sin(pi/6)`, `cos(pi/3)`, `tan(pi/4)`, `tan(pi)` | `sin(1)`, `sin(pi/4)`, `cos(pi/6)`, `sin(-x)` | `sin()` (arity), `sin(x,y)` (arity) |
| `sec`, `csc` | unfold to `cos(x)^(-1)`, `sin(x)^(-1)` | `sec(pi/2)`, `csc(pi/2)` (unfolded, unevaluated) | `numv(sec(pi/2))`, `numv(csc(0))`: `denominator_near_zero` |
| `cot` | unfold to `cos(x) * sin(x)^(-1)`; `cot(pi/2) = 0` | `cot(0)` (unfolded to `0^(-1)`) | `numv(cot(0))` is a pole refusal |
| `arcsin`, `arccos` | `arcsin(0)`, `arcsin(±1)`, `arcsin(±1/2)`, `arccos(±1/2)`, `arccos(0)` | `arcsin(2)`, `arccos(2)`, `arcsin(1/3)`, `arcsin(sqrt(2)/2)` | `numv` out of domain: complex principal branch |
| `arctan` | `arctan(0)`, `arctan(±1)` | `arctan(2)`, `arctan(1/2)`, `arctan(x)` | — |
| `sinh`, `cosh`, `tanh` | `sinh(0)`, `cosh(0)`, `tanh(0)` | `sinh(1)`, `cosh(1)`, `tanh(pi/2)`, `sinh(-x)` | — |
| `coth`, `sech`, `csch` | unfold to `cosh/sinh`, `cosh^(-1)`, `sinh^(-1)` | `coth(1)`, `sech(0)`, `csch(0)` (unfolded) | `numv(csch(0))`, `numv(coth(0))`: `denominator_near_zero` |
| `arcsinh`, `arccosh`, `arctanh` | `arcsinh(0)`, `arctanh(0)` | `arcsinh(1)`, `arccosh(1)`, `arccosh(2)`, `arctanh(1/2)` | `numv(arctanh(1))`: `magnitude_outside_double` |
| `treduce` | `sin(x)^2+cos(x)^2 = 1`, `cosh(x)^2-sinh(x)^2 = 1` | `sec(x)^2-tan(x)^2`, `1+tan(x)^2` | — |
| `texp` | `sin(x+y)`, `cos(x+y)`, `sinh(x+y)`, `cosh(x+y)`, doubling | `sin(x/2)` (normalised only) | — |
| `diff` | all six circular, all six hyperbolic, all six inverses | `diff(coth(x),x)` (unsimplified), `diff(sin(x)^2+cos(x)^2,x)` (unsimplified) | `diff(f,x,0)`: `diff_order_not_positive_int` |
| `intg` | `sin`, `cos`, `tan`, `cot`, `sec`, `csc`, `sinh`, `cosh`, `tanh`, `coth`, `sech`, all circular inverses, `arcsinh`, `arccosh` | — | `intg(csch(x),x)`, `intg(arctanh(x),x)`, `intg(coth(x)^2,x)`: `no_verified_primitive`; definite `cot`/`csc`/`coth`: refused |
| `solve` | `sin(x)==1/2`, `cos(x)==0`, `tan(x)==1` (`<complete>`); `sin(x)==2` (empty, proved) | `sin(x)==a` (`<branch-limited>`) | `solve(sin(x)>0,x)`: `non_polynomial_inequality` |
| `lim`, `taylor`, `numv` | `lim(sin(x)/x) = 1`, `taylor(sin(x),x,0,5)`, `numv(sin(1))` | — | `n_integrate(cos(x),x,0,pi/2)`: `not-supported` |

## Summary

- The catalog contains `sin`, `cos`, `tan`, `sec`, `csc`,
  `cot`, `arcsin`, `arccos`, `arctan`, and the hyperbolic
  `sinh`, `cosh`, `tanh`, `coth`, `sech`, `csch`,
  `arcsinh`, `arccosh`, `arctanh`. It does **not** contain
  `sen`, `asin`, `acos`, `atan`, `arsinh`, `arcosh`,
  `artanh`, `asinh`, `acosh`, `atanh`, `tg`, or `coseno`.
  `sec`, `csc` and `cot` unfold to reciprocals and
  quotients; `coth`, `sech` and `csch` unfold to
  `cosh/sinh` and reciprocals.
- Exact evaluation is sparse and asymmetric: `sin(pi/2) = 1`,
  `sin(pi/6) = 1/2`, `cos(pi/3) = 1/2`, `tan(pi/4) = 1`
  evaluate, but `sin(pi/4)`, `cos(pi/6)`, `sin(pi/3)` and
  `tan(pi/3)` are inert. The `pi/12` `sin`/`cos` values do
  evaluate, in radical form. `sinh(1)`, `cosh(1)` and
  `tanh(1)` are inert; only the value at `0` evaluates.
  There is no `sqrt(2)/2` spelling in exact output.
  `numv` supplies the decimals,
  with a `condicoes:` block when a digitisation method and
  error bound are reported.
- `arcsin` and `arccos` evaluate on a few rational
  arguments; `arctan` only at `0` and `±1`. The hyperbolic
  inverses evaluate only at `0` (for `arcsinh` and
  `arctanh`); `arccosh(1)` is inert. Out-of-domain
  arguments (`arcsin(2)`, `arccosh(0)`, `arctanh(2)`) are
  inert in exact mode and digitise to complex principal
  branch values under `numv`; `arctanh(1)` is refused under
  `numv`. The only place a domain is enforced exactly is
  `solve`: `sin(x) = 2` is proved to have no solutions.
- `treduce` proves `sin(x)^2+cos(x)^2 = 1` and
  `cosh(x)^2-sinh(x)^2 = 1`, and reduces squares to
  half-angle forms (`sin(x)^2 = 1/2*(1 - cos(2*x))`),
  but it does not prove the `sec`/`tan` or `tanh`/`sech`
  reciprocal identities. `texp` expands sums, differences
  (printing `cos(-y)`, `sin(-y)`) and the `2*x`/`3*x`
  multiples, without collecting duplicated terms, and does
  not give a half-angle formula for `sin(x/2)`; multiples
  of `4` and above are normalised only.
- `diff` gives the textbook derivatives, printed in
  unfolded form (`tan` to `cos(x)^(-2)`, `coth` to an
  unsimplified product-rule expression, `diff(sin(x)^2+cos(x)^2,x)`
  unsimplified to `0`). `intg` closes the six circular
  functions, all six hyperbolic functions except `csch`,
  and all inverses except `arctanh`, with `condicoes:`
  blocks at poles. Definite integrals with rational bounds
  evaluate for the `sin`/`cos`/`tan`/`sec`/`sinh`/`cosh`/
  `tanh` examples shown, but not for `cot`, `csc` or
  `coth`; `intg(sin(x),x,0,x)` is refused and
  `intg(sin(u),u,0,x) = 1 - cos(x)` is the way around it.
- `lim(sin(x)/x) = lim(sinh(x)/x) = lim(tan(x)/x) = 1`,
  `lim((1-cos(x))/x) = lim((cosh(x)-1)/x) = 0`, and the
  Taylor series at `0` have the familiar sign pattern
  (`sin` vs `sinh`, `tan` vs `tanh`). `solve` gives
  `<complete>` sets for notable right-hand sides,
  `<branch-limited>` `arcsin`/`arccos` forms for general
  ones, and refuses trig inequalities.
