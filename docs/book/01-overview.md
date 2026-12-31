# Chapter 1 — Getting Started with the REPL

This chapter introduces the symmath REPL: what it is, how to start it, how to
read its output, and how to use its session commands, bindings, and display
settings. Everything in this chapter is written in REPL syntax only. There is
no C++ API in this book, and no library internals are needed to use the
program. If you can type a line and read a result, you can use the REPL.

All of the transcripts in this chapter were captured from the existing binary

```sh
./build/ui/smu_adapter
```

fed through standard input, in the form

```sh
printf '...' | timeout 10 ./build/ui/smu_adapter
```

Nothing was built to produce them. The build that produced the binary reports
itself as revision `a358a6d8`; the banner, the catalog counts, and every other
string quoted below are reproduced exactly as that build prints them. Some of
those strings are in Portuguese — the program's own words. They are kept
verbatim throughout this chapter, even inside English prose, because they are
part of the interface you will actually see. English is used for the
explanation; the program's output is quoted, not translated.

## 1.1 What the REPL is

The REPL is an interactive front end for symmath. You type one mathematical
line at a time — with one exception: a line with an unclosed `(` or `[` is
continued on the next physical line under a `...` prompt (see Section 1.3). The program prints one result for that line, remembers a small
amount of session state (bindings, the last result, display settings, and a
short history), and waits for the next line. A line is either a mathematical
expression to evaluate, a binding such as `x = 3`, a function declaration
such as `y = function(x)`, or a session command such as `:help` or `:vars`.

That is the whole model. There is no script file to write first, no function
to import, and no mode in which you must switch between "defining" and
"evaluating": a bare line such as `diff(sin(x),x)` is evaluated immediately,
and a line such as `x = 3` both evaluates its right-hand side and records it
for later lines. The session is stateful, but only modestly so: bindings live
until you rebind them, clear them, or quit, and a new process always starts
fresh. Section 1.15 summarises exactly what survives what.

The banner printed at startup states the program's own description of itself:

```text
sm-ui 0.1 (rev a358a6d8) | nucleo C99 puro | catalogo confirmado: 174 funcs, 3 consts | digite ':help'
```

Read that as: interface version `0.1`, revision `a358a6d8`, a confirmed
catalogue of 174 functions and 3 constants, and an invitation to type
`:help`. The word "confirmado" (confirmed) is significant in the sense used
by `:help`: the catalogue is closed. Names outside it are not silently
accepted. Section 1.10 shows what happens when you try to go beyond it.

## 1.2 Starting it: stdin, the banner, and the prompt

Start the program and feed it lines on standard input. The smallest useful
session is:

```sh
printf '1+2\n' | timeout 10 ./build/ui/smu_adapter
```

Its output is:

```text
sm-ui 0.1 (rev a358a6d8) | nucleo C99 puro | catalogo confirmado: 174 funcs, 3 consts | digite ':help'

> 1+2[exato] 3

>
```

Three things are visible here, and they recur in every transcript in this
book.

1. **The banner is printed once, at startup**, followed by a blank line.
   It is printed before any input is read, whether or not any input arrives.
2. **The prompt is `> `** (a greater-than sign followed by a space). It is
   printed before each line. In a piped capture, the line that was fed on
   stdin appears immediately after the prompt, and the result is appended
   directly after the line — there is no space between `1+2` and `[exato]`.
   This joining is a property of the captured output, not a typo in this
   book. Transcripts below reproduce it faithfully.
3. **The result is followed by a blank line**, then the next prompt. When
   input runs out, a final prompt `> ` is printed and the process ends.

A final line without a trailing newline is still evaluated:

```sh
printf '1+2' | timeout 10 ./build/ui/smu_adapter
```

```text
sm-ui 0.1 (rev a358a6d8) | nucleo C99 puro | catalogo confirmado: 174 funcs, 3 consts | digite ':help'

> 1+2[exato] 3

```

Feeding the program no input at all is not an error, but it is not a session
either. The banner and a prompt are printed, and then the program explains
that it had nothing to work on:

```text
$ printf '' | timeout 10 ./build/ui/smu_adapter
sm-ui 0.1 (rev a358a6d8) | nucleo C99 puro | catalogo confirmado: 174 funcs, 3 consts | digite ':help'

> 
stdin sem dado e sem terminal: nada foi avaliado.
rode 'smu --doctor' para o diagnostico do ambiente de entrada.
```

The two Portuguese lines translate, for orientation only, to: "stdin without
data and without a terminal: nothing was evaluated" and "run 'smu --doctor'
for a diagnosis of the input environment". In practice this means: if you
see this message, the pipe was empty — check that your input actually
reached the program. Do not mistake it for a mathematical error; no line was
evaluated at all.

Empty lines and lines containing only spaces are also inert. Each one gets a
prompt and produces no result:

```text
> 
> 1+2[exato] 3

> 
```

Empty lines do not appear in the history either (see Section 1.5). They are
simply skipped.

### Ending a session

The session commands `:quit`, `quit`, `:exit`, and `exit` all end the
process. They print nothing beyond the prompt and the line itself:

```text
> :quit
```

and, in bare form,

```text
> quit
```

The process then exits; in the captures used for this chapter the exit
status was `0`. Anything after a quit line in the same pipe is not processed.
That is the normal way to finish a scripted session: put `:quit` last.

## 1.3 Reading a result

Every evaluated line produces output of the form

```text
> <your line>[exato] <result>
```

or, for approximate results,

```text
> <your line>[aproximado] <result>
```

