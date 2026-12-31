# Chapter 15 — Lists and Functional Programming

> *The symmath REPL (`smu_adapter`) — REPL syntax only. Every example in
> this chapter was captured by running the existing binary
> (`printf '...' | timeout 10 ./build/ui/smu_adapter`); nothing was built
> and no C++ API is used anywhere in this chapter.*

---

A list in this REPL is printed in one shape only:

```text
list(1,2,3)
```

That printed shape is a *consequence*, not a promise about the input.
There are two ways to write a list by hand, and they are not
interchangeable. The bracket form `[1,2,3]` is a genuine expression:
it can appear inside `map`, `apply`, `grad`, `solve`, `part`, a
binding, and almost anywhere else a value can appear. The command
form `list(1,2,3)` is a top-level command, and it works on a line
by itself — but put it inside another command and, in most places,
the engine refuses it or does not recognise it at all. Getting
that distinction straight is most of this chapter.

Around the two spellings sit four commands that treat lists as
data rather than as notation:

- **`map(f,[e1,...])`** applies one head to each element, in
  order, at depth one: catalogued function heads wrap
  structurally, while expression-operation heads (`simplify`,
  `expand`, `numv`, `norm`, `first`, `last`, `min`, `max`, and
  `part` with an extra index) evaluate per element.
- **`apply(g,[a1,...])`** replaces a head: it builds `g(a1,...)`
  from the list. Custom heads are allowed; `map` rejects
  custom/user heads (though it accepts expression-operation
  heads as well as catalogued function heads).
- **`at(expr, rules)`** substitutes the values of a `solve` result
  — one rule at a time — into an expression, and returns a list
  with one value per rule.
- **`part(value, Index)`** selects the `Index`-th element of a
  list, counting from 1. Nested lists need nested `part` calls;
  there is no path syntax.

Lists also appear wherever the engine *answers* in a list shape:
`grad` and `jac` return lists, `analyze_rational` returns a list
of lists, `solve` returns a list of rules when its answer is bound
or wrapped in `eval` (on its own line it prints the numbered
`<complete> resultados:` form in every `:format` mode), and an
unevaluated `sum` or `product` prints its
dummy variable and bounds bundled as `list(k,1,n)`. Chapter 12
already used lists as matrices and vectors; this chapter is about
the list itself — how it is written, how it is transformed, how
it is indexed, and how it refuses to be treated like a scalar.

Six traps are worth stating before anything else, because each
one costs a reader ten minutes if met unannounced:

1. **`list(...)` is not a subexpression.** `list(1,2)` on its own
   line is `list(1,2)`; `L = list(1,2)`, `map(sin,list(1,2))`,
   `eval(list(1,2))`, and `simplify(list(1,2))` all fail
   (§15.1.4). The bracket form `[1,2]` is the one that travels
   inside other commands.
2. **An empty list cannot be typed.** `[]` is a syntax error and
   `list()` is a syntax error too. There is no empty list in
   this syntax, so `map(f,[])` and `apply(f,[])` fail before any
   mathematics is attempted (§15.1.3, §15.3.5, §15.4.4).
