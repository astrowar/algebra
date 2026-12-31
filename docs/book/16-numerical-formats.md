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
  returning a list of sampled values on a fixed grid. Where `dsolve`
  (Chapter 9) returns `exp(-x) * C1`, `ndsolve` returns eleven fractions
  that approximate $e^{-x}$ at eleven points — and says nothing at all
  about how wrong they are (§16.2).
- `roots_system` finds the roots of one polynomial, or of a system of
  polynomials, returning exact integers and unit roots when it can, and
  rational approximations with denominator $2^{51}$ when it cannot
  (§16.3).
- `find_maximum` returns the **value** of a maximum — never the point
  where it occurs — for a small, recognisable family of functions, and
  refuses loudly for everything else (§16.4).

Around those three sits `numv`, the numerical evaluator (§16.5). `numv`
is the only command in the book whose ordinary successful answer is
labelled `[aproximado]` instead of `[exato]`, and it is the only one that
routinely prints a *conditions block* — a small receipt naming the method
used, the precision requested and the precision actually achieved, the
rounding mode, and a bound on the error.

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
sm-ui 0.1 (rev 2d356634) | nucleo C99 puro | catalogo confirmado: 137 funcs, 3 consts | digite ':help'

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
> eval(1/3)[exato] 0.33

> numv(1/3)[aproximado] <machine-approximation> ~0.333333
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
decimal approximation, marked with a leading `~` on each approximated
number. The tilde is the whole contract: `~3.141593` is *not* `pi`, and
the REPL never drops the tilde to make an approximation look exact.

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
prints `[exato]` above a list of fractions that are *approximations* of
$e^{-x}$, and `roots_system` prints `[exato]` above a fraction that
approximates $\sqrt{2}$ to sixteen digits. What `[exato]` guarantees is
weaker and purely internal: the printed object is built from exact
rational arithmetic, with no `~` anywhere. The reader who wants an
error bound must look for one — and, for `ndsolve` and `roots_system`,
there is none to find (§16.2.4, §16.3.4). `numv` is the exception that
proves the rule: it is the command that *does* print an error bound,
and it is the command that labels itself `[aproximado]`.

## 16.2 `ndsolve`: sampled solutions of ordinary differential equations

### 16.2.1 The scalar form

`ndsolve` takes a right-hand side, the dependent variable, the
independent variable, the interval, and the initial value:

```text
ndsolve(f, y, x, a, b, y0)
```

The first argument is an expression in the dependent and independent
variables — the derivative $y'$ written as a formula, exactly as in the
right-hand side of a first-order equation. The answer is a list of
pairs `(x, y)`, one per grid point, from `a` to `b` inclusive:

```text
> ndsolve(1,y,x,0,1,0)[exato] list(list(0,0),list(1/10,1/10),list(1/5,1/5),list(3/10,3/10),list(2/5,2/5),list(1/2,1/2),list(3/5,3/5),list(7/10,7/10),list(4/5,4/5),list(9/10,9/10),list(1,1))

> ndsolve(0,y,x,0,1,3)[exato] list(list(0,3),list(1/10,3),list(1/5,3),list(3/10,3),list(2/5,3),list(3/10,3),list(2/5,3),list(3/5,3),list(7/10,3),list(4/5,3),list(9/10,3),list(1,3))
```

The second line is the constant trajectory, every value `3`:

The grid is always **ten subintervals**: eleven points, spaced
$(b-a)/10$ apart, endpoints included. The interval length does not
change the number of points — it changes the step. Over $[0, 0.5]$ the
same command gives six points:

```text
> ndsolve(-y,y,x,0,0.5,1)[exato] list(list(0,1),list(1/10,72387/80000),list(1/5,5239877769/6400000000),list(3/10,370409211000589/500000000000000),list(2/5,670320288917491/1000000000000000),list(1/2,30326546721169/50000000000000))
```

