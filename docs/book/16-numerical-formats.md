# Chapter 16 — Numerical Methods, Output Formats and Refusals

> *The symmath REPL (`smu_adapter`) — REPL syntax only. Every example in this
> chapter was captured by running the existing binary
> (`printf '...' | timeout 10 ./build/ui/smu_adapter`); nothing was built
> and no C++ API is used anywhere in this chapter.*

---

Most of this book has been about exact answers. A derivative is a closed
form, an integral is a closed form, a `dsolve` family is a closed form
with arbitrary constants. This chapter is about the other half of the
machine: what happens when the answer is a *sample*, a *root found by
iteration*, a *maximum value*, or a decimal with an error bound attached —
and, just as important, how the REPL says “I do not have that” instead of
inventing something plausible.

Three numerical commands carry the chapter:

- `ndsolve` integrates an ordinary differential equation **numerically**,
  returning a list of sampled values on a `1/10`-step grid. Where `dsolve`
  (Chapter 9) returns `exp(-x) * C1`, `ndsolve` returns eleven
  `(x, value ± 0.000001)` pairs on `[0,1]` that approximate $e^{-x}$ at
  eleven points (§16.2).
- `roots_system` finds the roots of one polynomial, or of a system of
  polynomials, returning exact integers and unit roots when it can, and
  rational approximations with denominator $2^{51}$ when it cannot
  (§16.3).
- `find_maximum` returns the **value** of a maximum — never the point
  where it occurs — for a recognisable family of functions, and refuses
  unbounded or unrecognised inputs (§16.4).

Around those three sits `numv`, the numerical evaluator (§16.5). `numv`
is the command whose ordinary successful answers are labelled
`[aproximado]` with a receipt, rather than the exact answers elsewhere
in the book (the `ndsolve` samples of §16.2 are also `[aproximado]`,
but carry no receipt), and it is the only one that routinely prints a
*conditions block* — a small receipt naming the method used, the
precision requested and the precision actually achieved, the rounding
mode, and a bound on the error.

The second half of the chapter is about how answers are *rendered* and
*refused*. `:format` (§16.6) has six names but, in the piped sessions
captured here, only two visibly different renderings; `:width` and
`:height` accept a range and otherwise change nothing observable.
Status tags such as `<closed>`, `<exists>`, `<complete>` and
`<determined>` (§16.7) are the engine's signed statements about what it
claims to have done. And the refusal taxonomy (§16.8) — *entrada
invalida para esta operacao*, *operacao nao suportada pelo motor*,
`unknown function name` with its occasional `did you mean` — is the
vocabulary of absence: the REPL never fabricates a value it does not
have, and it tells you which kind of absence you have met (§16.10).

A word on language, as in every chapter: the program's own words —
`recusado`, `condicoes`, `metodo`, `precisao`, `erro_acotado`,
`entrada invalida para esta operacao`, `operacao nao suportada pelo
motor` — are Portuguese and are quoted verbatim. English is used for the
explanation; the outputs are not translated, because a mistranslated
status tag is a wrong status tag. The banner and prompt are as in
Chapter 1:

```text
sm-ui 0.1 (rev a358a6d8) | nucleo C99 puro | catalogo confirmado: 174 funcs, 3 consts | digite ':help'

> :helpcomandos por familia (catalogo confirmado):
  algebraica: simplify expand factor together apart cancel texp treduce numv
  calculo:    diff(f,x[,n]) intg(f,x[,a,b]) lim(f,x,a) taylor(f,x,x0,n)
  equacoes:   eq(l,r) solve(eq,x) solve([eq1,..],[x,y])
  ...
  sessao: help version format linear|2d|pretty|canonical|standard(=linear) precision N|off width N height N clear quit exit vars hist banner
  formas com dois-pontos: :help :vars :hist :clear :quit ... equivalem sem ':'
```

Notice what `:help` does *not* say. It does not mention `ndsolve`,
`roots_system` or `find_maximum` at all. Those three commands are
discoverable only by trying them — which is exactly what this chapter
does, and what the reader should do. The help line for `format` names
`standard` as an alias of `linear`; §16.6 reports what that alias does
and does not do once the session is already in `canonical` mode.

## 16.1 The three kinds of answer: `[exato]`, `[aproximado]`, refusal

Every line the REPL answers with a result carries one of two markers
immediately after the input, before any status tag:

```text
> eval(1/3)[exato] 1/3

> numv(1/3)[aproximado] <machine-approximation> 0.333333 ± 0.000001
condicoes:
metodo:produto_valores_parciais
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00

> find_maximum(-x^2+4,x)[exato] 4
```

`[exato]` means the printed object is a symbolic object in the engine's
own exact arithmetic: integers, fractions, radicals, `pi`, `e`, `I`,
lists of the same. `[aproximado]` means the printed object contains a
decimal approximation. In the default (linear-family) rendering a real
approximation is printed as `value ± 0.000001` — e.g.
`3.141593 ± 0.000001`, not `pi` itself; complex approximations keep
the `~` form (`~0.000000+~3.141593I`), and the canonical/debug
rendering prints real approximations with `~` instead of `±` (§16.6).
The explicit tolerance is the contract: the printed decimal is never
`pi` itself.

The third kind of answer has no marker at all, because there is no
answer. It begins with `recusado:` or `erro[...]`:

```text
> numv(pi,0)recusado: entrada invalida para esta operacao <numv_digits_invalid>

> asin(x)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'sin'?

> :format boguserro[sintaxe] coluna 8: format expects 'linear', '2d', 'pretty', 'canonical', 'standard' (alias de linear) or 'debug' (alias de canonical)
```

Note the three different shapes. A `recusado:` line is a *decision*: the
input was understood, and the operation declined it, naming a reason in
angle brackets. An `erro[nome-desconhecido]` line is a *parse-time*
rejection: the name was never in the confirmed catalogue, so no
operation was ever attempted. An `erro[sintaxe]` line is a malformed
session command. §16.8 gives the full taxonomy; for now, hold on to the
distinction between *refused* and *unknown*, because it runs through
the whole chapter.

One warning before the numerical commands. The marker `[exato]` does
not mean “this decimal is exact”, and it does not even mean “this
rational is the exact value of the mathematical object”. `ndsolve`
prints `[aproximado]` above `(value ± 0.000001)` pairs that are
*approximations* of $e^{-x}$, and `roots_system` prints `[exato]`
above a fraction that approximates $\sqrt{2}$ to sixteen digits. What
`[exato]` guarantees is weaker and purely internal: the printed object
is built from exact rational arithmetic (for `roots_system`, a rational
image of a double — no error bound is printed). The reader who wants an
error bound must look for one — and, for `roots_system`, there is none
to find. `numv` is the exception that proves the rule: it is the
command that *does* print an error bound.

## 16.2 `ndsolve`: sampled solutions of ordinary differential equations

`ndsolve` is the numerical counterpart of `dsolve`: it exists
for equations that have no closed-form solution — `y' = y +
\sin y`, the pendulum `y'' = \sin y`, and the like. Where
`dsolve` returns a family with constants, `ndsolve` returns
one sampled trajectory for the initial conditions given.

### 16.2.1 The scalar form

`ndsolve` takes a list of equations — the differential equation
first, then the initial conditions — the dependent variable, and
a range. The range contains only the independent variable and
its bounds (and, optionally, the number of subintervals); it
never carries values of `y`, which live in the equations list,
as in Mathematica's `NDSolve[{eq, y[x0] == y0}, {y, {x0, x1}}]`:

```text
ndsolve([derivative(y,[1]) == f, y(a) == y0], y, [x, a, b])
ndsolve([derivative(y,[1]) == f, y(a) == y0], y, [x, a, b, steps])
```

The point in `y(a) == y0` is explicit: it must be one of the
two bounds of the range, and integration starts there, walking
toward the other bound. It need not be the first bound, and it
need not be `0`:

```text
> ndsolve([derivative(y,[1])==-y,y(2)==1.5],y,[x,2,5])[aproximado] list(list(2,(1.500000 ± 0.000001)),list(21/10,(1.357256 ± 0.000001)),list(11/5,(1.228096 ± 0.000001)),list(23/10,(1.111228 ± 0.000001)),list(12/5,(1.005480 ± 0.000001)),list(5/2,(0.909796 ± 0.000001)),list(13/5,(0.823218 ± 0.000001)),list(27/10,(0.744878 ± 0.000001)),list(14/5,(0.673994 ± 0.000001)),list(29/10,(0.609855 ± 0.000001)),list(3,(0.551820 ± 0.000001)),list(31/10,(0.499307 ± 0.000001)),list(16/5,(0.451792 ± 0.000001)),list(33/10,(0.408798 ± 0.000001)),list(17/5,(0.369896 ± 0.000001)),list(7/2,(0.334696 ± 0.000001)),list(18/5,(0.302845 ± 0.000001)),list(37/10,(0.274026 ± 0.000001)),list(19/5,(0.247949 ± 0.000001)),list(39/10,(0.224353 ± 0.000001)),list(4,(0.203003 ± 0.000001)),list(41/10,(0.183685 ± 0.000001)),list(21/5,(0.166205 ± 0.000001)),list(43/10,(0.150389 ± 0.000001)),list(22/5,(0.136077 ± 0.000001)),list(9/2,(0.123128 ± 0.000001)),list(23/5,(0.111411 ± 0.000001)),list(47/10,(0.100809 ± 0.000001)),list(24/5,(0.091215 ± 0.000001)),list(49/10,(0.082535 ± 0.000001)),list(5,(0.074681 ± 0.000001)))
```

The range itself is always written ascending, `[x, lo, hi]`: the
direction comes from the condition, never from swapping the
bounds. A condition at the upper bound walks backwards:

