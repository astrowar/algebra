# Chapter 13 — Complex Numbers

> *The symmath REPL (`smu_adapter`) — REPL syntax only. Every example in this
> chapter was captured by running the existing binary
> (`printf '...' | timeout 10 ./build/ui/smu_adapter`); nothing was built
> and no C++ API is used anywhere in this chapter.*

---

This chapter is about one symbol, `I`, and everything that follows from
treating it as the square root of `-1` inside an otherwise exact,
rational arithmetic. The vocabulary is:

| Family | Commands and forms |
|---|---|
| The unit | `I`, `I^2`, `I^3`, `I^4`, `sqrt(-1)` |
| Gaussian rationals | `1+I`, `3+4*I`, `1/2+1/3*I`, `(1+I)/(1-I)` |
| Conjugation | `conj(z)` |
| Modulus | `abs_c(z)` (narrow), `abs(z)` (general) |
| Roots | `solve(eq, x)`, `roots(poly, x)` |
| Numerical evaluation | `numv(expr)` and `numv(expr, digits)` |

The banner and the prompt are as in Chapter 1:

```text
sm-ui 0.1 (rev a358a6d8) | nucleo C99 puro | catalogo confirmado: 174 funcs, 3 consts | digite ':help'

> I[exato] I

>
```

A warning first, because it shapes the whole chapter. The `:help` text
is a multi-line family listing; its `constantes:` line reads as
follows, shown here in full:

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

That line is, for the purposes of this chapter, misleading. (Typing the
quoted line literally is not `:help`: it gives `erro[sintaxe] coluna 1:
unknown session command 'helpconstantes:' (try :help)`.) The
imaginary unit in this REPL is the capital letter `I`. The lowercase
letter `i` is *not* the imaginary unit: it is an ordinary, free symbol,
on the same footing as `x` or `y`, until you bind it yourself. Almost
every surprise in this chapter — a refusal here, a silent non-result
there — comes from confusing the two. Keep them apart from the first
line onward.

The program's own words — `recusado`, `entrada invalida para esta
operacao`, `condicoes`, `trajetoria_exata_qi`, `conjugate_out_of_scope` —
are Portuguese or the engine's own status tokens, and are quoted
verbatim below. English is used for the explanation; the outputs are
not translated, because a mistranslated refusal tag is a wrong refusal
tag.

## 13.1 The unit `I`, and the non-unit `i`

### 13.1.1 `I` is the imaginary unit

`I` stands alone, is its own square root of `-1`, and obeys the usual
four-cycle:

```text
> I[exato] I

> -I[exato] -I

> 2*I[exato] 0+2I

> I*I[exato] -1

> I^2[exato] -1

> I^3[exato] -I

> I^4[exato] 1

> I^5[exato] I

> I^10[exato] -1

> eval(I*I)[exato] -1

> simplify(I*I)[exato] -1

> I^2+I[exato] -1 + I

> I*I*I[exato] -I

> (I+I)^2[exato] -4
```

Negative powers follow the same cycle, with one spelling quirk:

```text
> I^-1[exato] I^(-1)

> I^-2[exato] -1

> I^-3[exato] I

> 1/I[exato] -I

> numv(I^-1)[exato] -I
condicoes:
metodo:trajetoria_exata_qi
```

`I^-2` and `I^-3` reduce (`-1` and `I`); `1/I` reduces to `-I`.
Bare `I^-1` stays unreduced as `I^(-1)`, but `numv` reduces it to
`-I` on the exact `trajetoria_exata_qi` route.

The same value can be reached by several routes, and the engine
reduces `I*I` to `-1` whether you write it bare, under `eval`, or under
`simplify`. The four-cycle `I, -1, -I, 1` repeats without exception in
the examples above: `I^5` is `I` again, `I^10` is `-1` again.

`eval` itself is a top-level-only command, not a composable
wrapper. Nesting it inside another call is refused or not
recognised, depending on the outer command:

```text
> eval(1+1)[exato] 2

> eval(eval(1+1))recusado: entrada invalida para esta operacao

> conj(eval(3+4*I))erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> simplify(eval(I*I))recusado: entrada invalida para esta operacao

> abs(eval(3+4*I))erro[nome-desconhecido] coluna 5: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> numv(eval(1+1))recusado: entrada invalida para esta operacao
```

Every `eval(...)` example elsewhere in this chapter therefore has
`eval` as the outermost call on its line. Do not move it inside
`conj`, `simplify`, `abs`, `numv`, or another `eval`.

`I` is a reserved name. You cannot bind over it:

```text
> I = 5erro[sintaxe] coluna 1: reserved name 'I': cannot bind over catalog names or commands

> I[exato] I

> I*I[exato] -1

> numv(I)[exato] I
condicoes:
metodo:trajetoria_exata_qi
```

The failed binding leaves `I` untouched: the next line still evaluates
`I*I` to `-1`, and `numv(I)` still returns `I` exactly.

### 13.1.2 `i` is a free symbol

Lowercase `i` behaves like any other unbound name:

```text
> i[exato] i

> -i[exato] -i

> i*i[exato] i * i

> i^2[exato] i^2

> 1+i[exato] 1 + i

> i+I[exato] i + I

> eval(i*i)[exato] i * i

> simplify(i*i)[exato] i * i

> 2*i[exato] 2 * i

> diff(x^2,i)[exato] 0
```

Nothing is reduced: `i*i` does not become `-1`, `i^2` does not become
`-1`, and `1+i+I` keeps all three terms side by side. A derivative
with respect to `i` is `0` for the same reason a derivative with
respect to any other symbol that does not occur in `x^2` is `0`.

The complex-number commands refuse `i` for exactly the reason they
refuse `x`:

```text
> numv(i)recusado: operacao nao suportada pelo motor <symbol_not_bound>

> conj(i)recusado: entrada invalida para esta operacao <conjugate_out_of_scope>

> abs_c(i)recusado: entrada invalida para esta operacao <complex_abs_out_of_scope>
```

And `i` can be used as a summation index, which is the role the
`:help` line probably had in mind:

```text
> n_sum(1/(i*i*i),i,1,10)[exato] <direct> 19164113947/16003008000
condicoes:
convergencia:verificada
```

### 13.1.3 Binding `i` changes what `i` means — for that session

Unlike `I`, lowercase `i` *can* be bound. Once bound, every command
sees the bound value, not a free symbol:

```text
> i = 5[exato] 5

> i[exato] 5

> i*i[exato] 25

> numv(i)[aproximado] <machine-approximation> 5.000000 ± 0.000001
condicoes:
metodo:folha_exata
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00

> conj(i)[exato] 5

> abs_c(i)[exato] 5

> diff(x^2,i)[exato] 0
```

After `i = 5`, `conj(i)` is `5` and `abs_c(i)` is `5` — not because
`i` has become the imaginary unit, but because it has become the
integer `5`. The same lesson applies to `x`: `conj` and `abs_c` do not
refuse a *name*; they refuse a name whose current value is not a
Gaussian literal (see §13.3.3 and §13.4.3).

## 13.2 Arithmetic in `Q(i)`: Gaussian rationals

The set of numbers that the engine handles exactly as complex
numbers is, in mathematical terms, the field

```text
Q(i) = { a + b*I : a, b rational }
```

— rational real part, rational imaginary part, with `I` the unit above.
The engine's printing of such a number is not fully uniform, and it
is worth learning to read the variants rather than "correcting" them.
The input forms `1+1I`, `2I`, `3+4I`, `1-1I` and `0+2I` are all
accepted, and the printed forms vary by command:

```text
> 1+1I[exato] 1 + I

> 2I[exato] 0+2I

> 3+4I[exato] 3+4I

> 1-1I[exato] 1 - I

> 0+2I[exato] 0+2I