and over $[0,2]$ it gives twenty-one points, the first eleven of which
are exactly the values over $[0,1]$:

```text
> ndsolve(-y,y,x,0,2,1)[exato] list(list(0,1),list(1/10,72387/80000),list(1/5,5239877769/6400000000),list(3/10,370409211000589/500000000000000),list(2/5,670320288917491/1000000000000000),list(1/2,30326546721169/50000000000000),list(3/5,109762386875263/200000000000000),list(7/10,496585618671229/1000000000000000),list(4/5,112332322433607/250000000000000),list(9/10,101642497800019/250000000000000),list(1,183939887206249/500000000000000),list(11/10,332871415379969/1000000000000000),list(6/5,301194539313873/1000000000000000),list(13/10,17033257122901/62500000000000),list(7/5,246597276671087/1000000000000000),list(3/2,1785043706639/8000000000000),list(8/5,100948405306623/500000000000000),list(17/10,182683805373263/1000000000000000),list(9/5,16529915774443/100000000000000),list(19/10,5982755065823/40000000000000),list(2,135335528421791/1000000000000000))
```

The name of the independent variable is immaterial: `ndsolve(-y,y,t,0,1,1)`
returns the identical list as with `x`. What matters is the formula
and the initial value. Doubling the initial value doubles every value,
exactly as the linear theory promises:

```text
> ndsolve(-y,y,x,0,1,2)[exato] list(list(0,2),list(1/10,72387/40000),list(1/5,5239877769/3200000000),list(3/10,296327368800471/200000000000000),list(2/5,1340640577834981/1000000000000000),list(1/2,30326546721169/25000000000000),list(3/5,109762386875263/1000000000000),list(7/10,1654360527683583/1000000000000000),list(4/5,346883244277993/200000000000000),list(9/10,813139982400151/1000000000000),list(1,735759548824997/1000000000000000))
```

Nonlinear right-hand sides work the same way. For $y' = -y^2$, $y(0)=1$,
the sampled values decay like $1/(1+x)$:

```text
> ndsolve(-y^2,y,x,0,1,1)[exato] list(list(0,1),list(1/10,45454559316611/50000000000000),list(1/5,13020839513173/15625000000000),list(3/10,384615602876643/500000000000000),list(2/5,714286153892761/1000000000000000),list(1/2,666667091065863/1000000000000000),list(3/5,312500200474587/500000000000000),list(7/10,588235668580839/1000000000000000),list(4/5,277777951591607/500000000000000),list(9/10,263158055632129/500000000000000),list(1,500000297580231/1000000000000000))
```

At $x=1$ the exact value is $1/2$; the printed fraction is
$0.500000297580231$, an error of about $3\times10^{-7}$ — visible, and
unannounced. Right-hand sides in the independent variable alone work
too; $y' = 2x$, $y(0)=0$ is integrated exactly, because its samples are
$x^2$:

```text
> ndsolve(2*x,y,x,0,1,0)[exato] list(list(0,0),list(1/10,1/100),list(1/5,1/25),list(3/10,9/100),list(2/5,4/25),list(1/2,1/4),list(3/5,9/25),list(7/10,49/100),list(4/5,16/25),list(9/10,81/100),list(1,1))
```

and $y' = \sin x$, $y(0)=0$ gives the sampled values of $1-\cos x$:

```text
> ndsolve(sin(x),y,x,0,1,0)[exato] list(list(0,0),list(1/10,1248958723873/250000000000000),list(1/5,19933422851097/1000000000000000),list(3/10,5582939053209/125000000000000),list(2/5,78939008738869/1000000000000000),list(1/2,61208721180749/500000000000000),list(3/5,174664391156863/1000000000000000),list(7/10,29394727610393/125000000000000),list(4/5,303293301186987/1000000000000000),list(9/10,37839004487179/500000000000000),list(1,229848855049169/500000000000000))
```

