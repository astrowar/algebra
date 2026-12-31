# Chapter 12 — Linear Algebra and Geometry

> *The symmath REPL (`smu_adapter`) — REPL syntax only. Every example in this
> chapter was captured by running the existing binary
> (`printf '...' | timeout 10 ./build/ui/smu_adapter`); nothing was built
> and no C++ API is used anywhere in this chapter.*

---

This chapter is about the parts of the REPL that treat a list as a
vector, a list of lists as a matrix, and a list of symbols as the
coordinates in which a derivative is taken. The vocabulary is:

| Family | Commands |
|---|---|
| Matrices | `matmul`, `transpose`, `det`, `inverse`, `rank`, `permanent` |
| Vectors | `dot`, `vadd`, `vsub`, `cross`, `norm` |
| Spectral | `eigenvalues`, `eigenvectors`, `charpoly` |
| Vector calculus | `grad`, `jac`, `hess`, `divergence`, `curl`, `scalar_curl` |
| Classification | `classify_critical_point` |
| Linear programming | `lp_minimize`, `lp_maximize` |

The banner and the prompt are as in Chapter 1:

```text
sm-ui 0.1 (rev a358a6d8) | nucleo C99 puro | catalogo confirmado: 174 funcs, 3 consts | digite ':help'

> det([[1,2],[3,4]])[exato] -2

>
```

The `:help` text names only one command from this chapter, and only
as an example at the end of its list:

```text
> :helpcomandos por familia (catalogo confirmado):
  algebraica: simplify expand factor together apart cancel texp treduce numv
  calculo:    diff(f,x[,n]) intg(f,x[,a,b]) lim(f,x,a) taylor(f,x,x0,n)
  equacoes:   eq(l,r) solve(eq,x) solve([eq1,..],[x,y])
  listas:     list(a,b,..) map(f,[e1,..]) apply(g,[a1,..])  (docs/list_map_apply.md)
  ...
  exemplos: diff(sin(x),x) | intg(1/x,x) | solve(x^2-1==0,x) | simplify((x+1)^2) | texp(sin(x)) | det([[1,2],[3,4]])
```

There is no `matriz` or `vetor` help block, no list of the
refusal tags, and no statement of which of these commands require a
square matrix. As with the rest of the book, the transcripts below
are the specification: each command is introduced by what it
accepts, then by the named refusals that mark its boundary.

A word on the language, as in every chapter. The program's own
words — `recusado`, `entrada invalida para esta operacao`,
`condicoes`, `verified_symmetric`, `reported_unverified` — are
Portuguese, or the engine's own English status tokens, and are
quoted verbatim. English is used for the explanation; the outputs
are not translated, because a mistranslated refusal tag is a wrong
refusal tag.

## 12.1 Matrices are lists of lists

A matrix is written exactly as it is written on paper, with
square brackets for every row:

```text
[[1,2],[3,4]]
```

The outer brackets make a list; each inner pair makes a row, which
is itself a list. The REPL prints the result in its own
`list(...)` spelling, and the input form and the printed form are
the same object:

```text
> [[1,2],[3,4]][exato] list(list(1,2),list(3,4))

> [[1,2]][exato] list(list(1,2))

> [1,2][exato] list(1,2)

> list(1,2)[exato] list(1,2)
```

A bare `[1,2]` is a vector — a list of scalars. A bare
`[[1,2],[3,4]]` is a matrix — a list whose elements are lists.
Everything in this chapter turns on that distinction, and the
engine enforces it at the level of rows, before any arithmetic:

```text
> det([1,2])recusado: entrada invalida para esta operacao <matrix_row_not_a_list>

> det([[1,2],[3]])recusado: entrada invalida para esta operacao <matrix_rows_not_uniform>

> det([[1,2],[3,4,5]])recusado: entrada invalida para esta operacao <matrix_rows_not_uniform>

> det(5)recusado: entrada invalida para esta operacao <matrix_required>

> transpose([1,2,3])recusado: entrada invalida para esta operacao <matrix_row_not_a_list>

> transpose(5)recusado: entrada invalida para esta operacao <matrix_required>
```

Three distinct failures, and they are worth keeping apart:

- `<matrix_row_not_a_list>` — the argument *is* a list, but some
  element of it is not itself a list. `det([1,2])` fails this way:
  the outer list has the right shape to be a matrix, but its
  elements `1` and `2` are scalars, not rows.
- `<matrix_rows_not_uniform>` — every element is a list, but the
  rows do not all have the same length. `[[1,2],[3]]` and
  `[[1,2],[3,4,5]]` fail this way. This check happens before
  squareness is considered: a ragged matrix is not "almost
  rectangular", it is malformed.
- `<matrix_required>` — the argument is not a list at all. `det(5)`
  and `transpose(5)` fail this way.

The empty list is not a matrix of zero rows; it is a syntax error:

```text
> []erro[sintaxe] coluna 2: empty list not allowed
```

A matrix bound in the session behaves exactly like a matrix
written out, and can be reused in every command in this chapter.
The binding itself prints in `list(...)` form:

```text
> A = [[1,2],[3,4]][exato] list(list(1,2),list(3,4))

> det(A)[exato] -2

> matmul(A,A)[exato] list(list(7,10),list(15,22))

> rank(A)[exato] 2

> permanent(A)[exato] 10

> inverse(A)[exato] list(list(-2,1),list(3/2,-1/2))

> eigenvalues(A)[exato] list(5/2 - 1/2 * 33^(1/2),5/2 + 1/2 * 33^(1/2))

> charpoly(A,x)[exato] (x - 5) * x - 2

> transpose(A)[exato] list(list(1,3),list(2,4))

> A[exato] list(list(1,2),list(3,4))
```

There is no separate "matrix type" to declare. `A = [[1,2],[3,4]]`
is an ordinary binding whose value happens to be nested lists.
Assignments do not set `_`, however: `_` is the last *evaluated*
result, and an assignment is not an evaluation for this purpose.
Immediately after `A = [[1,2],[3,4]]` alone, `_` still has no
value; after `1+1` and then the assignment, `_` is `2` — the
scalar from the earlier evaluation, not the matrix:

```text
> A = [[1,2],[3,4]][exato] list(list(1,2),list(3,4))

> _erro[nome-desconhecido] coluna 1: '_' has no value yet (nothing evaluated in this session)

> 1+1[exato] 2

> A = [[1,2],[3,4]][exato] list(list(1,2),list(3,4))

> _[exato] 2
```

The engine decides what a list *is* from its shape at the moment a
command inspects it.

Matrix functions nest freely. The result of `matmul` is a list of
lists, so it can be fed to `det`, `inverse`, or `transpose`
without any intermediate binding:

```text
> det(matmul([[1,2],[3,4]],[[1,0],[0,1]]))+0[exato] -2

> simplify(det([[1,2],[3,4]])+2)[exato] 0

> det([[1,2],[3,4]])+2[exato] 0

> inverse(inverse([[1,2],[3,4]]))[exato] list(list(1,2),list(3,4))
```

The last line is the round trip that should hold for every
invertible matrix: inverting twice returns the original. §12.5
returns to this.

## 12.2 Exact results: fractions, not two-decimal rounding

Almost every command in this chapter answers with the tag
`[exato]`. A rational result is printed exactly — as a fraction,
or as an exact terminating decimal such as `0.1` for `1/10` —
never rounded to two decimal places:

```text
> 1/3[exato] 1/3

> 1/6[exato] 1/6

> 1/4[exato] 1/4

> 1/10[exato] 0.1

> det([[1/2,1/3],[1/4,1/5]])[exato] 1/60

> det([[1/3,0],[0,1/3]])[exato] 1/9

> det([[1/2,0],[0,1/3]])[exato] 1/6

> det([[1/4,0],[0,1]])[exato] 1/4
```

The determinant of `[[1/2,1/3],[1/4,1/5]]` is
$1/10 - 1/12 = 1/60$, printed as `1/60` — not as a rounded
`0.02`. Non-terminating rationals such as `1/3`, `1/6` and
`1/60` print as fractions, and a terminating one such as `1/10`
may print as the exact decimal `0.1`. The same exact printing
applies inside lists:

```text
> matmul([[1/2,0],[0,1/3]],[[1,0],[0,1]])[exato] list(list(1/2,0),list(0,1/3))

> inverse([[2,0],[0,4]])[exato] list(list(1/2,0),list(0,1/4))

> dot([1/2,1/3],[1/4,1/5])[exato] 23/120
```

`dot` returns a bare scalar, printed exactly as `23/120` for
$1/8 + 1/15$. The session format does not introduce rounding
either:

```text
> format canonical
> det([[1/2,1/3],[1/4,1/5]])[exato] 1/60

> format linear
> det([[1/2,1/3],[1/4,1/5]])[exato] 1/60
```

The `format canonical` line itself prints nothing beyond the
prompt; the effect appears on the next result. In the
transcripts above `1/60` stays `1/60` under `canonical` and
under `linear` issued after it — no format restores a
two-decimal presentation for `1/3` or `1/60`:

```text
> format canonical

> 1/3[exato] 1/3

> format linear

> 1/3[exato] 1/3

> format pretty

> 1/3[exato] 1/3
```

What `canonical` does change is the printing of terminating
rationals: it prints `1/10` as `1/10` and `49/20` as `49/20`,
where `pretty` (and the default format) print them as `0.1`
and `2.45`. That distinction never affects a non-terminating
rational such as `1/3`, which prints as `1/3` in every format
probed here. `precision` does not change this either: it
governs `numv` without explicit digits, not the exact
printer (Chapter 5).

