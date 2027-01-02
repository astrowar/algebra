# Chapter 6 — Limits, Series, and Taylor Expansions

> *The symmath REPL (`smu_adapter`) — REPL syntax only. Every example in this
> chapter was captured by running the existing binary
> (`printf '...' | timeout 10 ./build/ui/smu_adapter`); nothing was built
> and no C++ API is used anywhere in this chapter.*

---

Three commands carry this chapter, and they do not carry it equally.

`lim` answers a question about a point (or about infinity) that the
expression itself may not inhabit: what values does `f(x)` approach as
`x` approaches `a`, without necessarily ever being `f(a)`? `taylor`
answers a different question about the same neighbourhood: how is `f`
built, order by order, out of powers of `x - x0`? And `O(...)`, which
is not a command you can type at all, is the remainder that `taylor`
prints to say *where the building stops*: everything not written out
is of order `(x - x0)^n` or smaller. The first two are entered. The
third is read.

That asymmetry is the first thing to internalise, and it is the
subject of the whole chapter. A limit can be `1` while the expression
is `0/0` at the point; a Taylor expansion can be a perfect geometric
progression while the function has a pole one step away from the
centre; `O(x^3)` can hide a term of exactly the size you care about if
you have misread what `n` means. The REPL will not warn you about any
of this. It prints `[exato]`, or `ausente`, or a refusal with a named
reason, and it moves on. This chapter is a record of what it actually
prints — captured, not idealised — for the cases a textbook would
set: two-sided and one-sided limits, infinities, the indeterminate
forms `0/0` and `1^∞`, Maclaurin and shifted Taylor expansions, big-O
remainders, the differentiation of a series, the refusals for
oscillation and non-existence, and the `assume` declarations that
sometimes (but not always) change the answer.

The banner and the prompt are as in Chapter 1:

```text
sm-ui 0.1 (rev a358a6d8) | nucleo C99 puro | catalogo confirmado: 174 funcs, 3 consts | digite ':help'

> lim(sin(x)/x,x,0)[exato] <exists> 1

>
```

`:help` lists the calculus family as `diff(f,x[,n]) intg(f,x[,a,b])
lim(f,x,a) taylor(f,x,x0,n)`. Note what the help line does *not*
show: the fourth argument of `lim`, the direction, which is real and
which §6.1 is devoted to. The help is a catalogue, not a complete
grammar. The transcripts below are the grammar.

## 6.1 `lim(f, x, a)` — the shape of the answer

The signature, as it behaves:

```text
lim(f, x, a)           -- two-sided limit as x -> a
lim(f, x, a, 1)        -- right-hand limit: x -> a from above
lim(f, x, a, -1)       -- left-hand limit: x -> a from below
lim(f, x, a, 0)        -- two-sided, written explicitly
```

The fourth argument, when present, is not a tolerance, a step, or a
precision. It is a direction, and it takes the three values
`1`, `-1`, and `0` — evaluated numerically, so integer-valued
forms such as `1.0`, `0.0`, `-1.0`, and `1+0` are accepted
too. Anything else is refused before any mathematics is
attempted:

```text
> lim(1/x,x,0,2)recusado: entrada invalida para esta operacao <limit_direction_invalid>

> lim(1/x,x,0,-2)recusado: entrada invalida para esta operacao <limit_direction_invalid>

> lim(1/x,x,0,pi)recusado: entrada invalida para esta operacao <limit_direction_invalid>

> lim(x^2,x,2,0,1)erro[aridade] coluna 4: wrong number of arguments for this command

> lim(1/x,x,0,1.0)[exato] <exists> +infinity

> lim(x^2,x,2,1+0)[exato] <exists> 4

> lim(1/x,x,0,0.0)[exato] <exists> complex-infinity

> lim(1/x,x,0,2.0)recusado: entrada invalida para esta operacao <limit_direction_invalid>
```

A successful limit always carries the same tag:

```text
> lim(sin(x)/x,x,0)[exato] <exists> 1

> lim(x^2,x,2)[exato] <exists> 4

> lim(1/x,x,0,1)[exato] <exists> +infinity

> lim(1/x,x,0,-1)[exato] <exists> -infinity

> lim(log(x),x,0,1)[exato] <exists> -infinity
```

`<exists>` is part of the answer, not decoration. It says the engine
has produced a limit value — a number, a symbolic value, or an
infinity — for the approach you asked about. The value after it may
be finite (`1`, `4`, `e`, `pi^2`), or `+infinity`, `-infinity`, or
`complex-infinity` (§6.3). `complex-infinity` is for the case
where both one-sided values are unbounded in opposite
directions: the engine's way of saying "unbounded on both
sides, in opposite directions", as opposed to a plain
`+infinity` or `-infinity`, which would be a lie about one of
the sides. Disagreement alone does not suffice: `exp(-1/x)` at
`0` has one-sided values `0` and `+infinity` and gives
`ausente ... <does-not-exist>`, and `abs(x)/x` at `0` has finite
one-sided values `1` and `-1` and gives `ausente ... <unknown>`
for every direction (§6.3). When the two sides agree, the two-sided
answer is simply that common value, whether the direction was given
or not:

```text
> lim((x^2-1)/(x-1),x,1)[exato] <exists> 2

> lim((x^2-1)/(x-1),x,1,1)[exato] <exists> 2

> lim((x^2-1)/(x-1),x,1,-1)[exato] <exists> 2

> lim((x^2-1)/(x-1),x,1,0)[exato] <exists> 2

> lim((1-cos(x))/x^2,x,0,1)[exato] <exists> 1/2

> lim((1-cos(x))/x^2,x,0,-1)[exato] <exists> 1/2
```

There are exactly three kinds of outcome for a well-formed `lim`,
and the kind tells you which layer answered:

1. **`[exato] <exists> ...`** — a limit value was produced. Read
   the value, and check whether a direction was required to get it.
2. **`ausente: o motor nao produziu resultado matematico ...`** —
   the engine produced no mathematical result. The angle-bracket
   reason, when present, is the diagnosis: `<unknown>`,
   `<bounded>`, or `<does-not-exist>` (§6.6). `ausente` is not a
   refusal and not a syntax error; it is the engine declining to
   guess.
3. **`recusado: ... <...>`** — the arguments themselves are invalid
   for this operation: a bad direction (`<limit_direction_invalid>`),
   a non-variable in the variable position
   (`<variable_expected_got_constant>`, `..._got_value`,
   `..._got_function`, `..._got_operator`), or a bad expression
   such as `lim(x/0,x,0)` (`<unknown>`). Wrong argument *counts*
   are `erro[aridade]`, before any of this:

```text
> lim()erro[sintaxe] coluna 4: empty argument in call

> lim(x)erro[aridade] coluna 4: wrong number of arguments for this command

> lim(x^2,x)erro[aridade] coluna 4: wrong number of arguments for this command

> lim(x^2,pi,2)recusado: entrada invalida para esta operacao <variable_expected_got_constant>

> lim(x^2,2,2)recusado: entrada invalida para esta operacao <variable_expected_got_value>

> lim(x^2,sin(x),2)recusado: entrada invalida para esta operacao <variable_expected_got_function>

> lim(x^2,x+1,2)recusado: entrada invalida para esta operacao <variable_expected_got_operator>
```

The second argument must be a plain variable, just as in `diff`
(Chapter 4). The third argument, the point, is much freer: a
number, a fraction, a root, a constant, `inf`/`-inf` or
`oo`/`-oo`, or a free symbol, all substituted into a polynomial
or otherwise evaluated:

```text
> lim(x^2,x,2)[exato] <exists> 4

> lim(x^2,x,-2)[exato] <exists> 4

> lim(x^2,x,1/2)[exato] <exists> 1/4

> lim(x^2,x,sqrt(2))[exato] <exists> 2

> lim(x^2,x,a)[exato] <exists> a^2

> lim(x^2,x,pi)[exato] <exists> pi^2

> lim(2*x+1,x,3)[exato] <exists> 7

> lim(x^3-3*x,x,2)[exato] <exists> 2

> lim(pi,x,inf)[exato] <exists> pi

> lim(e,x,0)[exato] <exists> e

> lim(x,x,oo)[exato] <exists> +infinity

> lim(x,x,-oo)[exato] <exists> -infinity

> lim(1/x,x,oo)[exato] <exists> 0

> lim(x,x,oo,1)[exato] <exists> +infinity
```

`lim` is a command, in the same sense `diff` is (Chapter 4, §4.1.1):
it cannot sit on the left of an operator, but it can sit on the
right of one, inside another call, inside `diff`/`simplify`, or
as the subject of a nested `lim`:

```text
> 1+lim(sin(x)/x,x,0)[exato] 2

> 2*lim(sin(x)/x,x,0)[exato] 2

> lim(sin(x)/x,x,0)+1erro[sintaxe] coluna 18: trailing input after call

> eval(lim(1/x,x,0,1))[exato] +infinity

> lim(lim(sin(x)/x,x,0),x,0)[exato] <exists> 1

> lim(sin(x)/x,x,0);lim(cos(x),x,0)[exato] <exists> 1
[exato] <exists> 1

> diff(lim(sin(x)/x,x,0),x)[exato] 0

> simplify(lim(sin(x)/x,x,0))[exato] 1
```

The `eval` line deserves a second look. `eval(lim(1/x,x,0,1))`
prints `+infinity` *without* the `<exists>` tag: `eval` unwraps the
limit result to its value, exactly as `eval(diff(...))` unwraps a
derivative. At the top level, `lim` reports a *status* (`<exists>`);
inside `eval`, you get the *value*. Neither is wrong. If you are
embedding a limit in a larger expression, `eval` is the way to get
the bare value; if you want to know whether the limit was actually
established, look at the top-level `<exists>` form.