A reversed interval is not an error. `ndsolve(-y,y,x,1,0,1)` walks
backwards with the same step magnitude, giving two points — the
starting point and the one step behind it:

```text
> ndsolve(-y,y,x,1,0,1)[exato] list(list(1,1),list(0,72387/80000))
```

A degenerate interval gives the single initial point:

```text
> ndsolve(-y,y,x,0,0,1)[exato] list(list(0,1))
```

### 16.2.2 `ndsolve` versus `dsolve`

The contrast with Chapter 9 is the point of the command. `dsolve` asks
for a *family*; `ndsolve` asks for *one trajectory, sampled*:

```text
> dsolve(D(y,x)==-y,y)[exato] <constcoef> exp(-x) * C1

> ndsolve(-y,y,x,0,1,1)[exato] list(list(0,1),list(1/10,72387/80000),list(1/5,5239877769/6400000000),list(3/10,370409211000589/500000000000000),list(2/5,670320288917491/1000000000000000),list(1/2,30326546721169/50000000000000),list(3/5,109762386875263/200000000000000),list(7/10,496585618671229/1000000000000000),list(4/5,112332322433607/250000000000000),list(9/10,101642497800019/250000000000000),list(1,183939887206249/500000000000000))
```

`dsolve` prints the exact solution `exp(-x) * C1`; with $C_1 = 1$ the
value at $x=1$ is $e^{-1} = 0.3678794411\ldots$ The `ndsolve` value at
$x=1$ is $183939887206249/500000000000000 = 0.3678797744\ldots$ — off
by about $3.3\times10^{-7}$, with no warning attached. Use `dsolve`
when a closed form exists and you want it; use `ndsolve` when you want
a table. The two answers are not interchangeable, and the REPL does
not pretend they are: one carries a status tag (`<constcoef>`), the
other carries none at all.

This is the first of several places in this chapter where the absence
of information is itself the information. `ndsolve` prints no
`condicoes:` block, no `metodo:`, no `erro_acotado:`. A reader who
assumes “`[exato]` means exact” will be wrong by $3\times10^{-7}$ at
the last grid point of the simplest possible example. The honest
reading is: *exact rational arithmetic, approximate mathematics*.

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
> ndsolve([z,-y],[y,z],x,0,1,[1,0])[exato] list(list(0,1,0),list(1/10,995004166666667/1000000000000000,-99833333333333/1000000000000000),list(1/5,980066597239583/1000000000000000,-99334582638889/500000000000000),list(3/10,119417067857997/125000000000000,-295519962530663/1000000000000000),list(2/5,921061097792607/1000000000000000,-9735450639511/25000000000000),list(1/2,877582730504437/1000000000000000,-23971257881197/50000000000000),list(3/5,825335861877169/1000000000000000,-56464203870267/100000000000000),list(7/10,764842524603391/1000000000000000,-128843442279011/200000000000000),list(4/5,696707147219953/1000000000000000,-717355588282699/1000000000000000),list(9/10,77701314358343/125000000000000,-783326396187029/1000000000000000),list(1,135075741779221/250000000000000,-420735238900137/500000000000000))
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

```text
> ndsolve(y,x,0,1,1)recusado: entrada invalida para esta operacao <ndsolve_arity>

> ndsolve(-2*y,2,x,0,1,1)recusado: entrada invalida para esta operacao <ndsolve_unknown_not_symbol>

> ndsolve(-z,y,x,0,1,1)recusado: entrada invalida para esta operacao <step-too-small>

> ndsolve(-y,y,x,0,1,pi)recusado: entrada invalida para esta operacao <not-converged>
```

Two lessons follow. First, the engine does not silently treat `pi` as
a number, or `a` as a parameter to be left symbolic, or `z` as a
second state variable: each is a refusal with a tag, and the tag is
the only explanation you get. Second, the tag `<step-too-small>` is a
poor name for “the right-hand side is not a function of the declared
variables alone”. The REPL reuses numeric-failure tags for input
failures; §16.8 discusses this reuse. What matters in practice is
that the call is refused rather than integrated with a guessed
interpretation.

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

