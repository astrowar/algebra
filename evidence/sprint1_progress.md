# SPRINT-1 (worktree ../algebra-wt-s1, branch sprint1-multivar) — progresso anti-bloqueio

HEAD base: b6b11fe (v0.5.0). Escopo da missão: N1 `gradient`/`jacobian`/`hessian`,
N2 `divergence`/`curl`/`scalar_curl_2d`, N10 `classify_critical_point` na biblioteca pública
(specs: docs/design/api_propostas_calculo.md). Nada tocado em ui/ (território de outros agentes);
push NÃO autorizado; merge sequencial com o coordenador.

## Estado: IMPLEMENTADO E VERDE (nenhum item [ADIADO])

- Header público novo: `include/symmath/calculus/vector_ops.hpp` (local sugerido pela spec N1.3).
- Impl: `src/calculus/vector_ops.cpp` (costura pura sobre differentiate/differentiate_with_reason/
  substitute/n_evaluate/equivalent/expand/determinant Bareiss — zero máquina nova).
- Norma: `include/symmath/core/failure_matrix.hpp` — linhas APPEND-ONLY no fim das linhas calculus.
- Suíte: `tests/calculus_vector_ops_test.cpp` (11 cenários, família calculus via target_sources).
- Wiring: CMakeLists.txt (lib + symmath_math_calculus).

## RED-first pinado ANTES do fix (commit dedicado)

`evidence/sprint1_wt/red_PROBE_*.err.txt`: os sete nomes 'was not declared in this scope' na HEAD base
+ `red_seams_out.txt` (costuras vigentes funcionando). GREEN pós-fix: `green_all_out.txt`.

## Bug RED medido durante a implementação (registrado)

Padrão de alternância de Sylvester invertido classificava diag(−6,−6) como `saddle` em vez de
`strict_max` (Ex 7.3). Detectado Comparando probe-vs-GT Wolfram antes do pin da suíte; corrigido e
pinado (`n10_classify_ex_7_3_e_trio_degenerado`).

## Saídas reais vs GT Wolfram (wolframscript 1.6, aquecido; evidence/sprint1_wt/wl/)

| operação | SymMath (medido golden_out.txt) | GT WL (gt_out*.txt) | veredicto |
|---|---|---|---|
| gradient(x²y+sin(xy),[x,y]) | add(mul(mul(2,x),y),mul(cos(mul(x,y)),y)) / add(pow(x,2),mul(cos(mul(x,y)),x)) | {2*x*y + y*Cos[x*y], x^2 + x*Cos[x*y]} | ≡ forma WL |
| jacobian([x²y, xy²],[x,y]) | {{2xy, x²}, {y², mul(x,mul(2,y))}} | {{2xy, x²}, {y², 2xy}} | ≡ |
| hessian(x³y+y²) | [[6xy, 3x²], [3x², 2]] verified_symmetric | Table-D idêntico | ≡ + prova Schwarz |
| Laplace por Tr(hessian) | equiv(add(...), 2+6xy)=PROVADO | LAPLACE-H: 2 + 6*x*y | ≡ |
| divergence([yz, xz+2y, xy]) | add(add(0,2),0) ≡ 2 PROVADO | Div = 2 | ≡ |
| curl([-wy, wx, 0]) | (…, add(w,mul(-1,mul(-1,w)))) ≡ 2w PROVADO | {0,0,2*w} | ≡ |
| div/curl F1 fechado Ex 12.29 | curl≡{0,0,0} E div≡2 (pin duplo) | {0,0,0} / 2 | ≡ |
| div(x,y,z) | add(add(1,1),1) ≡ 3 | 3 | ≡ |
| scalar_curl_2d(y²,x³) | ≡ 3x²−2y PROVADO | D[y³,x]−D[x²,y] idiWL | ≡ definição |
| Ex 7.3 (−1,−1)/(1,1)/selas | strict_max val 4 / strict_min val −4 / saddle val 0 ×2 | eigs {−6,−6}/{6,6}/{−6,6}; vals 4/−4/0/0 | ≡ |
| trio degenerado @0 | Degenerate ×3 (Thm 7.9-4) | eigs {0,0} ×3 | ≡ honestidade |
| Schwarz Ex 6.7 | ReportedUnverified + marker; mistas apresentadas | f_xy(0,0)=−1, f_yx(0,0)=+1 | recusa nomeada (superioridade declarada) |
| Ex 6.7 @ ponto crítico | Unverified (polo não-reducível) — nunca falso-veredito | (ponto TRUE é crítico) | ausência honesta |