The marker in square brackets is attached directly to the echoed line, with
no intervening space, and the result follows the marker on the same line.
`[exato]` means the result is presented as exact. `[aproximado]` means it is
an approximation. Section 1.12 explains the difference in detail, including
the `condicoes:` blocks that sometimes follow.

A few results carry an additional angle-bracket tag before the value, for
example `<closed>`, `<complete>`, `<machine-approximation>`, or `<direct>`.
The tag describes the kind of answer; it does not replace the
`[exato]`/`[aproximado]` marker, which still appears before it:

```text
> intg(1/x,x)[exato] <closed> log(abs(x)) + C
condicoes:
nonzero(x)

> numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16
```

Errors look different. They begin with `erro[...]`, give a column, and give a
message:

```text
> x := 5erro[sintaxe] coluna 3: unexpected character
> f(x)erro[nome-desconhecido] coluna 1: unknown user function 'f': declare it first with 'NAME = function(v)' (or pass dep/var to dsolve: 'dsolve(eq, y, x)')
```

The bracketed word names the family of problem — `sintaxe` (syntax),
`nome-desconhecido` (unknown name), `aridade` (arity), `tamanho` (size),
`delimitador` (unbalanced delimiter) —
and `coluna N` points at the character position in your line where the
problem was found, counting from 1. Errors do not end the session. The next
prompt appears, and you can continue. This tolerance matters: a REPL that
stopped at the first mistake would be nearly useless for exploration, and
this one does not.

An unclosed bracket or parenthesis is not an ordinary per-line error. The
prompt becomes `... ` (three dots and a space) and the next physical line is
joined to the previous one before evaluation:

```text
> (1+2... 
> )[exato] 3

> [[1,2],... 
> [3,4]][exato] list(list(1,2),list(3,4))

> sin(... 
> 1)[exato] sin(1)
```

If the input ends while a delimiter is still open, the error is in the
`delimitador` family:

```text
> (1+2... 
> erro[delimitador] coluna 1: end of input with '(' still open (input line 1, column 1)
```

Each physical line of a continued input is recorded separately in `:hist`:
after the two lines above, `:hist` shows `1) (1+2`, `2) )`, `3) :hist`.

One more notational point before we go further. In examples below,
`printf '...' | timeout 10 ./build/ui/smu_adapter` is abbreviated as the
transcript itself: the lines between the banner and the final prompt are the
input, in order, and everything else is what the program printed. Where a
transcript is long, the discussion after it refers to specific lines by
their input.

## 1.4 `:help`, `:version`, and `:banner`

### `:help`

`:help` prints the program's catalogue and its session-command summary. Here
it is in full, as captured:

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

Note the line "nao suportado: := , funcao abstrata f(x):=" at the end.
Section 1.10 returns to it with live examples. Also note that the help text
itself announces that colon forms and bare forms are equivalent — the next
section demonstrates that, command by command.

Extra text after `:help` is rejected:

```text
> :help extraerro[sintaxe] coluna 6: unexpected trailing text after 'help'
```

The same rule applies to other argument-free commands: `:banner on`, for
instance, is an error, as shown in Section 1.4.2. The program does not
guess what you meant.

### `:version`

`:version` prints a one-line version statement that is shorter than the
banner:

```text
> :versionsm-ui 0.1 (C99 core; engine via interface)
```

The bare form `version` gives exactly the same output. Use `:version` when
you want to record what you are running without the catalogue counts in the
banner; use `:banner` (below) when you want the full startup line again.

### `:banner`

`:banner` reprints the startup banner, on demand:

```text
> :bannersm-ui 0.1 (rev a358a6d8) | nucleo C99 puro | catalogo confirmado: 174 funcs, 3 consts | digite ':help'
```

It takes no argument. `:banner on`, `:banner off`, and `banner on` are all
rejected with `erro[sintaxe] coluna 8: unexpected trailing text` — there is
no banner on/off switch in this interface. The banner is printed at startup
and whenever you ask for it with `:banner`; nothing else toggles it.

## 1.5 Session commands: `:help`, `:vars`, `:hist`, `:clear`, `:quit`

The session commands are:

| Command | With colon | Bare | What it does |
|---|---|---|---|
| `help` | `:help` | `help` | Print the catalogue and session summary (Section 1.4.1). |
| `version` | `:version` | `version` | Print the one-line version statement (Section 1.4.2). |
| `vars` | `:vars` | `vars` | List the current session bindings (Section 1.6). |
| `hist` | `:hist` | `hist` | List the last eight input lines (this section). |
| `clear` | `:clear` | `clear` | Drop all bindings, including `_`, and emit a form feed (this section). |
| `quit` / `exit` | `:quit`, `:exit` | `quit`, `exit` | End the session (Section 1.2). |
| `banner` | `:banner` | `banner` | Reprint the startup banner (Section 1.4.3). |
| `format` | `:format` | `format` | Choose a display mode (Section 1.11). |
| `precision` | `:precision` | `precision` | Set or clear the session precision for `numv` (Section 1.12). |
| `width` | `:width` | `width` | Set the display width, 1–160 (Section 1.13). |
| `height` | `:height` | `height` | Set the display height, 1–32 (Section 1.13). |

Colon and bare forms are equivalent for every one of these. For example:

```text
> :versionsm-ui 0.1 (C99 core; engine via interface)

> versionsm-ui 0.1 (C99 core; engine via interface)

> :varssem bindings de sessao (use 'nome = expressao')

> varssem bindings de sessao (use 'nome = expressao')
```

