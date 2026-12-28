
# Perfil de suporte por NodeIdentity (Q-08 / D-20)

> **GERADA** — não editar à mão. Gerada por `support_profile_text()` em `tests/node_identity_intrafamiliar_test.cpp` a partir de `support_probes()` (27 famílias) e conferida por `tools/check_support_profile.py` (ctest `support_profile_generated`): regenera e faz diff contra este arquivo, falhando em drift. Regeneração offline: `python3 tools/check_support_profile.py --exe <symmath_contract_core> --profile docs/architecture/node_support_profile.md --record`.

Escopo mínimo de D-20: construction, validation, equality, hashing, cloning, printing, serialization, substitution, differentiation, integration e numeric_eval. `PASS`/`FAIL` para os oito primeiros; `Implemented`/`Unsupported` para differentiation (derivada não-nula) e numeric_eval (`n_value(., 10)` ok); o status de `integrate` (`integration_status_name`) para integration. Determinístico: sem data, revisão ou aleatoriedade.

## numeric.rational
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Implemented
- integration: closed
- numeric_eval: Implemented

## atomic.symbol
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Implemented
- integration: closed
- numeric_eval: Unsupported

## atomic.constant
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Implemented
- integration: closed
- numeric_eval: Unsupported

## algebraic.add
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Implemented
- integration: closed
- numeric_eval: Unsupported

## algebraic.pow
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Implemented
- integration: closed
- numeric_eval: Unsupported

## functional.fn
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Implemented
- integration: closed
- numeric_eval: Unsupported

## structural.list
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Unsupported
- integration: unevaluated
- numeric_eval: Unsupported

## evaluation.hold
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Unsupported
- integration: unevaluated
- numeric_eval: Unsupported

## evaluation.inactive
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Unsupported
- integration: unevaluated
- numeric_eval: Unsupported

## functional.lambda
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Unsupported
- integration: unevaluated
- numeric_eval: Unsupported

## structural.piecewise
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Unsupported
- integration: unevaluated
- numeric_eval: Unsupported

## logic.conditional
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Unsupported
- integration: unevaluated
- numeric_eval: Unsupported

## numeric.extended
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Implemented
- integration: closed
- numeric_eval: Unsupported

## numeric.complex
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Implemented
- integration: unevaluated
- numeric_eval: Unsupported

## calculus.limit
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Unsupported
- integration: unevaluated
- numeric_eval: Unsupported

## calculus.integral
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Implemented
- integration: closed
- numeric_eval: Unsupported

## calculus.sum
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Unsupported
- integration: unevaluated
- numeric_eval: Unsupported

## calculus.derivative
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Unsupported
- integration: unevaluated
- numeric_eval: Unsupported

## linear_algebra.matrix
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Unsupported
- integration: unevaluated
- numeric_eval: Unsupported

## numeric.approximate
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Implemented
- integration: closed
- numeric_eval: Unsupported

## algebraic.mul
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Implemented
- integration: closed
- numeric_eval: Unsupported

## algebraic.rootof
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Unsupported
- integration: unevaluated
- numeric_eval: Unsupported

## functional.apply
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Unsupported
- integration: unevaluated
- numeric_eval: Unsupported

## calculus.product
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Unsupported
- integration: unevaluated
- numeric_eval: Unsupported

## calculus.series
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Unsupported
- integration: unevaluated
- numeric_eval: Unsupported

## logic.boolean
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Unsupported
- integration: unevaluated
- numeric_eval: Unsupported

## logic.relation
- construction: PASS
- validation: PASS
- equality: PASS
- hashing: PASS
- cloning: PASS
- printing: PASS
- serialization: PASS
- substitution: PASS
- differentiation: Unsupported
- integration: unevaluated
- numeric_eval: Unsupported

## Residual (sem representante)

Identidades registradas em `all_node_descriptors()` sem representante em `support_probes()` — nenhuma seção acima as afirma (27 + 6 = 33 descritores): `numeric.special_function`, `linear_algebra.tensor`, `quantum.commutator`, `quantum.anticommutator`, `quantum.adjoint`, `quantum.tensor_product`. (a probe `logic.conditional` cobre apenas LogicalOp via `cond_and`; `numeric.special_function`, `linear_algebra.tensor` e `quantum.*` são reservados, não construtíveis). Estender `support_probes()` com um representante novo regera o perfil inteiro — é o caminho, não editar este arquivo.