```text
> ndsolve([derivative(y,[1])==-y,y(5)==1.5],y,[x,2,5])[aproximado] list(list(5,(1.500000 ± 0.000001)),list(49/10,(1.657756 ± 0.000001)),list(24/5,(1.832104 ± 0.000001)),list(47/10,(2.024788 ± 0.000001)),list(23/5,(2.237736 ± 0.000001)),list(9/2,(2.473081 ± 0.000001)),list(22/5,(2.733177 ± 0.000001)),list(43/10,(3.020627 ± 0.000001)),list(21/5,(3.338309 ± 0.000001)),list(41/10,(3.689402 ± 0.000001)),list(4,(4.077420 ± 0.000001)),list(39/10,(4.506245 ± 0.000001)),list(19/5,(4.980171 ± 0.000001)),list(37/10,(5.503940 ± 0.000001)),list(18/5,(6.082793 ± 0.000001)),list(7/2,(6.722526 ± 0.000001)),list(17/5,(7.429540 ± 0.000001)),list(33/10,(8.210910 ± 0.000001)),list(16/5,(9.074459 ± 0.000001)),list(31/10,(10.028827 ± 0.000001)),list(3,(11.083567 ± 0.000001)),list(29/10,(12.249235 ± 0.000001)),list(14/5,(13.537497 ± 0.000001)),list(27/10,(14.961247 ± 0.000001)),list(13/5,(16.534734 ± 0.000001)),list(5/2,(18.273706 ± 0.000001)),list(12/5,(20.195567 ± 0.000001)),list(23/10,(22.319551 ± 0.000001)),list(11/5,(24.666917 ± 0.000001)),list(21/10,(27.261157 ± 0.000001)),list(2,(30.128236 ± 0.000001)))
```

A point outside the range is refused, and so is a descending
range:

```text
> ndsolve([derivative(y,[1])==-y,y(3)==1],y,[x,0,1])recusado: entrada invalida para esta operacao <ndsolve_condition_anchor_mismatch>

> ndsolve([derivative(y,[1])==-y,y(2)==1.5],y,[x,5,2])recusado: entrada invalida para esta operacao <ndsolve_range_descending>
```


The plain form `ndsolve(f, y, x, a, b, y0)` means exactly the
same for first-order equations. The answer is a list of
pairs `(x, y)`, one per grid point, from `a` to `b` inclusive:

```text
> ndsolve([derivative(y,[1])==-y,y(0)==1],y,[x,0,1])[aproximado] list(list(0,(1.000000 ± 0.000001)),list(1/10,(0.904838 ± 0.000001)),list(1/5,(0.818731 ± 0.000001)),list(3/10,(0.740818 ± 0.000001)),list(2/5,(0.670320 ± 0.000001)),list(1/2,(0.606531 ± 0.000001)),list(3/5,(0.548812 ± 0.000001)),list(7/10,(0.496586 ± 0.000001)),list(4/5,(0.449329 ± 0.000001)),list(9/10,(0.406570 ± 0.000001)),list(1,(0.367880 ± 0.000001)))

> ndsolve([derivative(y,[1])==-y,y(0)==1],y,[x,0,1,4])[aproximado] list(list(0,(1.000000 ± 0.000001)),list(1/4,(0.778809 ± 0.000001)),list(1/2,(0.606543 ± 0.000001)),list(3/4,(0.472381 ± 0.000001)),list(1,(0.367894 ± 0.000001)))
```

Without the `steps` entry the grid is a fixed step of $1/10$,
plus a final partial step to `b` when `b-a` is not a multiple
of $1/10$. The initial value always belongs to the *first*
bound, so a reversed interval integrates backwards from `a`
to `b`:

```text
> ndsolve([derivative(y,[1])==-y,y(1)==1],y,[x,0,1])[aproximado] list(list(1,(1.000000 ± 0.000001)),list(9/10,(1.105171 ± 0.000001)),list(4/5,(1.221403 ± 0.000001)),list(7/10,(1.349858 ± 0.000001)),list(3/5,(1.491824 ± 0.000001)),list(1/2,(1.648721 ± 0.000001)),list(2/5,(1.822118 ± 0.000001)),list(3/10,(2.013752 ± 0.000001)),list(1/5,(2.225540 ± 0.000001)),list(1/10,(2.459601 ± 0.000001)),list(0,(2.718280 ± 0.000001)))
```

Second-order equations add a condition for
`derivative(y,[1])`, in any order in the equations list:

```text
ndsolve([derivative(y,[2]) == f, y(a) == y0, derivative(y,[1]) == v0], y, [x, a, b])
```

```text
> ndsolve([derivative(y,[2])==-y,y(0)==1,derivative(y,[1])==0],y,[x,0,1])[aproximado] list(list(0,(1.000000 ± 0.000001)),list(1/10,(0.995004 ± 0.000001)),list(1/5,(0.980067 ± 0.000001)),list(3/10,(0.955337 ± 0.000001)),list(2/5,(0.921061 ± 0.000001)),list(1/2,(0.877583 ± 0.000001)),list(3/5,(0.825336 ± 0.000001)),list(7/10,(0.764843 ± 0.000001)),list(4/5,(0.696707 ± 0.000001)),list(9/10,(0.621611 ± 0.000001)),list(1,(0.540303 ± 0.000001)))
```

This is $\cos(x)$ sampled: $0.87758\ldots$ at $1/2$ and
$0.54032\ldots$ at $1$.

The first argument is an expression in the dependent and independent
variables — the derivative $y'$ written as a formula, exactly as in the
right-hand side of a first-order equation. The answer is a list of
pairs `(x, y)`, one per grid point, from `a` to `b` inclusive:

```text
> ndsolve(1,y,x,0,1,0)[aproximado] list(list(0,(0.000000 ± 0.000001)),list(1/10,(0.100000 ± 0.000001)),list(1/5,(0.200000 ± 0.000001)),list(3/10,(0.300000 ± 0.000001)),list(2/5,(0.400000 ± 0.000001)),list(1/2,(0.500000 ± 0.000001)),list(3/5,(0.600000 ± 0.000001)),list(7/10,(0.700000 ± 0.000001)),list(4/5,(0.800000 ± 0.000001)),list(9/10,(0.900000 ± 0.000001)),list(1,(1.000000 ± 0.000001)))

> ndsolve(0,y,x,0,1,3)[aproximado] list(list(0,(3.000000 ± 0.000001)),list(1/10,(3.000000 ± 0.000001)),list(1/5,(3.000000 ± 0.000001)),list(3/10,(3.000000 ± 0.000001)),list(2/5,(3.000000 ± 0.000001)),list(1/2,(3.000000 ± 0.000001)),list(3/5,(3.000000 ± 0.000001)),list(7/10,(3.000000 ± 0.000001)),list(4/5,(3.000000 ± 0.000001)),list(9/10,(3.000000 ± 0.000001)),list(1,(3.000000 ± 0.000001)))
```

The second line is the constant trajectory, every value `3`:

The grid is a **fixed step of $1/10$**, plus a final partial step
to $b$ when $b-a$ is not a multiple of $1/10$: endpoints included,
but the number of points grows with the interval length. On
$[0,1]$ that is eleven points; over $[0, 0.5]$ the same command
gives six points:

```text
> ndsolve(-y,y,x,0,0.5,1)[aproximado] list(list(0,(1.000000 ± 0.000001)),list(1/10,(0.904838 ± 0.000001)),list(1/5,(0.818731 ± 0.000001)),list(3/10,(0.740818 ± 0.000001)),list(2/5,(0.670320 ± 0.000001)),list(1/2,(0.606531 ± 0.000001)))
```

and over $[0,2]$ it gives twenty-one points, the first eleven of which
are exactly the values over $[0,1]$. A short interval can end on a
partial step: on $[0, 0.09]$ there are only two points, and on
$[0, 0.35]$ the last step is $0.05$, not $1/10$:

```text
> ndsolve(-y,y,x,0,0.09,1)[aproximado] list(list(0,(1.000000 ± 0.000001)),list(9/100,(0.913931 ± 0.000001)))

> ndsolve(-y,y,x,0,0.35,1)[aproximado] list(list(0,(1.000000 ± 0.000001)),list(1/10,(0.904838 ± 0.000001)),list(1/5,(0.818731 ± 0.000001)),list(3/10,(0.740818 ± 0.000001)),list(7/20,(0.704688 ± 0.000001)))
```

```text
> ndsolve(-y,y,x,0,2,1)[aproximado] list(list(0,(1.000000 ± 0.000001)),list(1/10,(0.904838 ± 0.000001)),list(1/5,(0.818731 ± 0.000001)),list(3/10,(0.740818 ± 0.000001)),list(2/5,(0.670320 ± 0.000001)),list(1/2,(0.606531 ± 0.000001)),list(3/5,(0.548812 ± 0.000001)),list(7/10,(0.496586 ± 0.000001)),list(4/5,(0.449329 ± 0.000001)),list(9/10,(0.406570 ± 0.000001)),list(1,(0.367880 ± 0.000001)),list(11/10,(0.332871 ± 0.000001)),list(6/5,(0.301195 ± 0.000001)),list(13/10,(0.272532 ± 0.000001)),list(7/5,(0.246597 ± 0.000001)),list(3/2,(0.223130 ± 0.000001)),list(8/5,(0.201897 ± 0.000001)),list(17/10,(0.182684 ± 0.000001)),list(9/5,(0.165299 ± 0.000001)),list(19/10,(0.149569 ± 0.000001)),list(2,(0.135336 ± 0.000001)))
```

The name of the independent variable is immaterial: `ndsolve(-y,y,t,0,1,1)`
returns the identical list as with `x`. What matters is the formula
and the initial value. Doubling the initial value doubles every value,
exactly as the linear theory promises:

```text
> ndsolve(-y,y,x,0,1,2)[aproximado] list(list(0,(2.000000 ± 0.000001)),list(1/10,(1.809675 ± 0.000001)),list(1/5,(1.637462 ± 0.000001)),list(3/10,(1.481637 ± 0.000001)),list(2/5,(1.340641 ± 0.000001)),list(1/2,(1.213062 ± 0.000001)),list(3/5,(1.097624 ± 0.000001)),list(7/10,(0.993171 ± 0.000001)),list(4/5,(0.898659 ± 0.000001)),list(9/10,(0.813140 ± 0.000001)),list(1,(0.735760 ± 0.000001)))
```

Nonlinear right-hand sides work the same way. For $y' = -y^2$, $y(0)=1$,
the sampled values decay like $1/(1+x)$:

```text
> ndsolve(-y^2,y,x,0,1,1)[aproximado] list(list(0,(1.000000 ± 0.000001)),list(1/10,(0.909091 ± 0.000001)),list(1/5,(0.833334 ± 0.000001)),list(3/10,(0.769231 ± 0.000001)),list(2/5,(0.714286 ± 0.000001)),list(1/2,(0.666667 ± 0.000001)),list(3/5,(0.625000 ± 0.000001)),list(7/10,(0.588236 ± 0.000001)),list(4/5,(0.555556 ± 0.000001)),list(9/10,(0.526316 ± 0.000001)),list(1,(0.500000 ± 0.000001)))
```