The genuinely numeric surface is `numv`, and it is a different
kind of answer. It carries the tag `[aproximado]`, a
`<machine-approximation>` status, a value with a
`± 0.000001` tolerance (no `~` prefix for real results), and a
`condicoes:` block. It works on the scalar results of this
chapter:

```text
> numv(det([[1,2],[3,4]]))[aproximado] <machine-approximation> -2.000000 ± 0.000001
condicoes:
metodo:folha_exata
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00

> numv(det([[1/2,1/3],[1/4,1/5]]))[aproximado] <machine-approximation> 0.016667 ± 0.000001
condicoes:
metodo:folha_exata
  precisao:solicitada=16;efetiva=15
  arredondamento:ieee754-round-nearest
  erro_acotado:max=0.0e+00
```

But `numv` does not accept a list, and it does not digitise a
symbolic polynomial. Asking it to do so is refused, in two
different voices:

```text
> numv([[1,2],[3,4]])recusado: operacao nao suportada pelo motor

> numv(eigenvalues([[1,2],[3,4]]))recusado: operacao nao suportada pelo motor

> numv(charpoly([[1,2],[3,4]],x))recusado: operacao nao suportada pelo motor <symbol_not_bound>
```

The rule for this chapter is the one the whole book uses:
quote `[exato]` results as printed — fractions or exact
terminating decimals — and use `numv` only for a scalar decimal
you have explicitly asked for.
`eval(...)` and `simplify(...)` around a matrix command give the
same `[exato]` answer as the bare call:

```text
> eval(det([[1,2],[3,4]]))[exato] -2

> simplify(det([[1,2],[3,4]]))[exato] -2
```

### 12.2.1 The decimal-literal trap

A decimal literal and the fraction it denotes print identically
as bare scalars — `0.5` and `1/2` both print as `1/2`, and
`0.33` is the exact decimal for `33/100`, not a rounding of
`1/3` — but they are not interchangeable inside matrices:

```text
> 0.5[exato] 1/2

> 1/2[exato] 1/2

> 0.33[exato] 0.33
```

Yet six different commands accept the decimal spelling of an
entry and refuse the fraction spelling:

```text
> eigenvalues([[0.5,0],[0,1]])[exato] list(1/2,1)

> eigenvalues([[1/2,0],[0,1]])recusado: entrada invalida para esta operacao <not-supported>

> charpoly([[0.5,0],[0,1]],x)[exato] (x - 3/2) * x + 1/2

> charpoly([[1/2,0],[0,1]],x)recusado: entrada invalida para esta operacao <not-supported>

> rank([[0.5,0],[0,1]])[exato] 2

> rank([[1/2,0],[0,1]])recusado: entrada invalida para esta operacao <not-proven>

> permanent([[0.5,0],[0,1]])[exato] 1/2

> permanent([[1/2,0],[0,1]])recusado: entrada invalida para esta operacao <not-supported>

> inverse([[0.5,0],[0,1]])[exato] list(list(2,0),list(0,1))

> inverse([[1/2,0],[0,1]])recusado: entrada invalida para esta operacao <not-proven>

> eigenvectors([[0.5,0],[0,1]])[exato] list(list(1,0),list(0,1))

> eigenvectors([[1/2,0],[0,1]])recusado: entrada invalida para esta operacao <not-supported>
```

`det` and `matmul` accept both spellings. `eigenvalues`,
`eigenvectors`, `charpoly`, `rank`, `permanent`, and `inverse`
accept the decimal and refuse the fraction, with two different
tags: `<not-supported>` for the spectral commands and
`permanent`, `<not-proven>` for `rank` and `inverse`. A single
fraction entry anywhere in the matrix poisons the call — a
mixed matrix such as `[[0.5,1/2],[1,1]]` is refused by `rank`
with `<not-proven>` just as a wholly fractional one is:

```text
> rank([[0.5,1/2],[1,1]])recusado: entrada invalida para esta operacao <not-proven>
```

This
chapter records the boundary as observed; it does not explain
it away. If a rational-entry matrix is refused by one of these
commands, rewriting the entries as decimal literals
(`0.5`, not `1/2`) is the first thing to try — and §12.7 notes
where that does *not* help, because the 3×3 failures there are
about size, not spelling.

## 12.3 Multiplication, transposition, and list arithmetic

Matrix multiplication is `matmul(A, B)`, with exactly two
arguments. It is defined for rectangular matrices, not only
square ones:

```text
> matmul([[a,b],[c,d]],[[e,f],[g,h]])[exato] list(list(a * e + b * g,a * f + b * h),list(c * e + d * g,c * f + d * h))

> matmul([[1,2],[3,4]],[[0,1],[1,0]])[exato] list(list(2,1),list(4,3))

> matmul([[1,2],[3,4]],[[1,0],[0,1]])[exato] list(list(1,2),list(3,4))

> matmul([[1,2,3],[4,5,6]],[[7,8],[9,10],[11,12]])[exato] list(list(58,64),list(139,154))

> matmul([[1,2],[3,4]],[[1],[2]])[exato] list(list(5),list(11))
```

The last example is matrix-times-column-vector, written as a
$2\times 1$ matrix, and the answer is a $2\times 1$ matrix —
`list(list(5),list(11))`, not a bare vector. That is the shape
the engine returns, and it is the shape you must feed back in.

The inner dimensions must agree — the number of columns of the
first factor is the number of rows of the second — or the call
is refused with `<matmul_dim_mismatch>`:

```text
> matmul([[1,2],[3,4]],[[1,2,3]])recusado: entrada invalida para esta operacao <matmul_dim_mismatch>

> matmul([[1,2],[3,4]],[[1,2]])recusado: entrada invalida para esta operacao <matmul_dim_mismatch>

> matmul([[1,2],[3,4]],[[1,2],[3,4]],[[1,0],[0,1]])recusado: entrada invalida para esta operacao <matmul_arity>
```

`transpose` swaps rows and columns, for any rectangular matrix:

```text
> transpose([[1,2],[3,4]])[exato] list(list(1,3),list(2,4))

> transpose([[1,2,3],[4,5,6]])[exato] list(list(1,4),list(2,5),list(3,6))

> transpose([[5]])[exato] list(list(5))

> transpose(transpose([[1,2],[3,4]]))[exato] list(list(1,2),list(3,4))
```

List arithmetic is elementwise for `+`, `-`, `/`, and `^`:
equal-length lists combine entry by entry, and a scalar operand
broadcasts over the entries. `*` between two lists is the
exception — it refuses, pointing at the named commands that
do exist:

```text
> [[1,2]] * [1,4]recusado: entrada invalida para esta operacao <mul_list_operands_use_dot_or_matmul>

> [1,2] + [3,4][exato] list(4,6)

> [1,2] - [3,4][exato] list(-2,-2)

> -[1,2][exato] list(-1,-2)

> [1,2] / [3,4][exato] list(1/3,1/2)

> [1,2] ^ 2[exato] list(1,4)
```

The message for `*` says to use `dot` or `matmul`. Elementwise
addition is plain `[1,2] + [3,4]`; the named command `vadd`
(§12.8) gives the same result for lists, with its own
refusal tags for mismatched lengths. A length mismatch is
refused, too: `[1,2] + [3,4,5]` gives
`<add_list_length_mismatch>` (division and power give the
analogous `<div_list_length_mismatch>` and
`<pow_list_length_mismatch>`). Multiplication by a scalar is
not refused, but it is not evaluated either — it comes back
as a printed product, `list(1,2) * 3`, rather than being
distributed, even though `[1,2] + 3` and `[1,2] / 2` do
evaluate elementwise:

```text
> [1,2]*3[exato] list(1,2) * 3

> 3*[1,2][exato] 3 * list(1,2)

> [1,2]/2[exato] list(1/2,1)
```

## 12.4 Determinant

`det(A)` requires a square matrix. It works on integers,
rationals (printed exactly, as fractions or exact terminating
decimals, §12.2), symbols,
constants, and transcendental entries alike — the entries are
evaluated as expressions, and only the squareness and the
uniformity of the rows are structural:

```text
> det([[1,2],[3,4]])[exato] -2

> det([[5]])[exato] 5

> det([[1,2,3],[4,5,6],[7,8,9]])[exato] 0

> det([[1,2,3],[4,5,6],[7,8,10]])[exato] -3

> det([[1,2,3,4],[0,1,2,3],[0,0,1,2],[0,0,0,1]])[exato] 1

> det([[a,b],[c,d]])[exato] -b * c + a * d

> det([[x,0,0],[0,y,0],[0,0,z]])[exato] x * y * z

> det([[pi,0],[0,1]])[exato] pi

> det([[sqrt(2),0],[0,sqrt(2)]])[exato] 2

> det([[1,sin(x)],[0,1]])[exato] 1

> det([[0,1],[1,0]])[exato] -1

> det([[2,1],[1,2]])[exato] 3
```

The symbolic 2×2 answer is printed as `-b * c + a * d` — the
engine does not reorder it into `a * d - b * c`. The triangular
4×4 answer is `1`, the product of its diagonal. The singular
matrix `[[1,2,3],[4,5,6],[7,8,9]]` gives `0`, and that zero is
not a refusal: it is the fact that `rank` (§12.6) will report
for the same matrix as `2`.

A rectangular matrix is refused, with a tag that names the
operation:

```text
> det([[1,2],[3,4],[5,6]])recusado: entrada invalida para esta operacao <det_requires_square>

> det([[1,2],[3,4],[5,6],[7,8]])recusado: entrada invalida para esta operacao <det_requires_square>
```