> I*2[exato] 0+2I

> 1+I[exato] 1 + I

> 3+4*I[exato] 3+4I

> 2*I+3[exato] 3+2I

> 1/2*I[exato] 0+1/2I

> (1+I)/2[exato] 1/2+1/2I

> I/2[exato] 0+1/2I

> I/3[exato] 0+1/3I

> (2*I)/4[exato] 0+1/2I

> 1-I[exato] 1 - I

> -1+I[exato] -1 + I

> -1-I[exato] -1 - I

> 0-1I[exato] -I

> 1+0*I[exato] 1

> 2-3*I[exato] 2-3I

> I+2[exato] I + 2

> 3*I+4[exato] 4+3I

> -(1+I)[exato] -1-1I

> -(3+4*I)[exato] -3-4I

> --I[exato] I
```

Notice the pattern in the coefficient of `I`: when the real part is
present and the coefficient is not `1`, the engine often prints
`3+4I` with no spaces; when the number is written as a sum it prints
`1 + I`. The two spellings denote the same element of `Q(i)`. A bare
input line also does not always fully combine: `3+4*I+1+I` prints as
`add(4+4I,I)`, and `I+I` prints as `I + I`. Bare lines evaluate, but
they are not a promise of a canonical form. The commands that *are*
meant to normalise — `expand`, `simplify`, `complex_expand` — do
combine, and they do so differently from one another (§13.2.2).

### 13.2.1 Multiplication and division

Multiplication of Gaussian rationals is the school rule
`(a+bI)(c+dI) = (ac-bd) + (ad+bc)I`, and division is multiplication
by the conjugate, normalised by the modulus squared. The engine
performs both exactly:

```text
> (1+I)*(1-I)[exato] 2

> (1+I)*(1+I)[exato] 0+2I

> (1+I)*(2+I)[exato] 1+3I

> (3+4*I)*(3-4*I)[exato] 25

> (3+4*I)/5[exato] 3/5+4/5I

> (1+I)/(1-I)[exato] I

> (1+I)/(2+I)[exato] 3/5+1/5I

> 1/(1+I)[exato] 1/2-1/2I

> 2/(1+I)[exato] 1-1I

> 1/(3+4*I)[exato] 3/25-4/25I

> (3+4*I)*(1-I)/(1-I)[exato] 3+4I

> I-I[exato] 0

> 2*I-2*I[exato] 0
```

The pair `(1+I)/(1-I) = I` and `(1+I)/(2+I) = 3/5+1/5I` are the
textbook checks: multiply numerator and denominator by the conjugate
of the denominator and the imaginary parts separate. `(1+I)/(1-I)`
is worth remembering as the simplest example of a quotient of two
Gaussian integers that is itself a Gaussian integer — division in
`Q(i)` does not always leave `Q(i)`'s integer subring, but here it
does.

### 13.2.2 Powers, and which normaliser to use

```text
> (1+I)^2[exato] 0+2I

> expand((1+I)^2)[exato] 2 * I

> expand((3+4*I)^2)[exato] 24 * I - 7

> expand((1+2*I)^2)[exato] 4 * I - 3

> complex_expand((1+2*I)^2)[exato] -3+4I

> complex_expand((3+4*I)*(1-I))[exato] 7+1I

> simplify((1+I)^2)[exato] 0+2I

> factor((1+I)^2)[exato] 2 * I

> together((1+I)/(1-I))[exato] (I + 1) * (-I + 1)^(-1)

> (1+I)^2+ (1+I)^2[exato] 0+4I
```

Three different commands give three different but equal answers for
`(1+I)^2`: the bare line gives `0+2I`, `expand` gives `2 * I`, and
`simplify` gives `0+2I` again. `complex_expand` is the command that
speaks the compact `a+bI` spelling: `(1+2*I)^2` becomes `-3+4I`,
`(3+4*I)*(1-I)` becomes `7+1I`. `together` does *not* reduce
`(1+I)/(1-I)` to `I` — it merely re-brackets it as
`(I + 1) * (-I + 1)^(-1)`. Do not assume that every simplifier is
`Q(i)`-aware. If the answer you want is the reduced Gaussian
rational, use `expand` or `complex_expand`, or just read the bare
line's value.

Session bindings behave as one would hope, and are substituted before
the complex commands see them:

```text
> x = 1+I[exato] 1 + I

> x[exato] 1 + I

> conj(x)[exato] 1-1I

> numv(x)[exato] 1 + I
condicoes:
metodo:trajetoria_exata_qi

> z = 3+4*I[exato] 3+4I

> conj(z)[exato] 3-4I

> abs_c(z)[exato] 5

> w = z+1[exato] 4+4I

> conj(w)[exato] 4-4I
```

## 13.3 Conjugation: `conj`

The conjugate of `a + bI` is `a - bI`: same real part, negated
imaginary part. `conj` implements exactly this, on literal Gaussian
rationals — and on nothing else.

### 13.3.1 The working cases

```text
> conj(3+4*I)[exato] 3-4I

> conj(1+I)[exato] 1-1I

> conj(I)[exato] -I

> conj(-I)[exato] I

> conj(2)[exato] 2

> conj(0)[exato] 0

> conj(-2)[exato] -2

> conj(2*I)[exato] 0-2I

> conj(1/2+1/3*I)[exato] 1/2-1/3I

> conj(-1/2*I)[exato] 0+1/2I

> conj(0+2*I)[exato] 0-2I

> conj(2*I+3)[exato] 3-2I

> conj(-3-4*I)[exato] -3+4I

> conj(1-2*I)[exato] 1+2I

> conj(0-1*I)[exato] I

> conj(1+I*2)[exato] 1-2I

> conj(conj(3+4*I))[exato] 3+4I
```

Conjugation is an involution: `conj(conj(z))` is `z` again, as the
last line shows. Real rationals are fixed points (`conj(2)`, `conj(0)`,
`conj(-2)`), and the pure imaginary numbers change sign. Note that
`conj` accepts *rational* coefficients — `1/2+1/3*I` and `-1/2*I`
work — which will turn out to be more than `abs_c` accepts
(§13.4.1).

`conj` also works through arithmetic that stays inside `Q(i)`,
including quotients and powers:

```text
> conj((1+I)^2)[exato] 0-2I

> conj((3+4*I)*(1-I))[exato] 7-1I

> conj(1/(1+I))[exato] 1/2+1/2I

> conj((1+I)/2)[exato] 1/2-1/2I

> conj(2^3+4*I)[exato] 8-4I

> conj(I*I)[exato] -1

> conj(I^2)[exato] -1

> conj(2+I*I)[exato] 1

> conj(3+4*I+5*I)[exato] 3-9I

> conj(1+1I)[exato] 1-1I

> conj(2I)[exato] 0-2I

> conj(-7+24*I)[exato] -7-24I

> eval(conj(3+4*I))[exato] 3-4I

> simplify(conj(3+4*I))[exato] 3-4I

> expand(conj(1+I))[exato] -I + 1
```

The identity `z * conj(z) = |z|^2` is visible directly:

```text
> conj(1+I)*(1+I)[exato] 2

> conj(3+4*I)*(3+4*I)[exato] 25

> conj(3+4*I)+conj(3-4*I)[exato] 6

> conj(1+I)+conj(1-I)[exato] 2
```

### 13.3.2 What `conj` refuses, and why

```text
> conj(x)recusado: entrada invalida para esta operacao <conjugate_out_of_scope>

> conj(2+x)recusado: entrada invalida para esta operacao <conjugate_out_of_scope>

> conj(1+I*x)recusado: entrada invalida para esta operacao <conjugate_out_of_scope>

> conj(3+4*I*x)recusado: entrada invalida para esta operacao <conjugate_out_of_scope>