Two session facts complete the picture, and both follow the rule
of Chapter 1, §1.7. First, a binding of the variable does not
hijack the limit: with `x = 2` in force, `lim(x^2,x,0)` is still
`<exists> 0`, and `lim(sin(x)/x,x,0)` is still `<exists> 1`. The
limit treats its variable as a variable, not as the bound value.
Second, `lim` and `taylor` differ on `_`: a successful `lim`
sets `_` to its value, while `taylor` never sets `_`:

```text
> lim(sin(x)/x,x,0)[exato] <exists> 1

> _[exato] 1
```

After `lim(sin(x)/x, x, 0)`, `_` already prints `1`. After a
`taylor` call, `_` is left as it was — in a fresh session it
reports "has no value yet". Bind explicitly if you need a
Taylor expansion in the next line.

## 6.2 Finite points: substitution, removable singularities, and quirks

When `f` is defined and ordinary at `a`, `lim` evaluates there:

```text
> lim(sin(x),x,0)[exato] <exists> 0

> lim(sin(x),x,1)[exato] <exists> sin(1)

> lim(cos(x),x,0)[exato] <exists> 1

> lim(exp(x),x,0)[exato] <exists> 1

> lim(log(x),x,1)[exato] <exists> 0

> lim(sqrt(x),x,4)[exato] <exists> 2

> lim(1/x,x,1)[exato] <exists> 1

> lim(abs(x),x,-3)[exato] <exists> abs(-3)

> lim(floor(x),x,2.5)[exato] <exists> floor(5/2)
```

Note the discipline of the output: `sin(1)` is left as `sin(1)`,
`abs(-3)` as `abs(-3)`, `floor(5/2)` as `floor(5/2)`. The limit is
evaluated at the point, but the resulting value is not further
simplified. And when `f` does not depend on the variable at all,
the limit is the expression itself:

```text
> lim(5,x,0)[exato] <exists> 5

> lim(a,x,0)[exato] <exists> a

> lim(x,y,0)[exato] <exists> x

> lim(x,x,0)[exato] <exists> 0

> lim(I,x,0)[exato] <exists> I
```

The interesting finite points are the removable singularities —
points where `f` is undefined as written, but has a definite limit
because numerator and denominator vanish together. These are the
`0/0` cases, and they are where `lim` earns its keep:

```text
> lim(sin(x)/x,x,0)[exato] <exists> 1

> lim((x^2-1)/(x-1),x,1)[exato] <exists> 2

> lim((x^2-4)/(x-2),x,2)[exato] <exists> 4

> lim((x-1)/(x-1),x,1)[exato] <exists> 1

> lim(x/x,x,0)[exato] <exists> 1

> lim((1-cos(x))/x,x,0)[exato] <exists> 0

> lim((1-cos(x))/x^2,x,0)[exato] <exists> 1/2

> lim((exp(x)-1)/x,x,0)[exato] <exists> 1

> lim(log(1+x)/x,x,0)[exato] <exists> 1

> lim((2^x-1)/x,x,0)[exato] <exists> log(2)

> lim((sqrt(x)-1)/(x-1),x,1)[exato] <exists> 1/2

> lim((sqrt(x^2+1)-1)/x^2,x,0)[exato] <exists> 1/2

> lim((x^3-1)/(x-1),x,1)[exato] <exists> 3

> lim((x^2-2*x+1)/(x-1)^2,x,1)[exato] <exists> 1

> lim((1-x)/(1-x^2),x,1)[exato] <exists> 1/2

> lim((x^4-1)/(x^2-1),x,1)[exato] <exists> 2

> lim((exp(x)-exp(-x))/x,x,0)[exato] <exists> 2
```

The last few are worth doing by hand once. `(x^2-2*x+1)/(x-1)^2`
is `((x-1)^2)/(x-1)^2`, whose limit is `1`; `(exp(x)-exp(-x))/x`
is `2*sinh(x)/x`, whose limit is `2`. The engine gets them —
including `lim((sin(x)-x)/x^3,x,0)`, which prints
`<exists> -1/6`, the exact coefficient. `simplify` does not
suggest it either: `simplify((sin(x)-x)/x^3)` returns
`(sin(x) - x) * x^(-3)`. The Taylor expansion agrees:
`taylor((sin(x)-x)/x^3,x,0,3)` gives
`-1/6 + 1/120 * x^2 + O(x^3)`, whose constant term is the limit.

Three captured outputs in this family were engine quirks, fixed
and now pinned by the regression corpus `505_lim_polos_basico`:

```text
> lim(tan(x),x,pi/2)ausente: o motor nao produziu resultado matematico <unknown>

> lim(0/0,x,0)recusado: entrada invalida para esta operacao <unknown>

> lim(0/x,x,0)[exato] <exists> 0

> lim(x/0,x,0)recusado: entrada invalida para esta operacao <unknown>

> lim(1/0,x,0)recusado: entrada invalida para esta operacao <unknown>

> lim(x^0,x,inf)[exato] <exists> 1
```

At `pi/2`, `tan` has a pole; the engine no longer publishes the
formal value `tan(1/2 * pi)` — the pole is detected and the limit
is left absent (honest absence, never a fabricated value). The
same holds for `lim(0/0, x, 0)`: an identically-zero numerator and
denominator is indeterminate everywhere, not a removable `0/0`.
And `x^0` at infinity is `1`, by the convention `a^0 = 1` for every
base. The pole cases in §6.3, by contrast, are detected — because
the expression is a power of `x`, not a `tan` of a constant. When
a limit looks too trivial to be true, ask `taylor` (§6.7) whether
it agrees, or rewrite the expression before asking.

**Under the hood (C++ API).** The REPL forms above build a
single library request, `limit_call(LimitCall)`, which assembles
the `LimitPoint` (variable, target, direction) and delegates to
`limit()`. The direction convention `1`/`-1`/`0` is presentation;
the library side only ever sees a typed `Direction`.

## 6.3 One-sided limits and infinities at a finite point

The direction argument exists for exactly one reason: at a pole,
the two sides go to different infinities, or to different finite
values, and the two-sided limit is then not a number at all. The
cleanest demonstration is `1/x` at `0`:

```text
> lim(1/x,x,0,1)[exato] <exists> +infinity

> lim(1/x,x,0,-1)[exato] <exists> -infinity

> lim(1/x,x,0)[exato] <exists> complex-infinity

> lim(1/x,x,0,0)[exato] <exists> complex-infinity
```

The two-sided answer `complex-infinity` is the honest summary of
`+infinity` on one side and `-infinity` on the other. Compare the
even powers, where both sides blow up *in the same direction* and
the two-sided limit is a genuine (infinite) value:

```text
> lim(1/x^2,x,0,1)[exato] <exists> +infinity

> lim(1/x^2,x,0,-1)[exato] <exists> +infinity

> lim(1/x^2,x,0)[exato] <exists> +infinity

> lim(-1/x^2,x,0,1)[exato] <exists> -infinity

> lim(1/x^3,x,0,1)[exato] <exists> +infinity

> lim(1/x^3,x,0,-1)[exato] <exists> -infinity

> lim(1/x^3,x,0,0)[exato] <exists> complex-infinity
```

Odd powers flip sign across the point and give `complex-infinity`
two-sided; even powers do not. The same pattern holds at a pole
away from the origin, and it is worth writing the three forms
together:

```text
> lim(1/(x-1),x,1,1)[exato] <exists> +infinity

> lim(1/(x-1),x,1,-1)[exato] <exists> -infinity

> lim(1/(x-1),x,1,0)[exato] <exists> complex-infinity

> lim(1/(x^2-1),x,1,1)[exato] <exists> +infinity

> lim(1/(x^2-1),x,1,-1)[exato] <exists> -infinity

> lim(1/(x^2-1),x,1,0)[exato] <exists> complex-infinity

> lim(1/(x-1)^2,x,1,0)[exato] <exists> +infinity
```

`exp(±1/x)` is the sharpest example in the chapter, because the
two sides are not merely opposite infinities — one side is `0`
and the other is `+infinity`, and the two-sided limit therefore
does not exist in any sense:

```text
> lim(exp(-1/x),x,0,1)[exato] <exists> 0

> lim(exp(-1/x),x,0,-1)[exato] <exists> +infinity

> lim(exp(-1/x),x,0,0)ausente: o motor nao produziu resultado matematico <does-not-exist>

> lim(exp(1/x),x,0,1)[exato] <exists> +infinity

> lim(exp(1/x),x,0,-1)[exato] <exists> 0

> lim(exp(1/x),x,0,0)ausente: o motor nao produziu resultado matematico <does-not-exist>
```

This is the only place in the captures where the reason
`<does-not-exist>` appears. Everywhere else, a two-sided limit
with disagreeing one-sided values is reported as
`complex-infinity` (pole case) or as `<unknown>` / `<bounded>`
(oscillation case, §6.6). The distinction is the engine's, and
it is useful: `<does-not-exist>` means *both one-sided limits
exist and differ*; `complex-infinity` means *both sides are
unbounded, in opposite directions*; `<bounded>` means *the
function stays bounded but oscillates*. Read the reason, not just
the absence of a value.

The logarithm at `0` shows the one-sided answer when the other
side is not part of the real domain:

```text
> lim(log(x),x,0,1)[exato] <exists> -infinity

> lim(log(x),x,0,-1)ausente: o motor nao produziu resultado matematico <unknown>

> lim(log(x^2),x,0,1)[exato] <exists> -infinity

> lim(log(x^2),x,0,-1)[exato] <exists> -infinity

> lim(log(x^2),x,0,0)[exato] <exists> -infinity
```

`log(x)` from the left is `ausente` — the engine does not invent a
real value for `log` of a negative number. `log(x^2)` is defined
on both sides (except at `0` itself) and goes to `-infinity` on
both, so even the two-sided limit is `-infinity`. `sqrt(x)`
behaves the same way in the captures, returning `<exists> 0`
for every direction including `-1`, which is a statement about
the engine's convention rather than about the real square root
of a negative number; if you need the left-hand behaviour, say
so with `assume` (§6.12) — and even then, as shown there, the
limit does not change.

Piecewise functions are where the one-sided argument is most
tempting and least rewarded. `abs(x)` is continuous at `0` and
behaves:

```text
> lim(abs(x),x,0)[exato] <exists> 0

> lim(abs(x),x,0,1)[exato] <exists> 0

> lim(abs(x),x,0,-1)[exato] <exists> 0
```

But `abs(x)/x` — `1` from the right, `-1` from the left — is
`ausente` for *every* direction, including `1` and `-1`, and
`sign(x)` returns the formal `sign(0)` for every direction,
rather than `±1`:

```text
> lim(abs(x)/x,x,0,1)ausente: o motor nao produziu resultado matematico <unknown>

> lim(abs(x)/x,x,0,-1)ausente: o motor nao produziu resultado matematico <unknown>

> lim(sign(x),x,0,1)[exato] <exists> sign(0)

> lim(sign(x),x,0,-1)[exato] <exists> sign(0)

> lim(floor(x),x,1,1)[exato] <exists> floor(1)

> lim(floor(x),x,1,-1)[exato] <exists> floor(1)
```

Do not "fix" these by trusting the one-sided form. For `floor`,
the right-hand limit at `1` should be `1` and the left-hand
limit `0`; the engine prints `floor(1)` for both. The rule of
thumb for this chapter: `lim` is reliable for rational functions,
powers, exponentials, logarithms, and the trigonometric functions
at their ordinary points and poles; for `abs`, `sign`, and
`floor` it substitutes, and substitution is not a one-sided
limit.

## 6.4 Limits at infinity

`inf`/`-inf` and `oo`/`-oo` are points like any other in the
third argument (see §6.1), and the direction argument is
accepted at them (and ignored):

```text
> lim(x,x,inf,0)[exato] <exists> +infinity

> lim(x,x,inf,1)[exato] <exists> +infinity

> lim(x,x,inf,-1)[exato] <exists> +infinity

> lim(exp(x),x,inf,-1)[exato] <exists> +infinity

> lim(1/x,x,inf,-1)[exato] <exists> 0
```

Polynomials, exponentials, and powers at infinity follow the
dominant term, as they should:

```text
> lim(x^2,x,inf)[exato] <exists> +infinity

> lim(x^2,x,-inf)[exato] <exists> +infinity

> lim(x^3,x,inf)[exato] <exists> +infinity

> lim(x^3,x,-inf)[exato] <exists> -infinity

> lim(-x^2,x,inf)[exato] <exists> -infinity

> lim(exp(x),x,inf)[exato] <exists> +infinity

> lim(exp(x),x,-inf)[exato] <exists> 0

> lim(exp(-x),x,inf)[exato] <exists> 0

> lim(exp(-2*x),x,inf)[exato] <exists> 0

> lim(2^x,x,inf)[exato] <exists> +infinity

> lim(2^x,x,-inf)[exato] <exists> 0

> lim(1/2^x,x,inf)[exato] <exists> 0

> lim(1/2^x,x,-inf)[exato] <exists> +infinity

> lim(pi^x,x,inf)[exato] <exists> +infinity

> lim(pi^x,x,-inf)[exato] <exists> 0

> lim(1/x,x,inf)[exato] <exists> 0

> lim(1/x,x,-inf)[exato] <exists> 0

> lim(1/x^2,x,-inf)[exato] <exists> 0

> lim(log(x),x,inf)[exato] <exists> +infinity

> lim(1+1/x,x,inf)[exato] <exists> 1

> lim(1/(1+exp(-x)),x,inf)[exato] <exists> 1

> lim(1/(1+exp(-x)),x,-inf)[exato] <exists> 0
```

The special functions behave at infinity in ways that confirm
the engine is computing, not pattern-matching on `exp`:

```text
> lim(erf(x),x,inf)[exato] <exists> 1

> lim(erf(x),x,-inf)[exato] <exists> -1

> lim(si(x),x,inf)[exato] <exists> 1/2 * pi

> lim(ei(x),x,inf)[exato] <exists> +infinity

> lim(exp(-t),t,inf)[exato] <exists> 0
```

And the failures at infinity are as instructive as the successes.
`sqrt(x)` at `inf` is `ausente` (the engine will not take the
limit of a root at infinity, though it takes `sqrt(x)` at `4`
happily), and every oscillatory function at infinity is
`ausente` with the reason `<bounded>` (§6.6):

```text
> lim(sqrt(x),x,inf)ausente: o motor nao produziu resultado matematico <unknown>

> lim(sin(x),x,inf)ausente: o motor nao produziu resultado matematico <bounded>

> lim(sin(x),x,-inf)ausente: o motor nao produziu resultado matematico <bounded>

> lim(cos(x),x,inf)ausente: o motor nao produziu resultado matematico <bounded>

> lim(sin(2*x),x,inf)ausente: o motor nao produziu resultado matematico <bounded>
```

`<bounded>` is a genuine diagnosis, not a shrug: the function is
bounded, so there is no infinite limit; but it oscillates, so
there is no finite one either. It is the engine's closest
approach to saying "no limit".

## 6.5 Indeterminate forms: `0/0`, `∞/∞`, and `1^∞`

An indeterminate form is not a value; it is a warning that the
naive substitution gives `0/0`, `+infinity/+infinity`, or
`1^infinity`, and that the answer depends on how fast the pieces
move. The `0/0` forms in §6.2 are the REPL's successes in this
category, and they should be quoted together, because they
include the three classical limits:

```text
> lim(sin(x)/x,x,0)[exato] <exists> 1

> lim((1-cos(x))/x^2,x,0)[exato] <exists> 1/2

> lim((exp(x)-1)/x,x,0)[exato] <exists> 1

> lim(log(1+x)/x,x,0)[exato] <exists> 1

> lim(x*log(x),x,0,1)[exato] <exists> 0

> lim((exp(x)-exp(-x))/x,x,0)[exato] <exists> 2
```

`lim(x*log(x),x,0,1)` is the `0 * -infinity` form, and it is
resolved: the `x` wins. The `∞/∞` forms that work are those
where the dominant term is visible to the engine:

```text
> lim(exp(x)/x,x,inf)[exato] <exists> +infinity

> lim(log(x)/x,x,inf)[exato] <exists> 0

> lim(log(x)/sqrt(x),x,inf)[exato] <exists> 0

> lim(exp(log(x)/x),x,inf)[exato] <exists> 1
```

`lim(x/exp(x),x,inf)` and `lim(x^2/exp(x),x,inf)` — both `0`,
mathematically — are `ausente` with `<unknown>`: the engine
handles `exp` over a polynomial in one direction, not the
reciprocal. And `lim(2^(1/x),x,inf)` is `ausente`, though the
limit is `1`. Indeterminate forms are not solved by a general
rule in this REPL; they are solved case by case, and the
transcript, not the form, is the authority.

The `1^∞` form is the sharpest test of all, and the REPL passes
exactly one of the canonical examples. The base `(1+x)` with
exponent `1/x` at `0` gives `e`, on both sides and two-sided:

```text
> lim((1+x)^(1/x),x,0)[exato] <exists> e

> lim((1+x)^(1/x),x,0,1)[exato] <exists> e

> lim((1+x)^(1/x),x,0,-1)[exato] <exists> e

> lim((1+sin(x)/x)^x,x,inf)ausente: o motor nao produziu resultado matematico <unknown>

> lim((1+1/x)^x,x,inf)ausente: o motor nao produziu resultado matematico <unknown>

> lim((1+1/x)^(x+1),x,inf)ausente: o motor nao produziu resultado matematico <unknown>

> lim(x^(1/x),x,inf)ausente: o motor nao produziu resultado matematico <unknown>

> lim(x^x,x,0)ausente: o motor nao produziu resultado matematico <unknown>

> lim(x^x,x,0,1)ausente: o motor nao produziu resultado matematico <unknown>

> lim(0^x,x,0,1)ausente: o motor nao produziu resultado matematico <unknown>

> lim(0^0,x,0)[exato] <exists> 1

> lim(1^x,x,inf)[exato] <exists> 1
```

`lim((1+1/x)^x,x,inf)` — the definition of `e` — is `ausente`.
So are `x^(1/x)` at `inf` (which is `1`) and `x^x` at `0` (which
is `1`). The engine does not take logarithms of the base and
exponent internally, at least not for these shapes. The
workaround, when it works, is to do the logarithm trick yourself
and ask again:

```text
> lim(exp(x*log(1+x)),x,0)[exato] <exists> 1

> lim(exp(x*log(1+1/x)),x,inf)ausente: o motor nao produziu resultado matematico <unknown>
```

