# Chapter 10 — Special Functions

> *The symmath REPL (`smu_adapter`) — REPL syntax only. Every example in this
> chapter was captured by running the existing binary
> (`printf '...' | timeout 10 ./build/ui/smu_adapter`); nothing was built
> and no C++ API is used anywhere in this chapter.*

---

Special functions are the functions whose values are not decided by
arithmetic. `2+3` is `5` because addition says so; `gamma(5)` is `24`
because a factorial pattern says so, and `zeta(2)` is `pi^2/6` because
an infinite series sums to that closed form. The REPL treats such
functions with unusual honesty. It evaluates a special function only
when it has a verified closed form for the argument in front of it.
Otherwise it prints the call back, unchanged, as an *inert* expression
— a promise that the symbol is there, with its argument simplified,
and that no value has been claimed. Otherwise still, it refuses, or
reports that it produced no result at all. Three different outcomes
for three different kinds of "I do not know", and the whole chapter
is about telling them apart.

The families in this chapter are:

| Family | REPL spellings that work | Spellings that do **not** work |
|---|---|---|
| Gamma and polygamma | `gamma`, `polygamma` | `digamma`, `psi` |
| Beta | `beta` | — |
| Zeta | `zeta`, `zeta_deriv` | — |
| Harmonic | `harmonic`, `harmonic_number` | — |
| Binomial | `binomial` | — |
| Error functions | `erf`, `erfi` | `erfc` |
| Bessel | `besselj`, `bessely` | `BesselJ`, `BesselY` |
| Sine/cosine/exponential integrals | `si`, `ci`, `ei` | `Si`, `Ci`, `Ei` |
| Lambert W | `W`, `Wm1` | — |
| Hypergeometric | `hypergeometric_2f1` | — |
| Fibonacci | — | `fib`, `fibonacci` |
| Sign, floor, absolute value | `sign`, `floor`, `abs` | `ceiling`, `ceil` |

The right-hand column is not pedantry. Several of the missing names
are the names most textbooks use first — `digamma`, `erfc`, `fib`,
`ceiling` — and every one of them fails in the same way, before any
mathematics happens. A chapter that quietly substituted the
working spelling would mislead a reader who typed the textbook
name. So the absences are documented first, in §10.1, and each
family section states, in its own words, what to type instead.

The starting point is the usual banner and prompt:

```text
sm-ui 0.1 (rev a358a6d8) | nucleo C99 puro | catalogo confirmado: 174 funcs, 3 consts | digite ':help'

> :helpcomandos por familia (catalogo confirmado):
  algebraica: simplify expand factor together apart cancel texp treduce numv
  calculo:    diff(f,x[,n]) intg(f,x[,a,b]) lim(f,x,a) taylor(f,x,x0,n)
  equacoes:   eq(l,r) solve(eq,x) solve([eq1,..],[x,y])
  ...
  avaliacao:  eval(e); linha isolada tambem avalia; 
lhs == rhs decide equivalencia
funcoes: sin cos tan exp log gamma abs arcsin arccos arctan ln sinh cosh tanh coth sech csch erf floor sign   |   operador: D(f,x[,n]) derivada formal
...
```

Two things to notice. First, `:help` is *not* a complete index of
the catalog: its `funcoes:` line mentions `gamma`, `erf`, `floor`
and `sign`, but `zeta`, `besselj`, `W`, `si` and the rest of this
chapter are not printed there, even though all of them work. The
banner's claim — `catalogo confirmado: 174 funcs` — is the authority
for what exists, not the help text. Second, a bare line is
evaluated, exactly as in Chapter 2, and `eval(...)` and
`simplify(...)` give the same `[exato]` answer for the special
functions that evaluate at all:

```text
> gamma(5)[exato] 24

> eval(gamma(5))[exato] 24

> simplify(gamma(5))[exato] 24

> eval(zeta(2))[exato] 1/6 * pi^2

> simplify(zeta(2))[exato] 1/6 * pi^2

> eval(besselj(0,0))[exato] besselj(0,0)
```

The third line of that block is the chapter in miniature: `gamma`
and `zeta` collapse to closed forms, `besselj` does not — even at
`(0, 0)`, where the answer is mathematically `1`. The value `1` is
only reached through `numv`, in §10.10.

## 10.1 Three outcomes: evaluated, inert, and refused

Every special-function call ends in one of three states, and the
state is visible in the output line itself.

### 10.1.1 Evaluated: a closed form replaces the call

```text
> gamma(5)[exato] 24

> zeta(2)[exato] 1/6 * pi^2

> beta(1/2,1/2)[exato] pi

> harmonic(2)[exato] 3/2

> binomial(10,3)[exato] 120

> erf(0)[exato] 0

> W(e)[exato] 1
```

The `[exato]` tag says the value is exact — an integer, a rational,
a multiple of `pi`, a power of `pi`. The call has disappeared; what
remains can be used in further exact arithmetic. This is the only
outcome that may be quoted as a theorem about the function.

### 10.1.2 Inert: the call comes back, simplified inside

```text
> gamma(x)[exato] gamma(x)

> zeta(3)[exato] zeta(3)

> besselj(0,0)[exato] besselj(0,0)

> hypergeometric_2f1(1,2,3,1/2)[exato] hypergeometric_2f1(1,2,3,1/2)

> W(1)[exato] W(1)
```

Inert is not an error and it is not an approximation. The argument
has still been simplified — `Wm1(-0.5)` comes back as `Wm1(-1/2)`,
`harmonic(x)` comes back as `harmonic_number(x)` (§10.7) — but the
function itself is left standing. An inert answer can be
differentiated, integrated, or limited *as an expression* (see
§10.16), and it can be fed to `numv`, which is where most inert
values eventually get their decimal. What an inert answer must
never be quoted as is a value: `besselj(0,0)[exato] besselj(0,0)`
does not say `1`, and `zeta(3)[exato] zeta(3)` does not say
`1.202057`. Those decimals belong to `numv` (§10.1.4).

Inert is also the REPL's answer at a pole. The task of this chapter
includes the pole cases `gamma(-1)` and `zeta(1)`, and the captured
behaviour is *inert, not refused and not infinite*:

```text
> gamma(-1)[exato] gamma(-1)

> gamma(0)[exato] gamma(0)

> gamma(-2)[exato] gamma(-2)

> zeta(1)[exato] zeta(1)
```

Mathematically both functions have poles there. The REPL does not
print `+infinity`, does not print a refusal, and does not print a
decimal. It leaves the singular call standing. The refusal arrives
only when a decimal is demanded (§10.1.4): `numv(gamma(-1))` and
`numv(zeta(1))` both produce `ausente`. The distinction matters
because it is a design statement: exact evaluation never invents a
value at a singularity, and numeric evaluation never invents one
either — it just reports, in its own vocabulary, that it produced
none.

### 10.1.3 Refused and unknown: three different spellings

A name that is not in the catalog fails *before* evaluation, with a
parse error that names the column and, often, a suggestion:

```text
> digamma(1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'gamma'?

> erfc(1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'erf'?

> fib(5)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'fix'?

> ceiling(3/2)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> BesselJ(0,0)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'besselj'?
```

The suggestions are sometimes useful (`digamma` → `gamma`,
`BesselJ` → `besselj`) and sometimes a trap (`fib` → `fix`, which
is the differential-equation constant-fixer of Chapter 9, not a
Fibonacci function). Note that names are case-sensitive: the
catalog's `besselj`, `si`, `ci`, `ei` are lowercase, and the
capitalised `BesselJ(0,0)`, `Si(1)`, `Ci(1)`, `Ei(1)` are all
`nome-desconhecido`. The error inside a larger expression reports
the inner column:

```text
> numv(erfc(1))erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products (erf)

> eval(fib(5))erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products (fix)
```

A name that *is* in the catalog can still be refused by an
operation, and a refusal is a different line entirely:

```text
> numv(zeta_deriv(2))recusado: operacao nao suportada pelo motor

> numv(hypergeometric_2f1(1,2,3,1/2))recusado: operacao nao suportada pelo motor

> numv(W(-1/e))recusado: operacao nao suportada pelo motor <transcendent_not_digitized>
```

And a third spelling, `ausente`, means the engine produced no
mathematical result at all — it is not a refusal of the operation
in general, but a report that this argument yielded nothing:

```text
> numv(gamma(-1))ausente: o motor nao produziu resultado matematico

> numv(zeta(1))ausente: o motor nao produziu resultado matematico

> numv(ei(0))ausente: o motor nao produziu resultado matematico
```

The Portuguese status words — `recusado`, `ausente`, `erro[...]`,
`condicoes` — are quoted verbatim throughout this chapter, as in
the earlier chapters. They are part of the answer, not decoration:
`recusado` says "this operation is not supported here", `ausente`
says "no result was produced", and `erro[nome-desconhecido]` says
"the name itself was never recognised". A reader who collapses all
three into "error" will misdiagnose every absence in this chapter.

### 10.1.4 `numv`: the decimal, on request only

`numv(expr)` is the only door to a decimal value. It is never
applied automatically, and its answers wear `[aproximado]`, never
`[exato]`:

```text
> numv(gamma(1/2))[aproximado] 1.772454 ± 0.000001

> numv(zeta(2))[aproximado] 1.644934 ± 0.000001

> numv(zeta(3))[aproximado] 1.202057 ± 0.000001

> numv(erf(1))[aproximado] 0.842701 ± 0.000001

> numv(si(1))[aproximado] 0.946083 ± 0.000001

> numv(W(1))[aproximado] 0.567143 ± 0.000001
```

Some `numv` answers are bare six-decimal values, as above. Others
arrive with a `<machine-approximation>` tag and a `condicoes:`
block stating the method, the requested and effective precision,
the rounding mode, and an error bound:

```text
> numv(besselj(0,0))[aproximado] <machine-approximation> 1.000000 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=4.4e-16
```

```text
> numv(beta(2,3))[aproximado] <machine-approximation> 0.083333 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.9e-17
```

Read the `condicoes:` block as part of the answer: `numv` is
promising a value accurate to about fifteen significant digits,
not asserting an exact equality. The two presentations — bare
`value ± 0.000001` and `<machine-approximation>` with `condicoes:`
— both occur for special functions, with no simple rule visible
in the captured sessions separating them; what is stable is the
`[aproximado]` tag and the `± 0.000001` tolerance for real
values (complex values keep a `~` on each component, as in
§11.3.2). A `numv` answer is a measurement, not a theorem, and
it should be quoted with its tolerance.

Finally, exact rational printing. Some exact answers print as
fractions and some as exact terminating decimals, but never as
a rounded display: `beta(2,3)` is `1/12`, `harmonic(4)` is
`25/12`, `zeta(-1)` is `-1/12`, and `harmonic(6)` is `49/20`
printed as `2.45` (see §10.7). The examples below are all exact:

```text
> beta(2,3)[exato] 1/12

> harmonic(3)[exato] 11/6

> harmonic(4)[exato] 25/12

> zeta(-1)[exato] -1/12

> zeta(-3)[exato] 1/120

> zeta(-5)[exato] -1/252
```

The last line is exact as printed: `zeta(-5)` is `-1/252`, not a
rounded `-0.00`. `numv` is the authority for a six-decimal
approximation in this chapter, not a correction of the exact
printout:

```text
> numv(zeta(-3))[aproximado] 0.008333 ± 0.000001

> numv(zeta(-5))[aproximado] -0.003968 ± 0.000001

> numv(harmonic(3))[aproximado] 1.833333 ± 0.000001

> numv(beta(2,3))[aproximado] <machine-approximation> 0.083333 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.9e-17
```

So: exact closed forms and exact rational printouts may be
trusted as printed — a decimal such as `2.45` for `49/20` is an
exact terminating value, not a two-decimal display; inert calls
are not values at all. Use `numv` when a six-decimal
approximation is wanted. With those rules in hand, the families
can be read at face value.

Session bindings work as usual, and the binding is substituted
before evaluation:

```text
> x=5[exato] 5

> gamma(x)[exato] 24

> numv(gamma(x))[aproximado] 24.000000 ± 0.000001
```

## 10.2 Gamma: `gamma(z)`

`gamma(z)` generalises the factorial: `gamma(n) = (n-1)!` for
positive integers, and `gamma(1/2) = pi^(1/2)`. The positive
integers and half-integers are the closed-form territory; the
non-negative integers are evaluated up to `20` (see below):

```text
> gamma(1)[exato] 1

> gamma(2)[exato] 1

> gamma(3)[exato] 2

> gamma(4)[exato] 6

> gamma(5)[exato] 24

> gamma(6)[exato] 120

> gamma(7)[exato] 720

> gamma(8)[exato] 5040

> gamma(9)[exato] 40320

> gamma(10)[exato] 362880

> gamma(20)[exato] 121645100408832000

> gamma(21)[exato] gamma(21)
```

The integer range stops at `20`: `gamma(21)`, `gamma(25)` and
`gamma(30)` are inert, not factorials. `numv` has its own,
earlier limit — `numv(gamma(16))` gives a decimal, but from
`n = 17` onward `numv(gamma(n))` returns the
`<numeric-fora-de-range>` outcome, even though
`gamma(17)` and `gamma(20)` evaluate exactly:

```text
> numv(gamma(16))[aproximado] 1307674368000.000000 ± 0.000001

> numv(gamma(17))[aproximado] <numeric-fora-de-range>

> numv(gamma(20))[aproximado] <numeric-fora-de-range>
```

The half-integers follow the recurrence through `pi^(1/2)`:

```text
> gamma(1/2)[exato] pi^(1/2)

> gamma(3/2)[exato] 1/2 * pi^(1/2)

> gamma(5/2)[exato] 3/4 * pi^(1/2)

> gamma(-1/2)[exato] -2 * pi^(1/2)

> gamma(-3/2)[exato] 4/3 * pi^(1/2)
```

A decimal literal argument is converted to the exact rational it
denotes before evaluation, so `gamma(2.5)` is the same call as
`gamma(5/2)`:

```text
> gamma(2.5)[exato] 3/4 * pi^(1/2)
```

Negative half-integers evaluate because the recurrence steps
through them; negative integers do not, because they are poles.
The boundary is sharp and worth memorizing:

```text
> gamma(-1)[exato] gamma(-1)

> gamma(-2)[exato] gamma(-2)

> gamma(-3)[exato] gamma(-3)

> gamma(-1/2)[exato] -2 * pi^(1/2)

> gamma(-3/2)[exato] 4/3 * pi^(1/2)
```

The pole values are inert in exact mode and `ausente` in numeric
mode:

```text
> numv(gamma(0))ausente: o motor nao produziu resultado matematico

> numv(gamma(-1))ausente: o motor nao produziu resultado matematico
```

The quarter-integers are the other edge of the closed-form
territory. `gamma(1/4)` stays inert, and `numv` supplies the
decimal; `gamma(-1/4)` is reduced by the recurrence to a form
involving the inert `gamma(3/4)`:

```text
> gamma(1/4)[exato] gamma(1/4)

> numv(gamma(1/4))[aproximado] 3.625610 ± 0.000001

> gamma(-1/4)[exato] -4 * gamma(3/4)

> numv(gamma(-1/4))[aproximado] -4.901667 ± 0.000001
```

Note the pattern: the engine rewrites `gamma(-1/4)` into a
*relation* between two values, one of which it cannot evaluate
exactly, rather than printing a decimal. That is the inert
philosophy again — a true statement, no invented value.

A symbolic argument stays inert, and infinities are not special
cases:

```text
> gamma(x)[exato] gamma(x)

> gamma(inf)[exato] gamma(+infinity)

> gamma(-inf)[exato] gamma(-infinity)

> numv(gamma(inf))recusado: operacao nao suportada pelo motor
```

## 10.3 Digamma and polygamma: `polygamma(n, z)` — and the missing `digamma`

There is no `digamma` function in this REPL. The digamma function
is `polygamma(0, z)`, and the name `digamma` itself is a parse
error:

```text
> digamma(1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'gamma'?

> digamma(x)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'gamma'?

> psi(1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'si'?
```

The alias `psi` is not recognised either. Anyone following
Chapter 7, where `polygamma(0, x)` is called the digamma function,
should type `polygamma(0, x)` here and read the same meaning.

The first polygamma values at positive integers are closed forms
involving the Euler–Mascheroni constant, printed as the symbol
`gamma` — the same spelling as the gamma *function*, here used
for the constant:

```text
> gamma[exato] gamma

> polygamma(0,1)[exato] -gamma

> polygamma(0,2)[exato] 1 - gamma

> polygamma(0,3)[exato] 3/2 - gamma

> polygamma(1,1)[exato] 1/6 * pi^2

> polygamma(1,1/2)[exato] 1/2 * pi^2
```

The `polygamma(1, 1)` line is the first trigamma value, and it
is exactly `zeta(2)` (§10.5): $\psi'(1) = \sum_{k \ge 1} k^{-2} = \zeta(2)$,
not twice it. The half-integer
case `polygamma(0, 1/2)` stays inert, but `numv` evaluates it:

```text
> polygamma(0,1/2)[exato] polygamma(0,1/2)

> numv(polygamma(0,1/2))[aproximado] <machine-approximation> -1.963510 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.1e-14
```

Odd orders at integers and half-integers do evaluate in
closed form, while even orders $> 0$ stay inert in exact mode
(generic and symbolic arguments are inert too):

```text
> polygamma(1,2)[exato] 1/6 * pi^2 - 1

> polygamma(1,3)[exato] 1/6 * pi^2 - 5/4

> polygamma(3,1)[exato] 1/15 * pi^4

> polygamma(3,1/2)[exato] pi^4

> polygamma(5,1)[exato] 8/63 * pi^6

> polygamma(2,1)[exato] polygamma(2,1)

> polygamma(4,1)[exato] polygamma(4,1)

> polygamma(6,1)[exato] polygamma(6,1)
```

The inert cases are available through `numv`:

```text
> polygamma(2,1)[exato] polygamma(2,1)

> numv(polygamma(2,1))[aproximado] <machine-approximation> -2.404114 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=13
  arredondamento:ieee754-round-nearest
  erro_acotado:max=4.8e-14

> numv(polygamma(1,2))[aproximado] <machine-approximation> 0.644934 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=13
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.3e-14

> numv(polygamma(0,1))[aproximado] <machine-approximation> -0.577216 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=5.6e-15
```

The last line is the digamma at `1`, i.e. the negative of the
Euler–Mascheroni constant, matching the exact form `-gamma`.

The second argument `0` is a pole for every order, and negative
orders stay inert:

```text
> polygamma(0,0)[exato] polygamma(0,0)

> polygamma(1,0)[exato] polygamma(1,0)

> polygamma(-1,1)[exato] polygamma(-1,1)

> polygamma(1,x)[exato] polygamma(1,x)

> numv(polygamma(0,0))recusado: operacao nao suportada pelo motor

> numv(polygamma(1,0))recusado: operacao nao suportada pelo motor
```

## 10.4 Beta: `beta(a, b)`

`beta(a, b)` is the integral whose closed forms come from gamma
values. The REPL evaluates some pairs to closed forms, some to
exact rationals such as `1/12` and `1/60` (§10.1.4), and leaves
the rest inert:

```text
> beta(1,1)[exato] 1

> beta(1/2,1/2)[exato] pi

> beta(2,3)[exato] 1/12

> beta(2,2)[exato] 1/6

> beta(3,4)[exato] 1/60
```

Those rational answers are exact values, not decimals.
`numv` gives a six-decimal approximation, with the
`<machine-approximation>` block:

```text
> numv(beta(2,3))[aproximado] <machine-approximation> 0.083333 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.9e-17

> numv(beta(1/2,1/2))[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=3.6e-15

> numv(beta(3,4))[aproximado] <machine-approximation> 0.016667 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=3.7e-18
```

The half-integer pair `beta(1/2, 3/2)` is inert in exact mode
although its value is `pi/2`; `numv` supplies the decimal:

```text
> beta(1/2,3/2)[exato] beta(1/2,3/2)

> numv(beta(1/2,3/2))[aproximado] <machine-approximation> 1.570796 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.2e-15
```

The boundary of the domain is drawn inertly. Arguments `0` or
negative integers, and infinities, produce no closed form:

```text
> beta(0,1)[exato] beta(0,1)

> beta(1,0)[exato] beta(1,0)

> beta(-1,2)[exato] beta(-1,2)

> beta(x,y)[exato] beta(x,y)

> beta(2,inf)[exato] beta(2,+infinity)

> numv(beta(2,inf))recusado: operacao nao suportada pelo motor
```

## 10.5 Zeta: `zeta(s)`

`zeta(s)` is the Riemann zeta function. The even positive
integers are the celebrated closed forms, the odd positive
integers are inert, and the even non-positive integers are
exact ($\zeta(0) = -1/2$, and $\zeta(-2k) = 0$ for $k \ge 1$).
The odd negative integers are exact rationals too (§10.1.4):

```text
> zeta(2)[exato] 1/6 * pi^2

> zeta(4)[exato] 1/90 * pi^4

> zeta(6)[exato] 1/945 * pi^6

> zeta(3)[exato] zeta(3)

> zeta(5)[exato] zeta(5)

> zeta(0)[exato] -1/2

> zeta(-2)[exato] 0

> zeta(-1)[exato] -1/12

> zeta(-4)[exato] 0

> zeta(-6)[exato] 0
```

The odd negative integers print exactly as rationals —
`zeta(-1)` is `-1/12`, `zeta(-3)` is `1/120`, and `zeta(-5)` is
`-1/252` — and `numv` gives their six-decimal approximations:

```text
> zeta(-3)[exato] 1/120

> zeta(-5)[exato] -1/252

> numv(zeta(-3))[aproximado] 0.008333 ± 0.000001

> numv(zeta(-5))[aproximado] -0.003968 ± 0.000001

> numv(zeta(-1))[aproximado] -0.083333 ± 0.000001

> numv(zeta(3))[aproximado] 1.202057 ± 0.000001

> numv(zeta(6))[aproximado] 1.017343 ± 0.000001
```

The pole at `1` is inert in exact mode and `ausente` in numeric
mode — the same treatment as `gamma`'s poles:

```text
> zeta(1)[exato] zeta(1)

> numv(zeta(1))ausente: o motor nao produziu resultado matematico
```

Half-integers and symbols are inert, infinities are inert, and
`numv` handles the finite half-integer:

```text
> zeta(1/2)[exato] zeta(1/2)

> numv(zeta(1/2))[aproximado] -1.460355 ± 0.000001

> zeta(x)[exato] zeta(x)

> zeta(inf)[exato] zeta(+infinity)

> zeta(-inf)[exato] zeta(-infinity)
```

## 10.6 Zeta derivative: `zeta_deriv`

`zeta_deriv` is the derivative of `zeta`. In exact mode it is
inert: every captured call, with every argument, comes back
unchanged. The one-argument form is the
derivative at the point, evaluated at the first derivative
order:

```text
> zeta_deriv(2)[exato] zeta_deriv(2)

> zeta_deriv(3)[exato] zeta_deriv(3)

> zeta_deriv(0)[exato] zeta_deriv(0)

> zeta_deriv(1)[exato] zeta_deriv(1)

> zeta_deriv(-1)[exato] zeta_deriv(-1)

> zeta_deriv(x)[exato] zeta_deriv(x)
```