At $x=1$ the exact value is $1/2$; the printed value is
`0.500000 ± 0.000001`. Right-hand sides in the independent variable alone work
too; $y' = 2x$, $y(0)=0$ is integrated exactly, because its samples are
$x^2$:

```text
> ndsolve(2*x,y,x,0,1,0)[aproximado] list(list(0,(0.000000 ± 0.000001)),list(1/10,(0.010000 ± 0.000001)),list(1/5,(0.040000 ± 0.000001)),list(3/10,(0.090000 ± 0.000001)),list(2/5,(0.160000 ± 0.000001)),list(1/2,(0.250000 ± 0.000001)),list(3/5,(0.360000 ± 0.000001)),list(7/10,(0.490000 ± 0.000001)),list(4/5,(0.640000 ± 0.000001)),list(9/10,(0.810000 ± 0.000001)),list(1,(1.000000 ± 0.000001)))
```

and $y' = \sin x$, $y(0)=0$ gives the sampled values of $1-\cos x$:

```text
> ndsolve(sin(x),y,x,0,1,0)[aproximado] list(list(0,(0.000000 ± 0.000001)),list(1/10,(0.004996 ± 0.000001)),list(1/5,(0.019933 ± 0.000001)),list(3/10,(0.044664 ± 0.000001)),list(2/5,(0.078939 ± 0.000001)),list(1/2,(0.122417 ± 0.000001)),list(3/5,(0.174664 ± 0.000001)),list(7/10,(0.235158 ± 0.000001)),list(4/5,(0.303293 ± 0.000001)),list(9/10,(0.378390 ± 0.000001)),list(1,(0.459698 ± 0.000001)))
```

A reversed *range* is an error: the range form must be ascending
(the transcript below refuses `[x,1,0]` with
`<ndsolve_range_descending>`). The plain form is the exception:
`ndsolve(-y,y,x,1,0,1)` starts at the first bound, `1`, and walks
backwards to `0` with the same step rule as a forward interval, as
the next paragraph shows:

```text
> ndsolve(-y,y,[x,1,0,1])recusado: entrada invalida para esta operacao <ndsolve_range_descending>
```

The legacy form `ndsolve(-y,y,x,1,0,1)` gives the backwards-walk
list shown above — the plain form walks from its first bound,
whereas the range form requires ascending bounds and anchors the
walk at the condition point.

A degenerate interval gives the single initial point:

```text
> ndsolve(-y,y,x,0,0,1)[aproximado] list(list(0,(1.000000 ± 0.000001)))
```

### 16.2.2 `ndsolve` versus `dsolve`

The contrast with Chapter 9 is the point of the command. `dsolve` asks
for a *family*; `ndsolve` asks for *one trajectory, sampled*:

```text
> dsolve(D(y,x)==-y,y)[exato] <constcoef> exp(-x) * C1

> ndsolve(-y,y,x,0,1,1)[aproximado] list(list(0,(1.000000 ± 0.000001)),list(1/10,(0.904838 ± 0.000001)),list(1/5,(0.818731 ± 0.000001)),list(3/10,(0.740818 ± 0.000001)),list(2/5,(0.670320 ± 0.000001)),list(1/2,(0.606531 ± 0.000001)),list(3/5,(0.548812 ± 0.000001)),list(7/10,(0.496586 ± 0.000001)),list(4/5,(0.449329 ± 0.000001)),list(9/10,(0.406570 ± 0.000001)),list(1,(0.367880 ± 0.000001)))
```

`dsolve` prints the exact solution `exp(-x) * C1`; with $C_1 = 1$ the
value at $x=1$ is $e^{-1} = 0.3678794411\ldots$ The `ndsolve` value at
$x=1$ is printed as `0.367880 ± 0.000001` — the fixed tolerance
covers the difference, and no method or error bound beyond that
`±` is printed. Use `dsolve` when a closed form exists and you want
it; use `ndsolve` when you want a table. The two answers are not
interchangeable, and the REPL does not pretend they are: one carries
a status tag (`<constcoef>`), the other carries none at all.

This is the first of several places in this chapter where the absence
of information is itself the information. `ndsolve` prints no
`condicoes:` block, no `metodo:`, no `erro_acotado:` — the
`± 0.000001` on each sample is the whole accuracy statement, and it
is a fixed tolerance, not a computed bound. The honest reading is:
*printed to a fixed tolerance, approximate mathematics*.

### 16.2.3 Systems

The system form takes a list of right-hand sides, a list of dependent
variables, the independent variable, the interval, and a list of
initial values, in the same order:

```text
ndsolve([f1, f2], [y, z], x, a, b, [y0, z0])
```

Here $y' = z$, $z' = -y$, with $y(0)=1$, $z(0)=0$ — the harmonic
oscillator, whose exact solution is $y=\cos x$, $z=-\sin x$:

```text
> ndsolve([z,-y],[y,z],x,0,1,[1,0])[aproximado] list(list(0,(1.000000 ± 0.000001),(0.000000 ± 0.000001)),list(1/10,(0.995004 ± 0.000001),(-0.099833 ± 0.000001)),list(1/5,(0.980067 ± 0.000001),(-0.198669 ± 0.000001)),list(3/10,(0.955337 ± 0.000001),(-0.295520 ± 0.000001)),list(2/5,(0.921061 ± 0.000001),(-0.389418 ± 0.000001)),list(1/2,(0.877583 ± 0.000001),(-0.479425 ± 0.000001)),list(3/5,(0.825336 ± 0.000001),(-0.564642 ± 0.000001)),list(7/10,(0.764843 ± 0.000001),(-0.644217 ± 0.000001)),list(4/5,(0.696707 ± 0.000001),(-0.717356 ± 0.000001)),list(9/10,(0.621611 ± 0.000001),(-0.783326 ± 0.000001)),list(1,(0.540303 ± 0.000001),(-0.841470 ± 0.000001)))
```

Each grid point is a triple `(x, y, z)`. The values track $\cos x$ and
$-\sin x$ to roughly the same few-$10^{-7}$ accuracy as the scalar
case. A system with mismatched lengths is refused, not padded:

```text
> ndsolve([z,-y],[y,z],x,0,1,[1])recusado: entrada invalida para esta operacao <ndsolve_system_dim_mismatch>

> ndsolve([z,-y],[y],x,0,1,[1,0])recusado: entrada invalida para esta operacao <ndsolve_system_dim_mismatch>
```

### 16.2.4 Refusals of `ndsolve`

The refusal tags for `ndsolve` are all *entrada invalida para esta
operacao* — input errors, not engine limitations — except that two of
the underlying reasons (`<step-too-small>`, `<not-converged>`) are
about the numerics, not the shape of the call. The observed inventory:

| Call | Refusal | Meaning |
|---|---|---|
| `ndsolve(y,x,0,1,1)` (5 arguments) | `<ndsolve_arity>` | Too few arguments. |
| `ndsolve(-y,y,x,0,1)` (5 arguments) | `<ndsolve_arity>` | Initial value missing. |
| `ndsolve(-2*y,y,x,0,1,1,extra)` (7 arguments) | `<ndsolve_arity>` | Too many arguments. |
| `ndsolve(-2*y,2,x,0,1,1)` | `<ndsolve_unknown_not_symbol>` | Dependent variable must be a symbol, not `2`. |
| `ndsolve(-z,y,x,0,1,1)` | `<step-too-small>` | Right-hand side mentions a variable other than the dependent one. |
| `ndsolve(a*y,y,x,0,1,1)` | `<step-too-small>` | Unbound parameter `a` in the right-hand side. |
| `ndsolve(1/0,y,x,0,1,0)` | `<step-too-small>` | Singular right-hand side. |
| `ndsolve(-y,y,x,0,1,pi)` | `<not-converged>` | Initial value must be numeric; `pi` is not accepted here. |
| `ndsolve(-y,y,x,0,1,1/2)` | `<not-converged>` | Initial value must be an integer or a decimal; a fraction is not accepted. |
| `ndsolve(-y,y,x,0,1,1/1)` | `<not-converged>` | Even a fraction that equals an integer is refused. |
| `ndsolve(-y,y,x,0,pi,1)` | `<not-converged>` | A bound must be an integer or a decimal; `pi` is not accepted. |
| `ndsolve(-y,y,x,0,1/2,1)` | `<not-converged>` | A fractional bound is refused, like a fractional initial value. |
| `ndsolve(-y,y,2,0,1,1)` | `<ndsolve_variable_not_symbol>` | Independent variable must be a symbol, not `2`. |

```text
> ndsolve(y,x,0,1,1)recusado: entrada invalida para esta operacao <ndsolve_arity>

> ndsolve(-2*y,2,x,0,1,1)recusado: entrada invalida para esta operacao <ndsolve_unknown_not_symbol>

> ndsolve(-z,y,x,0,1,1)recusado: entrada invalida para esta operacao <step-too-small>

> ndsolve(-y,y,x,0,1,pi)recusado: entrada invalida para esta operacao <not-converged>

> ndsolve(-y,y,x,0,1,1/2)recusado: entrada invalida para esta operacao <not-converged>

> ndsolve(-y,y,x,0,1,1/1)recusado: entrada invalida para esta operacao <not-converged>

> ndsolve(-y,y,x,0,pi,1)recusado: entrada invalida para esta operacao <not-converged>

> ndsolve(-y,y,2,0,1,1)recusado: entrada invalida para esta operacao <ndsolve_variable_not_symbol>
```

So the numeric-form rule for bounds and the initial value is:
integers and decimals only. `0.5` is accepted where `1/2` is
refused, and `pi` is refused in every numeric position.

Two lessons follow. First, the engine does not silently treat `pi` as
a number, or `a` as a parameter to be left symbolic, or `z` as a
second state variable: each is a refusal with a tag, and the tag is
the only explanation you get. Second, the tag `<step-too-small>` is a
poor name for “the right-hand side is not a function of the declared
variables alone”. The REPL reuses numeric-failure tags for input
failures; §16.8 discusses this reuse. What matters in practice is
that the call is refused rather than integrated with a guessed
interpretation.

`ndsolve` is also sensitive to session bindings. Binding the
dependent variable refuses the call, while binding a parameter
that appears in the right-hand side makes the call succeed:

```text
> y=1[exato] 1

> ndsolve(-y,y,x,0,1,1)recusado: entrada invalida para esta operacao <ndsolve_unknown_not_symbol>

> clear

> a=2[exato] 2

> ndsolve(a*y,y,x,0,1,1)[aproximado] list(list(0,(1.000000 ± 0.000001)),list(1/10,(1.221400 ± 0.000001)),list(1/5,(1.491818 ± 0.000001)),list(3/10,(1.822106 ± 0.000001)),list(2/5,(2.225521 ± 0.000001)),list(1/2,(2.718251 ± 0.000001)),list(3/5,(3.320072 ± 0.000001)),list(7/10,(4.055136 ± 0.000001)),list(4/5,(4.952943 ± 0.000001)),list(9/10,(6.049525 ± 0.000001)),list(1,(7.388889 ± 0.000001)))
```

After `a=2` the right-hand side is `2*y` and the trajectory is
the one for `y' = 2y`. Clear bindings before trusting an
`ndsolve` answer that involves bound names.

`ndsolve` is deterministic: repeated calls in one session return
byte-identical lists. There is no seed, no tolerance knob, no
`digits` argument. If the grid is too coarse for your purposes, the
command as captured gives you no way to refine it — the interval
itself is the only control, and shortening it only shortens the
trajectory.

## 16.3 `roots_system`: polynomial roots, exact when possible

### 16.3.1 One polynomial, one variable

`roots_system` takes a list of polynomials and a list of variables:

```text
roots_system([p1, p2, ...], [x, y, ...])
```

For a single polynomial in one variable, the answer is a flat list of
roots, ascending, with no status tag:

```text
> roots_system([x^2-1],[x])[exato] list(-1,1)

> roots_system([x^2-4],[x])[exato] list(-2,2)

> roots_system([x^2-9],[x])[exato] list(-3,3)

> roots_system([x-5],[x])[exato] list(5)

> roots_system([2*x-4],[x])[exato] list(2)

> roots_system([x^2-2*x+1],[x])[exato] list(1)

> roots_system([x^3-8],[x])[exato] list(2)

> roots_system([x^3-1],[x])[exato] list(1)

> roots_system([x^2+1],[x])[exato] list(I,-I)

> roots_system([x^4-1],[x])[exato] list(-1,1,-I,I)
```

Several things deserve a pause. A double root is returned once:
`x^2-2*x+1` gives `list(1)`, not `list(1,1)`. A cubic with one real
root and two complex roots returns only the real root:

```text
> roots_system([x^3-1],[x])[exato] list(1)
```

whereas `x^4-1` happens to return all four roots, complex
included. That is not a general complex-root rule. Only
complex roots with integer imaginary parts are returned,
in the `0±kI` / `1±I` forms shown below; irrational
imaginary roots are refused, and quartics such as
`x^4-2` return their real roots only:

```text
> roots_system([x^2+2],[x])recusado: entrada invalida para esta operacao <goal-not-reached>

> roots_system([x^4+1],[x])recusado: entrada invalida para esta operacao <goal-not-reached>

> roots_system([x^4-2],[x])[exato] list(-2677856359996299/2251799813685248,2677856359996299/2251799813685248)

> roots_system([x^2+4],[x])[exato] list(0+2I,0-2I)

> roots_system([x^2-2*x+2],[x])[exato] list(1 + I,1 - I)
```

And the ordering is not always ascending in the complex
case — `list(I,-I)` for `x^2+1` and `list(-1,1,-I,I)`
for `x^4-1` show the engine's internal order, which the
reader should not try to reconstruct from first
principles. The contract is: *the roots it found, in the
order it found them*. Compare `solve` (Chapter 8), which
prints numbered results with a `<complete>` tag and a
claim of completeness. `roots_system` prints no such
claim. The declared variables are formal: a session
binding such as `x=5` does not change the roots, exactly
as with `solve`:

```text
> x=5[exato] 5

> roots_system([x^2-2],[x])[exato] list(-3184525836262887/2251799813685248,3184525836262887/2251799813685248)
```

### 16.3.2 Approximate roots: rationals with denominator $2^{51}$

When a root has no short exact form, `roots_system` returns a rational
approximation. The denominator is always $2^{51} = 2251799813685248$:

```text
> roots_system([x^2-2],[x])[exato] list(-3184525836262887/2251799813685248,3184525836262887/2251799813685248)

> roots_system([x^3-2],[x])[exato] list(2837089985411397/2251799813685248)

> roots_system([x^3+x^2-1],[x])[exato] list(1699833388209457/2251799813685248)
```

The fraction for $\sqrt{2}$ is $1.4142135623730954$, against
$\sqrt{2} = 1.4142135623730951\ldots$ — agreement to about fifteen
decimal places, as one expects from a double-precision computation
expressed exactly. But the marker is still `[exato]`, and there is no
`erro_acotado` and no `condicoes:` block. As with `ndsolve`, the
marker certifies the *representation* (an exact rational), not the
*mathematical claim* (that this rational is $\sqrt{2}$). It is not.
The engine has chosen to print a double's rational image rather
than print `1.414214 ± 0.000001` and label the answer
`[aproximado]`. The reader must
supply the distinction from context: integer and unit roots are exact;
denominator-$2^{51}$ fractions are approximations in disguise.

Systems work componentwise, returning a list of tuples, one per
combination of roots:

```text
> roots_system([x^2-1,y^2-1],[x,y])[exato] list(list(-1,-1),list(-1,1),list(1,-1),list(1,1))

> roots_system([x-1,y-2],[x,y])[exato] list(list(1,2))

> roots_system([x^2-2,y^2-3],[x,y])[exato] list(list(-3184525836262887/2251799813685248,-3900231685776981/2251799813685248),list(-3184525836262887/2251799813685248,3900231685776981/2251799813685248),list(3184525836262887/2251799813685248,-3900231685776981/2251799813685248),list(3184525836262887/2251799813685248,3900231685776981/2251799813685248))
```

A single equation in two variables is accepted and treated as a
one-variable problem:

```text
> roots_system([x^2-1],[x,y])[exato] list(-1,1)
```

### 16.3.3 Refusals of `roots_system`

```text
> roots_system([x^2-1])recusado: entrada invalida para esta operacao <roots_system_arity>

> roots_system(x^2-1,[x])recusado: entrada invalida para esta operacao <roots_system_polynomials_required>

> roots_system([x^2-1],[x],extra)recusado: entrada invalida para esta operacao <roots_system_arity>

> roots_system([x^2-1],[z])recusado: entrada invalida para esta operacao <not-converged>

> roots_system([x^2-1,x-1],[x])recusado: entrada invalida para esta operacao <not-converged>

> roots_system([sin(x)],[x])recusado: entrada invalida para esta operacao <not-converged>
```

Empty lists are caught earlier, at the parser:

```text
> roots_system([],[x])erro[sintaxe] coluna 15: empty list not allowed

> roots_system([x^2-1],[])erro[sintaxe] coluna 23: empty list not allowed
```

The `not-converged` tag covers three different sins: a variable list
that does not match the polynomial (`[z]` for a polynomial in `x`), an
over-determined system (`[x^2-1,x-1]`), and a non-polynomial
(`sin(x)`). The engine refuses all three identically. Two further
cases are distinct:

```text
> roots_system([2],[x])recusado: entrada invalida para esta operacao <goal-not-reached>

> roots_system([0],[x])recusado: entrada invalida para esta operacao <not-converged>

> roots_system([x^2-1],[y,x])recusado: entrada invalida para esta operacao <not-converged>

> roots_system([x^2-1],[x,y,z])[exato] list(-1,1)
```

A non-zero constant polynomial is `<goal-not-reached>`, while `0`
itself is `<not-converged>`. Variable *order* matters — `[y,x]`
refuses a polynomial in `x` — while extra trailing variables are
ignored, so `[x,y,z]` returns the same roots as `[x]`.

The practical reading: `roots_system` is a polynomial-root finder
with an iterative fallback, and `not-converged` means “the fallback
did not produce a verifiable answer”. It does not mean “there are
no roots” — `sin(x)` has infinitely many, and the REPL will not
enumerate them, guess at them, or print an empty list. Absence again.

`roots_system` is not sensitive to session bindings in this probe:
after `x=5`, the `x^2-2` call returns the same two real
denominator-$2^{51}$ approximations as before `clear` (see the
transcript), as in §16.3.1 above:

```text
> x=5[exato] 5

> roots_system([x^2-2],[x])[exato] list(-3184525836262887/2251799813685248,3184525836262887/2251799813685248)

> clear

> roots_system([x^2-2],[x])[exato] list(-3184525836262887/2251799813685248,3184525836262887/2251799813685248)
```

The binding does not change the roots here; `clear` is still
harmless, but it is not what restores the answer — the answer
was never changed.

## 16.4 `find_maximum`: the value of a maximum, and nothing else

### 16.4.1 Quadratics and friends

`find_maximum(f, x)` takes an expression and a variable, and returns
the maximum value — a number, never a pair `(x*, f(x*))`:

```text
> find_maximum(-x^2+4,x)[exato] 4

> find_maximum(-2*x^2+8*x,x)[exato] 8

> find_maximum(-x^2+4*x-3,x)[exato] 1

> find_maximum(-(x-1)^2,x)[exato] 0

> find_maximum(3-x^2,x)[exato] 3

> find_maximum(-x^2+2*x,x)[exato] 1

> find_maximum(-x^2,x)[exato] 0

> find_maximum(5,x)[exato] 5
```

The constant function case is instructive: `find_maximum(5,x)` returns
`5`, not a refusal, because the maximum of a constant is that constant.
The trigonometric family is recognised too — and the recognised
family is wider than quadratics, `cos`/`sin`, `1/(x^2+1)` and
`-x^4+2x^2`:

```text
> find_maximum(cos(x),x)[exato] 1

> find_maximum(-cos(x),x)[exato] 1

> find_maximum(sin(x),x)[exato] 999999999999999/1000000000000000

> find_maximum(1/(x^2+1),x)[exato] 1

> find_maximum(-x^4+2*x^2,x)[exato] 1

> find_maximum(sin(x)^2,x)[exato] 499999999999999/500000000000000

> find_maximum(2*sin(x),x)[exato] 999999999999999/500000000000000

> find_maximum(exp(-x^2),x)[exato] 1

> find_maximum(sin(x)+cos(x),x)[exato] 707106781186547/500000000000000
```

Note the near-integer fractions: `find_maximum(sin(x),x)` gives
`999999999999999/1000000000000000` (one part in $10^{15}$ below `1`),
`find_maximum(-cos(2*x),x)` gives `249999999999999/250000000000000`,
and `find_maximum(-x^4+4*x^2,x)` gives
`799999999999999/200000000000000` — all under `[exato]`, with no
`±` or `[aproximado]` to warn the reader. They are not all exact in
the mathematical sense: `find_maximum(-x^6+2*x^2,x)` gives
`217732421580727/200000000000000` $\approx 1.0886621$, against the true
maximum $\frac{4}{3}\sqrt{2/3} \approx 1.08866$ (agreement to the
printed digits, but still a rational image, not the radical):

