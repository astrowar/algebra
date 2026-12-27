# Node families — inventário gerado a partir do código

Arquivo previsto na Fase 14 (`docs/nodes_passo2.md` §16). **Nenhum número aqui é
de memória:** famílias, subtipos e contagens foram lidos dos enums de
`include/symmath/core/node/` e do catálogo em `src/internal/fn_catalog.cpp`, e
as ocorrências de despacho foram contadas com `grep -rho '<Enum>::' src/` sobre o
HEAD medido (`98c082c7`). Para regenerar, repita as leituras da seção
[Como regenerar](#como-regenerar); este documento é artefato derivado — se um enum
mudar, regenere antes de confiar nas tabelas.

## Resumo medido

- Famílias (`NodeFamily`): **10** reais + sentinela `Count` — `Numeric`, `Atomic`, `Algebraic`, `Functional`, `Evaluation`, `Structural`, `Calculus`, `LinearAlgebra`, `Logic`, `Quantum`.
- Subtipos reais: **33** (um `Count` sentinela por família, nunca instanciável).
- Reservados (válidos, não construtíveis): **6** — `Numeric::SpecialFunction`, `LinearAlgebra::Tensor` e a família inteira `Quantum` (4 subtipos). Construtíveis: **27**.
- `FnKind`: **33** entradas (`None` + 32 funções). `src/internal/fn_catalog.cpp` (`kTable`): **20** entradas; fora do catálogo: **12** (`Gamma`, `Abs`, `Floor`, `Sign`, `BigO`, `Binomial`, `HarmonicNumber`, `PolyGamma`, `Ceiling`, `BesselJ`, `BesselY`, `Conj`).
- `RelationKind` (payload de `Logic::Relation`/`Logic::LogicalOp`): **9** — `Equal`, `NotEqual`, `Less`, `Greater`, `GreaterEq`, `LessEq`, `And`, `Or`, `Not`.

Validação e reserva vivem em `src/core/node/node_identity.cpp`
(`is_valid`/`is_reserved_identity`/`is_constructible_identity`); nomes estáveis
`familia.subtipo` vêm de `node_identity_name`; registro central (nomes +
propriedades + reserva) em `src/core/node/node_descriptor.cpp`
(`describe`/`all_node_descriptors`). Propriedades por identidade: `node_properties.md`.
Ciclo de vida do payload: `payload_lifetime.md`.

## Famílias

| Família | Enum | Subtipos reais | Reservados | Ocorrências `Enum::` em `src/` | Arquivos |
|---|---|---:|---|---:|---:|
| `Algebraic` | `AlgebraicNodeType` | 4 | — | 1044 | 75 |
| `Atomic` | `AtomicNodeType` | 2 | — | 353 | 65 |
| `Calculus` | `CalculusNodeType` | 6 | — | 493 | 44 |
| `Evaluation` | `EvaluationNodeType` | 2 | — | 240 | 45 |
| `Functional` | `FunctionalNodeType` | 3 | — | 444 | 64 |
| `LinearAlgebra` | `LinearAlgebraNodeType` | 2 | Tensor | 199 | 39 |
| `Logic` | `LogicNodeType` | 3 | — | 287 | 43 |
| `Numeric` | `NumericNodeType` | 5 | SpecialFunction | 543 | 60 |
| `Quantum` | `QuantumNodeType` | 4 | Commutator, AntiCommutator, Adjoint, TensorProduct | 46 | 8 |
| `Structural` | `StructuralNodeType` | 2 | — | 206 | 43 |

Detalhe por subtipo (dica de fábrica de `include/symmath/core/node/types/*.hpp`
ou de `src/core/nodes.cpp`/`src/core/expression.cpp` quando o comentário do enum
não nomeia):

### `Algebraic` — `AlgebraicNodeType` (`include/symmath/core/node/types/algebraic_node.hpp`)

| Subtipo | Fábrica / nota |
|---|---|
| `Add` | make_add |
| `Mul` | make_mul |
| `Pow` | make_pow |
| `RootOf` | root_of |

### `Atomic` — `AtomicNodeType` (`include/symmath/core/node/types/atomic_node.hpp`)

| Subtipo | Fábrica / nota |
|---|---|
| `Symbol` | symbol |
| `Constant` | constant |

### `Calculus` — `CalculusNodeType` (`include/symmath/core/node/types/calculus_node.hpp`)

| Subtipo | Fábrica / nota |
|---|---|
| `Derivative` | derivative_term |
| `Integral` | integral_term (indefinida/definida) |
| `Limit` | limit_term (limit() segue como operação) |
| `Sum` | make_sum |
| `Product` | make_product |
| `Series` | series_term |

### `Evaluation` — `EvaluationNodeType` (`include/symmath/core/node/types/evaluation_node.hpp`)

| Subtipo | Fábrica / nota |
|---|---|
| `Hold` | hold |
| `Inactive` | inactive |

### `Functional` — `FunctionalNodeType` (`include/symmath/core/node/types/functional_node.hpp`)

| Subtipo | Fábrica / nota |
|---|---|
| `Fn` | make_fn |
| `Lambda` | lambda |
| `Apply` | apply_function |

### `LinearAlgebra` — `LinearAlgebraNodeType` (`include/symmath/core/node/types/linear_algebra_node.hpp`)

| Subtipo | Fábrica / nota |
|---|---|
| `Matrix` | matrix_node (linalg/matrix.hpp) |
| `Tensor` | RESERVADO: candidato futuro — **reservado** |

### `Logic` — `LogicNodeType` (`include/symmath/core/node/types/logic_node.hpp`)

| Subtipo | Fábrica / nota |
|---|---|
| `Boolean` | boolean_literal |
| `Relation` | cond_equal/cond_less/... (payload RelationKind) |
| `LogicalOp` | cond_and/cond_or/cond_not |

### `Numeric` — `NumericNodeType` (`include/symmath/core/node/types/numeric_node.hpp`)

| Subtipo | Fábrica / nota |
|---|---|
| `Rational` | number |
| `Complex` | complex_number |
| `Approximate` | identity_of(NumericNodeType::Approximate) (valor aproximado, double) |
| `Extended` | make_extended |
| `SpecialFunction` | RESERVADO: hoje codificado em FnKind — **reservado** |

### `Quantum` — `QuantumNodeType` (`include/symmath/core/node/types/quantum_node.hpp`)

| Subtipo | Fábrica / nota |
|---|---|
| `Commutator` | — — **reservado** |
| `AntiCommutator` | — — **reservado** |
| `Adjoint` | — — **reservado** |
| `TensorProduct` | — — **reservado** |

### `Structural` — `StructuralNodeType` (`include/symmath/core/node/types/structural_node.hpp`)

| Subtipo | Fábrica / nota |
|---|---|
| `List` | list |
| `Piecewise` | piecewise |

## Onde cada família é tratada (donos verificados por grep)

| Família | Onde é construída / consumida |
|---|---|
| `Numeric` | Fábricas em `src/core/expression.cpp` (`number`, `complex_number`) e `src/core/nodes.cpp` (`make_extended`); avaliação em `src/numeric/` (`value.cpp`, `num_detail.cpp`). |
| `Atomic` | `symbol`/`constant` em `src/core/expression.cpp`; impressão em `src/core/format.cpp`. |
| `Algebraic` | `make_add`/`make_mul`/`make_pow`/`root_of` em `src/core/expression.cpp`/`src/core/nodes.cpp`; `expand`/`factor` em `src/algebra/`; canon polinomial em `src/internal/poly_canon.cpp`. |
| `Functional` | `make_fn`/`lambda`/`apply_function` em `src/core/expression.cpp`/`src/core/nodes.cpp`; despacho por `FnKind` via `fn_catalog` (abaixo). |
| `Evaluation` | `hold`/`inactive` em `src/core/nodes.cpp`; `substitute` não desce em Hold/Inactive (`src/algebra/structural.cpp:105,504`). |
| `Structural` | `list`/`piecewise` em `src/core/nodes.cpp`; `piecewise_expand` em `src/algebra/expand.cpp:974`. |
| `Calculus` | `integral_term`/`limit_term`/`make_sum`/`make_product`/`series_term`/`derivative_term` em `src/core/nodes.cpp`; `differentiate` em `src/calculus/differentiate.cpp`, `integrate` em `src/calculus/integrate.cpp`, somas em `src/calculus/sum_product.cpp`, séries em `src/calculus/series.cpp`. |
| `LinearAlgebra` | `matrix_node` em `src/core/nodes.cpp`; API em `include/symmath/linalg/matrix.hpp`; `determinant`/`inverse` em `src/linalg/solve.cpp:1252,1291`. |
| `Logic` | `cond_*`/`boolean_literal` em `src/core/nodes.cpp`; análise e redução de desigualdades em `src/inequalities/`. |
| `Quantum` | **Reservada**: nenhum construtor. Só scaffolding de despacho (switches com `Count` e sem caso real) em `src/internal/ast_args.cpp`, `src/internal/binders.hpp` e `src/internal/complex_rules.cpp`. |

## `FnKind` e o catálogo

`FnKind` é o subtipo de `Functional::Fn` (`make_fn`). Nomes ASCII: switch único
`fn_kind_name` em `src/core/expression.cpp:139` (de onde `fn_kind_of` e
`catalog_fn_names` derivam — uma única verdade de nomes).

O catálogo `kTable` (`src/internal/fn_catalog.cpp:19`) é o dono único dos dados
relacionais por kind: família (`FamilyClass`), template derivacional
(`DerivShape`), primitiva, par de redução e valor em zero. Consumidores
(consultam `fn_spec`/`fn_in_family`/`covered_kind`, nunca switches próprios):

- `src/algebra/trigonometric.cpp`
- `src/calculus/diff_detail.cpp`
- `src/calculus/integ_closure.cpp`
- `src/calculus/integ_detail.cpp`
- `src/calculus/integrate.cpp`
- `src/internal/simplify_candidate.cpp`
- `src/internal/special_values.cpp`
- `src/internal/trig_identities.cpp`
- `src/numeric/num_detail.cpp`
- `src/solver/solve.cpp`

Entradas do catálogo:

- `FnKind::ArcCos`
- `FnKind::ArcSin`
- `FnKind::ArcTan`
- `FnKind::Beta`
- `FnKind::Cos`
- `FnKind::Cosh`
- `FnKind::Ei`
- `FnKind::Erf`
- `FnKind::Erfi`
- `FnKind::Exp`
- `FnKind::LambertW`
- `FnKind::LambertWm1`
- `FnKind::Log`
- `FnKind::Si`
- `FnKind::Sin`
- `FnKind::Sinh`
- `FnKind::Tan`
- `FnKind::Tanh`
- `FnKind::Zeta`
- `FnKind::ZetaDeriv`

Fora do catálogo (fail-closed: `fn_spec` devolve `nullopt`; regras próprias ou
ausência honesta): ``Gamma`, `Abs`, `Floor`, `Sign`, `BigO`, `Binomial`, `HarmonicNumber`, `PolyGamma`, `Ceiling`, `BesselJ`, `BesselY`, `Conj`` — em particular `Conj`
(inerte, sem derivada) e `BesselJ`/`BesselY` (numérico via série, sem derivada
simbólica).

## Como regenerar

```sh
# Famílias/subtipos: enums em include/symmath/core/node/node_family.hpp e
# include/symmath/core/node/types/*.hpp (Count é sentinela, não subtipo).
# FnKind: bloco `enum class FnKind` em include/symmath/core/expression.hpp.
# Catálogo: linhas `{FnKind::X,` em src/internal/fn_catalog.cpp.
grep -rho 'CalculusNodeType::' src/ | wc -l   # ocorrências de despacho por família
grep -rln 'fn_spec\|fn_in_family\|covered_kind' src/   # consumidores do catálogo
```

Suítes que conferem esta superfície: `tests/core_node_descriptor_test.cpp`,
`tests/core_node_identity_test.cpp` e `tests/core_node_audit_test.cpp`.