`numv` refuses all one-argument calls:

```text
> numv(zeta_deriv(2))recusado: operacao nao suportada pelo motor

> numv(zeta_deriv(3))recusado: operacao nao suportada pelo motor

> numv(zeta_deriv(1))recusado: operacao nao suportada pelo motor
```

The two-argument form `zeta_deriv(n, x)` — order `n`, point `x` —
is what `diff` produces when it differentiates `zeta`:

```text
> diff(zeta(x),x)[exato] zeta_deriv(1,x)

> zeta_deriv(1,x)[exato] zeta_deriv(1,x)

> zeta_deriv(2,x)[exato] zeta_deriv(2,x)

> numv(zeta_deriv(1,x))recusado: operacao nao suportada pelo motor <symbol_not_bound>
```

But `numv` *does* digitise two-argument calls at numeric points
away from the pole at $x = 1$ — the one-argument and symbolic
forms above are the refusals, not the whole story:

```text
> numv(zeta_deriv(1,2))[aproximado] <machine-approximation> -0.937548 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=13
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.8e-14

> numv(zeta_deriv(1,3))[aproximado] <machine-approximation> -0.198126 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=13
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.7e-14

> numv(zeta_deriv(2,2))[aproximado] <machine-approximation> 1.989280 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=9
  arredondamento:ieee754-round-nearest
  erro_acotado:max=3.0e-10

> numv(zeta_deriv(1,1/2))[aproximado] <machine-approximation> -3.922646 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=13
  arredondamento:ieee754-round-nearest
  erro_acotado:max=7.0e-14

> numv(zeta_deriv(1,1))recusado: operacao nao suportada pelo motor
```

So `zeta_deriv` is inert in exact mode — it names the derivative
of `zeta` exactly as `diff` found it — but a decimal for, say,
`zeta'(2)` is obtainable after all, via `numv(zeta_deriv(1,2))`
above. The pole case `numv(zeta_deriv(1,1))` is refused.

## 10.7 Harmonic numbers: `harmonic` and `harmonic_number`

The harmonic number `H_n` is the sum `1 + 1/2 + ... + 1/n`. Two
spellings are accepted, and they are the same function: `harmonic`
is the input alias, and the canonical printed form is
`harmonic_number`:

```text
> harmonic(4)[exato] 25/12

> harmonic_number(4)[exato] 25/12

> harmonic(x)[exato] harmonic_number(x)

> harmonic_number(x)[exato] harmonic_number(x)

> harmonic(1/2)[exato] harmonic_number(1/2)

> numv(harmonic(1/2))[aproximado] 0.613706 ± 0.000001

> numv(harmonic_number(1/2))[aproximado] 0.613706 ± 0.000001
```

Small integer values come back sometimes as fractions and
sometimes as exact terminating decimals — `harmonic(6)` is
`49/20`, printed as `2.45` — the same exact-rational printing
as `beta` and `zeta(-1)`:

```text
> harmonic(0)[exato] 0

> harmonic(1)[exato] 1

> harmonic(2)[exato] 3/2

> harmonic(3)[exato] 11/6

> harmonic(4)[exato] 25/12

> harmonic(5)[exato] 137/60

> harmonic(6)[exato] 2.45

> harmonic(7)[exato] 363/140

> harmonic(10)[exato] 7381/2520

> harmonic(20)[exato] 55835135/15519504

> harmonic(21)[exato] harmonic_number(21)
```

The exact range stops at $n \le 20$: `harmonic(21)`
through `harmonic(31)` (and beyond) are inert as
`harmonic_number(n)`, although `numv` still works above the
cutoff:

```text
> numv(harmonic(21))[aproximado] 3.645359 ± 0.000001
```

The rationals `3/2` and `49/20` are exact and may be used as
such — the latter is printed as `2.45`, an exact terminating
decimal, not a display rounding. `numv` gives six-decimal
approximations for all of them:

```text
> numv(harmonic(10))[aproximado] 2.928968 ± 0.000001

> numv(harmonic(3))[aproximado] 1.833333 ± 0.000001

> numv(harmonic(20))[aproximado] 3.597740 ± 0.000001

> numv(harmonic(0))[aproximado] 0.000000 ± 0.000001
```

Half-integer harmonic numbers are inert in exact mode and
available through `numv`, and negative integers are inert with
`numv` producing no result:

```text
> harmonic(3/2)[exato] harmonic_number(3/2)

> numv(harmonic(3/2))[aproximado] 1.280372 ± 0.000001

> harmonic(-1)[exato] harmonic_number(-1)

> harmonic(-2)[exato] harmonic_number(-2)

> numv(harmonic(-1))ausente: o motor nao produziu resultado matematico

> numv(harmonic(-2))ausente: o motor nao produziu resultado matematico
```

## 10.8 Binomial: `binomial(n, k)`

`binomial(n, k)` evaluates exactly for non-negative integers with
`0 <= k <= n`, and stays inert otherwise:

```text
> binomial(4,0)[exato] 1

> binomial(4,4)[exato] 1

> binomial(5,2)[exato] 10

> binomial(6,3)[exato] 20

> binomial(10,3)[exato] 120

> binomial(10,10)[exato] 1

> binomial(20,10)[exato] 184756

> binomial(0,0)[exato] 1
```

Out of range, fractional, negative, or symbolic arguments are
inert — the REPL does not extend `binomial` to the generalised
binomial coefficient, and `numv` refuses the extension:

```text
> binomial(5,6)[exato] binomial(5,6)

> binomial(5,-1)[exato] binomial(5,-1)

> binomial(1/2,2)[exato] binomial(1/2,2)

> binomial(x,y)[exato] binomial(x,y)

> binomial(-1,2)[exato] binomial(-1,2)

> binomial(10,11)[exato] binomial(10,11)

> numv(binomial(1/2,2))recusado: operacao nao suportada pelo motor

> numv(binomial(5,6))recusado: operacao nao suportada pelo motor

> numv(binomial(-1,2))recusado: operacao nao suportada pelo motor
```

For a small in-range call `numv` works, with the
`<machine-approximation>` block:

```text
> numv(binomial(10,3))[aproximado] <machine-approximation> 120.000000 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.7e-14
```

Very large in-range calls do not return a decimal at all —
`numv(binomial(100,50))` is `<numeric-fora-de-range>`, even
though exact `binomial(100,50)` evaluates:

```text
> numv(binomial(100,50))[aproximado] <machine-approximation> <numeric-fora-de-range>
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.2e+13

> binomial(100,50)[exato] 100891344545564193334812497256
```

## 10.9 Error functions: `erf`, `erfi`, and the missing `erfc`

`erf` and `erfi` are the error function and its imaginary
argument. Only the value at `0` and the limits at infinity are
closed forms; every finite non-zero argument is inert in exact
mode:

```text
> erf(0)[exato] 0

> erf(1)[exato] erf(1)

> erf(-1)[exato] erf(-1)

> erf(2)[exato] erf(2)

> erf(x)[exato] erf(x)

> erf(inf)[exato] 1

> erf(-inf)[exato] -1

> erfi(0)[exato] 0

> erfi(1)[exato] erfi(1)

> erfi(-1)[exato] erfi(-1)

> erfi(x)[exato] erfi(x)
```

`numv` evaluates both functions, with the familiar oddness —
`erf` and `erfi` are odd, so the negative arguments return the
negated decimals:

```text
> numv(erf(1))[aproximado] 0.842701 ± 0.000001

> numv(erf(-1))[aproximado] -0.842701 ± 0.000001

> numv(erf(2))[aproximado] 0.995322 ± 0.000001

> numv(erf(0))[aproximado] 0.000000 ± 0.000001

> numv(erfi(1))[aproximado] 1.650426 ± 0.000001

> numv(erfi(-1))[aproximado] -1.650426 ± 0.000001

> numv(erfi(2))[aproximado] 18.564802 ± 0.000001

> numv(erfi(0))[aproximado] 0.000000 ± 0.000001
```