```text
> find_maximum(-cos(2*x),x)[exato] 249999999999999/250000000000000

> find_maximum(-x^4+4*x^2,x)[exato] 799999999999999/200000000000000

> find_maximum(-x^6+2*x^2,x)[exato] 217732421580727/200000000000000
```

Several `find_maximum` routes therefore return rational
approximations with denominator $10^{15}$ (or a multiple) under
`[exato]`, with no `±` to warn the reader. The marker, not the
denominator, is the claim — and for these routes the marker
overclaims.

### 16.4.2 Refusals: unbounded is not a number

```text
> find_maximum(x^2,x)recusado: entrada invalida para esta operacao <resource-limit>

> find_maximum(x,x)recusado: entrada invalida para esta operacao <resource-limit>

> find_maximum(-x,x)recusado: entrada invalida para esta operacao <resource-limit>

> find_maximum(x^3,x)recusado: entrada invalida para esta operacao <resource-limit>

> find_maximum(-x^2+4*z,x)recusado: entrada invalida para esta operacao <not-supported>

> find_maximum(-y^2+4,x)recusado: entrada invalida para esta operacao <not-supported>

> find_maximum(-x^2+4)recusado: entrada invalida para esta operacao <find_maximum_arity>

> find_maximum(-x^2+4,y)recusado: entrada invalida para esta operacao <not-supported>

> find_maximum(-x^2+4,2)recusado: entrada invalida para esta operacao <variable_expected_got_value>

> find_maximum(-x^2+4,x,0,1)recusado: entrada invalida para esta operacao <find_maximum_arity>

> x=1[exato] 1

> find_maximum(-x^2+4,x)recusado: entrada invalida para esta operacao <variable_expected_got_value>

> clear

> find_maximum(-x^2+4,x)[exato] 4
```

The final block shows that binding the declared variable
produces the same `<variable_expected_got_value>` refusal as the
literal `2` in the variable position: after `x=1`, the variable
position holds a value, not a symbol. `clear` restores the answer.

The distinction between `<resource-limit>` and `<not-supported>` is
the distinction between *unbounded* and *unrecognised* — for the
cases in the transcript above. `x^2`, `x`, `-x` and `x^3` are
perfectly good functions of `x` with no global maximum; the engine
refuses them as if it had run out of budget, which is a misleading
name for “the supremum is $+\infty$”. The same refusal covers
functions that grow toward a pole or a horizontal asymptote, and
functions whose supremum is not attained:

```text
> find_maximum(tan(x),x)recusado: entrada invalida para esta operacao <resource-limit>

> find_maximum(1/x,x)recusado: entrada invalida para esta operacao <resource-limit>

> find_maximum(-exp(x),x)recusado: entrada invalida para esta operacao <resource-limit>
```

`tan(x)` and `1/x` have no global maximum, and `-exp(x)` has
supremum `0` which is not attained, so none of these three has a
maximum at all. A finite
`find_maximum` answer is therefore not proof that a maximum
exists. An expression in another variable, or in a free parameter
`z`, is not a function of the declared variable at all, and is
refused as `<not-supported>`. There is no interval form:
`find_maximum(-x^2+4,x,0,1)` is an arity error, not a maximum
over $[0,1]$. The command knows no domain except the whole real
line, and no local maxima except the global one it can recognise.

## 16.5 `numv`: numerical evaluation with a receipt

### 16.5.1 Syntax and the `[aproximado]` marker

`numv(expr)` evaluates `expr` numerically. `numv(expr, digits)` asks
for a number of digits; `numeric` is an exact alias for `numv`. The
Wolfram-style `N(...)` is pointedly not a surface of the house:

```text
> numeric(pi,20)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=20;fonte:explicita;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> N(pi)erro[nome-desconhecido] coluna 1: use_numv_for_numeric: 'N(...)'/'N[...]' nao eh superficie da casa: use numv(expr[,digitos]) (ex.: numv(pi,50)); a forma canonica e numv (repl_evolution_spec sec.5-alt-1)
```

A successful real `numv` prints `[aproximado]`, a six-digit decimal
with an explicit `± 0.000001` tolerance (e.g. `3.141593 ± 0.000001`),
and — for most inputs — a `condicoes:` block. Complex results keep
the `~` form (`~8.824978+~0.000000I`); in canonical/debug rendering
real results also use `~` (§16.6). The block is the receipt. For the machine-
approximation routes its fields are the same four, in the same
order — except for the `trajetoria_exata_qi` route (§16.5.3),
whose block has only the `metodo:` line, no `precisao` or
`erro_acotado` line, and no status tag:

```text
> numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16
```

- `metodo:` — the evaluation route the engine took: `machin_leibniz`
  for `pi`, `series_fatorial` for `e`, `produto_valores_parciais` for
  products and quotients, `soma_cotas` for sums, `folha_exata` for a
  single exact leaf, `fn_digitizada` for a digitised function of a
  computed argument, `potencia_inteira_iterada` for integer powers,
  `trajetoria_exata_qi` for exact Gaussian-integer arithmetic, and
  others listed in §16.5.3.
- `precisao:solicitada=<n>` — the digits requested (default `16`).
  The suffix `fonte:explicita` appears when the digits came from the
  second argument; `fonte:session` when they came from `:precision`
  (§16.5.2). `efetiva=<n>` — the digits the machine actually used.
  It is capped at `15` for the `machin_leibniz` route —
  `numv(pi,50)` still reports `efetiva=15` — but
  `fn_digitizada` reports `efetiva=min(solicitada,15)` in the
  probes of §16.5.2 — `sin(pi)` and `cos(pi/2)` both report
  `efetiva=15` at the default request.
- `arredondamento:ieee754-round-nearest` — the rounding mode, always
  this in the captures.
- `erro_acotado:max=<bound>` — a bound on the error, in scientific
  notation. `0.0e+00` for routes that are exact in the machine's own
  arithmetic; a small positive number otherwise.

The status tag `<machine-approximation>` normally appears
together with the conditions block — but not always: the
`trajetoria_exata_qi` exception above has a `condicoes:` block
with a single `metodo:` line and no `<machine-approximation>`:

```text
> numv(I)[exato] I
condicoes:
metodo:trajetoria_exata_qi
```

When neither a tag nor a block appears, the answer is a bare
`[aproximado]` value with its `± 0.000001` tolerance, as for
`numv(sin(1))` (§16.5.4).

### 16.5.2 Requested versus effective precision

The second argument of `numv` is a *request*, not a promise:

```text
> numv(pi,10)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=10;fonte:explicita;efetiva=10
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> numv(pi,15)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=15;fonte:explicita;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> numv(pi,16)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=16;fonte:explicita;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> numv(pi,50)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=50;fonte:explicita;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16
```

For `machin_leibniz` the rule is `efetiva = min(solicitada, 15)`.
In the `fn_digitizada` probes below the same cap applies:
`numv(sin(pi/4))` reports `efetiva=15` for a request of `20` and
`efetiva=10` for a request of `10`, and the exact-zero results
`numv(sin(pi))` and `numv(cos(pi/2))` report `efetiva=15` at the
default request — no `14` cap and no `efetiva=0` in these
captures:

```text
> numv(sin(pi))[aproximado] <machine-approximation> 0.000000 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> numv(cos(pi/2))[aproximado] <machine-approximation> 0.000000 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.1e-15

> numv(sin(pi/4),20)[aproximado] <machine-approximation> 0.707107 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=20;fonte:explicita;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=7.1e-16

> numv(log(pi))[aproximado] <machine-approximation> 1.144730 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.9e-16
```

So `efetiva` is a property of the route *and* the argument,
not just of `solicitada`. And, crucially, the printed decimal
does not grow: `3.141593 ± 0.000001` has six
digits after the point at every requested precision. Asking for `50`
digits buys you a receipt that says you asked for fifty; the answer
itself is a six-digit decimal. The house has a machine precision and
it is not pretending otherwise.

The session default is set with `:precision N` or `precision N`
(the two forms are equivalent). It applies only to `numv` calls
without an explicit digit argument:

```text
> :precision 30precision: solicitada=30 (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)

> numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=30;fonte:session;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> numv(pi,50)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=50;fonte:explicita;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> :precision offprecision: off (volta a precisao de trabalho da maquina)

> numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16
```

An explicit digit argument always wins over the session setting, and
the receipt says so with `fonte:explicita`. `:precision` does not
change the printing of ordinary exact results: with `:precision 30`
in force, `eval(1/3)` still prints `1/3` (as in every `:format`
mode). It is a `numv`-only setting. Invalid values are syntax errors
that leave the previous setting in place:

```text
> :precision 0erro[sintaxe] coluna 11: precision expects integer 1..1000000 or 'off'

> :precision -1erro[sintaxe] coluna 11: precision expects integer 1..1000000 or 'off'

> :precision abcerro[sintaxe] coluna 11: precision expects integer 1..1000000 or 'off'

> :precisionerro[sintaxe] coluna 10: precision expects integer 1..1000000 or 'off'
```

### 16.5.3 The methods inventory

The `metodo:` field is the engine's confession of its route. Observed
values, each with a captured example:

| `metodo:` | Example | Receipt |
|---|---|---|
| `machin_leibniz` | `numv(pi)` | `erro_acotado:max=1.2e-16` |
| `series_fatorial` | `numv(e)` | `erro_acotado:max=1.4e-16` |
| `produto_valores_parciais` | `numv(1/3)`, `numv(2*pi)` | `erro_acotado:max=0.0e+00` / `1.6e-15` |
| `soma_cotas` | `numv(3+2)`, `numv(a+pi)` after `a = 2` | `erro_acotado:max=0.0e+00` / `1.3e-15` |
| `folha_exata` | `numv(10)`, `numv(-1)` | `erro_acotado:max=0.0e+00` |
| `fn_digitizada` | `numv(exp(pi))`, `numv(sin(pi/4))` | `erro_acotado:max=8.0e-15`, `7.1e-16`; `efetiva=14` for `sin(pi/4)` |
| `potencia_inteira_iterada` | `numv(2^10)`, `numv(pi^2)`, `numv(e^2)` | `erro_acotado:max=0.0e+00` / `5.2e-15` / `4.1e-15` |
| `potencia_expoente_complexo_principal` | `numv(2^pi)` | `erro_acotado:max=2.9e-15`, value `~8.824978+~0.000000I` |
| `produto_complexo` | `numv(I*I)` | `erro_acotado:max=2.2e-16` |
| `soma_complexa` | `numv(sin(1)+I)`, `numv(pi+I)` | `erro_acotado:max=1.9e-16`, `1.2e-16` |
| `trajetoria_exata_qi` | `numv(I)`, `numv((1+I)^2)` | no `precisao`/`erro_acotado` lines at all |