> conj(x+I)recusado: entrada invalida para esta operacao <conjugate_out_of_scope>

> conj(2*x)recusado: entrada invalida para esta operacao <conjugate_out_of_scope>

> conj(pi*x)recusado: entrada invalida para esta operacao <conjugate_out_of_scope>

> conj(pi)recusado: entrada invalida para esta operacao <conjugate_out_of_scope>

> conj(e)recusado: entrada invalida para esta operacao <conjugate_out_of_scope>

> conj(sqrt(2))recusado: entrada invalida para esta operacao <conjugate_out_of_scope>

> conj(pi+I)recusado: entrada invalida para esta operacao <conjugate_out_of_scope>

> conj(2+pi*I)recusado: entrada invalida para esta operacao <conjugate_out_of_scope>

> conj(sqrt(-1))recusado: entrada invalida para esta operacao <conjugate_out_of_scope>

> conj(sqrt(4)+I)recusado: entrada invalida para esta operacao <conjugate_out_of_scope>
```

The scope is not "numbers that happen to be real". `pi`, `e` and
`sqrt(2)` are all real, and `conj` refuses all of them. The scope is
*Gaussian rationals written (or reduced) as `a + b*I` with `a` and `b`
rational literals*. A free symbol anywhere in the expression — `x`,
in any position, with or without an `I` coefficient — puts it out of
scope. A transcendental constant (`pi`, `e`) anywhere, even as a
coefficient of `I` in `2+pi*I`, puts it out of scope. Arithmetic in
`I` reduces before `conj` sees it, so `conj(I*I)` is `-1` and
`conj((1+I)^2)` is `0-2I`; reducing `sqrt(-1)` first also works:

```text
> conj(I*I)[exato] -1

> conj((1+I)^2)[exato] 0-2I

> conj(simplify(sqrt(-1)))[exato] -I
```

What `conj` does *not* do is evaluate a `sqrt` call itself. Even
`sqrt(-1)` and `sqrt(4)+I`, whose *values* are in `Q(i)`, are refused
when written as unevaluated calls, and `expand` does not rescue the
first case because `expand(sqrt(-1))` is still a call form:

```text
> conj(sqrt(-1))recusado: entrada invalida para esta operacao <conjugate_out_of_scope>

> conj(expand(sqrt(-1)))recusado: entrada invalida para esta operacao <conjugate_out_of_scope>
```

So the boundary is unevaluated `sqrt` calls specifically, not
"the expression as given" in general: reduce first with
`simplify` (or write the literal `I`), then call `conj`. Arity is
separate:

```text
> conj(3,4)recusado: entrada invalida para esta operacao <conj_arity>

> conj(1,2,3)recusado: entrada invalida para esta operacao <conj_arity>

> conj()erro[aridade] coluna 6: function call needs at least one argument
```

### 13.3.3 Bound names are judged by their value

```text
> x = 2[exato] 2

> conj(x)[exato] 2

> abs_c(x)[exato] 2

> conj(2+x)[exato] 4
```

Once `x` is bound to `2`, `conj(2+x)` is `conj(4)`, which is `4`.
The refusal in §13.3.2 is therefore about *unbound* symbols, not
about the name `x` itself. The same holds for `z = 3+4*I` in §13.2.2:
`conj(z)` is `3-4I` because `z`'s value is a Gaussian literal. Clear
the session with `clear` and `x` is a free symbol again, and the
refusals return.

## 13.4 Modulus: `abs_c` and `abs`

The modulus of `a + bI` is `sqrt(a^2 + b^2)`. The REPL has two
commands for it, and they are *not* interchangeable. `abs_c` is the
narrow, exact, integer-only one; `abs` is the general one. Confusing
them is the most common error in this chapter, because `abs_c`
looks like the more "complex" command and in fact accepts less.

### 13.4.1 `abs_c`: Gaussian integers only

```text
> abs_c(3+4*I)[exato] 5

> abs_c(1+I)[exato] 2^(1/2)

> abs_c(I)[exato] 1

> abs_c(2)[exato] 2

> abs_c(0)[exato] 0

> abs_c(-3)[exato] 3

> abs_c(4)[exato] 4

> abs_c(5)[exato] 5

> abs_c(2*I)[exato] 2

> abs_c(-1)[exato] 1

> abs_c(-1-I)[exato] 2^(1/2)

> abs_c(1+2*I)[exato] 5^(1/2)

> abs_c(2+2*I)[exato] 8^(1/2)

> abs_c(1-1*I)[exato] 2^(1/2)

> abs_c(0+1*I)[exato] 1

> abs_c(3+4*I+0*I)[exato] 5

> abs_c(1+1*I)[exato] 2^(1/2)

> abs_c(2I)[exato] 2

> abs_c(2*2*I)[exato] 4

> abs_c(2*I+3*I)[exato] 5

> abs_c(-7+24*I)[exato] 25

> abs_c(7+24*I)[exato] 25

> abs_c((1+I)*(1-I))[exato] 2

> abs_c(I*I)[exato] 1

> abs_c(2*I*I)[exato] 2
```

`abs_c` accepts a literal whose real and imaginary parts are
*integers* — Gaussian integers, including the degenerate cases of a
pure integer (`abs_c(4)`) and a pure imaginary (`abs_c(2*I)`). The
answer is exact: `5`, `25`, or `2^(1/2)`, `5^(1/2)`, `8^(1/2)` — the
engine does not decimalise `sqrt(8)` into `2 * 2^(1/2)` and does not
round `sqrt(2)` to `1.414214`. Some subexpressions reduce before
`abs_c` sees them: `I*I` reduces to `-1`, whose modulus is `1`;
`(1+I)*(1-I)` reduces to `2`. But a power does not: `abs_c((3+4*I)^2)`
is refused, whereas `abs_c(expand((3+4*I)^2))` — expanding first,
inside `abs_c`, to `-7+24*I` — gives `25`. The same power boundary
shows up for `I` itself: `abs_c` refuses `I^2` and `2^2*I`, even
though their values are `-1` and `4I`, while `conj` accepts the
corresponding powers because arithmetic reduces before `conj`
(§13.3.2):

```text
> abs_c(I^2)recusado: entrada invalida para esta operacao <complex_abs_out_of_scope>

> abs_c(2^2*I)recusado: entrada invalida para esta operacao <complex_abs_out_of_scope>

> conj(I^2)[exato] -1

> conj(2^2*I)[exato] 0-4I
```

```text
> abs_c((3+4*I)^2)recusado: entrada invalida para esta operacao <complex_abs_out_of_scope>

> abs_c(expand((3+4*I)^2))[exato] 25
```

### 13.4.2 `abs_c` refuses fractions, symbols, and calls

```text
> abs_c(1/2+1/3*I)recusado: entrada invalida para esta operacao <complex_abs_out_of_scope>

> abs_c(3/2+4*I)recusado: entrada invalida para esta operacao <complex_abs_out_of_scope>

> abs_c(3/5+4/5*I)recusado: entrada invalida para esta operacao <complex_abs_out_of_scope>

> abs_c(1/2*I)recusado: entrada invalida para esta operacao <complex_abs_out_of_scope>

> abs_c(1/2)recusado: entrada invalida para esta operacao <complex_abs_out_of_scope>

> abs_c(-1/2)recusado: entrada invalida para esta operacao <complex_abs_out_of_scope>

> abs_c((1+I)/2)recusado: entrada invalida para esta operacao <complex_abs_out_of_scope>

> abs_c((3+4*I)/5)recusado: entrada invalida para esta operacao <complex_abs_out_of_scope>

> abs_c(2*I/2)recusado: entrada invalida para esta operacao <complex_abs_out_of_scope>

> abs_c(x)recusado: entrada invalida para esta operacao <complex_abs_out_of_scope>