There is no `erfc` — the complementary error function — in the
catalog:

```text
> erfc(1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'erf'?

> numv(erfc(1))erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products (erf)
```

The remedy is the identity `erfc(x) = 1 - erf(x)`, written out
with `erf`. In exact mode the expression stays inert, but `numv`
evaluates the combination:

```text
> 1-erf(1)[exato] 1 - erf(1)

> numv(1-erf(1))[aproximado] 0.157299 ± 0.000001

> numv(1-erf(0))[aproximado] 1.000000 ± 0.000001
```

So in this REPL `erfc` is not a function but a habit: type
`1 - erf(x)` and let `numv` do the work. The derivative and the
integral of `erf` are, however, handled exactly (§10.16), so
`erf` itself is a first-class citizen even though `erfc` is not.

## 10.10 Bessel functions: `besselj` and `bessely`

The Bessel functions `besselj(n, x)` and `bessely(n, x)` are one
of the most inert families in the chapter (in exact mode): no
captured call — not even
`besselj(0, 0)` — evaluates in exact mode.

```text
> besselj(0,0)[exato] besselj(0,0)

> besselj(1,0)[exato] besselj(1,0)

> besselj(2,0)[exato] besselj(2,0)

> besselj(0,1)[exato] besselj(0,1)

> besselj(1,1)[exato] besselj(1,1)

> besselj(0,x)[exato] besselj(0,x)

> besselj(x,y)[exato] besselj(x,y)

> bessely(0,1)[exato] bessely(0,1)

> bessely(1,1)[exato] bessely(1,1)

> bessely(0,x)[exato] bessely(0,x)

> bessely(x,y)[exato] bessely(x,y)
```

The capitalised spellings are not recognised:

```text
> BesselJ(0,0)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'besselj'?

> BesselY(0,1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'besselj'?
```

The capitalised spellings do occur in the REPL as *output* —
`dsolve` prints `BesselJ`/`BesselY` families (Chapter 9,
§9.5.2 and §9.3.8) — but they are parse errors as *input*,
as above; the input/output asymmetry is real.

All of the values come from `numv`, and they arrive with the
`<machine-approximation>` block. The headline value
`besselj(0, 0) = 1` is a `numv` value, not an exact one:

```text
> numv(besselj(0,0))[aproximado] <machine-approximation> 1.000000 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=4.4e-16

> numv(besselj(0,1))[aproximado] <machine-approximation> 0.765198 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=3.9e-16

> numv(besselj(1,1))[aproximado] <machine-approximation> 0.440051 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=3.2e-16

> numv(besselj(2,0))[aproximado] <machine-approximation> 0.000000 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=0
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.2e-16

> numv(besselj(1/2,1))[aproximado] <machine-approximation> 0.671397 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=7.0e-16

> numv(besselj(0,-1))[aproximado] <machine-approximation> 0.765198 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=3.9e-16
```

Note that `besselj(0, -1)` returns the same decimal as
`besselj(0, 1)`: `J_0` is an even function. And `besselj(2, 0)`
returns `0.000000 ± 0.000001`, correctly, with `efetiva=0` in the
precision line — the one case where the effective precision is
reported as zero, because the value is exactly zero in the
machine computation.

For `bessely` the values are signed, and the singular case
`bessely(0, 0)` is refused:

```text
> numv(bessely(0,1))[aproximado] <machine-approximation> 0.088257 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.4e-16

> numv(bessely(1,1))[aproximado] <machine-approximation> -0.781213 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=4.0e-16

> numv(bessely(1/2,1))[aproximado] <machine-approximation> -0.431099 ± 0.000001
condicoes:
metodo:folha_digitada_2arg
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=6.5e-16

> numv(bessely(0,0))recusado: operacao nao suportada pelo motor
```

`bessely(0, 0)` is inert in exact mode and refused in numeric
mode — the pole of `Y_0` at the origin, reported in the same
`recusado` spelling as `zeta_deriv`'s refusal, not as
`ausente`.

## 10.11 Sine, cosine, and exponential integrals: `si`, `ci`, `ei`

The integral functions are spelled lowercase: `si`, `ci`, `ei`.
The capitalised `Si`, `Ci`, `Ei` are parse errors:

```text
> Si(1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> Ci(1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> Ei(1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products
```

Exact evaluation is almost entirely inert. Besides `si(0)`,
the five direct infinities below evaluate exactly; `ci(0)`,
`ei(0)` and `ci(-inf)` stay inert — the engine does not use
the logarithmic singularity of `ci` and `ei` at the origin to
decide anything:

```text
> si(0)[exato] 0

> si(1)[exato] si(1)

> si(pi)[exato] si(pi)

> si(x)[exato] si(x)

> si(-1)[exato] si(-1)

> ci(0)[exato] ci(0)

> ci(1)[exato] ci(1)

> ci(x)[exato] ci(x)

> ci(pi)[exato] ci(pi)

> ei(0)[exato] ei(0)

> ei(1)[exato] ei(1)

> ei(-1)[exato] ei(-1)

> ei(x)[exato] ei(x)

> si(inf)[exato] 1/2 * pi

> si(-inf)[exato] -1/2 * pi

> ci(inf)[exato] 0

> ci(-inf)[exato] ci(-infinity)

> ei(inf)[exato] +infinity

> ei(-inf)[exato] 0
```

`numv` evaluates `si` and `ei` at finite non-zero arguments, and
`ci` except at the singular and negative cases captured:

```text
> numv(si(1))[aproximado] 0.946083 ± 0.000001

> numv(si(-1))[aproximado] -0.946083 ± 0.000001

> numv(si(2))[aproximado] 1.605413 ± 0.000001

> numv(si(pi))[aproximado] <machine-approximation> 1.851937 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=5.3e-16

> numv(ci(1))[aproximado] 0.337404 ± 0.000001

> numv(ci(2))[aproximado] 0.422981 ± 0.000001

> numv(ei(1))[aproximado] 1.895118 ± 0.000001

> numv(ei(-1))[aproximado] -0.219384 ± 0.000001

> numv(ei(2))[aproximado] 4.954234 ± 0.000001

> numv(ei(-2))[aproximado] -0.048901 ± 0.000001
```

The failures are at the singularities, in the two spellings:

```text
> numv(ei(0))ausente: o motor nao produziu resultado matematico

> numv(ci(0))ausente: o motor nao produziu resultado matematico

> numv(ci(-1))ausente: o motor nao produziu resultado matematico
```

The derivatives of all three are elementary and exact (§10.16),
and the limits at infinity behave as the definitions suggest:
`si` tends to `pi/2`, `ei` diverges to `+infinity`, and `ci` is
left `ausente` — the engine does not produce a limit for `ci`
at `0` or at infinity:

```text
> lim(si(x),x,inf)[exato] <exists> 1/2 * pi

> lim(si(x),x,-inf)[exato] <exists> -1/2 * pi

> lim(si(x),x,0)[exato] <exists> 0

> lim(ei(x),x,inf)[exato] <exists> +infinity

> lim(ei(x),x,-inf)[exato] <exists> 0

> lim(ci(x),x,0)ausente: o motor nao produziu resultado matematico <unknown>

> lim(ci(x),x,inf)ausente: o motor nao produziu resultado matematico <unknown>
```

## 10.12 Lambert W: `W` and `Wm1`

`W` is the principal branch of the Lambert W function and `Wm1`
is the lower branch. The special values are closed forms; most
arguments are inert:

```text
> W(0)[exato] 0

> W(e)[exato] 1

> W(-1/e)[exato] -1

> W(1)[exato] W(1)

> W(2)[exato] W(2)

> W(-1)[exato] W(-1)

> W(x)[exato] W(x)

> Wm1(-1/e)[exato] -1

> Wm1(0)[exato] Wm1(0)

> Wm1(-0.5)[exato] Wm1(-1/2)

> Wm1(-1)[exato] Wm1(-1)

> Wm1(x)[exato] Wm1(x)

> Wm1(1)[exato] Wm1(1)
```

Note `Wm1(-0.5)`: the decimal input is converted to the exact
rational `-1/2` and the call stays inert, while `Wm1(-1/e)`
collapses to `-1` because `-1/e` is exactly the branch point.
The same conversion appears in `W(1/e)`, which comes back as
`W(e^(-1))`:

```text
> W(1/e)[exato] W(e^(-1))

> numv(W(1/e))[aproximado] <machine-approximation> 0.278465 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.2e-16
```

`numv` evaluates `W` on its principal branch for the arguments
captured, with the bare `value ± 0.000001` presentation:

```text
> numv(W(1))[aproximado] 0.567143 ± 0.000001

> numv(W(2))[aproximado] 0.852606 ± 0.000001

> numv(W(10))[aproximado] 1.745528 ± 0.000001

> numv(W(0))[aproximado] 0.000000 ± 0.000001

> numv(W(e))[aproximado] <machine-approximation> 1.000000 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.5e-16
```

The branch point and the below-branch domain are where `numv`
stops. The behaviour is subtler than a simple refusal: the exact
value at the branch point is found, but `numv` refuses to
re-derive it, while a value just inside the lower branch's
domain is computed:

```text
> numv(W(-1/e))recusado: operacao nao suportada pelo motor <transcendent_not_digitized>

> numv(Wm1(-1/e))recusado: operacao nao suportada pelo motor <transcendent_not_digitized>

> Wm1(-0.2)[exato] Wm1(-1/5)

> numv(Wm1(-0.2))[aproximado] -2.542641 ± 0.000001

> numv(Wm1(-0.5))ausente: o motor nao produziu resultado matematico

> numv(Wm1(0))ausente: o motor nao produziu resultado matematico

> numv(W(-1/2))ausente: o motor nao produziu resultado matematico

> numv(W(-1))ausente: o motor nao produziu resultado matematico

> numv(W(-2))ausente: o motor nao produziu resultado matematico
```

So for `W`, the usable numeric territory is the principal branch
`x >= -1/e` (with the single exception of the branch point
itself, which is `recusado` rather than `ausente`), and for
`Wm1` it is the open interval between the branch point and `0`
as sampled by `-0.2`; `Wm1(0)` and `Wm1(-1/2)` are `ausente`.
The distinction between `recusado` (the value is known exactly,
but the digitisation routine declines it) and `ausente` (no
result at all) is preserved, as in §10.1.3. The derivative of `W`
is exact and useful (§10.16).

## 10.13 Hypergeometric: `hypergeometric_2f1`

`hypergeometric_2f1(a, b, c, z)` is one of the most inert functions
in the chapter (in both exact mode and under `numv`): every
captured call, including the terminating
case `a = -1`, including `z = 0` and `z = 1`, comes back
unchanged:

```text
> hypergeometric_2f1(1,2,3,1/2)[exato] hypergeometric_2f1(1,2,3,1/2)

> hypergeometric_2f1(-1,2,3,x)[exato] hypergeometric_2f1(-1,2,3,x)

> hypergeometric_2f1(1,1,2,0)[exato] hypergeometric_2f1(1,1,2,0)

> hypergeometric_2f1(1,1,2,1)[exato] hypergeometric_2f1(1,1,2,1)

> hypergeometric_2f1(1,2,3,0)[exato] hypergeometric_2f1(1,2,3,0)

> hypergeometric_2f1(1,2,3,1)[exato] hypergeometric_2f1(1,2,3,1)

> hypergeometric_2f1(1,2,3,-1)[exato] hypergeometric_2f1(1,2,3,-1)

> hypergeometric_2f1(1,2,0,1/2)[exato] hypergeometric_2f1(1,2,0,1/2)

> hypergeometric_2f1(1,1,1,1/2)[exato] hypergeometric_2f1(1,1,1,1/2)

> hypergeometric_2f1(-1,2,3,1)[exato] hypergeometric_2f1(-1,2,3,1)
```

`numv` refuses every call captured, including the ones whose
values are elementary by any textbook rule:

```text
> numv(hypergeometric_2f1(1,2,3,1/2))recusado: operacao nao suportada pelo motor

> numv(hypergeometric_2f1(1,1,2,1/2))recusado: operacao nao suportada pelo motor

> numv(hypergeometric_2f1(-1,2,3,1/2))recusado: operacao nao suportada pelo motor

> numv(hypergeometric_2f1(1,1,2,0))recusado: operacao nao suportada pelo motor
```

The function is therefore a *notation*, not a computation, in
this REPL: it can be written, simplified inside, and carried
through expressions, but it can never be reduced to a number or
a closed form by the commands of this book. Differentiation is
refused as well:

```text
> diff(hypergeometric_2f1(1,2,3,x),x)recusado: operacao nao suportada pelo motor <differentiate_absent>
```

## 10.14 Fibonacci: `fib` and `fibonacci` do not exist

The Fibonacci numbers have no REPL spelling. Both candidate
names fail at parse time:

```text
> fib(0)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'fix'?

> fib(5)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'fix'?

> fib(10)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'fix'?

> fib(x)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'fix'?

> fibonacci(10)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> numv(fib(10))erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products (fix)

> eval(fib(5))erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products (fix)
```

The suggestion `fix` is a false friend: `fix` fixes the arbitrary
constants of a `dsolve` family (Chapter 9) and has nothing to do
with Fibonacci numbers. No `numv`, `eval`, or `simplify` wrapper
rescues the name, because the failure is in the parser, before
any evaluation. This chapter therefore prints no Fibonacci
table, and a reader who needs `fib(10)` in a computation must
obtain it outside this REPL — by arithmetic, by a recurrence
written out by hand, or by a system that has the function. The
absence is recorded here so that a search of this book finds
the answer (`there is none`) instead of an implied value.

## 10.15 Sign, floor, and absolute value: `sign`, `floor`, `abs`

### 10.15.1 `sign`: the sign of a real number

`sign` evaluates for rational and integer arguments and stays
inert for symbols, infinities, and complex arguments:

```text
> sign(-2)[exato] -1

> sign(0)[exato] 0

> sign(3)[exato] 1

> sign(-1/2)[exato] -1

> sign(1/2)[exato] 1

> sign(5/2)[exato] 1

> sign(-5/2)[exato] -1

> sign(x)[exato] sign(x)

> sign(inf)[exato] sign(+infinity)

> sign(-inf)[exato] sign(-infinity)

> sign(I)[exato] sign(I)

> sign(1+I)[exato] sign(1 + I)
```

`numv` handles the real cases and refuses the complex one:

```text
> numv(sign(-2))[aproximado] <machine-approximation> -1.000000 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.2e-16

> numv(sign(I))recusado: operacao nao suportada pelo motor
```

### 10.15.2 `floor`: the greatest integer not exceeding the argument

`floor` evaluates for rational arguments, including the negative
ones where it rounds *down*, away from zero:

```text
> floor(1/2)[exato] 0

> floor(3/2)[exato] 1

> floor(5/2)[exato] 2

> floor(-1/2)[exato] -1

> floor(-3/2)[exato] -2

> floor(-5/2)[exato] -3

> floor(2)[exato] 2

> floor(0)[exato] 0

> floor(1/3)[exato] 0
```

Decimal literals are converted to rationals first, so
`floor(2.5)` is `floor(5/2)` and `floor(-2.5)` is `floor(-5/2)`:

```text
> floor(2.5)[exato] 2

> floor(-2.5)[exato] -3
```