The last row is special, and it is the chapter's best illustration of
the `[exato]`/`[aproximado]` distinction. Pure Gaussian-integer
arithmetic takes an *exact* trajectory, so the answer stays `[exato]`
and the receipt has only the `metodo:` line:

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

> numv(1/(1+I))[exato] 1/2 - 1/2 * I
condicoes:
metodo:trajetoria_exata_qi

> numv(I^3)[exato] -I
condicoes:
metodo:trajetoria_exata_qi
```

But one power too far and the trajectory leaves the exact road:
`numv(I^2)` is a machine approximation with a `~` and an error bound,
while `numv(I^3)` is exact again. And `numv(I*I)` goes the machine
route, printing `~0.000000I` for a part that is exactly zero:

```text
> numv(I*I)[aproximado] <machine-approximation> ~-1.000000+~0.000000I
condicoes:
metodo:produto_complexo
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.2e-16
```

The `~0.000000I` is honest: it says the imaginary part was computed
numerically and happened to come out zero. The exact trajectory would
have printed `-1`. `numv` is not one algorithm; it is a dispatcher,
and the receipt is how it tells you which one ran.

Session bindings participate normally. After `a = 2`, `numv(a)` and
`numv(a*pi)` evaluate through the binding, and even `numv(a,10)`
reports `efetiva=10`:

```text
> a = 2[exato] 2

> numv(a+pi)[aproximado] <machine-approximation> 5.141593 ± 0.000001
condicoes:
metodo:soma_cotas
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.3e-15
```

### 16.5.4 Bare function values: no receipt

Some `numv` calls print no `condicoes:` block and no status tag at
all. The split is not “single function application versus
composite”: compositions of literal-only functions stay bare,
too, while `floor`/`abs`/`sign` and functions of constants
take the `fn_digitizada` receipt:

```text
> numv(sin(1))[aproximado] 0.841471 ± 0.000001

> numv(cos(1))[aproximado] 0.540302 ± 0.000001

> numv(exp(1))[aproximado] 2.718282 ± 0.000001

> numv(exp(2))[aproximado] 7.389056 ± 0.000001

> numv(log(2))[aproximado] 0.693147 ± 0.000001

> numv(sqrt(2))[aproximado] 1.414214 ± 0.000001

> numv(sqrt(3))[aproximado] 1.732051 ± 0.000001

> numv(gamma(5))[aproximado] 24.000000 ± 0.000001

> numv(sin(1)*cos(1))[aproximado] 0.454649 ± 0.000001
```

The same call with explicit digits behaves identically:
`numv(sin(1),30)` still prints the bare `0.841471 ± 0.000001`. Compositions
of literal-only functions are bare as well:

```text
> numv(sin(1)+cos(1))[aproximado] 1.381773 ± 0.000001

> numv(2*sin(1))[aproximado] 1.682942 ± 0.000001

> numv(gamma(5)+1)[aproximado] 25.000000 ± 0.000001
```

By contrast, `floor`, `abs` and `sign` on literals, and a
function of a constant such as `sin(pi/2)`, take the receipt
with `metodo:fn_digitizada`:

```text
> numv(floor(1.5))[aproximado] <machine-approximation> 1.000000 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.2e-16

> numv(abs(-1))[aproximado] <machine-approximation> 1.000000 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.2e-16

> numv(sin(pi/2))[aproximado] <machine-approximation> 1.000000 ± 0.000001
condicoes:
metodo:fn_digitizada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.3e-15
```

So the observed split is: literal-only compositions stay
bare, while `floor`/`abs`/`sign` and function-of-constant
arguments take the receipt — as do the computed-argument
cases of §16.5.3, such as `sin(pi/4)` and `exp(pi)`. The
reader should not infer that bare answers are more or less
accurate than receipted ones; the six-digit rendering is the
same, and no error bound is offered either way.

`numv` composes with itself and with expressions. A `numv` inside an
expression produces a plain `±`-toleranced decimal in the
surrounding expression (e.g. `1+numv(pi)` is `4.141593 ± 1.8e-15`):

```text
> 1+numv(pi)[aproximado] 4.141593 ± 1.8e-15

> 0+numv(2^(1/2))[aproximado] 1.414214 ± 8.5e-16

> eval(numv(pi))[aproximado] 3.141593 ± 0.000001

> numv(numv(pi))[aproximado] 3.141593 ± 0.000001
```

`1+numv(pi)` prints as `4.141593 ± 1.8e-15` under `[aproximado]` —
the printed value carries a tolerance, not a `~` node or a
constructor form, and `eval(numv(pi))` / `numv(numv(pi))` return
`3.141593 ± 0.000001`.

### 16.5.5 Refusals of `numv`

```text
> numv(pi,0)recusado: entrada invalida para esta operacao <numv_digits_invalid>

> numv(pi,-3)recusado: entrada invalida para esta operacao <numv_digits_invalid>

> numv(pi,2.5)recusado: entrada invalida para esta operacao <numv_digits_invalid>

> numv(pi,abc)recusado: entrada invalida para esta operacao <numv_digits_invalid>

> numv(pi,1000001)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=1000001;fonte:explicita;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> numv(x+y)recusado: operacao nao suportada pelo motor <symbol_not_bound>

> numv(sin(x))recusado: operacao nao suportada pelo motor <symbol_not_bound>

> numv(unknownfn(1))erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products
```

Bad digits include non-integer and non-numeric values, not
only `0` and negative integers. Unlike `:precision`, `numv`
has no `1000000` cap: `numv(pi,1000001)` is accepted and
reports `solicitada=1000001;efetiva=15`.

Three failure classes, again: bad digits are an *input* error
(`<numv_digits_invalid>`); an unbound symbol is an *engine* refusal
(`<symbol_not_bound>`, *operacao nao suportada pelo motor*); an
unknown function name is caught before evaluation, at column 6 —
the position of `unknownfn` inside `numv(...)` — with no
`did you mean` suggestion, because `unknownfn` is too far from every
catalogue name. `numv` never substitutes a value for an unbound
symbol, and never evaluates `sin(x)` by guessing what `x` might be.
§16.10 returns to this.

## 16.6 Output rendering: `:format`, `:width`, `:height`

### 16.6.1 Six names, two renderings

`:format` accepts six names:

```text
> :format boguserro[sintaxe] coluna 8: format expects 'linear', '2d', 'pretty', 'canonical', 'standard' (alias de linear) or 'debug' (alias de canonical)
```

A successful `:format` prints nothing beyond the prompt. In fresh
sessions, the six names collapse into two visibly different
renderings. The *canonical* family (`canonical`, `debug`) prints exact
fractions and function-style tree form:

```text
> :format canonical
> eval(1/3)[exato] 1/3

> eval(x^2+2*x+1)[exato] add(add(pow(x,2),mul(2,x)),1)

> eval(sqrt(2))[exato] pow(2,1/2)

> eval(1/2+1/3)[exato] 5/6

> diff(x^3,x)[exato] mul(3,pow(x,2))
```

The other family (`linear`, `2d`, `pretty`, `standard`) prints the
infix form; fractions stay fractions (`1/3` stays `1/3`, `5/6`
stays `5/6`):

```text
> :format linear

> eval(1/3)[exato] 1/3

> eval(x^2+2*x+1)[exato] x^2 + 2 * x + 1

> eval(sqrt(2))[exato] 2^(1/2)

> eval(1/2+1/3)[exato] 5/6

> diff(x^3,x)[exato] 3 * x^2
```

The difference is not only cosmetic, but it is in compound
expressions, not in fractions: `eval(1/3)` prints `1/3` in both
families, as do `eval(3/2)`, `eval(1/2+1/3)` (`5/6`), polynomials,
radicals, determinants, `intg(1/x,x)` with its `condicoes:` block,
and every `ndsolve` list probed. The families differ on forms such
as `x^2+2*x+1` (`add(add(pow(x,2),mul(2,x)),1)` in canonical/debug,
`x^2 + 2 * x + 1` in the other family) and on `numv` rendering
(`~3.141593` in canonical/debug, `3.141593 ± 0.000001` otherwise).
On all of the fraction probes, `linear`, `2d`, `pretty` and
`standard` were byte-identical to each other, and `canonical` and
`debug` were byte-identical to each other. The honest report is
therefore: *the piped REPL distinguishes two renderings, not six*.
Whether `2d` draws fractions as stacked bars in a terminal with
graphics support is a question the piped captures cannot answer, and
this chapter does not claim otherwise. What the captures do show is
that, in the mode that can be scripted, `2d` and `pretty` change
nothing visible.

### 16.6.2 The canonical stickiness

There is one more behaviour, visible only across two `:format`
commands in one session. Once canonical mode is on, `linear`, `2d`,
`standard` and `debug` do **not** turn it off; only `pretty` does:

```text
> :format canonical

> eval(1/3)[exato] 1/3

> :format linear

> eval(1/3)[exato] 1/3

> :format debug

> eval(1/3)[exato] 1/3

> :format pretty

> eval(1/3)[exato] 1/3
```

Confirmed transitions, each in its own fresh session:

| Sequence | `eval(x^2+2*x+1)` prints |
|---|---|
| `:format linear`, then `:format pretty` | `x^2 + 2 * x + 1` |
| `:format pretty`, then `:format canonical` | `add(add(pow(x,2),mul(2,x)),1)` |
| `:format canonical`, then `:format 2d` | `add(add(pow(x,2),mul(2,x)),1)` |
| `:format canonical`, then `:format pretty` | `x^2 + 2 * x + 1` |
| `:format debug`, then `:format linear` | `add(add(pow(x,2),mul(2,x)),1)` |
| `:format debug`, then `:format pretty` | `x^2 + 2 * x + 1` |
| `:format canonical`, then `:format pretty`, then `:format linear` | `x^2 + 2 * x + 1` |

So `pretty` is the reset, and `canonical`/`debug` are the only
commands that enter tree form. The help text's claim that
`standard` is an alias of `linear` is true from a fresh session and
false as a *transition* out of canonical mode. The same is true of
`:clear`: it resets bindings and history but leaves both `:format`
and `:precision` in force:

```text
> :format canonical
> :precision 30precision: solicitada=30 (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)
> numv(pi)[aproximado] <machine-approximation> ~3.141593
condicoes:
metodo:machin_leibniz
  precisao:solicitada=30;fonte:session;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> :clear
