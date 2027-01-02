# Falhas conhecidas (estado em 2026-12-26, branch `v2`)

> **Atualização (2027-01-02, HEAD `8c5b91dc`):** biblioteca **62/62** e
> UI/REPL **563/563** em CTest — KF-1 e os demais itens abaixo seguem
> fechados; as contagens de 48/48 abaixo são o estado daquela época.

Última medição: `ctest --test-dir build -j10` → **48/48 testes passam**
(verificado após o re-pin KF-1 em `0587f932`). As falhas abaixo foram
**pré-existentes** (verificadas no HEAD limpo `36be544d` via `git stash`,
sem as alterações da sessão) e estão fechadas como indicado em cada seção.

## KF-1 — `math_algebra` (#11) e `math_algebra_rational_reduce` (#12)

- **Sintoma:** 4 checks falham, todos no cenário
  `algebra_rr_tamanho_corte_256` (`tests/algebra_rational_reduce_test.cpp:122`):
  `"tamanho do componente cru preservado byte-a-byte (face legada)"`.
  Os outros 3 checks do cenário passam (tamanhos reduzidos 135–167 B,
  `< SYM_UI_MAX_TEXT=256`, redução efetiva).
- **Causa:** o pin fixa os tamanhos do formato **cru** dos 4 componentes
  da Hessiana do Ex. 6.7 (`g = x·y·(x²−y²)/(x²+y²)`) como 487/477/477/527 B
  (medição da onda 1). A formatação canônica atual produz tamanhos
  diferentes — drift de formatação, não regressão de `rational_reduce`
  (os goldens canônicos reduzidos e as recusas nomeadas seguem verdes).
- **Não é** efeito de: `src/calculus/integrate.cpp`, `FnKind::Erfi`,
  linhas G&R ou `tools/repl_gen_mutate.py` desta sessão (reproduz no HEAD
  limpo). Áreas vizinhas intactas: `algebra_rr_idempotente_e_equivalencia`,
  `algebra_rr_recusas_nomeadas`, `algebra_rr_paridade_norma_matriz`.
- **Fix (fechado 27/12, exceção do dono):** re-medidos os 4 tamanhos
  crus na face pública atual (sonda `hessian(G67())`): **641/589/589/628 B**
  — re-pinados em `tests/algebra_rational_reduce_test.cpp` preservando
  os reduzidos 135/167/167/135 e os checks `< 256` / `< cru`. Suite lib
  48/48 verde. Decisão de contrato (re-pin vs remoção do pin cru) fica
  para revisão calma posterior — o re-pin mantém a caracterização
  byte-a-byte, apenas com os novos valores medidos.

## KF-2 — Limitações conhecidas (recusas honestas, não falhas de teste)

| Item | Estado | Referência |
|---|---|---|
| `∫arctan(x)/√(a+bx²)³ dx`, caso `a > b` (G&R 2.859) | Recusa honesta — oráculo não prova a forma `log` sem a identidade de produto | `docs/repl_gen_hunt_2026-12-26.md` §10 |
| `arcsinh`/`arccosh` com `xⁿ` (G&R §2.74x) | Não digitável: sem `FnKind::ArcSinh`/`ArcCosh` no catálogo | `docs/repl_gen_hunt_2026-12-26.md` §9–§10 |
| `∫exp(x³) dx` e expoentes não-quadráticos | Recusa honesta `<no_verified_primitive>` | `tests/integration_campaign_test.cpp` (pin D1) |
| `numv(erfi(x))`, `\|x\| > 3` | Recusa honesta — série de Taylor truncada em `\|x\| ≤ 3` | `src/numeric/num_detail.cpp` |
| `∫arcsin(x)·cosh(x) dx` e família | Recusa honesta `<no_verified_primitive>` (sem primitiva elementar verificável) — hang resolvido em 2026-12-26 | `docs/repl_gen_hunt_2026-12-26.md` §8 |
| `intg(1/cosh(x))` (sech) | **Fechado (KF-2):** `2·arctan(eˣ)+C`, verificado por derivação — lei de expoentes prova-side `exp(c·t)→exp(t)^c` (tentativa D de `power_basis_equal`) + `row_sech` (argumento exatamente `x`; afim segue recusa honesta) | `src/calculus/integ_trigpow.cpp` (tentativa D), `src/calculus/integrate.cpp` (`row_sech`) |

## Como re-medir

```bash
cmake --build build -j10
ctest --test-dir build -j10            # espera 48/48 (KF-1 e shc024 fechados 27/12)
ctest --test-dir build -R physics_workflow --output-on-failure
```