Nota MAT-NOTA: formas saem composicionais sem canonicalização (add(mul...) etc.); equivalência
provada por expand+equivalent — igual à política de cross/norm/parity já publicadas.

## Checklist dos 10 critérios obrigatórios (por família de operações — vale para CADA uma das 8 portas)

| # critério | gradient | jacobian | hessian | divergence | curl | scalar_curl_2d | classify_critical_point | evidência |
|---|---|---|---|---|---|---|---|---|
| 1 pública em include/ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | calculus/vector_ops.hpp (+sobrecargas vector<>) |
| 2 face REPL | PEDIDO ao coordenador (ui/ intocado; nomes `grad/jac/hess/divergence/curl/scalar_curl/classify_critical_point` sugeridos com corpus .in/.expect/.gt.wl) —idem×7 | | | | | | | pedido registrado na mensagem final |
| 3 guard de assinatura pública (fase atual) | ✓ cenário `assinatura_publica_guard` (compile+chamada das 8 portas); test_universal_expr depende da face REPL ⇒ coordena | | | | | | | tests/calculus_vector_ops_test.cpp |
| 4 golden tests | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | goldens byte-a-byte de format() medidos (golden_out.txt) + GT WL anexados |
| 5 erros/args inválidos | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ (ausência nula pinada) | ✓ EXPECT_REJECT dims | cenário `recusas_canonicas_append_only` |
| 6 exatidão preservada | ✓ (3/2 exato, Q) | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ (menores Bareiss exatos) | cenário `dominio_e_ausencia_honesta` |
| 7 domínio/condições preservados | ✓ blocked_at+motivo | ✓ blocked_row | ✓ ReportedUnverified jamais simetriza | ✓ propaga motivo | ✓ | ✓ contamina tudo-ou-nada | ✓ Unverified ≠ NotACriticalPoint (pin polo) | cenários de ausencia/honestidade |
| 8 literais canônicos append-only centralizados | ✓ vector_field_not_a_list / vector_ops_empty_vars | ✓ | ✓ + hessian_symmetry_unchecked (None, precedente fixed_point_structural_cycle) | ✓ + vector_field_length_mismatch | ✓ curl_needs_3_vars | canal tipado | canal tipado CriticalPointClass+*_name() | failure_matrix.hpp + lookup pinado no teste; trava OAD-103 INTACTA (zero literais em Calculus/NotSupported) |
| 9 limites de memória configurados | ✓ sem laços próprios novos; delega a differentiate/determinant (orçamentos vigentes); stack_budget intocado | | | | | | | cenário `determinismo_e_largura` (64 vars) + revisão de código |
| 10 determinística | ✓ duas chamadas ⇒ formato byte-idêntico | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | mesmo cenário |

## Contagens de teste do worktree

- `build-ex` (-DSYMMATH_ALLOW_EXCEPTIONS=ON): **ctest 27/27 verde** (Total Test time ~15s).
- Família calculus: suites=8 verificacoes=703 falhas=0 (inclui a nova suíte: 11 cenários).
- `tools/check_internal_strings.sh`: OK (política de strings respeitada).
- Modo padrão NO_EXCEPTIONS: todos os alvos constroem; `alloc_stress` exige ALLOW_EXCEPTIONS
  (pré-existente na HEAD base — não introduzido aqui; ctest oficial roda no modo exceções).

## Pendências registradas (não bloqueantes)

1. FACE REPL (critério 2/3 completos): PEDIDO ao coordenador roteirizar ui/ — comandos +
   contrapartes-expressão em kExprOps + corpus (moldes N1.4/N2.4/N10.4 da spec).
2. Fusão com N8 `classify_quadratic_form` quando entrar: CriticalPointReport ganhará o
   QuadraticFormReport verbatim (spec N10.3) — desvio declarado no topo do header.
3. ROM [MEDIR-DEPOIS]: nenhuma máquina nova; medir pós-link conforme size_ledger §14 antes do merge.