`floor(pi)` is inert — the engine will not decide a transcendental
inequality in exact mode — but `numv` evaluates it, and
`floor(inf)` stays inert:

```text
> floor(pi)[exato] floor(pi)

> numv(floor(pi))[aproximado] <machine-approximation> 3.000000 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=6.7e-16

> floor(x)[exato] floor(x)

> floor(inf)[exato] floor(+infinity)
```

There is no ceiling function. Both spellings fail:

```text
> ceiling(3/2)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> ceil(1/2)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'ei'?
```

A ceiling value, when one is needed, must be obtained from
`floor` by arithmetic — for a non-integer `x`, the ceiling is
`floor(x) + 1` — but the REPL has no `ceiling` command to invoke,
and this chapter does not pretend otherwise. (Writing that
identity out as an `eq` check is possible, but it is a statement
about `floor`, not a ceiling function.)

### 10.15.3 `abs`: absolute value, real and complex

`abs` evaluates for integers, rationals, and complex numbers
exactly:

```text
> abs(-2)[exato] 2

> abs(2)[exato] 2

> abs(0)[exato] 0

> abs(-1/2)[exato] 1/2

> abs(5/2)[exato] 5/2

> abs(-5)[exato] 5

> abs(I)[exato] 1

> abs(1+I)[exato] 2^(1/2)

> abs(3+4*I)[exato] 5

> abs(0+2*I)[exato] 2

> abs(inf)[exato] +infinity
```

A symbolic argument stays inert, and `abs(-x)` is *not*
rewritten to `abs(x)`:

```text
> abs(x)[exato] abs(x)

> abs(-x)[exato] abs(-x)
```

`numv` reports its own method for complex arguments:

```text
> numv(abs(3+4*I))[aproximado] <machine-approximation> 5.000000 ± 0.000001
condicoes:
metodo:abs_complexo
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=3.1e-15

> numv(abs(-2))[aproximado] <machine-approximation> 2.000000 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=4.4e-16
```

None of the three functions differentiates: `diff` refuses
`abs`, `sign`, and `floor` uniformly with
`<differentiate_absent>` (§10.16), which is the correct answer
for a function that is piecewise constant or non-differentiable
at its jumps.

## 10.16 Special functions inside calculus: `diff`, `intg`, `lim`

The special functions are not sealed off from the calculus
commands. Some derivatives and integrals are exact; most are
refused by name, and the refusal names the reason.

### 10.16.1 Derivatives that exist

`erf`, `erfi`, `si`, `ci`, `ei`, `W`, `Wm1`, `zeta` and
`zeta_deriv(1, x)` have exact derivatives. `erf` and `erfi`
differentiate to the Gaussian:

```text
> diff(erf(x),x)[exato] 2 * pi^(-1/2) * exp(-x^2)

> diff(erfi(x),x)[exato] 2 * pi^(-1/2) * exp(x^2)
```

`si`, `ci`, and `ei` differentiate to the integrand of their
definitions:

```text
> diff(si(x),x)[exato] sin(x) * x^(-1)

> diff(ci(x),x)[exato] cos(x) * x^(-1)

> diff(ei(x),x)[exato] exp(x) * x^(-1)
```

`W` and `Wm1` differentiate to the standard formula in terms
of themselves, `zeta` differentiates to the two-argument
`zeta_deriv` of §10.6, and `zeta_deriv(1, x)` differentiates
to the next order:

```text
> diff(W(x),x)[exato] W(x) * x^(-1) * (1 + W(x))^(-1)

> diff(Wm1(x),x)[exato] Wm1(x) * x^(-1) * (1 + Wm1(x))^(-1)

> diff(zeta(x),x)[exato] zeta_deriv(1,x)

> diff(zeta_deriv(1,x),x)[exato] zeta_deriv(2,x)
```

### 10.16.2 Derivatives refused: `differentiate_absent`

Every other special function in this chapter refuses
differentiation with the same code:

```text
> diff(gamma(x),x)recusado: operacao nao suportada pelo motor <differentiate_absent>

> diff(polygamma(0,x),x)recusado: operacao nao suportada pelo motor <differentiate_absent>

> diff(besselj(0,x),x)recusado: operacao nao suportada pelo motor <differentiate_absent>

> diff(bessely(0,x),x)recusado: operacao nao suportada pelo motor <differentiate_absent>

> diff(harmonic(x),x)recusado: operacao nao suportada pelo motor <differentiate_absent>

> diff(binomial(x,2),x)recusado: operacao nao suportada pelo motor <differentiate_absent>

> diff(abs(x),x)recusado: operacao nao suportada pelo motor <differentiate_absent>

> diff(sign(x),x)recusado: operacao nao suportada pelo motor <differentiate_absent>

> diff(floor(x),x)recusado: operacao nao suportada pelo motor <differentiate_absent>
```

In particular, `diff(gamma(x), x)` is refused even though the
mathematical answer is `gamma(x) * polygamma(0, x)`: the engine
does not assemble that product, and the refusal is preferable to
a guessed formula. The same holds for the `gamma` derivative
through `polygamma`: neither spelling is accepted as a
differentiation target.

### 10.16.3 Integrals

`intg(erf(x), x)`, `intg(erfi(x), x)`, `intg(W(x), x)` and
`intg(Wm1(x), x)` have verified closed forms; the other
special functions refuse integration with
`<no_verified_primitive>`:

```text
> intg(erf(x),x)[exato] <closed> erf(x) * x + exp(-x^2) * pi^(-1/2) + C

> intg(erfi(x),x)[exato] <closed> erfi(x) * x - exp(x^2) * pi^(-1/2) + C

> intg(W(x),x)[exato] <closed> x * W(x)^(-1) * (1 + W(x)^2 - W(x)) + C

> intg(Wm1(x),x)[exato] <closed> x * Wm1(x)^(-1) * (1 + Wm1(x)^2 - Wm1(x)) + C

> intg(gamma(x),x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(harmonic(x),x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(besselj(0,x),x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(si(x),x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(ei(x),x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> intg(ci(x),x)recusado: operacao nao suportada pelo motor <no_verified_primitive>
```

The `intg(erf(x), x)` answer is worth reading as a check on the
whole chapter: it is an exact closed form whose only special
function is `erf` itself, and it could be verified by
differentiating it back with the formula of §10.16.1.

### 10.16.4 Limits

Limits of special functions at finite points return the
function evaluated at the point — inertly when the function is
inert — and at infinity return the known asymptotic values:

```text
> lim(erf(x),x,inf)[exato] <exists> 1

> lim(erf(x),x,0)[exato] <exists> 0

> lim(si(x),x,inf)[exato] <exists> 1/2 * pi

> lim(si(x),x,0)[exato] <exists> 0

> lim(ei(x),x,inf)[exato] <exists> +infinity

> lim(ei(x),x,-inf)[exato] <exists> 0

> lim(besselj(0,x),x,0)[exato] <exists> besselj(0,0)

> lim(harmonic(x),x,0)[exato] <exists> harmonic_number(0)

> lim(abs(x),x,0)[exato] <exists> 0

> lim(floor(x),x,0)[exato] <exists> 0

> lim(sign(x),x,0)[exato] <exists> sign(0)
```

The last line is a small warning against over-reading limits:
`lim(sign(x), x, 0)` returns `sign(0)`, which is itself `0`
when evaluated, but the limit line does not collapse it — the
limit machinery returns the function at the point and stops.
Similarly, `lim(besselj(0,x), x, 0)` returns the inert
`besselj(0,0)`, not `1`; the value `1` still belongs to
`numv` (§10.10). And `lim(ci(x), x, 0)` is `ausente` (§10.11),
because `ci` has a logarithmic singularity there and the engine
does not claim a limit.

## Quick reference

