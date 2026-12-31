# Chapter 2 — Exact Arithmetic: Integers and Rationals

> *The symmath REPL (`smu_adapter`) — REPL syntax only. Every example in this
> chapter was captured by running the existing binary
> (`printf '...' | timeout 10 ./build/ui/smu_adapter`); nothing was built
> and no C++ API is used anywhere in this chapter.*

---

## 2.1 How to read a session

When the REPL starts it prints a banner and a prompt:

```text
sm-ui 0.1 (rev a358a6d8) | nucleo C99 puro | catalogo confirmado: 174 funcs, 3 consts | digite ':help'

> 
```

Each line you type is echoed after the `> ` prompt, and the answer is
appended **immediately**, with no intervening space, as a marker followed
by the value:

- `[exato]` — an *exact* answer. The value is a number, a rational, a
  symbol, or an unevaluated expression. It is not an approximation.
  The label refers to the *evaluation*, and exact results are not
  rounded to two decimal places: §2.3.1 prints `1/1000` as `0.001`,
  not as `0.00`, and `1/8` as `1/8`, not as `0.13`. The engine
  computes with the exact value, and a printed fraction or decimal
  denotes that exact value:

  ```text
  > 1/1000[exato] 0.001

  > (1/1000)*1000[exato] 1
  ```

  A printed `[exato]` value is not a two-decimal approximation of
  the value: it is the exact value in fraction or decimal form
  (see §2.3.1). The answer you type next is evaluated afresh, and
  the printed form is a view of the exact result.
- `[aproximado]` — a *machine approximation*. It is only ever produced
  when you ask for it explicitly, with `numv`/`numeric` (see §2.9).

A bare line is evaluated. So is `eval(...)`, and for ordinary arithmetic
`expand(...)` and `simplify(...)` give the same `[exato]` answer:

```text
> 2+3[exato] 5

> eval(2+3)[exato] 5

> expand(2+3)[exato] 5

> simplify(2+3)[exato] 5

> 2+3*4[exato] 14

> eval(2+3*4)[exato] 14

> simplify(2+3*4)[exato] 14

> (2+3)*4[exato] 20

> eval((2+3)*4)[exato] 20
```

This chapter is about the arithmetic behind those answers: integers,
rationals, decimal literals, powers, parentheses, precedence, implicit
multiplication, the constants `pi`, `e` and `I`, and the deliberate
contrast between exact evaluation and the machine approximation
requested with `numv`.

---

## 2.2 Integers: addition, subtraction, multiplication

Integer literals, `+`, `-` and `*` behave as one expects, and results are
exact:

```text
> 2+3[exato] 5

> 3*4[exato] 12

> 10-4[exato] 6

> 5-10[exato] -5

> 5-5[exato] 0

> 1000000*1000000[exato] 1000000000000

> 123456789*987654321[exato] 121932631112635269
```

Subtraction is left-associative: `10-4-3` means `(10-4)-3`:

```text
> 10-4-3[exato] 3

> 10-(4-3)[exato] 9
```

A unary minus applies to a single factor, and repeated signs cancel:

```text
> -2/4[exato] -1/2

> --5[exato] 5

> - -5[exato] 5

> 2*-3[exato] -6

> 3--2[exato] 5

> -0[exato] 0
```

### 2.2.1 How large may an integer *literal* be?

A literal has a hard ceiling. The largest accepted literal is
`9223372036854775807`; one more is refused, with a Portuguese refusal
message and a column number:

```text
> 9223372036854775807[exato] 9223372036854775807

> 9223372036854775808recusado: entrada invalida para esta operacao <integer_fora_do_alcance> coluna 1

> 18446744073709551615recusado: entrada invalida para esta operacao <integer_fora_do_alcance> coluna 1
```

The bound applies to the magnitude, sign included in the column count:
`-9223372036854775807` is accepted, but `-9223372036854775808` is refused
at column `2` (the `-` occupies column 1):

```text
> -9223372036854775807[exato] -9223372036854775807

> -9223372036854775808recusado: entrada invalida para esta operacao <integer_fora_do_alcance> coluna 2
```

Results, however, are **not** confined to that range. Arithmetic that
produces a value beyond the literal ceiling prints it in full. The
ceiling therefore restricts what you may *type as a single literal*,
not what the REPL may *compute*:

```text
> 9223372036854775807+1[exato] 9223372036854775808

> 9223372036854775807*2[exato] 18446744073709551614

> 2^63[exato] 9223372036854775808

> 2^64[exato] 18446744073709551616

> 2^100[exato] 1267650600228229401496703205376

> 2^200[exato] 1606938044258990275541962092341162602522202993782792835301376

> 10^100[exato] 10000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
```