`exp(x*log(1+x))` at `0` is `1` (it is `(1+x)^x`, which tends
to `1`), but the same rewrite at `inf` is still `ausente`: the
engine still has to evaluate `x*log(1+1/x)`, and it does not.
The practical moral: for `1^∞`, try the direct form first; if it
is `ausente`, try the logarithmic rewrite; if that is also
`ausente`, the limit is beyond this engine, and the honest
answer is the refusal, not a guess. `lim((1+x)^x,x,0)` and
`lim((1-x)^x,x,0)` both give `1`, and `lim(1^x,x,inf)` gives
`1` — the trivial `1^anything` cases are fine; it is the
genuinely indeterminate ones that fail.

## 6.6 No limit, oscillation, and declared functions

Three kinds of "no limit" appear in the captures, and the
reason printed distinguishes them:

| Situation | Example | Reason |
|---|---|---|
| Both one-sided limits exist and differ | `exp(-1/x)` at `0` (two-sided) | `<does-not-exist>` |
| Both sides unbounded, opposite directions | `1/x` at `0` (two-sided) | `complex-infinity` |
| Bounded but oscillating | `sin(1/x)` at `0`, `sin(x)` at `inf` | `<bounded>` |
| Engine cannot decide | `x*sin(1/x)` at `0`, `x/exp(x)` at `inf` | `<unknown>` |

The oscillatory cases are the most common refusals in practice:

```text
> lim(sin(1/x),x,0)ausente: o motor nao produziu resultado matematico <bounded>

> lim(sin(1/x),x,0,1)ausente: o motor nao produziu resultado matematico <bounded>

> lim(cos(1/x),x,0)ausente: o motor nao produziu resultado matematico <bounded>

> lim(sin(1/x),x,0,-1)ausente: o motor nao produziu resultado matematico <bounded>

> lim(sin(x),x,inf,1)ausente: o motor nao produziu resultado matematico <bounded>

> lim(cos(1/x),x,0,1)ausente: o motor nao produziu resultado matematico <bounded>

> lim(tan(1/x),x,0)ausente: o motor nao produziu resultado matematico <unknown>

> lim(exp(sin(1/x)),x,0)ausente: o motor nao produziu resultado matematico <unknown>

> lim(1+sin(1/x),x,0)ausente: o motor nao produziu resultado matematico <unknown>

> lim(sin(x)/x,x,inf)ausente: o motor nao produziu resultado matematico <unknown>

> lim(x*sin(x),x,inf)ausente: o motor nao produziu resultado matematico <unknown>
```

The two-sided and one-sided answers agree here — they are all
`ausente` — because no direction rescues an oscillation: the
function passes through every value in its range arbitrarily
close to the point, on either side. `lim(x*sin(1/x),x,0)` is
`<unknown>` rather than `<bounded>`, even though the squeeze
theorem gives `0`; the engine does not apply the squeeze
theorem. `lim(1/(sin(x)),x,0,1)` is also `<unknown>`, even
though the one-sided limit should be `+infinity`: `1/sin(x)`
is not one of the reciprocal-power shapes the pole detector
recognises. These are the limits to do by hand, or to approach
with a Taylor expansion (§6.7) when the oscillation is a
removable one in disguise — `sin(x)/x` at `0` is exactly that,
and `taylor(sin(x)/x,x,0,3)` gives `1 - 1/6 * x^2 + O(x^3)`,
whose constant term *is* the limit.

Declared functions (Chapter 4, §4.8) limit by substitution of
the unknown value, exactly as they differentiate formally:

```text
> f=function(x)declared: f = function(x)

> lim(f(x),x,0)[exato] <exists> f(0)

> lim(f(x),x,1)[exato] <exists> f(1)

> lim(f(x)*x,x,0)[exato] <exists> 0

> lim(x*f(x),x,0,1)[exato] <exists> 0

> lim(f(x),x,inf)ausente: o motor nao produziu resultado matematico <unknown>

> g=function(y)declared: g = function(y)

> lim(g(y),x,0)[exato] <exists> g(y)

> lim(g(y),y,0)[exato] <exists> g(0)

> lim(g(y)*y,y,0)[exato] <exists> 0
```

`f(x)` at `0` is `f(0)` — the value the unknown function takes,
left unevaluated. `f(x)*x` at `0` is `0`, because the factor `x`
forces it regardless of what `f(0)` is. At infinity, where
nothing forces the value, the engine declines (`<unknown>`).
And `lim(g(y),x,0)` is `g(y)`: `g` depends on `y`, not on `x`,
so varying `x` changes nothing. The declaration records the
dependence, and `lim` respects it, just as `diff` does.

## 6.7 `taylor(f, x, x0, n)` — Maclaurin when `x0 = 0`

The signature is:

```text
taylor(f, x, x0, n)    -- expansion of f about x = x0, to order n
```

`n` is a positive integer, and it has a precise meaning: the
expansion contains every term of degree *strictly less* than
`n` in `(x - x0)`, plus a remainder `O((x - x0)^n)`. In other
words, `n` is the exponent of the remainder, not the number of
terms and not the highest degree written out. `taylor(exp(x),x,0,3)`
contains degrees `0, 1, 2` and the remainder `O(x^3)`; `n = 1`
contains only the constant term and `O(x^1)`; `n = 0`, negative
numbers, fractions, symbols, and constants in the `n` position
are all refused with the same reason:

```text
> taylor(exp(x),x,0,1)[exato] 1 + O(x^1)

> taylor(exp(x),x,0,2)[exato] 1 + x + O(x^2)

> taylor(exp(x),x,0,3)[exato] 1 + x + 1/2 * x^2 + O(x^3)

> taylor(exp(x),x,0,4)[exato] 1 + x + 1/2 * x^2 + 1/6 * x^3 + O(x^4)

> taylor(exp(x),x,0,5)[exato] 1 + x + 1/2 * x^2 + 1/6 * x^3 + 1/24 * x^4 + O(x^5)

> taylor(exp(x),x,0,6)[exato] 1 + x + 1/2 * x^2 + 1/6 * x^3 + 1/24 * x^4 + 1/120 * x^5 + O(x^6)

> taylor(sin(x),x,0,0)recusado: entrada invalida para esta operacao <taylor_order_not_positive_int>

> taylor(sin(x),x,0,-1)recusado: entrada invalida para esta operacao <taylor_order_not_positive_int>

> taylor(sin(x),x,0,n)recusado: entrada invalida para esta operacao <taylor_order_not_positive_int>

> taylor(sin(x),x,0,2.5)recusado: entrada invalida para esta operacao <taylor_order_not_positive_int>

> taylor(sin(x),x,0,pi)recusado: entrada invalida para esta operacao <taylor_order_not_positive_int>

> taylor(exp(x),x,0,3.0)[exato] 1 + x + 1/2 * x^2 + O(x^3)

> taylor(sin(x),x,0,1+1)[exato] x + O(x^2)

> taylor(exp(x),x,1.0,3)[exato] e + e * (-1 + x) + 1/2 * e * (-1 + x)^2 + O((-1 + x)^3)

> taylor(exp(x),x)erro[aridade] coluna 7: wrong number of arguments for this command

> taylor(exp(x),x,0)erro[aridade] coluna 7: wrong number of arguments for this command

> taylor(exp(x),x,0,3,4)erro[aridade] coluna 7: wrong number of arguments for this command
```

When `x0 = 0` the expansion is the Maclaurin series, and the
familiar table comes out term for term:

```text
> taylor(sin(x),x,0,1)[exato] O(x^1)

> taylor(sin(x),x,0,2)[exato] x + O(x^2)

> taylor(sin(x),x,0,3)[exato] x + O(x^3)

> taylor(sin(x),x,0,4)[exato] x - 1/6 * x^3 + O(x^4)

> taylor(sin(x),x,0,5)[exato] x - 1/6 * x^3 + O(x^5)

> taylor(sin(x),x,0,6)[exato] x - 1/6 * x^3 + 1/120 * x^5 + O(x^6)

> taylor(cos(x),x,0,2)[exato] 1 + O(x^2)

> taylor(cos(x),x,0,3)[exato] 1 - 1/2 * x^2 + O(x^3)

> taylor(cos(x),x,0,4)[exato] 1 - 1/2 * x^2 + O(x^4)

> taylor(cos(x),x,0,5)[exato] 1 - 1/2 * x^2 + 1/24 * x^4 + O(x^5)

> taylor(cos(x),x,0,6)[exato] 1 - 1/2 * x^2 + 1/24 * x^4 + O(x^6)

> taylor(1/(1-x),x,0,4)[exato] 1 + x + x^2 + x^3 + O(x^4)

> taylor(1/(1-x),x,0,5)[exato] 1 + x + x^2 + x^3 + x^4 + O(x^5)

> taylor(log(1+x),x,0,3)[exato] x - 1/2 * x^2 + O(x^3)

> taylor(log(1+x),x,0,4)[exato] x - 1/2 * x^2 + 1/3 * x^3 + O(x^4)

> taylor(log(1+x),x,0,5)[exato] x - 1/2 * x^2 + 1/3 * x^3 - 1/4 * x^4 + O(x^5)

> taylor(sqrt(1+x),x,0,4)[exato] 1 + 1/2 * x - 1/8 * x^2 + 1/16 * x^3 + O(x^4)

> taylor(1/(1+x),x,0,4)[exato] 1 - x + x^2 - x^3 + O(x^4)

> taylor(tan(x),x,0,4)[exato] x + 1/3 * x^3 + O(x^4)

> taylor(tan(x),x,0,5)[exato] x + 1/3 * x^3 + O(x^5)

> taylor(sinh(x),x,0,4)[exato] x + 1/6 * x^3 + O(x^4)

> taylor(cosh(x),x,0,4)[exato] 1 + 1/2 * x^2 + O(x^4)

> taylor(erf(x),x,0,3)[exato] 2 * pi^(-1/2) * x + O(x^3)

> taylor(exp(2*x),x,0,3)[exato] 1 + 2 * x + 2 * x^2 + O(x^3)

> taylor(sin(2*x),x,0,4)[exato] 2 * x - 4/3 * x^3 + O(x^4)

> taylor(sin(x),x,0,10)[exato] x - 1/6 * x^3 + 1/120 * x^5 - 1/5040 * x^7 + 1/362880 * x^9 + O(x^10)
```