> abs_c(1+x)recusado: entrada invalida para esta operacao <complex_abs_out_of_scope>

> abs_c(pi)recusado: entrada invalida para esta operacao <complex_abs_out_of_scope>

> abs_c(sqrt(2)+I)recusado: entrada invalida para esta operacao <complex_abs_out_of_scope>

> abs_c(sqrt(4))recusado: entrada invalida para esta operacao <complex_abs_out_of_scope>

> abs_c(3,4)recusado: entrada invalida para esta operacao <abs_c_arity>

> abs_c(3+4*I,5)recusado: entrada invalida para esta operacao <abs_c_arity>

> abs_c()erro[aridade] coluna 7: function call needs at least one argument
```

This is the sharpest contrast in the chapter. `conj(1/2+1/3*I)`
succeeds; `abs_c(1/2+1/3*I)` is refused. `conj(1/2*I)` gives
`0-1/2I`; `abs_c(1/2*I)` is refused. Even `abs_c(2*I/2)` — whose value is just
`I`, an integer Gaussian — is refused, because the division is not
performed before `abs_c` inspects the expression. The rule to
remember is not "Gaussian rationals" but "integer Gaussian literals,
already in that shape". Anything with a denominator, a free symbol, a
transcendental, or an unevaluated `sqrt` call is out of scope.

### 13.4.3 `abs`: the general modulus

```text
> abs(3+4*I)[exato] 5

> abs(1+I)[exato] 2^(1/2)

> abs(I)[exato] 1

> abs(1/2+1/3*I)[exato] (13/36)^(1/2)

> abs((1+I)/2)[exato] (1/2)^(1/2)

> abs((3+4*I)/5)[exato] 1

> abs((3+4*I)^2)[exato] 25

> abs(1-I)[exato] 2^(1/2)

> abs(-1-I)[exato] 2^(1/2)

> abs(0)[exato] 0

> abs(-3)[exato] 3

> abs(1/2)[exato] 1/2

> simplify(abs(1+I))[exato] 2^(1/2)

> eval(abs(3+4*I))[exato] 5
```

`abs` handles everything `abs_c` handles, plus the rationals that
`abs_c` refuses: `abs(1/2+1/3*I)` is `(13/36)^(1/2)`, exactly the
modulus `sqrt((1/2)^2 + (1/3)^2)`. And where `abs_c` is refused for
not having reduced its argument, `abs` reduces it: `abs((3+4*I)^2)`
is `25`. `abs` is also the command that *keeps* symbolic moduli
unevaluated rather than refusing them:

```text
> abs(x)[exato] abs(x)

> abs(I*x)[exato] abs(I * x)

> abs(2*x)[exato] abs(2 * x)

> abs(pi)[exato] abs(pi)

> abs(sqrt(2))[exato] abs(2^(1/2))
```

The practical rule: use `abs_c` when the argument is an integer
Gaussian literal and you want the modulus as an exact integer or
`n^(1/2)` with the `abs_c` guarantee; use `abs` for rational
coefficients, powers, divisions, and anything symbolic. When both
work they agree:

```text
> abs_c(3+4*I)[exato] 5

> abs(3+4*I)[exato] 5

> abs_c(1+I)[exato] 2^(1/2)

> abs(1+I)[exato] 2^(1/2)
```

Numerically, `abs` goes through `numv` with its own method name:

```text
> numv(abs(1+I))[aproximado] <machine-approximation> 1.414214 ± 0.000001
condicoes:
metodo:abs_complexo
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=6.3e-16

> numv(abs(3+4*I))[aproximado] <machine-approximation> 5.000000 ± 0.000001
condicoes:
metodo:abs_complexo
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=3.1e-15
```

`numv(abs_c(...))` is not the same route as `numv(abs(...))`,
even though the values agree:

```text
> numv(abs_c(1+I))[aproximado] 1.414214 ± 0.000001

> numv(abs_c(3+4*I))[aproximado] <machine-approximation> 5.000000 ± 0.000001
condicoes:
metodo:folha_exata
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00
```

The first `abs_c` result has no `<machine-approximation>` tag and
no `condicoes:` block at all; the second uses `metodo:folha_exata`,
not `abs_complexo`. Read the tag and the `metodo:` line for
`abs_c` as you would for `abs` — they do not always match.

## 13.5 `sqrt(-1)` and square roots of negative and complex numbers

The bare `sqrt(-1)` is `I`:

```text
> sqrt(-1)[exato] I

> sqrt(-4)[exato] 0+2I

> sqrt(-9)[exato] 0+3I

> sqrt(-16)[exato] 0+4I

> sqrt(-25)[exato] 0+5I

> sqrt(-1/4)[exato] 0+1/2I

> eval(sqrt(-1))[exato] I

> simplify(sqrt(-1))[exato] I

> 2*sqrt(-1)[exato] 0+2I

> sqrt(-1)+1[exato] I + 1

> sqrt(-1)/2[exato] 0+1/2I

> sqrt(-1)/I[exato] 1

> sqrt(-1)*I[exato] -1

> sqrt(-1)*sqrt(-4)[exato] -2

> (sqrt(-1))^2[exato] -1

> sqrt(-1)^2[exato] -1

> sqrt(-4)^2[exato] -4

> (sqrt(-1)+I)^2[exato] -4
```

Only perfect squares collapse: the negative of a square
(`-1`, `-4`, `-9`, `-16`, `-25`, `-1/4`) gives `k*I` with the
appropriate sign and magnitude. A negative that is not a square stays
as a power:

```text
> sqrt(-2)[exato] (-2)^(1/2)

> sqrt(-3)[exato] (-3)^(1/2)

> sqrt(-5)[exato] (-5)^(1/2)

> sqrt(-6)[exato] (-6)^(1/2)

> sqrt(-8)[exato] (-8)^(1/2)

> sqrt(-12)[exato] (-12)^(1/2)

> sqrt(-1/2)[exato] (-1/2)^(1/2)
```

This is a real boundary, not a laziness: `sqrt(-2)` is *not* `I *
2^(1/2)`. The engine keeps the principal-root call unevaluated
rather than inventing a factorisation it has not verified. Two
commands that look like they should help do not: `expand(sqrt(-1))`
goes backwards, giving `(-1)^(1/2)`; and `conj(sqrt(-1))` is refused
with `<conjugate_out_of_scope>` (§13.3.2), because `sqrt(-1)` is a
call, not a literal.

Square roots of genuinely complex arguments collapse in the
principal branch for some shapes, and not in infix form for
others:

```text
> sqrt(I)[exato] 1/2 * 2^(1/2) + 1/2 * 2^(1/2) * I

> sqrt(2*I)[exato] 1+1I

> sqrt(-2*I)[exato] 1-1I

> sqrt(4*I)[exato] pow(2,1/2)+pow(2,1/2)I

> sqrt(-I)[exato] 1/2 * 2^(1/2) - 1/2 * 2^(1/2) * I

> sqrt(3+4*I)[exato] 2+1I

> sqrt(-3-4*I)[exato] 1-2I

> sqrt(1+I)[exato] pow(mul(add(pow(2,1/2),1),1/2),1/2)+pow(mul(add(pow(2,1/2),-1),1/2),1/2)I
```

`sqrt(2*I) = 1+I` and `sqrt(-2*I) = 1-I` are the familiar
principal roots (check: `(1+I)^2 = 2I`). Clean cases collapse to
a Gaussian integer — `sqrt(3+4*I) = 2+1I` and
`sqrt(-3-4*I) = 1-2I` — but a generic argument such as `1+I`
returns a constructor `pow`/`mul`/`add` form instead of an infix
radical: the real part is `sqrt((sqrt(2)+1)/2)` and the imaginary
part `sqrt((sqrt(2)-1)/2)`, written out in that internal spelling.
Numerically, `sqrt(-1)` is
*not* exact under `numv`, even though the bare line returns `I`:

```text
> numv(sqrt(-1))[aproximado] <machine-approximation> ~0.000000+~1.000000I
condicoes:
metodo:potencia_fracionaria_principal
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.2e-16

