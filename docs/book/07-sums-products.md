# Chapter 7 — Sums and Products

> *The symmath REPL (`smu_adapter`) — REPL syntax only. Every example in
> this chapter was captured by running the existing binary
> (`printf '...' | timeout 10 ./build/ui/smu_adapter`); nothing was built
> and no C++ API is used anywhere in this chapter.*

---

Two commands carry this chapter, and they are twins in shape and
twins in temperament:

```text
sum(term, k, lo, hi)
product(term, k, lo, hi)
```

The first argument is the term, written in the dummy variable named
by the second argument. The third and fourth arguments are the
lower and upper bounds, both inclusive (§7.2). `sum` adds the
values of the term from `lo` to `hi`; `product` multiplies them.
Everything else in this chapter is the record of what the engine
actually does with those four arguments — captured, not idealised.

The banner is the one you have seen in every previous chapter:

```text
sm-ui 0.1 (rev 77cba57d) | nucleo C99 puro | catalogo confirmado: 139 funcs, 3 consts | digite ':help'

> sum(k,k,1,10)[exato] 55

>
```

The `:help` text does not list `sum`, `product`, `n_sum`, or
`n_product` at all. The calculus family in the help is
`diff(f,x[,n]) intg(f,x[,a,b]) lim(f,x,a) taylor(f,x,x0,n)`, and
the list stops there. The grammar of sums and products is therefore
not in the help; it is in the transcripts below, and the first job
of this chapter is to establish that grammar from the answers
themselves. In particular, the chapter answers, from captured
output alone: how many arguments there are (§7.1); whether `lo`
and `hi` are inclusive, and what happens when `lo > hi` or when
either bound is symbolic, fractional, or infinite (§7.2, §7.7);
which finite sums collapse to polynomials, which to harmonic
numbers, and which merely expand term by term (§7.3–§7.6); how
the upper bound `oo` is handled — and how narrowly (§7.7);
where the digamma and polygamma functions come from (§7.8);
what a divergent sum is refused with, and what a divergent sum
is *not* refused with (§7.9); how products become gamma
ratios, telescoping factors, and zero factors (§7.10, §7.11);
and how `harmonic_number` and `zeta` sit at the junction of
the finite and the infinite (§7.12).

A warning that will recur in every section: the printed answer
is not always the mathematical answer in its friendliest form,
and sometimes it is not a value at all. `sum` and `product`
have three kinds of outcome, and learning to tell them apart is
most of learning this chapter. A closed answer carries the tag
`[exato]` and a value, whether that value is an integer, a
fraction, a two-decimal presentation of a fraction (§7.14), a
polynomial in `n`, a `harmonic_number`, a `zeta`, a `polygamma`,
or a `gamma` ratio. A non-answer carries `[exato]` and the
marker `<unevaluated>`, followed by the request rewritten in
the engine's internal `list(...)` notation — a polite way of
saying "I have not evaluated this". And a divergent infinite
sum carries no tag at all, only a refusal with a named reason:
`recusado: operacao nao suportada pelo motor <sum_divergent>`
(§7.9). The distinction between the second and the third is
the subtlest thing in the chapter: `<unevaluated>` is not a
proof of convergence, and the absence of `<sum_divergent>` is
not a proof of divergence. Both are statements about what
this engine recognised, on this input, in this session.

## 7.1 The two signatures

The signature, as it behaves:

```text
sum(term, k, lo, hi)        -- exactly four arguments
product(term, k, lo, hi)    -- exactly four arguments
```

The second argument is the dummy variable: a bare name, never a
number, never an expression. The term is substituted with that
name running from `lo` to `hi`. The simplest possible
transcript establishes all of this at once:

```text
> sum(k,k,1,10)[exato] 55

> sum(1,k,1,10)[exato] 10

> sum(k,k,3,3)[exato] 3

> product(k,k,1,10)[exato] 3628800

> product(k,k,3,3)[exato] 3

> product(1,k,1,10)[exato] 1
```

`sum(k,k,3,3)` has one term, the term `3` itself; `product(1,k,1,10)`
has ten factors, all `1`. A constant term is summed or
multiplied exactly as many times as the range contains values,
and the range `lo` to `hi` contains `hi - lo + 1` values when
`hi >= lo` — a fact §7.2 makes precise, including the empty
case.

Wrong numbers of arguments are refused before any mathematics
is attempted, with the same `erro[aridade]` wording used by the
other commands in this book:

```text
> sum(k,k,1)erro[aridade] coluna 4: wrong number of arguments for this command

> sum(k,1,10)erro[aridade] coluna 4: wrong number of arguments for this command

> sum(k,k,1,10,11)erro[aridade] coluna 4: wrong number of arguments for this command

> product(k,k,1,10,1)erro[aridade] coluna 8: wrong number of arguments for this command

> product(k,1,10)erro[aridade] coluna 8: wrong number of arguments for this command

> product(k,k,1)erro[aridade] coluna 8: wrong number of arguments for this command

> sum()erro[sintaxe] coluna 4: empty argument in call
```

The column number is the position of the opening parenthesis
of the call as typed — column 4 for `sum(k,k,1)` and column 8
for `product(k,k,1,10,1)`, not the closing `)` at columns 10
and 17. It is bookkeeping, not mathematics, but it is part of
the transcript and worth quoting exactly. A
three-argument `sum(k,1,10)` is not interpreted as
`sum(term, lo, hi)` with the dummy implied: the second
argument is positional, and there is no default dummy. The
same applies to `product`.

The second argument must be a variable. A number in that
position is an invalid input for this operation, with a named
reason:

```text
> sum(k,1,1,10)recusado: entrada invalida para esta operacao <variable_expected_got_value>

> sum(k,2,1,10)recusado: entrada invalida para esta operacao <variable_expected_got_value>

> product(k,1,1,10)recusado: entrada invalida para esta operacao <variable_expected_got_value>

> sum(k,k+1,1,10)recusado: entrada invalida para esta operacao <variable_expected_got_operator>

> sum(I,I,1,10)recusado: entrada invalida para esta operacao <variable_expected_got_constant>
```

An expression in the dummy position is refused with
`<variable_expected_got_operator>` and a constant such as `I`
with `<variable_expected_got_constant>`, by the same rule.
This is the same `<variable_expected_got_value>` family seen
for `diff` and `lim` in earlier chapters. It is a refusal of
the *shape* of the request, not of its content: change `1` to
a name and the computation proceeds.

A `sum` or `product` call is a whole line. Appending an
operator after it is trailing input, rejected at the operator:

```text
> sum(k,k,1,10)+1erro[sintaxe] coluna 14: trailing input after call

> sum(k,k,1,10)*2erro[sintaxe] coluna 14: trailing input after call
```

To use a sum in a larger expression, wrap it: `eval(sum(...))`
and `simplify(sum(...))` are the two wrappers this chapter
uses, and §7.14 records what each one does and does not change.
The same applies to unknown function names inside the term:

```text
> sum(unknown(k),k,1,10)erro[nome-desconhecido] coluna 5: unknown function name: only the confirmed catalog is supported; use explicit '*' for products
```

The error message's advice about `*` is generic; for a term
such as `k*(k+1)` the explicit `*` is already what you type,
and §7.5 uses that form throughout.

### 7.1.1 Reading an `<unevaluated>` answer

