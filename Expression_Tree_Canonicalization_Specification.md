# Expression Tree and Canonicalization

**Conceptual specification and acceptance tests | `algebra` module (C++20)**

**Objective:** Define the expected behavior of the expression tree and canonicalization without providing code, algorithms, or implementation details.

## 1. Context and Scope

The current module represents expressions as trees with `Number` and `Variable` leaves; `Neg`, `Add`, `Sub`, `Mul`, `Div`, `Pow`, and `Apply` nodes; and supports `parse`, `simplify`, `expand`, `normalize`, and structural matching. This document describes the conceptual evolution of two components without, by definition, changing the semantics of those existing APIs.

The focus is to establish the distinction between syntactic structure and algebraic equivalence, and to provide verifiable tests. Symbolic integration, general factorization, new functions, and a rewrite-rule engine are outside the scope of this document.

## 2. Expression Tree

An **Expression Tree** is a structured representation of a mathematical expression. Leaf nodes represent numbers or variables; internal nodes represent operations or function applications. The structure preserves operand relationships, precedence, and grouping.

### 2.1 Structural Examples

| Expression | Structural interpretation |
|---|---|
| `x + 2*y` | `Add(x, Mul(2, y))` |
| `(x + 2)*y` | `Mul(Add(x, 2), y)` |
| `sin(x + 1)` | `Apply(sin, Add(x, 1))` |
| `-(x^2)` | `Neg(Pow(x, 2))` |

Two trees may be different even when they represent the same mathematical value. For example, `Add(x, y)` and `Add(y, x)` are structurally different before canonicalization.

### 2.2 Expected Properties

The tree should distinguish node types, retain every function argument, respect the precedence determined by the parser, support structural comparison, and provide a representation from which the expression can be reconstructed without changing its meaning. Structural comparison should **not** assume commutativity.

### 2.3 Acceptance Tests — Expression Tree

| ID | Input | Expected result |
|---|---|---|
| ET-01 | `2*x + 3` | Root is `Add`; one child is `Mul(2, x)` and the other is `Number(3)`. |
| ET-02 | `(x + 2)*y` | Root is `Mul`; left child is `Add(x, 2)`. |
| ET-03 | `x^2^3` | Right-associative exponentiation: `Pow(x, Pow(2, 3))`. |
| ET-04 | `f(x,y,z)` | `Apply` named `f` with three ordered arguments. |
| ET-05 | Compare `x+y` and `y+x` | They are **not** structurally equal. |
| ET-06 | `-x^2` | `Neg(Pow(x, 2))`, according to the intended precedence. |
| ET-07 | `x(y+1)` | Implicit multiplication: `Mul(x, Add(y, 1))`. |

## 3. Canonicalization

**Canonicalization** transforms expressions into a standardized form. Its purpose is to ensure that expressions considered equivalent under an **explicitly defined set of rules** receive the same representation. It does **not** mean deciding every possible mathematical equivalence.

For example, `x+y` and `y+x` can have the same canonical representation by commutativity; `(x+y)+z` and `x+(y+z)` can have the same representation by associativity. A stable operand order prevents multiple representations of the same sum or product.

### 3.1 Relationship to Existing Operations

The module already provides `simplify` (identities, like-term combination, ordering), `expand` (distribution), and `normalize` (currently equivalent to expansion followed by simplification).

The new canonicalization step should be conceptually defined as **structural standardization**, distinct from algebraic expansion. Canonicalizing `(x+1)*(x+2)` does not need to produce `x^2+3*x+2`.

### 3.2 Properties and Limits

A canonical form should be:

- **Deterministic:** the same expression and assumptions produce the same result.
- **Idempotent:** `C(C(e))` is structurally equal to `C(e)`.
- **Semantics-preserving:** the expression retains its mathematical value within the accepted domain.
- **Stable:** operand ordering is consistent and documented, even if the precise ordering policy is left to the project.

It is important to distinguish universally valid rules from **conditional rules**:

- `x/x = 1` requires `x != 0`.
- `sqrt(x^2) = x` does not hold for every real `x`; in general, `sqrt(x^2) = |x|`.
- `x^0 = 1` requires care at `0^0`.