> numv(sqrt(-4))[aproximado] <machine-approximation> ~0.000000+~2.000000I
condicoes:
metodo:potencia_fracionaria_principal
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=4.4e-16
```

The method is `potencia_fracionaria_principal` — the principal
fractional power, evaluated in floating point. The exact value `I`
is a property of the bare `sqrt` line; `numv` takes the fractional
power route and reports an approximation with an error bound. Keep
the two routes apart.

## 13.6 Roots of unity, and `exp(I * theta)`

The exponential of a pure imaginary multiple of `pi` collapses
exactly — but only at quarter turns:

```text
> exp(I*pi)[exato] -1

> exp(2*pi*I)[exato] 1

> exp(pi*I/2)[exato] I

> exp(-pi*I/2)[exato] -I

> exp(3*pi*I/2)[exato] -I

> exp(-3*pi*I/2)[exato] I

> exp(0*I)[exato] 1

> exp(I*0)[exato] 1

> exp(2*pi*I/2)[exato] -1

> exp(-pi*I)[exato] -1

> exp(-2*pi*I)[exato] 1

> simplify(exp(I*pi))[exato] -1

> eval(exp(I*pi))[exato] -1
```

At any other angle the bare `exp` stays symbolic:

```text
> exp(I*pi/3)[exato] exp(1/3 * I * pi)

> exp(2*pi*I/3)[exato] exp(2/3 * I * pi)

> exp(4*pi*I/3)[exato] exp(4/3 * I * pi)

> exp(2*pi*I/6)[exato] exp(1/3 * I * pi)

> exp(pi*I/3)[exato] exp(1/3 * I * pi)

> exp(2*pi*I/5)[exato] exp(2/5 * I * pi)

> exp(I*pi/6)[exato] exp(1/6 * I * pi)

> exp(I*x)[exato] exp(I * x)
```

So `exp(2*pi*I/3)` — a primitive cube root of unity — is *not*
returned as `-1/2 + 3^(1/2)*I/2` by the bare line. To get the exact
primitive roots of unity, solve the polynomial (§13.7); to get a
number, use `numv`, which uses the Euler method:

```text
> numv(exp(I*pi))[aproximado] <machine-approximation> ~-1.000000+~0.000000I
condicoes:
metodo:exp_complexo_euler
  precisao:solicitada=16;efetiva=14
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.0e-15

> numv(exp(2*pi*I))[aproximado] <machine-approximation> ~1.000000+~-0.000000I
condicoes:
metodo:exp_complexo_euler
  precisao:solicitada=16;efetiva=14
  arredondamento:ieee754-round-nearest
  erro_acotado:max=3.3e-15

> numv(exp(I*pi/2))[aproximado] <machine-approximation> ~0.000000+~1.000000I
condicoes:
metodo:exp_complexo_euler
  precisao:solicitada=16;efetiva=14
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.7e-15

> numv(exp(2*pi*I/3))[aproximado] <machine-approximation> ~-0.500000+~0.866025I
condicoes:
metodo:exp_complexo_euler
  precisao:solicitada=16;efetiva=14
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.6e-15

> numv(exp(pi*I/3))[aproximado] <machine-approximation> ~0.500000+~0.866025I
condicoes:
metodo:exp_complexo_euler
  precisao:solicitada=16;efetiva=14
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-15

> numv(exp(2*pi*I/5))[aproximado] <machine-approximation> ~0.309017+~0.951057I
condicoes:
metodo:exp_complexo_euler
  precisao:solicitada=16;efetiva=14
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.7e-15
```

The `~-0.500000+~0.866025I` for `exp(2*pi*I/3)` is the floating-point
shadow of the exact `-1/2 + 3^(1/2)*I/2` that `solve(x^3-1==0,x)`
returns (§13.7). Smaller explicit digit requests are honoured; only
requests above the per-expression cap stay at the cap:

```text
> numv(exp(2*pi*I/3),6)[aproximado] <machine-approximation> ~-0.500000+~0.866025I
condicoes:
metodo:exp_complexo_euler
  precisao:solicitada=6;fonte:explicita;efetiva=6
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.6e-15

> numv(exp(2*pi*I/3),10)[aproximado] <machine-approximation> ~-0.500000+~0.866025I
condicoes:
metodo:exp_complexo_euler
  precisao:solicitada=10;fonte:explicita;efetiva=10
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.6e-15
```

`numv(exp(2*pi*I/3),30)` (§13.9.3) still reports `efetiva=14`,
not `30`. The ceiling is a property of the method, not of the
request — but a request of `6` or `10` is not inflated to `14`.

## 13.7 Complex roots from `solve`

`solve` takes an equation `eq` and a variable, and returns
`<complete>` results. For polynomial equations with complex roots it
returns the full set, exactly, including the primitive roots of
unity:

```text
> solve(x^2+1==0,x)[exato] <complete> resultados:
1) x=I
2) x=0-1I

> solve(x^2+2*x+2==0,x)[exato] <complete> resultados:
1) x=-1+1I
2) x=-1-1I

> solve(x^2+4==0,x)[exato] <complete> resultados:
1) x=0+2I
2) x=0-2I

> solve(x^2+4*x+5==0,x)[exato] <complete> resultados:
1) x=-2+1I
2) x=-2-1I

> solve((x-1)^2+1==0,x)[exato] <complete> resultados:
1) x=1+1I
2) x=1-1I

> solve(x^2+2==0,x)[exato] <complete> resultados:
1) x=0+pow(2,1/2)I
2) x=0-pow(2,1/2)I

> solve(x^2-I==0,x)[exato] <complete> resultados:
1) x=-1/2 * 2^(1/2) - 1/2 * 2^(1/2) * I
2) x=1/2 * 2^(1/2) + 1/2 * 2^(1/2) * I
```

The roots of `x^2+1` are the familiar `I` and `-I`; `solve` prints
the second as `0-1I`. `x^2-I` has roots `±(1+I)/sqrt(2)` — the
principal square roots of `I` from §13.5, with signs. Complex
*coefficients* are fine too:

```text
> solve(x^2-2*I*x-1==0,x)[exato] <complete> x=I

> solve(x^3-1==0,x)[exato] <complete> resultados:
1) x=1
2) x=(-1 + 3^(1/2) * I) * 1/2
3) x=(-1 - 3^(1/2) * I) * 1/2

> solve(x^3+1==0,x)[exato] <complete> resultados:
1) x=-1
2) x=(1 + 3^(1/2) * I) * 1/2
3) x=(1 - 3^(1/2) * I) * 1/2

> solve(x^4-1==0,x)[exato] <complete> resultados:
1) x=-1
2) x=1
3) x=I
4) x=0-1I

> solve(x^4+1==0,x)[exato] <complete> resultados:
1) x=pow(1/2,1/2)+pow(1/2,1/2)I
2) x=mul(-1,pow(1/2,1/2))-pow(1/2,1/2)I
3) x=pow(1/2,1/2)-pow(1/2,1/2)I
4) x=mul(-1,pow(1/2,1/2))+pow(1/2,1/2)I