3. **Operators compute elementwise on lists.** `[1,2] + [3,4]` is
   `list(4,6)`, `[1,2] - [3,4]` is `list(-2,-2)`, `[1,2]/[3,4]` is
   `list(1/3,1/2)` and `[1,2]^2` is `list(1,4)`, with a scalar
   broadcasting over the list (`2*[1,2,3]` stays as a symbolic
   product, by the owner's instruction; `[1,2]/2` computes).
   Lengths must match, or the refusal is named
   (`add_list_length_mismatch`). `*` between two lists still
   refuses in favour of `dot`/`matmul` (§15.7).
4. **`map` evaluates expression-op heads, wraps catalog heads.**
   `map(norm,[[3,4],[6,8]])` is `list(5,10)` and
   `map(part,[[1,2,3],[4,5,6]],2)` is `list(2,5)` — expression
   ops (`norm`, `simplify`, `expand`, `numv`, `first`, `last`,
   `min`, `max`, `part`, `vsub`, `vadd`) evaluate per element.
   Catalog heads stay structural: `map(exp,[0,1])` is
   `list(exp(0),exp(1))`, not `list(1,e)` (§15.3.3, §15.4.3).
5. **`at` applies one rule at a time.** A system solution such
   as `solve([x+y==3,x-y==1],[x,y])` is a *nested* list,
   `list(list((x==2),(y==1)))`, and `at` refuses it. A flat
   manual list `[(x==1),(y==2)]` is treated as two separate
   single-rule substitutions, not as one simultaneous one
   (§15.5.3).
6. **`first`, `last`, `min`, `max`, `argmin`, `argmax` select
   from lists.** `first([1,2,3])` is `1`, `last([1,2,3])` is `3`,
   `min([3,1,2])` is `1` (variadic `min(3,1,2)` too), and
   `argmin([3,1,2])` is the 1-based index `2` — the index of the
   extremum, which is how a nearest point is located (§15.7).

The banner is the one you have seen in every previous chapter:

```text
sm-ui 0.1 (rev a358a6d8) | nucleo C99 puro | catalogo confirmado: 174 funcs, 3 consts | digite ':help'

> [1,2,3][exato] list(1,2,3)

>
```

The `:help` text names the whole list family in one line:

```text
  listas:     list(a,b,..) map(f,[e1,..]) apply(g,[a1,..])  (docs/list_map_apply.md)
```

Read that line as the table of contents. It lists `list`, `map`,
and `apply` — but not `at` or `part`, both of which are list
commands in this chapter's sense and both of which are documented
elsewhere (Chapter 8 for `at`, Chapter 3 §3.15 for `part` on
expressions). The rest of this chapter is the evidence behind
those five lines.

## 15.1 Two ways to write a list

### 15.1.1 The bracket literal

A bracket literal is an expression. It folds, it binds, it goes
inside other commands, and it is the only list form that does
all of those things:

```text
> [1,2,3][exato] list(1,2,3)

> [a,b,x][exato] list(a,b,x)

> [1][exato] list(1)

> [x][exato] list(x)

> [1+2,3*4][exato] list(3,12)

> [sin(x),cos(x)][exato] list(sin(x),cos(x))

> [1/2,0.5,pi,e][exato] list(1/2,1/2,pi,e)

> [exp(0),exp(1)][exato] list(1,e)

> [x+1,2][exato] list(x + 1,2)

> [-1,-2][exato] list(-1,-2)
```

`[1+2,3*4]` folds to `list(3,12)` and `[exp(0),exp(1)]` folds
to `list(1,e)`: as a bare line, a bracket list is evaluated
element by element, with the same folding as any other
expression. `[1/2,0.5]` becomes `list(1/2,1/2)` because decimals
are exact rationals (§2). Symbols stay symbolic: `[x+1,2]` is
`list(x + 1,2)`.

A bracket list can be bound, and the binding then behaves like
any other list:

```text
> L = [1,2,3][exato] list(1,2,3)

> L[exato] list(1,2,3)

> M = [[1,2],[3,4]][exato] list(list(1,2),list(3,4))

> M[exato] list(list(1,2),list(3,4))

> part(L,2)[exato] 2
```

Bracket lists have a hard size limit of sixteen items:

```text
> [1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16][exato] list(1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16)

> [1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17]erro[tamanho] coluna 1: too many list items (limit exceeded)
```

The seventeenth item is a size error, not a refusal of the
seventeenth value — the whole line fails. The same limit shows
up inside `map`, with the column pointing at the bracket:

```text
> map(sin,[1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17])erro[tamanho] coluna 5: too many list items (limit exceeded)
```

Sixteen items are fine in `map` too; the limit is on the bracket
list itself, wherever it appears.

**Commas are required.** Inside brackets, juxtaposition is
multiplication, not separation:

```text
> [1 2][exato] list(2)

> [1 2 3][exato] list(6)

> [10 20][exato] list(200)

> [x y][exato] list(x * y)

> [x y z][exato] list(x * y * z)
```

`[1 2]` is one element, the product `1*2`; `[10 20]` is one
element, `200`. A list written with spaces and no commas is a
list of one thing. This is the same implicit multiplication you
meet in ordinary expressions, and it applies inside brackets
exactly as it does outside them.

### 15.1.2 The `list(...)` command

`list(a,b,...)` on its own line builds a list the way a bracket
literal does — but it does not fold its arguments:

```text
> list(1,2,3)[exato] list(1,2,3)

> list(a,b,x)[exato] list(a,b,x)

> list(1)[exato] list(1)

> list(1+2,3*4)[exato] list(1 + 2,3 * 4)

> list(2+3,4)[exato] list(2 + 3,4)

> list(2*3,4)[exato] list(2 * 3,4)

> list(sin(x),cos(x))[exato] list(sin(x),cos(x))

> list(1/2,2/3)[exato] list(1/2,2/3)

> list(0.5,1.5)[exato] list(1/2,3/2)

> list(1/2,0.5,pi,e)[exato] list(1/2,1/2,pi,e)

> list(-1,-2)[exato] list(-1,-2)
```

Compare the first two blocks: `[1+2,3*4]` folds to `list(3,12)`,
while `list(1+2,3*4)` comes back as `list(1 + 2,3 * 4)`. The
`list(...)` command preserves its arguments as written — it is
a constructor, not an evaluation. Fractions keep their fraction
spelling (`1/2` stays `1/2`, `2/3` stays `2/3`, `0.5` becomes
`1/2`), but `2+3` is not added and `2*3` is not multiplied. If you need the folded list, use brackets; if you
need the arguments preserved, use `list(...)` — and only on its
own line, for the reasons in §15.1.4.

A bare `list(...)` line takes at most eight arguments:

```text
> list(1,2,3,4,5,6,7,8)[exato] list(1,2,3,4,5,6,7,8)

> list(1,2,3,4,5,6,7,8,9)erro[tamanho] coluna 21: too many arguments in call
```

Eight is the observed maximum for a bare `list(...)` line; the
error column points at the ninth argument. This is a different
limit from the bracket limit of sixteen, and it applies to the
`list(...)` call as such. (Inside `eq`, which parses its
operands itself, a `list(...)` with nine arguments was accepted
in the probes of §15.1.4 — do not generalise the eight from
one context to the other.)

### 15.1.3 The empty list, and malformed lists

There is no empty list in this syntax. Both spellings fail,
before any mathematics:

```text
> list()erro[sintaxe] coluna 5: empty argument in call

> []erro[sintaxe] coluna 2: empty list not allowed

> [ ]erro[sintaxe] coluna 3: empty list not allowed

> list(,)erro[sintaxe] coluna 5: empty argument in call

> [1,]erro[sintaxe] coluna 4: unexpected token

> list(1,,2)erro[sintaxe] coluna 7: empty argument in call

> [1;2]erro[sintaxe] coluna 3: unexpected character
```

The consequence for the functional commands is direct:
`map(sin,[])` and `apply(f,[])` are syntax errors at the
bracket, not refusals with a named reason (§§15.3.5, 15.4.4).
There is no "map over nothing returns nothing" case to
document, because the input cannot be typed. Similarly
`part([],1)` fails at the bracket. The engine has no empty
list to reason about; every list it can print has at least one
element.

### 15.1.4 `list(...)` as input versus bracket form

This is the most important practical distinction in the
chapter. `list(...)` works as a whole line and fails almost
everywhere else. The failures fall into two kinds: the
unknown-function error (the parser does not recognise `list`
as a function at all in that position) and the bare refusal
(the command recognised the shape but would not accept it).

```text
> L = list(1,2)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'last'?

> L[exato] L

> x = list(1,2)erro[nome-desconhecido] coluna 1: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'last'?

> map(sin,list(1,2))recusado: entrada invalida para esta operacao

> apply(f,list(a,b))recusado: entrada invalida para esta operacao <apply_fn_target_not_a_list>

> simplify(list(1+2,3))recusado: entrada invalida para esta operacao

> diff(list(x,x),x)recusado: entrada invalida para esta operacao

> eval(list(1,2))recusado: entrada invalida para esta operacao

> list(1,2)+0erro[sintaxe] coluna 10: trailing input after call

> list(1,2,3) + 0erro[sintaxe] coluna 12: trailing input after call
```

The last two lines matter as much as the refusals: a bare
`list(...)` line cannot even be continued with `+ 0`. The
command consumes the whole line; there is no expression left
to add to. Contrast the bracket form, which is an expression
and can be continued, multiplied, or bound (§15.7).

The same `list(...)` inside `eq` is the exception that proves
the rule — `eq` parses its operands in its own way and
accepts both spellings:

```text
> eq(list(1,2),list(1,2))[exato] <decidido> verdadeiro

> eq(list(1,2),[1,2])[exato] <decidido> verdadeiro

> eq([1,2],[1,2])[exato] <decidido> verdadeiro

> eq(list(1,2,3,4,5,6,7,8),[1,2,3,4,5,6,7,8])[exato] <decidido> verdadeiro

> eq(list(1,2,3,4,5,6,7,8,9),[1,2,3,4,5,6,7,8,9])[exato] <decidido> verdadeiro
```

But even in `eq`, `list(...)` does not fold, and `eq` does
not fold bracket elements either. The two spellings are
compared as written, after fraction normalisation:

```text
> eq(list(2+3,4),[5,4])[exato] <decidido> verdadeiro

> eq(list(2+3,4),list(2+3,4))[exato] <decidido> verdadeiro

> eq([2+3,4],list(2+3,4))[exato] <decidido> verdadeiro

> eq(list(1/2,2/3),[1/2,2/3])[exato] <decidido> verdadeiro

> eq([2+3],[5])[exato] <decidido> verdadeiro

> eq(list(1,2),list(1,2,3))[exato] list(1,2)==list(1,2,3)
```

`eq(list(2+3,4), list(2+3,4))` is true because both sides
preserve `2+3` identically. `eq([2+3,4], list(2+3,4))` is
also true — both sides end up carrying `2+3` as written.
But `eq(list(2+3,4), [5,4])` is undecided, and so is
`eq([2+3], [5])`: a preserved `2+3` and a folded `5` are
not decided equal by `eq` when they sit inside lists. The
lesson is narrow and worth keeping: **inside `eq`, list
elements are compared as written, not as values.** To decide
an arithmetic fact about a list, fold the list first — as a
bare bracket line, or with `eval` (§15.8) — and compare the
folded forms.

Every other command that takes a list takes the bracket
form:

```text
> grad(x^2+y^2,[x,y])[exato] list(2 * x,2 * y)

> grad(x^2+y^2,list(x,y))erro[nome-desconhecido] coluna 14: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'last'?

> jac([x^2,y^2],[x,y])[exato] list(list(2 * x,0),list(0,2 * y))

> jac([x^2,y^2],list(x,y))erro[nome-desconhecido] coluna 15: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'last'?

> det([[1,2],[3,4]])[exato] -2

> det(list(list(1,2),list(3,4)))erro[nome-desconhecido] coluna 10: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'last'?

> transpose([[1,2],[3,4]])[exato] list(list(1,3),list(2,4))

> transpose(list([1,2],[3,4]))erro[nome-desconhecido] coluna 11: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'last'?

> solve([x+y==3,x-y==1],[x,y])[exato] <complete> x=2, y=1

> solve([x+y==3,x-y==1],list(x,y))recusado: entrada invalida para esta operacao

> dot([1,2],[3,4])[exato] 11

> vadd([1,2],[3,4])[exato] list(4,6)
```

The rule of thumb is therefore: **write `[ ... ]` whenever
the list is an argument, a binding's value, or part of a
larger expression; reserve `list(...)` for a line on its own
(and for `eq` operands, where it is accepted but unfolded).**
Chapter 12's matrices are bracket literals for exactly this
reason.

One more asymmetry belongs here. The `list(...)` command
does not update `_`, and neither do `map` and `apply` in the
probe below — while ordinary expression lines (and `sum`) do. In a fresh session:

```text
> 5[exato] 5

> _[exato] 5

> list(1,2)[exato] list(1,2)

> _[exato] 5

> [3,4][exato] list(3,4)

> _[exato] list(3,4)

> map(sin,[1,2])[exato] list(sin(1),sin(2))

> _[exato] list(3,4)

> apply(f,[a,b])[exato] f(a,b)

> _[exato] list(3,4)

> sum(k,k,1,3)[exato] 6

> _[exato] 6
```

`list`, `map`, and `apply` (as probed here, with the custom
head `f`) leave `_` pointing at the last *ordinary* result;
`sum` does not — the last pair shows `_` as `6` after
`sum(k,k,1,3)`. Do not use `_` to capture a `map` or `apply`
result; write the result down, or rebuild it as a bracket
literal (§15.9.4). (The same was observed for `solve` and `at` in the same probe;
`eq` does update `_` (to `verdadeiro`), as do `part` and
`eval`.)

### 15.1.5 Summary of the two forms

| | `[1,2,3]` | `list(1,2,3)` |
|---|---|---|
| Bare line | folds elements: `[1+2,3*4]` → `list(3,12)` | preserves elements: `list(1+2,3*4)` → `list(1 + 2,3 * 4)` |
| Maximum size | 16 items | 8 arguments (bare line) |
| Inside other commands | yes: `map`, `grad`, `det`, `solve`, `part`, … | no, except `eq` operands |
| As a binding value | yes: `L = [1,2,3]` | no: `L = list(1,2)` is unknown-function |
| Continued with `+ 0` | yes | syntax error: trailing input after call |
| Empty | syntax error | syntax error |
| Nested | `[[1,2],[3,4]]` fine | `list([1,2],3)` fine; `list(list(1,2),3)` refused |

## 15.2 Nested lists

Brackets nest freely, and the printed form nests the same
way — a list of lists is `list(list(...), list(...))`:

```text
> [[1,2],[3,4]][exato] list(list(1,2),list(3,4))

> [[1,2],3][exato] list(list(1,2),3)

> [1,[2,3]][exato] list(1,list(2,3))

> [[1,2,3],[4,5]][exato] list(list(1,2,3),list(4,5))

> [[[1]]][exato] list(list(list(1)))

> [[[1,2]]][exato] list(list(list(1,2)))

> [[a,b],[c,d]][exato] list(list(a,b),list(c,d))

> [[1,2],[3,4],[5,6]][exato] list(list(1,2),list(3,4),list(5,6))

> eval([[1,2],[3,4]])[exato] list(list(1,2),list(3,4))
```

Rows need not have the same length: `[[1,2,3],[4,5]]` is a
ragged list, printed as written. The engine does not pad or
reject it at the list level — dimension checks happen inside
the commands that consume matrices, such as `matmul` and
`det` (Chapter 12).

The `list(...)` constructor nests only through brackets:

```text
> list([1,2],[3,4])[exato] list(list(1,2),list(3,4))

> list([[1,2],[3,4]])[exato] list(list(list(1,2),list(3,4)))

> list([1,2],3)[exato] list(list(1,2),3)

> list(1,[2,3])[exato] list(1,list(2,3))

> list([1,2],[3,4],[5])[exato] list(list(1,2),list(3,4),list(5))

> list(list(1,2),3)recusado: entrada invalida para esta operacao

> list(1,list(2,3))recusado: entrada invalida para esta operacao

> [list(1,2),3]erro[nome-desconhecido] coluna 2: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'last'?
```

`list(list(1,2),3)` is refused with no named reason, and
`[list(1,2),3]` does not even parse `list` as a function.
The only way to put a list inside a `list(...)` call is to
write the inner list in brackets. This is the same
top-level-only property as §15.1.4, seen from the nesting
side: `list(...)` is a command that takes bracket lists as
its arguments, not a function that takes `list(...)` calls.

`map` and `apply` treat a nested list element as one
element, not as a list to recurse into (§15.3.2, §15.4.1):
`map(sin,[[1,2],[3,4]])` wraps `sin` around each *row*.
`part` reaches inside one level at a time (§15.6.1):
`part(part([[1,2],[3,4]],1),2)` is `2`. Nested lists are
therefore handled by composition — a command that works on
one level, applied twice — rather than by any recursive or
path form.

## 15.3 `map(f,[e1,...])`: applying a function element by element

`map(f, L)` returns a list with the same length as `L`,
where each element `e` of `L` is replaced by `f(e)`. The
order is preserved and the length is preserved. For a
catalogued function head nothing is evaluated along the way;
for an expression-operation head each element is evaluated
(§15.3.1):

```text
> map(sin,[1,4,9])[exato] list(sin(1),sin(4),sin(9))

> map(cos,[0,pi])[exato] list(cos(0),cos(pi))

> map(sin,[x,y])[exato] list(sin(x),sin(y))

> map(abs,[-1,-2,3])[exato] list(abs(-1),abs(-2),abs(3))

> map(exp,[0,1])[exato] list(exp(0),exp(1))

> map(log,[1,2])[exato] list(log(1),log(2))

> map(floor,[1.5,2.5,3.9])[exato] list(floor(3/2),floor(5/2),floor(39/10))

> map(sign,[-1,0,1])[exato] list(sign(-1),sign(0),sign(1))

> map(gamma,[1,2,3])[exato] list(gamma(1),gamma(2),gamma(3))

> map(sin,[1])[exato] list(sin(1))

> map(sin,[x^2,x^3])[exato] list(sin(x^2),sin(x^3))

> map(ln,[1,2])[exato] list(log(1),log(2))
```

`map(exp,[0,1])` is `list(exp(0),exp(1))`, not `list(1,e)`;
`map(abs,[-1,-2,3])` keeps the `abs` calls around the
literals instead of folding them to `1, 2, 3`. `map` builds
terms; it does not simplify them. The alias `ln` is
normalised to `log` in the output, as it is everywhere.
Decimals are normalised to rationals (`1.5` → `3/2`) but
the head is still wrapped around the result.

### 15.3.1 Two kinds of head: catalogued functions wrap, expression operations evaluate

The first argument of `map` must be the bare name of a
recognised head. Two kinds work. A catalogued function name
(`sin`, `cos`, and the like) is wrapped structurally around
each element, without evaluating it. An expression-operation
head — `simplify`, `expand`, `numv`, `norm`, `first`, `last`,
`min`, `max`, and `part` given an extra index (§15.3.5) — is
evaluated on each element. A user name, a made-up name, a
number, or a function the engine knows only as an alias for
powers (`sqrt`, `cot`, `diff`) is refused with the same tag:

```text
> map(banana,[1,2])recusado: entrada invalida para esta operacao <map_head_not_in_catalog>

> map(f,[a,b])recusado: entrada invalida para esta operacao <map_head_not_in_catalog>

> map(simplify,[x+x,2+2])[exato] list(x + x,4)

> map(diff,[x^2])recusado: entrada invalida para esta operacao <map_head_not_in_catalog>

> map(1,[1,2])recusado: entrada invalida para esta operacao <map_head_not_in_catalog>

> map(2,[1,2])recusado: entrada invalida para esta operacao <map_head_not_in_catalog>

> map(sqrt,[1,4,9,16])recusado: entrada invalida para esta operacao <map_head_not_in_catalog>

> map(cot,[1,2])recusado: entrada invalida para esta operacao <map_head_not_in_catalog>

> map(sec,[1,2])recusado: entrada invalida para esta operacao <map_head_not_in_catalog>

> map(csc,[1,2])recusado: entrada invalida para esta operacao <map_head_not_in_catalog>

> map(asin,[1,2])recusado: entrada invalida para esta operacao <map_head_not_in_catalog>

> map(coth,[1,2])recusado: entrada invalida para esta operacao <map_head_not_in_catalog>

> map(sech,[1,2])recusado: entrada invalida para esta operacao <map_head_not_in_catalog>

> map(csch,[1,2])recusado: entrada invalida para esta operacao <map_head_not_in_catalog>
```

Wrapped (structural) in the probes: `sin`, `cos`, `tan`, `arcsin`,
`arccos`, `arctan`, `sinh`, `cosh`, `tanh`, `arcsinh`,
`arccosh`, `arctanh`, `exp`, `log`, `ln`, `gamma`, `abs`,
`floor`, `sign`, and `erf`. The two hyperbolic inverse
heads `arccosh` and `arctanh` are accepted, as captured.
Evaluated per element instead: `simplify` (see the transcript
above — `map(simplify,[x+x,2+2])` gives `list(x + x,4)`),
`expand`, `numv`, `norm`, `first`, `last`, `min`, `max` (on
list elements), and `part` with a third argument.

```text
> map(arccosh,[1,2])[exato] list(arccosh(1),arccosh(2))

> map(arctanh,[1,2])[exato] list(arctanh(1),arctanh(2))
```

Refused in the probes: `sqrt`, `cot`, `sec`, `csc`,
`coth`, `sech`, `csch`, `asin`, `acos`, `atan`, `diff`, and any
made-up or user name. The head catalogue is not the same as
the catalogue of names you can type in an expression —
`sqrt(4)` works as an expression and `apply(sqrt,[4])` works
in §15.4, but `map(sqrt, ...)` does not. When in doubt, try
the head on a two-element list and read the refusal.

One exception to the `<map_head_not_in_catalog>` pattern:
the lowercase `besselj` is caught earlier, by the arity
check, while the capitalised `BesselJ` reaches the
catalogue check:

```text
> map(besselj,[1])recusado: entrada invalida para esta operacao <fn_arity_invalid>

> map(BesselJ,[1,2])recusado: entrada invalida para esta operacao <map_head_not_in_catalog>
```

### 15.3.2 Depth one: nested lists are passed intact

`map` works at depth one only. A nested list element is
passed to the head as a whole, not mapped recursively:

```text
> map(sin,[[4,9],16])[exato] list(sin(list(4,9)),sin(16))

> map(sin,[[1,2],[3,4]])[exato] list(sin(list(1,2)),sin(list(3,4)))

> map(abs,[[1,2],-3])[exato] list(abs(list(1,2)),abs(-3))

> map(sin,[[[1]]])[exato] list(sin(list(list(1))))

> map(sin,[1,[2]])[exato] list(sin(1),sin(list(2)))

> map(sin,[[1,2,3],[4,5,6],[7,8,9]])[exato] list(sin(list(1,2,3)),sin(list(4,5,6)),sin(list(7,8,9)))
```

`map(sin,[[4,9],16])` gives `sin(list(4,9))` for the first
element and `sin(16)` for the second. A third argument is not
a depth: for a wrapped head it is ignored (`map(sin,[1,2],3)`
is `list(sin(1),sin(2))`), and for `part` it is the index
(§15.3.5). There is no depth argument. If you want the inner
lists mapped, you have to map them separately and reassemble
the result yourself — for instance, `map(sin,[4,9])` and
`map(sin,[16])` are two separate calls. `map` does not
promise to be recursive, and it does not promise the head
will accept a list argument; for a wrapped head, the wrapping
is the whole operation.

### 15.3.3 Catalogued heads do not evaluate; expression-operation heads do

For a catalogued function head the elements are wrapped as
written, and the wrapping is not folded afterwards:

```text
> [2+3,4][exato] list(5,4)

> map(sin,[2+3,4])[exato] list(sin(2 + 3),sin(4))

> [x+1,2][exato] list(x + 1,2)

> map(sin,[x+1,2])[exato] list(sin(x + 1),sin(2))

> map(sin,[1/2,1/3])[exato] list(sin(1/2),sin(1/3))

> map(sin,[0,pi/2])[exato] list(sin(0),sin(pi/2))

> map(exp,[0,1])[exato] list(exp(0),exp(1))

> [exp(0),exp(1)][exato] list(1,e)

> map(sin,[sin(1),cos(1)])[exato] list(sin(sin(1)),sin(cos(1)))
```

Bare `[2+3,4]` folds to `list(5,4)`, but inside `map` the
same bracket keeps `2+3` unevaluated. Fractions keep their
fraction spelling (`1/2` stays `1/2`, `pi/2` stays `pi/2`), as
they do in every parse, but additions and multiplications
inside elements are not folded, and `exp(0)` is not
replaced by `1`. The map head is applied to the *parsed*
element, not to its value. To fold a mapped list afterwards
you would need a command that evaluates a list — and
`eval(map(...))` returns the mapped list with its wrapped
heads still unevaluated (§15.3.6), so the practical route
is to rebuild the list as a bracket literal (§15.9.4).

### 15.3.4 The target must be a list

The second argument must be a bracket list, or a binding
that holds one. A scalar, a bare symbol, or the `list(...)`
command form all fail:

```text
> map(sin,3)recusado: entrada invalida para esta operacao <map_list_operand_not_a_list>

> map(sin,x)recusado: entrada invalida para esta operacao <map_list_operand_not_a_list>

> map(sin,5)recusado: entrada invalida para esta operacao <map_list_operand_not_a_list>

> map(sin,list(1,2))recusado: entrada invalida para esta operacao

> L = [1,2,3][exato] list(1,2,3)

> map(sin,L)[exato] list(sin(1),sin(2),sin(3))

> map(sin, L)[exato] list(sin(1),sin(2),sin(3))
```

A bound list is accepted, because the binding holds a list
value. The `list(...)` form is refused with no named tag,
for the §15.1.4 reason: it is not a value in that position.

### 15.3.5 Arity and size

`map` takes two arguments, and optionally a third:

```text
> map(sin,[1,2],3)[exato] list(sin(1),sin(2))

> map(sin)erro[aridade] coluna 4: wrong number of arguments for this command
```

A third argument is accepted for wrapped heads (where it is
ignored) and for `part` (where it is the index); a fourth
argument is an arity error, as is calling `map` with one
argument. And the bracket list obeys the sixteen-item limit
of §15.1.1, with the error column at the bracket. There is
no empty target, because `[]` is a syntax error before `map`
is reached:

```text
> map(sin,[])erro[sintaxe] coluna 6: empty list not allowed

> map(sin,[[]])erro[sintaxe] coluna 7: empty list not allowed
```

### 15.3.6 `map` composes with `eval`, `simplify`, and `part`

Unlike `list`, `map` is recognised inside other commands:

```text
> eval(map(sin,[1,2]))[exato] list(sin(1),sin(2))

> simplify(map(sin,[1,2]))[exato] list(sin(1),sin(2))

> part(map(sin,[1,2]),1)[exato] sin(1)

> R = map(sin,[1,2])[exato] list(sin(1),sin(2))
```

A `map` call can be nested inside `eval`, `simplify`, and
`part`, and bound (`R = map(sin,[1,2])` gives
`list(sin(1),sin(2))`), as the transcript shows — unlike
`eval`/`apply` (§15.4.4). Its printed output can also be
re-typed as a bracket literal — `[sin(1),sin(2)]` binds and
indexes normally (§15.9.4) — and `eval(map(...))` returns
the mapped list with the wrapped heads still unevaluated.

## 15.4 `apply(g,[a1,...])`: building a call from a list

`apply` is the inverse direction from `map`. Where `map`
spreads a head over a list, `apply` collects a list into
one call: `apply(g,[a,b,c])` builds `g(a,b,c)`. The head
is the list's replacement, not a function applied to each
element:

```text
> apply(f,[a,b,c])[exato] f(a,b,c)

> apply(f,[a])[exato] f(a)

> apply(f,[a,b])[exato] f(a,b)

> apply(f,[a,b,c,d])[exato] f(a,b,c,d)

> apply(f,[1,2,3])[exato] f(1,2,3)

> apply(f,[sin(1),2])[exato] f(sin(1),2)

> apply(f,[x^2,y])[exato] f(x^2,y)

> apply(f,[[a,b],[c,d]])[exato] f(list(a,b),list(c,d))

> apply(f,[[a,b],c])[exato] f(list(a,b),c)

> apply(f,[[1,2],[3,4],[5]])[exato] f(list(1,2),list(3,4),list(5))
```

Nested list elements become `list(...)` arguments, exactly
as in `map` — but here the head takes them all at once,
rather than wrapping each one. `apply(f,[2+3,4])` is
`f(2 + 3,4)`: as with `map`, the elements are wrapped as
written, not folded.

### 15.4.1 Custom heads, and catalog heads with an arity check

Unlike `map`, `apply` accepts *any* head name, including
names that are not functions anywhere else. `banana` is
not a catalogued function, and `apply` does not care:

```text
> apply(banana,[1,2])[exato] banana(1,2)

> apply(banana,[1])[exato] banana(1)

> apply(f,[a,b,c])[exato] f(a,b,c)

> apply(g,[a,b])[exato] g(a,b)
```

But when the head *is* a catalogued unary function, the
arity is checked against the list length:

```text
> apply(sin,[x])[exato] sin(x)

> apply(sin,[0])[exato] sin(0)

> apply(cos,[0])[exato] cos(0)

> apply(exp,[1])[exato] exp(1)

> apply(log,[1,2])recusado: entrada invalida para esta operacao <fn_arity_invalid>

> apply(sin,[1,2])recusado: entrada invalida para esta operacao <fn_arity_invalid>

> apply(sin,[1,2,3])recusado: entrada invalida para esta operacao <fn_arity_invalid>

> apply(sin,[x,y])recusado: entrada invalida para esta operacao <fn_arity_invalid>

> apply(exp,[0,1])recusado: entrada invalida para esta operacao <fn_arity_invalid>
```

A one-element list rebuilds the ordinary call `sin(x)`;
a two-element list for a unary head is `<fn_arity_invalid>`.
Custom heads have no arity to check: `apply(f,[a])`,
`apply(f,[a,b,c,d])`, and `apply(f,[a,b,c,d,e,f,g,h,i])`
all succeed. The distinction is therefore not "catalog
versus custom" as a success condition, but as a check: a
catalogued head validates the count, an unknown head takes
whatever the list holds. The check is not only for unary
heads: multi-argument catalogued commands are rebuilt
with their own arity, as captured:

```text
> apply(diff,[x^2,x])[exato] diff(x^2,x)

> apply(intg,[x^2,x])[exato] intg(x^2,x)

> apply(BesselJ,[x,y])[exato] BesselJ(x,y)

> apply(D,[x^2,x])[exato] D(x^2,x)

> apply(solve,[x^2-1==0,x])[exato] solve((x^2 - 1==0),x)
```

This is also where `apply`'s head catalogue visibly
differs from `map`'s. Several heads refused by `map` are
accepted by `apply`:

```text
> apply(sqrt,[4])[exato] sqrt(4)

> apply(cot,[x])[exato] cot(x)

> apply(sec,[x])[exato] sec(x)

> apply(coth,[x])[exato] coth(x)

> apply(sech,[x])[exato] sech(x)

> apply(arcsin,[x])[exato] arcsin(x)

> apply(sinh,[x])[exato] sinh(x)

> apply(ln,[x])[exato] log(x)

> apply(gamma,[1])[exato] gamma(1)

> apply(floor,[1.5])[exato] floor(3/2)

> apply(sign,[x])[exato] sign(x)

> apply(det,[[[1,2],[3,4]]])[exato] det(list(list(1,2),list(3,4)))
```

`sqrt`, `cot`, `sec`, `coth`, and `sech` are all refused
by `map` (§15.3.1) and all accepted by `apply`. `ln`
normalises to `log`, as everywhere. And `apply` builds a
call even when the resulting call would not evaluate:
`apply(det,[[[1,2],[3,4]]])` is the unevaluated
`det(list(list(1,2),list(3,4)))`, and `apply(sin,[[1,2]])`
is `sin(list(1,2))`. `apply` assembles; it does not
evaluate.

Two heads do not work as expected. The operator heads
`+` and `*` cannot be typed — the parser rejects the
character before `apply` is reached — and `list` itself
is refused as a head:

```text
> apply(+,[1,2,3])erro[sintaxe] coluna 8: unexpected token

> apply(*,[1,2,3])erro[sintaxe] coluna 7: unexpected token

> apply(list,[sin(1)])recusado: entrada invalida para esta operacao

> apply(list,[1,2])recusado: entrada invalida para esta operacao
```

There is no `apply(+,[1,2,3])` way to write `1+2+3`, and
no `apply(list,[...])` way to rebuild a list from a list.
To make a sum or a list, write the sum or the bracket
literal directly. A numeric head is accepted but prints
quoted, which is a sign that it is not a function at all:

```text
> apply(2,[1])[exato] "2"(1)

> apply(1,[1,2])[exato] "1"(1,2)

> apply(-1,[1])[exato] "-1"(1)
```

Constant and symbol heads print unquoted, by contrast:

```text
> apply(pi,[1])[exato] pi(1)

> apply(e,[1])[exato] e(1)

> apply(x,[1])[exato] x(1)
```

### 15.4.2 `apply` versus `map`, side by side

```text
> map(sin,[a,b])[exato] list(sin(a),sin(b))

> apply(sin,[a,b])recusado: entrada invalida para esta operacao <fn_arity_invalid>

> map(f,[a,b])recusado: entrada invalida para esta operacao <map_head_not_in_catalog>

> apply(f,[a,b])[exato] f(a,b)

> map(sin,[a])[exato] list(sin(a))

> apply(sin,[a])[exato] sin(a)

> map(cos,[x,y])[exato] list(cos(x),cos(y))

> apply(cos,[x])[exato] cos(x)

> apply(cos,[x,y])recusado: entrada invalida para esta operacao <fn_arity_invalid>

> map(exp,[0,1])[exato] list(exp(0),exp(1))

> apply(exp,[0])[exato] exp(0)

> apply(exp,[0,1])recusado: entrada invalida para esta operacao <fn_arity_invalid>

> map(abs,[-1,2])[exato] list(abs(-1),abs(2))

> apply(abs,[-1])[exato] abs(-1)

> apply(abs,[-1,2])recusado: entrada invalida para esta operacao <fn_arity_invalid>
```

The mnemonic is: `map` keeps the list and moves the head
inside; `apply` keeps the head and moves the list inside.
`map(sin,[a,b])` is two calls in a list; `apply(sin,[a])`
is one call. `map` accepts catalogued unary heads (wrapped)
and expression-operation heads (evaluated), but not
custom/user heads; `apply` accepts any name, checking the
count against the head's arity when the head is catalogued
— unary functions and multi-argument commands such as
`diff`, `intg`, `D`, `solve` and `BesselJ` alike.

### 15.4.3 The target must be a list, and `apply` does not evaluate

```text
> apply(g,3)recusado: entrada invalida para esta operacao <apply_fn_target_not_a_list>

> apply(g,x)recusado: entrada invalida para esta operacao <apply_fn_target_not_a_list>

> apply(f,3)recusado: entrada invalida para esta operacao <apply_fn_target_not_a_list>

> apply(f,5)recusado: entrada invalida para esta operacao <apply_fn_target_not_a_list>

> apply(f,list(a,b))recusado: entrada invalida para esta operacao <apply_fn_target_not_a_list>

> L = [a,b,c][exato] list(a,b,c)

> apply(f,L)[exato] f(a,b,c)

> apply(sin,L)recusado: entrada invalida para esta operacao <fn_arity_invalid>

> apply(sin,[2+3])[exato] sin(2 + 3)

> [2+3][exato] list(5)

> apply(f,[2+3,4])[exato] f(2 + 3,4)
```

A bound list works as a target; the `list(...)` form does
not. Elements are assembled as written, never folded:
`apply(sin,[2+3])` is `sin(2 + 3)`, while the bare
`[2+3]` is `list(5)`.

### 15.4.4 Arity, empty lists, and top-level status

`apply` takes exactly two arguments, and the empty list
cannot be typed:

```text
> apply(f,[a,b],3)erro[aridade] coluna 6: wrong number of arguments for this command

> apply(f)erro[aridade] coluna 6: wrong number of arguments for this command

> apply(f,[])erro[sintaxe] coluna 8: empty list not allowed

> apply(sin,[])erro[sintaxe] coluna 8: empty list not allowed
```

And like `map` and `list`, `apply` is a top-level command:

```text
> eval(apply(f,[a,b]))erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> apply(apply(f,[a]),[b])erro[nome-desconhecido] coluna 7: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> part(apply(f,[a,b]),1)erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products
```

An `apply` result is a call, not a list, so `part` has
nothing to index in it anyway; the point here is that
`apply` cannot be nested inside another command. Write
the call it produces — `f(a,b)` — directly if you need it
again.

## 15.5 `at(expr, rules)`: applying solutions to an expression

`at(expr, rules)` substitutes a set of rules into an
expression. The rules normally come from `solve`, and the
result is a list with one value per rule, in the order the
rules were returned:

```text
> at(x,solve(x^2-2==0,x))[exato] list(-2^(1/2),2^(1/2))

> at(x^2+1,solve(x^2-2==0,x))[exato] list(3,3)

> at(x,solve(x==1,x))[exato] list(1)

> at(x^2-1,solve(x^2-1==0,x))[exato] list(0,0)

> at(x^2-5*x+6,solve(x^2-5*x+6==0,x))[exato] list(0,0)

> at(x+1,solve(x^2-4==0,x))[exato] list(-1,3)

> at(x,solve(x^2+1==0,x))[exato] list(I,0-1I)

> at(x^2,solve(x^2+1==0,x))[exato] list(-1,-1)
```

`at(x^2-1, solve(x^2-1==0,x))` is `list(0,0)` because the
expression is the left side of the equation: both roots
make it zero. `at(x, solve(x^2+1==0,x))` returns the two
complex roots, `I` and `0-1I`, in the solver's order.
An expression that does not mention the solved variable
is returned unchanged, once per rule:

```text
> at(1,solve(x^2-2==0,x))[exato] list(1,1)

> at(y,solve(x^2-2==0,x))[exato] list(y,y)
```

`at` works on a bound solution list exactly as on a fresh
`solve` call:

```text
> sol = solve(x^2-2==0,x)[exato] list((x==-2^(1/2)),(x==2^(1/2)))

> at(x^2+1,sol)[exato] list(3,3)

> at(x,sol)[exato] list(-2^(1/2),2^(1/2))
```

The binding `sol` holds the rule list `list((x==-2^(1/2)),
(x==2^(1/2)))`; `at` substitutes from it. The pretty form
of `solve` on its own line is a numbered list, but the
bound and `eval` forms are the rule lists `at` consumes
(Chapter 8).

### 15.5.1 Manual rules

Rules need not come from `solve`. A bracket list of
equalities works, with one value per entry:

```text
> at(x,[(x==1)])[exato] list(1)

> at(x,[(x==1),(x==2)])[exato] list(1,2)

> at(x^2,[(x==1),(x==2)])[exato] list(1,4)

> at(x,[(y==2)])[exato] list(x)

> at(z,[(x==1)])[exato] list(z)

> at(x,[(x==-2^(1/2)),(x==2^(1/2))])[exato] list(-2^(1/2),2^(1/2))

> at(x^2,[(x==-2^(1/2)),(x==2^(1/2))])[exato] list(2,2)
```

`at(x,[(y==2)])` is `list(x)`: the rule mentions `y`, so
`x` is unchanged, but the result is still a one-element
list. The shape of the answer — always a list, one entry
per rule — does not depend on whether substitution did
anything.

### 15.5.2 `at` composes with `eval`, but not with inequality solutions

`eval` can wrap an `at` call, and `at` can be given a
filtered single-variable solution:

```text
> eval(at(x,solve(x^2-4==0,x)))[exato] list(-2,2)

> at(x,solve([x^2-4==0,x>0],x))[exato] list(2)

> at(x^2,solve([x^2-4==0,x>0],x))[exato] list(4)

> at(x, solve(1/x==2, x))[exato] list(1/2)

> at(1/x, solve(1/x==2, x))[exato] list(2)
```

The equation-plus-inequality filter of Chapter 14 returns
a single assignment, and `at` takes it. But an inequality
solution on its own is not a set of rules:

```text
> at(x,solve(x^2-4>0,x))recusado: entrada invalida para esta operacao <at_rule_not_equation>

> at(1,solve(x^2-4>0,x))recusado: entrada invalida para esta operacao <at_rule_not_equation>

> at(x,[(x>1)])recusado: entrada invalida para esta operacao <at_rule_not_equation>

> at(x,[(x==1),(y>2)])recusado: entrada invalida para esta operacao <at_rule_not_equation>

> at(x,[x])recusado: entrada invalida para esta operacao <at_rule_not_equation>

> at(x,[[1]])recusado: entrada invalida para esta operacao <at_rule_not_equation>
```

Interval answers are lists of relations, not equations,
so `at` refuses them with `<at_rule_not_equation>`. One
inequality entry anywhere in a manual rule list poisons
the whole call, as in the last-but-two line. Any entry
that is not an equality at all — a bare symbol, or a
nested list — is refused the same way, as the last two
lines show.

### 15.5.3 Systems are nested lists, and `at` applies one rule at a time

A system solution is a list of lists — one inner list per
solution, holding one rule per variable:

```text
> eval(solve([x+y==3,x-y==1],[x,y]))[exato] list(list((x==2),(y==1)))

> sys = solve([x+y==3,x-y==1],[x,y])[exato] list(list((x==2),(y==1)))

> at(x,solve([x+y==3,x-y==1],[x,y]))recusado: entrada invalida para esta operacao <at_rule_not_equation>

> at(x+y,solve([x+y==3,x-y==1],[x,y]))recusado: entrada invalida para esta operacao <at_rule_not_equation>

> at(x,sys)recusado: entrada invalida para esta operacao <at_rule_not_equation>

> at(x,eval(solve([x+y==3,x-y==1],[x,y])))recusado: entrada invalida para esta operacao

> at(x,[[(x==1),(y==2)]])recusado: entrada invalida para esta operacao <at_rule_not_equation>
```

The outer entries of a system answer are lists, not
equations, so `at` refuses it — even through a binding,
and even through `eval`. There is no simultaneous
substitution in `at`.

The flat manual list `[(x==1),(y==2)]` shows what `at`
actually does, entry by entry:

```text
> at(x,[(x==1),(y==2)])[exato] list(1,x)

> at(y,[(x==1),(y==2)])[exato] list(y,2)

> at(x+y,[(x==1),(y==2)])[exato] list(1 + y,x + 2)

> at(x,[(x==1),(y==2),(x==3)])[exato] list(1,x,3)
```

Each entry is applied alone. `at(x+y,[(x==1),(y==2)])` is
`list(1 + y, x + 2)`: first the `x==1` rule alone, then
the `y==2` rule alone. It is *not* `list(3)`, which is
what a simultaneous substitution would give. To evaluate
an expression at a joint solution, you need a rule list
whose entries each substitute everything you need — or
you solve one variable at a time and use `at` on each.
This is the single most consequential property of `at`
in this chapter: **one entry, one substitution, one
output value.**

### 15.5.4 Refusals: empty and identity solutions, non-lists, arity

`solve` answers that carry no usable rule are refused by
`at` with no named tag:

```text
> at(x,solve(x+1==x+2,x))recusado: entrada invalida para esta operacao

> at(x,solve(x==x,x))recusado: entrada invalida para esta operacao

> at(x,solve(1==1,x))recusado: entrada invalida para esta operacao

> at(x,solve(1==2,x))recusado: entrada invalida para esta operacao

> at(x,solve(x==1,y))recusado: entrada invalida para esta operacao
```

"Sem solucoes" and "x: qualquer valor" are statements,
not rule lists, and `at` will not substitute from them.
A second argument that is not a list at all gets the
named tag:

```text
> at(x,3)recusado: entrada invalida para esta operacao <at_sol_not_a_list>

> at(1,2)recusado: entrada invalida para esta operacao <at_sol_not_a_list>
```

And `at` takes exactly two arguments:

```text
> at(x)erro[aridade] coluna 3: wrong number of arguments for this command

> at(x, solve(x^2-2==0,x), 3)erro[aridade] coluna 3: wrong number of arguments for this command
```

### 15.5.5 The binding trap

`solve` ignores session bindings for its variable
(Chapter 8), but `at` does not ignore a binding in its
first argument. In a fresh session the answer is the two
roots; after `x = 10` it is the bound value, twice:

```text
> at(x, solve(x^2-2==0,x))[exato] list(-2^(1/2),2^(1/2))

> x=10[exato] 10

> at(x, solve(x^2-2==0,x))[exato] list(10,10)

> at(x^2, solve(x^2-2==0,x))[exato] list(100,100)

> clear

> at(x, solve(x^2-2==0,x))[exato] list(-2^(1/2),2^(1/2))

> at(x, solve(1/x==2,x))[exato] list(1/2)
```

The binding substitutes into the expression before the
rules are applied, so both rules see `10` instead of
`x`. `clear` restores the root answer, and
`at(x, solve(1/x==2, x))` gives `1/2` again. The same
happens with a manual rule: after `y = 5`,
`at(x+y,[(x==1)])` is `list(6)`, because `y` is already
`5` before `x==1` is applied. Before trusting an `at`
answer, check `:vars`; if the expression's variables are
bound, clear the bindings first.

## 15.6 `part(value, Index)`: selecting an element

`part(value, Index)` takes exactly two arguments and
returns the element of `value` at position `Index`,
counting from 1. On a list it is ordinary element
selection:

```text
> part([10,20,30],2)[exato] 20

> part([10,20,30],1)[exato] 10

> part([10,20,30],3)[exato] 30

> part([a,b,c],2)[exato] b

> part([1],1)[exato] 1

> part([sin(x),cos(x)],1)[exato] sin(x)

> part([1+2,3],1)[exato] 3
```

`part([1+2,3],1)` is `3`: the bracket list is folded
before `part` indexes it, unlike inside `map` or `apply`.
A bound list indexes the same way:

```text
> L = [10,20,30][exato] list(10,20,30)

> part(L,2)[exato] 20

> M = [[1,2],[3,4]][exato] list(list(1,2),list(3,4))

> part(M,2)[exato] list(3,4)

> part(part(M,2),2)[exato] 4
```

### 15.6.1 Nested lists: one `part` per level

There is no path form. `part([[1,2],[3,4]],1,2)` — the
natural attempt to say "first row, second element" — is
an arity refusal, because `part` takes exactly two
arguments:

```text
> part([[1,2],[3,4]],1,2)recusado: entrada invalida para esta operacao <part_arity>

> part([10,20,30])recusado: entrada invalida para esta operacao <part_arity>

> part([10,20,30],1,2)recusado: entrada invalida para esta operacao <part_arity>
```

The nested access is written as nested `part` calls, one
level at a time:

```text
> part([[1,2],[3,4]],1)[exato] list(1,2)

> part([[1,2],[3,4]],2)[exato] list(3,4)

> part(part([[1,2],[3,4]],1),2)[exato] 2

> part(part([[1,2],[3,4]],2),1)[exato] 3

> part(part([[1,2],[3,4]],1),1)[exato] 1
```

The inner `part` selects the row, the outer `part`
selects within the row. This composition is the only
nesting mechanism `part` offers, and it works for any
depth, because each step returns a list that the next
step can index.

### 15.6.2 `part` on the output of other commands

`part` indexes the lists returned by other commands, when
those commands can appear inside it. `grad` and `jac`
return lists, and `analyze_rational` returns a list of
lists:

```text
> part(grad(x^2+y^2,[x,y]),1)[exato] 2 * x

> part(grad(x^2+y^2,[x,y]),2)[exato] 2 * y

> part(jac([x^2,y^2],[x,y]),1)[exato] list(2 * x,0)

> part(analyze_rational(1/x,x),1)[exato] list(pole,0,1,+infinity,-infinity)

> part(analyze_rational(1/x,x),2)[exato] list(horizontal_asymptote,0)

> part(solve(x^2-4==0,x),1)[exato] x==-2
```

`part(solve(x^2-4==0,x),1)` is the rule `x==-2`: inside
`part`, `solve` yields its rule list, not its pretty
numbered form. But `eval` and `apply` cannot appear
inside `part` — `map` can, as the transcript shows
(`part(map(sin,[1,2]),1)` is `sin(1)`):

```text
> part(eval(solve(x^2-4==0,x)),1)erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> part(map(sin,[1,2]),1)[exato] sin(1)

> part(apply(f,[a,b]),1)erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> part(list(10,20),1)erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products; did you mean 'last'?
```

The workaround is to bind the bracket form and index the
binding (§15.9.4). And there is no bracket-indexing
syntax: `L[1]` is not selection, it is a multiplication
of two lists:

```text
> L = [10,20,30][exato] list(10,20,30)

> L[1]recusado: entrada invalida para esta operacao <mul_list_operands_use_dot_or_matmul>

> [10,20,30][2]recusado: entrada invalida para esta operacao <mul_list_operands_use_dot_or_matmul>
```

`part` is the indexing mechanism; square brackets after a
name are arithmetic, and list arithmetic refuses (§15.7).

On a non-list expression, `part` does something else —
it selects the left or right subexpression of a binary
operation, with `Index` restricted to `1` or `2`. It
also selects a unary function's argument, and the
coefficient or base of a negation or power:

```text
> part(sin(x),1)[exato] x

> part(-x,1)[exato] -1

> part(-x,2)[exato] x

> part(x^2,1)[exato] x

> part(x^2,2)[exato] 2
```

That is Chapter 3 §3.15, and it is not redeveloped here:
this chapter's concern is `part` on lists, where `Index`
is an ordinary 1-based position.

### 15.6.3 The `Index` must be an integer in range

`Index` is checked, and the three failure kinds have
three different tags:

```text
> part([10,20,30],0)recusado: entrada invalida para esta operacao <part_index_out_of_range>

> part([10,20,30],-1)recusado: entrada invalida para esta operacao <part_index_out_of_range>

> part([10,20,30],-0)recusado: entrada invalida para esta operacao <part_index_out_of_range>

> part([10,20,30],4)recusado: entrada invalida para esta operacao <invalid-argument>

> part([1],2)recusado: entrada invalida para esta operacao <invalid-argument>

> part([10,20,30],2.5)recusado: entrada invalida para esta operacao <part_index_not_integer>

> part([10,20,30],1.5)recusado: entrada invalida para esta operacao <part_index_not_integer>

> part([10,20,30],x)recusado: entrada invalida para esta operacao <part_index_not_integer>

> part([10,20,30],pi)recusado: entrada invalida para esta operacao <part_index_not_integer>

> part([10,20,30],1+1)recusado: entrada invalida para esta operacao <part_index_not_integer>

> part([10,20,30],L)recusado: entrada invalida para esta operacao <part_index_not_integer>
```

Zero and negative indices are `<part_index_out_of_range>`;
an index past the end is `<invalid-argument>` — note the
difference: `0` and `-1` are out of range in the sense of
being below the start, while `4` in a three-element list
is simply not an argument this list accepts. The remaining
lines in that block are `<part_index_not_integer>`: a
fraction, a symbol, a constant, an arithmetic expression
`1+1`, and an *unbound* `L` are all rejected. A
scientific-notation index is the exception to the
pattern: it gives `<invalid-argument>`:

```text
> part([10,20,30],1e1)recusado: entrada invalida para esta operacao <invalid-argument>
```

Arithmetic expressions are not folded before the check —
`1+1` does not become `2` — but a *binding* is
substituted first, so a bound integer index works, and
the substituted value is then checked in the ordinary
way:

```text
> L=2[exato] 2

> part([10,20,30],L)[exato] 20

> L=2.5[exato] 5/2

> part([10,20,30],L)recusado: entrada invalida para esta operacao <part_index_not_integer>

> L=4[exato] 4

> part([10,20,30],L)recusado: entrada invalida para esta operacao <invalid-argument>

> L=0[exato] 0

> part([10,20,30],L)recusado: entrada invalida para esta operacao <part_index_out_of_range>
```

And `2.0` *is* accepted because it is the integer `2`
written as a decimal:

```text
> part([10,20,30],2.0)[exato] 20

> part([10,20,30],03)[exato] 30

> part([10,20,30], 2)[exato] 20
```

A scalar or a bare symbol is not indexable, and the empty
list cannot be typed:

```text
> part(5,1)recusado: entrada invalida para esta operacao <invalid-argument>

> part(x,1)recusado: entrada invalida para esta operacao <invalid-argument>

> part([],1)erro[sintaxe] coluna 7: empty list not allowed
```

## 15.7 Scalar times a list, and list arithmetic

`*` with a scalar next to a list is the piece of list
arithmetic that stays unevaluated: `[1,2]*3` and `3*[1,2]`
both return, verbatim, an unevaluated product:

```text
> [1,2]*3[exato] list(1,2) * 3

> 3*[1,2][exato] 3 * list(1,2)

> [1,2]*x[exato] list(1,2) * x

> x*[1,2][exato] x * list(1,2)

> [1,2]*2.5[exato] list(1,2) * 5/2

> 2.5*[1,2][exato] 5/2 * list(1,2)

> [[1,2],[3,4]]*2[exato] list(list(1,2),list(3,4)) * 2

> 2*[[1,2],[3,4]][exato] 2 * list(list(1,2),list(3,4))

> [a,b]*c[exato] list(a,b) * c

> [1,2,3]*4[exato] list(1,2,3) * 4
```

The product is *not* distributed: `[1,2]*3` is not
`list(3,6)`, and `[[1,2],[3,4]]*2` is not
`list(list(2,4),list(6,8))`. The scalar stays outside the
list, in the order written — `3*[1,2]` prints `3 *
list(1,2)`, not `list(1,2) * 3`. This is the historical
scalar-times-list form, recorded in the corpus as
`305_vetor_escalar_forma_historica`: it is a printed
product, not a scaling operation. `simplify`, `eval`, and
`expand` all preserve it:

```text
> simplify([1,2]*3)[exato] list(1,2) * 3

> eval([1,2]*3)[exato] list(1,2) * 3

> expand([1,2]*3)[exato] list(1,2) * 3

> eval(3*[1,2])[exato] 3 * list(1,2)
```

Only the two degenerate scalars collapse, by the ordinary
rules for `0` and `1`:

```text
> [1,2]*0[exato] 0

> 0*[1,2][exato] 0

> [1,2]*1[exato] list(1,2)

> 1*[1,2][exato] list(1,2)

> [1,2]*-1[exato] -list(1,2)

> -1*[1,2][exato] -list(1,2)

> [1,2]*1/2[exato] list(1,2)/2

> (1/2)*[1,2][exato] 1/2 * list(1,2)
```

Division by a scalar computes elementwise:

```text
> [1,2]/2[exato] list(1/2,1)

> [1,2]/x[exato] list(x^(-1),2 * x^(-1))

> [1,2]/4[exato] list(1/4,1/2)

> 2/[1,2][exato] list(2,1)

> x/[1,2][exato] list(x,x/2)

> 4/[1,2][exato] list(4,2)
```

`[1,2]/2` gives `list(1/2,1)` and `2/[1,2]` gives `list(2,1)`:
both are elementwise, and both are evaluated (unlike `*`).

Addition and subtraction of a scalar and a list compute
elementwise, in either order:

```text
> [1,2]+3[exato] list(4,5)

> 3+[1,2][exato] list(4,5)

> [1,2]-3[exato] list(-2,-1)

> 3-[1,2][exato] list(2,1)

> [1,2]-[3,4][exato] list(-2,-2)

> -[1,2][exato] list(-1,-2)

> +[1,2][exato] list(1,2)

> [1,2]+0[exato] list(1,2)
```

`-[1,2]` is `list(-1,-2)` and `+[1,2]` is `list(1,2)`: negation
is elementwise too. `[1,2]+0` gives `list(1,2)`, and
`[1,2]-[3,4]` gives `list(-2,-2)`. Lengths must match, or the
refusal is `<add_list_length_mismatch>` (see §15.7.1).

List–list `+`, `-`, `/`, and `^` compute elementwise; only
`*` between two lists is refused:

```text
> [1,2]*[3,4]recusado: entrada invalida para esta operacao <mul_list_operands_use_dot_or_matmul>

> [[1,2]]*[1,4]recusado: entrada invalida para esta operacao <mul_list_operands_use_dot_or_matmul>

> [1,2]+[3,4][exato] list(4,6)

> [1,2]/[3,4][exato] list(1/3,1/2)

> [1,2]^2[exato] list(1,4)

> [1,2]^x[exato] list(1^x,2^x)
```

The message for `*` is the helpful one: use `dot` or
`matmul`. A list as a *base* of a power computes elementwise
(`[1,2]^2` is `list(1,4)`, `[1,2]^[3,4]` is `list(1,16)`);
only a scalar base with a list exponent stays printed and
unevaluated:

```text
> 2^[1,2][exato] 2^list(1,2)
```

`eq` confirms that the two orders of the scalar product
are different terms, not equal ones:

```text
> eq([1,2]*3,[1,2]*3)[exato] <decidido> verdadeiro

> eq(3*[1,2],[1,2]*3)[exato] 3 * list(1,2)==list(1,2) * 3
```

`eq(3*[1,2], [1,2]*3)` is undecided: the engine keeps the
order, and it does not decide commutativity for the
list product. Do not read `list(1,2) * 3` as a vector
that can be rearranged.

### 15.7.1 The elementwise operations are named commands

If you want elementwise addition or a scalar product of
vectors, use the named commands from Chapter 12. `vadd`
adds componentwise; `dot` multiplies componentwise and
sums:

```text
> vadd([1,2],[3,4])[exato] list(4,6)

> vadd([1,2,3],[4,5,6])[exato] list(5,7,9)

> vadd([x,y],[1,2])[exato] list(x + 1,y + 2)

> dot([1,2],[3,4])[exato] 11

> dot([1,2,3],[4,5,6])[exato] 32

> dot([x,y],[x,y])[exato] x * x + y * y

> vsub([1,2],[3,4])[exato] list(-2,-2)

> norm([3,4])[exato] 5

> cross([1,2,3],[4,5,6])[exato] list(-3,6,-3)

> matmul([[1,2],[3,4]],[[1,0],[0,1]])[exato] list(list(1,2),list(3,4))

> transpose([[1,2],[3,4]])[exato] list(list(1,3),list(2,4))
```

These named commands — `vadd`, `vsub`, `dot`, `norm`,
`cross` and `matmul` (plus `transpose`) — compute too, but
the operators `+`, `-`, `/`, and `^` on lists now compute
elementwise as well; only `*` between two lists refuses, and
`*` with a scalar prints an unevaluated product.
There is no `vscale`/`scale` command, and `*` with a scalar does
not scale: a scaled vector such as `list(3,6)` from `[1,2]`
has to be written as `[3,6]` directly, or built through `vadd`
and `dot` where the shape allows it. (Division by a scalar does
scale elementwise, by the reciprocal: `[1,2]/2` is
`list(1/2,1)`.) (The refusal tags for `vadd` and `dot`
— `<vadd_requires_lists>`, `<dot_dim_mismatch>`, and so
on — are Chapter 12's; this chapter only needs the
contrast: named commands compute, operators print or
refuse.)

## 15.8 Lists with `sum`, `product`, and `eval`

Chapter 7 is the reference for `sum` and `product`
themselves. This section is only about where lists meet
them. Three meetings matter: a list as the *term*, a
list in the printed `<unevaluated>` form, and `eval`
folding a list of expressions.

### 15.8.1 A list as the term is repeated, not summed over

`sum(term, k, lo, hi)` adds the term once per value of
`k`. If the term happens to be a list, the list is the
constant term, and it is repeated:

```text
> sum([1,2,3],k,1,1)[exato] list(1,2,3)

> sum([1,2,3],k,1,2)[exato] 2 * list(1,2,3)

> sum([1,2,3],k,1,3)[exato] 3 * list(1,2,3)

> product([1,2,3],k,1,1)[exato] list(1,2,3)

> product([1,2,3],k,1,2)[exato] list(1,2,3)^2

> sum([1,2],k,1,3)[exato] 3 * list(1,2)

> product([1,2],k,1,3)[exato] list(1,2)^3

> sum([x,y],k,1,2)[exato] 2 * list(x,y)

> product([x,y],k,1,2)[exato] list(x,y)^2
```

`sum([1,2,3],k,1,3)` is `3 * list(1,2,3)` — three copies
of the same list, printed in the §15.7 scalar-times-list
form. It is *not* `6`, and it is not a sum of the
elements. `sum` does not walk into a list term; the term
is whatever expression you wrote, and a list is a constant
as far as the dummy variable is concerned. There is no
"sum the elements of this list" command: `sum([1,2,3])`
with one argument is an arity error, and the numeric
`n_sum` refuses a list term:

```text
> sum([1,2,3])erro[aridade] coluna 4: wrong number of arguments for this command

> n_sum([1,2],k,1,3)recusado: operacao nao suportada pelo motor <not-supported>
```

To add the elements of a list you write the addition out,
or you use `vadd` for vectors (§15.7.1). `sum`'s job is
to iterate a term over a range, not to traverse a list.

A bound list is the same constant term:

```text
> L = [1,2,3][exato] list(1,2,3)

> sum(L,k,1,3)[exato] 3 * list(1,2,3)

> sum(k,k,1,3)[exato] 6
```

### 15.8.2 The printed `list(k,1,n)` in `<unevaluated>` answers

When `sum` or `product` cannot find a closed form, the
answer is printed with the dummy variable and the bounds
bundled into a `list(...)`:

```text
> sum(sin(k),k,1,n)[exato] <unevaluated> sum(sin(k),list(k,1,n))

> product(sin(k),k,1,n)[exato] <unevaluated> product(sin(k),list(k,1,n))

> sum(k,k,1,3)[exato] 6

> product(k,k,1,3)[exato] 6
```

That `list(k,1,n)` is output notation, not input syntax:
it bundles the three arguments of the call so the
unevaluated request can be printed as one term. Do not
try to re-enter it as `sum(sin(k),list(k,1,n))`; the
call form is `sum(term, k, lo, hi)`, and `list(...)`
inside it is the §15.1.4 problem again.

Relatedly, a bare `sum` or `product` line cannot be
continued with an operator:

```text
> sum(k,k,1,3) + 1erro[sintaxe] coluna 13: trailing input after call

> product(k,k,1,3) * 2erro[sintaxe] coluna 17: trailing input after call

> eval(sum(k,k,1,3)+1)[exato] 7

> eval(product(k,k,1,3) * 2)[exato] 12
```

The call consumes the line, as `list(...)` does. To use
a sum in a larger expression, wrap it in `eval` — the
Chapter 7 rule, restated here because it is the only
way to compose `sum` and `product` with list answers.
A list as a bound is not a range and is not refused
in one probed path — `sum(k,k,[1,2],3)` substitutes the
list into the closed form and prints
`6 - 1/2 * (-1 + list(1,2)) * list(1,2)` — so treat
the bounds as ordinary scalars and do not feed them
lists; the engine will not always stop you, it will
just produce a formula containing a list. `product`
differs: a list bound stays `<unevaluated>` instead of
printing a formula containing the list:

```text
> product(k,k,[1,2],3)[exato] <unevaluated> product(k,list(k,list(1,2),3))
```

### 15.8.3 `eval` folds a bracket list; `eval(list(...))` does not

`eval` applied to a bracket list folds each element,
including through session bindings:

```text
> eval(2+3)[exato] 5

> eval([2+3,4])[exato] list(5,4)

> eval([1/2,1/3])[exato] list(1/2,1/3)

> eval(sin(0))[exato] 0

> eval([sin(0),cos(0)])[exato] list(0,1)

> eval([x,2])[exato] list(x,2)

> x=9[exato] 9

> eval([x,2])[exato] list(9,2)

> clear

> eval([x,2])[exato] list(x,2)
```

`eval([sin(0),cos(0)])` is `list(0,1)`: `eval` is the
command that evaluates a bracket list, in contrast to
the bare bracket line, which folds only the elements it
prints, and in contrast to `list(...)`, which folds
nothing. And `eval` strips the presentation layers of
`solve` and `at` answers:

```text
> eval(solve(x^2-4==0,x))[exato] list((x==-2),(x==2))

> eval(solve(x^2-4>0,x))[exato] list((x < -2),(x > 2))

> eval(at(x,solve(x^2-4==0,x)))[exato] list(-2,2)

> eval(1<2)[exato] <decidido> verdadeiro
```

But `eval` cannot be applied to the top-level commands
of this chapter:

```text
> eval(list(2+3,4))recusado: entrada invalida para esta operacao

> eval(map(sin,[1,2]))[exato] list(sin(1),sin(2))

> eval(apply(f,[a,b]))erro[nome-desconhecido] coluna 6: unknown function name: only the confirmed catalog is supported; use explicit '*' for products

> eval([1,2]*3)[exato] list(1,2) * 3
```

`eval(list(...))` is refused, `eval(map(sin,[1,2]))` returns
the mapped list `list(sin(1),sin(2))` with the wrapped heads
still unevaluated, and `eval(apply(...))` is an
unknown-function error, while `eval([1,2]*3)` happily
preserves the unevaluated scalar-times-list product of
§15.7. The summary is: `eval` evaluates bracket lists and
ordinary expressions, and accepts a `map` call (returning its
result); it does not evaluate the `list` or `apply` commands.

## 15.9 Worked examples

### 15.9.1 The first component of a gradient

`grad` returns a list; `part` reads one component out.
Together they are the functional equivalent of
"the partial derivative with respect to the first
variable":

```text
> grad(x^2+y^2,[x,y])[exato] list(2 * x,2 * y)

> part(grad(x^2+y^2,[x,y]),1)[exato] 2 * x

> part(grad(x^2+y^2,[x,y]),2)[exato] 2 * y
```

No binding is needed, because `grad` is an ordinary
expression command and can appear inside `part`.

### 15.9.2 Solving, then evaluating at the solutions

The two-step pattern of Chapter 8, in list form:

```text
> sol = solve(x^2-2==0,x)[exato] list((x==-2^(1/2)),(x==2^(1/2)))

> at(x^2+1,sol)[exato] list(3,3)

> at(x,sol)[exato] list(-2^(1/2),2^(1/2))
```

First bind the rule list, then apply it with `at`. The
binding is what makes the second step possible: `at`
cannot be given a pretty-printed numbered answer, only
the rule list. If you bound `x` before solving, `clear`
first (§15.5.5).

### 15.9.3 A matrix, its transpose, and its entries

```text
> A = [[1,2],[3,4]][exato] list(list(1,2),list(3,4))

> transpose(A)[exato] list(list(1,3),list(2,4))

> det(A)[exato] -2

> part(A,1)[exato] list(1,2)

> part(part(A,2),2)[exato] 4

> matmul(A,A)[exato] list(list(7,10),list(15,22))
```

`part(A,1)` is the first row; `part(part(A,2),2)` is
the second entry of the second row. Note that
`part(det(A),1)` would be refused — `det` returns a
scalar, and `part` does not index scalars (§15.6.3).

### 15.9.4 Rebuilding a `map` result as a bracket list

`map` can be bound and indexed (§15.3.6), but re-typing its
printed output as a bracket literal still gives a plain
bracket value, after which everything works:

```text
> map(sin,[1,2])[exato] list(sin(1),sin(2))

> R = [sin(1),sin(2)][exato] list(sin(1),sin(2))

> R[exato] list(sin(1),sin(2))

> part(R,1)[exato] sin(1)
```

The bracket literal `[sin(1),sin(2)]` is the same list
as the `map` output, but now it is a value. This
re-typing step is the general workaround for the
top-level-only commands: run the command, read the
`list(...)` answer, and write the bracket form if you
need the list again.

### 15.9.5 Adding vectors the way the engine wants

```text
> [1,2]+[3,4][exato] list(4,6)

> vadd([1,2],[3,4])[exato] list(4,6)

> dot([1,2],[3,4])[exato] 11

> [1,2]*3[exato] list(1,2) * 3
```

`[1,2]+[3,4]` itself is the elementwise addition (`list(4,6)`),
`vadd` gives the same, and `dot` is the scalar product;
`[1,2]*3` is neither — it is a printed product. If a recipe in
another chapter suggests `3*[u]`, translate it to `vadd` and
`dot`, and write any scaled vector out explicitly.

## 15.10 Summary

| Command | Form | Result | Refusal tags (captured) |
|---|---|---|---|
| Bracket list | `[e1,...]` | `list(...)`, elements folded as a bare line | `erro[tamanho]` limit 16; `[]` syntax error |
| `list(...)` | `list(a,...)` | `list(...)`, elements preserved | 8-argument limit; top-level only |
| `map(f,[...])` | `map(f,[e1,...])` | `list(f(e1),...)`, depth one; catalogued heads wrapped, expression-operation heads evaluated | `<map_head_not_in_catalog>`, `<map_list_operand_not_a_list>`, arity (4+ arguments) |
| `apply(g,[...])` | `apply(g,[a1,...])` | `g(a1,...)`, custom heads any name | `<fn_arity_invalid>` (catalog head), `<apply_fn_target_not_a_list>`, arity |
| `at(expr, rules)` | `at(expr, [(x==v),...])` | one value per rule, one substitution each | `<at_rule_not_equation>`, `<at_sol_not_a_list>`, arity; systems nested → refusal |
| `part(value, Index)` | `part(L,i)` | `i`-th element, 1-based; nest for nested lists | `<part_arity>`, `<part_index_out_of_range>`, `<part_index_not_integer>`, `<invalid-argument>` |
| Scalar × list | `c * [a,b]`, `[a,b] * c` | unevaluated `c * list(a,b)` / `list(a,b) * c`; `+ - / ^` elementwise (scalar or list, lengths must match) | list–list `*`: `<mul_list_operands_use_dot_or_matmul>`; length mismatch: `<add_list_length_mismatch>` |
| `sum` / `product` with a list term | `sum([a,b],k,lo,hi)` | `count * list(a,b)` / `list(a,b)^count` — the list repeated, not summed | `sum` arity; `n_sum` `<not-supported>` |
| `eval` on a list | `eval([e1,...])` | elements folded, bindings substituted | `eval(list(...))` refused; `eval(map(...))` returns mapped list; `eval(apply(...))` unknown |

The chapter's one-sentence moral: **in this REPL, a list
is a printed `list(...)` value that you write with
brackets, transform with `map` and `apply`, substitute
with `at`, and index with `part` — and `list(...)`
itself is only a way to print one.** Everything else —
the eight-versus-sixteen limits, the unevaluated
`list(1,2) * 3`, the one-rule-at-a-time `at`, the
depth-one `map` — follows from that, and the transcripts
above are the evidence.
