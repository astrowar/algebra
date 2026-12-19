# ONDA-1 lib — pedidos pendentes uiR1/sprint2 (agente lib-bordas, árvore principal)

> **SUPERADO (19/dez)**: onda FECHADA — merge `a6dcb1f` em v2. Registro canonico:
> `docs/size_ledger.md` §21 + suíte `tests/algebra_rational_reduce_test.cpp`. Este arquivo é log histórico.

Base: v2=30f0142. Baseline MEDIDO: ctest raiz 28/28 verde; guard strings OK.

## Escopo (3 itens do coordenador)
1. Motivo próprio p/ componentes bloqueados fora do `<not-supported>` genérico (grad/jac/hess/div/curl);
2. Canonicalizador/redução de componentes racionais p/ hess Ex6.7 (>SYM_UI_MAX_TEXT=256);
3. Literal `diff_order_not_positive_int`: verificar existência/exposição pública na lib.

## RED medido ANTES de editar (evidence/onda1_probe_red.cpp → evidence/onda1_red_measure.txt)
- grad(abs(x*y))/grad(floor)/jac/hess/div com componente bloqueado: kind=not-supported,
  reason=<nullptr> → borda cai em `<not-supported>` genérico (pin characterization ui 321 confirma);
- controle D(y,1)*x wrt x: propaga 'derivative_chain_undetermined' InvalidArgument ✓ (molde vivo);
- DiffVar ordem 1/2 / simbólica: not-supported SEM reason; ordem −2: LANÇA domain_error (cru na borda);
  ordem 0: identidade legítima completa ✓;
- norma pública: failure_matrix_lookup("diff_order_not_positive_int") = AUSENTE (item 3 RED).

## Item 2 — medição onde nascem os ~500B (evidence/onda1_hess_size_measure.txt, _hess_canon_, _reduce_proto*)
- cru 477–527B; expand/simplify/full_simplify/apart: 377–403B (todos > 256); together/cancel PIORAM
  (505–509B, grau 19/20); forma canônica interna (canon_rational_form) NÃO cancela num/den
  (gcd ausente no caminho) → 421–509B;
- Euclides geral via polynomial_gcd (Q(átomos)[v]): trava >100s nos componentes diagonais
  (grau ≥19) — REJEITADO por custo/ROM; H[1][2] fecha rápido mas incompleto;
- DECISÃOregistrada: opção **(b) exposição estrutural compacta com certificado embutido** —
  combinação sobre MMC das potencias das bases estructurais (denominadores FOLDADOS pow(B,k)),
  aritmética 100% CanonPoly (sem KFrac), cotas duras (folhas≤64, bases≤8, |expoente|≤64);
  certificado canon_rat_functions_equal ANTES de expor (recusa rebuild_failed se falhar);
  PROTOGREEN medido (evidence/onda1_reduce_proto5_measure.txt): H11=135B cert✓ · H12=H21=167B cert✓ ·
  H22=135B cert✓ (todos < 256; confere com redução manual f_xx=(−4x³y³+12xy⁵)/(x²+y²)³=352/125@(1,2));
  hessian() permanece byte-a-byte (MAT-NOTA intacta); SYM_UI_MAX_TEXT INTACTO — opção de subir
  registrado P/ o irmão ui (decisão da borda é dele).
- API nova (append-only fim de algebra/rational.hpp): rational_reduce + rational_reduce_report
  (reuso de literais existentes null_expression/outside_polynomial_domain/rebuild_failed — ZERO
  literals novos na matriz neste item).

## Plano de commits
- C1 [itens 1+3] canal tipado ComponentBlockCause (enum+*_name, molde hessian_certainty_name;
  OAD-103: Calculus×NotSupported segue zero-literais) + recusa nomeada diff_order_not_positive_int
  (nova linha appendix Calculus×InvalidArgument; porta multivariada valida DiffVar.order antes de
  differentiate — negative não lança mais pelas portas vetoriais; porta escalar mantém reject());
- C2 [item 2] rational_reduce/report + suíte algebra;
- C3 docs/fechamento (ledger ROM [MEDIR-DEPOIS] se >0,5KiB embed).

## ABI (avisar irmãos ui antes de commits grandes)
C1 acrescenta campo APPEND-ONLY no FIM de GradientResult/JacobianResult/HessianResult/
VectorFieldOutcome (layout muda ⇒ rebuild necessário em quem linka a lib — política vigente).

## Log
- [t0] baseline + probes RED acima. Push NÃO autorizado. Nenhum golden alterado até agora.- [C2 FECHADO] tests/algebra_rational_reduce_test.cpp (83 vérifs / 6 grupos, GREEN): goldens dos 4
  componentes Ex6.7 conferidos contra EXPANSÃO MANUAL à mão (f_xx=(−4x³y³+12xy⁵)/D³ etc.) + veredicto
  @(1,2) 352/125 via substitute+n_evaluate com igualdade estrutural exata (rota CRU concordante =
  prova cruzada do certificado); tamanhos crus 487/477/477/527B INTACTOS → reduzidos 135/167/167/135B
  (<SYM_UI_MAX_TEXT=256); idempotência byte-a-byte; equivalência DEC-01(B) com condições Nonzero;
  recusas null_expression/outside_polynomial_domain (cotas |k|≤64, bases≤8, folhas≤64) + eco D14 +
  paridade runtime↔norma (failure_matrix_lookup, zero literais novos). Wiring append-only: target_sources
  no symmath_math_algebra + add_test PRÓPRIA math_algebra_rational_reduce (ctest 29→30). Sonda da face
  pública final: evidence/onda1lib_c2_probe.cpp → evidence/onda1lib_c2_measure.txt (reproduz protoGREEN byte-a-byte).
  ctest raiz 30/30 verde; baseline 29/29 MEDIDO pré-suíte neste worktree. NOTA processo: configure SEM
  -DSYMMATH_ALLOW_EXCEPTIONS=ON não compila tests/alloc_stress_test.cpp (operator new lança) — config
  canônica do repo host é ALLOW_EXCEPTIONS=ON + DEV_OPT=ON (espelha build principal).
- [C3 FECHADO] docs/size_ledger.md §21 (NOVA seção apêndice, §§ existentes intactos): .text
  src/algebra/rational.cpp.obj embed -Os -ffunction-sections 14.092B (base 26ae0f2) → 21.360B
  (da2a491) = +7.268B (~7,1KiB) — EXCEDE 0,5KiB ⇒ destacado na seção conforme plano; atribuição limpa
  (poly_canon.hpp intocado entre base/pós; só declarações+produtores mudaram ao lado). Toolchain
  MinGW-w64 GCC 16.2.0; sonda git-archive em evidence/rom_c2 (descartada pós-medição). Push NÃO autorizado.