whereas `x^4-1` returns all four roots, complex included. And the
ordering is not always ascending in the complex case — `list(I,-I)`
for `x^2+1` and `list(-1,1,-I,I)` for `x^4-1` show the engine's
internal order, which the reader should not try to reconstruct from
first principles. The contract is: *the roots it found, in the order
it found them*. Compare `solve` (Chapter 8), which prints numbered
results with a `<complete>` tag and a claim of completeness.
`roots_system` prints no such claim.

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
The engine has chosen to print a double's rational image rather than
print `~1.414214` and label the answer `[aproximado]`. The reader must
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
(`sin(x)`). The engine refuses all three identically. The practical
reading: `roots_system` is a polynomial-root finder with an iterative
fallback, and `not-converged` means “the fallback did not produce a
verifiable answer”. It does not mean “there are no roots” — `sin(x)`
has infinitely many, and the REPL will not enumerate them, guess at
them, or print an empty list. Absence again.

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
The trigonometric family is recognised too:

```text
> find_maximum(cos(x),x)[exato] 1

> find_maximum(-cos(x),x)[exato] 1

> find_maximum(sin(x),x)[exato] 1.00

> find_maximum(1/(x^2+1),x)[exato] 1

> find_maximum(-x^4+2*x^2,x)[exato] 1
```

Note `1.00` for `sin(x)`: the only decimal-looking answer in this
section, printed without a tilde and without `[aproximado]`. It is a
rendering quirk of that particular route, not a statement that the
maximum is approximately $1.00$ — it is exactly $1$, and the command
labels the line `[exato]`. The reader who records “$1.00$” as a
decimal answer has been misled by typography; the marker, not the
decimal point, is the claim.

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
```

The distinction between `<resource-limit>` and `<not-supported>` is the
distinction between *unbounded* and *unrecognised*. `x^2`, `x`, `-x`
and `x^3` are perfectly good functions of `x` with no global maximum;
the engine refuses them as if it had run out of budget, which is a
misleading name for “the supremum is $+\infty$”. An expression in
another variable, or in a free parameter `z`, is not a function of the
declared variable at all, and is refused as `<not-supported>`. There
is no interval form: `find_maximum(-x^2+4,x,0,1)` is an arity error,
not a maximum over $[0,1]$. The command knows no domain except the
whole real line, and no local maxima except the global one it can
recognise.

## 16.5 `numv`: numerical evaluation with a receipt

### 16.5.1 Syntax and the `[aproximado]` marker

`numv(expr)` evaluates `expr` numerically. `numv(expr, digits)` asks
for a number of digits; `numeric` is an exact alias for `numv`. The
Wolfram-style `N(...)` is pointedly not a surface of the house:

```text
> numeric(pi,20)[aproximado] <machine-approximation> ~3.141593
condicoes:
metodo:machin_leibniz
  precisao:solicitada=20;fonte:explicita;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> N(pi)erro[nome-desconhecido] coluna 1: use_numv_for_numeric: 'N(...)'/'N[...]' nao eh superficie da casa: use numv(expr[,digitos]) (ex.: numv(pi,50)); a forma canonica e numv (repl_evolution_spec sec.5-alt-1)
```

A successful `numv` prints `[aproximado]`, a tilde-prefixed decimal
with six digits after the point, and — for most inputs — a
`condicoes:` block. The block is the receipt. Its fields are always
the same four, in the same order:

```text
> numv(pi)[aproximado] <machine-approximation> ~3.141593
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
  It is capped at `15`, the machine's working precision, whatever
  was requested: `numv(pi,50)` still reports `efetiva=15`.
- `arredondamento:ieee754-round-nearest` — the rounding mode, always
  this in the captures.