Such transformations must not be treated as universally valid without explicit domain assumptions.

### 3.3 Acceptance Tests — Canonicalization

Here `C(e)` denotes canonicalization of expression `e`. Tests comparing canonical results require **structural equality after canonicalization**, not merely equality after numeric evaluation.

| ID | Inputs | Expected behavior |
|---|---|---|
| CA-01 | `x+y` ; `y+x` | Same canonical form. |
| CA-02 | `(x+y)+z` ; `x+(y+z)` | Same canonical form. |
| CA-03 | `x*y` ; `y*x` | Same canonical form. |
| CA-04 | `(x*y)*z` ; `x*(y*z)` | Same canonical form. |
| CA-05 | `x+0` ; `x` | Same canonical form. |
| CA-06 | `1*x` ; `x` | Same canonical form. |
| CA-07 | `x+x` ; `2*x` | Same canonical form **if** like-term combination is included in the canonicalization contract. |
| CA-08 | `(x+1)*(x+2)` | Canonicalization alone does **not** require expansion. |
| CA-09 | `C(C(x+y))` ; `C(x+y)` | Structurally equal results (idempotence). |
| CA-10 | `f(x,y)` ; `f(y,x)` | Generally distinct canonical forms: do not assume the function is symmetric. |
| CA-11 | `x/x` ; `1` | Do not assert equivalence without the assumption `x != 0`. |
| CA-12 | `sqrt(x^2)` ; `x` | Do not assert equivalence for unrestricted real `x`. |

### 3.4 Additional Acceptance Tests — Canonicalization

The following tests extend CA-01–CA-12. Unless explicitly marked **optional**, all equalities refer to **structural equality of the canonicalized results** (`C(left)` and `C(right)`). No particular output text or internal tree layout is prescribed.

#### Associativity, commutativity, and ordering

| ID | Inputs | Expected behavior |
|---|---|---|
| CA-13 | `z+x+y` ; `y+z+x` | Same canonical form, independently of initial term order. |
| CA-14 | `(a+b)+(c+d)` ; `d+(c+(b+a))` | Same canonical form despite different grouping and order. |
| CA-15 | `z*x*y` ; `y*(x*z)` | Same canonical form. |
| CA-16 | `(a*b)*(c*d)` ; `d*(b*(a*c))` | Same canonical form. |
| CA-17 | `x+(y*z)` ; `(x+y)*z` | Different canonical forms: addition and multiplication must not be confused. |
| CA-18 | `f(x+y,z)` ; `f(y+x,z)` | Same canonical form: argument expressions are canonicalized recursively, while argument positions remain fixed. |
| CA-19 | `f(x,y)` ; `f(y,x)` | Different canonical forms unless `f` has an explicitly declared symmetry property. |

#### Identity elements, grouping, and signs

| ID | Inputs | Expected behavior |
|---|---|---|
| CA-20 | `(x+0)+y` ; `y+x` | Same canonical form. |
| CA-21 | `(x*1)*y` ; `y*x` | Same canonical form. |
| CA-22 | `0*x` ; `0` | **Optional (algebraic simplification):** same canonical form only if zero-product elimination belongs to the contract. |
| CA-23 | `-(-x)` ; `x` | **Optional (sign simplification):** same canonical form if double negation is canonicalized. |
| CA-24 | `x-y` ; `x+(-y)` | **Optional (subtraction normalization):** same canonical form if subtraction is represented consistently as addition of a negation. |
| CA-25 | `(-x)*y` ; `-(x*y)` | **Optional (sign normalization):** same canonical form if minus signs are normalized across products. |
| CA-26 | `x+(-y)` ; `x+y` | Different canonical forms in general. |

#### Powers, repeated terms, and expansion boundaries