> numv(pi)[aproximado] <machine-approximation> ~3.141593
condicoes:
metodo:machin_leibniz
  precisao:solicitada=30;fonte:session;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> eval(1/3)[exato] 1/3
```

### 16.6.3 `:width` and `:height`

`:width` and `:height` accept an integer in a range — $1$–$160$ for
width, $1$–$32$ for height — and print no acknowledgement:

```text
> :width 40

> :height 10

> eval(x^2+2*x+1)[exato] x^2 + 2 * x + 1

> :width 161erro[sintaxe] coluna 7: width expects integer 1..max

> :width 0erro[sintaxe] coluna 7: width expects integer 1..max

> :height 33erro[sintaxe] coluna 8: height expects integer 1..max

> :height 0erro[sintaxe] coluna 8: height expects integer 1..max

> :width abcerro[sintaxe] coluna 7: width expects integer 1..max
```

In the piped sessions captured here, setting `:width 20` versus
`:width 80` changed nothing: `eval(expand((x+1)^3*(x+2)^2))` printed
the identical single line in both. Width and height are accepted,
validated, and stored; their effect, if any, is on a terminal
presentation that piping does not exercise. The reader scripting the
REPL should treat them as inert settings with strict validation,
exactly as `:precision` is a live setting with strict validation.

## 16.7 Status tags and `condicoes:` blocks

### 16.7.1 What a status tag claims

A status tag in angle brackets sits between the marker and the
value. It is the engine's signed statement about *which route it
took* and *what it claims to have achieved*. The tags that matter
for this chapter, with captured examples:

| Tag | Command | Example |
|---|---|---|
| `<closed>` | `intg` | `intg(exp(x),x)[exato] <closed> exp(x) + C` |
| `<exists>` | `lim` | `lim(sin(x)/x,x,0)[exato] <exists> 1` |
| `<complete>` | `solve` | `solve(x^2-5*x+6==0,x)[exato] <complete> resultados:` |
| `<determined>` | `fix` | `fix(cos(x)*C1+sin(x)*C2,0,1,0)[exato] <determined> cos(x)` |
| `<machine-approximation>` | `numv` | `numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001` |
| `<decidido>` | `eq` | `eq(sin(x)^2+cos(x)^2,1)[exato] <decidido> verdadeiro` |
| `<separable>`, `<constcoef>`, `<linear>`, … | `dsolve` | `dsolve(D(y,x)==y^2,y)[exato] <separable> -y^(-1)==x + C1` |

```text
> intg(x^2,x)[exato] <closed> 1/3 * x^3 + C

> lim(sin(x)/x,x,0)[exato] <exists> 1

> lim(1/x,x,0,-1)[exato] <exists> -infinity

> solve(x^2-5*x+6==0,x)[exato] <complete> resultados:
1) x=2
2) x=3

> fix(cos(x)*C1+sin(x)*C2,0,1,0)[exato] <determined> cos(x)
```

`<closed>` means the integral was found in closed form. `<exists>`
means the limit was decided — including the decision that the limit
is an infinity, which is still a decision. `<complete>` means the
solver claims its list is complete, including the complete list
`sem solucoes (conjunto vazio provado)` when there are no solutions.
`<determined>` means `fix` pinned every arbitrary constant. The
absence of a tag is equally informative: `ndsolve`, `roots_system`
and `find_maximum` never print one, which is the tag-level
statement that they do not claim completeness, existence or
closedness — they print samples, roots, and values.

### 16.7.2 `condicoes:` blocks that are not about precision

Not every `condicoes:` block is a `numv` receipt. Several exact
commands append conditions under which their answer holds. The
block begins with `condicoes:` and continues on indented lines:

```text
> dsolve(D(y,x)==y^2,y)[exato] <separable> -y^(-1)==x + C1
condicoes:
nonzero(y)
  solucoes_singulares:0

> dsolve(D(y,x,2)+(1/x)*D(y,x)+(1-1/x^2)*y==0,y)[exato] <special-ode> BesselY(1,x) * C2 + BesselJ(1,x) * C1
condicoes:
greater(x,0)

> intg(1/x,x)[exato] <closed> log(abs(x)) + C
condicoes:
nonzero(x)

> intg(1/(1+x^3),x)[exato] <closed> 1/3 * log(abs(1 + x)) - 1/6 * log(1 - x + x^2) + 3^(-1/2) * arctan(2 * 3^(-1/2) * (-1/2 + x)) + C
condicoes:
x != -1

> solve(sin(x)==1/2,x)[exato] <complete> resultados:
1) x=1/6 * pi + 2 * pi * k
2) x=5/6 * pi + 2 * pi * k
condicoes:
integer(k)
```

The conditions are part of the answer, not commentary. The separable
solution is valid only for $y \ne 0$; the Bessel family only for
$x > 0$; $\int dx/x$ only for $x \ne 0$; the trigonometric solution
family only with $k$ an integer. When no condition is needed, no
block appears:

```text
> intg(x^2,x)[exato] <closed> 1/3 * x^3 + C

> intg(1/(x^2+1),x)[exato] <closed> arctan(x) + C

> dsolve(D(y,x)+x*y==0,y)[exato] <linear> exp(-1/2 * x^2) * C1
```

Silence means “unconditional”, not “conditions omitted”. This is the
third appearance of the chapter's central discipline: the REPL
prints a condition when it has one, and prints nothing when it
does not. It never prints a condition it has not verified, and it
never hides a condition it has.

The `numv` receipt (§16.5.1) is the same device with different
fields: `metodo`, `precisao`, `arredondamento`, `erro_acotado`.
Both kinds of block live under the same `condicoes:` heading, and
both are printed only when there is something to say.

## 16.8 The refusal taxonomy

### 16.8.1 Two `recusado:` sentences, one engine

Every refusal of an understood operation begins with `recusado:`
and uses one of two sentences:

- `recusado: entrada invalida para esta operacao <tag>` — the
  input was the wrong shape for this operation: wrong arity, wrong
  type, out-of-range digits, a value where a symbol was expected.
- `recusado: operacao nao suportada pelo motor <tag>` — the input
  was well-shaped, but the engine has no route for it: an unbound
  symbol, a derivative of `abs`, an integral with no verified
  primitive.

```text
> numv(pi,0)recusado: entrada invalida para esta operacao <numv_digits_invalid>

> diff(abs(x),x)recusado: operacao nao suportada pelo motor <differentiate_absent>

> intg(sin(x^2),x)recusado: operacao nao suportada pelo motor <no_verified_primitive>

> numv(x+y)recusado: operacao nao suportada pelo motor <symbol_not_bound>

> find_maximum(x^2,x)recusado: entrada invalida para esta operacao <resource-limit>
```

The tag in angle brackets is the machine-readable reason; the
sentence is the human-readable class. Neither is a suggestion to
retry with different arguments — the REPL does not hint, it names.
The full inventory for this chapter's commands is in §16.2.4,
§16.3.3, §16.4.2 and §16.5.5; the general shape of the taxonomy is
that *shape* errors are `entrada invalida` and *capability* errors
are `operacao nao suportada pelo motor`, with a few capability
failures (`<resource-limit>`, `<not-converged>`, `<step-too-small>`)
misfiled under the first sentence. The reader should learn the tags,
not the prose: the prose is stable, the tags are the vocabulary.

### 16.8.2 `unknown function name` and the `did you mean` suggestion

A name outside the confirmed catalogue is not a refusal at all; it
is caught at parse time as `erro[nome-desconhecido]`, with a column
number and, sometimes, a suggestion:

```text
> asin(x)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'sin'?