The same distinction applies to decimal literals (§2.4), but the rule is
stricter than "the displayed value fits". The unscaled mantissa integer
(the digits with the decimal point removed) and the power-of-ten scale
must *both* fit in a signed 64-bit integer (`int64`, at most
`9223372036854775807`); a value whose display fits can still be refused
if either part does not. For example, `9e18` is accepted and `1e19` is
refused as `<decimal_fora_do_alcance>`, and `9223372036854775807.0` is
refused even though the value itself fits, because the scaled mantissa
`92233720368547758070` does not; `0.1234567890123456789` is refused
because its scale `10^19` does not fit, while `1e-18` is accepted and
`1e-19` is refused for the same reason:

```text
> 9223372036854775807.0recusado: entrada invalida para esta operacao <decimal_fora_do_alcance> coluna 1

> 0.1234567890123456789recusado: entrada invalida para esta operacao <decimal_fora_do_alcance> coluna 1

> 1e-19recusado: entrada invalida para esta operacao <decimal_fora_do_alcance> coluna 1

> 9.223372036854775807e18[exato] 9223372036854775807

> 1e-18[exato] 1/1000000000000000000
```

The practical rule is simple: if you need a very large integer, build it
with `^` or `*` rather than typing it out.

---

## 2.3 Rationals: automatic normalization

Division of integers does **not** produce a floating-point decimal.
It produces a rational number, reduced automatically to lowest terms,
with the sign carried by the numerator. The textbook example is `2/4`:

```text
> 2/4[exato] 1/2

> 6/4[exato] 3/2

> 12/18[exato] 2/3

> 100/75[exato] 4/3

> 7/7[exato] 1

> 0/7[exato] 0

> 4/2[exato] 2

> 6/3[exato] 2
```

`12/18` reduces to `2/3` and `100/75` reduces to `4/3`; they are printed
as those reduced fractions (§2.3.1). Mixed
expressions normalize just as completely:

```text
> 1/2+1/3[exato] 5/6

> 2/4+1/4[exato] 3/4

> 1/2+1/2[exato] 1

> 1/3+1/3+1/3[exato] 1

> (1/3)*3[exato] 1

> (1/3)*6[exato] 2

> 3/6*2/6[exato] 1/6
```

The sign is normalized into the numerator, wherever it was typed:

```text
> -6/4[exato] -3/2

> 6/-4[exato] -3/2

> -2/-4[exato] 1/2

> 0/-5[exato] 0
```

`eval`, `expand` and `simplify` normalize identically:

```text
> eval(6/4)[exato] 3/2

> simplify(6/4)[exato] 3/2

> expand(6/4)[exato] 3/2

> simplify(2/4)[exato] 1/2
```

### 2.3.1 The fraction-versus-decimal display rule

Look again at the two groups above. Some rationals are printed as
fractions (`1/2`, `3/2`, `3/4`, `1/3`, `1/8`) and some as decimals
(`1/10` as `0.1`, `1/100` as `0.01`, `1/1000` as `0.001`). The
underlying value is exact in both cases; only the *printing* differs,
and there is no rounding to two decimal places: `1/3` prints as `1/3`,
not `0.33`; `1/8` prints as `1/8`, not `0.13`; `1/1000` prints as
`0.001`, not `0.00`. In the examples below, the decimal form appears
for `1/10`, `1/100`, and `1/1000`, while `1/20`, `1/25`, and `1/50`
print as fractions.

The boundary is visible directly:

```text
> 1/2[exato] 1/2

> 1/4[exato] 1/4

> 1/5[exato] 1/5

> 1/10[exato] 0.1

> 1/20[exato] 1/20

> 1/25[exato] 1/25

> 1/50[exato] 1/50

> 1/100[exato] 0.01

> 1/3[exato] 1/3

> 1/6[exato] 1/6

> 1/7[exato] 1/7

> 1/8[exato] 1/8

> 1/16[exato] 1/16

> 1/40[exato] 1/40

> 1/125[exato] 1/125

> 1/1000[exato] 0.001
```

`1/8` prints as `1/8`, not as a rounded decimal. `1/1000` prints as
`0.001` — but it is not zero. The proof is that the value is still
exact: multiply it back:

```text
> (1/1000)*1000[exato] 1

> 1e-3*1000[exato] 1

> 0.001*1000[exato] 1
```

The same is true of a decimal literal that prints as a fraction, and of
one that prints as a decimal. `0.123` prints as `0.123`, not as `0.12`,
but:

```text
> 0.123[exato] 0.123

> 0.123*1000[exato] 123

> 0.123456789*1000000000[exato] 123456789

> 2.675*1000[exato] 2675
```

**Rule of thumb:** never read an `[exato]` printout as a rounded
approximation. Read it as the exact value, printed as a reduced
fraction or, in cases such as `1/10` or `0.123`, in decimal form.
`numv` (§2.9) gives a *six-place approximation*, not the exact
expansion: it does not represent `1/3` or the finite decimal
`0.123456789` exactly. To preserve a value, keep the fraction
(`1/3`) or the original expression.

---

## 2.4 Decimal literals are exact rationals

A decimal literal such as `0.5` or `1.5` is not a binary float. It is
parsed as an exact rational, and then normalized and displayed by the
rule of §2.3.1:

```text
> 0.5[exato] 1/2

> 1.5[exato] 3/2

> 0.25[exato] 1/4

> 0.75[exato] 3/4

> 1.5*2[exato] 3

> 0.5+0.5[exato] 1

> 0.1+0.2[exato] 0.3

> 0.1*3[exato] 0.3

> 1.1+1.1[exato] 2.2

> 2.5^2[exato] 25/4
```

The famous `0.1 + 0.2` problem does not arise here: the sum is exactly
`3/10`, not `0.30000000000000004`, because no binary floating-point
value is ever involved. No rounding is involved: the examples print
exactly, as fractions or as decimals:

```text
> 0.123[exato] 0.123

> 0.123456[exato] 0.123456

> 1.23456789[exato] 123456789/100000000

> 3.14159[exato] 3.14159

> 0.125[exato] 1/8

> 0.999[exato] 0.999

> 0.005[exato] 1/200
```

Scientific notation is accepted with `e` or `E`, with an optional sign
in the exponent. The mantissa is again exact:

```text
> 1e3[exato] 1000

> 1.5e3[exato] 1500

> 1.5E-2[exato] 3/200

> 2e2[exato] 200

> 1e+3[exato] 1000

> 0e0[exato] 0

> 1e-3[exato] 0.001

> 1.5e3/1500[exato] 1

> numv(1e3)[aproximado] <machine-approximation> 1000.000000 ± 0.000001
condicoes:
metodo:folha_exata
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00
```

The `int64` mantissa-and-scale rule of §2.2.1 also governs scientific
notation: `9.223372036854775807e18` is accepted but `1e-19` is refused,
as shown there.

Two lexical traps matter. First, a decimal point needs digits on both
sides; second, an exponent needs digits after the `e`. Because of the
second rule, `2e` is *not* `2 * e` — it is a malformed number:

```text
> .5erro[sintaxe] coluna 1: unexpected character

> 5.erro[sintaxe] coluna 1: number: digits required after '.'

> 1eerro[sintaxe] coluna 1: number: digits required in exponent

> 2eerro[sintaxe] coluna 1: number: digits required in exponent

> 2e2[exato] 200
```

---

## 2.5 Parentheses and operator precedence

Parentheses override everything:

```text
> 2+3*4[exato] 14

> (2+3)*4[exato] 20

> 100/10/2[exato] 5

> 100/(10/2)[exato] 20

> 10-(4+3)[exato] 3

> 8/4/2[exato] 1

> 8/(4/2)[exato] 4
```

Without parentheses, `^` binds tightest, then `*` and `/` (left to
right), then `+` and `-` (left to right). In particular, a power binds
tighter than the division that follows it, which is why `2^1/2` is
`(2^1)/2`, not `2^(1/2)`:

```text
> 2^3*4[exato] 32

> 4*2^3[exato] 32

> 2+3/4[exato] 11/4

> 1/2^2[exato] 1/4

> 1/(2^2)[exato] 1/4

> 2^1/2[exato] 1

> 2^(1/2)[exato] 2^(1/2)
```

The exponent operator is **right-associative**: `2^3^2` means
`2^(3^2)`, not `(2^3)^2`:

```text
> 2^3^2[exato] 512

> 2^(3^2)[exato] 512

> (2^3)^2[exato] 64

> 2^2^3[exato] 256

> 3^2^2[exato] 81

> 2^10^2[exato] 1267650600228229401496703205376

> 2^(10^2)[exato] 1267650600228229401496703205376
```

A leading minus applies *after* the power, so `-2^2` is `-(2^2)`.
Parentheses are the only way to negate the base before squaring:

```text
> -2^2[exato] -4

> (-2)^2[exato] 4

> (-2)^3[exato] -8

> 2^-2[exato] 1/4

> 2^-3[exato] 1/8

> 2^--3[exato] 8
```

---

## 2.6 Powers: integer, negative, and fractional exponents

Integer exponents give exact integer or rational results:

```text
> 2^10[exato] 1024

> 2^0[exato] 1

> 0^2[exato] 0

> (-1)^2[exato] 1

> (-1)^3[exato] -1

> 2^-2[exato] 1/4

> (1/2)^2[exato] 1/4

> (2/3)^-1[exato] (2/3)^(-1)
```

One quirk worth recording: a power with exponent exactly `-1` folds
to a reciprocal for an integer base, but a non-integer base stays in
power form — see `(2/3)^-1` above:

```text
> 2^-1[exato] 1/2

> 3^-1[exato] 1/3

> 10^-1[exato] 1/10

> 10^-2[exato] 0.01
```

Fractional exponents give exact roots when the root is rational, and
leave a radical otherwise. `sqrt(...)` is the same power in disguise:

```text
> 4^(1/2)[exato] 2

> 9^(1/2)[exato] 3

> sqrt(4)[exato] 2

> sqrt(9)[exato] 3

> 2^(1/2)[exato] 2^(1/2)

> sqrt(2)[exato] 2^(1/2)

> (-1)^(1/2)[exato] I

> 0^(1/2)[exato] 0
```

`0^0` is deliberately left unevaluated in exact mode, and `0` to a
negative power is left as `0^(-1)`:

```text
> 0^0[exato] 0^0

> 0^-1[exato] 0^(-1)
```

The contrast with `numv` is instructive — see §2.9: `numv(0^0)` does
answer `1.000000 ± 0.000001`, because the machine-approximation route treats
`0^0` as the iterated-power value `1`. Exact mode refuses to commit;
`numv` commits, and says that it is an approximation.

---

## 2.7 Implicit multiplication

Multiplication may be written explicitly with `*`, or omitted
altogether by juxtaposition:

```text
> 2(3+4)[exato] 14

> (2)(3)[exato] 6

> (2+3)(4+5)[exato] 45

> 2 3[exato] 6

> 2pi[exato] 2 * pi

> pi pi[exato] pi * pi

> 2 pi[exato] 2 * pi

> 2x[exato] 2 * x

> 2 x[exato] 2 * x

> 2x^2[exato] 2 * x^2

> sin(x)cos(x)[exato] sin(x) * cos(x)

> 2sin(1)[exato] 2 * sin(1)

> sin(x)2[exato] sin(x) * 2

> (x+1)(x+2)[exato] (x + 1) * (x + 2)

> (x+1)x[exato] (x + 1) * x

> pi pi pi[exato] pi^3
```

Juxtaposition with a space also works between two ordinary symbols,
but **not** when the two are glued together**: the glued form is one
single identifier, not a product:

```text
> x y[exato] x * y

> x y z[exato] x * y * z

> xy[exato] xy

> xyz[exato] xyz

> x2[exato] x2

> pi2[exato] pi2

> 3xy[exato] 3 * xy

> 3 x y[exato] 3 * x * y
```

So `xy` names one symbol and `x y` multiplies two. The same applies to
`pi2` and `x2`: these are symbols, not `pi^2` or `x^2`.

A function name without parentheses is not a call. When a catalog
function name is followed by another atom — `sin x`, `sin 2` — it is
an arity error, not an implicit product: the function is known, and
it needs its argument in parentheses:

```text
> sin xerro[aridade] coluna 1: function needs parentheses around its argument

> sin 2erro[aridade] coluna 1: function needs parentheses around its argument

> 2^2 3[exato] 12

> x 2[exato] x * 2
```

So `2sin(1)` is `2 * sin(1)` because of the parentheses, and `sin x`
refuses instead of silently becoming `sin * x`. A bare function name
with nothing after it (`sin`, `2*sin`) still reads as a symbol, as
does `map(sin,...)`, where the name is a head, not an operand. The
sharpest trap is a symbol immediately followed by a parenthesis.
That is parsed as a *function call*, and unknown function names are
refused — a space does not save it: `x (x+1)` is refused exactly like
`x(x+1)`. Use `*` (or a parenthesis on the left, as in `(x+1)(x+2)`)
instead:

```text
> x(x+1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> x (x+1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> (x+1)(x+2)[exato] (x + 1) * (x + 2)

> x*(x+1)[exato] x * (x + 1)

> 2(x+1)[exato] 2 * (x + 1)
```