> solve(x^6-1==0,x)[exato] <complete> resultados:
1) x=-1
2) x=1
3) x=(1 + 3^(1/2) * I) * 1/2
4) x=(1 - 3^(1/2) * I) * 1/2
5) x=(-1 + 3^(1/2) * I) * 1/2
6) x=(-1 - 3^(1/2) * I) * 1/2
```

`x^2-2*I*x-1` is `(x-I)^2`, so `I` is a double root; `solve` prints
a single `x=I` line without a `resultados:` list and without a
multiplicity marker. Contrast `roots` on the same polynomial in
§13.8, which marks `(mult:2)`. `solve` does not refuse to mark
multiplicity everywhere — it is simply not always present.

Some complex-coefficient quadratics produce nested radicals, printed
in the engine's internal `mul`/`pow`/`add` spelling in one root and in
a factored spelling in the other:

```text
> solve(x^2+x+9*I==0,x)[exato] <complete> resultados:
1) x=mul(1/2,add(-1,mul(-1,pow(mul(add(pow(1297,1/2),1),1/2),1/2))+pow(mul(add(pow(1297,1/2),-1),1/2),1/2)I))
2) x=1/2 * (-1 + ((1297^(1/2) + 1) * 1/2)^(1/2) - ((1297^(1/2) - 1) * 1/2)^(1/2) * I)
```

That is the exact answer, not an approximation — the discriminant
`1 - 36*I` has modulus `sqrt(1297)`, and the engine writes the
square root of a complex discriminant in this form. `roots` gives a
numerical answer for the same polynomial (§13.8). At higher degree
`solve` falls back to `rootof` placeholders, still labelled
`<complete>`:

```text
> solve(x^5-1==0,x)[exato] <complete> resultados:
1) x=1
2) x=rootof(1 + x + x^2 + x^3 + x^4,0)
3) x=rootof(1 + x + x^2 + x^3 + x^4,1)
4) x=rootof(1 + x + x^2 + x^3 + x^4,2)
5) x=rootof(1 + x + x^2 + x^3 + x^4,3)
```

`solve` also returns complex families for exponential equations:

```text
> solve(exp(x)==1,x)[exato] <complete> x=2 * I * pi * k
condicoes:
integer(k)

> solve(exp(x)==2,x)[exato] <complete> x=2 * I * pi * k + log(2)
condicoes:
integer(k)

> solve(exp(x)==-1,x)recusado: operacao nao suportada pelo motor <transcendental_unsolved>

> solve(exp(x)==I,x)recusado: operacao nao suportada pelo motor <transcendental_unsolved>

> solve(exp(I*x)==1,x)[estado-desconhecido] <unknown> x=0

> solve(x^2+1==0,y)recusado: operacao nao suportada pelo motor

> solve(2*x+1==0,x)[exato] <complete> x=-1/2
```

`exp(x)==1` and `exp(x)==2` are handled by adding the period
`2*I*pi*k` (plus `log(2)` for the second). The refusals for
`exp(x)==-1` and `exp(x)==I` are tagged
`<transcendental_unsolved>`: the engine has no verified rule for
those exponential equations. `solve(exp(I*x)==1,x)` is not a
refusal, but it is not the full periodic family either: it
returns only `x=0` under `[estado-desconhecido] <unknown>`, so
read it as an incomplete answer, not as a complete family. And
`solve(x^2+1==0,y)` is refused without a tag, because `y` does
not occur in the equation.

## 13.8 `roots`: a different, partial tool

`roots(poly, x)` answers a different question from `solve` — the
roots of a polynomial, bare values rather than `x=...` assignments —
and it is noticeably less complete. Its status is `<converged>`
rather than `<complete>`, followed by a `completude:` condition:

```text
> roots(x^2+1,x)[exato] <converged> resultados:
1) I
2) -I
condicoes:
completude:completa

> roots(x^2+2*x+2,x)[exato] <converged> resultados:
1) -1 + I
2) -1 - I
condicoes:
completude:completa

> roots(x^2+4*x+5,x)[exato] <converged> resultados:
1) -2 + I
2) -2 - I
condicoes:
completude:completa

> roots(x^2+4,x)[exato] <converged> resultados:
1) 2 * I
2) -2 * I
condicoes:
completude:completa

> roots(x^4-1,x)[exato] <converged> resultados:
1) -1
2) 1
3) -I
4) I
condicoes:
completude:completa

> roots(2*x+1,x)[exato] <converged> -1/2
condicoes:
completude:completa
```

Complex coefficients, and multiplicity, are handled as well:

```text
> roots(x^2-(5+3*I)*x+4+7*I,x)[exato] <converged> resultados:
1) 3 + 2 * I
2) 2 + I
condicoes:
completude:completa

> roots((x-(1+I))^2,x)[exato] <converged> add(1,I) (mult:2)
condicoes:
completude:completa

> roots(x^2-2*I*x-1,x)[exato] <converged> I (mult:2)
condicoes:
completude:completa

> roots((x-1)^3,x)[exato] <converged> 1 (mult:3)
condicoes:
completude:completa
```

Real irrational roots are decimal approximations, even when the
polynomial is real and the root is exact in principle:

```text
> roots(x^2-2,x)[aproximado] <converged> resultados:
1) -1.41
2) 1.41
condicoes:
completude:completa

> roots(x^4-4,x)[aproximado] <converged> resultados:
1) -1.41
2) 1.41
condicoes:
completude:parcial
```

`roots(x^2-2,x)` claims `completude:completa` with decimal
values `±1.41`; `roots(x^4-4,x)` returns the same two decimals
but is `completude:parcial` — the `±2*I` roots are missing.
Multiplicity is marked for cubes as well as squares:
`roots((x-1)^3,x)` is `1 (mult:3)`.

But `roots` frequently stops early, and says so with
`completude:parcial`:

```text
> roots(x^3-1,x)[exato] <converged> 1
condicoes:
completude:parcial

> roots(x^5-1,x)[exato] <converged> 1
condicoes:
completude:parcial

> roots(x^6-1,x)[exato] <converged> resultados:
1) -1
2) 1
condicoes:
completude:parcial
```

`roots(x^3-1,x)` returns only `1` — the two primitive cube roots
that `solve` gives exactly in §13.7 are missing, and the
`completude:parcial` line is the only warning. `roots(x^6-1,x)`
returns only `±1`. Sometimes it gives up entirely:

```text
> roots(x^4+1,x)ausente: o motor nao produziu resultado matematico

> roots(x^2+2,x)ausente: o motor nao produziu resultado matematico
```

Here the answer is `ausente:` (absent), not a refusal: the engine
produced no mathematical result at all. The two polynomials are
exactly the ones `solve` handles cleanly in §13.7.

`roots` can also be approximate, even when labelled complete:

```text
> roots(x^2+x+9*I,x)[aproximado] <converged> resultados:
1) 7261108109755/4398046511104 - 9200998976765/4398046511104 * I
2) -11659154620859/4398046511104 + 9200998976765/4398046511104 * I
condicoes:
completude:completa
```

That is the same polynomial for which `solve` returned the nested
radical form in §13.7. `roots` reports it as `[aproximado]` with
huge rational denominators — a numerical approximation dressed as
fractions — while still claiming `completude:completa`. The tag
says "all roots found", not "all roots exact". Read the `[exato]` /
`[aproximado]` label first, and the `completude:` line second.

| | `solve(eq, x)` | `roots(poly, x)` |
|---|---|---|
| Status | `<complete>` | `<converged>` plus `completude:` |
| Form | `x=...` assignments | bare values |
| Multiplicity | often unmarked | `(mult:2)`, `(mult:3)` |
| Completeness | all roots of the examples above | often `parcial`, or `ausente:` |
| Exactness | exact, including `rootof` placeholders | may be `[aproximado]` |

## 13.9 `numv` and `Q(i)` exactness

`numv` is the numerical evaluator, but for Gaussian rationals it
often does not evaluate numerically at all: it stays in `Q(i)` and
returns an `[exato]` answer whose only condition is the method line
`metodo:trajetoria_exata_qi` ("exact Gaussian trajectory"):

```text
> numv(I)[exato] I
condicoes:
metodo:trajetoria_exata_qi