This is the first of the square-only commands. The full set is
summarised in Table 12.1; `rank` is the conspicuous exception
in this chapter, because it is *defined* for rectangular
matrices (§12.6).

`det` is also the engine for the manual route to eigenvalues
in §12.7.3: substituting a symbol for the eigenvalue and
computing `det([[2-lambda,1,0],[1,2-lambda,0],[0,0,5-lambda]])`
gives the characteristic polynomial
`-lambda^3 + 9 * lambda^2 - 23 * lambda + 15`, whose roots are
the eigenvalues.

## 12.5 Inverse

`inverse(A)` also requires a square matrix. The answer is a
matrix, printed as `list(...)` of rows, and its entries are
printed exactly inside the list — as fractions in the examples
below, with no two-decimal rounding (§12.2):

```text
> inverse([[1,2],[3,4]])[exato] list(list(-2,1),list(3/2,-1/2))

> inverse([[5]])[exato] list(list(1/5))

> inverse([[2,0],[0,4]])[exato] list(list(1/2,0),list(0,1/4))

> inverse([[1,1],[2,3]])[exato] list(list(3,-1),list(-2,1))

> inverse([[3,1],[1,3]])[exato] list(list(3/8,-1/8),list(-1/8,3/8))
```

The verification is available in the REPL itself, and it
should be used:

```text
> simplify(matmul([[1,2],[3,4]],inverse([[1,2],[3,4]])))[exato] list(list(1,0),list(0,1))
```

A singular matrix is refused with a tag that says the
singularity was *proved* — the determinant was computed and
found to be `0`:

```text
> inverse([[1,2],[2,4]])recusado: entrada invalida para esta operacao <matrix_singular_proved>
```

A symbolic matrix is refused differently. `inverse([[a,0],[0,b]])`
is mathematically `[[1/a,0],[0,1/b]]`, but the engine will not
assume `a` and `b` are nonzero, and it says so:

```text
> inverse([[a,0],[0,b]])recusado: entrada invalida para esta operacao <inverse_conditions_unverified>

> inverse([[a,b],[c,d]])recusado: entrada invalida para esta operacao <inverse_conditions_unverified>
```

Contrast this with `det([[a,b],[c,d]])`, which answers freely
in symbols (§12.4). The determinant is a polynomial, and no
condition is needed to evaluate it; the inverse is a rational
function, and conditions are needed, and the engine refuses
rather than print a formula that is only conditionally true.
The tag depends on the entry kind: bare symbols give
`<inverse_conditions_unverified>`, while transcendental
entries (`sin`, `pi`, `sqrt`, `exp`) give `<not-proven>`
— the same tag as the fraction entries of §12.2.1:

```text
> inverse([[pi,0],[0,1]])recusado: entrada invalida para esta operacao <not-proven>

> inverse([[sin(x),0],[0,1]])recusado: entrada invalida para esta operacao <not-proven>
```

The same distinction explains §12.6: `rank` of a symbolic
matrix is `<rank_conditions_unverified>`, while
transcendental entries give `<not-proven>`, and `det` and
`matmul` accept both.

The remaining refusals are the structural ones:

```text
> inverse([[1,2,3],[4,5,6]])recusado: entrada invalida para esta operacao <inverse_requires_square>

> inverse([[1,2],[3]])recusado: entrada invalida para esta operacao <matrix_rows_not_uniform>
```

## 12.6 Rank and permanent

`rank(A)` counts the number of linearly independent rows
(equivalently, columns). It is the one command in this chapter
that is *not* square-only — rank is defined for rectangular
matrices, and the engine answers:

```text
> rank([[1,2],[3,4]])[exato] 2

> rank([[1,2],[2,4]])[exato] 1

> rank([[1,2,3],[4,5,6],[7,8,9]])[exato] 2

> rank([[1,2,3],[4,5,6],[7,8,10]])[exato] 3

> rank([[1,2,3],[4,5,6]])[exato] 2

> rank([[1,2],[3,4],[5,6]])[exato] 2

> rank([[1,0],[0,1]])[exato] 2

> rank([[1,0],[0,0]])[exato] 1

> rank([[0,0],[0,0]])[exato] 0

> rank([[0]])[exato] 0

> rank([[5]])[exato] 1

> rank([[1,2],[0,0],[0,0]])[exato] 1
```

The singular 3×3 matrix of §12.4 has determinant `0` and rank
`2`; the two answers are consistent, and neither is a refusal.
`rank` refuses only on malformed input, on symbolic entries
whose rank depends on unverified conditions, and (as §12.2.1
shows) on fraction entries:

```text
> rank([1,2])recusado: entrada invalida para esta operacao <matrix_row_not_a_list>

> rank([[1,2],[3]])recusado: entrada invalida para esta operacao <matrix_rows_not_uniform>

> rank(5)recusado: entrada invalida para esta operacao <matrix_required>

> rank([[a,b],[c,d]])recusado: entrada invalida para esta operacao <rank_conditions_unverified>

> rank([[a,0],[0,1]])recusado: entrada invalida para esta operacao <rank_conditions_unverified>

> rank([[sin(x),0],[0,1]])recusado: entrada invalida para esta operacao <not-proven>

> rank([[sqrt(2),0],[0,1]])recusado: entrada invalida para esta operacao <not-proven>

> rank([[1,2],[3,4]],5)recusado: entrada invalida para esta operacao <rank_arity>
```

Bare symbols give `<rank_conditions_unverified>`; non-symbolic
non-numeric entries (`sin(x)`, `sqrt(2)`) give `<not-proven>`,
like the fraction entries of §12.2.1.

### 12.6.1 Permanent: the determinant without signs

The permanent of a square matrix is the sum over permutations
of the product of one entry from each row and column, with no
signs. Where the determinant of `[[1,2],[3,4]]` is `1*4 - 2*3
= -2`, the permanent is `1*4 + 2*3 = 10`:

```text
> permanent([[1,2],[3,4]])[exato] 10

> permanent([[5]])[exato] 5

> permanent([[1,0],[0,1]])[exato] 1

> permanent([[2,1],[1,2]])[exato] 5

> permanent([[0,0],[0,0]])[exato] 0

> permanent([[1,2,3],[4,5,6],[7,8,9]])[exato] 450

> permanent([[1,2,3],[4,5,6],[7,8,10]])[exato] 463
```

The permanent is square-only, and its refusal tag names the
command:

```text
> permanent([[1,2],[3,4],[5,6]])recusado: entrada invalida para esta operacao <permanent_requires_square>

> permanent([[1,2,3],[4,5,6]])recusado: entrada invalida para esta operacao <permanent_requires_square>
```

Unlike `det`, the permanent does not generalise to symbols or
to fraction entries:

```text
> permanent([[a,b],[c,d]])recusado: entrada invalida para esta operacao <not-supported>

> permanent([[1/2,1/3],[1/4,1/5]])recusado: entrada invalida para esta operacao <not-supported>

> permanent([[1,2],[3,4]],5)recusado: entrada invalida para esta operacao <permanent_arity>
```

The decimal spelling `0.5` works where `1/2` does not
(§12.2.1), which is worth repeating here because it is
counter-intuitive: `permanent([[0.5,0],[0,1]])` is `1/2`.

**Table 12.1 — Squareness.** Which commands require a square
matrix, and what they say when the matrix is rectangular but
well-formed:

| Command | Square? | Rectangular refusal |
|---|---|---|
| `det` | yes | `<det_requires_square>` |
| `inverse` | yes | `<inverse_requires_square>` |
| `permanent` | yes | `<permanent_requires_square>` |
| `eigenvalues` | yes | `<eigen_requires_square>` |
| `eigenvectors` | yes | `<eigen_requires_square>` |
| `charpoly` | yes | `<charpoly_requires_square>` |
| `rank` | **no** | — (answers for rectangles) |
| `matmul`, `transpose` | no | `<matmul_dim_mismatch>` / structural tags |

Ragged input (`<matrix_rows_not_uniform>`) and non-list rows
(`<matrix_row_not_a_list>`) are refused before squareness is
ever considered, for every command in the table.

## 12.7 Spectral quantities: `charpoly`, `eigenvalues`, `eigenvectors`

The characteristic polynomial of `A` is `det(xI - A)`, for a
symbol `x` of your choosing. The command is

```text
charpoly(A, x)
```

and it prints the polynomial in a Horner-like factored form,
not expanded:

```text
> charpoly([[2,0],[0,3]],x)[exato] (x - 5) * x + 6

> charpoly([[1,2],[2,1]],x)[exato] (x - 2) * x - 3

> charpoly([[1,2],[3,4]],x)[exato] (x - 5) * x - 2

> charpoly([[5]],x)[exato] x - 5

> charpoly([[5]],lambda)[exato] lambda - 5

> charpoly([[2,0],[0,3]],y)[exato] (y - 5) * y + 6

> charpoly([[1,1],[0,1]],x)[exato] (x - 2) * x + 1

> charpoly([[1,2,3],[4,5,6],[7,8,9]],x)[exato] ((x - 15) * x - 18) * x

> charpoly([[2,1,0],[1,2,0],[0,0,3]],x)[exato] ((x - 7) * x + 15) * x - 9

> charpoly([[0,1,0],[0,0,1],[1,0,0]],x)[exato] x * x * x - 1
```

The variable is part of the call, not fixed: `lambda` and `y`
work as well as `x`. It must be a symbol, and it must not
already occur in the matrix:

```text
> charpoly([[1,2],[3,4]],5)recusado: entrada invalida para esta operacao <charpoly_variable_not_symbol>

> charpoly([[x,1],[0,x]],x)recusado: entrada invalida para esta operacao <invalid-argument>

> charpoly([[x,1],[0,x]],t)[exato] x^2 + t^2 - 2 * t * x
```