And recall from §2.4 that a digit followed by `e` begins scientific
notation, so `2e2` is `200` and `2e` is an error, not `2 * e`:

```text
> 2e2[exato] 200

> 2eerro[sintaxe] coluna 1: number: digits required in exponent

> 1e3*2[exato] 2000
```

When in doubt, write the `*`. It is always accepted, and it removes
every ambiguity above.

---

## 2.8 The constants `pi`, `e` and `I`

Bare `pi` and `e` are exact *symbols*. They are not replaced by
decimals, and expressions in them are not folded numerically:

```text
> pi[exato] pi

> e[exato] e

> pi^2[exato] pi^2

> e^2[exato] e^2

> pi+1[exato] pi + 1

> pi+pi[exato] pi + pi

> 2*pi[exato] 2 * pi

> eval(pi)[exato] pi

> eval(pi+1)[exato] pi + 1
```

The imaginary unit is capital `I`. It has an exact arithmetic rule in
this chapter that goes beyond `I^2 = -1`:

```text
> I[exato] I

> I^2[exato] -1

> I*I[exato] -1

> I+I[exato] I + I

> I^3[exato] -I

> I^4[exato] 1

> 2*I[exato] 0+2I

> I^2+1[exato] 0

> I-I[exato] 0
```

Powers cycle (`I^3 = -I`, `I^4 = 1`), a scalar multiple prints in the
`0+2I` form, and `I^2+1` and `I-I` cancel to `0`. The exception is
`I+I`, which does *not* fold and stays `I + I`.

Lower-case `i` is **not** the imaginary unit. It is an ordinary
symbol, unbound in a fresh session, and the REPL treats it
accordingly — `i^2` stays `i^2`, and `numv(i)` is refused:

```text
> i[exato] i

> i^2[exato] i^2

> i+i[exato] i + i

> numv(i)recusado: operacao nao suportada pelo motor <symbol_not_bound> dica: voce quis dizer 'I' (unidade imaginaria)?

> numv(i^2)recusado: operacao nao suportada pelo motor <symbol_not_bound> dica: voce quis dizer 'I' (unidade imaginaria)?
```

Decimal values for `pi` and `e` appear only under `numv`:

```text
> numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> numv(e)[aproximado] <machine-approximation> 2.718282 ± 0.000001
condicoes:
metodo:series_fatorial
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.4e-16
```

---

## 2.9 `numv`: the machine approximation, and its conditions

`numv(expr)` — and its alias `numeric(expr)` — is the only route to a
decimal approximation. `N(...)` is *not* a surface of this REPL and is
refused with guidance:

```text
> numeric(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> N(pi)erro[nome-desconhecido] coluna 1: use_numv_for_numeric: 'N(...)'/'N[...]' nao eh superficie da casa: use numv(expr[,digitos]) (ex.: numv(pi,50)); a forma canonica e numv (repl_evolution_spec sec.5-alt-1)
```

### 2.9.1 The short form and the full conditions block

Some `numv` answers are short — just the `[aproximado]` marker and a
six-decimal value with an explicit `± 0.000001` tolerance:

```text
> numv(sin(1))[aproximado] 0.841471 ± 0.000001

> numv(cos(1))[aproximado] 0.540302 ± 0.000001

> numv(sqrt(2))[aproximado] 1.414214 ± 0.000001

> numv(exp(1))[aproximado] 2.718282 ± 0.000001

> numv(log(2))[aproximado] 0.693147 ± 0.000001

> numv(4^(1/2))[aproximado] 2.000000 ± 0.000001
```

No simple short-versus-full criterion can be read off these examples: the
choice follows the route the engine takes, not the shape of the input
(`numv(sin(1))` is short, while `numv(sin(pi))` below is full, for the
same function). The effective precision follows the rule of §2.10 even
for values whose magnitude is at the machine-epsilon scale, such as
`numv(sin(pi))` — the printed value is `0.000000 ± 0.000001` and the effective
precision is the requested value (capped at the machine working
digits):

```text
> numv(sin(pi))[aproximado] <machine-approximation> 0.000000 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> numv(sin(pi),10)[aproximado] <machine-approximation> 0.000000 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=10;fonte:explicita;efetiva=10
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16
```

Others carry a **conditions block** (`condicoes:`) naming the route
taken and bounding the error. The block has four fields, in this order:

| Field | Meaning (as printed) |
|---|---|
| `metodo:` | the evaluation route, e.g. `machin_leibniz`, `series_fatorial`, `folha_exata`, `produto_valores_parciais`, `soma_cotas`, `potencia_inteira_iterada`, `potencia_fracionaria`, `potencia_fracionaria_principal`, `produto_complexo`, `fn_digitizada`, `trajetoria_exata_qi` |
| `precisao:` | `solicitada=<n>` (what you asked for, with `fonte:explicita` or `fonte:session` when it was explicit or set with `:precision`) and `efetiva=<n>` (what the machine actually used) |
| `arredondamento:` | always `ieee754-round-nearest` in the examples captured |
| `erro_acotado:` | `max=<bound>` — an upper bound on the absolute error of the *computed machine value*, before it is printed to six decimal places. The six-decimal display adds its own rounding of up to $5 \times 10^{-7}$: `numv(1/3)` prints `0.333333 ± 0.000001` with `erro_acotado:max=0.0e+00` (the internal value is the exact double nearest `1/3`), and `numv(pi)` prints `3.141593 ± 0.000001` whose display error is $\approx 3.46 \times 10^{-7}$, far above the `1.2e-16` bound on the internal value. The bound never promises anything about the printed text. |

Examples, one per route family:

```text
> numv(1/3)[aproximado] <machine-approximation> 0.333333 ± 0.000001
condicoes:
metodo:produto_valores_parciais
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00

> numv(2*pi)[aproximado] <machine-approximation> 6.283185 ± 0.000001
condicoes:
metodo:produto_valores_parciais
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.6e-15

> numv(2*pi+1)[aproximado] <machine-approximation> 7.283185 ± 0.000001
condicoes:
metodo:soma_cotas
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=3.3e-15

> numv(pi^2)[aproximado] <machine-approximation> 9.869604 ± 0.000001
condicoes:
metodo:potencia_inteira_iterada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=5.2e-15

> numv(2)[aproximado] <machine-approximation> 2.000000 ± 0.000001
condicoes:
metodo:folha_exata
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00

> numv(exp(pi))[aproximado] <machine-approximation> 23.140693 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=8.0e-15
```

Read `erro_acotado:max=0.0e+00` as "exact, no rounding introduced"
for the values shown here — for instance, a rational such as `1/3`
under `produto_valores_parciais`, or a decimal leaf such as `0.123`
under `folha_exata`. Large `folha_exata` integers print their
fractional part exactly, as the integer arithmetic of the
display path guarantees:

```text
> numv(999999999999)[aproximado] <machine-approximation> 999999999999.000000 ± 0.000001
condicoes:
metodo:folha_exata
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00

> numv(1000000000001)[aproximado] <machine-approximation> 1000000000001.000000 ± 0.000001
condicoes:
metodo:folha_exata
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00
```

A non-zero bound, such as
`1.2e-16` for `pi`, is the honest statement that the printed six
decimals come from a finite machine computation. The printed value
itself is always six decimal places, whatever the requested
precision (§2.10).

Two further families deserve a mention. Complex powers use the
principal branch and, unlike real `numv` results, print with a `~`
prefix on each part (a `+~...I` part):

```text
> numv((-1)^(1/2))[exato] I
condicoes:
metodo:trajetoria_exata_qi

> numv(I*I)[exato] -1
condicoes:
metodo:trajetoria_exata_qi
```

`numv` tries the argument as an exact computation first, and
only falls back to the machine when the exact trajectory does
not close. Both `numv(I*I)` and `numv((1+I)^2)` are Gaussian
integers, and both come back `[exato]` via
`trajetoria_exata_qi` — including forms whose exact result is
real, such as `I*I` (→ `-1`) and `sqrt(-1)` (→ `I`). The
machine routes below are only for arguments whose exact value
is not a Gaussian rational. When a `numv` argument reduces
exactly along a Gaussian trajectory, the answer is `[exato]`,
not `[aproximado]`, and the conditions block has only the `metodo:` line:

```text
> numv(I)[exato] I
condicoes:
metodo:trajetoria_exata_qi

> numv(3+4*I)[exato] 3 + 4 * I
condicoes:
metodo:trajetoria_exata_qi

> numv((1+I)^2)[exato] 2 * I
condicoes:
metodo:trajetoria_exata_qi
```

### 2.9.2 `numv` on symbols, and on bound names

`numv` refuses free symbols. It accepts names bound earlier in the
session with `=`:

```text
> numv(x)recusado: operacao nao suportada pelo motor <symbol_not_bound>

> numv(x+y)recusado: operacao nao suportada pelo motor <symbol_not_bound>

> a = 2[exato] 2

> numv(a)[aproximado] <machine-approximation> 2.000000 ± 0.000001
condicoes:
metodo:folha_exata
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00

> numv(a+pi)[aproximado] <machine-approximation> 5.141593 ± 0.000001
condicoes:
metodo:soma_cotas
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.3e-15
```

