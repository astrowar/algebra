# complex_corr_progress — correções Complex (P2a→P1-a→P1-b) — ESTADO FINAL

Escopo autorizado nesta sessão (pós-correção de atribuição f00ffd3): Lotes 0–2 do plano
docs/analise_complex_como_valor.md §5.1. **CONGELADOS até arbitragem do dono**: Lote 3
(motor poly_canon Q(i)/P5) e Lote 4 (showcase P3-contour/cubics). Push NÃO autorizado.

## Matriz item → estado

| Item | Estado | Commit | RED medido antes | GREEN medido depois |
|---|---|---|---|---|
| P2a fase-a (find_root start complexo) | FECHADO | 171516c | probe R4: point=0/not-converged/NOT-SUPPORTED sem motivo + `.value_or(Rational())` descartava im; pins não compilavam | `failure=invalid-argument reason=find_root_start_not_rational point=0 status=goal-not-reached`; controle racional reason=(null) |
| P2a fase-b (Newton em Q(i)) | [ADIADO] justificado | — | — | exige motor de Newton com resíduo \|f(z)\| cotado em ℂ (M-H); recusa nomeada já torna a face honesta; fica para decisão do dono junto Lote 3/4 |
| Fundação Gaussian (Lote 1) | FECHADA | 171516c + 3a71137 + 0f8932c | compilação falhava (`NumericValue::gaussian`/API inexistente) | suite gaussian lotes1: 29 verificações verdes |
| P1-a n_value Q(i) | FECHADO | 44b4682 | probe R5: n_value(i)/(3+4i)=unknown/trust=0; pin não compilava (`n_value_complex` declarado) | N[i]=0+1i Rigorous erro 0; N[3+4i]=3+4i; REPL `numv(i)`→[exato]; corpus 106 + GT Wolfram |
| P1-b reticulado Q(i) em n_roots | FECHADO | 765ad5b | probe: n_roots((x²+1)²)=0 raízes complete=0 SEM causa; x³+x+1 sem motivo | (x²+1)²: ±i mult 2 cada, complete=PROVADO Σmult==4; x³+x+1: reason='non_gaussian_root_pair' |

## Desvios documentados (anti-bloqueio do dono)

1. **Fachada irmã vs NumericKind::Gaussian** (fundação): o texto da missão propunha
   `NumericKind::Gaussian` dentro do variant de NumericValue; MEDIAÇÃO showed que um terceiro
   mundo no variant derruba `[CONTRACT-NODE-BUDGET] sizeof(Node)<=88` (pin node_budget_union,
   tests/core_expression_test.cpp). Porta IRMÃ escolhida: core/gaussian_value.hpp (precedente
   interno ComplexApproximation). Dona única da aritmética: internal/gauss_detail.hpp sobre
   canon_rat_* — complex.cpp migrou (LitC local removido, sem segunda verdade). Sem ordenação
   (ℂ não tem ordem total — operator</> inexistente por construção); igualdade estrutural
   campo-a-campo; div zero = nullopt; borda double só com im==0.
2. **[BORDA-COMANDO]** recusa `find_root_start_not_rational` sem caso corpus REPL: a gramática
   expõe find_root por INTERVALO (bisseção), start complexo não é construível ali; coberta por
   pin de lib (lote0). Registrado no INDEX.md do corpus.
3. **Formatação/round-trip**: convenção canônica vigente do dump_complex_node ("re ± im·i",
   coeficiente antes do i); ROUND-TRIP MEDIDO no REPL: '3 + 4 * i' impresso reparsed idêntico
   (tmp/probe_roundtrip.txt) — padrão pretty respeitado sem mudança de goldens.

## Literais append-only新增 (failure_matrix.hpp, nunca renumerados)

* `find_root_start_not_rational` — Numeric/InvalidArgument, producer find_root (P2a);
* `non_gaussian_root_pair` — Numeric/NotSupported, producer n_roots (P1-b).

## Contagens de suíte (medidas)

* Suite gaussian (nova, família "gaussian"): 45 verificações / 0 falhas.
* ctest RAIZ: 21/21 verde após cada grupo (revalidado no grupo D; única exceção de BUILD:
  tests/inequalities_test.cpp do agente irmão 'inequalities' está em ciclo RED próprio —
  seu binário roda com relink pendente da estabilização dele; nada a ver com este diff).
* ui/build-adapter: corpus roots 70–73 byte-a-byte VERDES (goldens intactos); corpus novo
  106_numv_i_gaussiano registrado com .gt.wl/.gt.txt (oráculo respondeu: N[I,6]=1.`6.*I,
  N[3+4I,6]=3.`5.9…+4.`6.0…*I, (1+I)²=2*I — a casa fecha EXATO onde o oráculo dá aproximação).
  CASOS 102–105 (desig, lote do irmão) FALHAM por line-break de gravação do expect — atribuído
  e avisado via agent_send ao agente 'inequalities'; independente deste diff (op_numeric gate
  im!=0 não toca o caminho infix '>').
* tools/check_internal_strings.sh: OK (política de strings respeitada, 20 arquivos-interno).
* Probe consolidado pós-mudança: tmp/complex_green_probe.exe (+ p1b_red/green).