The last line is `(t - x)^2`, written with the matrix symbol
`x` still present. The remaining structural refusals are:

```text
> charpoly([[1,2],[3,4],[5,6]],x)recusado: entrada invalida para esta operacao <charpoly_requires_square>

> charpoly([[1,2],[3]],x)recusado: entrada invalida para esta operacao <matrix_rows_not_uniform>

> charpoly([[2,0],[0,3]])recusado: entrada invalida para esta operacao <charpoly_arity>

> charpoly([[2,0],[0,3]],x,5)recusado: entrada invalida para esta operacao <charpoly_arity>
```

Symbolic matrices are fine for `charpoly` — it is a polynomial
identity, like `det`:

```text
> charpoly([[a,0],[0,b]],x)[exato] x^2 - b * x - a * x + a * b

> charpoly([[a,b],[c,d]],x)[exato] x^2 - d * x - b * c - a * x + a * d
```

The form is unsimplified (`x^2 - d * x - b * c - a * x + a * d`,
not `x^2 - (a+d) * x + (a*d - b*c)`), but it is the same
polynomial. Compare §12.7.1: the eigenvalues of the same
general matrix are given in the closed form that the
characteristic polynomial's quadratic formula produces.

### 12.7.1 `eigenvalues`: what is proved, and what is not

`eigenvalues(A)` returns a list of the eigenvalues, with the
smaller root first in the real 2×2 examples, and with the
`I` root first in the complex example below:

```text
> eigenvalues([[2,0],[0,3]])[exato] list(2,3)

> eigenvalues([[1,2],[2,1]])[exato] list(-1,3)

> eigenvalues([[1,1],[0,1]])[exato] list(1,1)

> eigenvalues([[1,2],[3,4]])[exato] list(5/2 - 1/2 * 33^(1/2),5/2 + 1/2 * 33^(1/2))

> eigenvalues([[2,1],[1,2]])[exato] list(1,3)

> eigenvalues([[0,1],[-1,0]])[exato] list(I,0-1I)

> eigenvalues([[5]])[exato] list(5)

> eigenvalues([[0]])[exato] list(0)

> eigenvalues([[a,0],[0,b]])[exato] list(a,b)

> eigenvalues([[a,b],[c,d]])[exato] list(1/2 * (a + d - ((a + d) * (a + d) - 4 * (a * d - b * c))^(1/2)),1/2 * (a + d + ((a + d) * (a + d) - 4 * (a * d - b * c))^(1/2)))

> eigenvalues([[x,1],[0,x]])[exato] list(x,x)

> eigenvalues([[2,0,0],[0,3,0],[0,0,4]])[exato] list(2,3,4)

> eigenvalues([[1,1,0],[0,1,1],[0,0,1]])[exato] list(1,1,1)

> eigenvalues([[2,1,0],[1,2,0],[0,0,3]])[exato] list(1,3,3)

> eigenvalues([[3,1,0],[1,3,0],[0,0,2]])[exato] list(2,2,4)

> eigenvalues([[1,2,3],[4,5,6],[7,8,9]])[exato] list(0,15/2 - 3/2 * 33^(1/2),15/2 + 3/2 * 33^(1/2))

> eigenvalues([[2,0,1],[0,2,0],[1,0,2]])[exato] list(1,2,3)

> eigenvalues([[1,0,0,0],[0,2,0,0],[0,0,3,0],[0,0,0,4]])[exato] list(1,2,3,4)
```

The 3×3 successes share a shape: they are block-diagonal,
triangular, or otherwise reducible by the engine to a
quadratic; a 4×4 diagonal matrix answers just as directly
(the last transcript line). The two 3×3 failures below have no such shape, and
they are refused — even though their characteristic
polynomials are computed perfectly well by `charpoly`:

```text
> eigenvalues([[1,2,3],[4,5,6],[7,8,10]])recusado: entrada invalida para esta operacao <not-proven>

> charpoly([[1,2,3],[4,5,6],[7,8,10]],x)[exato] ((x - 16) * x - 12) * x + 3

> eigenvalues([[0,1,0],[0,0,1],[1,0,0]])recusado: entrada invalida para esta operacao <not-proven>

> charpoly([[0,1,0],[0,0,1],[1,0,0]],x)[exato] x * x * x - 1
```

The second matrix is the cyclic permutation matrix; its
characteristic polynomial is `x^3 - 1`, whose roots are the
cube roots of unity. The engine proves the polynomial and
does not prove the roots. `eigenvalues` is therefore not a
root-finder in disguise: it answers on the families it can
verify, and refuses otherwise. The structural refusals are:

```text
> eigenvalues([[1,2],[3]])recusado: entrada invalida para esta operacao <matrix_rows_not_uniform>

> eigenvalues([[1,2],[3,4],[5,6]])recusado: entrada invalida para esta operacao <eigen_requires_square>

> eigenvalues([1,2])recusado: entrada invalida para esta operacao <matrix_row_not_a_list>

> eigenvalues(5)recusado: entrada invalida para esta operacao <matrix_required>

> eigenvalues([[1,2],[3,4]],5)recusado: entrada invalida para esta operacao <eigenvalues_arity>
```

### 12.7.2 `eigenvectors`: one vector per independent direction, as printed

`eigenvectors(A)` returns a list of vectors, in the order of
the eigenvalues of §12.7.1. The vectors are *as printed*:
they are not normalised to unit length — the first vector for
`[[1,2],[2,1]]` is `(2,-2)`, not `(1,-1)`:

```text
> eigenvectors([[2,0],[0,3]])[exato] list(list(1,0),list(0,1))

> eigenvectors([[1,2],[2,1]])[exato] list(list(2,-2),list(2,2))

> eigenvectors([[1,2],[3,4]])[exato] list(list(2,(-33^(1/2) + 3) * 1/2),list(2,(33^(1/2) + 3) * 1/2))

> eigenvectors([[2,0,0],[0,3,0],[0,0,4]])[exato] list(list(1,0,0),list(0,1,0),list(0,0,1))

> eigenvectors([[2,1,0],[1,2,0],[0,0,3]])[exato] list(list(-1,1,0),list(1,1,0),list(0,0,1))

> eigenvectors([[5]])[exato] list(list(1))

> eigenvectors([[0,1],[-1,0]])[exato] list(list(1,I),list(1,-I))

> eigenvectors([[1,1],[1,1]])[exato] list(list(1,-1),list(1,1))

> eigenvectors([[1,0],[0,1]])[exato] list(list(1,0),list(0,1))

> eigenvectors([[0,0],[0,0]])[exato] list(list(1,0),list(0,1))

> eigenvectors([[a,b],[c,d]])[exato] list(list(b,1/2 * (a + d - ((a + d) * (a + d) - 4 * (a * d - b * c))^(1/2)) - a),list(b,1/2 * (a + d + ((a + d) * (a + d) - 4 * (a * d - b * c))^(1/2)) - a))

> eigenvectors([[1,0,0,0],[0,2,0,0],[0,0,3,0],[0,0,0,4]])[exato] list(list(1,0,0,0),list(0,1,0,0),list(0,0,1,0),list(0,0,0,1))
```

Do not assume one vector per eigenvalue. For the defective
matrix `[[1,1],[0,1]]`, the eigenvalue `1` has algebraic
multiplicity `2` but geometric multiplicity `1`, and the
engine returns a single vector:

```text
> eigenvalues([[1,1],[0,1]])[exato] list(1,1)

> eigenvectors([[1,1],[0,1]])[exato] list(list(1,0))

> eigenvectors([[a,b],[0,a]])[exato] list(list(1,0))

> eigenvectors([[1,1,0],[0,1,1],[0,0,1]])[exato] list(list(1,0,0))
```

The defective 3×3 Jordan block `[[1,1,0],[0,1,1],[0,0,1]]`
likewise returns a single vector, `list(list(1,0,0))`, for
its triple eigenvalue `1`. Conversely, for the identity and the zero matrix the engine
returns two basis vectors, although the eigenspace is the
whole plane. The answer is a basis *as the engine produced
it*, and its length is the number of independent directions
found, not the size of the matrix and not the multiplicity of
an eigenvalue.

`eigenvectors` fails where `eigenvalues` fails, and with one
additional tag for the case where the eigenvalues are known
but the eigenspace basis is not proved:

```text
> eigenvectors([[1,2,3],[4,5,6],[7,8,9]])recusado: entrada invalida para esta operacao <eigenspace_basis_unproven>

> eigenvectors([[1,2,3],[4,5,6],[7,8,10]])recusado: entrada invalida para esta operacao <not-proven>

> eigenvectors([[0,1,0],[0,0,1],[1,0,0]])recusado: entrada invalida para esta operacao <not-proven>

> eigenvectors([[1,2],[3,4],[5,6]])recusado: entrada invalida para esta operacao <eigen_requires_square>
```

The singular 3×3 matrix is the instructive case: `eigenvalues`
answers `list(0, 15/2 - 3/2 * 33^(1/2), 15/2 + 3/2 *
33^(1/2))`, but `eigenvectors` is refused with
`<eigenspace_basis_unproven>`. Knowing the eigenvalues does
not, by itself, give the engine the vectors.

### 12.7.3 The manual route

When `eigenvalues` refuses a 3×3 matrix, the characteristic
polynomial is still available, and `det` with a symbolic
eigenvalue does the job by hand:

```text
> det([[2-lambda,1,0],[1,2-lambda,0],[0,0,5-lambda]])[exato] -lambda^3 + 9 * lambda^2 - 23 * lambda + 15

> roots(-lambda^3+9*lambda^2-23*lambda+15,lambda)[exato] <converged> resultados:
1) 1
2) 3
3) 5
condicoes:
completude:completa
```

The eigenvalues are `1, 3, 5`, and `eigenvalues` confirms them
directly for this block-diagonal matrix:

```text
> eigenvalues([[2,1,0],[1,2,0],[0,0,5]])[exato] list(1,3,5)
```

`charpoly([[2,1,0],[1,2,0],[0,0,5]],lambda)` gives the same
polynomial in Horner form, `((lambda - 9) * lambda + 23) *
lambda - 15`. The three routes — `charpoly`, symbolic `det`,
and `roots` — agree; `eigenvalues` is the shortcut, not the
only road.

## 12.8 Vectors: `dot`, `vadd`, `vsub`, `cross` and `norm`

A vector is a list of scalars. `dot(u, v)` is the scalar
product, and it is defined for vectors of equal length:

```text
> dot([1,2],[3,4])[exato] 11

> dot([x,y],[x,y])[exato] x * x + y * y

> dot([1/2,1/3],[1/4,1/5])[exato] 23/120
```

`dot` is also the engine's matrix-times-vector form, but with
a different return type. A matrix against a vector, in either
order, returns a list of the row (or column) products, not a
scalar:

```text
> dot([[1,2],[2,2]],[1,4])[exato] list(9,10)

> dot([[a,b],[c,d]],[x,y])[exato] list(a * x + b * y,c * x + d * y)

> dot([1,4],[[1,2],[2,2]])[exato] list(9,10)

> dot([[1]],[2])[exato] list(2)
```

The dimension checks are named:

```text
> dot([1,2],[1,2,3])recusado: entrada invalida para esta operacao <dot_dim_mismatch>

> dot([1,2],[[1,2]])recusado: entrada invalida para esta operacao <dot_dim_mismatch>

> dot(5,6)recusado: entrada invalida para esta operacao <vector_required>

> dot([1,2],[3,4],[5,6])recusado: entrada invalida para esta operacao <dot_arity>

> dot([[1,2],[3,4]],[[5,6],[7,8]])recusado: entrada invalida para esta operacao <dot_element_not_scalar>

> dot([[1,2]],[[3,4]])recusado: entrada invalida para esta operacao <dot_element_not_scalar>
```

A matrix–matrix call is refused with `<dot_element_not_scalar>`:
the elements it would have to combine are lists, not scalars.

`[1,2] + [3,4]` already adds elementwise (§12.3); the named
command `vadd` gives the same result, as a list command:

```text
> vadd([1,2],[3,4])[exato] list(4,6)

> vadd([1,2,3],[4,5,6])[exato] list(5,7,9)

> vadd([1],[2])[exato] list(3)

> vadd([x,y],[1,2])[exato] list(x + 1,y + 2)

> vadd([x,y],[x,y])[exato] list(x + x,y + y)

> vadd([1/2,2],[3,1/2])[exato] list(7/2,5/2)
```

`vadd` requires two lists of the same length, and it adds
only over scalars: nested lists are left as an unevaluated
`+` inside the result:

```text
> vadd([1,2],[3])recusado: entrada invalida para esta operacao <vadd_dim_mismatch>

> vadd([1,2],[3,4,5])recusado: entrada invalida para esta operacao <vadd_dim_mismatch>

> vadd(1,2)recusado: entrada invalida para esta operacao <vadd_requires_lists>

> vadd([1,2])recusado: entrada invalida para esta operacao <vadd_arity>

> vadd([[1,2]],[[3,4]])[exato] list(list(1,2) + list(3,4))
```

There is a subtraction counterpart, `vsub`, with the same
shape and its own tags — likewise duplicating `[1,2] - [3,4]`:

```text
> vsub([1,2],[3,4])[exato] list(-2,-2)

> vsub([x,y],[1,2])[exato] list(x - 1,y - 2)

> vsub([1,2],[3])recusado: entrada invalida para esta operacao <vsub_dim_mismatch>

> vsub(1,2)recusado: entrada invalida para esta operacao <vsub_requires_lists>

> vsub([1,2])recusado: entrada invalida para esta operacao <vsub_arity>
```

There is no scalar multiplication that distributes over a
list (§12.3): `[1,2] * 3` stays an unevaluated product, even
though scalar addition and division broadcast (`[1,2] + 3`
and `[1,2] / 2` evaluate elementwise).

`cross` is the three-dimensional cross product, and `norm`
is the Euclidean length:

```text
> cross([1,2,3],[4,5,6])[exato] list(-3,6,-3)

> cross([1,2],[3,4])recusado: entrada invalida para esta operacao <cross_requires_list3>

> norm([3,4])[exato] 5

> norm([1,2,2])[exato] 3

> norm([x,y])[exato] (x * x + y * y)^(1/2)

> norm(5)recusado: entrada invalida para esta operacao <vector_required>
```

`cross` requires two lists of length `3` (`<cross_requires_list3>`
otherwise), and `norm` requires a list (`<vector_required>`
for a scalar).

## 12.9 Gradient, Jacobian, and Hessian

`grad(f, [x,y,...])` differentiates a scalar expression with
respect to each variable in the list, in the order the
variables are listed, and returns the gradient as a list:

```text
> grad(x^2*y,[x,y])[exato] list(2 * x * y,x^2)

> grad(x^2*y + sin(x*y),[x,y])[exato] list(2 * x * y + cos(x * y) * y,x^2 + cos(x * y) * x)

> grad(x^2+3*y^2,[x,y])[exato] list(2 * x,6 * y)

> grad(x^2+y^2,[x,y])[exato] list(2 * x,2 * y)

> grad(exp(x*y),[x,y])[exato] list(exp(x * y) * y,exp(x * y) * x)

> grad(x,[x])[exato] list(1)

> grad(5,[x,y])[exato] list(0,0)

> grad(x^2+y^2,[x])[exato] list(2 * x)

> grad(x*y,[x,y,z])[exato] list(y,x,0)
```

The variable list is not a suggestion about which variables
occur; it is the coordinate order. A variable that does not
occur contributes `0`, and a variable list of one gives a
one-element list. Reversing the list reverses the gradient:

```text
> grad(x^2,[y])[exato] list(0)

> grad(y^2,[x])[exato] list(0)

> jac([x^2,y^2],[y,x])[exato] list(list(0,2 * x),list(2 * y,0))
```

The first argument of `grad` must be a scalar expression. A
list is refused, with the tag the engine uses for a field
that is not a list in the opposite direction — quoted
verbatim, because the tag is part of the interface:

```text
> grad([x,y],[x])recusado: entrada invalida para esta operacao <vector_field_not_a_list>

> grad(abs(x),[x])recusado: entrada invalida para esta operacao <not-supported>
```

The structural refusals are shared with `jac` and `hess`:

```text
> grad(x^2*y)recusado: entrada invalida para esta operacao <grad_arity>

> grad(x^2*y, x)recusado: entrada invalida para esta operacao <vars_not_a_list>

> grad(x^2*y, [2])recusado: entrada invalida para esta operacao <vars_not_symbols>

> grad(x^2*y,[x,y],5)recusado: entrada invalida para esta operacao <grad_arity>
```

`jac(F, [x,y,...])` is the Jacobian. If `F` is a list, the
answer has one row per component of `F`; if `F` is a scalar,
the answer has a single row — which is to say, the Jacobian
of a scalar function is the gradient, wrapped in a list:

```text
> jac([x^2*y, x*y^2],[x,y])[exato] list(list(2 * x * y,x^2),list(y^2,x * 2 * y))

> jac(x^2*y,[x,y])[exato] list(list(2 * x * y,x^2))

> jac([x^2,y^2],[x,y])[exato] list(list(2 * x,0),list(0,2 * y))

> jac(x^2+y^2,[x,y])[exato] list(list(2 * x,2 * y))

> jac([x,y],[x,y])[exato] list(list(1,0),list(0,1))

> jac([sin(x),cos(y)],[x,y])[exato] list(list(cos(x),0),list(0,-sin(y)))

> jac(x*x,[x])[exato] list(list(x + x))
```

Rows are components, columns are variables, in the order
given. The engine does not simplify `x * 2 * y` into `2 * x *
y` and does not simplify `x + x` into `2 * x`; the Jacobian
is printed as the derivative engine produced it. The
refusals mirror `grad`:

```text
> jac(x^2*y)recusado: entrada invalida para esta operacao <jac_arity>

> jac(x^2*y,x)recusado: entrada invalida para esta operacao <vars_not_a_list>

> jac(abs(x),[x])recusado: entrada invalida para esta operacao <not-supported>
```

`hess(f, [x,y,...])` is the matrix of second derivatives. It
returns a list of two elements: the Hessian matrix itself,
and a token saying whether the engine verified that the
matrix is symmetric:

```text
> hess(x^3*y + y^2,[x,y])[exato] list(list(list(6 * x * y,3 * x^2),list(3 * x^2,2)),verified_symmetric)

> hess(x^2+y^2,[x,y])[exato] list(list(list(2,0),list(0,2)),verified_symmetric)

> hess(x^2*y,[x,y])[exato] list(list(list(2 * y,2 * x),list(2 * x,0)),verified_symmetric)

> hess(x^2+3*y^2,[x,y])[exato] list(list(list(2,0),list(0,6)),verified_symmetric)

> hess(x*y,[x,y])[exato] list(list(list(0,1),list(1,0)),verified_symmetric)

> hess(x^4+y^4,[x,y])[exato] list(list(list(12 * x^2,0),list(0,12 * y^2)),verified_symmetric)

> hess(x^2*y,[x,y,z])[exato] list(list(list(2 * y,2 * x,0),list(2 * x,0,0),list(0,0,0)),verified_symmetric)

> hess(sin(x),[x])[exato] list(list(list(-sin(x))),verified_symmetric)
```