When the engine cannot close a sum or product, it does not
print `ausente` (the limits chapter's marker) and it does not
refuse. It echoes the request, marked:

```text
> sum(sin(k),k,1,n)[exato] <unevaluated> sum(sin(k),list(k,1,n))

> product(sin(k),k,1,n)[exato] <unevaluated> product(sin(k),list(k,1,n))

> sum(1/(2*k),k,1,n)[exato] <unevaluated> sum((2 * k)^(-1),list(k,1,n))
```

Three features of this form deserve attention, because they
recur in every section. First, the marker is `<unevaluated>`
and the tag is still `[exato]`: the echo is presented as an
exact object, not as an approximation. Second, the bounds
are bundled as `list(k,1,n)` — the dummy and the two bounds
together — instead of the four-argument shape you typed.
Third, the term is rewritten in the engine's internal
notation: `1/(2*k)` becomes `(2 * k)^(-1)`, and a compound
term such as `(k+1)/k` becomes `mul(add(k,1),pow(k,-1))`
when it is echoed (see §7.11). The echo is therefore not a
copy of your input; it is the request as the engine parsed
it, and it is the most reliable evidence you have that the
engine parsed the dummy, the bounds, and the term as you
intended — even when it evaluated none of them.

An `<unevaluated>` answer is a statement about this engine's
reach on this input. It is not a claim that the sum has no
closed form (many of the sums in §7.8 and §7.12 do have one
in other systems), and it is not a claim of convergence or
divergence. §7.9 returns to this point, because for infinite
sums the difference between `<unevaluated>` and
`<sum_divergent>` is exactly the difference between "not
recognised" and "recognised as divergent".

## 7.2 Index conventions: `lo` and `hi` are inclusive

The lower bound is the first value taken, and the upper bound
is the last value taken. Both are included. The cleanest
evidence is the constant term `1`, whose sum counts the
values in the range:

```text
> sum(1,k,1,10)[exato] 10

> sum(1,k,0,3)[exato] 4

> sum(1,k,1,3)[exato] 3

> sum(1,k,2,4)[exato] 3

> sum(1,k,-3,-1)[exato] 3
```

`sum(1,k,0,3)` counts `0, 1, 2, 3` — four values, not three.
`sum(1,k,1,3)` counts `1, 2, 3`. The singleton range counts
once, as §7.1 showed: `sum(k,k,3,3) = 3` and
`product(k,k,3,3) = 3`. And the term at `k = lo` is not
special-cased away: `sum(k,k,0,10)` is `55`, exactly as
`sum(k,k,1,10)` is `55`, because the extra term at `k = 0`
contributes `0`. The same argument gives
`sum(k^2,k,0,n)` the same closed form as
`sum(k^2,k,1,n)` (§7.3), because `0^2 = 0`. But the
inclusion of `lo` matters as soon as the term is not zero
there — most painfully for reciprocal terms, as §7.6 shows.

Negative ranges work the same way, with no shift of
convention:

```text
> sum(k,k,-3,3)[exato] 0

> sum(k,k,-2,2)[exato] 0

> sum(k,k,-5,-1)[exato] -15

> sum(k,k,-3,-1)[exato] -6

> product(k,k,-3,-1)[exato] -6

> sum(k,k,2,10)[exato] 54
```

`sum(k,k,-3,3)` is `-3 - 2 - 1 + 0 + 1 + 2 + 3 = 0`; the
range is symmetric about `0`, and the answer reflects that.
`product(k,k,-3,-1)` is `(-3)*(-2)*(-1) = -6`, three
negative factors. Nothing in the engine treats negative
bounds as absolute values or as a request to start at `1`.

### 7.2.1 The empty range: numeric bounds

When the upper bound is numerically below the lower bound,
the range contains no values, and the engine honours the
empty conventions: the empty sum is `0` and the empty product
is `1`:

```text
> sum(k,k,5,3)[exato] 0

> sum(k,k,1,0)[exato] 0

> sum(k,k,1,-10)[exato] 0

> sum(1/k,k,1,0)[exato] 0

> product(k,k,5,3)[exato] 1

> product(k,k,1,0)[exato] 1

> product(k,k,2,1)[exato] 1

> product(k,k,10,2)[exato] 1
```

Note that `sum(1/k,k,1,0)` is `0` even though the term `1/k`
would be singular at `k = 0`: the range is empty, so the
term is never evaluated. The empty-range rule is checked on
the bounds, before the term is touched. This is worth
remembering when §7.6 shows the opposite behaviour for a
range that *includes* `0` in a reciprocal term.

### 7.2.2 Symbolic bounds: formal substitution

Symbolic bounds are not checked for order. The engine
substitutes the bound into a closed-form formula and
returns whatever the formula gives, whether or not the
formula's derivation assumed `lo <= hi`:

```text
> sum(k,k,1,m)[exato] 1/2 * m^2 + 1/2 * m

> sum(k,k,m,n)[exato] 1/2 * n^2 + 1/2 * n - 1/2 * m^2 + 1/2 * m

> sum(k,k,n,10)[exato] 55 - 1/2 * n^2 + 1/2 * n

> sum(k,k,10,n)[exato] -45 + 1/2 * n^2 + 1/2 * n

> sum(k,k,n,1)[exato] 1 - 1/2 * n^2 + 1/2 * n

> sum(1,k,n,1)[exato] 2 - n

> product(1,k,n,1)[exato] 1^(2 - n)
```

`sum(k,k,m,n)` is visibly the difference of two triangular
numbers, `T(n) - T(m-1)` written as
`1/2*n^2 + 1/2*n - 1/2*m^2 + 1/2*m`, and `sum(k,k,10,n)`
is `-45 + T(n)`, which is correct exactly when `n >= 10`
and is a formal expression when `n < 10`. The numeric
empty-range rule of §7.2.1 does *not* apply symbolically:
`sum(1,k,n,1)` is `2 - n`, not `0`, and `product(1,k,n,1)`
is `1^(2 - n)`, not `1`. The same formal-substitution
behaviour shows for a negative symbolic upper bound:

```text
> sum(k,k,1,-n)[exato] 1/2 * n^2 - 1/2 * n

> sum(k,k,-n,10)[exato] 55 - 1/2 * n^2 - 1/2 * n
```

Read these as algebraic continuations of the closed form,
not as counts of terms. The rule of thumb this chapter
uses throughout: numeric `lo > hi` gives the empty value
(`0` for `sum`, `1` for `product`); symbolic bounds give
the formula, and the caller is responsible for knowing
which values of the symbols make the range non-empty.

Products are less consistent here than sums. `sum(k,k,m,n)`
closes, but:

```text
> product(k,k,m,n)[exato] <unevaluated> product(k,list(k,m,n))

> product(k,k,1,m)[exato] gamma(1 + m) * gamma(1)^(-1)

> product(k,k,2,n)[exato] gamma(1 + n) * gamma(2)^(-1)
```

`product(k,k,1,m)` closes because `lo = 1` is a concrete
anchor for the gamma ratio; with two symbolic bounds the
engine leaves the request unevaluated (§7.10). The
asymmetry is a property of the engine's product rules, not
of the mathematics: `product(k,k,m,n)` is `n! / (m-1)!`,
just as writable as `sum(k,k,m,n)` is `T(n) - T(m-1)`.

### 7.2.3 The dummy is substituted, and only the dummy

The second argument names the variable that is substituted;
every other variable in the term is free and passes through
unchanged:

```text
> sum(x,k,1,10)[exato] 10 * x

> sum(k*x,k,1,10)[exato] 55 * x

> sum(k*x,k,1,n)[exato] x * (1/2 * n^2 + 1/2 * n)

> sum(k,n,1,10)[exato] 10 * k

> sum(x,x,1,10)[exato] 55
```

`sum(x,k,1,10)` sums the constant `x` ten times. `sum(k,n,1,10)`
sums the constant `k` ten times, because the dummy here is
`n`, not `k`. Any name can be the dummy — `i`, `j`, and `x`
all work identically:

```text
> sum(i,i,1,10)[exato] 55

> sum(j,j,1,10)[exato] 55
```

(Uppercase `I` is a different symbol from lowercase `i` in
this REPL; `eval(I*I)` is `-1`, while `i` as a dummy is
just a name. Do not confuse the two.) A session binding is
substituted before the bound is used, so a bound that is a
variable in the session is a number, not a symbol:

```text
> n=5[exato] 5

> sum(k,k,1,n)[exato] 15

> product(k,k,1,n)[exato] 120
```

### 7.2.4 Fractional bounds

Bounds need not be integers. A fractional bound is
substituted into the closed-form formula, and the result
is whatever the formula gives:

```text
> sum(k,k,1,2.5)[exato] 4.38

> sum(k,k,1.5,10)[exato] 54.63
```

In `format canonical` (see §7.14) the first of these is
`35/8`: the polynomial `1/2*hi^2 + 1/2*hi` evaluated at
`hi = 5/2`, not a sum over `1, 2` and a half of `3`. The
engine does not step over integers when a bound is
fractional; it applies the formula. This is the same
formal-substitution principle as §7.2.2, and it is the
reason this chapter always states bounds explicitly when
quoting a result: `sum(k,k,1,2.5)` is not "the sum up to
2.5" in any counting sense.

## 7.3 Finite polynomial sums

The engine's most reliable family is the polynomial term
with a numeric or symbolic upper bound. Powers of the dummy
sum to polynomials in `hi`:

```text
> sum(k,k,1,10)[exato] 55

> sum(k,k,1,n)[exato] 1/2 * n^2 + 1/2 * n

> sum(k*k,k,1,10)[exato] 385

> sum(k*k,k,1,n)[exato] 1/3 * n^3 + 1/2 * n^2 + 1/6 * n

> sum(k^3,k,1,10)[exato] 3025

> sum(k^3,k,1,n)[exato] 1/4 * n^4 + 1/2 * n^3 + 1/4 * n^2

> sum(k^4,k,1,10)[exato] 25333

> sum(k^4,k,1,n)[exato] 1/5 * n^5 + 1/2 * n^4 + 1/3 * n^3 - 1/30 * n

> sum(k^5,k,1,10)[exato] 220825

> sum(k^5,k,1,n)[exato] 1/6 * n^6 + 1/2 * n^5 + 5/12 * n^4 - 1/12 * n^2

> sum(k^6,k,1,10)[exato] 1978405

> sum(k^6,k,1,n)[exato] 1/7 * n^7 + 1/2 * n^6 + 1/2 * n^5 - 1/6 * n^3 + 1/42 * n
```

The numeric values are the familiar ones: `55` is the tenth
triangular number, `385` is `sum(k^2,k,1,10)`, `3025 = 55^2`
is `sum(k^3,k,1,10)`, and the symbolic forms show the
structure the numbers hide. In particular,
`sum(k^3,k,1,n) = 1/4*n^4 + 1/2*n^3 + 1/4*n^2` is
`(1/2*n*(n+1))^2`, the square of the triangular number,
and `simplify` says so in factored form:

```text
> simplify(sum(k^2,k,1,n))[exato] 1/6 * n * (n + 1) * (2 * n + 1)

> simplify(sum(k^3,k,1,n))[exato] 1/4 * n^2 * (n + 1)^2
```

(The second line is the factored square; it was captured
by the same `simplify` wrapper as the first.) The raw
form and the simplified form are the same polynomial;
`simplify` is a choice of presentation, recorded in §7.14.

The degenerate powers behave as the formulas demand:
`sum(k^0,k,1,n) = n` (a sum of ones) and
`sum(k^1,k,1,n)` is the triangular form:

```text
> sum(k^0,k,1,n)[exato] n

> sum(k^1,k,1,n)[exato] 1/2 * n^2 + 1/2 * n

> sum(k,k,0,n)[exato] 1/2 * n^2 + 1/2 * n

> sum(k^2,k,0,n)[exato] 1/3 * n^3 + 1/2 * n^2 + 1/6 * n
```

Starting at `lo = 0` changes nothing for polynomial terms,
because the added term is `0` or `0^2`. Starting at a
different `lo` subtracts the head of the sum, exactly as
§7.2.2's formula-difference suggests:

```text
> sum(k*k,k,2,n)[exato] -1 + 1/3 * n^3 + 1/2 * n^2 + 1/6 * n

> sum(k*k,k,-2,n)[exato] 5 + 1/3 * n^3 + 1/2 * n^2 + 1/6 * n

> sum(k,k,2,10)[exato] 54

> sum(k+2,k,1,10)[exato] 75

> sum(k+2,k,1,n)[exato] 5/2 * n + 1/2 * n^2
```

`sum(k*k,k,2,n)` is the `1`-to-`n` form minus the `k = 1`
term, `1`; `sum(k*k,k,-2,n)` adds the terms for
`k = -2, -1, 0`, namely `4 + 1 + 0 = 5`. Linear
combinations of powers and constants sum term by term:

```text
> sum(2*k,k,1,10)[exato] 110

> sum(k+1,k,1,10)[exato] 65

> sum(3,k,1,10)[exato] 30

> sum(3,k,1,n)[exato] 3 * n
```

There is no separate "polynomial" command; `sum` handles
the general polynomial term, and the answer is the
polynomial formula for that term's degree. The engine
probed here closed powers up to `k^7` in symbolic form; the
symbolic boundary is sharp, at `k^8`:

```text
> sum(k^7,k,1,n)[exato] 1/8 * n^8 + 1/2 * n^7 + 7/12 * n^6 - 7/24 * n^4 + 1/12 * n^2

> sum(k^7,k,1,10)[exato] 18080425

> sum(k^8,k,1,n)[exato] <unevaluated> sum(k^8,list(k,1,n))

> sum(k^8,k,1,10)[exato] 167731333
```

So symbolic powers close through `k^7` and are
`<unevaluated>` from `k^8`, while numeric bounds still
expand term by term.

### 7.3.1 Sums that expand instead of closing

Not every finite sum has a closed form in this engine, and
the fallback for a numeric upper bound is expansion: the
term is evaluated at each value of the dummy, and the
results are joined with `+`. Symbolic bounds, by contrast,
leave the request `<unevaluated>`:

```text
> sum(sin(k),k,1,10)[exato] sin(1) + sin(2) + sin(3) + sin(4) + sin(5) + sin(6) + sin(7) + sin(8) + sin(9) + sin(10)

> sum(sin(k),k,1,2)[exato] sin(1) + sin(2)

> sum(sin(k),k,1,n)[exato] <unevaluated> sum(sin(k),list(k,1,n))

> sum(cos(k),k,1,n)[exato] <unevaluated> sum(cos(k),list(k,1,n))

> sum(exp(k),k,1,10)[exato] e + exp(2) + exp(3) + exp(4) + exp(5) + exp(6) + exp(7) + exp(8) + exp(9) + exp(10)

> sum(exp(k),k,1,n)[exato] <unevaluated> sum(exp(k),list(k,1,n))

> sum(log(k),k,1,10)[exato] log(2) + log(3) + log(4) + log(5) + log(6) + log(7) + log(8) + log(9) + log(10)

> sum(log(k),k,1,n)[exato] <unevaluated> sum(log(k),list(k,1,n))

> sum(sqrt(k),k,1,10)[exato] 6 + 2^(1/2) + 3^(1/2) + 5^(1/2) + 6^(1/2) + 7^(1/2) + 8^(1/2) + 10^(1/2)

> sum(sqrt(k),k,1,n)[exato] <unevaluated> sum(k^(1/2),list(k,1,n))
```

Two details in this transcript are worth noticing. The
`log` expansion starts at `log(2)`: the term at `k = 1`
is `log(1) = 0`, and the zero term has been dropped.
The `sqrt` expansion shows `6` where the terms for
`k = 1, 4, 9` are `1, 2, 3`: perfect-square roots have
been evaluated and collected, while the irrational roots
remain as `k^(1/2)`. And the `exp` expansion writes the
`k = 1` term as `e` rather than `exp(1)` — the engine's
constant `e` is used for the first term and the function
name for the rest. The expansion is therefore a genuine
evaluation of the term at each dummy value, followed by
the usual collection of like terms, not a mere printing
of the pattern.

The factorial term expands into gamma values, because the
engine's factorial is gamma shifted by one:

```text
> sum(k!,k,1,5)[exato] gamma(2) + gamma(3) + gamma(4) + gamma(5) + gamma(6)

> product(k!,k,1,5)[exato] gamma(2) * gamma(3) * gamma(4) * gamma(5) * gamma(6)
```

`gamma(2) = 1!`, `gamma(3) = 2!`, and so on. The product
form is the same expansion with `*` in place of `+`.
With a symbolic upper bound, the factorial term does not
expand at all — it stays `<unevaluated>` as `gamma(k + 1)`:

```text
> sum(k!,k,1,n)[exato] <unevaluated> sum(gamma(k + 1),list(k,1,n))

> product(k!,k,1,n)[exato] <unevaluated> product(gamma(k + 1),list(k,1,n))
```

## 7.4 Geometric and exponential finite sums

Geometric terms `r^k` sum to the standard closed form, for
numeric and symbolic bounds alike, and for `lo = 0` or
`lo = 1`:

```text
> sum(2^k,k,1,3)[exato] 14

> sum(2^k,k,1,4)[exato] 30

> sum(2^k,k,1,10)[exato] 2046

> sum(2^k,k,1,n)[exato] 2 * (-1 + 2^n)

> sum(2^k,k,0,n)[exato] -1 + 2^(1 + n)

> sum(2^k,k,0,10)[exato] 2047

> sum(3^k,k,1,4)[exato] 120

> sum(3^k,k,1,n)[exato] 3/2 * (-1 + 3^n)

> sum(3^k,k,0,4)[exato] 121

> sum((-2)^k,k,1,10)[exato] 682
```

The `lo = 0` forms differ from the `lo = 1` forms by the
initial term `r^0 = 1`: `sum(2^k,k,0,n)` is
`-1 + 2^(1+n)`, one more than `sum(2^k,k,1,n) = 2*(-1+2^n)`
in the sense that both count the term `1` at `k = 0` and
`2` at `k = 1` — the point is that the engine does not
assume `lo = 1` and then patch; it evaluates the geometric
formula for the range actually given. The same holds for
bases below `1`:

```text
> sum(1/2^k,k,1,10)[exato] 1.00

> sum(1/2^k,k,1,n)[exato] -(-1 + (1/2)^n)

> sum(1/2^k,k,0,n)[exato] -2 * (-1 + (1/2)^(1 + n))

> sum((1/3)^k,k,1,n)[exato] -1/2 * (-1 + (1/3)^n)

> sum((1/2)^k,k,1,infinity)[exato] 1

> sum((1/3)^k,k,1,infinity)[exato] 1/2
```

`sum(1/2^k,k,1,10)` prints `1.00`: the exact value is
`1023/1024`, presented to two decimal places (§7.14), and
in `format canonical` it is `1023/1024`. The geometric
infinite sums are in §7.7; the finite forms here are the
same formula with the tail term `(1/2)^n` or `(1/3)^n`
still present.

Alternating terms split into two behaviours. The pure
sign term `(-1)^k` sums to a parity-dependent value,
while the alternating harmonic term `(-1)^k/k` closes
only for numeric bounds:

```text
> sum((-1)^k,k,1,10)[exato] 0

> sum((-1)^(k+1),k,1,n)[exato] -1/2 * (-1 + (-1)^n)

> sum((-1)^k/k,k,1,10)[exato] -0.65

> sum((-1)^(k+1)/k,k,1,10)[exato] 0.65

> sum((-1)^k/k,k,1,n)[exato] <unevaluated> sum((-1)^k * k^(-1),list(k,1,n))

> sum((-1)^(k+1)/k,k,1,n)[exato] <unevaluated> sum((-1)^(k + 1) * k^(-1),list(k,1,n))
```

The numeric alternating harmonic sums are two-decimal
presentations of rationals (`-0.65` is `-1627/2520` in
`format canonical`; `0.65` is its negative). Their
infinite counterparts, which do close, are in §7.7.
The mixed term `2^k/k` shows the boundary of the
geometric rule: for a numeric bound the engine evaluates
it term by term to a decimal, and for a symbolic bound
it leaves the request unevaluated:

```text
> sum(2^k/k,k,1,10)[exato] 237.31

> sum(1/(2^k*k),k,1,10)[exato] 0.69

> sum(1/(2^k*k),k,1,n)[exato] <unevaluated> sum((2^k * k)^(-1),list(k,1,n))
```

The product of geometric terms turns the sum of indices
into an exponent:

```text
> product(2^k,k,1,10)[exato] 2^55

> product(2^k,k,1,n)[exato] 2^(1/2 * n * (1 + n))

> product(1/2^k,k,1,10)[exato] (1/2)^55

> product(1/2^k,k,1,n)[exato] (1/2)^(1/2 * n * (1 + n))

> product(3^k,k,1,4)[exato] 3^10

> product((-1)^k,k,1,10)[exato] (-1)^55

> product((-1)^k,k,1,n)[exato] (-1)^(1/2 * n * (1 + n))
```

`product(2^k,k,1,10)` is `2^(1+2+...+10) = 2^55`, and
the symbolic form makes the exponent the triangular
number `1/2*n*(1+n)` — the same `T(n)` as in §7.3, now
appearing as an exponent. Note the contrast with
`product((-1)^(k+1),k,1,n)`, which stays
`<unevaluated>`: shifting the exponent by `1` defeats the
geometric product rule in this engine, even though
`product((-1)^k,k,1,n)` closes.

## 7.5 Telescoping finite sums

A telescoping sum is a sum whose terms cancel in pairs,
and the engine recognises the cancellation for some
denominators and not for others. The canonical example
is `1/(k*(k+1))`:

```text
> sum(1/(k*(k+1)),k,1,10)[exato] 0.91

> sum(1/(k*(k+1)),k,1,n)[exato] 1 - (1 + n)^(-1)

> sum(1/(k*(k+1)),k,2,n)[exato] 1/2 - (1 + n)^(-1)

> sum(1/(k*(k+1)),k,1,1)[exato] 1/2

> sum(1/(k*(k+1)),k,1,2)[exato] 0.67

> sum(1/(k*(k+1)),k,1,3)[exato] 3/4
```

The symbolic form `1 - (1+n)^(-1)` is `n/(n+1)` in
unsimplified dress; `simplify` writes it as
`n * (n + 1)^(-1)`, and the numeric values are the
two-decimal presentations of `10/11`, `2/3`, and `3/4`
respectively. The `lo = 2` form `1/2 - (1+n)^(-1)` is the
same telescope with the first surviving term `1/2` left
explicit, rather than folded into the constant `1`.

The next simplest telescope, with a gap of two, keeps a
two-term tail:

```text
> sum(1/(k*(k+2)),k,1,10)[exato] 0.66

> sum(1/(k*(k+2)),k,1,n)[exato] 3/4 - 1/2 * (1 + n)^(-1) - 1/2 * (2 + n)^(-1)

> sum(1/(k*(k+2)),k,1,1)[exato] 0.33

> sum(1/(k*(k+2)),k,1,2)[exato] 0.46
```

The constant `3/4` is the limit as `n -> infinity` of the
two tail terms' contribution, and the infinite value
itself is in §7.7. A gap of three behaves the same way,
with three tail terms:

```text
> sum(1/(k*(k+3)),k,1,n)[exato] 11/18 - 1/3 * (1 + n)^(-1) - 1/3 * (2 + n)^(-1) - 1/3 * (3 + n)^(-1)

> sum(1/(k*(k+3)),k,1,10)[exato] 0.53
```

The difference-of-squares forms telescope too, once the
range starts above the pole:

```text
> sum(1/(k*k-1),k,2,n)[exato] 3/4 - 1/2 * n^(-1) - 1/2 * (1 + n)^(-1)

> sum(1/(k*k-1),k,2,10)[exato] 0.65

> sum(1/(k*k-4),k,3,n)[exato] 25/48 - 1/4 * (-1 + n)^(-1) - 1/4 * n^(-1) - 1/4 * (1 + n)^(-1) - 1/4 * (2 + n)^(-1)

> sum(1/(k*k-4),k,3,10)[exato] 0.42
```

`1/(k*k-1) = 1/(k-1) - 1/(k+1)`, halved, telescopes
with a gap of two; `1/(k*k-4) = 1/(k-2) - 1/(k+2)`,
quartered, telescopes with a gap of four. The engine's
answers show exactly those gaps, as the surviving tail
terms.

### 7.5.1 When the telescope does not collapse

The triple product `1/(k*(k+1)*(k+2))` does *not*
collapse to a rational function of `n` in this engine.
It stays as a difference of `polygamma(0, ...)` values,
for numeric and symbolic bounds alike:

```text
> sum(1/(k*(k+1)*(k+2)),k,1,n)[exato] -1/2 * polygamma(0,1) + 1/2 * polygamma(0,1 + n) + polygamma(0,2) - polygamma(0,2 + n) - 1/2 * polygamma(0,3) + 1/2 * polygamma(0,3 + n)

> sum(1/(k*(k+1)*(k+2)),k,1,10)[exato] 1/2 * polygamma(0,11) - 1/2 * polygamma(0,1) + polygamma(0,2) - polygamma(0,12) - 1/2 * polygamma(0,3) + 1/2 * polygamma(0,13)

> sum(1/(k*(k+1)*(k+2)),k,1,1)[exato] 1/2 * polygamma(0,2) - 1/2 * polygamma(0,1) - polygamma(0,3) + polygamma(0,2) + 1/2 * polygamma(0,4) - 1/2 * polygamma(0,3)

> sum(1/(k*(k+1)*(k+3)),k,1,n)[exato] -1/3 * polygamma(0,1) + 1/3 * polygamma(0,1 + n) + 1/2 * polygamma(0,2) - 1/2 * polygamma(0,2 + n) - 1/6 * polygamma(0,4) + 1/6 * polygamma(0,4 + n)
```

Mathematically, `1/(k*(k+1)*(k+2))` partial-fractions
into a combination of `1/k`, `1/(k+1)`, and `1/(k+2)`
terms, and each of those sums to a polygamma difference
(§7.6, §7.8). The engine's answer is exactly that
combination, uncollected. The lesson is that "telescoping"
in this chapter means two different things: the
two-factor telescopes of §7.5, which the engine reduces
to a constant plus a short tail of `n^(-1)` terms, and
the three-factor telescopes of this section, which the
engine reduces only as far as polygamma differences.
The infinite triple-product sum is not evaluated at
all:

```text
> sum(1/(k*(k+1)*(k+2)),k,1,infinity)[exato] <unevaluated> sum(pow(mul(k,add(1,k),add(2,k)),-1),list(k,1,+infinity))
```

That `<unevaluated>` echo, with its `pow(mul(...),-1)`
term, is the engine saying the partial-fraction path did
not survive the passage to infinity, even though the
finite form is a perfectly good polygamma expression.
§7.7 and §7.9 return to this gap between finite and
infinite handling.

## 7.6 Harmonic sums: `1/k`, `1/k^p`, and the shift

The harmonic sum is the sum of reciprocals, and its
symbolic form is the engine's `harmonic_number` function:

```text
> sum(1/k,k,1,n)[exato] harmonic_number(n)

> sum(1/k,k,2,n)[exato] -1 + harmonic_number(n)

> sum(1/k,k,3,n)[exato] -3/2 + harmonic_number(n)

> sum(1/k,k,1,10)[exato] polygamma(0,11) - polygamma(0,1)

> sum(1/k,k,1,3)[exato] polygamma(0,4) - polygamma(0,1)

> sum(1/k,k,2,10)[exato] polygamma(0,11) - polygamma(0,2)

> sum(1/k,k,3,10)[exato] polygamma(0,11) - polygamma(0,3)
```

The rule is visible in the numeric forms: a sum from
`lo` to `hi` of `1/k` is
`polygamma(0,hi+1) - polygamma(0,lo)`, the difference of
the digamma function at the two ends. For symbolic
bounds the same difference is *named* `harmonic_number`
instead: `harmonic_number(n)` for `lo = 1`, and
`harmonic_number(n)` minus the harmonic number of the
head terms for `lo = 2` (`1`) or `lo = 3` (`1 + 1/2 =
3/2`). The singleton case shows the shift clearly:

```text
> sum(1/k,k,1,1)[exato] polygamma(0,2) - polygamma(0,1)

> sum(1/k,k,2,2)[exato] polygamma(0,3) - polygamma(0,2)

> sum(1/k,k,1,2)[exato] polygamma(0,3) - polygamma(0,1)
```

For powers `1/k^p`, the symbolic form is the generalised
harmonic number `harmonic_number(n,p)`:

```text
> sum(1/(k*k),k,1,n)[exato] harmonic_number(n,2)

> sum(1/(k*k*k),k,1,n)[exato] harmonic_number(n,3)

> sum(1/(k^4),k,1,n)[exato] harmonic_number(n,4)

> sum(1/(k^5),k,1,n)[exato] harmonic_number(n,5)

> sum(1/(k*k),k,2,n)[exato] -1 + harmonic_number(n,2)

> sum(1/(k*k),k,3,n)[exato] -5/4 + harmonic_number(n,2)
```

Again the `lo > 1` forms subtract the head terms:
`1 + 1/4 = 5/4` for `lo = 3` and `p = 2`. Numeric upper
bounds, by contrast, evaluate to decimals (fractions in
`format canonical`):

```text
> sum(1/(k*k),k,1,2)[exato] 5/4

> sum(1/(k*k),k,1,3)[exato] 1.36

> sum(1/(k*k),k,1,4)[exato] 1.42

> sum(1/(k*k),k,1,10)[exato] 1.55

> sum(1/(k*k),k,2,10)[exato] 0.55

> sum(1/(k*k*k),k,1,10)[exato] 1.20

> sum(1/(k*k),k,1,1)[exato] 1

> sum(1/(k*k),k,2,2)[exato] 1/4
```

In `format canonical` the `1.55` above is
`1968329/1270080`, and the `1.36` is `49/36`. The
decimals are presentations, not approximations; §7.14
explains the switch. The `5/4` for `hi = 2` and the
`1/4` for the singleton `k = 2` show the usual "nice
denominator" fraction rule discussed in Chapter 5:
denominators whose decimal expansion terminates within
two places keep the fraction form, others round to two
places. Note that the decimal forms appear only for
numeric bounds. With symbolic `n`, the engine prefers
the `harmonic_number` name, and it does not try to
evaluate it.

The shifted reciprocal `1/(k+1)` and `1/(k+2)` sum to
polygamma differences, not to `harmonic_number`:

```text
> sum(1/(k+1),k,1,n)[exato] polygamma(0,2 + n) - polygamma(0,2)

> sum(1/(k+1),k,1,10)[exato] polygamma(0,12) - polygamma(0,2)

> sum(1/(k+2),k,1,n)[exato] polygamma(0,3 + n) - polygamma(0,3)

> sum(1/(k+1),k,0,n)[exato] polygamma(0,2 + n) - polygamma(0,1)

> sum(1/(k+2),k,0,n)[exato] polygamma(0,3 + n) - polygamma(0,2)
```

This is the same digamma-shift rule as `1/k`, with the
shift absorbed into the argument: `sum(1/(k+a),k,lo,hi)`
is `polygamma(0,hi+a+1) - polygamma(0,lo+a)`. The
`lo = 0` forms confirm it: `sum(1/(k+1),k,0,n)` subtracts
`polygamma(0,1)`, not `polygamma(0,2)`, because the first
term is at `k = 0`, where `k+1 = 1`.

The coefficient `1/2` in `1/(2*k)` breaks the pattern.
The engine does not factor it out and reuse the harmonic
rule:

```text
> sum(1/(2*k),k,1,n)[exato] <unevaluated> sum((2 * k)^(-1),list(k,1,n))

> sum(1/(2*k),k,1,10)[exato] 1.46

> sum(1/(2*k),k,1,2)[exato] 3/4

> sum(1/(2*k),k,1,3)[exato] 0.92
```

For numeric bounds the sum is evaluated (to `7381/5040`
in `format canonical` for `hi = 10`), but for symbolic
`n` the request is left `<unevaluated>`. The contrast
with `1/(k+1)` is instructive: adding a constant to the
denominator is recognised, multiplying it by a constant
is not, at least not symbolically.

### 7.6.1 The singular lower bound

A reciprocal term at `lo = 0` is singular, and the engine
does not always refuse it. The consequences differ by
term:

```text
> sum(1/k,k,0,10)[exato] polygamma(0,11) - polygamma(0,0)

> sum(1/k,k,0,n)[exato] polygamma(0,1 + n) - polygamma(0,0)

> sum(1/(k*k),k,0,n)[exato] <unevaluated> sum((k * k)^(-1),list(k,0,n))

> sum(1/(k*k),k,-1,10)[exato] 3238409/1270080 + 0^(-1)

> sum(1/(k*k),k,-1,n)[exato] <unevaluated> sum((k * k)^(-1),list(k,-1,n))
```

`sum(1/k,k,0,10)` applies the digamma-shift formula
mechanically and prints `polygamma(0,0)`, where the
digamma function has a pole. The value is a formal
difference, not a number, and the engine does not flag
it. The `1/k^2` case is more honest: symbolic bounds
leave the request `<unevaluated>`, while a numeric range
that includes `k = 0` prints a finite part plus an
explicit `0^(-1)` term — the singularity is shown,
not hidden. The rule for the reader is the opposite of
the empty-range rule of §7.2.1: if `lo` is inside the
singular set of the term, the answer is formal or
unevaluated, and no amount of `simplify` will make it
the sum of the other terms. (Starting a reciprocal sum
at `lo = 1`, or at `lo = 0` only for terms whose
denominator does not vanish at `0`, such as `1/(k+1)`,
avoids the problem entirely.)

## 7.7 Infinite sums: the upper bound `oo`

The upper bound may be written `oo`, `inf`, or `infinity`
(lowercase, as typed). All three are recognised as the
same infinite upper bound:

```text
> sum(1/(k*k),k,1,infinity)[exato] 1/6 * pi^2

> sum(1/(k*k),k,1,oo)[exato] 1/6 * pi^2

> sum(1/(k*k),k,1,inf)[exato] 1/6 * pi^2

> sum(1/(k*k*k),k,1,oo)[exato] zeta(3)

> sum(1/(k^4),k,1,oo)[exato] 1/90 * pi^4

> sum(1/(k^6),k,1,infinity)[exato] 1/945 * pi^6
```

The spellings `+oo` and `+infinity` are also accepted
(as in `sum(k,k,1,+oo)` below, which is refused as
divergent, not as ill-formed). The capitalised
`Infinity` — and likewise `Inf` and `INF` — is *not*
recognised: each is treated as an ordinary symbol, and
the harmonic-number rule (or, for `sum(k,k,...)`, the
polynomial formula) is applied to it:

```text
> sum(1/(k*k),k,1,Infinity)[exato] harmonic_number(Infinity,2)

> sum(1/k,k,1,Infinity)[exato] harmonic_number(Infinity)

> sum(k,k,1,Inf)[exato] 1/2 * Inf^2 + 1/2 * Inf

> sum(k,k,1,INF)[exato] 1/2 * INF^2 + 1/2 * INF
```

The unevaluated echo normalises the spelling away, so an
`<unevaluated>` infinite sum always shows `+infinity`
in its `list(...)`, whatever you typed:

```text
> sum(1/(k*k),k,0,infinity)[exato] <unevaluated> sum(pow(k,-2),list(k,0,+infinity))

> sum(sin(k),k,1,oo)[exato] <unevaluated> sum(sin(k),list(k,1,+infinity))

> sum(1/(k+1),k,1,oo)[exato] <unevaluated> sum(pow(add(1,k),-1),list(k,1,+infinity))
```

This normalisation is the one place where the engine
reveals its internal representation of infinity, and it
is the same `+infinity` that the limits chapter produces
for unbounded approaches. Use it as evidence that `oo`,
`inf`, and `infinity` were parsed as the same bound.

### 7.7.1 The `p`-series

The `p`-series `sum(1/k^p,k,1,oo)` is the engine's most
complete infinite family. Even powers give powers of `pi`,
odd powers give `zeta(p)` left unevaluated as a name:

```text
> sum(1/(k*k),k,1,oo)[exato] 1/6 * pi^2

> sum(1/(k*k*k),k,1,oo)[exato] zeta(3)

> sum(1/(k^4),k,1,oo)[exato] 1/90 * pi^4

> sum(1/(k^5),k,1,oo)[exato] zeta(5)

> sum(1/(k^6),k,1,oo)[exato] 1/945 * pi^6

> sum(1/(k^7),k,1,infinity)[exato] zeta(7)

> sum(1/(k^8),k,1,infinity)[exato] 1/9450 * pi^8

> sum(1/(k^9),k,1,infinity)[exato] zeta(9)

> sum(1/(k^10),k,1,infinity)[exato] 1/93555 * pi^10
```

The coefficients `1/6`, `1/90`, `1/945`, `1/9450`,
`1/93555` are the familiar Bernoulli-number coefficients,
and the odd cases `zeta(3)`, `zeta(5)`, `zeta(7)`,
`zeta(9)` are printed as the function `zeta`, not as
decimals. Typed directly, `zeta` behaves the same way:

```text
> zeta(2)[exato] 1/6 * pi^2

> zeta(3)[exato] zeta(3)

> zeta(4)[exato] 1/90 * pi^4

> zeta(5)[exato] zeta(5)

> zeta(6)[exato] 1/945 * pi^6

> zeta(8)[exato] 1/9450 * pi^8

> zeta(10)[exato] 1/93555 * pi^10
```

So `sum(1/(k*k),k,1,oo)` and `zeta(2)` are two spellings
of the same answer, and `sum(1/(k^5),k,1,oo)` and
`zeta(5)` are two spellings of the same unevaluated
name. The `p = 1` case is the exception, handled in
§7.9: `sum(1/k,k,1,oo)` is refused as divergent, while
`zeta(1)` typed directly is printed as the symbol
`zeta(1)`. The relation between the finite and infinite
forms is the subject of §7.12.

A shifted lower bound subtracts the head terms, exactly
as in the finite case:

```text
> sum(1/(k*k),k,2,infinity)[exato] -1 + 1/6 * pi^2

> sum(1/(k*k),k,3,infinity)[exato] -5/4 + 1/6 * pi^2

> sum(1/(k*k*k),k,2,infinity)[exato] -1 + zeta(3)

> sum(1/(k^4),k,2,infinity)[exato] -1 + 1/90 * pi^4

> sum(1/(k^5),k,2,infinity)[exato] -1 + zeta(5)

> sum(1/(k^6),k,2,infinity)[exato] -1 + 1/945 * pi^6

> sum(1/(k*k*k),k,3,infinity)[exato] -9/8 + zeta(3)
```

The head terms are `1` for `lo = 2` and `1 + 1/2^p`
for `lo = 3` (`5/4` for `p = 2`, `9/8` for `p = 3`).
The infinite `p`-series is therefore the finite
`harmonic_number(n,p)` formula with `n -> infinity`:
the head subtraction survives, and `harmonic_number`
is replaced by `zeta(p)` (or its `pi` form for even
`p`). The engine does not print `harmonic_number`
with an infinite argument for these cases — the
`Infinity` capitalisation quirk above is the only
exception.

### 7.7.2 Geometric and alternating infinite sums

Geometric sums with ratio below `1` in absolute value
close at infinity, with the tail term gone:

```text
> sum(1/2^k,k,1,infinity)[exato] 1

> sum(1/2^k,k,1,oo)[exato] 1

> sum(1/2^k,k,0,infinity)[exato] 2

> sum((1/3)^k,k,1,infinity)[exato] 1/2

> sum((1/3)^k,k,1,oo)[exato] 1/2

> sum(1/(3^k),k,1,oo)[exato] 1/2
```

The `lo = 0` form `2` counts the extra term `1` at
`k = 0`; the `lo = 1` forms are the geometric series
`r/(1-r)` for `r = 1/2` and `r = 1/3`. Geometric sums
with ratio `>= 1` in absolute value do not close, and
§7.9 shows the refusal for `2^k`.

The alternating harmonic sum closes at infinity, with
the sign convention made explicit by the exponent:

```text
> sum((-1)^(k+1)/k,k,1,infinity)[exato] log(2)

> sum((-1)^k/k,k,1,infinity)[exato] -log(2)
```

These are the finite alternating sums of §7.4 taken to
infinity; the finite symbolic forms stayed
`<unevaluated>`, but the infinite ones are recognised.
The pure alternating sign term `sum((-1)^k,k,1,infinity)`
is not recognised as divergent in the same way —
it is refused, as §7.9 records.

### 7.7.3 Infinite telescopes

The two-factor telescopes of §7.5 close at infinity by
dropping the tail terms:

```text
> sum(1/(k*(k+1)),k,1,infinity)[exato] 1^(-1)

> sum(1/(k*(k+2)),k,1,infinity)[exato] 3/4

> sum(1/(k*k-1),k,2,infinity)[exato] 3/4

> sum(1/(k*(k+3)),k,1,infinity)[exato] 0.61

> sum(1/(k*k-4),k,3,infinity)[exato] 0.52
```

The `1^(-1)` for `1/(k*(k+1))` is the engine's
unsimplified form of `1`: the finite formula
`1 - (1+n)^(-1)` at `n -> infinity` leaves the
constant `1` written as `1^(-1)`, and `simplify`
repairs it:

```text
> simplify(sum(1/(k*(k+1)),k,1,infinity))[exato] 1

> numv(sum(1/(k*(k+1)),k,1,infinity))[aproximado] <machine-approximation> ~1.000000
condicoes:
metodo:potencia_inteira_iterada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00
```

The decimals `0.61` and `0.52` are the two-decimal
presentations of `11/18` and `25/48` (in
`format canonical`); the finite forms of §7.5 show the
constants `11/18` and `25/48` explicitly, so the
infinite values are the limits of those constants as
the tails vanish. The three-factor telescopes do not
close at infinity (§7.5.1), and the shifted harmonic
sums `1/(k+1)` and `1/(k+2)` do not close either —
they are left `<unevaluated>`, as §7.9 discusses.

### 7.7.4 The infinite lower bound is not symmetric

Only the upper bound has a special infinite treatment.
An infinite *lower* bound is substituted into the
closed-form formula, and the result is a formal
continuation, not a limit:

```text
> sum(k,k,-oo,10)[exato] -infinity

> sum(k,k,-infinity,10)[exato] -infinity

> sum(1,k,-oo,10)[exato] +infinity

> sum(k,k,1,-infinity)[exato] +infinity

> sum(k,k,-oo,10)[exato] -infinity

> product(k,k,1,-oo)[exato] gamma(-infinity) * gamma(1)^(-1)
```

`sum(k,k,-oo,10)` is the triangular formula
`1/2*hi^2 + 1/2*hi - 1/2*lo^2 - 1/2*lo` evaluated at
`lo = -infinity`, and the engine prints `-infinity`
for it. `sum(k,k,1,-infinity)` applies the same
formula at `hi = -infinity` and prints `+infinity`.
These are not statements that the sum diverges to
those values; they are the formula's behaviour at
infinity, printed as a value. The rule of the
chapter is therefore sharp: `oo` is meaningful as
`hi` in the families of §§7.7.1–7.7.3, and as `lo`
(and as `hi` in a `sum(k,k,1,-infinity)`-style
request) it is just a symbol fed to a formula. When
in doubt, ask for the infinite upper bound in the
`hi` position, with `lo` numeric.

## 7.8 Digamma and polygamma closed forms

The function `polygamma(0, x)` is the digamma function,
and it is the engine's answer for reciprocal terms
whose denominator is a general quadratic or a shifted
linear term. For `1/(1+k*k)` the answer is a
difference of digamma values at complex shifts:

```text
> sum(1/(1+k*k),k,1,n)[exato] -1/2 * I * (polygamma(0,1 + n - I) - polygamma(0,1 - I) - polygamma(0,1 + n + I) + polygamma(0,1 + I))

> sum(1/(1+k*k),k,1,10)[exato] -1/2 * I * (polygamma(0,11 - I) - polygamma(0,1 - I) - polygamma(0,11 + I) + polygamma(0,1 + I))

> sum(1/(1+k*k),k,1,infinity)[exato] -1/2 * I * (-polygamma(0,1 - I) + polygamma(0,1 + I))

> sum(1/(1+k*k),k,1,1)[exato] -1/2 * I * (polygamma(0,2 - I) - polygamma(0,1 - I) - polygamma(0,2 + I) + polygamma(0,1 + I))

> sum(1/(1+k*k),k,1,2)[exato] -1/2 * I * (polygamma(0,3 - I) - polygamma(0,1 - I) - polygamma(0,3 + I) + polygamma(0,1 + I))
```

The pattern is the digamma-shift rule of §7.6 with the
two complex roots `+/- I` of `k^2 + 1` in place of
the single real root, shifted by `lo` (so `1 +/- I` at
`lo = 1`, and plain `+/- I` at `lo = 0`): the sum from
`lo` to `hi` is
`-1/2 * I` times the difference of the digamma
differences at `hi + 1 +/- I` and `lo +/- I`. The
numeric bound `10` gives the same expression with
`n` replaced by `10`, and the infinite bound drops
the `n`-dependent terms. The `lo = 0` form shifts the
base from `1` to `0`:

```text
> sum(1/(k*k+1),k,0,n)[exato] -1/2 * I * (polygamma(0,1 + n - I) - polygamma(0,-I) + polygamma(0,I) - polygamma(0,1 + n + I))

> sum(1/(k*k+1),k,0,infinity)[exato] -1/2 * I * (-polygamma(0,-I) + polygamma(0,I))
```

Shifting the quadratic by a constant shifts the
digamma arguments by that constant. For
`1/(k*k+2*k+2) = 1/((k+1)^2 + 1)` the base is `2`
instead of `1`:

```text
> sum(1/(k*k+2*k+2),k,1,n)[exato] -1/2 * I * (polygamma(0,2 + n - I) - polygamma(0,2 - I) - polygamma(0,2 + n + I) + polygamma(0,2 + I))

> sum(1/(k*k+2*k+2),k,1,10)[exato] -1/2 * I * (polygamma(0,12 - I) - polygamma(0,2 - I) + polygamma(0,2 + I) - polygamma(0,12 + I))

> sum(1/(k*k+2*k+2),k,1,infinity)[exato] -1/2 * I * (-polygamma(0,2 - I) + polygamma(0,2 + I))
```

The general quadratic `1/(k*k+3)`, whose roots are
`+/- 1/2 * 12^(1/2) * I`, generalises the same way,
with the coefficient `-12^(-1/2) * I` in front:

```text
> sum(1/(k*k+3),k,1,n)[exato] -12^(-1/2) * I * (polygamma(0,1 + n - 1/2 * 12^(1/2) * I) - polygamma(0,1 - 1/2 * 12^(1/2) * I) - polygamma(0,1 + n + 1/2 * 12^(1/2) * I) + polygamma(0,1 + 1/2 * 12^(1/2) * I))

> sum(1/(k*k+3),k,1,infinity)[exato] -12^(-1/2) * I * (-polygamma(0,1 - 1/2 * 12^(1/2) * I) + polygamma(0,1 + 1/2 * 12^(1/2) * I))
```

The digamma values themselves are accessible, and they
tie this section to §7.6. The first digamma value is
the negative of the Euler–Mascheroni constant `gamma`
(the engine's symbol; `gamma` is also the name of the
gamma function, distinguished by argument count):

```text
> polygamma(0,1)[exato] -gamma

> polygamma(0,2)[exato] 1 - gamma

> polygamma(0,11)[exato] 7381/2520 - gamma

> polygamma(1,1)[exato] 1/6 * pi^2
```

`polygamma(0,11) = 7381/2520 - gamma` is exactly the
fact that `sum(1/k,k,1,10) = polygamma(0,11) -
polygamma(0,1)` equals `7381/2520`, the canonical
form of `harmonic_number(10)` (§7.12): the `-gamma`
terms cancel in the difference. And `polygamma(1,1) =
1/6 * pi^2` is the first derivative of the digamma
at `1`, equal to `zeta(2)` — the polygamma family
contains the `p`-series of §7.7.1 as its first
derivative at the integer points.

The digamma forms are presented in full even for a
single term. `sum(1/(1+k*k),k,1,1)` is not `1/2`; it
is the digamma difference above with `n = 1`. The
engine prefers the uniform formula to the evaluated
term, for this family. A related inconvenience is
that `numv` refuses to evaluate the infinite digamma
closed form:

```text
> numv(sum(1/(1+k*k),k,1,infinity))recusado: operacao nao suportada pelo motor
```

The closed form exists, the refusal has no named
reason, and `numv` of the finite sum is not a way
round it in the probes captured. The digamma answer
is the answer; it is not numerically reducible by
this command.

## 7.9 Divergent sums: the named refusal

The engine refuses some infinite sums, and the refusal
is always the same line:

```text
> sum(1/k,k,1,infinity)recusado: operacao nao suportada pelo motor <sum_divergent>

> sum(1/k,k,1,oo)recusado: operacao nao suportada pelo motor <sum_divergent>

> sum(k,k,1,infinity)recusado: operacao nao suportada pelo motor <sum_divergent>

> sum(k^2,k,1,oo)recusado: operacao nao suportada pelo motor <sum_divergent>

> sum(1,k,1,infinity)recusado: operacao nao suportada pelo motor <sum_divergent>

> sum(2^k,k,1,infinity)recusado: operacao nao suportada pelo motor <sum_divergent>

> sum((-1)^k,k,1,infinity)recusado: operacao nao suportada pelo motor <sum_divergent>

> sum(k,k,1,+oo)recusado: operacao nao suportada pelo motor <sum_divergent>
```

The tag is `recusado` (refused), the reason is
`operacao nao suportada pelo motor` (operation not
supported by the engine), and the named reason is
`<sum_divergent>`. There is no `[exato]`, no
`<unevaluated>`, and no value: the request is
recognised as divergent and not evaluated. The
inventory above covers the `p = 1` harmonic sum, the
polynomial sums `k` and `k^2`, the constant sum `1`,
the geometric sum with ratio `2`, and the alternating
sign term. The `n_sum` entry point refuses identically:

```text
> n_sum(1/k,k,1,infinity)recusado: operacao nao suportada pelo motor <sum_divergent>
```

### 7.9.1 What is *not* refused

The refusal is a recognition, not a divergence test.
Several sums that diverge mathematically are left
`<unevaluated>` instead:

```text
> sum(1/(k+1),k,1,oo)[exato] <unevaluated> sum(pow(add(1,k),-1),list(k,1,+infinity))

> sum(1/(k+1),k,1,infinity)[exato] <unevaluated> sum(pow(add(1,k),-1),list(k,1,+infinity))

> sum(1/(2*k),k,1,oo)[exato] <unevaluated> sum(pow(mul(2,k),-1),list(k,1,+infinity))

> sum(1/(k*(k+1)*(k+2)),k,1,infinity)[exato] <unevaluated> sum(pow(mul(k,add(1,k),add(2,k)),-1),list(k,1,+infinity))

> sum(sin(k),k,1,infinity)[exato] <unevaluated> sum(sin(k),list(k,1,+infinity))
```

`sum(1/(k+1),k,1,oo)` diverges exactly as
`sum(1/k,k,1,oo)` does — it is the same harmonic sum
with one term dropped — but the engine refuses the
`1/k` form and echoes the `1/(k+1)` form. The
difference is in the pattern the divergence detector
matches, not in the mathematics. Similarly,
`sum(1/(k*(k+1)*(k+2)),k,1,infinity)` converges, and
the engine still leaves it `<unevaluated>` (§7.5.1).
An `<unevaluated>` infinite sum therefore tells you
nothing about convergence: it is a request the engine
did not recognise, neither as convergent nor as
divergent. The only safe reading of §7.9 is
positive: `<sum_divergent>` means the engine
recognised the divergence of *this* term with
*these* bounds. Its absence means nothing at all.

Products show the contrast most sharply. In every
probe for this chapter, an infinite product was
either closed (to `0` or `1`, §7.11) or left
`<unevaluated>`; no `<product_divergent>` refusal
appeared. The divergent-product notion that
`sum` has with `<sum_divergent>` does not seem to
have a product counterpart in the captured
behaviour — `product(k,k,1,oo)` and
`product(2,k,1,oo)` are echoed, not refused, even
though the corresponding sums are refused. Do not
import the sum refusal into products.

The arity and variable errors of §7.1 are distinct
from divergence: `sum(k,k,1)` is `erro[aridade]`,
`sum(k,1,1,10)` is `<variable_expected_got_value>`,
and only a well-formed request with an infinite upper
bound can be `<sum_divergent>`.

## 7.10 Products: factorials, gamma ratios, and telescoping

The product of the integers is the factorial, and the
engine writes it as a gamma ratio:

```text
> product(k,k,1,10)[exato] 3628800

> product(k,k,1,n)[exato] gamma(1 + n) * gamma(1)^(-1)

> product(k,k,2,10)[exato] 3628800

> product(k,k,2,n)[exato] gamma(1 + n) * gamma(2)^(-1)

> product(k,k,3,10)[exato] 1814400

> product(k,k,3,n)[exato] gamma(1 + n) * gamma(3)^(-1)
```

`gamma(1) = 1` and `gamma(2) = 1`, so the `lo = 1`
and `lo = 2` products coincide (both are `n!`), and
`simplify` drops the unit factors:

```text
> gamma(1)[exato] 1

> gamma(2)[exato] 1

> gamma(3)[exato] 2

> gamma(11)[exato] 3628800

> gamma(12)[exato] 39916800

> simplify(product(k,k,1,n))[exato] gamma(1 + n)

> simplify(product(k,k,2,n))[exato] gamma(1 + n)

> simplify(product(k,k,3,n))[exato] gamma(1 + n) * 1/2
```

`product(k,k,3,n) = n! / 2! = n!/2`, and the
`simplify` form shows the `1/2` explicitly. The
shifted factorials are the same ratio with the shift
in the first gamma:

```text
> product(k+1,k,1,10)[exato] 39916800

> product(k+1,k,1,n)[exato] gamma(2 + n) * gamma(2)^(-1)

> product(k+2,k,1,n)[exato] gamma(3 + n) * gamma(3)^(-1)

> product(k-1,k,2,10)[exato] 362880

> product(k-1,k,2,n)[exato] gamma(n) * gamma(1)^(-1)
```

`product(k-1,k,2,n)` runs over `1, 2, ..., n-1`, so it
is `(n-1)! = gamma(n)`. The general rule is that a
product of a linear term `k + a` over `lo` to `hi` is
`gamma(hi + a + 1) / gamma(lo + a)`, printed as the
ratio above. Products that are not linear in the
dummy behave differently, and the difference is
striking:

```text
> product(k^2,k,1,10)[exato] 13168189440000

> product(k^2,k,1,n)[exato] <unevaluated> product(k^2,list(k,1,n))

> product(k^2,k,1,3)[exato] 36

> product(2*k,k,1,10)[exato] 3715891200

> product(2*k,k,1,n)[exato] <unevaluated> product(2 * k,list(k,1,n))

> product(k*x,k,1,10)[exato] 3628800 * x^10

> product(k*x,k,1,n)[exato] <unevaluated> product(k * x,list(k,1,n))
```

For numeric bounds these evaluate, often by expanding
and collecting: `product(k^2,k,1,3) = 1 * 4 * 9 = 36`,
and `product(k*x,k,1,10)` factors the free variable
out as `x^10`. For symbolic `n`, the engine leaves
them `<unevaluated>`, even though
`product(k^2,k,1,n) = (n!)^2` and
`product(k*x,k,1,n) = x^n * n!` are as writable as
the linear cases. The product rule, in this engine,
is a linear-term rule plus a geometric-term rule
(§7.4), and it does not compose the two. The same
limitation appears with the other linear families:

```text
> product(2*k+1,k,1,10)[exato] 13749310575

> product(2*k+1,k,1,n)[exato] <unevaluated> product(2 * k + 1,list(k,1,n))

> product(k*k+1,k,1,3)[exato] 100

> product(k*k+1,k,1,10)[exato] 44019244100000
```

The numeric products are exact integers; the symbolic
ones are echoes. The reader should not expect
`product(2*k+1,k,1,n)` to close merely because
`product(k+1,k,1,n)` does.

### 7.10.1 Telescoping products

A ratio of linear terms telescopes in the same way as
a ratio in a sum, but the engine's answer is a gamma
ratio, not a single factor:

```text
> product((k+1)/k,k,1,10)[exato] gamma(12) * gamma(2)^(-1) * (gamma(11) * gamma(1)^(-1))^(-1)

> product((k+1)/k,k,1,n)[exato] gamma(2 + n) * gamma(2)^(-1) * (gamma(1 + n) * gamma(1)^(-1))^(-1)

> product(k/(k+1),k,1,10)[exato] gamma(11) * gamma(1)^(-1) * (gamma(12) * gamma(2)^(-1))^(-1)

> product(k/(k+1),k,1,n)[exato] gamma(1 + n) * gamma(1)^(-1) * (gamma(2 + n) * gamma(2)^(-1))^(-1)

> product(k/(k+2),k,1,10)[exato] gamma(11) * gamma(1)^(-1) * (gamma(13) * gamma(3)^(-1))^(-1)

> product(k/(k+2),k,1,n)[exato] gamma(1 + n) * gamma(1)^(-1) * (gamma(3 + n) * gamma(3)^(-1))^(-1)
```

The raw form is the product of the two linear-term
gamma ratios, one inverted. `simplify` reduces the
numeric cases to the telescoped value and the symbolic
cases to a two-gamma ratio:

```text
> simplify(product((k+1)/k,k,1,10))[exato] 11

> simplify(product(k/(k+1),k,1,10))[exato] 0.09

> simplify(product(k/(k+2),k,1,10))[exato] 0.02

> simplify(product((k+1)/k,k,1,n))[exato] gamma(2 + n) * gamma(1 + n)^(-1)

> simplify(product(k/(k+1),k,1,n))[exato] gamma(1 + n) * gamma(2 + n)^(-1)

> simplify(product(k/(k+2),k,1,n))[exato] 2 * gamma(1 + n) * gamma(3 + n)^(-1)
```

`product((k+1)/k,k,1,10)` is `11/1 = 11`; the
`simplify` form is the telescoped value, and the
`eval` wrapper gives the same `11`. The symbolic
`simplify` forms are still gamma ratios —
`gamma(2+n)/gamma(1+n)` is `n+1` in disguise, but
the engine does not unwrap it. The decimals `0.09`
and `0.02` are the two-decimal presentations of
`1/11` and `1/55` respectively. The reciprocal
product is the reciprocal factorial:

```text
> product(1/k,k,1,10)[exato] 0.00

> product(1/k,k,1,2)[exato] 1/2

> product(1/k,k,1,3)[exato] 0.17

> product(1/k,k,1,4)[exato] 0.04

> simplify(product(1/k,k,1,10))[exato] 0.00
```

`product(1/k,k,1,10) = 1/3628800`, and in `format
canonical` it is `1/3628800`; in the default
presentation it rounds to `0.00`. This is the
presentation loss of §7.14 at its most extreme: a
nonzero product printed as zero, with the `[exato]`
tag intact. The constant-term products show the
same unsimplified habit as sums:

```text
> product(1,k,1,10)[exato] 1

> product(1,k,1,n)[exato] 1^n

> product(2,k,1,10)[exato] 1024

> product(2,k,1,n)[exato] 2^n

> product(x,k,1,10)[exato] x^10

> product(x,k,1,n)[exato] x^n
```

`product(1,k,1,n)` is `1^n`, not `1`: the engine
records the count in the exponent and leaves the
simplification to `simplify` or to the reader.

## 7.11 Infinite products and zero factors

A single zero factor makes a finite product zero, and
the engine detects it from the range, not by
evaluating the term everywhere:

```text
> product(k,k,0,10)[exato] 0

> product(k-1,k,1,10)[exato] 0

> product(k-2,k,1,10)[exato] 0

> product(0,k,1,10)[exato] 0

> product(k,k,-2,2)[exato] 0

> product(k-1,k,2,10)[exato] 362880
```

`product(k-1,k,1,10)` is `0` because the term at
`k = 1` is `0`; `product(k-1,k,2,10)` avoids that
term and is `9! = 362880`. `product(k,k,0,10)` is
`0` because `lo = 0` includes the factor `0`, unlike
the polynomial sum of §7.2, where the added term
was harmless. The infinite constant-factor products
are decided by the factor itself:

```text
> product(1,k,1,oo)[exato] 1

> product(0,k,1,oo)[exato] 0

> product(1,k,1,infinity)[exato] 1
```

Some infinite products close to `0`, because the
factors tend to `0` fast enough or telescope to a
vanishing ratio:

```text
> product(1/k,k,1,infinity)[exato] 0

> product(1/k,k,1,oo)[exato] 0

> product(1/(k*k),k,1,infinity)[exato] 0

> product(1/(k*k),k,1,oo)[exato] 0

> product(k/(k+1),k,1,infinity)[exato] 0

> product(k/(k+2),k,1,infinity)[exato] 0

> product(k/(k+2),k,1,oo)[exato] 0
```

`product(k/(k+1),k,1,n)` is `1/(n+1)` in disguise
(§7.10.1), and its limit is `0`; the engine
recognises the limit for the `k/(k+1)` and
`k/(k+2)` families and for the reciprocal
families. But the natural counterpart
`product((k+1)/k,k,1,infinity)`, whose finite
values grow as `n+1`, is not evaluated:

```text
> product((k+1)/k,k,1,infinity)[exato] <unevaluated> product(mul(add(k,1),pow(k,-1)),list(k,1,+infinity))

> product((k+1)/k,k,1,oo)[exato] <unevaluated> product(mul(add(k,1),pow(k,-1)),list(k,1,+infinity))

> product(k,k,1,infinity)[exato] <unevaluated> product(k,list(k,1,+infinity))

> product(k,k,1,oo)[exato] <unevaluated> product(k,list(k,1,+infinity))

> product(2,k,1,oo)[exato] <unevaluated> product(2,list(k,1,+infinity))

> product(2^k,k,1,infinity)[exato] <unevaluated> product(pow(2,k),list(k,1,+infinity))

> product(1/2^k,k,1,infinity)[exato] <unevaluated> product(mul(1,pow(pow(2,k),-1)),list(k,1,+infinity))

> product(1/(k+1),k,1,infinity)[exato] <unevaluated> product(mul(1,pow(add(k,1),-1)),list(k,1,+infinity))

> product((k*k+1),k,1,infinity)[exato] <unevaluated> product(add(mul(k,k),1),list(k,1,+infinity))

> product(sin(k),k,1,oo)[exato] <unevaluated> product(sin(k),list(k,1,+infinity))
```

The infinite product side of the chapter is therefore
much thinner than the infinite sum side. Only the
families that telescope to `0`, or that are constant
`1` or `0`, close. Everything else — the factorial
itself, the geometric products, the reciprocal
`1/(k+1)`, the quadratic `k*k+1` — is echoed. There
is no product analogue of `<sum_divergent>` (§7.9);
the engine's only way of saying "this infinite
product is not handled" is `<unevaluated>`, and it
does not distinguish the divergent `product(k,k,1,oo)`
from the convergent-but-unrecognised
`product((k+1)/k,k,1,oo)`.
`product(1,k,1,oo)` is `1` because the factor is `1`,
not because the range is empty. The finite
empty-product rule of §7.2.1 is the different case
`lo > hi`.

## 7.12 `harmonic_number` and `zeta`: the junction

The finite and infinite forms of this chapter meet at
two functions. `harmonic_number(n,p)` is the finite
generalised harmonic sum, and `zeta(p)` is its
infinite limit:

```text
> sum(1/k,k,1,n)[exato] harmonic_number(n)

> sum(1/(k*k),k,1,n)[exato] harmonic_number(n,2)

> sum(1/(k*k*k),k,1,n)[exato] harmonic_number(n,3)

> sum(1/(k*k),k,1,oo)[exato] 1/6 * pi^2

> sum(1/(k*k*k),k,1,oo)[exato] zeta(3)

> zeta(2)[exato] 1/6 * pi^2

> zeta(3)[exato] zeta(3)
```

For `p >= 2`, `sum(1/k^p,k,1,n) = harmonic_number(n,p)`
and `sum(1/k^p,k,1,oo) = zeta(p)`, with the even
`p` values printed in `pi` form and the odd values
printed as `zeta(p)` (§7.7.1). The function
`harmonic_number` typed directly behaves
asymmetrically between order `1` and higher orders:

```text
> harmonic_number(10)[exato] 2.93

> harmonic_number(4)[exato] 2.08

> harmonic_number(3)[exato] 1.83

> harmonic_number(5)[exato] 2.28

> harmonic_number(2)[exato] 3/2

> harmonic_number(1)[exato] 1

> harmonic_number(0)[exato] 0

> harmonic_number(10,2)[exato] harmonic_number(10,2)

> harmonic_number(10,3)[exato] harmonic_number(10,3)

> harmonic_number(4,2)[exato] harmonic_number(4,2)

> harmonic_number(n)[exato] harmonic_number(n)

> harmonic_number(n,2)[exato] harmonic_number(n,2)
```

Order `1` with a numeric argument evaluates (to a
two-decimal presentation; `harmonic_number(10)` is
`7381/2520` in `format canonical`, and
`harmonic_number(4)` is `25/12`), while order `>= 2`
with a numeric argument stays symbolic, even for
`harmonic_number(10,2)`, whose value is the finite
sum `sum(1/(k*k),k,1,10) = 1968329/1270080`. The
engine evaluates the order-`1` harmonic number
directly, but it does not evaluate the higher-order
ones directly; it evaluates them only when they
arrive as a `sum` with a numeric upper bound (§7.6).
The one-argument `harmonic` name appears in the
corpus with the same order-`1` values
(`harmonic(4)` prints `2.08`); this chapter uses
`harmonic_number`, the form that `sum` produces.

`numv` is the bridge from the symbolic names to
decimals, and it reports the same value by either
route:

```text
> numv(harmonic_number(10))[aproximado] ~2.928968

> numv(zeta(3))[aproximado] ~1.202057

> numv(sum(1/(k*k*k),k,1,infinity))[aproximado] ~1.202057

> numv(sum(1/(k*k),k,1,10))[aproximado] <machine-approximation> ~1.549768
condicoes:
metodo:folha_exata
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00
```

`zeta(3)` and the infinite sum that equals it give
the same approximation `~1.202057`, as they must.
`numv` of a `sum` carries the conditions block of
Chapter 5; `numv` of a bare `harmonic_number` or
`zeta` call prints the bare `~` value with no block
in the captures above. The distinction is about
which object was passed, not about accuracy.

The `zeta` function also has values outside the
`p`-series range, and they are printed as the
engine knows them:

```text
> zeta(1)[exato] zeta(1)

> zeta(0)[exato] -1/2

> zeta(-1)[exato] -0.08

> zeta(-2)[exato] 0

> zeta(-3)[exato] 0.01

> zeta(-4)[exato] 0

> zeta(2,2)recusado: entrada invalida para esta operacao <fn_arity_invalid>
```

`zeta(1)` typed directly is the symbol `zeta(1)`, not
a refusal — the `<sum_divergent>` refusal of
§7.9 belongs to `sum(1/k,k,1,oo)`, not to the
function. `zeta(2,2)` is an arity refusal with the
named reason `<fn_arity_invalid>`, because `zeta`
takes one argument here. The negative values are
two-decimal presentations of the Bernoulli numbers
(`zeta(-1) = -1/12`, printed `-0.08`); the chapter
quotes them as printed and does not re-derive them.

## 7.13 Declared functions, free variables, and `n_sum` / `n_product`

A declared function expands term by term for numeric
bounds, exactly as `sin` and `exp` did in §7.3.1, and
stays `<unevaluated>` for symbolic bounds:

```text
> f=function(x)declared: f = function(x)

> sum(f(x),x,1,3)[exato] f(1) + f(2) + f(3)

> sum(f(x)*x,x,1,3)[exato] f(1) + 2 * f(2) + 3 * f(3)

> eval(sum(f(x),x,1,3))[exato] f(1) + f(2) + f(3)

> product(f(x),x,1,3)[exato] f(1) * f(2) * f(3)

> eval(product(f(x),x,1,3))[exato] f(1) * f(2) * f(3)

> sum(f(x),x,1,n)[exato] <unevaluated> sum(f(x),list(x,1,n))

> product(f(x),x,1,n)[exato] <unevaluated> product(f(x),list(x,1,n))
```

The dummy-mismatch case shows that the substitution
is by the second argument, not by the function's
parameter: if the term mentions a variable other than
the dummy, that variable is free:

```text
> g=function(y)declared: g = function(y)

> sum(g(y),x,1,3)[exato] 3 * g(y)

> product(g(y),x,1,3)[exato] g(y)^3

> sum(g(y),y,1,3)[exato] g(1) + g(2) + g(3)
```

`sum(g(y),x,1,3)` sums the constant `g(y)` three
times; `sum(g(y),y,1,3)` substitutes `y`. This is
§7.2.3's free-variable rule, now for a declared
function. The declaration itself prints
`declared: f = function(x)` and persists for the
session, as in the other chapters.

The `n_sum` and `n_product` entry points take the
same four arguments and share the exact rules of
`sum` and `product` for symbolic bounds, but for
concrete bounds they report a `<direct>` numeric
result with a conditions block:

```text
> n_sum(k^2,k,1,10)[exato] <direct> 385
condicoes:
convergencia:verificada

> n_sum(1/(k*k*k),k,1,n)[exato] harmonic_number(n,3)

> n_sum(1/(k*k*k),k,1,10)[exato] <direct> 1.20
condicoes:
convergencia:verificada

> n_sum(1/(k*k),k,1,10)[exato] <direct> 1.55
condicoes:
convergencia:verificada

> n_sum(1/k,k,1,10)[exato] <direct> 2.93
condicoes:
convergencia:verificada

> n_sum(sin(k),k,1,6)[aproximado] <direct> -0.10
condicoes:
convergencia:verificada

> n_product(k,k,1,10)[exato] <direct> 3628800
condicoes:
convergencia:verificada

> n_product(k,k,1,n)[exato] gamma(1 + n) * gamma(1)^(-1)

> n_product(1/(k*k),k,1,infinity)[exato] 0
```

The `<direct>` marker and the `convergencia:verificada`
condition distinguish the `n_` forms from `sum` and
`product`, whose concrete results carry no conditions
block. The marker and condition appear only for
concrete finite numeric bounds: symbolic results such
as `n_sum(1/(k*k*k),k,1,n)` and infinite results such
as `n_product(1/(k*k),k,1,infinity)` carry neither.
The mathematics is the same — `n_sum(1/(k*k),k,1,10)`
is the `1.55` of §7.6, `n_product(k,k,1,n)` is the
gamma ratio of §7.10, and `n_sum(1/k,k,1,infinity)`
is refused with `<sum_divergent>` just as `sum` is.
This chapter's main line is `sum` and `product`;
`n_sum` and `n_product` are the numeric-presentation
counterparts, to be used when the conditions block
and the `<direct>` marker are wanted. The
`convergencia:verificada` line is printed even for
`n_sum(sin(k),k,1,6)`, a finite sum with no
convergence question; the condition is a property of
the `n_` entry point, not a mathematical certificate.

## 7.14 Presentation: two decimals, `format canonical`, `simplify`, `numv`

Everything in this chapter was captured in the default
session format, in which certain exact rationals print
to two decimal places. The tag remains `[exato]` in
both cases; the decimal is a presentation of an exact
rational, as Chapter 5 explained for integrals:

```text
> sum(1/(k*k),k,1,10)[exato] 1.55

> sum(1/(k*k),k,1,2)[exato] 5/4

> sum(1/(k*k),k,1,3)[exato] 1.36

> sum(1/2^k,k,1,10)[exato] 1.00

> harmonic_number(10)[exato] 2.93

> product(1/k,k,1,10)[exato] 0.00
```

The switch that restores exact fractions is
`format canonical`, which also prints the internal
prefix-tree form for compound objects:

```text
> format canonical
> sum(1/(k*k),k,1,10)[exato] 1968329/1270080

> sum(1/k,k,1,10)[exato] add(polygamma(0,11),mul(-1,polygamma(0,1)))

> harmonic_number(10)[exato] 7381/2520

> sum(1/(k*(k+1)),k,1,10)[exato] 10/11

> sum(1/(2*k),k,1,10)[exato] 7381/5040

> product(1/k,k,1,10)[exato] 1/3628800

> sum(1/(k*(k+1)),k,1,infinity)[exato] pow(1,-1)
```

The `format canonical` line itself prints nothing
beyond the prompt; the effect appears on the next
result. Returning to a non-canonical format restores
the two-decimal presentation:

```text
> format pretty
> sum(1/(k*k),k,1,10)[exato] 1.55
```

The chapter quotes default-format results as printed,
and uses `format canonical` only to identify the
exact rational behind a decimal when the distinction
matters — most urgently for `product(1/k,k,1,10)`,
whose default `0.00` hides `1/3628800`. The
`1^(-1)` of §7.7.3 is also shown here as `pow(1,-1)`
in canonical form: the quirk is in the value's
presentation, not in the format.

`simplify` changes the *form* of a closed result
without changing its value, and `eval` mostly leaves
the bare result alone:

```text
> simplify(sum(k^2,k,1,n))[exato] 1/6 * n * (n + 1) * (2 * n + 1)

> simplify(sum(1/(k*(k+1)),k,1,n))[exato] n * (n + 1)^(-1)

> simplify(sum(1/k,k,1,n))[exato] harmonic_number(n)

> simplify(product(k,k,1,n))[exato] gamma(1 + n)

> simplify(product((k+1)/k,k,1,10))[exato] 11

> simplify(sum(1/(k*(k+1)),k,1,infinity))[exato] 1

> eval(product((k+1)/k,k,1,10))[exato] 11

> eval(product(k,k,1,n))[exato] gamma(1 + n) * gamma(1)^(-1)
```

`simplify` factored the polynomial, unwrapped the
`1^(-1)`, and cancelled the unit gamma factors, but
it did not unwrap `gamma(2+n)/gamma(1+n)` into `n+1`
(§7.10.1). `eval` collapses the numeric telescoping
product to `11` but leaves the gamma ratio of
`product(k,k,1,n)` untouched. `numv`, by contrast,
is the only route to a genuine decimal
approximation, with the `[aproximado]` tag (§7.12).

## 7.15 A worked session

The pieces assemble into a single session that shows
the chapter's three outcomes side by side. The first
three sums close in the familiar forms; the fourth
is a digamma form; the fifth is refused; the sixth
is left unevaluated:

```text
> sum(k,k,1,10)[exato] 55

> sum(k*k,k,1,10)[exato] 385

> sum(1/(k*k),k,1,10)[exato] 1.55

> sum(1/(1+k*k),k,1,10)[exato] -1/2 * I * (polygamma(0,11 - I) - polygamma(0,1 - I) - polygamma(0,11 + I) + polygamma(0,1 + I))

> sum(1/k,k,1,oo)recusado: operacao nao suportada pelo motor <sum_divergent>

> sum(sin(k),k,1,n)[exato] <unevaluated> sum(sin(k),list(k,1,n))

> product(k,k,1,10)[exato] 3628800

> product((k+1)/k,k,1,10)[exato] gamma(12) * gamma(2)^(-1) * (gamma(11) * gamma(1)^(-1))^(-1)

> simplify(product((k+1)/k,k,1,10))[exato] 11
```

Read top to bottom, the session is the chapter in
miniature: a polynomial sum, a reciprocal-power sum
in decimal presentation, a digamma sum, a divergent
refusal, an unevaluated echo, a factorial product,
and a telescoping product that needs `simplify` to
show its value. Nothing in the session required
rebuilding or inspecting the engine; every line is
the binary answering a typed request.

## 7.16 Summary

- `sum(term, k, lo, hi)` and `product(term, k, lo,
  hi)` take exactly four arguments. The second
  argument is a dummy variable, never a number
  (`<variable_expected_got_value>`), an expression
  (`<variable_expected_got_operator>`), or a constant
  (`<variable_expected_got_constant>`);
  wrong argument counts are `erro[aridade]`.
- `lo` and `hi` are inclusive. A numeric empty range
  (`lo > hi`) gives `0` for `sum` and `1` for
  `product`. Symbolic bounds are substituted into
  closed forms without an order check, so reversed
  symbolic ranges give formal expressions such as
  `sum(1,k,n,1) = 2 - n`, not the empty value.
- Polynomial terms sum to polynomials in `hi`:
  `sum(k^3,k,1,n) = 1/4*n^4 + 1/2*n^3 + 1/4*n^2`.
  Geometric terms sum to the geometric formula.
  Non-closing finite sums expand term by term for
  numeric bounds and stay `<unevaluated>` for
  symbolic bounds.
- Two-factor telescopes reduce to a constant plus a
  tail of `n^(-1)` terms; three-factor telescopes
  reduce only to polygamma differences. The
  quadratic reciprocal `1/(1+k*k)` sums to a
  digamma difference at complex shifts, and
  `sum(1/k,k,1,n) = harmonic_number(n)` while
  `sum(1/k,k,1,hi) = polygamma(0,hi+1) -
  polygamma(0,lo)` for numeric bounds.
- The upper bound `oo`, `inf`, and `infinity`
  (lowercase) are the same infinite bound; `Infinity`,
  `Inf`, and `INF` are ordinary symbols. The `p`-series gives
  `pi^2/6, zeta(3), pi^4/90, zeta(5), pi^6/945, ...`
  for `p = 2, 3, 4, 5, 6, ...`. The infinite lower
  bound is formal substitution, not a limit.
- Divergent infinite sums that the engine recognises
  are refused with `recusado: operacao nao
  suportada pelo motor <sum_divergent>` — but
  `sum(1/(k+1),k,1,oo)` and `sum(sin(k),k,1,oo)`
  are left `<unevaluated>` instead. `<unevaluated>`
  is not a convergence claim. No
  `<product_divergent>` appeared in the probes.
- Products of linear terms are gamma ratios:
  `product(k,k,1,n) = gamma(1+n) * gamma(1)^(-1)`,
  and `simplify` cancels the unit gammas. Telescoping
  products are gamma ratios until `simplify` is
  applied. A zero factor makes a finite product `0`;
  the infinite products `1/k`, `1/(k*k)`, `k/(k+1)`,
  and `k/(k+2)` close to `0`, while the factorial
  and geometric infinite products are left
  `<unevaluated>`.
- `harmonic_number(n,p)` is the finite form of the
  `p`-series and `zeta(p)` its infinite limit;
  `harmonic_number` of order `1` evaluates for
  numeric arguments, higher orders stay symbolic.
- Default presentation rounds some exact rationals to
  two decimals, still tagged `[exato]`; `format
  canonical` restores the fractions. `n_sum` and
  `n_product` share the exact rules and report
  results for concrete finite numeric bounds as
  `<direct>` with a `convergencia:verificada`
  condition; symbolic and infinite `n_` results
  carry neither marker nor condition.

### Satellite faces of `sum_product`

Beyond `sum`/`product`, the `calculus/sum_product.hpp` faces are
exposed as expression calls. Orthogonal-polynomial factories take a
non-negative integer degree and return the closed form:

```text
> legendre_p(2,x)[exato] 3/2 * x^2 - 1/2
> chebyshev_t(3,x)[exato] 4 * x^3 - 3 * x
> chebyshev_u(2,x)[exato] 4 * x^2 - 1
> hermite_h(2,x)[exato] 4 * x^2 - 2
> laguerre_l(2,x)[exato] 1/2 * x^2 - 2 * x + 1
```

The exact integer toolkit returns `Integer` values, with refusals
named by `FailureKind`/`FailureDetail`:

```text
> factorial(5)[exato] 120
> binomial_coefficient(5,2)[exato] 10
> primeQ(17)[exato] 1
> is_prime(17)[exato] 1
> euler_phi(12)[exato] 4
```

`finite_difference(f,x[,step[,order]])`, `hyperexpand(e)`,
`gosper(term,idx)` (telescoping certificate) and `guess(term,idx)`
complete the set; `guess` currently refuses with
`<guess_outside_slice>` (its slice is a named refusal, not a value).
Accessors `sum_term`/`sum_index`/`sum_lower`/`sum_upper` read an
unevaluated `sum` node (they refuse if the argument is not one); the
`product_*` accessors stay TU-local and are not exposed. Not yet
exposed: `laguerre_l_alpha`, `multinomial_coefficient`, `mod_pow`,
`modular_inverse`, `chinese_remainder`, `convergence_analysis`.

### Quick reference

```text
sum(k,k,1,n)                 1/2 * n^2 + 1/2 * n
sum(k*k,k,1,n)               1/3 * n^3 + 1/2 * n^2 + 1/6 * n
sum(k^3,k,1,n)               1/4 * n^4 + 1/2 * n^3 + 1/4 * n^2
sum(2^k,k,1,n)               2 * (-1 + 2^n)
sum(1/k,k,1,n)               harmonic_number(n)
sum(1/(k*k),k,1,n)           harmonic_number(n,2)
sum(1/(k*(k+1)),k,1,n)      1 - (1 + n)^(-1)
sum(1/(1+k*k),k,1,n)         -1/2 * I * (polygamma differences at 1 +/- I)
sum(1/(k*k),k,1,oo)          1/6 * pi^2
sum(1/(k*k*k),k,1,oo)         zeta(3)
sum(1/k,k,1,oo)              recusado ... <sum_divergent>
sum(sin(k),k,1,n)            <unevaluated> sum(sin(k),list(k,1,n))
product(k,k,1,n)             gamma(1 + n) * gamma(1)^(-1)
product(k,k,1,10)            3628800
product((k+1)/k,k,1,10)      gamma(12) * gamma(2)^(-1) * (gamma(11) * gamma(1)^(-1))^(-1)
simplify(product((k+1)/k,k,1,10))   11
product(1/k,k,1,oo)          0
product(k,k,1,oo)            <unevaluated> product(k,list(k,1,+infinity))
n_sum(k^2,k,1,10)            <direct> 385   (convergencia:verificada)
```

With sums and products the chapter's question is
complete in the form the engine answers it: finite
ranges close to polynomials, harmonic numbers, gamma
ratios, and polygamma differences; infinite upper
bounds close, when they close, to `pi` powers, `zeta`
values, `log(2)`, and `0`; and everything else is
either a named refusal or an `<unevaluated>` echo
that says, exactly, that the engine has not evaluated
the request.