> numv(3+4*I)[exato] 3 + 4 * I
condicoes:
metodo:trajetoria_exata_qi

> numv(1+I)[exato] 1 + I
condicoes:
metodo:trajetoria_exata_qi

> numv(2*I)[exato] 2 * I
condicoes:
metodo:trajetoria_exata_qi

> numv(-I)[exato] -I
condicoes:
metodo:trajetoria_exata_qi

> numv((1+I)^2)[exato] 2 * I
condicoes:
metodo:trajetoria_exata_qi

> numv((2+I)^2)[exato] 3 + 4 * I
condicoes:
metodo:trajetoria_exata_qi

> numv((1+2*I)^2)[exato] -3 + 4 * I
condicoes:
metodo:trajetoria_exata_qi

> numv((1+I)^3)[exato] -2 + 2 * I
condicoes:
metodo:trajetoria_exata_qi

> numv((2+I)^3)[exato] 2 + 11 * I
condicoes:
metodo:trajetoria_exata_qi

> numv(1/2+1/3*I)[exato] 1/2 + 1/3 * I
condicoes:
metodo:trajetoria_exata_qi

> numv(3/2+1/2*I)[exato] 3/2 + 1/2 * I
condicoes:
metodo:trajetoria_exata_qi

> numv(-1-I)[exato] -1 - I
condicoes:
metodo:trajetoria_exata_qi

> numv(1/(1+I))[exato] 1/2 - 1/2 * I
condicoes:
metodo:trajetoria_exata_qi

> numv(1/(2+I))[exato] 2/5 - 1/5 * I
condicoes:
metodo:trajetoria_exata_qi

> numv(1/(3+4*I))[exato] 3/25 - 4/25 * I
condicoes:
metodo:trajetoria_exata_qi

> numv((3+4*I)/5)[exato] 3/5 + 4/5 * I
condicoes:
metodo:trajetoria_exata_qi

> numv((1+I)/(1-I))[exato] I
condicoes:
metodo:trajetoria_exata_qi

> numv((2+I)/(1-I))[exato] 1/2 + 3/2 * I
condicoes:
metodo:trajetoria_exata_qi

> numv((1+I)^-1)[exato] 1/2 - 1/2 * I
condicoes:
metodo:trajetoria_exata_qi

> numv((1+I)^-2)[exato] -1/2 * I
condicoes:
metodo:trajetoria_exata_qi

> numv(1/(1+I)^2)[exato] -1/2 * I
condicoes:
metodo:trajetoria_exata_qi

> numv(conj(1+I))[exato] 1 - I
condicoes:
metodo:trajetoria_exata_qi

> numv((3+4*I)^2)[exato] -7 + 24 * I
condicoes:
metodo:trajetoria_exata_qi
```

The `numv` spelling of a Gaussian rational differs from the bare
line's: `numv(3+4*I)` prints `3 + 4 * I`, with spaces and an
explicit `*`, where the bare line printed `3+4I`. The value is the
same; the rendering is `numv`'s.

### 13.9.1 Exactness is per-expression, not per-field

It would be natural to expect that every element of `Q(i)` comes
back `[exato]` under `numv`. It does not. The exact trajectory is
taken for some syntactic shapes and not for others, and the same
mathematical value can arrive by either route:

```text
> numv(I*I)[aproximado] <machine-approximation> ~-1.000000+~0.000000I
condicoes:
metodo:produto_complexo
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.2e-16

> numv(I^2)[aproximado] <machine-approximation> ~-1.000000+~0.000000I
condicoes:
metodo:potencia_inteira_iterada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=4.4e-16

> numv(I^4)[aproximado] <machine-approximation> ~1.000000+~0.000000I
condicoes:
metodo:potencia_inteira_iterada
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=8.9e-16

> numv(I^10)[aproximado] <machine-approximation> ~-1.000000+~0.000000I
condicoes:
metodo:potencia_inteira_iterada
  precisao:solicitada=16;efetiva=14
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.2e-15

> numv((1+I)*(1-I))[aproximado] <machine-approximation> ~2.000000+~0.000000I
condicoes:
metodo:produto_complexo
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.6e-15

> numv((3+4*I)*(3-4*I))[aproximado] <machine-approximation> ~25.000000+~0.000000I
condicoes:
metodo:produto_complexo
  precisao:solicitada=16;efetiva=14
  arredondamento:ieee754-round-nearest
  erro_acotado:max=3.0e-14

> numv((1+I)^4)[aproximado] <machine-approximation> ~-4.000000+~0.000000I
condicoes:
metodo:potencia_inteira_iterada
  precisao:solicitada=16;efetiva=14
  arredondamento:ieee754-round-nearest
  erro_acotado:max=7.1e-15

> numv(3*I*I)[aproximado] <machine-approximation> ~-3.000000+~0.000000I
condicoes:
metodo:produto_complexo
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.3e-15
```

`I*I` and `I^2` give the *same* approximate answer by two different
methods, `produto_complexo` (complex product) and
`potencia_inteira_iterada` (iterated integer power). `numv((1+I)^2)`
is exact but `numv((1+I)^4)` is not, while `numv((1+I)^5)` and
`numv((1+I)^6)` are exact again:

```text
> numv((1+I)^5)[exato] -4 - 4 * I
condicoes:
metodo:trajetoria_exata_qi

> numv((1+I)^6)[exato] -8 * I
condicoes:
metodo:trajetoria_exata_qi

> numv(I^3)[exato] -I
condicoes:
metodo:trajetoria_exata_qi

> numv(I^6)[aproximado] <machine-approximation> ~-1.000000+~0.000000I
condicoes:
metodo:potencia_inteira_iterada
  precisao:solicitada=16;efetiva=14
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.3e-15
```

There is no simple rule of the form "powers are exact" or "products
are approximate" that fits all of these. The rule that *does* hold
is the observable one: check the `[exato]` / `[aproximado]` label
and the `metodo:` line. `trajetoria_exata_qi` means the answer is a
Gaussian rational; anything else means a floating-point
approximation with an error bound, whatever the mathematical value
is. This is also why `numv` of a *bound* variable follows its
value: `y = I` then `numv(y*y)` is the approximate
`~-1.000000+~0.000000I` by `produto_complexo`, even though `y*y`
evaluates to `-1` bare.

### 13.9.2 Outside `Q(i)`, `numv` is approximate

Once the expression leaves `Q(i)` — a transcendental coefficient, a
radical, a special function — the exact trajectory is unavailable
and `numv` reports a machine approximation with its own method:

```text
> numv(sqrt(2)+I)[aproximado] <machine-approximation> ~1.414214+~1.000000I
condicoes:
metodo:soma_complexa
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=7.0e-16

> numv(pi+I)[aproximado] <machine-approximation> ~3.141593+~1.000000I
condicoes:
metodo:soma_complexa
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=8.5e-16

> numv(I*pi)[aproximado] <machine-approximation> ~0.000000+~3.141593I
condicoes:
metodo:produto_complexo
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=8.2e-16

> numv(log(-1))[aproximado] <machine-approximation> ~0.000000+~3.141593I
condicoes:
metodo:fn_complexa_ramo_principal
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=9.2e-16

> numv(log(1+I))[aproximado] <machine-approximation> ~0.346574+~0.785398I
condicoes:
metodo:fn_complexa_ramo_principal
  precisao:solicitada=16;efetiva=14
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.3e-15
```

`log(-1)` is `pi*I` on the principal branch, and `numv` says so
numerically: `~0.000000+~3.141593I`, by
`fn_complexa_ramo_principal`. Pure reals are also approximate under
`numv`, by their own methods, so `numv(0)` and `numv(1/2)` are not
`[exato]` either:

```text
> numv(0)[aproximado] <machine-approximation> 0.000000 ± 0.000001
condicoes:
metodo:folha_exata
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00