The token is a second top-level element, not a matrix row:
`hess` returns `list(matrix, verified_symmetric)`, so the
matrix is the first element. The mixed partials are checked
for symmetry, and the engine reports the check. When the
check is not verified, the token is `reported_unverified`
and the matrix itself is printed unsimplified:

```text
> hess(log(x^2+y^2),[x,y])[exato] list(list(list(2 / (x^2 + y^2) - 4 * x * (x^2 + y^2)^(-2) * x,-4 * x * (x^2 + y^2)^(-2) * y),list(-4 * y * (x^2 + y^2)^(-2) * x,2 / (x^2 + y^2) - 4 * y * (x^2 + y^2)^(-2) * y)),reported_unverified)
```

The structure of the answer does not change between the two
cases; only the token does. Do not read `verified_symmetric`
as "this Hessian is correct" in general — it says the
symmetry check passed. The same function can return a
verified Hessian for `x^3*y + y^2` and an unverified one for
`log(x^2+y^2)`, because the second expression's derivatives
are harder to normalise, not because the mathematics differs.

The `hess` refusals are:

```text
> hess(x^2*y)recusado: entrada invalida para esta operacao <hess_arity>

> hess([x,y],[x,y])recusado: entrada invalida para esta operacao <not-supported>

> hess(x^2*y,x)recusado: entrada invalida para esta operacao <vars_not_a_list>

> hess(abs(x),[x])recusado: entrada invalida para esta operacao <not-supported>
```

### 12.9.1 Declared functions

After a declaration `f = function(x)`, the calculus commands
can be applied inside `eval(...)`, and the answer keeps the
unknown function as a formal `derivative(...)`:

```text
> f=function(x)declared: f = function(x)

> eval(grad(f(x),[x,y]))[exato] list(derivative(f(x),list(1)),0)

> eval(grad(f(x)*x,[x,y]))[exato] list(derivative(f(x),list(1)) * x + f(x),0)

> g=function(y)declared: g = function(y)

> eval(grad(f(x)+g(y),[x,y]))[exato] list(derivative(f(x),list(1)),derivative(g(y),list(1)))

> eval(jac([f(x),x^2],[x,y]))[exato] list(list(derivative(f(x),list(1)),0),list(2 * x,0))

> eval(hess(f(x),[x,y]))recusado: entrada invalida para esta operacao <derivative_chain_undetermined>
```

The second derivative of an unnamed function is refused:
`hess` of a declared function needs a chain rule the engine
will not assume. `grad` and `jac` of a declared function
answer formally, with `derivative(f(x),list(1))` standing
for $f'(x)$. The same pattern recurs for `divergence`,
`curl`, `scalar_curl`, and `classify_critical_point` in
§§12.10–12.11.

## 12.10 Divergence, curl, and the scalar curl

`divergence(F, [x,y,...])` sums the partial derivative of
each component with respect to its own variable. It works
for any number of components, as long as the field and the
variable list have the same length:

```text
> divergence([y*z, x*z + 2*y, x*y],[x,y,z])[exato] 2

> divergence([x,y,z],[x,y,z])[exato] 3

> divergence([x,y],[x,y])[exato] 2

> divergence([2*x,3*y],[x,y])[exato] 5

> divergence([x^2,y^2,z^2],[x,y,z])[exato] 2 * x + 2 * y + 2 * z

> divergence([sin(x),cos(y)],[x,y])[exato] cos(x) - sin(y)

> divergence([1,2,3],[x,y,z])[exato] 0

> divergence([x],[x])[exato] 1
```

The first example is the check that divergence is a sum of
partials, each taken with respect to its own variable:
$\partial_x(yz) + \partial_y(xz+2y) + \partial_z(xy)
= 0 + 2 + 0 = 2$. The field $[x,y,z]$ has divergence `3`,
the dimension, and a constant field has divergence `0`.

`curl(F, [x,y,z])` is three-dimensional only. The variable
list must have three entries, and the answer is a list of
three components, $(\partial_y R - \partial_z Q,
\partial_z P - \partial_x R, \partial_x Q - \partial_y P)$
for $F = (P,Q,R)$:

```text
> curl([-w*y, w*x, 0],[x,y,z])[exato] list(0,0,w + w)

> curl([y*z, x*z + 2*y, x*y],[x,y,z])[exato] list(x - x,y - y,z - z)

> curl([1,2,3],[x,y,z])[exato] list(0,0,0)

> curl([x,y,z],[x,y,z])[exato] list(0,0,0)

> curl([x^2,y^2,z^2],[x,y,z])[exato] list(0,0,0)

> curl([y, -x, 0],[x,y,z])[exato] list(0,0,-2)

> curl([sin(y), -sin(x), 0],[x,y,z])[exato] list(0,0,-cos(x) - cos(y))
```

Two printed forms deserve attention. The first example gives
`w + w`, not `2 * w`: the third component is
$\partial_x(wx) - \partial_y(-wy) = w + w$, and the engine
prints the two contributions as they arose. The second
example is the field of §12.10's first divergence example:
its curl is `list(x - x,y - y,z - z)`, which is zero
mathematically but is printed as three differences that
cancel. Do not "simplify" a `curl` answer in your head
without noting that the engine has not; for the same reason,
`divergence` and `curl` are *not* mutually exclusive checks
on the same field — this field has divergence `2` and curl
`list(x - x,y - y,z - z)`.

The refusal for a two-dimensional attempt is about the
number of variables, not the field:

```text
> curl([1,2],[x,y])recusado: entrada invalida para esta operacao <curl_needs_3_vars>

> curl([x,y,z],[x,y])recusado: entrada invalida para esta operacao <curl_needs_3_vars>

> curl(x,[x,y,z])recusado: entrada invalida para esta operacao <vector_field_not_a_list>

> curl([x,y,z],[x,y,z],5)recusado: entrada invalida para esta operacao <curl_arity>
```

`scalar_curl(P, Q, x, y)` is the two-dimensional analogue:
it returns $\partial_x Q - \partial_y P$, a scalar, with the
arguments in the order (first component, second component,
first variable, second variable):

```text
> scalar_curl(x^2, y^3, x, y)[exato] 0

> scalar_curl(x^2, x^2, x, y)[exato] 2 * x

> scalar_curl(y, x, x, y)[exato] 0

> scalar_curl(x, y, x, y)[exato] 0

> scalar_curl(x*y, x^2, x, y)[exato] 2 * x - x

> scalar_curl(0,0,x,y)[exato] 0

> scalar_curl(x^2, y^2, y, x)[exato] 2 * y - 2 * x
```

Swapping the last two arguments swaps the roles of the
variables and changes the answer, as the last line shows:
`scalar_curl(x^2, y^2, y, x)` is $\partial_y(y^2) -
\partial_x(x^2) = 2y - 2x$. The refusals:

```text
> scalar_curl(x^2,y^3,x)recusado: entrada invalida para esta operacao <scalar_curl_arity>

> scalar_curl(abs(x),y^3,x,y)recusado: entrada invalida para esta operacao <scalar_curl_absent>

> scalar_curl(x^2,y^3,5,y)recusado: entrada invalida para esta operacao <variable_expected_got_value>

> scalar_curl(x^2,y^3,x,y,5)recusado: entrada invalida para esta operacao <scalar_curl_arity>
```

The `divergence` and `curl` refusals for malformed fields:

```text
> divergence(x,[x])recusado: entrada invalida para esta operacao <vector_field_not_a_list>

> divergence([x,y],[x,y,z])recusado: entrada invalida para esta operacao <vector_field_length_mismatch>

> divergence([x,y,z],[x,y])recusado: entrada invalida para esta operacao <vector_field_length_mismatch>

> divergence([x,y],[x,y],5)recusado: entrada invalida para esta operacao <divergence_arity>
```

`abs` is refused by every vector-calculus command in this
section, with `<not-supported>` for `grad`, `jac`, `hess`,
`divergence`, and `curl`, and with the distinct tag
`<scalar_curl_absent>` for `scalar_curl`. That qualification
is for `abs` *inside* a field list, as in
`divergence([abs(x),y],[x,y])`. A bare scalar `abs(...)` passed
as the whole field gives `<vector_field_not_a_list>` instead:

```text
> divergence(abs(x),[x])recusado: entrada invalida para esta operacao <vector_field_not_a_list>

> curl(abs(x),[x,y,z])recusado: entrada invalida para esta operacao <vector_field_not_a_list>

> divergence([abs(x),y],[x,y])recusado: entrada invalida para esta operacao <not-supported>
```

With declared functions, inside `eval(...)`, the formal
derivative appears in place of a value:

```text
> f=function(x)declared: f = function(x)

> eval(divergence([f(x),y],[x,y]))[exato] derivative(f(x),list(1)) + 1

> eval(curl([x,y,f(x)],[x,y,z]))[exato] list(0,-derivative(f(x),list(1)),0)

> g=function(y)declared: g = function(y)

> eval(scalar_curl(g(y),x^2,x,y))[exato] 2 * x - derivative(g(y),list(1))
```

## 12.11 `classify_critical_point`

`classify_critical_point(f, [point], [x,y,...])` takes a
function, a point, and the variable list, and returns a list
whose first element is a classification token and whose
second element is the value of the function at the point:

```text
> classify_critical_point(x^3 - 3*x + y^3 - 3*y, [1,1],[x,y])[exato] list(strict_min,-4)

> classify_critical_point(x*y,[0,0],[x,y])[exato] list(saddle,0)

> classify_critical_point(x^2+y^2,[0,0],[x,y])[exato] list(strict_min,0)

> classify_critical_point(-x^2-y^2,[0,0],[x,y])[exato] list(strict_max,0)

> classify_critical_point(x^2-y^2,[0,0],[x,y])[exato] list(saddle,0)

> classify_critical_point(y^2 + x,[0,0],[x,y])[exato] list(not_a_critical_point,0)

> classify_critical_point(x^2+y^2,[1,0],[x,y])[exato] list(not_a_critical_point,1)

> classify_critical_point(x^2+y^2,[1,1],[x,y])[exato] list(not_a_critical_point,2)

> classify_critical_point(x^2,[0],[x])[exato] list(strict_min,0)

> classify_critical_point(-x^2,[0],[x])[exato] list(strict_max,0)

> classify_critical_point(x^3-3*x, [1],[x])[exato] list(strict_min,-2)

> classify_critical_point(x^3-3*x, [-1],[x])[exato] list(strict_max,2)
```

The second element is $f$ at the point, not a derivative
and not a Hessian determinant. For `x^3 - 3*x + y^3 - 3*y`
at `[1,1]` it is $-2 + -2 = -4$. The tokens are:

| Token | Meaning as printed |
|---|---|
| `strict_min` | a local minimum that the engine has verified |
| `strict_max` | a local maximum that the engine has verified |
| `saddle` | a saddle point, e.g. `x*y` at `[0,0]` |
| `degenerate` | the point is critical but the test is inconclusive |
| `not_a_critical_point` | the gradient does not vanish at the point |
| `unverified` | the engine could not decide |

The `degenerate` token is the one to read carefully. It
reports inconclusiveness of the test, not the mathematical
nature of the point:

```text
> classify_critical_point(x^4 + y^4,[0,0],[x,y])[exato] list(degenerate,0)

> classify_critical_point(x^3,[0],[x])[exato] list(degenerate,0)

> classify_critical_point(x^3-3*x,[0],[x])[exato] list(not_a_critical_point,0)
```

$x^4 + y^4$ has a strict minimum at the origin, but its
Hessian there is the zero matrix, and the engine reports
`degenerate` rather than `strict_min`. `x^3` at `0` is a
critical point with a zero second derivative, and it is
likewise `degenerate`. The classification is what the
second-derivative test, as implemented, has proved — not an
idealised classification by eye. Compare `hess(x^4+y^4,[x,y])`
in §12.9: the Hessian is `12 * x^2` and `12 * y^2` on the
diagonal, which vanishes at `[0,0]`, and the classifier's
answer follows from that.

The command refuses on shape errors, and on a point that
does not match the variable list:

```text
> classify_critical_point(x^2+y^2,[1],[x,y])recusado: entrada invalida para esta operacao <classify_point_dim_mismatch>

> classify_critical_point(x^2+y^2,x,[x,y])recusado: entrada invalida para esta operacao <classify_point_not_a_vector>

> classify_critical_point(x^2+y^2,[[1],[2]],[x,y])recusado: entrada invalida para esta operacao <classify_point_not_a_vector>

> classify_critical_point(x^2+y^2,[0,0],[x])recusado: entrada invalida para esta operacao <classify_point_dim_mismatch>

> classify_critical_point(x^2+y^2,[0,0],x)recusado: entrada invalida para esta operacao <vars_not_a_list>

> classify_critical_point(x^2+y^2,[0,0],[x,y],5)recusado: entrada invalida para esta operacao <classify_critical_point_arity>
```

A function that is not defined at the point gives a bare
`unverified`, not a list — this is the one case where the
return shape changes:

```text
> classify_critical_point(1/(x*y),[0,0],[x,y])[exato] unverified

> classify_critical_point(abs(x),[0],[x])[exato] list(unverified,0)
```

Transcendental functions at a point give `[aproximado]`
answers, not `[exato]`:

```text
> classify_critical_point(sin(x),[0],[x])[aproximado] list(unverified,(0.000000 ± 0.000001))

> classify_critical_point(exp(x),[0],[x])[aproximado] list(unverified,(1.000000 ± 0.000001))

> classify_critical_point(x^2+y^2+sin(x),[0,0],[x,y])[aproximado] list(unverified,(0.000000 ± 0.000001))
```

The value is digitised to six places, and the classification
is `unverified`: the engine evaluates the function at the
point numerically, but it does not claim a critical-point
classification for a transcendental function on this path.
With a declared function, inside `eval(...)`:

```text
> f=function(x)declared: f = function(x)

> eval(classify_critical_point(f(x),[0],[x]))[exato] list(unverified,f(0))
```

The value is left as `f(0)`, and the token is `unverified`.
The polynomial cases are the reliable ones; the
transcendental and declared cases are reported as
unverified, in the engine's own words.

## 12.12 Linear programming: `lp_minimize` and `lp_maximize`

`lp_minimize(cost, A, b, senses)` and `lp_maximize(cost, A,
b, senses)` solve a linear program with variables
$x_1, \ldots, x_n$ (unnamed, in cost order), objective
$\sum_i \text{cost}_i x_i$, and one constraint per row of
$A$:

```text
A * x  (sense)  b
```

The senses are a list of bare tokens, one per constraint:
`at_most` for $\le$, `at_least` for $\ge$, and `equal` for
$=$. The answer is
`list(list(solution), value)` — the point first, the
objective value second:

```text
> lp_minimize([3,2], [[1,2],[2,1]], [6,8], [at_most, at_most])[exato] list(list(0,0),0)

> lp_maximize([3,2], [[1,2],[2,1]], [6,8], [at_most, at_most])[exato] list(list(10/3,4/3),38/3)

> lp_maximize([1,1], [[1,1]], [4], [at_most])[exato] list(list(4,0),4)

> lp_minimize([1,1], [[1,1]], [4], [equal])[exato] list(list(4,0),4)

> lp_minimize([1,1], [[1,1],[1,0]], [4,1], [at_most,equal])[exato] list(list(1,0),1)

> lp_minimize([1,1], [[1,1]], [4], [at_most])[exato] list(list(0,0),0)

> lp_minimize([1,1], [[1,1]], [4], [at_least])[exato] list(list(4,0),4)

> lp_minimize([1], [[1]], [2], [at_least])[exato] list(list(2),2)

> lp_minimize([1], [[1]], [2], [at_most])[exato] list(list(0),0)

> lp_maximize([1], [[1]], [2], [at_least])recusado: entrada invalida para esta operacao <unbounded>

> lp_minimize([1,2], [[1,1]], [4], [at_most])[exato] list(list(0,0),0)

> lp_maximize([1,2], [[1,1]], [4], [at_most])[exato] list(list(0,4),8)

> lp_minimize([1,2], [[1,1]], [4], [at_least])[exato] list(list(4,0),4)

> lp_maximize([1,2,3], [[1,1,1]], [6], [at_most])[exato] list(list(0,0,6),18)

> lp_maximize([1/2,1/3], [[1,1]], [1], [at_most])[exato] list(list(1,0),1/2)

> lp_maximize([1,1], [[1,0],[0,1]], [1,1], [at_most, at_most])[exato] list(list(1,1),2)
```

The first example is the sanity check: minimising
$3x_1 + 2x_2$ subject to $x_1 + 2x_2 \le 6$ and $2x_1 + x_2
\le 8$ gives the origin, value `0`. The same program
maximised gives the intersection of the two constraint
lines, `list(10/3,4/3)`, with value `38/3`. The
`at_least` variant of the second example forces
$x_1 + x_2 \ge 4$, and the minimiser is `(4,0)` — the
engine returns a point on the boundary, and it does not
flag that other points on $x_1 + x_2 = 4$ have the same
value.

The variables are non-negative. This is not written in any
help text, but it is forced by pairs of answers that would
be unbounded without it:

```text
> lp_maximize([-1], [[1]], [2], [at_most])[exato] list(list(0),0)

> lp_minimize([-1], [[1]], [2], [at_most])[exato] list(list(2),-2)

> lp_minimize([1], [[1]], [-1], [at_least])[exato] list(list(0),0)
```

Maximising $-x$ subject to $x \le 2$ with $x$ unrestricted
would be unbounded below (send $x$ to $-\infty$); the
engine returns `0` at `x = 0`. Minimising $-x$ subject to
$x \le 2$ returns `-2` at `x = 2`, not unbounded. And
minimising $x$ subject to $x \ge -1$ returns `0`, not
`-1`. The only reading consistent with all three is
$x \ge 0$ for every variable. Conversely, when a problem
*is* unbounded even with $x \ge 0$, the engine refuses
with `<unbounded>`:

```text
> lp_maximize([1], [[1]], [2], [at_least])recusado: entrada invalida para esta operacao <unbounded>

> lp_maximize([1], [[-1]], [2], [at_most])recusado: entrada invalida para esta operacao <unbounded>
```

Infeasibility is refused with `<infeasible>`:

```text
> lp_maximize([1,1], [[1,1]], [-1], [at_most])recusado: entrada invalida para esta operacao <infeasible>
```

Here $x_1 + x_2 \le -1$ with $x_1, x_2 \ge 0$ has no
solution. Note the contrast with
`lp_minimize([1,1], [[1,1]], [-1], [at_least])`, which
answers `list(list(0,0),0)`: $x_1 + x_2 \ge -1$ is satisfied
by the origin. An `equal` constraint with an impossible
right-hand side is likewise infeasible:

```text
> lp_minimize([1], [[1]], [-1], [equal])recusado: entrada invalida para esta operacao <infeasible>
```

The shape checks are named, and they distinguish the
dimensions of the three lists from each other:

```text
> lp_minimize([1], [[1]], [2])recusado: entrada invalida para esta operacao <lp_minimize_arity>

> lp_maximize([1], [[1]], [2])recusado: entrada invalida para esta operacao <lp_maximize_arity>

> lp_minimize([1], [[1]], [2], [foo])recusado: entrada invalida para esta operacao <lp_sense_unknown>

> lp_minimize([1], [[1]], [2], [le])recusado: entrada invalida para esta operacao <lp_sense_unknown>

> lp_minimize([1,1], [[1,1]], [4], [at_most, at_most])recusado: entrada invalida para esta operacao <lp_senses_dim_mismatch>

> lp_minimize([1,1], [[1]], [2], [at_most])recusado: entrada invalida para esta operacao <lp_cost_dim_mismatch>

> lp_minimize([1], [[1,2]], [2], [at_most])recusado: entrada invalida para esta operacao <lp_cost_dim_mismatch>

> lp_minimize([x], [[1]], [2], [at_most])recusado: entrada invalida para esta operacao <not-supported>

> lp_minimize([1], [[x]], [2], [at_most])recusado: entrada invalida para esta operacao <not-supported>

> lp_minimize([1], [[1]], [x], [at_most])recusado: entrada invalida para esta operacao <not-supported>

> lp_maximize([1], [[1]], [2,3], [at_most])recusado: entrada invalida para esta operacao <lp_rhs_dim_mismatch>

> lp_minimize(1, [[1]], [2], [at_most])recusado: entrada invalida para esta operacao <lp_cost_requires_list>

> lp_minimize([1], [[1]], 2, [at_most])recusado: entrada invalida para esta operacao <lp_rhs_requires_list>

> lp_minimize([1], [1], [2], [at_most])recusado: entrada invalida para esta operacao <matrix_row_not_a_list>
```

The three senses are `at_most`, `at_least` and `equal`; `le` and `ge` are
`<lp_sense_unknown>`, as is a nested sense list. The senses
list must have one entry per row of `A`, and the cost list
must have one entry per column of `A`; a non-list `A` row gives
`<matrix_row_not_a_list>`. Symbolic entries are
not supported in any of the three numeric lists. Unlike the
spectral commands of §12.2.1, fractions *are* accepted in
linear programming:

```text
> lp_maximize([1,1], [[1,1]], [1/2], [at_most])[exato] list(list(1/2,0),1/2)
```

The two commands differ only in the direction of the
optimisation. Everything else — the shape, the senses, the
non-negativity, the return form — is shared.

## 12.13 Worked routes

### 12.13.1 Verifying an eigenvector by hand

`eigenvectors` gives a vector; `matmul` checks it. For
$A = [[2,1,0],[1,2,0],[0,0,5]]$ the eigenvalues are `1, 3,
5`, and the three vectors are checked by multiplying:

```text
> eigenvalues([[2,1,0],[1,2,0],[0,0,5]])[exato] list(1,3,5)

> eigenvectors([[2,1,0],[1,2,0],[0,0,5]])[exato] list(list(-1,1,0),list(1,1,0),list(0,0,1))

> matmul([[2,1,0],[1,2,0],[0,0,5]],[[1],[1],[0]])[exato] list(list(3),list(3),list(0))

> matmul([[2,1,0],[1,2,0],[0,0,5]],[[1],[-1],[0]])[exato] list(list(1),list(-1),list(0))

> matmul([[2,1,0],[1,2,0],[0,0,5]],[[0],[0],[1]])[exato] list(list(0),list(0),list(5))
```

The first product is `3 * (1,1,0)`; the second is
`1 * (1,-1,0)`; the third is `5 * (0,0,1)`. The first
eigenvector as printed, `(-1,1,0)`, is the negative of the
vector used in the second product — the same direction, and
the engine does not normalise either. Verification is a
`matmul` and a comparison with the eigenvalue times the
vector; there is no `is_eigenvector` command, and none is
needed.

### 12.13.2 A least-squares chain

The normal equations for a fit can be built from the
commands of §12.3 and §12.5, in a chain of four lines:

```text
> transpose([[1,0],[1,1],[1,2],[1,3]])[exato] list(list(1,1,1,1),list(0,1,2,3))

> matmul([[1,1,1,1],[0,1,2,3]],[[1],[2],[2],[4]])[exato] list(list(9),list(18))

> inverse([[4,6],[6,14]])[exato] list(list(7/10,-3/10),list(-3/10,1/5))

> matmul(inverse([[4,6],[6,14]]),[[9],[18]])[exato] list(list(9/10),list(9/10))
```

The design matrix is $[[1,0],[1,1],[1,2],[1,3]]$ (a constant
and a slope), its transpose times the data vector gives
`[[9],[18]]`, the inverse of the $2\times 2$ normal matrix
gives the coefficients, and the final product gives
`9/10, 9/10`. No single command fits a line; the chain of
`transpose`, `matmul`, `inverse`, `matmul` does, and each
step's answer is printed before the next is attempted.

### 12.13.3 Gradient, Hessian, and classification together

`grad`, `hess`, and `classify_critical_point` answer three
different questions about the same point, and they should
be read together:

```text
> grad(x^3-3*x+y^3-3*y,[x,y])[exato] list(3 * x^2 - 3,3 * y^2 - 3)

> hess(x^3-3*x+y^3-3*y,[x,y])[exato] list(list(list(6 * x,0),list(0,6 * y)),verified_symmetric)

> classify_critical_point(x^3-3*x+y^3-3*y,[1,1],[x,y])[exato] list(strict_min,-4)
```

The gradient vanishes at `[1,1]` ($3-3=0$ in each
component), the Hessian there is $6I$ (positive definite),
and the classifier reports `strict_min` with the value
$-4$. At `[0,0]` the gradient is `list(-3,-3)` and the point
is not critical at all, which is what
`classify_critical_point(x^3-3*x,[0],[x])` reports as
`list(not_a_critical_point,0)`. The classifier is a
shortcut for the combination; `grad` and `hess` are the
evidence, and both are available when you want to see it.

## Summary

- A matrix is a list of lists, `[[1,2],[3,4]]`; a vector is
  a list of scalars. Rows must be lists and must be uniform
  in length, or the refusal is `<matrix_row_not_a_list>` or
  `<matrix_rows_not_uniform>` before any arithmetic.
- `[exato]` rationals print exactly — as fractions such as
  `1/3` and `23/120`, or as exact terminating decimals such
  as `0.1` for `1/10` — never rounded to two decimals.
  `format canonical` prints terminating rationals as
  fractions (`1/10`, `49/20`). `numv` gives a genuine
  `[aproximado]` decimal for scalars only. The spelling `0.5`
  and the spelling `1/2` print identically but are treated
  differently by `eigenvalues`, `charpoly`, `rank`,
  `permanent`, and `inverse`.
- `matmul` works for rectangles; `transpose` swaps rows and
  columns; `+`, `-`, `/`, and `^` on lists are elementwise
  (a scalar broadcasts), while `*` between two lists refuses
  with `<mul_list_operands_use_dot_or_matmul>` — use `dot` or
  `matmul`. The named commands `vadd`, `vsub`, `cross`, and
  `norm` cover the same vector operations by name.
- `det`, `inverse`, `permanent`, `eigenvalues`,
  `eigenvectors`, and `charpoly` are square-only, each with
  its own `<..._requires_square>` tag. `rank` is the
  exception: it answers for rectangular matrices.
- The determinant is a polynomial and answers in symbols;
  the inverse is a rational function and refuses symbolic
  entries with `<inverse_conditions_unverified>` rather
  than assuming non-vanishing.
- `charpoly(A, x)` is `det(xI - A)` in Horner form, for a
  variable of your choice that does not occur in `A`.
  `eigenvalues` answers on the families it can verify and
  refuses with `<not-proven>` otherwise; `eigenvectors`
  returns a basis as printed, one vector per independent
  direction, not one per eigenvalue.
- `grad`, `jac`, and `hess` take the variable list as the
  coordinate order. `hess` returns `list(matrix,
  verified_symmetric)` or `list(matrix,
  reported_unverified)`; the second element is a check
  token, not a matrix row.
- `divergence` sums partials; `curl` is three-dimensional
  only and prints its components as they arose (`w + w`,
  `x - x`); `scalar_curl(P, Q, x, y)` is $\partial_x Q -
  \partial_y P$.
- `classify_critical_point` returns `list(token, f(point))`
  with tokens `strict_min`, `strict_max`, `saddle`,
  `degenerate`, `not_a_critical_point`, and `unverified`.
  `degenerate` reports an inconclusive test, not a
  mathematical classification.
- `lp_minimize` and `lp_maximize` take `(cost, A, b,
  senses)` with senses `at_most`, `at_least` and `equal`,
  assume $x \ge 0$, and return `list(list(point), value)`.
  The refusals include `<unbounded>`, `<infeasible>`,
  `<lp_sense_unknown>`, `<lp_senses_dim_mismatch>`,
  `<lp_cost_dim_mismatch>`, `<lp_rhs_dim_mismatch>`,
  `<lp_cost_requires_list>`, and `<lp_rhs_requires_list>`.

With the shapes kept apart — vector, matrix, and list of
lists — and with the square-only commands distinguished
from `rank`, the linear algebra of this chapter is a
matter of reading the tags: every answer either is a value,
or is a named refusal that says exactly which structural
assumption failed.