---

## 2.10 Precision control: `numv(expr, digits)` and `:precision`

`numv` takes an optional second argument, the requested number of
digits. It is recorded in the conditions block as
`solicitada=<n>;fonte:explicita`, but the effective precision is capped
at 15, and the printed value still has six decimal places:

```text
> numv(pi,25)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=25;fonte:explicita;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> numv(pi,15)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=15;fonte:explicita;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> numv(pi,1)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=1;fonte:explicita;efetiva=1
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> numv(1/3,10)[aproximado] <machine-approximation> 0.333333 ± 0.000001
condicoes:
metodo:produto_valores_parciais
  precisao:solicitada=10;fonte:explicita;efetiva=10
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00
```

So, in these examples: requested ≤ 15 becomes effective as requested;
requested ≥ 16 becomes effective 15, including for values at the
machine-epsilon scale such as `numv(sin(pi))` (§2.9.1).
The default, with no digits given, is
`solicitada=16` (effective 15), with **no** `fonte:` qualifier:

```text
> numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16
```

Invalid digit counts are refused, including zero, negatives, and
non-numbers:

```text
> numv(pi,0)recusado: entrada invalida para esta operacao <numv_digits_invalid>

> numv(pi,-3)recusado: entrada invalida para esta operacao <numv_digits_invalid>

> numv(pi,abc)recusado: entrada invalida para esta operacao <numv_digits_invalid>
```

A shorter `:precision` replaces a longer one exactly as a longer one
does, and `:precision off` clears the session value (see §1.12 for
verbatim captures: `:precision 12345` then `:precision 6` reports
`solicitada=6`).

The session-wide default is set with `:precision`. It applies only to
`numv` calls *without* an explicit digit count, is labelled
`fonte:session`, and can be turned off to restore the default of 16.
The command accepts integers from 1 to 1000000, or `off`:

```text
> :precision 30precision: solicitada=30 (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)

> numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=30;fonte:session;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> :precision offprecision: off (volta a precisao de trabalho da maquina)

> numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> :precision 0erro[sintaxe] coluna 11: precision expects integer 1..1000000 or 'off'

> :precision abcerro[sintaxe] coluna 11: precision expects integer 1..1000000 or 'off'
```

Note what `:precision` does **not** do: it does not change the
`[exato]` display, nor the six-decimal `numv` printout. Both `1/3`
(as `[exato] 1/3`) and `numv(1/3)` print the same way before and after
`:precision 30`:

```text
> :precision 30precision: solicitada=30 (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)

> 1/3[exato] 1/3

> numv(1/3)[aproximado] <machine-approximation> 0.333333 ± 0.000001
condicoes:
metodo:produto_valores_parciais
  precisao:solicitada=30;fonte:session;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00
```

It records a request; the machine ceiling of 15 effective digits and
the six printed decimals do not move.

---

## 2.11 Division by zero and `0/0`: what is refused, and what is not

Division by zero is handled differently in the two modes, and the
difference is deliberate.

In exact mode, nothing is refused and nothing becomes infinity. The
quotient is rewritten as a power of zero, left unevaluated:

```text
> 5/0[exato] 5 * 0^(-1)

> 1/0[exato] 0^(-1)

> 0/0[exato] 0 * 0^(-1)

> 2/(1-1)[exato] 2 * 0^(-1)

> eval(5/0)[exato] 5 * 0^(-1)

> eval(0/0)[exato] 0 * 0^(-1)

> simplify(1/0)[exato] 0^(-1)

> simplify(0/0)[exato] 0 * 0^(-1)
```

`0/0` is not special-cased into a different answer: it is `0` times
`0^(-1)`, just as `5/0` is `5` times `0^(-1)`. A zero numerator with a
non-zero denominator, by contrast, is perfectly fine:

```text
> 0/5[exato] 0

> 0/-5[exato] 0
```

Under `numv`, division by zero **is** refused — with the same
`<division_by_zero>` tag whether the zero is written literally or
produced by simplification, and even when nested inside a function:

```text
> numv(1/0)recusado: operacao nao suportada pelo motor <division_by_zero>

> numv(0/0)recusado: operacao nao suportada pelo motor <division_by_zero>

> numv(5/0)recusado: operacao nao suportada pelo motor <division_by_zero>

> numv(1/(1-1))recusado: operacao nao suportada pelo motor <division_by_zero>

> numv(0^(-1))recusado: operacao nao suportada pelo motor <division_by_zero>

> numv(sin(1/0))recusado: operacao nao suportada pelo motor <division_by_zero>

> numv(0/5)[aproximado] <machine-approximation> 0.000000 ± 0.000001
condicoes:
metodo:produto_valores_parciais
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00
```