Read the parities carefully. `taylor(sin(x),x,0,3)` and
`taylor(sin(x),x,0,2)` print the same written terms (`x`) but
different remainders, `O(x^3)` versus `O(x^2)`: the order of the
expansion is the remainder exponent, and the gap between `n`
and the last written degree is where the parity lives. `sin`
has no even powers, so raising `n` from `2` to `3` adds no term
— it only promises that the error is smaller. `taylor(sin(x),x,0,1)`
is the degenerate case: no term of degree `< 1` is written
except none at all, so the whole expansion is `O(x^1)`. And
`taylor(cos(x),x,0,2)` is `1 + O(x^2)`, not `1 - 1/2 * x^2`:
the `x^2` term belongs to order `3`, not order `2`. If you need
the `x^2` coefficient, ask for `n` one higher than the degree
you want.

The expansion of a quotient whose limit is the interesting
object makes the connection with §6.5 explicit:

```text
> taylor((exp(x)-1)/x,x,0,3)[exato] 1 + 1/2 * x + 1/6 * x^2 + O(x^3)

> taylor(sin(x)/x,x,0,3)[exato] 1 - 1/6 * x^2 + O(x^3)

> taylor((1-cos(x))/x^2,x,0,3)[exato] 1/2 - 1/24 * x^2 + O(x^3)

> taylor(log(1+x),x,0,3)[exato] x - 1/2 * x^2 + O(x^3)
```

The constant term of `taylor((exp(x)-1)/x,x,0,3)` is `1`, the
limit in §6.5; the constant term of `taylor(sin(x)/x,x,0,3)` is
`1`, the limit in §6.2. A Taylor expansion at a removable
singularity *is* the limit, written out with its corrections.
When `lim` answers `ausente`, the Taylor expansion sometimes
still answers — and when it does, the constant term is the
limit the engine could not find directly.