The equivalence is exact, including for arguments:

```text
> :precision 10precision: solicitada=10 (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)

> format debug
> (1+x)*x[exato] mul(add(1,x),x)
```

(Section 1.11 explains `format debug`.)

The colon is what distinguishes a command from a symbol. A bare unknown word
is not an error — it is a free symbol, evaluated as itself:

```text
> frobnicate[exato] frobnicate
```

but the same word with a colon is looked up among session commands and
refused:

```text
> :frobnicateerro[sintaxe] coluna 1: unknown session command 'frobnicate' (try :help)
```

Keep that distinction in mind when debugging: `foo` and `:foo` are different
requests, and only the second is a command.

### `:hist` — the last eight lines

`:hist` lists recent input lines, numbered from `1`, oldest first. The
history is a ring of the **last eight** lines. It includes session commands
themselves — including the `:hist` line currently being reported — and it
includes lines that produced errors. It does not include empty lines:

```text
> 1+1[exato] 2

>
> 2+2[exato] 4

> :hist1) 1+1
2) 2+2
3) :hist
```

After more than eight lines, the oldest entries drop off:

```text
> 1[exato] 1
> 2[exato] 2
> 3[exato] 3
> 4[exato] 4
> 5[exato] 5
> 6[exato] 6
> 7[exato] 7
> 8[exato] 8
> 9[exato] 9
> 10[exato] 10
> :hist1) 4
2) 5
3) 6
4) 7
5) 8
6) 9
7) 10
8) :hist
```

The first `:hist` in a fresh session lists only itself:

```text
> :hist1) :hist
```

### `:clear` — drop the bindings, keep the history

`:clear` (and bare `clear`) removes all session bindings, including `_`. It
prints no confirmation text. In a terminal, the effect is to clear the
screen, because the program emits a form-feed character (`^L`, byte `0x0c`)
after the line. In a piped capture that character is invisible except as a
byte; the transcript is:

```text
> x=3[exato] 3

> :clear
> x[exato] x
```

After `:clear`, `x` is once again an ordinary free symbol, printed as `x`
rather than as `3`, and `:vars` shows only whatever has been evaluated since
the clear (here, `_ = x` from the line `x` itself):

```text
> x=3[exato] 3

> :clear

> x[exato] x

> :varsbindings de sessao:
  _ = x
```

What `:clear` does **not** do is just as important, and Section 1.15
demonstrates it: `:clear` does not clear the history, does not reset
`:format`, and does not reset `:precision`. It is a bindings reset, not a
session reset.

## 1.6 Bindings: `name = expr`

A binding is written with a single `=`:

```text
> x = 3[exato] 3

> x + 1[exato] 4

> :varsbindings de sessao:
  x = 3
  _ = (3) + 1
```

The right-hand side is evaluated in the current session, and the result is
printed with `[exato]` (or `[aproximado]`) just like a standalone line. Later
lines that mention `x` use the bound value. Bindings can be built on other
bindings:

```text
> x = 2[exato] 2

> y = x+3[exato] 5

> y[exato] 5

> :varsbindings de sessao:
  x = 2
  y = (2)+3
  _ = ((2)+3)
```

Two details are worth noticing in the `:vars` listing. First, `_` appears
here even though no binding for `_` was written: it is the last-result slot,
discussed in Section 1.7. Second, the stored form of `y` shows `(2)+3` —
the already-bound `x` has been replaced by its value `2` in the stored
expression, and `:vars` shows the stored form, not the text you typed.
Likewise `_ = ((2)+3)` records the expression that produced the last result,
with bindings substituted. If you want to know what the session *holds*,
`:vars` is the authority; if you want to know what you *typed*, use
`:hist`.

Rebinding a name replaces its previous value and does not create a second
entry:

```text
> x=1[exato] 1

> x=2[exato] 2

> x[exato] 2

> :varsbindings de sessao:
  x = 2
  _ = (2)
```

The order of `:vars` is the order in which names were first bound. A fresh
session with no bindings reports:

```text
> :varssem bindings de sessao (use 'nome = expressao')
```

Many names that belong to the program cannot be bound. Catalog functions,
constants, and session commands such as `pi`, `sin`, `e`, `I`, `sqrt`,
`det`, `help`, and `clear` are refused with `reserved name`:

```text
> pi=3erro[sintaxe] coluna 1: reserved name 'pi': cannot bind over catalog names or commands
> sin=3erro[sintaxe] coluna 1: reserved name 'sin': cannot bind over catalog names or commands
> e=3erro[sintaxe] coluna 1: reserved name 'e': cannot bind over catalog names or commands
> I=3erro[sintaxe] coluna 1: reserved name 'I': cannot bind over catalog names or commands
> sqrt=3erro[sintaxe] coluna 1: reserved name 'sqrt': cannot bind over catalog names or commands
> det=3erro[sintaxe] coluna 1: reserved name 'det': cannot bind over catalog names or commands
> help=3erro[sintaxe] coluna 1: reserved name 'help': cannot bind over catalog names or commands
> clear=3erro[sintaxe] coluna 1: reserved name 'clear': cannot bind over catalog names or commands
> _ = 5erro[sintaxe] coluna 1: '_' is reserved for the last-result slot (assigned automatically)
```

The last error is worth remembering: `_` is not a name you may assign. It
is assigned automatically — see the next section.

Not every catalog-looking name is reserved, however. In particular `i` and
`function` *can* be bound, even though `:help` lists `i` under
`constantes: pi e i`:

```text
> i=1[exato] 1

> i=5[exato] 5

> numv(i)[aproximado] <machine-approximation> 5.000000 ± 0.000001
condicoes:
metodo:folha_exata
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00

> function=7[exato] 7

> function(x)[exato] 7 * x
```

Binding `i` makes `i` an ordinary session value, so `numv(i)` then works.
Binding `function` makes it an ordinary value too, so `function(x)` is
implicit multiplication (`7 * x`), not a declaration — the declaration
form is `name = function(v)` (Section 1.9).

Malformed bindings are rejected without changing the session:

```text
> x =erro[sintaxe] coluna 4: assignment requires a right-hand side
> = 5erro[sintaxe] coluna 1: '=' alone: use '==' for equations
```

The second error distinguishes `=` (binding) from `==` (equation, as used in
`eq`/`solve` and in equivalence checks). A lone `=` with no name on its left
is neither.

### How many bindings?

The session holds at most **eight distinct named bindings**. Rebinding an
existing name is free, as just shown. Binding a ninth distinct name evaluates
the right-hand side and prints its result, but the binding is refused and
the name is *not* stored:

```text
> a1=1[exato] 1
> a2=2[exato] 2
> a3=3[exato] 3
> a4=4[exato] 4
> a5=5[exato] 5
> a6=6[exato] 6
> a7=7[exato] 7
> a8=8[exato] 8
> a9=9[exato] 9
erro[tamanho] coluna 1: too many session bindings (limit exceeded; use clear)

> :varsbindings de sessao:
  a1 = 1
  a2 = 2
  a3 = 3
  a4 = 4
  a5 = 5
  a6 = 6
  a7 = 7
  a8 = 8
```

The remedy given in the message is `:clear` (Section 1.5). Function
declarations (Section 1.9) count as bindings too, so they share the same
eight-slot limit.

## 1.7 The last result: `_`

The symbol `_` stands for the last result. Once a value has been produced,
you can refer to it in later lines:

```text
> 1+1[exato] 2

> _ * 2[exato] 4

> _[exato] 4
```

Before anything has been evaluated, `_` is an error:

```text
> _erro[nome-desconhecido] coluna 1: '_' has no value yet (nothing evaluated in this session)
```

Three subtleties govern `_`, and all three are easy to trip over.

**First, `_` is set by most lines, with a short list of exceptions.**
Ordinary expression lines set it: `1+1`, `x+1`, `pi`, `sqrt(2)`,
`sin(x)`, `x > 1`, and `eval(2+3)` all leave `_` holding their result.
Most named commands set `_` too, including `diff`, `simplify`, `expand`,
`intg`, `lim`, `eq`, `texp`, `treduce`, `cancel`, `factor`, `dsolve`,
`analyze_rational`, `recurrence`, `sum`, `product`, `gcd`, `det`,
`ndsolve`, and `roots_system` — for example, `diff(x^2,x)` leaves `_`
holding `2 * x`, as the next transcript shows. The exceptions are the
commands `solve`, `numv`, `list`, `taylor`, `map`, `apply`, `groebner`,
and `at`: they print a result yet leave `_` with its previous value — or,
if there is no previous value, still unset:

```text
> diff(x^2,x)[exato] 2 * x

> _[exato] 2 * x

> :varsbindings de sessao:
  _ = (2 * x)
```

By contrast, with `y = function(x)` declared first:

```text
> dsolve(D(y,x)+y==0,y)[exato] <constcoef> exp(-x) * C1

> _[exato] exp(-x) * C1

> analyze_rational(1/(x-1),x)[exato] list(list(pole,1,1,+infinity,-infinity),list(horizontal_asymptote,0))

> _[exato] list(list(pole,1,1,+infinity,-infinity),list(horizontal_asymptote,0))

> recurrence([1],[1])[exato] 1

> _[exato] 1
```

The `dsolve`, `analyze_rational`, and `recurrence` examples above are
in the majority: most named commands do set `_`. Only the eight
commands listed above — `solve`, `numv`, `list`, `taylor`, `map`,
`apply`, `groebner`, and `at` — do not. When a computation from one of
those eight matters for the next line, bind it explicitly with
`name = expr` instead, or repeat the expression; for the other commands,
`_` holds the result.

**Second, bindings and function declarations do not set `_` either.** After
`1+1`, binding `x = 5` leaves `_` at `2`:

```text
> 1+1[exato] 2

> x=5[exato] 5

> _[exato] 2
```

And in a fresh session, `x = 5` alone leaves `_` unset:

```text
> x=5[exato] 5

> _erro[nome-desconhecido] coluna 1: '_' has no value yet (nothing evaluated in this session)
```

**Third, `:vars` shows the stored expression for `_`, not just the value.**
After `x = 3`, `x+1`, `_ * 2`, `_`:

```text
> x=3[exato] 3

> x+1[exato] 4

> _ * 2[exato] 8

> _[exato] 8

> :varsbindings de sessao:
  x = 3
  _ = (((3)+1) * 2)
```

The listing records the chain of expressions that produced the last result,
with bindings substituted, exactly as Section 1.6 described for ordinary
bindings. If `_` has never been set, it does not appear in `:vars` at all.

`:clear` removes `_` along with the named bindings (Section 1.5). An error
line does not replace `_`: the previous value remains available.

## 1.8 Standalone lines and `eval`

A standalone line — an expression with no `=` binding and no colon command —
is evaluated immediately. That is the REPL's default behaviour:

```text
> diff(x^3,x)[exato] 3 * x^2

> eval(diff(x^3,x))[exato] 3 * x^2
```

`eval(e)` evaluates the single expression `e`. It is value-equivalent to a
standalone line, but not always the same printing: `eval(numv(pi))` prints
the short form without the `condicoes:` block that a standalone `numv(pi)`
prints, and `eval` always sets `_`, as `diff` alone now does too:

```text
> numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> eval(numv(pi))[aproximado] 3.141593 ± 0.000001

> eval(diff(x^2,x))[exato] 2 * x

> _[exato] 2 * x
```

It is useful when you want evaluation to be explicit,
or when the expression is nested inside something else. It looks up
bindings, just as a standalone line does:

```text
> x = 2+3[exato] 5

> x[exato] 5

> eval(x)[exato] 5
```

A bare `lhs == rhs` line, with no `eq`/`solve` wrapper, also decides
equivalence when it can. A decided line carries `<decidido>`; an
undecided one is printed back as the equation itself:

```text
> 1==1[exato] <decidido> verdadeiro

> 1==2[exato] <decidido> falso

> x==x[exato] <decidido> verdadeiro

> x==1[exato] x==1
```

`eval` takes exactly one argument, and it needs parentheses:

```text
> eval()erro[sintaxe] coluna 5: empty argument in call
> eval(2+3,4)erro[aridade] coluna 5: wrong number of arguments for this command
> evalerro[aridade] coluna 1: command used without parentheses (needs arguments)
>  eval(2)[exato] 2
```

Nested `eval` is refused:

```text
> eval(eval(2+3))recusado: entrada invalida para esta operacao
```

The word `recusado` (refused) appears instead of a result marker. Treat it as
an error message in prose form: the operation was not performed. The
session continues normally afterwards.

## 1.9 Declaring functions: `y = function(x)`

A dependent variable — a function of one variable, in the sense needed by
`dsolve` and `D` — is declared with the `function` form:

```text
> y = function(x)declared: y = function(x)

> y[exato] y

> :varsbindings de sessao:
  y = function(x)
  _ = y
```

The response `declared: y = function(x)` is not a `[exato]` result; it is a
confirmation that a declaration was recorded. The declaration itself does
not set `_`. Afterwards, `y` is a symbolic dependent variable: `y` prints as
`y`, and `y(x)` — applying it to its declared variable — prints as `y` too:

```text
> y = function(x)declared: y = function(x)

> y(x)[exato] y
```

Applying it to anything else is an error:

```text
> y = function(x)declared: y = function(x)

> y(2)erro[sintaxe] coluna 1: function application must match its declaration ('name = function(v)': only the declared variable is accepted)
```

A declaration is what makes differential equations over `y` meaningful:

```text
> y = function(x)declared: y = function(x)

> dsolve(D(y(x),x)+1==0,y)[exato] <direct> -x + C1
```

The same form works with a different variable name and a different
dependent variable, and a value binding can be replaced by a declaration
(and the declaration appears in `:vars` in place of the value):

```text
> k = 3[exato] 3

> k = function(t)declared: k = function(t)

> k[exato] k

> :varsbindings de sessao:
  k = function(t)
  _ = k
```

(Note that `k` alone now sets `_`, because it is an ordinary expression line
evaluating to the symbol `k`; the declaration line itself did not.)

The declaration form is strict. It takes exactly one variable:

```text
> y = function()erro[aridade] coluna 10: function call needs at least one argument
> y = function(x,z)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products
```

Spacing is not fully normalised. `y=function( x )` gives the normalised
confirmation `declared: y = function(x)`, but `:vars` preserves the inner
spacing as typed, showing `y = function( x )`. Catalog names remain
reserved, as with ordinary bindings (with the same `i`/`function` exceptions
as Section 1.6):

```text
> sin = function(x)erro[sintaxe] coluna 1: reserved name 'sin': cannot bind over catalog names or commands
```

And a function that has not been declared cannot be used:

```text
> f(x)erro[nome-desconhecido] coluna 1: unknown user function 'f': declare it first with 'NAME = function(v)' (or pass dep/var to dsolve: 'dsolve(eq, y, x)')
```

The error message itself gives the remedy. Declare first with
`NAME = function(v)`.

## 1.10 What is not supported: `:=` and abstract functions

The help text states it plainly: `nao suportado: := , funcao abstrata
f(x):=`. Two kinds of input are excluded, and both fail — but they fail
* differently*, which is worth seeing.

A `:=` after a plain name fails at the `:` character itself:

```text
> x := 5erro[sintaxe] coluna 3: unexpected character
> g := 1erro[sintaxe] coluna 3: unexpected character
```

A `:=` after a call fails earlier, at the function name, because the name
has never been declared — the parser reaches `f(x)` before it ever gets to
`:=`:

```text
> f(x) := x^2erro[nome-desconhecido] coluna 1: unknown user function 'f': declare it first with 'NAME = function(v)' (or pass dep/var to dsolve: 'dsolve(eq, y, x)')
> f(x):=x^2erro[nome-desconhecido] coluna 1: unknown user function 'f': declare it first with 'NAME = function(v)' (or pass dep/var to dsolve: 'dsolve(eq, y, x)')
```

There is no abstract-function syntax `f(x) := ...` in this REPL. If you want
a function-like object, the only declaration form is Section 1.9's
`y = function(x)`, and it declares a dependent variable, not a rule to be
substituted. If you want a value, use `name = expr`. Do not reach for `:=`
in either case; it is not a synonym for `=`, and the error you get will
depend on what precedes it.