So the refusal is a property of the approximation route, not of the
expression itself. The exact expression `1/0` exists in the session;
it simply has no machine approximation.

One more boundary worth knowing: `numv` of a very large exact integer
reports out-of-range instead of digits, even though the integer itself
is computed exactly:

```text
> numv(10^10)[aproximado] <machine-approximation> 10000000000.000000 ± 0.000001
condicoes:
metodo:potencia_inteira_iterada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00

> numv(10^18)[aproximado] <machine-approximation> <numeric-fora-de-range>
condicoes:
metodo:potencia_inteira_iterada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00

> numv(2^100)[aproximado] <machine-approximation> <numeric-fora-de-range>
condicoes:
metodo:potencia_inteira_iterada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00
```

The exact integer bound, probed one unit at a time, is
`18446744073709`: that integer is accepted and printed
exactly (the `folha_exata` printing of §2.9.1), and the
next integer is refused:

```text
> numv(18446744073709)[aproximado] <machine-approximation> 18446744073709.000000 ± 0.000001
condicoes:
metodo:folha_exata
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00

> numv(18446744073710)[aproximado] <machine-approximation> <numeric-fora-de-range>
condicoes:
metodo:folha_exata
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00
```

---

## 2.12 Exact evaluation versus `numv`: a side-by-side summary

The two modes answer different questions. Exact evaluation asks
"what is this, as a number or symbol?" and answers with `[exato]`,
in the fraction or decimal form of §2.3.1. `numv`
asks "what is this, to six decimals, with a stated error bound?"
and answers with `[aproximado]`, a conditions block, or a refusal
— but its repertoire is wider than the `[aproximado]`/refusal
pair: a Gaussian-integer trajectory returns `[exato]` with only
a `metodo:` line (§2.9.1, `numv((1+I)^2)`), and a value outside
the display range returns `<numeric-fora-de-range>` inside a
`[aproximado]` line (§2.11, `numv(2^100)`), which is a
*different* outcome from an explicit refusal such as the
`<division_by_zero>` of `numv(1/0)`.

```text
> 1/3[exato] 1/3

> numv(1/3)[aproximado] <machine-approximation> 0.333333 ± 0.000001
condicoes:
metodo:produto_valores_parciais
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00

> pi[exato] pi

> numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> sin(1)[exato] sin(1)

> numv(sin(1))[aproximado] 0.841471 ± 0.000001

> 2^(1/2)[exato] 2^(1/2)

> numv(2^(1/2))[aproximado] 1.414214 ± 0.000001

> 0^0[exato] 0^0

> numv(0^0)[aproximado] <machine-approximation> 1.000000 ± 0.000001
condicoes:
metodo:potencia_inteira_iterada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00

> 1/0[exato] 0^(-1)

> numv(1/0)recusado: operacao nao suportada pelo motor <division_by_zero>

> 0.123[exato] 0.123

> numv(0.123)[aproximado] <machine-approximation> 0.123000 ± 0.000001
condicoes:
metodo:folha_exata
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00
```

Three closing rules distil the chapter:

1. **Trust the value, not the display.** `[exato]` prints a reduced
   fraction or, in cases such as `1/10`, a decimal; it is never
   rounded to two decimal places, and the underlying rational is
   always exact. `numv` is the only way to
   see more decimals, and it usually marks itself `[aproximado]` — except
   that Gaussian-integer trajectories return `[exato]` (see §2.9.1:
   `numv(I)`, `numv(3+4*I)`, `numv((1+I)^2)`).
2. **Write `*` when in doubt.** Juxtaposition is allowed and often
   convenient (`2pi`, `2x`, `(x+1)(x+2)`), but glued identifiers
   (`xy`, `x2`) are single symbols, `2e` is scientific notation,
   `sin x` is an arity error (a known function needs parentheses
   around its argument), and `x(x+1)` is a call. The explicit `*` is
   unambiguous in every case.
3. **Exact mode never invents a number.** It leaves `pi`, `sin(1)`,
   `2^(1/2)`, `0^0` and `1/0` as expressions rather than approximating
   them. Approximation is a request you make, with `numv`, and the
   conditions block tells you what was used and what error is
   admitted.

---

*Next: Chapter 3 — Symbolic algebra: simplification, expansion and
factorization.*