| ID | Inputs | Expected behavior |
|---|---|---|
| CA-27 | `x^2*y` ; `y*x^2` | Same canonical form due to multiplication commutativity. |
| CA-28 | `(x^2)*x` ; `x^3` | **Optional (power collection):** same canonical form if exponent-combination rules are included. |
| CA-29 | `x+x+x` ; `3*x` | **Optional (like-term combination):** same canonical form if coefficient collection is included. |
| CA-30 | `2*x+3*x` ; `5*x` | **Optional (like-term combination):** same canonical form if coefficient collection is included. |
| CA-31 | `(x+y)^2` ; `x^2+2*x*y+y^2` | Not required to match: canonicalization need not expand powers. |
| CA-32 | `x*(y+z)` ; `x*y+x*z` | Not required to match: distributive expansion is outside structural canonicalization. |
| CA-33 | `x^2^3` ; `x^(2^3)` | Same canonical form: both inputs parse with right-associative exponentiation. |
| CA-34 | `(x^2)^3` ; `x^(2^3)` | Do not identify as equivalent in general. |

#### Nested functions and domain-sensitive equivalences

| ID | Inputs | Expected behavior |
|---|---|---|
| CA-35 | `sin(x+y)` ; `sin(y+x)` | Same canonical form: canonicalization recurses inside function arguments. |
| CA-36 | `f(g(x+y),z)` ; `f(g(y+x),z)` | Same canonical form through nested calls. |
| CA-37 | `f(x,y,z)` ; `f(x,z,y)` | Different canonical forms: positional arguments must be preserved. |
| CA-38 | `x/x` ; `1` | Must not be identified as equivalent without `x != 0`. |
| CA-39 | `sqrt(x^2)` ; `x` | Must not be identified as equivalent for unrestricted real `x`. |
| CA-40 | `x^0` ; `1` | Do not impose this equality for unrestricted `x` when `x=0` is possible and `0^0` has no defined value in the chosen semantics. |
| CA-41 | `(x*y)/y` ; `x` | Must not be identified as equivalent without `y != 0`. |
| CA-42 | `log(x*y)` ; `log(x)+log(y)` | Not required to match; the identity needs domain restrictions in the real setting. |

#### Stability and regression properties

| ID | Inputs | Expected behavior |
|---|---|---|
| CA-43 | `C(z+x+y)` ; `C(C(z+x+y))` | Structurally equal results (idempotence). |
| CA-44 | `C(x*(y+z))` applied repeatedly | Repeated canonicalization yields no additional structural changes after the first pass. |
| CA-45 | `C(f(z+x,g(b*a)))` | Every eligible nested sum/product uses the same ordering policy as at the root. |
| CA-46 | `C(x+y)` evaluated at numeric substitutions for `x` and `y` | Preserves the original value wherever evaluation is defined. |
| CA-47 | `C((x+y)*z)` and `C(z*(y+x))` | Structurally equal; applies commutativity and associativity recursively without requiring distribution. |
| CA-48 | `C(f(x,y))` and `C(f(y,x))` | Remain structurally distinct for an uninterpreted positional function `f`. |

**Test interpretation:** An **optional** test becomes mandatory only if the project explicitly adopts that transformation as part of canonicalization rather than leaving it to `simplify`. “Not required to match” means the test must not demand equality; it does not forbid a separately specified, domain-safe algebraic normalization feature. “Must not be identified” means equivalence would be unsound under the stated unrestricted assumptions.

## 4. Interaction Between the Concepts

The logical flow is:

**Input text → Expression Tree → Canonicalization → Standardized tree → Structural comparison, matching, or other manipulations**

The parser recognizes the expression; canonicalization removes representational differences. This can make future matching easier, but it does not automatically replace full associative-commutative matching in every scenario.

## 5. General Acceptance Criteria

The conceptual design is validated when:

1. Parsing and grouping produce the expected trees.
2. Structural equality remains distinguishable from equality after canonicalization.
3. Sums and products equivalent by associativity and commutativity obtain stable canonical forms.
4. Applying canonicalization twice does not change the result.
5. Canonicalization never introduces invalid equivalences without appropriate domain assumptions.

## 6. Scope Note

The choice of internal representation, ordering algorithms, and node types remains open. The tests above specify **observable outcomes**, not how to implement them. Like-term combination is optional and should be explicitly included in the canonicalization contract if desired, rather than conflated with the existing simplification behavior.