- `erro_acotado:max=<bound>` — a bound on the error, in scientific
  notation. `0.0e+00` for routes that are exact in the machine's own
  arithmetic; a small positive number otherwise.

The status tag `<machine-approximation>` appears exactly when the
conditions block appears: the two are one thing, not two. When neither
appears, the answer is a bare `[aproximado] ~value`, as for
`numv(sin(1))` (§16.5.4).

### 16.5.2 Requested versus effective precision

The second argument of `numv` is a *request*, not a promise:

```text
> numv(pi,10)[aproximado] <machine-approximation> ~3.141593
condicoes:
metodo:machin_leibniz
  precisao:solicitada=10;fonte:explicita;efetiva=10
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> numv(pi,15)[aproximado] <machine-approximation> ~3.141593
condicoes:
metodo:machin_leibniz
  precisao:solicitada=15;fonte:explicita;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> numv(pi,16)[aproximado] <machine-approximation> ~3.141593
condicoes:
metodo:machin_leibniz
  precisao:solicitada=16;fonte:explicita;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> numv(pi,50)[aproximado] <machine-approximation> ~3.141593
condicoes:
metodo:machin_leibniz
  precisao:solicitada=50;fonte:explicita;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16
```

Effective precision is `min(solicitada, 15)` — except for
`fn_digitizada`, which reports `efetiva=14` for `numv(sin(pi/4))`.
And, crucially, the printed decimal does not grow: `~3.141593` has six
digits after the point at every requested precision. Asking for `50`
digits buys you a receipt that says you asked for fifty; the answer
itself is a six-digit decimal. The house has a machine precision and
it is not pretending otherwise.

The session default is set with `:precision N` or `precision N`
(the two forms are equivalent). It applies only to `numv` calls
without an explicit digit argument:

```text
> :precision 30precision: solicitada=30 (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)

> numv(pi)[aproximado] <machine-approximation> ~3.141593
condicoes:
metodo:machin_leibniz
  precisao:solicitada=30;fonte:session;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> numv(pi,50)[aproximado] <machine-approximation> ~3.141593
condicoes:
metodo:machin_leibniz
  precisao:solicitada=50;fonte:explicita;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> :precision offprecision: off (volta a precisao de trabalho da maquina)

> numv(pi)[aproximado] <machine-approximation> ~3.141593
condicoes:
metodo:machin_leibniz
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16
```