> numv(1/2)[aproximado] <machine-approximation> 0.500000 ± 0.000001
condicoes:
metodo:produto_valores_parciais
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00
```

(The method name `folha_exata` is a trap for the unwary: the label
is still `[aproximado]` and the value is still printed with its
tolerance, `0.000000 ± 0.000001`.)

### 13.9.3 Digits do not change the trajectory

The optional second argument to `numv` requests digits. For the
exact trajectory it is ignored — the answer is exact at any
request — and for machine methods it is capped by the effective
precision:

```text
> numv(I,10)[exato] I
condicoes:
metodo:trajetoria_exata_qi

> numv(I,30)[exato] I
condicoes:
metodo:trajetoria_exata_qi

> numv(1+I,30)[exato] 1 + I
condicoes:
metodo:trajetoria_exata_qi

> numv(3+4*I,10)[exato] 3 + 4 * I
condicoes:
metodo:trajetoria_exata_qi

> numv(3+4*I,20)[exato] 3 + 4 * I
condicoes:
metodo:trajetoria_exata_qi

> numv(exp(2*pi*I/3),30)[aproximado] <machine-approximation> ~-0.500000+~0.866025I
condicoes:
metodo:exp_complexo_euler
  precisao:solicitada=30;fonte:explicita;efetiva=14
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.6e-15

> numv(sqrt(-1),30)[aproximado] <machine-approximation> ~0.000000+~1.000000I
condicoes:
metodo:potencia_fracionaria_principal
  precisao:solicitada=30;fonte:explicita;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=2.2e-16

> numv(log(-1),30)[aproximado] <machine-approximation> ~0.000000+~3.141593I
condicoes:
metodo:fn_complexa_ramo_principal
  precisao:solicitada=30;fonte:explicita;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=9.2e-16
```

Free symbols are refused, as in §13.1.2:

```text
> numv(x)recusado: operacao nao suportada pelo motor <symbol_not_bound>
```

## 13.10 `I` as a constant in calculus

In the calculus commands `I` is a constant coefficient: it is never
differentiated, and it passes through `exp`, `intg`, `lim` and
`taylor` unchanged. This is the same role it plays in the matrices
and differential equations chapters, where `I` appears inside
`dsolve` answers as a coefficient, not as a variable:

```text
> diff(I*x,x)[exato] I

> diff(exp(I*x),x)[exato] exp(I * x) * I

> intg(I*x,x)[exato] <closed> 1/2 * I * x^2 + C

> intg(exp(I*x),x)[exato] <closed> I^(-1) * exp(I * x) + C

> lim(I,x,1)[exato] <exists> I

> taylor(exp(I*x),x,0,3)[exato] 1 + I * x + 1/2 * I^2 * x^2 + O(x^3)
```

Note that `taylor` leaves the term `1/2 * I^2 * x^2` unreduced: the
Taylor engine does not substitute `I^2 = -1` in that context. The
simplification `I^2 = -1` is a property of the bare evaluation
line (§13.1.1), not of every command. This is the same lesson as
`abs_c((3+4*I)^2)` in §13.4.1: each command reduces only what it is
built to reduce.

## 13.11 Refusals, collected

Every refusal in this chapter, with what to do instead:

| You wrote | Refusal | Use instead |
|---|---|---|
| `conj(x)`, `conj(2+x)`, `conj(1+I*x)` | `<conjugate_out_of_scope>` | bind the symbol first, or conjugate a literal Gaussian rational |
| `conj(pi)`, `conj(e)`, `conj(sqrt(2))`, `conj(pi+I)`, `conj(2+pi*I)` | `<conjugate_out_of_scope>` | none — `conj` is defined only on `Q(i)` literals |
| `conj(sqrt(-1))`, `conj(sqrt(4)+I)` | `<conjugate_out_of_scope>` | rewrite as the literal `I` or `2+I` first |
| `conj(3,4)`, `conj(1,2,3)` | `<conj_arity>` | exactly one argument |
| `abs_c(1/2+1/3*I)`, `abs_c(1/2)`, `abs_c((1+I)/2)`, `abs_c((3+4*I)/5)` | `<complex_abs_out_of_scope>` | `abs(...)`, which accepts rationals |
| `abs_c(x)`, `abs_c(1+x)`, `abs_c(pi)`, `abs_c(sqrt(2)+I)` | `<complex_abs_out_of_scope>` | `abs(...)`, or bind first |
| `abs_c((3+4*I)^2)` | `<complex_abs_out_of_scope>` | `abs_c(expand((3+4*I)^2))` |
| `abs_c(3,4)` | `<abs_c_arity>` | exactly one argument |
| `numv(i)`, `numv(x)` | `<symbol_not_bound>` | bind the name first — and note `i` is a free symbol, not the unit |
| `I = 5` | `erro[sintaxe] ... reserved name 'I'` | never bind `I`; use `i` if you need a bindable name |
| `roots(x^4+1,x)`, `roots(x^2+2,x)` | `ausente: o motor nao produziu resultado matematico` | `solve(..., x)` |
| `roots(x^3-1,x)` | `completude:parcial` (only `1`) | `solve(x^3-1==0,x)` for all three roots |
| `solve(exp(x)==-1,x)`, `solve(exp(x)==I,x)` | `<transcendental_unsolved>` | none in this REPL |
| `solve(exp(I*x)==1,x)` | `[estado-desconhecido] <unknown> x=0` (only) | none — not the full periodic family |
| `solve(x^2+1==0,y)` | `recusado: operacao nao suportada pelo motor` | solve for a variable that occurs in the equation |

## 13.12 Summary

Complex numbers in this REPL are not a floating-point type with a
pretty printer. `I` is an exact unit whose square is `-1`, and
`Q(i)` — rational real and imaginary parts — is computed exactly
by bare evaluation, by `expand`, by `complex_expand`, by `conj`, and
by `numv` on the `trajetoria_exata_qi` route. Around that exact core
the engine draws sharp, command-specific boundaries:

- `I` is reserved and exact; `i` is a free symbol that can be bound
  to anything, and `:help`'s "constantes: pi e i" should not be read
  as naming the imaginary unit.
- `conj` accepts rational Gaussian literals (and expressions that
  reduce to them), and refuses symbols, transcendentals, and
  unevaluated `sqrt` calls with `<conjugate_out_of_scope>`.
- `abs_c` accepts *integer* Gaussian literals only, and refuses
  rationals with `<complex_abs_out_of_scope>`; `abs` is the general
  modulus and agrees with `abs_c` wherever both work.
- `sqrt(-1)` is `I`, but only perfect-square magnitudes collapse;
  `sqrt(-2)` stays `(-2)^(1/2)`, and `numv(sqrt(-1))` is approximate
  by the principal-power method.
- `exp(I*pi*k/2)` collapses exactly at quarter turns only. Exact
  primitive roots of unity come from `solve`; `roots` is often
  partial or absent, and `numv` gives the Euler approximation.
- `solve` is the complete tool for complex roots (including
  `rootof` placeholders at degree five); `roots` is a converged,
  sometimes partial, sometimes numerical tool whose `completude:`
  line must be read.
- `numv` exactness is a property of the syntactic path, not of
  membership in `Q(i)`: `numv((1+I)^2)` is exact and
  `numv((1+I)^4)` is not. Trust the `[exato]` / `[aproximado]`
  label and the `metodo:` line, not the shape of the input.

The next chapter, if there is one, will meet `I` again as a
coefficient in differential equations and matrices. But the rules
that govern it there are the rules of this chapter: exact when the
engine reduces it, refused when it is given a symbol, a transcendental,
or a shape it does not recognise — and always, always capital `I`.
