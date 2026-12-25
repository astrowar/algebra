# Workflow: Dirac → Hamiltoniano de Pauli (encadeado)

Benchmark do CAS em álgebra de operadores: cada estágio consome o artefato do
anterior — nenhum recalcula o que já foi provado. Implementação:
`tests/pauli_workflow_test.cpp` (alvo ctest `pauli_workflow`) + corpus REPL
`450_pauli_matrizes`.

| Estágio | Entrada | Saída (artefato) | Mecanismo |
|---|---|---|---|
| 1 | permutações de (1,2,3) | ε_ijk e contração ε_ijk·ε_ijl = 2δ_kl | aritmética inteira exata |
| 2 | ε do estágio 1 | σ_iσ_j = δ_ij·I + i·ε_ijk·σ_k | `matmul`/`commutator` da lib, 2×2 com complex_number |
| 3 | ε do estágio 1 | [π_i,π_j] = i·q·ħ·ε_ijk·B_k (**axioma**) | validado em campo uniforme com `differentiate` |
| 4 | tabelas 1+2+3 | (σ·π)² = π² − q·ħ·(σ·B) | expansão NC: parte simétrica cancela por antissimetria de ε |
| 5 | saída do estágio 4 | H = π²/2m + qφ − (qħ/2m)·(σ·B); elétron q→−e | `substitute` + `expand` + `equivalent` |

## Níveis (o ponto do benchmark)

1. **Álgebra matricial** — estágio 2 (Pauli pela lib).
2. **Álgebra não comutativa** — estágios 3–4 (expansão NC sobre tabelas; o
   comutador entra como axioma da camada de operadores).
3. **Cálculo diferencial do comutador** — estágio 6: `[π_i,π_j]f`
   derivado de `p = −iħ∇` agindo em `f(x,y,z)`, sem axioma. Exige
   `FunctionOf` para `f` e cada `A_j` em cada variável; a derivada mista
   conflui para `derivative(...,list(2))` nas duas ordens e cancela.
   Habilitado pelo fix de `diff_core` (caso `NodeType::Complex`: derivada
   zero — antes, qualquer `Mul` com fator complexo caía no `default` e a
   aplicação de `π` retornava ausência).

O núcleo continua **comutativo** (sem álgebra de operadores de primeira
classe nem face de `commutator` no REPL): o que o nível 3 prova é que o
motor diferencial, com hipóteses declaradas, já descobre o comutador a
partir de `p = −iħ∇` — não que o CAS descubra sozinho que `π = p − qA`.

## Como rodar

```sh
cmake --build --preset host-dev -j8 --target symmath_pauli_workflow
ctest --test-dir build -R 'pauli' -j8
ctest --test-dir ui/build-adapter -R repl_corpus_450 -j8
```