An explicit digit argument always wins over the session setting, and
the receipt says so with `fonte:explicita`. `:precision` does not
change the printing of ordinary exact results: with `:precision 30`
in force, `eval(1/3)` still prints `0.33` (or `1/3` in canonical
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

> numv(a+pi)[aproximado] <machine-approximation> ~5.141593
condicoes:
metodo:soma_cotas
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.3e-15
```

### 16.5.4 Bare function values: no receipt

Some `numv` calls print no `condicoes:` block and no status tag at
all. They are exactly the calls whose argument is a single function
application on a literal, or a single radical:

```text
> numv(sin(1))[aproximado] ~0.841471

> numv(cos(1))[aproximado] ~0.540302

> numv(exp(1))[aproximado] ~2.718282

> numv(exp(2))[aproximado] ~7.389056

> numv(log(2))[aproximado] ~0.693147

> numv(sqrt(2))[aproximado] ~1.414214

> numv(sqrt(3))[aproximado] ~1.732051

> numv(gamma(5))[aproximado] ~24.000000

> numv(sin(1)*cos(1))[aproximado] ~0.454649
```

The same call with explicit digits behaves identically:
`numv(sin(1),30)` still prints the bare `~0.841471`. The absence of a
receipt here is not an oversight to be corrected by asking for more
digits; it is a property of the route. The moment the argument
becomes composite in a way the dispatcher decomposes — `sin(pi/4)`,
where the argument is itself computed, or `exp(pi)` — the receipt
returns, with `metodo:fn_digitizada`. The rule of thumb: *bare
function of a literal, bare answer; anything the engine had to
compose, a receipt.* The reader should not infer that bare answers
are more or less accurate than receipted ones; the six-digit
rendering is the same, and no error bound is offered either way.

`numv` composes with itself and with expressions. A `numv` inside an
expression produces a `~` node inside the surrounding exact
expression:

```text
> 1+numv(pi)[aproximado] add(1,~3.141593)

> 0+numv(2^(1/2))[aproximado] add(0,~1.414214)

> eval(numv(pi))[aproximado] ~3.141593

> numv(numv(pi))[aproximado] ~3.141593
```

The `add(1,~3.141593)` form is the canonical, function-style
rendering leaking through: once a `~` value enters an expression, the
whole expression is printed in that style and labelled
`[aproximado]`. This is §16.9's universality in miniature, and a
warning: `1+numv(pi)` is not the number `4.141593`; it is the
expression `add(1,~3.141593)`, an approximation node embedded in
exact syntax.

### 16.5.5 Refusals of `numv`

```text
> numv(pi,0)recusado: entrada invalida para esta operacao <numv_digits_invalid>

> numv(pi,-3)recusado: entrada invalida para esta operacao <numv_digits_invalid>

> numv(x+y)recusado: operacao nao suportada pelo motor <symbol_not_bound>

> numv(sin(x))recusado: operacao nao suportada pelo motor <symbol_not_bound>

> numv(unknownfn(1))erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products
```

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

> eval(1/2+1/3)[exato] 5/3

> diff(x^3,x)[exato] mul(3,pow(x,2))
```

The other family (`linear`, `2d`, `pretty`, `standard`) prints the
infix form, with non-terminating decimals in place of fractions:

```text
> :format linear
> eval(1/3)[exato] 0.33

> eval(x^2+2*x+1)[exato] x^2 + 2 * x + 1

> eval(sqrt(2))[exato] 2^(1/2)

> eval(1/2+1/3)[exato] 1.67

> diff(x^3,x)[exato] 3 * x^2
```

The difference is not only cosmetic. In the linear family,
`eval(1/3)` prints `0.33` — a decimal rendering of the exact fraction
$1/3$, still labelled `[exato]` (the object is exact; only its
*display* is decimal). In canonical mode the same object prints `1/3`.
Terminating fractions print the same in both families (`eval(3/2)`
gives `3/2` in all six), as do polynomials, radicals, determinants,
`intg(1/x,x)` with its `condicoes:` block, and every `ndsolve` list
probed. On all of those probes, `linear`, `2d`, `pretty` and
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
> eval(1/3)[exato] 0.33
```

Confirmed transitions, each in its own fresh session:

| Sequence | `eval(1/3)` prints |
|---|---|
| `:format linear`, then `:format pretty` | `0.33` |
| `:format pretty`, then `:format canonical` | `1/3` |
| `:format canonical`, then `:format 2d` | `1/3` |
| `:format canonical`, then `:format pretty` | `0.33` |
| `:format debug`, then `:format linear` | `1/3` |
| `:format debug`, then `:format pretty` | `0.33` |
| `:format canonical`, then `:format pretty`, then `:format linear` | `0.33` |

So `pretty` is the reset, and `canonical`/`debug` are the only
commands that enter tree form. The help text's claim that
`standard` is an alias of `linear` is true from a fresh session and
false as a *transition* out of canonical mode. The same is true of
`:clear`: it resets bindings and history but leaves both `:format`
and `:precision` in force:

```text
> :format canonical
> :precision 30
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
| `<machine-approximation>` | `numv` | `numv(pi)[aproximado] <machine-approximation> ~3.141593` |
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

> cot(x)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'cos'?

> digamma(1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'gamma'?

> fib(5)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'fix'?

> foo(1)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products
```

The suggestion appears only when the unknown name is close to a
catalogue name — `asin` to `sin`, `cot` to `cos`, `digamma` to
`gamma`, `fib` to `fix`. `foo` gets no suggestion, and neither does
`unknownfn`. The suggestion is a hint for the typist, not a
correction: the REPL does not evaluate `asin(x)` as `sin(x)`, and
does not retry. Inside a larger expression the column moves to the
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

`map` accepts only catalogue heads that take one argument; `diff`
needs a variable and a function, so it cannot be mapped over a list
of expressions. `diff(abs(x),x)` is refused because the engine has
no verified derivative rule for `abs` (the derivative of `abs` is
piecewise, and the engine declines to guess at the kink). A bare
symbol `x` has no derivative status, so `diff(x,x)` is refused
rather than treated as a constant. And `diff(x,2)` expects a
symbol in the variable position and gets a number.

The lesson generalises. Universality in this REPL means that
*expressions* compose freely, not that *operations* are total. Each
operation still checks its arguments and its capabilities, and each
failure is a named refusal. The same discipline governs `numv`:
`numv` is itself an expression (it can appear inside `add(1,~...)`),
and `eval(numv(pi))` and `numv(numv(pi))` work, because `numv`
returns a value that the surrounding expression can use. But
`numv` inside an expression does not make the surrounding
expression exact; the `[aproximado]` marker and the `~` propagate
outward.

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
misleading lines are both labelled `[exato]`:

```text
> ndsolve(-y,y,x,0,1,1)[exato] list(list(0,1),...,list(1,183939887206249/500000000000000))

> roots_system([x^2-2],[x])[exato] list(-3184525836262887/2251799813685248,3184525836262887/2251799813685248)
```

The first is a numerical trajectory in rational clothing, off by
$3.3\times10^{-7}$ at the last point. The second is a double's
rational image of $\sqrt{2}$, off in the sixteenth decimal place.
Neither carries an error bound, a method name, or a completeness
claim. The marker guarantees only that the printed object is built
from exact rational arithmetic. Everything else — accuracy,
completeness, method — must be read from the tags and the
conditions blocks, or supplied by the reader's own judgement.
`numv`, which labels itself `[aproximado]` and prints a receipt,
is the honest model for numerical work in this REPL: it marks its
approximations with `~`, it names its method, it separates what
was requested from what was achieved, and it bounds its error
when it can. The numerical commands without receipts ask the
reader to do the same work themselves, and this chapter has tried
to show where the work is.

## 16.11 Summary

- `ndsolve(f, y, x, a, b, y0)` returns eleven sampled values on a
  fixed ten-subinterval grid, as exact rationals under an
  `[exato]` marker. Systems take lists of right-hand sides and
  initial values. There is no method label, no error bound, and no
  tolerance knob; refusals are `<ndsolve_arity>`,
  `<ndsolve_unknown_not_symbol>`, `<ndsolve_system_dim_mismatch>`,
  `<step-too-small>`, and `<not-converged>`.
- `roots_system([polynomials], [variables])` returns exact integer
  and unit roots when available, and denominator-$2^{51}$ rational
  approximations otherwise, also under `[exato]` and with no error
  bound. A double root is returned once; non-polynomials and
  mismatched variable lists are refused.
- `find_maximum(f, x)` returns only the maximum *value*. Quadratics,
  `cos`/`sin`, `1/(x^2+1)` and `-x^4+2x^2` are recognised; unbounded
  functions are refused as `<resource-limit>` and functions of
  other variables as `<not-supported>`.
- `numv(expr)` and `numv(expr, digits)` print `[aproximado]`,
  six-digit `~` decimals, and — for composed evaluations — a
  `condicoes:` receipt naming `metodo`, `precisao:solicitada`
  (with `fonte:explicita` or `fonte:session`) and `efetiva`
  (capped at `15`), `arredondamento:ieee754-round-nearest`, and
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