For completeness: there is no comment syntax. A line beginning with `#`
is parsed as an expression and rejected:

```text
> # commenterro[sintaxe] coluna 1: unexpected character
```

Annotation belongs in the conversation around the REPL, not in its input
lines.

## 1.11 Display format: `:format`

`:format` chooses how results are printed. The modes are:

| Mode | Behaviour in the captures for this chapter |
|---|---|
| `linear` | The default one-line form: `x^2 + 2 * x + 1`. |
| `2d` | Printed the same one-line form as `linear` for every example captured here (fractions, square roots, lists, `det`). |
| `pretty` | Printed the same one-line form as `linear` for every example captured here. |
| `canonical` | Prefix-tree form for composite arithmetic operations: `add(add(pow(x,2),mul(2,x)),1)`. Literals, symbols, calls, and lists keep their usual form (see below). |
| `standard` | Alias of `linear`. |
| `debug` | Alias of `canonical`. |

A successful `:format` change prints **nothing** beyond the prompt and the
line itself; the next prompt follows immediately, and you see the effect on
the next result. For example, in `linear`:

```text
> :format linear
> x^2+2*x+1[exato] x^2 + 2 * x + 1
```

and in `canonical`:

```text
> :format canonical
> x^2+2*x+1[exato] add(add(pow(x,2),mul(2,x)),1)
```

The same contrast shows for a nested expression:

```text
> :format canonical
> (1+x)*x[exato] mul(add(1,x),x)

> :format pretty
> (1+x)*x[exato] (1 + x) * x
```

and with `debug`, the alias of `canonical`:

```text
> format debug
> (1+x)*x[exato] mul(add(1,x),x)
```

Two honesty notes about `2d` and `pretty`. In every session captured for
this chapter — `1/2`, `sqrt(2)+1/3`, `[[1,2],[3,4]]`, `det([[1,2],[3,4]])` —
`2d` and `pretty` printed byte-for-byte the same one-line output as
`linear`. Do not expect a two-dimensional rendering from the examples in
this book; the mode is accepted and recorded, but the piped output shown
here is one-dimensional. The modes that visibly change the captured output
are `canonical`/`debug` (prefix tree) versus everything else (infix line).

`canonical` is *not* the fully parenthesised prefix-tree form for every
output. Only composite arithmetic operations are rendered as prefix trees;
literals, symbols, calls, and lists keep their usual form:

```text
> :format canonical
> 1/2[exato] 1/2

> pi[exato] pi

> sin(x)[exato] sin(x)

> [[1,2],[3,4]][exato] list(list(1,2),list(3,4))

> det([[1,2],[3,4]])[exato] -2

> (1+x)*x[exato] mul(add(1,x),x)
```

Invalid modes are rejected, and a rejected mode leaves the previous setting
in force:

```text
> :formaterro[sintaxe] coluna 7: format expects 'linear', '2d', 'pretty', 'canonical', 'standard' (alias de linear) or 'debug' (alias de canonical)
> :format boguserro[sintaxe] coluna 8: format expects 'linear', '2d', 'pretty', 'canonical', 'standard' (alias de linear) or 'debug' (alias de canonical)
```

The error message itself lists the accepted modes and the two aliases — it
is the most reliable reference when in doubt. As with other session
settings, `:format` survives `:clear` (Section 1.15).

## 1.12 Precision: `:precision`

`:precision` sets a session precision used by `numv` when the call does not
state its own number of digits:

```text
> :precision 10precision: solicitada=10 (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)

> numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=10;fonte:session;efetiva=10
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16
```

The confirmation message is Portuguese and says, in substance: the requested
precision is 10; `numv` calls without explicit digits will use this value,
labelled `fonte:session` (source: session). The `condicoes:` block on the
result repeats the request with its source and the precision actually used
(`efetiva`). Two limits apply:

* The session precision must be an integer in **1..1000000**, or the word
  `off`:

  ```text
  > :precision 0erro[sintaxe] coluna 11: precision expects integer 1..1000000 or 'off'
  > :precision 1precision: solicitada=1 (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)
  > :precision 1000001erro[sintaxe] coluna 11: precision expects integer 1..1000000 or 'off'
  > :precision abcerro[sintaxe] coluna 11: precision expects integer 1..1000000 or 'off'
  ```

* The *effective* precision is capped by the machine computation, at 15
  digits in the captures. Asking for 30 gives:

  ```text
  > :precision 30precision: solicitada=30 (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)

  > numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
  condicoes:
  metodo:machin_leibniz
    precisao:solicitada=30;fonte:session;efetiva=15
    arredondamento:ieee754-round-nearest
    erro_acotado:max=1.2e-16
  ```

  The requested value is recorded faithfully (`solicitada=30`), but the
  effective value (`efetiva=15`) is what the arithmetic could deliver.

Re-setting `:precision` replaces the previous value, however short
the new one is, and `:precision off` clears the session setting:

```text
> :precision 12345precision: solicitada=12345 (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)

> :precision 6precision: solicitada=6 (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)

> numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=6;fonte:session;efetiva=6
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16
```

An explicit digit count in the `numv` call overrides the session setting and
is labelled `fonte:explicita`:

```text
> :precision 10precision: solicitada=10 (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)

> numv(pi, 20)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=20;fonte:explicita;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=10;fonte:session;efetiva=10
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16
```

`:precision off` returns to the machine default, which the program reports
as `solicitada=16;efetiva=15`, with no `fonte` field:

```text
> :precision offprecision: off (volta a precisao de trabalho da maquina)

> numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16
```

It is important to see what `:precision` does *not* do. It does not change
the printing of ordinary exact results. With `:precision 10` in force,
`1/3` still prints as `[exato] 1/3`. Precision governs `numv`'s
approximation request only; exact arithmetic remains exact.

## 1.13 `:width` and `:height`

`:width` and `:height` accept an integer and print no acknowledgement on
success — the next prompt follows immediately:

```text
> :width 40
> :height 10
```

The accepted ranges, determined by probing the boundary values, are
**1–160 for `:width`** and **1–32 for `:height`**:

```text
> :width 160
> :width 161erro[sintaxe] coluna 7: width expects integer 1..max
> :width 0erro[sintaxe] coluna 7: width expects integer 1..max
> :height 32
> :height 33erro[sintaxe] coluna 8: height expects integer 1..max
> :height 0erro[sintaxe] coluna 8: height expects integer 1..max
```

(Each error follows its own prompt in a live transcript; they are grouped
here for brevity.) Non-integers are rejected with the same message.

In the piped sessions captured for this chapter, setting `:width` or
`:height` produced no visible change in the printed form of results — for
example, a long polynomial printed identically with `:width 20` and with the
default. The settings are accepted and stored, and the ranges above are
what the program enforces, but a reader working through this chapter should
not expect width or height to rewrap a piped transcript. Their observable
behaviour in this book is the acceptance range and the error message.

## 1.14 Exact versus approximate: `[exato]`, `[aproximado]`, and `condicoes:`

The square-bracket marker is the first thing to check in any result.

### `[exato]`

An exact result is presented symbolically, in terms of the input's own
objects — rationals, roots, `pi`, and symbols — rather than as a decimal:

```text
> 1/3[exato] 1/3

> 0.123[exato] 0.123

> sqrt(2)[exato] 2^(1/2)

> pi[exato] pi

> 0.1+0.2[exato] 0.3
```

Note in particular that decimal input is handled exactly rather than as a
binary floating-point value: `0.1+0.2` is exactly `3/10`, not
`0.30000000000000004`. Exactness here means the result is a mathematical
object, not a floating-point approximation wearing a decimal costume.

### `[aproximado]`

An approximate result is produced by `numv` (and by operations that must
produce a machine value). The marker is `[aproximado]`. A real `numv`
result carries no `~` prefix; it is a six-decimal value with an explicit
tolerance, `± 0.000001` (for example, `3.141593 ± 0.000001`):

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

> numv(sqrt(2))[aproximado] 1.414214 ± 0.000001
```

The last line shows that not every approximate result carries a
`<machine-approximation>` tag; the `[aproximado]` marker and the explicit
`± 0.000001` tolerance are the constant signals for real values. The `~`
prefix is still used for complex `numv` results (for example,
`~0.000000+~1.000000I`).

### `condicoes:` blocks

Some results are followed by a `condicoes:` block — "conditions" in
Portuguese — that records how the result was obtained or what it depends on.
The block is indented, one field per line, and appears after the result
line, before the blank line and the next prompt. For a `numv` result it
records the method, the requested and effective precision, the rounding
rule, and a bound on the error:

```text
> numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16
```

Different values use different methods — `series_fatorial` for `e`,
`produto_valores_parciais` for `1/3` — and the `precisao:` line gains a
`fonte:` field when the precision came from a session setting or an
explicit argument (Section 1.12).

Exact results can carry conditions too. An antiderivative is exact, but it
is only valid where the integrand is defined:

```text
> intg(1/x,x)[exato] <closed> log(abs(x)) + C
condicoes:
nonzero(x)
```

The condition `nonzero(x)` states the domain restriction that makes
`log(abs(x))` a correct antiderivative of `1/x`.

Not every result has a `condicoes:` block. `intg(exp(x),x,0,1)` is exact
and complete, with no conditions to state:

```text
> intg(exp(x),x,0,1)[exato] <closed> -1 + e
```

and `numv(sqrt(2))`, shown above, is approximate without a block. The rule
is not "approximate implies conditions" or "exact implies conditions"; the
block appears when there is something to record — a method and error bound
for a numerical value, a domain condition for a closed form. Read the
marker first, then read the block if one is present, and treat the block as
part of the answer rather than as commentary.

## 1.15 Session state: what persists, and what `:clear` forgets

Session state is small, but it is real. The table below summarises what each
piece of state does across the operations you will actually use.

| State | Set by | Survives `:clear`? | Survives `:quit`? |
|---|---|---|---|
| Named bindings (`x = 3`) | `name = expr`, `name = function(v)` | No — cleared | No (new process) |
| Last result `_` | Ordinary expression lines and most named commands (Section 1.7) | No — cleared | No |
| Display format | `:format` | Yes | No |
| Session precision | `:precision` | Yes | No |
| History (last 8 lines) | Every non-empty input line | Yes — not cleared | No |

The "survives `:clear`" column is demonstrated, not asserted. Precision
survives:

```text
> :precision 10precision: solicitada=10 (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)

> x=3[exato] 3

> :clear

> :varssem bindings de sessao (use 'nome = expressao')

> numv(pi)[aproximado] <machine-approximation> 3.141593 ± 0.000001
condicoes:
metodo:machin_leibniz
  precisao:solicitada=10;fonte:session;efetiva=10
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16
```

Format survives, and bindings do not:

```text
> :format canonical
> (1+x)*x[exato] mul(add(1,x),x)