> digamma(1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'gamma'?

> fib(5)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'fix'?

> foo(1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products
```

The suggestion appears only when the unknown name is close to a
catalogue name — `asin` to `sin`, `digamma` to `gamma`, `fib` to
`fix`. `foo` gets no suggestion, and neither does `unknownfn`.
The suggestion is a hint for the typist, not a correction: the
REPL does not evaluate `asin(x)` as `sin(x)`, and does not retry.

`cot(x)` is not an unknown name at all: it is a working
definitional alias, unfolded as `cos(x) * sin(x)^(-1)`:

```text
> cot(x)[exato] cos(x) * sin(x)^(-1)

> map(cot,[1,2])recusado: entrada invalida para esta operacao <map_head_not_in_catalog>

> apply(cot,[x])[exato] cot(x)
```

`cot` is in the expression catalogue but not in the `map` head
catalogue (Chapter 15 §15.3.1). Inside a larger expression the column moves to the
offending name, and the suggestion, when present, is printed in
parentheses:

```text
> numv(unknownfn(1))erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> diff(asin(x),x)erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products (sin)
```

Two more parse-level refusals complete the picture. Session
commands have their own syntax errors (`:format bogus`, `:width
161`, `:precision 0` above), and an unclosed parenthesis puts the
REPL into continuation mode (`...` prompts) until the input is
closed or abandoned with a delimiter error. All of these are
`erro[...]` lines, not `recusado:` lines: no operation was ever
invoked, so there was nothing to refuse.

### 16.8.3 A note on `q`

A bare `q` line is not a refusal and not a quit in the piped
sessions; it echoes as a symbol:

```text
> q[exato] q
```

Quitting is `:quit` or `quit`. The `q` echo is a reminder that the
REPL evaluates every line it is given, including single letters,
unless the line is a recognised session command.

## 16.9 Universal expression forms: operations as composable expressions

### 16.9.1 `diff` and `intg` are values, not statements

An operation in this REPL is not a command that “happens”; it is a
function returning an expression, and that expression can be fed
into any other operation. `diff`, `intg` and `D` compose in every
order that is mathematically meaningful:

```text
> diff(x^3,x)[exato] 3 * x^2

> eval(diff(x^3,x))[exato] 3 * x^2

> diff(diff(x^3,x),x)[exato] 6 * x

> intg(diff(x^3,x),x)[exato] <closed> x^3 + C

> diff(intg(x^2,x),x)[exato] x^2

> simplify(diff(sin(x),x)*cos(x))[exato] cos(x)^2

> solve(diff(x^2,x)==2,x)[exato] <complete> x=1

> eval(intg(x^2,x,0,3))[exato] 9
```

The fundamental theorem of calculus is visible as a composition
round-trip: `diff(intg(x^2,x),x)` returns `x^2`, and
`intg(diff(x^3,x),x)` returns `x^3 + C`. `D` is the same operation
in its derivative-operator spelling:

```text
> D(x^3,x)[exato] 3 * x^2

> eval(D(x^3,x))[exato] 3 * x^2
```

Results can be bound and reused:

```text
> x = diff(y^2,y)[exato] 2 * y

> x[exato] 2 * y
```

and collected:

```text
> list(diff(x^2,x),intg(x,x))[exato] list(2 * x,1/2 * x^2 + C)
```

### 16.9.2 Where composition stops

Composition is not magic, and its limits are refusals, not silent
wrong answers:

```text
> map(diff,[x^2,x^3])recusado: entrada invalida para esta operacao <map_head_not_in_catalog>

> diff(abs(x),x)recusado: operacao nao suportada pelo motor <differentiate_absent>

> diff(x,x)recusado: operacao nao suportada pelo motor <function_status_undeclared>

> diff(x,2)recusado: entrada invalida para esta operacao <variable_expected_got_value>
```

`map` accepts catalogued unary heads and expression-operation
heads (§15.3.1), but not `diff` — which needs a variable as well
as a function, so it cannot be mapped over a list of expressions. `diff(abs(x),x)` is refused because the engine has
no verified derivative rule for `abs` (the derivative of `abs` is
piecewise, and the engine declines to guess at the kink). A bare
symbol `x` has no derivative status, so `diff(x,x)` is refused
rather than treated as a constant. And `diff(x,2)` expects a
symbol in the variable position and gets a number.

The lesson generalises. Universality in this REPL means that
*expressions* compose freely, not that *operations* are total. Each
operation still checks its arguments and its capabilities, and each
failure is a named refusal. The same discipline governs `numv`:
`numv` is itself an expression (it can appear inside a larger
expression such as `1+numv(pi)`), and `eval(numv(pi))` and
`numv(numv(pi))` work, because `numv` returns a value that the
surrounding expression can use. But `numv` inside an expression does
not make the surrounding expression exact; the `[aproximado]` marker
and the `±` tolerance propagate outward.

## 16.10 Absence over guess

### 16.10.1 The principle

Every chapter of this book has met the principle in local form.
This chapter is where it becomes the subject. The principle, as
the captures show it, is:

> **The REPL never fabricates a value. When it does not have a
> verified answer, it refuses, names the refusal, and prints
> nothing in place of the answer.**

The evidence is everywhere in this chapter:

- `intg(sin(x^2),x)` — Fresnel integrals exist, but the engine has
  no verified primitive for them. Refusal, not a special function
  invented on the spot:

  ```text
  > intg(sin(x^2),x)recusado: operacao nao suportada pelo motor <no_verified_primitive>
  ```

- `intg(x^x,x)` — likewise refused, `<no_verified_primitive>`.
- `numv(x+y)` and `numv(sin(x))` — unbound symbols are not given
  values, not even `0` or `1`, by default. Refusal:
  `<symbol_not_bound>`.
- `find_maximum(x^2,x)` — no global maximum exists. The engine
  refuses with `<resource-limit>` rather than reporting a large
  number, a local value, or `infinity` as if it were a maximum.
- `ndsolve(-y,y,x,0,1,pi)` — the initial value `pi` is not a
  number in this command's sense. Refusal: `<not-converged>`. The
  engine does not silently replace `pi` by `3.141593`.
- `roots_system([sin(x)],[x])` — infinitely many roots, none
  enumerated, none guessed. Refusal: `<not-converged>`.
- `eq(sin(x),x)` — undecided, and printed back unchanged:

  ```text
  > eq(sin(x),x)[exato] sin(x)==x
  ```

  No `<decidido>` tag, no `verdadeiro`, no `falso`. The relation is
  returned as-is, which is the only honest answer the engine has.
- `diff(abs(x),x)` — no verified derivative at the kink. Refusal:
  `<differentiate_absent>`, not `0`, not `sign(x)`.

### 16.10.2 What absence looks like, in summary

Absence has four faces in this REPL, and learning to tell them
apart is the skill this chapter teaches:

1. **The refusal** (`recusado: ... <tag>`): the operation declined
   the input. The tag says whether the input was malformed
   (`<ndsolve_arity>`, `<numv_digits_invalid>`) or beyond the
   engine's routes (`<no_verified_primitive>`,
   `<differentiate_absent>`, `<symbol_not_bound>`).
2. **The unknown name** (`erro[nome-desconhecido]`): the input was
   never parsed into an operation. A `did you mean` suggestion, when
   present, is a hint about the catalogue, not a repair.
3. **The undecided relation**: `eq` prints `l==r` back, with no
   verdict, when it cannot decide. This is a *result*, labelled
   `[exato]`, but it is a result that says “not decided”.
4. **The empty set, proved**: `solve` prints
   `sem solucoes (conjunto vazio provado)` with a `<complete>` tag.
   This is not absence — it is a positive proof of absence, and the
   tag distinguishes it from a mere failure to find solutions.

The first three faces are “the REPL does not have it”. The fourth
is “the REPL has proved there is nothing to have”. Conflating them
— reporting `not-converged` as “no roots”, or `sin(x)==x` as
“false” — is exactly the fabrication this chapter's subject exists
to prevent.

### 16.10.3 A closing caution on `[exato]`

Return, finally, to the marker of §16.1. The chapter's two most
misleading lines are a `[aproximado]` `ndsolve` list and an `[exato]`
`roots_system` fraction:

```text
> ndsolve(-y,y,x,0,1,1)[aproximado] list(list(0,(1.000000 ± 0.000001)),list(1/10,(0.904838 ± 0.000001)),list(1/5,(0.818731 ± 0.000001)),list(3/10,(0.740818 ± 0.000001)),list(2/5,(0.670320 ± 0.000001)),list(1/2,(0.606531 ± 0.000001)),list(3/5,(0.548812 ± 0.000001)),list(7/10,(0.496586 ± 0.000001)),list(4/5,(0.449329 ± 0.000001)),list(9/10,(0.406570 ± 0.000001)),list(1,(0.367880 ± 0.000001)))

> roots_system([x^2-2],[x])[exato] list(-3184525836262887/2251799813685248,3184525836262887/2251799813685248)
```

The first is a numerical trajectory whose samples carry only the
fixed `± 0.000001` tolerance (the last sample, `0.367880`, is about
$6\times10^{-7}$ above $e^{-1}$). The second is a double's rational
image of $\sqrt{2}$, off in the sixteenth decimal place. Neither
carries a method name or a completeness claim; the `roots_system`
line carries no error bound at all. The marker guarantees only
that the printed object is built from exact rational arithmetic.
Everything else — accuracy, completeness, method — must be read
from the tags and the conditions blocks, or supplied by the
reader's own judgement. `numv`, which labels itself `[aproximado]`
and prints a receipt, is the honest model for numerical work in
this REPL: it marks its real approximations with an explicit
`± 0.000001` (and complex ones with `~`), it names its method, it
separates what was requested from what was achieved, and it bounds
its error when it can. The numerical commands without receipts ask
the reader to do the same work themselves, and this chapter has
tried to show where the work is.

## 16.11 Summary

- `ndsolve` takes an equation list and a range:
  `ndsolve([derivative(y,[1]) == f, y(a) == y0], y, [x, a, b])`
  (second order adds `derivative(y,[1]) == v0`; systems list the
  unknowns). The range is always ascending; the initial point
  anchors the walk, forward or backward. Values are printed as
  parenthesised `(value ± 0.000001)` pairs under `[aproximado]`
  (only the grid point `x` stays exact). The
  legacy flat form `ndsolve(f, y, x, a, b, y0)` still walks
  backward when `a > b`, in `1/10` steps. There is no method
  label, no error bound, and no tolerance knob.
- `roots_system([polynomials], [variables])` returns exact integer
  and unit roots when available, and denominator-$2^{51}$ rational
  approximations otherwise, also under `[exato]` and with no error
  bound. A double root is returned once; non-polynomials and
  mismatched variable lists are refused.
- `find_maximum(f, x)` returns only the maximum *value*. The
  recognised family is wider than quadratics, `cos`/`sin`,
  `1/(x^2+1)` and `-x^4+2x^2` (including `exp(-x^2)`,
  `sin(x)^2`, `sin(x)+cos(x)`); some routes return rational
  approximations with denominator $10^{15}$ under `[exato]`, and
  unbounded functions (`tan(x)`, `1/x`, `-exp(x)`) are refused with
  `<resource-limit>`, as are `x^2`, `x` and `x^3`. Functions of other
  variables are refused as
  `<not-supported>`.
- `numv(expr)` and `numv(expr, digits)` print `[aproximado]`,
  six-digit decimals with an explicit `± 0.000001` tolerance for
  real results (complex results keep `~`), and — for composed
  evaluations — a `condicoes:` receipt naming `metodo`,
  `precisao:solicitada` (with `fonte:explicita` or
  `fonte:session`) and `efetiva` (capped at `15` in the probes,
  including `fn_digitizada` exact-zero results such as `sin(pi)`),
  `arredondamento:ieee754-round-nearest`, and
  `erro_acotado:max`. `numeric` is an alias; `N(...)` is not a
  surface of the house. Pure Gaussian-integer arithmetic stays
  `[exato]` under `metodo:trajetoria_exata_qi`.
- `:format` accepts `linear`, `2d`, `pretty`, `canonical`,
  `standard` and `debug`, but in piped sessions only two
  renderings are visible, and canonical mode is sticky until
  `pretty`. `:width` (1–160) and `:height` (1–32) are validated
  and otherwise inert in piped sessions. `:precision N | off`
  governs only `numv` without explicit digits, and survives
  `:clear`, as does `:format`.
- Status tags (`<closed>`, `<exists>`, `<complete>`,
  `<determined>`, `<machine-approximation>`, `<decidido>`) are
  signed claims about route and completeness. `condicoes:` blocks
  state the conditions an exact answer depends on, and `numv`'s
  receipt reuses the same device for precision.
- Refusals come in two sentences — `entrada invalida para esta
  operacao` for malformed input, `operacao nao suportada pelo
  motor` for missing routes — plus parse-time
  `unknown function name` errors with an occasional `did you
  mean` suggestion. The REPL's discipline is absence over guess:
  it refuses, names the refusal, and prints nothing in place of
  an answer it does not have.