| Command | Input | Evaluated | Inert | Refused / absent |
|---|---|---|---|---|
| `gamma(z)` | positive integer $\le 20$, half-integer | `24` for `gamma(5)`; `pi^(1/2)` for `gamma(1/2)`; `121645100408832000` for `gamma(20)` | `gamma(x)`, `gamma(1/4)`, `gamma(0)`, `gamma(-1)`, `gamma(21)` | `numv(gamma(0))`, `numv(gamma(-1))`: `ausente`; `numv(gamma(n))`, $n \ge 17$: `<numeric-fora-de-range>` |
| `polygamma(n, z)` | `(0,1)`, `(0,2)`, `(0,3)`, `(1,1)`, `(1,1/2)`, odd $n$ at integers / half-integers | `-gamma`, `1 - gamma`, `3/2 - gamma`, `1/6 * pi^2`, `1/2 * pi^2`, `1/15 * pi^4` for `(3,1)` | even $n > 0$ (e.g. `polygamma(2,1)`), `polygamma(0,0)`, `polygamma(1,0)`, `polygamma(1,x)` | `numv` at `z = 0`: `recusado` |
| `beta(a, b)` | `(1,1)`, `(1/2,1/2)` closed; others exact rationals (e.g. `1/12`, `1/60`) | `1`, `pi` | `beta(1/2,3/2)`, `beta(0,1)`, `beta(-1,2)`, `beta(x,y)` | `numv(beta(2,inf))`: `recusado` |
| `zeta(s)` | even positive integers; `0`, `-2` | `1/6 * pi^2`, `1/90 * pi^4`, `-1/2`, `0` | `zeta(1)`, `zeta(3)`, `zeta(1/2)`, `zeta(x)` | `numv(zeta(1))`: `ausente` |
| `zeta_deriv` | — | never (exact mode) | every call, 1- or 2-argument | `numv` 1-arg / symbolic / pole: `recusado`; `numv` 2-arg numeric away from $x=1$: digitised (e.g. `-0.937548 ± 0.000001` for `(1,2)`) |
| `harmonic(n)` / `harmonic_number(n)` | integers $n \le 20$ | `1`, `3/2`, `49/20` exact (the last printed as `2.45`) | `harmonic_number(1/2)`, `harmonic_number(-1)`, `harmonic_number(21)` | `numv(harmonic(-1))`: `ausente` |
| `binomial(n, k)` | `0 <= k <= n`, integers | `120` for `binomial(10,3)` | `binomial(5,6)`, `binomial(1/2,2)`, `binomial(-1,2)`, `binomial(x,y)` | `numv` out of range: `recusado`; `numv(binomial(100,50))`: `<numeric-fora-de-range>` |
| `erf`, `erfi` | `0`; `±inf` for `erf` | `0`; `1`, `-1` | `erf(1)`, `erfi(1)` | `erfc`: `erro[nome-desconhecido]`; use `1 - erf(x)` |
| `besselj`, `bessely` | — | never | every call, incl. `besselj(0,0)` | `numv(bessely(0,0))`: `recusado` |
| `si`, `ci`, `ei` | `si(0)`; direct infinities `si(±inf)`, `ci(inf)`, `ei(±inf)` | `0`; `±1/2 * pi`, `0`, `+infinity`, `0` | `si(1)`, `ci(0)`, `ci(-inf)`, `ei(0)` | `numv(ei(0))`, `numv(ci(0))`: `ausente` |
| `W`, `Wm1` | `0`, `e`, `-1/e` | `0`, `1`, `-1` | `W(1)`, `Wm1(-1/2)`, `Wm1(0)` | `numv(W(-1/e))`: `recusado <transcendent_not_digitized>`; `numv(W(-1))`: `ausente` |
| `hypergeometric_2f1` | — | never | every call | `numv`: `recusado` |
| `fib`, `fibonacci`, `digamma`, `ceiling`, `ceil`, `BesselJ`, `Si` | — | — | — | `erro[nome-desconhecido]` |
| `sign`, `floor`, `abs` | rational, integer, complex for `abs` | `sign(-2) = -1`, `floor(-1/2) = -1`, `abs(3+4*I) = 5` | `sign(I)`, `floor(pi)`, `abs(x)` | `numv(sign(I))`: `recusado` |

## Summary

- A special function is *evaluated* only on a verified closed
  form, *inert* otherwise, and *refused* or `ausente` when a
  decimal is demanded at a pole or outside the digitised
  domain. Poles are inert in exact mode — `gamma(-1)` and
  `zeta(1)` are printed back, not refused and not infinite —
  and `ausente` under `numv`.
- `gamma` evaluates on positive integers up to `20` and
  half-integers (`gamma(5) = 24`, `gamma(1/2) = pi^(1/2)`),
  leaves negative integers, `1/4` and `gamma(21)` inert, and
  reduces `gamma(-1/4)` to `-4 * gamma(3/4)`; `numv(gamma(n))`
  is `<numeric-fora-de-range>` from `n = 17`.
- The digamma function is `polygamma(0, z)`; `digamma` and `psi`
  are parse errors. `polygamma` gives `-gamma`, `1 - gamma`,
  `3/2 - gamma` at `1, 2, 3`, and `pi^2/6` at `(1, 1)`.
- `beta` evaluates `beta(1/2, 1/2) = pi` exactly and other pairs
  as exact rationals (`1/12`, `1/60`, …), with `numv` for decimals.
  `zeta(2) = 1/6 * pi^2`, `zeta(4) = 1/90 * pi^4`,
  `zeta(6) = 1/945 * pi^6`; odd values and `zeta(1/2)` are
  inert until `numv`.
- `zeta_deriv` is inert in exact mode and digitises under
  `numv` only in two-argument numeric form away from the pole
  (e.g. `numv(zeta_deriv(1,2))` is `-0.937548 ± 0.000001`); one-argument and
  symbolic `numv` calls are refused. `hypergeometric_2f1`
  never evaluates and never digitises: it is notation.
  `besselj` and `bessely` never evaluate exactly —
  `besselj(0, 0) = 1` is a `numv` value, with a `condicoes:`
  block.
- `erf` and `erfi` are inert at finite non-zero arguments and
  evaluated through `numv`; `erfc` does not exist, and
  `1 - erf(x)` is the spelling. `si`, `ci`, `ei` are inert
  except `si(0) = 0` and the direct infinities
  `si(±inf)`, `ci(inf)`, `ei(±inf)`; `numv` fails at
  `ei(0)` and `ci(0)`.
- `W` evaluates at `0`, `e`, and `-1/e`; `numv(W(-1/e))` is
  `recusado` while `numv(W(-1))` is `ausente`. `Wm1` evaluates
  only at `-1/e` exactly.
- `harmonic` and `harmonic_number` are one function, exact
  only for integers $n \le 20$ (inert above, `numv` still
  works); `binomial` evaluates only for `0 <= k <= n` integers,
  and `numv(binomial(100,50))` is `<numeric-fora-de-range>`.
  `fib`, `fibonacci`, `ceiling`, and `ceil` do not exist.
- `sign`, `floor`, and `abs` evaluate exactly on rationals and
  (for `abs`) on complex numbers; `floor` rounds negative
  values down; `floor(pi)` and `sign(I)` stay inert.
- Inside calculus, `diff` is exact for `erf`, `erfi`, `si`,
  `ci`, `ei`, `W`, `Wm1`, `zeta` (producing `zeta_deriv(1, x)`)
  and `zeta_deriv(1, x)` (producing `zeta_deriv(2, x)`), and
  refused with `<differentiate_absent>` for everything else in
  this chapter. `intg` is exact for `erf`, `erfi`, `W` and
  `Wm1`.

With the three outcomes — evaluated, inert, refused — kept
apart, and with `numv` reserved for decimals, the special
functions behave exactly as the rest of the REPL does: they
answer what they have verified, they leave standing what they
have not, and they say so in the output line itself.