Order is not unlimited in practice. `taylor(1/(j*j*j),j,1,30)`
works (the full 30-term expansion is in the corpus, and it is
reproduced in §6.8's discussion in miniature), and order `64`
works while order `65` is
`ausente: o motor nao produziu resultado matematico`, with no
reason given — and the `64`/`65` boundary is not specific to
`exp`:

```text
> taylor(sin(x),x,0,65)ausente: o motor nao produziu resultado matematico

> taylor(1/(1-x),x,0,65)ausente: o motor nao produziu resultado matematico

> taylor(x^2,x,0,65)ausente: o motor nao produziu resultado matematico

> taylor(x^2,x,0,64)[exato] x^2 + O(x^64)
```

Each of those works at order `64` and is `ausente` at `65`.
Ask for the order you need, not the largest order you can
type. Order `64` always carries its remainder, dense or
sparse: a dense expansion such as `exp(x)` ends
`... + O(x^64)`, exactly as a sparse one such as `sin(x)`
does.

## 6.8 Expansions about a non-zero centre

When `x0` is not `0`, the expansion is in powers of `x - x0`,
printed literally as `(-1 + x)`, `(-2 + x)`, `(1 + x)`, `(x - pi)`,
and so on — the difference is written, never factored into a
symbol `h` that you have to substitute back:

```text
> taylor(sin(x),x,1,2)[exato] sin(1) + cos(1) * (-1 + x) + O((-1 + x)^2)

> taylor(sin(x),x,1,3)[exato] sin(1) + cos(1) * (-1 + x) - 1/2 * sin(1) * (-1 + x)^2 + O((-1 + x)^3)

> taylor(cos(x),x,1,2)[exato] cos(1) - sin(1) * (-1 + x) + O((-1 + x)^2)

> taylor(sin(x),x,2,3)[exato] sin(2) + cos(2) * (-2 + x) - 1/2 * sin(2) * (-2 + x)^2 + O((-2 + x)^3)

> taylor(exp(x),x,2,2)[exato] exp(2) + exp(2) * (-2 + x) + O((-2 + x)^2)

> taylor(exp(x),x,2,3)[exato] exp(2) + exp(2) * (-2 + x) + 1/2 * exp(2) * (-2 + x)^2 + O((-2 + x)^3)

> taylor(exp(x),x,1,2)[exato] e + e * (-1 + x) + O((-1 + x)^2)

> taylor(exp(x),x,1,3)[exato] e + e * (-1 + x) + 1/2 * e * (-1 + x)^2 + O((-1 + x)^3)

> taylor(exp(x),x,1/2,2)[exato] exp(1/2) + exp(1/2) * (-1/2 + x) + O((-1/2 + x)^2)

> taylor(exp(x),x,-1,2)[exato] exp(-1) + exp(-1) * (1 + x) + O((1 + x)^2)

> taylor(sin(x),x,-1,3)[exato] sin(-1) + cos(-1) * (1 + x) - 1/2 * sin(-1) * (1 + x)^2 + O((1 + x)^3)

> taylor(1/(1-x),x,-1,3)[exato] 1/2 + 1/4 * (1 + x) + 1/8 * (1 + x)^2 + O((1 + x)^3)
```

The constant term is `f(x0)` evaluated (or left as `sin(1)`,
`exp(2)` when `x0` is not a special value); the linear
coefficient is `f'(x0)`; the quadratic coefficient is
`f''(x0)/2!`, and so on. The coefficients are *not*
simplified: `exp(x)` about `1` prints `e`, `exp(x)` about `2`
prints `exp(2)`, `exp(x)` about `1/2` prints `exp(1/2)`. That
is the value at the centre, in the form the engine has it.
Fractional and negative centres work exactly as integer ones,
and the centre may be a constant:

```text
> taylor(sin(x),x,pi,2)[exato] -(x - pi) + O((x - pi)^2)

> taylor(cos(x),x,pi,3)[exato] -1 + 1/2 * (x - pi)^2 + O((x - pi)^3)

> taylor(exp(x),x,pi,2)[exato] exp(pi) + exp(pi) * (x - pi) + O((x - pi)^2)

> taylor(1/x,x,1,3)[exato] 1 - (-1 + x) + (-1 + x)^2 + O((-1 + x)^3)

> taylor(1/x,x,1,4)[exato] 1 - (-1 + x) + (-1 + x)^2 - (-1 + x)^3 + O((-1 + x)^4)

> taylor(1/x,x,2,3)[exato] 1/2 - 1/4 * (-2 + x) + 1/8 * (-2 + x)^2 + O((-2 + x)^3)

> taylor(log(x),x,1,3)[exato] -1 + x - 1/2 * (-1 + x)^2 + O((-1 + x)^3)

> taylor(log(x),x,2,3)[exato] log(2) + 1/2 * (-2 + x) - 1/8 * (-2 + x)^2 + O((-2 + x)^3)

> taylor(x^3,x,1,3)[exato] 1 + 3 * (-1 + x) + 3 * (-1 + x)^2 + O((-1 + x)^3)

> taylor(x^3,x,1,4)[exato] 1 + 3 * (-1 + x) + 3 * (-1 + x)^2 + (-1 + x)^3 + O((-1 + x)^4)

> taylor(log(x),x,3,3)[exato] log(3) + 1/3 * (-3 + x) - 1/18 * (-3 + x)^2 + O((-3 + x)^3)
```

Note `taylor(sin(x),x,pi,2)`: the constant term `sin(pi)` is
simplified to `0` and the linear coefficient `cos(pi)` to `-1`,
because `pi` is a special value the engine knows; `taylor(log(x),x,1,3)`
prints `-1 + x` for the first two terms, which is
`log(1) + 1 * (x - 1)` written without collecting — again,
unsimplified, and again correct. `taylor(sin(x),x,1,1)` is
`sin(1) + O((-1 + x)^1)`: order `1` about a non-zero centre is
just the value at the centre, with the remainder.

Centres that are not numbers behave badly, and the badness is
informative:

```text
> taylor(exp(x),x,inf,3)ausente: o motor nao produziu resultado matematico

> taylor(exp(x),x,a,3)ausente: o motor nao produziu resultado matematico

> taylor(exp(a),x,0,3)ausente: o motor nao produziu resultado matematico

> taylor(5,x,0,3)[exato] 5 + O(x^3)

> taylor(x,x,0,3)[exato] x + O(x^3)

> taylor(exp(x),pi,0,3)recusado: entrada invalida para esta operacao <variable_expected_got_constant>

> taylor(exp(x),2,0,3)recusado: entrada invalida para esta operacao <variable_expected_got_value>

> taylor(exp(x),sin(x),0,3)recusado: entrada invalida para esta operacao <variable_expected_got_function>

> taylor(exp(x),x+1,0,3)recusado: entrada invalida para esta operacao <variable_expected_got_operator>
```

A symbolic centre `a` and a centre at infinity are `ausente`
with no reason — there is no expansion point to evaluate the
derivatives at. A subject with no dependence on the variable,
such as `exp(a)`, is also `ausente`, whereas a constant subject
(`5`) and the identity (`x`) expand trivially: `5 + O(x^3)`
and `x + O(x^3)`. The variable position, as everywhere, must
be a plain variable.

The shifted expansion of `1/j^3` about `j = 1` is the corpus's
showcase example, and it is worth seeing at orders `2`, `6`,
and `30` to grasp what the order argument buys:

```text
> taylor(1/(j*j*j),j,1,2)[exato] 1 - 3 * (-1 + j) + O((-1 + j)^2)

> taylor(1/(j*j*j),j,1,6)[exato] 1 - 3 * (-1 + j) + 6 * (-1 + j)^2 - 10 * (-1 + j)^3 + 15 * (-1 + j)^4 - 21 * (-1 + j)^5 + O((-1 + j)^6)
```

The coefficients `1, -3, 6, -10, 15, -21, 28, -36, ...` are the
binomial coefficients of `(1 + u)^(-3)` with `u = j - 1`,
alternating in sign. Order `30` continues the same pattern to
`(-1 + j)^29` with the remainder `O((-1 + j)^30)`; the
expansion is exact and finite for every order asked, up to the
practical limit of §6.7. A Taylor expansion of a rational
function about a regular point is a geometric-like series in
the displacement, and the order argument is how many terms of
it you see.

## 6.9 Singular centres and degenerate subjects

A Taylor expansion about a point where `f` is singular is not
always refused. Sometimes the engine writes the singular term
and calls the rest the remainder:

```text
> taylor(1/x,x,0,3)[exato] x^(-1) + O(x^3)

> taylor(1/x,x,0,4)[exato] x^(-1) + O(x^4)

> taylor(1/x,x,0,1)[exato] x^(-1) + O(x^1)

> taylor(1/x,x,0,2)[exato] x^(-1) + O(x^2)

> taylor(1/(x*x),x,0,2)[exato] x^(-2) + O(x^2)

> taylor(1/(x*x),x,0,3)[exato] x^(-2) + O(x^3)

> taylor(1/(1-x),x,1,2)[exato] -(-1 + x)^(-1) + O((-1 + x)^2)

> taylor(x^3,x,0,2)[exato] O(x^2)

> taylor(x^3,x,0,4)[exato] x^3 + O(x^4)
```

Read these as *leading-term* answers, not as Taylor series in
the usual sense. `taylor(1/x,x,0,3)` writes the single term
`x^(-1)` and a remainder `O(x^3)` that hides every other power
of `x` — there is no `x^0`, `x^1`, or `x^2` term to write,
because `1/x` has none. The order argument still controls the
remainder exponent, but the written part does not grow with
`n`: raising `n` from `1` to `4` changes only `O(x^1)` to
`O(x^4)`. The same happens for `1/(1-x)` at its pole `x = 1`:
the singular term `-(-1 + x)^(-1)` is written, and the rest is
remainder. By contrast, `taylor(x^3,x,0,2)` is `O(x^2)` alone,
because `x^3` has degree `3`, which is not `< 2`; at `n = 4`
it is `x^3 + O(x^4)`. Order means what §6.7 said it means, even
when the written part looks empty.

Other singular or non-analytic subjects are refused outright:

```text
> taylor(log(x),x,0,3)ausente: o motor nao produziu resultado matematico

> taylor(sqrt(x),x,0,3)ausente: o motor nao produziu resultado matematico

> taylor(x^(1/2),x,0,3)ausente: o motor nao produziu resultado matematico

> taylor(exp(1/x),x,0,3)ausente: o motor nao produziu resultado matematico

> taylor(gamma(x),x,0,3)ausente: o motor nao produziu resultado matematico

> taylor(abs(x),x,0,3)ausente: o motor nao produziu resultado matematico

> taylor(sign(x),x,0,3)ausente: o motor nao produziu resultado matematico
```

`taylor(x^(1/2),x,0,3)` and `taylor(sqrt(x),x,0,3)` are both
`ausente: o motor nao produziu resultado matematico`, with no
reason given: the fractional power has no integer-power
expansion at `0`. It does not return a bare `O(x^3)` — that
would wrongly claim `x^(1/2)` is `O(x^3)` as `x -> 0` (its
degree is `1/2 < 3`) — and it is not a `recusado` either.
`log(x)` at `0` is `ausente` (as it must be — `log` is not
analytic at `0`), while `log(x)` about `1` (§6.8) expands
perfectly. `gamma`, `abs`, and `sign` have no Taylor expansion
at `0` in this engine. A declared function expands to nothing
at all:

```text
> y=function(x)declared: y = function(x)

> taylor(y,x,0,3)ausente: o motor nao produziu resultado matematico

> taylor(y(x),x,0,3)ausente: o motor nao produziu resultado matematico

> taylor(sin(y),x,0,3)ausente: o motor nao produziu resultado matematico
```

Contrast with `lim(y,x,0)`, which answers `f(0)`-style (§6.6):
a limit of an unknown function can be stated without knowing
the function, but a Taylor expansion cannot, because it needs
all the derivatives. The expansion of an unknown function is
the one thing `taylor` will not do.

## 6.10 `O(...)` — big-O as output only

The remainder `O((x - x0)^n)` is the only big-O notation in
this REPL, and it is *output only*. You cannot type it:

```text
> O(x^2)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> O(x)erro[nome-desconhecido] coluna 1: unknown user function 'O': declare it first with 'NAME = function(v)' (or pass dep/var to dsolve: 'dsolve(eq, y, x)')

> O[exato] O

> simplify(O(x^2))erro[nome-desconhecido] coluna 10: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> eval(O(x^2))erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products
```

Bare `O` is the free symbol `O`, like any unbound name. `O(x)`
is an unknown user function, as if you had tried to apply an
undeclared function. `O(x^2)` — the form that actually appears
in `taylor` output — is an unknown *function name* in the
catalogue sense. In other words, `O(...)` in a `taylor` result
is a printed atom of the engine's internal series
representation, not an expression you can write back in, feed
to `simplify`, or evaluate. (The same is true, in miniature,
of `derivative(f, list(...))` in Chapter 4 — except that the
derivative atom *can* be written back with square brackets.
The `O` atom cannot.)

What `O` means, then, has to be read off `taylor` output, and
the reading is mechanical:

- The argument of `O` is always the *displacement to the power
  of the order*: `O(x^n)` about `0`, `O((-1 + x)^n)` about `1`,
  `O((x - pi)^n)` about `pi`.
- Every written term has degree strictly less than `n` in the
  displacement. The remainder contains everything of degree
  `n` and above.
- Increasing `n` by one *either* adds the next term (if the
  function has a coefficient there) *or* only tightens the
  remainder (if the coefficient is zero, as for `sin` at `n = 3`
  and `cos` at `n = 4`).


```text
> taylor(exp(x),x,0,3)[exato] 1 + x + 1/2 * x^2 + O(x^3)

> taylor(exp(x),x,0,4)[exato] 1 + x + 1/2 * x^2 + 1/6 * x^3 + O(x^4)

> taylor(sin(x),x,0,2)[exato] x + O(x^2)

> taylor(sin(x),x,0,3)[exato] x + O(x^3)

> taylor(sin(x),x,0,4)[exato] x - 1/6 * x^3 + O(x^4)
```

So `O(x^3)` in `taylor(sin(x),x,0,3)` is *not* a promise that
the error is smaller than `x^3` in any numerical sense you can
check by typing `O(x^3)` somewhere; it is a statement about
which powers are missing from the written part. The expansion
`x + O(x^3)` says: the only powers of degree `< 3` that occur
are `x` itself (coefficient `1`); everything else is degree
`3` or higher. `taylor(sin(x),x,0,4)` then *shows* the
degree-`3` term, `-1/6 * x^3`, and the remainder moves to
`O(x^4)`. Big-O here is a bookkeeping device for degrees, not
an asymptotic estimate, and it is exact bookkeeping: there is
no hidden constant to estimate, because the term itself is
written out at the next order.

The `O` atom can be *carried* by other commands, though it
cannot be typed:

```text
> taylor(exp(x),x,0,3)[exato] 1 + x + 1/2 * x^2 + O(x^3)

> eval(taylor(exp(x),x,0,3))[exato] 1 + x + 1/2 * x^2 + O(x^3)

> simplify(taylor(exp(x),x,0,3))[exato] 1 + x + 1/2 * x^2 + O(x^3)

> simplify(1+taylor(cos(x),x,0,3))[exato] -1/2 * x^2 + O(x^3) + 2

> expand(taylor(exp(x),x,0,3))[exato] 1/2 * x^2 + x + O(x^3) + 1

> 2*taylor(exp(x),x,0,3)[exato] 2 * (1 + x + 1/2 * x^2 + O(x^3))

> taylor(exp(x),x,0,3)*2erro[sintaxe] coluna 21: trailing input after call

> 1+taylor(exp(x),x,0,3)[exato] 1 + 1 + x + 1/2 * x^2 + O(x^3)

> (taylor(exp(x),x,0,3))[exato] 1 + x + 1/2 * x^2 + O(x^3)
```

`eval` and `simplify` preserve the expansion (and its `O`
term) unchanged; `expand` reorders it but keeps the `O` term;
a scalar multiple on the *left* (`2*taylor(...)`) works and
wraps the expansion in parentheses, while `taylor(...)` on
the left of an operator is the trailing-input error, as with
`diff` and `lim` (§6.1). `1 + taylor(...)` is *not*
simplified to `2 + x + ...`: it prints `1 + 1 + x + ...`, with
the `1` from the expansion left separate. And `taylor` results
do not feed every other command:

```text
> intg(taylor(exp(x),x,0,3),x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> numv(taylor(exp(x),x,0,3))recusado: operacao nao suportada pelo motor <symbol_not_bound>
```

Integrating a series and numerically evaluating a series are
refused. `diff` is not the only other carrier: `lim`,
`factor`, and `eq` also accept a `taylor` result, and `taylor`
of a `taylor` result is `ausente`:

```text
> lim(taylor(exp(x),x,0,3),x,0)[exato] <exists> 1 + O(0)

> factor(taylor(exp(x),x,0,3))[exato] 1/2 * (x^2 + 2 * x + 2 * O(x^3) + 2)

> eq(taylor(exp(x),x,0,3),taylor(exp(x),x,0,3))[exato] <decidido> verdadeiro

> taylor(taylor(exp(x),x,0,3),x,0,3)ausente: o motor nao produziu resultado matematico
```

(`lim` substitutes `x = 0` into the remainder atom, hence the
mechanical `O(0)`.) `diff` also refuses when the differentiation order reaches
the series order (§6.11):

```text
> diff(taylor(exp(x),x,0,4),x,4)recusado: operacao nao suportada pelo motor <series_differentiate_absent>
```

`diff` in general is the subject of the next section.

## 6.11 Series versus `taylor`, and differentiating a series

There is no `series` command in this REPL. Typing it gives
the unknown-function error, in every form:

```text
> series(exp(x),x,0,3)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> series(sin(x),x,0,5)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> series(1/(1-x),x,0,4)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> series(sin(x),x,1,2)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products
```

The corpus files named `20_series_exp`, `21_series_sin`,
`426_series_order_not_positive_int`, and so on are named for
the mathematics, but their contents use `taylor(...)` — that
is the series face of this REPL. `:help` confirms it: the
calculo family lists `taylor(f,x,x0,n)` and nothing called
`series`. If you are looking for "the series of `exp(x)` at
`0` to order `3`", the command is `taylor(exp(x),x,0,3)`, full
stop. The one command whose name contains `series` is
`ode_series`, which is not a series of an expression at all —
it is a power-series *solution* of an ODE, given by
coefficient lists, with a completely different argument shape:

```text
> ode_series([1,0,1],[1,0],[0,5])[exato] 1/24 * x^4 - 1/2 * x^2 + 1

> ode_series([1,0,1],[1,0])[exato] 1/24 * x^4 - 1/2 * x^2 + 1
```

Do not confuse the two: `taylor` expands a *known* expression
about a point; `ode_series` solves for an *unknown* function
from its coefficients. This chapter is about the first.

`taylor` is the series. Differentiating a series is then
differentiating a polynomial-plus-remainder, term by term,
and `diff` does exactly that — dropping the remainder order
by one, because the derivative of `(x - x0)^n` is
`n * (x - x0)^(n-1)`:

```text
> taylor(exp(x),x,0,4)[exato] 1 + x + 1/2 * x^2 + 1/6 * x^3 + O(x^4)

> diff(taylor(exp(x),x,0,4),x)[exato] 1 + x + 1/2 * x^2 + O(x^3)

> diff(taylor(sin(x),x,0,6),x)[exato] 1 - 1/2 * x^2 + 1/24 * x^4 + O(x^5)

> diff(taylor(exp(x),x,0,4),x,2)[exato] 1 + x + O(x^2)

> diff(taylor(cos(x),x,0,4),x)[exato] -x + O(x^3)

> diff(taylor(1/(1-x),x,0,4),x)[exato] 1 + 2 * x + 3 * x^2 + O(x^3)

> diff(taylor(1/(1-x),x,0,5),x,2)[exato] 2 + 6 * x + 12 * x^2 + O(x^3)
```

`diff(taylor(exp(x),x,0,4),x)` is the order-`4` expansion of
`exp(x)` differentiated, and it comes out as the order-`3`
expansion of `exp(x)` itself — because the derivative of
`exp(x)` is `exp(x)`. `diff(taylor(sin(x),x,0,6),x)` is the
order-`5` expansion of `cos(x)`. The remainder exponent drops
by exactly the order of differentiation: first derivative,
`O(x^4)` becomes `O(x^3)`; second derivative, `O(x^5)`
becomes `O(x^3)` in the last line. The result is a series of
the derivative, not a derivative of a series in the abstract —
and it agrees with differentiating first and expanding
second, which is the check to run when you are unsure:

```text
> diff(taylor(exp(x),x,0,4),x)[exato] 1 + x + 1/2 * x^2 + O(x^3)

> taylor(exp(x),x,0,3)[exato] 1 + x + 1/2 * x^2 + O(x^3)

> diff(taylor(sin(x),x,0,6),x)[exato] 1 - 1/2 * x^2 + 1/24 * x^4 + O(x^5)

> taylor(cos(x),x,0,5)[exato] 1 - 1/2 * x^2 + 1/24 * x^4 + O(x^5)
```

The edges are real. `D` — the formal derivative operator of
Chapter 4 — refuses a series outright; only `diff` differentiates
one. An order-`1` series has nothing left to differentiate
into, and is refused with its own reason:

```text
> D(taylor(exp(x),x,0,4),x)recusado: entrada invalida para esta operacao <differentiate_absent>

> diff(taylor(exp(x),x,0,1),x)recusado: operacao nao suportada pelo motor <series_differentiate_absent>

> diff(taylor(exp(x),x,0,3),x)[exato] 1 + x + O(x^2)

> diff(taylor(exp(x),x,0,4),x,4)recusado: operacao nao suportada pelo motor <series_differentiate_absent>
```

Differentiating an order-`4` series four times (or an
order-`3` series three times) reaches the remainder and is
refused with the same `<series_differentiate_absent>` tag.
Shifted series differentiate too, but the result is *not*
re-collected into powers of `(x - x0)`. It is printed as the
derivative of the written polynomial, with `(x - x0)` expanded
back out:

```text
> taylor(sin(x),x,1,3)[exato] sin(1) + cos(1) * (-1 + x) - 1/2 * sin(1) * (-1 + x)^2 + O((-1 + x)^3)

> diff(taylor(sin(x),x,1,3),x)[exato] cos(1) - sin(1) * x + sin(1) + O((-1 + x)^2)

> diff(taylor(exp(x),x,2,3),x)[exato] exp(2) + exp(2) * x - 2 * exp(2) + O((-2 + x)^2)

> diff(taylor(1/x,x,1,3),x)[exato] -1 + 2 * x - 2 + O((-1 + x)^2)
```

`cos(1) - sin(1) * x + sin(1)` is `cos(1) - sin(1) * (x - 1)`,
unsimplified; the remainder keeps its `(-1 + x)^2` form while
the polynomial part is written in `x`. If you want the
derivative's own Taylor expansion about the same centre,
expand the derivative directly:

```text
> diff(taylor(sin(x),x,1,3),x)[exato] cos(1) - sin(1) * x + sin(1) + O((-1 + x)^2)

> taylor(cos(x),x,1,2)[exato] cos(1) - sin(1) * (-1 + x) + O((-1 + x)^2)
```

The two are the same expansion, one printed unsimplified and
one printed about the centre. Differentiating a series and
expanding a derivative agree mathematically; they differ in
printing, and the difference is a reminder that `diff` works
on the *written* series, not on the function behind it.

## 6.12 Assumptions: `assume`

`assume` records a relation for the rest of the session. The
form is:

```text
assume <name> > <term>
assume <name> < <term>
assume <name> != <term>
```

where `<term>` is a number or a name. The response lists all
assumptions recorded so far:

```text
> assume a > 0hipoteses:
  a > 0

> assume b != 0hipoteses:
  a > 0
  b != 0

> assumehipoteses:
  a > 0
  b != 0

> assume clearhipoteses limpas
hipoteses: nenhuma declarada
```

Bare `assume` with no argument lists the current assumptions;
`assume clear` removes them all. Note the Portuguese:
`hipoteses:` (assumptions), `hipoteses limpas` (assumptions
cleared), `hipoteses: nenhuma declarada` (no assumptions
declared). The syntax is strict, and the errors say what is
allowed:

```text
> assume x >= 0erro[sintaxe] coluna 8: unexpected trailing text after the assumption

> assume x <= 0erro[sintaxe] coluna 8: unexpected trailing text after the assumption

> assume x == 0erro[sintaxe] coluna 8: '=' fixes a value: use 'a = 1' (binding); assume declares relations only

> assume 2 > 0erro[sintaxe] coluna 8: left side must be a name (letter or '_' first, then letters/digits/'_')

> assume x > 2*xerro[sintaxe] coluna 8: right-hand side must be a number or a name (arithmetic is not part of this slice)

> assume xerro[sintaxe] coluna 8: assume expects 'nome > 0', 'nome < termo' ou 'nome != 0' (use 'assume clear')

> assume x >erro[sintaxe] coluna 8: empty right-hand side of the assumption
```

Only `>`, `<`, and `!=` are allowed — not `>=`, `<=`, or `==`
(the error message for `==` distinguishes a binding `a = 1`
from an assumption). The left side must be a single name;
the right side a number or a single name, not an arithmetic
expression. `assume x > -1` and `assume x < 2` and
`assume x != 5` are all accepted. Assumptions are *not*
checked for consistency and *not* deduplicated: `assume x > 0`
twice records it twice, and `assume x > 0` followed by
`assume x < 0` records both, silently:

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

Assumptions survive `:clear` — they are not bindings, and
`:vars` does not list them. Only `assume clear` (or a fresh
process) removes them:

```text
> assume x > 0hipoteses:
  x > 0

> clear
> :varssem bindings de sessao (use 'nome = expressao')

> assumehipoteses:
  x > 0
```

The effect of an assumption is operation-specific, and for
this chapter it is mostly disappointing. The canonical
demonstration in the corpus is an *integral*, not a limit:
without `assume a > 0`, `intg(1/(x*x+a),x)` is refused as
`<quadratic_sign_undetermined>`; with it, the integral is
`arctan(a^(-1/2) * x) * a^(-1/2) + C`. For `intg(1/x,x)`,
`assume x > 0` changes the answer from `log(abs(x)) + C` to
`log(x) + C`:

```text
> intg(1/x,x)[exato] <closed> log(abs(x)) + C
condicoes:
nonzero(x)

> assume x > 0hipoteses:
  x > 0

> intg(1/x,x)[exato] <closed> log(x) + C
condicoes:
nonzero(x)
```

For `lim` and `taylor`, the assumptions probed here do not
change the outcome:

```text
> lim(1/(x*x+a),x,0)recusado: operacao nao suportada pelo motor <unknown>

> assume a > 0hipoteses:
  a > 0

> lim(1/(x*x+a),x,0)recusado: operacao nao suportada pelo motor <unknown>

> taylor(1/(x*x+a),x,0,3)ausente: o motor nao produziu resultado matematico

> lim(log(x),x,0,-1)ausente: o motor nao produziu resultado matematico <unknown>

> assume x > 0hipoteses:
  a > 0
  x > 0

> lim(log(x),x,0,-1)ausente: o motor nao produziu resultado matematico <unknown>

> lim(abs(x)/x,x,0,1)ausente: o motor nao produziu resultado matematico <unknown>

> taylor(abs(x),x,0,3)ausente: o motor nao produziu resultado matematico
```

`assume a > 0` does not enable `lim(1/(x*x+a),x,0)` or its
Taylor expansion; `assume x > 0` does not resolve
`lim(log(x),x,0,-1)`, `lim(abs(x)/x,x,0,1)`, or
`taylor(abs(x),x,0,3)`. And an unrelated assumption can even
*break* an operation that worked without it: in a fresh
session, `assume b != 2` followed by `intg(1/x,x)` is refused
with a bare `recusado: entrada invalida para esta operacao`,
whereas the same integral without the assumption is
`<closed> log(abs(x)) + C`. Assumptions are not a general
"make it work" switch; they are recorded relations that some
engines consult and others ignore, and occasionally one
poisons a path that previously succeeded. The rule for this
chapter is therefore: use `assume` when you are integrating
(Chapter 5) or refining (Chapter 2); for `lim` and `taylor`,
check the transcript with and without it, and believe the
transcript.

### 6.12.1 Stored hypotheses: `assumptions()`, `ask()`, `assuming()`

The session verb above activates hypotheses for the rest of the
process. Relations can also be *stored as a value* — a list of
relations — consulted, and applied to one calculation without
activating them:

```text
> H = assumptions(a>b, b>0)[exato] list((a > b),(b > 0))

> ask(a>b, assumptions(a>b))[exato] true
> ask(x>z, assumptions(x>y, y>z))[exato] true
> ask(x>0, assumptions(x>y, y>z, z>=0))[exato] true
> ask(z>0, assumptions(x>y, y>z, z>=0))[exato] unknown
> ask(a-b > 0, assumptions(a>b))[exato] true
> ask(a == c, assumptions(0<b, b<a, a<=c))[exato] unknown

> assuming(assumptions(a>b), refine(sqrt((a-b)^2)))[exato] a - b
> assuming(assumptions(a>0), refine(sqrt(a^2)))[exato] a
> assuming(assumptions(a>b), solve((a-b)*x==1,x))[exato] list((x==(-b + a)^(-1)))
```

`assumptions(...)` validates that every argument is a relation and
that the set is consistent — an inconsistent set is refused before
any list is returned (unlike the session verb, which records
contradictions silently). `ask(pred, H)` consults a difference
graph over atoms (symbols and constants), composing `<`/`=`/`>`
transitively; what is neither provable nor refutable comes back
`unknown`, never a guess. Relations are normalised to sign
predicates on the difference (`greater(a,b)` becomes `positive(a-b)`),
which is what `refine` uses — `simplify` under `assuming` stops at
`abs(a-b)` by contract. `assuming(H, expr)` injects `H` only for
`simplify`/`full_simplify`/`refine`/`solve` and restores the previous
context afterwards; other inner calls are refused. As with `solve`
in Chapter 8, the list form produced by `assuming` does **not**
carry the hypotheses: `assuming` is evaluation under a context, not
persisted provenance.

Limitations of this slice: chained comparisons (`0 < b < a`) are
not accepted — write `0<b, b<a`; predicate facts such as
`integer(n)` or `real(x)` are not yet accepted by `assumptions`
(relations only); `assume(H)` activating a named group and
`assumptions()` with no arguments inspecting the active context are
not implemented.

## 6.13 Refusals, collected

The refusals of this chapter, by family:

- **Arity and syntax** — before any mathematics: `lim(x)`,
  `lim(x^2,x)`, `taylor(exp(x),x)`, `taylor()`; trailing
  input after a command used on the left of an operator
  (`lim(...) + 1`, `taylor(...) * 2`).
- **Invalid arguments** — `recusado: entrada invalida ...`:
  direction `2`, `-2`, or `pi` (`<limit_direction_invalid>`)
  (integer-valued forms such as `1.0` and `1+0` are accepted);
  non-variable second argument
  (`<variable_expected_got_constant>` / `_got_value` /
  `_got_function` / `_got_operator`); order `0`, negative,
  non-integral, symbolic, or constant
  (`<taylor_order_not_positive_int>`; integer-valued decimals
  such as `3.0` and evaluated expressions such as `1+1` are
  accepted).
- **No mathematical result** — `ausente: o motor nao
  produziu resultado matematico`: `<unknown>` (it cannot
  decide: `x*sin(1/x)`, `x/exp(x)`, `(1+1/x)^x` at `inf`,
  `x^x` at `0`); `<bounded>` (bounded oscillation:
  `sin(1/x)`, `sin(x)` at `inf`); `<does-not-exist>`
  (`exp(±1/x)` two-sided at `0`); and bare `ausente` with no
  reason (`taylor` at a symbolic centre, `taylor(log(x),x,0,3)`,
  orders above `64` — for `exp` and for other functions too).
- **Unsupported subject** — `recusado: operacao nao
  suportada pelo motor`: `taylor` of a declared function or
  of `gamma`/`abs`/`sign`; `intg`/`numv` of a `taylor`
  result; `diff` of a `taylor` result at order `1`, or when
  the differentiation order reaches the series order
  (`<series_differentiate_absent>`). (`lim`, `factor`, and
  `eq` do carry a `taylor` result; §6.10.)
- **Unknown names** — `erro[nome-desconhecido]`: `series(...)`
  in any form, `O(x)`, `O(x^2)`, and any other name outside
  the confirmed catalogue.

The distinction between `ausente` and `recusado` is the one
to keep. `recusado` says the *request* is malformed for this
operation; `ausente` says the request was well-formed and the
engine has no result for it. A `recusado` is fixed by
changing the input. An `ausente` is fixed, if at all, by
changing the mathematics — rewriting the expression, using a
Taylor expansion, or accepting that the limit is beyond this
engine. The angle-bracket reason is the engine's diagnosis
of which case you are in; it is part of the answer.

## 6.14 Summary

- `lim(f, x, a)` gives the two-sided limit; `lim(f, x, a, 1)`
  and `lim(f, x, a, -1)` give the right- and left-hand
  limits; `lim(f, x, a, 0)` writes the two-sided limit
  explicitly. The direction is `1`, `-1`, or `0`, evaluated
  numerically (so `1.0`, `0.0`, and `1+0` work too); `oo`/`-oo`
  are accepted for the point as well as `inf`/`-inf`.
  A success prints `[exato] <exists> <value>`; `eval(lim(...))`
  prints the bare value without `<exists>`.
- At a pole, one-sided limits are `±infinity` and the
  two-sided limit is `complex-infinity` when both sides are
  unbounded in opposite directions, or `+infinity` /
  `-infinity` when they agree (finite disagreement gives
  `ausente`, e.g. `abs(x)/x`).
  `exp(-1/x)` at `0` has one-sided limits `0` and `+infinity`
  and a two-sided answer of `ausente ... <does-not-exist>`.
- `0/0` forms such as `sin(x)/x`, `(1-cos(x))/x^2`,
  `(exp(x)-1)/x`, and `log(1+x)/x` are resolved. `1^∞` forms
  mostly are not: `(1+x)^(1/x)` at `0` gives `e`, but
  `(1+1/x)^x` at `inf`, `x^(1/x)`, and `x^x` are `ausente`.
- `taylor(f, x, x0, n)` expands in powers of `x - x0` with
  degree `< n`, plus `O((x - x0)^n)`. At `x0 = 0` it is the
  Maclaurin series. `n` is the remainder exponent, not the
  number of terms: `taylor(sin(x),x,0,3)` is `x + O(x^3)`.
- `O(...)` is generated by `taylor` and cannot be typed.
  `series(...)` is not a command; `taylor` is the series
  face. `diff` differentiates a `taylor` result term by term,
  dropping the remainder order; `D` does not.
- `assume` records relations (`>`, `<`, `!=` only) that
  survive `:clear` and are removed only by `assume clear`.
  It changes some integrals, but in the probes for this
  chapter it changes no limit and no Taylor expansion.
  When in doubt, run it both ways and read the transcript.

With `lim` and `taylor` you now have the two halves of
local analysis: the value a function approaches, and the
powers that build it. The next chapter takes up integration,
where both halves return — limits set the bounds, and series
integrate term by term in the one case where the engine
allows it.