> :clear
> (1+x)*x[exato] mul(add(1,x),x)
```

And history survives:

```text
> x=3[exato] 3

> :clear
> :hist1) x=3
2) :clear
3) :hist
```

So `:clear` is a bindings reset only. If you want a genuinely fresh
session — fresh format, fresh precision, fresh history — quit and start the
program again. A new process always begins with the banner, the default
format, no session precision, no bindings, and no history.

## 1.16 A first complete session

Put the pieces together. The session below uses bindings, `_`, `eval`,
a function declaration, `:vars`, `:hist`, a format change, and `:precision`
in one continuous run:

```text
sm-ui 0.1 (rev a358a6d8) | nucleo C99 puro | catalogo confirmado: 174 funcs, 3 consts | digite ':help'

> x = 3[exato] 3

> x + 1[exato] 4

> _ * 2[exato] 8

> _[exato] 8

> :varsbindings de sessao:
  x = 3
  _ = (((3) + 1) * 2)

> y = function(x)declared: y = function(x)

> dsolve(D(y(x),x)+1==0,y)[exato] <direct> -x + C1

> eval(2+3)[exato] 5

> :format canonical
> (1+x)*x[exato] 12

> :precision 10precision: solicitada=10 (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)

> numv(pi)[aproximado] <machine-approximation> ~3.141593
condicoes:
metodo:machin_leibniz
  precisao:solicitada=10;fonte:session;efetiva=10
  arredondamento:ieee754-round-nearest
  erro_acotado:max=1.2e-16

> :hist1) y = function(x)
2) dsolve(D(y(x),x)+1==0,y)
3) eval(2+3)
4) :format canonical
5) (1+x)*x
6) :precision 10
7) numv(pi)
8) :hist

> :quit
```

Read it once as mathematics and once as interface. As mathematics: `x` is
bound to `3`, so `x+1` is `4`, and `_` carries `4` into `_ * 2` and then
`8`. A dependent variable `y` is declared, and its equation `y' + 1 = 0` is
solved. `eval(2+3)` is `5`. The last two lines show the two display
controls in action: a session precision propagating into `numv(pi)`'s
conditions block, and — with a catch — `canonical` rendering. The
`canonical` line prints `12`, not `mul(add(1,x),x)`, because `x` is still
bound to `3` from the top of this session; to see the prefix-tree form
here, first clear or rebind `x` (Section 1.11 used an unbound `x`).

As interface: notice that
`:vars` shows the *stored* forms, `:hist` shows only the last eight lines
(the ring has filled, so the first five lines of the session have dropped
off), and `:quit` ends the process with nothing further printed.

## 1.17 Quick reference and common pitfalls

**Starting.** `printf '...' | timeout 10 ./build/ui/smu_adapter`. Banner
once at startup, then `> ` before each line. Empty stdin prints the
"stdin sem dado" diagnostic and evaluates nothing. End with `:quit` (or
`quit`, `:exit`, `exit`).

**Session commands.** Colon and bare forms are equivalent:
`help`/`version`/`vars`/`hist`/`clear`/`quit`/`exit`/`banner`/`format`/
`precision`/`width`/`height`. A bare unknown word is a symbol; a coloned
unknown word is an error.

**Bindings.** `name = expr` evaluates and stores; rebind to replace;
eight distinct names maximum; many catalog names and `_` are reserved
(`i` and `function` are exceptions — Section 1.6);
`name = function(v)` declares a dependent variable of exactly one variable.
`:=` is not supported, in either `x := 5` or `f(x) := ...` form.

**Last result.** `_` is set by ordinary expression lines and by most
named commands, including `diff`, `simplify`, `expand`, `intg`, `lim`,
`eq`, `texp`, `treduce`, `cancel`, `factor`, `dsolve`, `analyze_rational`,
`recurrence`, `sum`, `product`, `gcd`, `det`, `ndsolve`, and
`roots_system`. Only `solve`, `numv`, `list`, `taylor`, `map`, and
`at` leave `_` unchanged (`apply`/`groebner` do set it on success),
and bindings and declarations do not set `_` either. Bind explicitly if a value from one of those
exceptions needs to survive to the next line.

**Evaluation.** A standalone line evaluates immediately. `eval(e)` takes
exactly one parenthesised argument, always sets `_`, and may drop a
`condicoes:` block (Section 1.8). `eval(eval(...))` is refused. A bare
`lhs == rhs` line decides equivalence when it can.

**Display.** `:format` accepts `linear`, `2d`, `pretty`, `canonical`,
`standard` (alias of `linear`), and `debug` (alias of `canonical`); only
`canonical`/`debug` visibly changed the piped output captured here.
`:precision` accepts 1–1000000 or `off` and governs `numv` without explicit
digits only. `:width` is 1–160, `:height` is 1–32. All three settings
survive `:clear`. A shorter `:precision` replaces a longer one — see
Section 1.12.

**Reading results.** `[exato]` is exact and symbolic; `[aproximado]` is a
machine approximation — for real `numv` values, a six-decimal result with
explicit `± 0.000001` tolerance and no `~` prefix (complex `numv` results
still use `~`). A following `condicoes:` block
records method, precision, rounding, error bound, or domain conditions —
read it as part of the answer. Errors are `erro[...] coluna N: ...` and do
not end the session.

With this chapter, you know enough to start a session, bind names, declare
a dependent variable, read exact and approximate answers, and control how
they are printed. The remaining chapters build the mathematical vocabulary
on top of these mechanics; nothing in them requires a different way of
driving the REPL.
