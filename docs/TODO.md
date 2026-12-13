# TODO universal do SymMath — fonte única

Política (registrada em docs/mission_rules.md): todo trabalho pendente é registrado AQUI.
Não criar novos marcadores `TODO(...)` inline no código — no máximo um ponteiro
`"ver docs/TODO.md <ID>"` onde o contexto local exigir. Itens concluídos são removidos
deste arquivo (o histórico vive no git log e nos relatórios de missão).

Status: `PENDENTE` = gap real não coberto · `EM ANDAMENTO` = missão ativa · `AGUARDA-DECISÃO`
= depende de decisão registrada na seção DEC· `POR-DESIGN` = contrato intencional (não é dívida).

---

## INT — Integração simbólica (fonte: integracao_roadmap.md, residual_inventory.md, parametric_audit.md)

| ID | Item | Origem/evidência | Status |
|----|------|------------------|--------|
| INT-01 | Retails da fila U7 (design pronto): recíproca distribuída estendida, produto ângulo-duplo, def-exp, IBP-log² residuais da amostra G&R (SR-ids em docs/residual_inventory.md) | tools/gr_sample.tsv coluna resolvido | PENDENTE |
| INT-02 | Múltiplas quadráticas IRREDUTÍVEIS simultâneas em parciais (hoje só UMA com √(4AC−B²) racional — G&R 2.103-5) | integ_detail.cpp plan_proper_rational | PENDENTE |
| INT-03 | Potências p≥2 de quadrática no denominador (parciais com multiplicidade em fator irreduzível) | integ_detail cover_up | PENDENTE |
| INT-04 | Refino `fold_sum`: fusão de termos semelhantes via poly_canon ANTES do fold (hoje deduplica a+a→a; risco latente contido pelo oráculo, mas é aritmética incorreta em formas puras) | parametric_audit.md linha fold_sum | PENDENTE |
| INT-05 | Substituição de WEIERSTRASS para racionais de sen/cos (SR-66/67) — framework novo de substituição simbólica; sessão dedicada | residual_inventory.md classe ESFORÇO-alto | AGUARDA-ESCOPO |
| INT-06 | tanh² e formas que exigem kind Sec/Csc na AST — decisão de superfície pública | residual_inventory.md | AGUARDA-DECISÃO (DEC-06) |
| INT-07 | Numerador não-unitário em formas atan (∫5/(1+x²)); escala proporcional na linha row_atan | relatório integracoes-tecnicas | PENDENTE |
| INT-08 | L6-COMPLETA: recorrências trig/hiperbólicas restantes + sub-stituições combinadas (amostra já em 85% ≥ meta 80%; isto é extensão além da meta) | gr_sample / notes_unit7_design | PENDENTE (baixa prioridade pós-meta) |
| INT-09 | L10 Euler/substituições algébricas racionais — fase exploratória (base: torres/lei de expoentes da U2) | roadmap #10 | PENDENTE |
| INT-10 | Integráveis impróprias no caminho numérico: singularidade logarítmica em borda (∫₂³ln(x²−4) dx hoje diverge no Simpson; valor existe ≈0,5020) | probe de usuário 2026-12 | EM ANDAMENTO |
| INT-11 | Candidatos de esforço-médio da amostra G&R (pós-meta): precedências baratas SR-27/SR-86; recorrências sobre quadrática/√Q SR-14/SR-33; substituição racionalizadora u=√x (família 2.21x) SR-29 | docs/residual_inventory.md classe ESFORÇO-médio | PENDENTE |

## ALG — Álgebra estrutural

| ID | Item | Origem | Status |
|----|------|--------|--------|
| ALG-01 (=T01) | `numerator/denominator` com extração REAL de fração (gap F3b) | module_interaction_findings F3b | PENDENTE |
| ALG-02 | `polynomial_gcd` sobre Q(parâmetros)[x] — coeficientes racionais em expressões (hoje só Q numérico) | parametric_audit.md linha gcd | EM ANDAMENTO |
| ALG-03 | Normalização radical √8→2√2 (forma canônica de radicais) | conformance §1.13 | PENDENTE |
| ALG-04 | `collect`/`coefficient` sob coeficientes paramétricos simples (auditoria classify GAP-declarado) | parametric_audit.md | PENDENTE |

| INT-12 | Normalização MULTI-RADICAL: duas bases sqrt distintas no mesmo denominador (gap nomeado nas notas U6; ex.: 1/(√(1+x)·(1+x)) e formas Hermite-parciais com radicais) | docs/archive/notes_unit6_design.md linha 44-46 | PENDENTE |

## TRG — Trigonométricas/inversas/especiais

| ID | Item | Origem | Status |
|----|------|--------|--------|
| TRG-01 (=T03) | `power_expand(condicional)` deve exigir inferência positive&&positive ou expoente inteiro antes de transformar | trigonometric.cpp | PENDENTE |
| TRG-02 | Ramos de inversas: arcsin(sin x)=x por intervalo principal; BranchLimited real no solve | INVERSE_TRIG_VALIDATION.md; fila #7 | AGUARDA-DECISÃO (DEC-04) |
| TRG-03 | Valores especiais π/2: sin(π/2)=1 exige aritmética de constantes opacas (pi como Constant sem valor) | relatório transcendentes | PENDENTE |
| TRG-04 | `trig_factor` e `function_expand` reais (fiéis à identidade hoje) | relatório transcendentes | PENDENTE |

## SLD — Solver/álgebra linear

| ID | Item | Origem | Status |
|----|------|--------|--------|
| SLD-01 | eigen ≥3 via charpoly geral + Cardano (cúbico do 3×3 já tem machinery); classificação Real de raiz exige STURM | conformance #8; linalg_test pins | PENDENTE |
| SLD-02 | Discriminante SIMBÓLIKO em solve de quadrática paramétrica (ax²+bx+c com símbolos → fórmula de Bhaskara com radicais simbólicos) | parametric_audit.md | PENDENTE |
| SLD-03 | Quínticos ⇒ RootOf coerente end-to-end (nó pronto; normalização/parts de RootOf pendentes) | conformance #8 | PENDENTE |
| SLD-04 | `replace_part` com Index tipado + tag de origem na ponte Matrix↔Expression + encoding de forma 0×0 (gaps F9) | module_interaction_findings F9 | AGUARDA-DECISÃO (DEC-05) |
| SLD-05 | Sistemas lineares multi-incógnita NÃO-racionais (símbolos livres nas entradas de rat_detail) | parametric_audit.md matmul/linear | PENDENTE |

## MAT — Matrizes/álgebra linear (fonte: src/linalg/*.cpp escopos fechados)

| ID | Item | Origem/evidência | Status |
|----|------|------------------|--------|
| MAT-01 | LP com VARIÁVEIS LIMITADAS (`VariableBounds`): hoje simplex só cobre assume_nonnegative=true + bounds vazias; qualquer outra combinação vira NotSupported | lp_detail.hpp contrato de escopo; linear_programming.cpp:7 | PENDENTE |
| MAT-02 | LP com entradas NÃO-racionais/símbolo-libre (program_is_rational barra) | linear_programming.cpp | PENDENTE |
| MAT-03 | Inversa PARAMÉTRICA com condições: MatrixStatus::ConditionallyInvertible existe no enum mas nunca é produzido — det simbólico ≠ 0 como condição publicável (canal F4/DEC-05) | solve.cpp:350 (só invertibilidade PROVADA racional); matrix_status_name | PENDENTE (deps DEC-05) |
| MAT-04 | Eliminação/LU com PIVÔ SIMBÓLIKO decidível: linear_solve/lu_factor/row_reduce exigem pivô racional exato hoje (NotSupported estruturado) | solve.cpp:271,287 | PENDENTE |
| MAT-05 | Base de autovetores (eigenspace_basis) para grau 2 sob coeficientes paramétricos simples; verificação de autovetor por substituição pública | eigen.cpp grau≤2 fixo em racionais | PENDENTE |
| MAT-06 | Encoding da forma 0×0 legítima na ponte to_expression/try_matrix + tag de origem List-solver vs List-matriz (gap F9) | module_interaction_findings F9 | AGUARDA-DECISÃO (DEC-05) |
| MAT-07 | `matmul` sem canal FailureKind (design composicional registrado na auditoria) — reavaliar se um dia precisar de motivo estruturado | parametric_audit.md | POR-DESIGN |

Nota de posse: SLD-01 (eigen≥3+Sturm) e SLD-05 (entradas simbólicas em sistemas) são os itens
domínio-linear já listados na seção SLD; aqui cobrem o que ficou FORA dessa dupla.

## XDO — Domínios cruzados (fonte: docs/cross_domain_report.md)

| ID | Item | Origem/evidência | Status |
|----|------|------------------|--------|
| XDO-01 | Canal público de derivada vetor/List (`differentiate(list(...))` é ausência honesta hoje; consumidor usa loop componente-a-componente — wrapper exigiria decisão de superfície) | cross_domain XD1d; probe tools/probe_cross_domain.cpp | AGUARDA-DECISÃO (superfície) |
| XDO-02 | Canal público de limite sobre estruturas vetor-like (`limit(List)` = ausência estruturada; sem iterador componente análogo ao limit_nested escalar) | cross_domain XD6a | AGUARDA-DECISÃO (superfície) |
| XDO-03 | Motor pleno de bordas simbólicas em integrais DEFINIDAS (hoje `integrate_iterated` fecha estágios com borda externa simbólica como forma FORMAL ConditionalUnchecked; FTC plena exige ε-δ/engine de limites + verificação de convergência por faixa) | cross_domain XD4; integrate.cpp staged_bound_difference | PENDENTE |
| XDO-04 | Álgebra completa de séries compostas (reindexação de potências do ComposeSeries Wolfram); propagação atual é aproximada porém consistente pós-gr-X05 | series.cpp compose_series comentário de fase | PENDENTE (baixa prioridade) |
| XDO-05 | Unificação das representações de i: nó `Complex(0,k)` (solver/formatador) vs átomo `constant("i")` (saída canônica de complex_expand/conjugate) — duas formas coexistem para o mesmo número; unificar depende de equivalência em ℚ(i) | cross_domain report caso 3; casa com CPL-05/DEC-02 | AGUARDA-DECISÃO (DEC-02) |

Cross-referências (não duplicar): raízes complexas no caminho numérico → NUM-04; ilha aproximada
complexa → CPL-04/NUM-05; LP com entradas não-racionais/símbolo-livre → MAT-02; "objetivo com
integral dentro" só existe como RESULTADO de integrate (AST não tem nó Integral inerte — contrato
fixado por golden xd8).

## NUM — Numérico

| ID | Item | Origem | Status |
|----|------|--------|--------|
| NUM-01 | Trace da bisseção/nintegrate (sequência de intervalos/avaliações) ligando o record_trace declarado ao caminho real | NumericOptions.record_trace | EM ANDAMENTO (missão tracing-transversal, unidade NUMERIC em revisão) |
| NUM-02 | Somas infinitas aceleradas: Euler–Maclaurin/Wynn/AlternatingSigns com convergence_verified honesto | fila #10; sum.cpp | PENDENTE |
| NUM-03 | ODE acoplado + ordem>1 + métodos Adams/BDF; otimização com restrições | ode.cpp:12; fila #11 | PENDENTE |
| NUM-04 | Raízes complexas no caminho NUMÉRICO (solve devolve complex_number; grade bisseção cega para elas) | complex_analysis D-complex-2 | PENDENTE |
| NUM-05 | Double-policy para avaliadores numéricos (herdado F10/D29) | conformance decisões | AGUARDA-DECISÃO (DEC-07) |

## CPL — Complexos (fontes: complex_analysis.md D1–D9)

| ID | Item | Classificação original | Status |
|----|------|------------------------|--------|
| CPL-01 (D1) | Prova de que partes de complex_number são reais (motor D11/D15) | GAP-FORMAL | PENDENTE |
| CPL-02 (D3) | Euler/De Moivre/ramos de log-arcsin de argumento complexo — casa com TRG-02 | GAP-FORMAL | AGUARDA-DECISÃO (DEC-04) |
| CPL-03 (D4) | `arg` + impressão polar (bloqueado por π+ramos) | GAP-FORMAL | PENDENTE (deps TRG-02/03) |
| CPL-04 (D5) | Ilha aproximada COMPLEXA (Numeric com parte imaginária; D29) | GAP-FORMAL | PENDENTE |
| CPL-05 (D6) | equivalent()/poly_canon com coeficientes em ℚ(i) | GAP-FORMAL | AGUARDA-DECISÃO (DEC-02) |
| CPL-06 (D7/D8) | Limites em direction Complex + predicado domínio Complex em Assumptions | GAP-FORMAL | PENDENTE |
| CPL-07 (D9) | Parser de literal complexo ("3+4i" na borda externa) | GAP-FORMAL barata | PENDENTE |

## COR — Core/engine

| ID | Item | Origem | Status |
|----|------|--------|--------|
| COR-01 (=T04) | Cabeçalhos Symbolic emergindo da RewriteTable distinguíveis no casamento | F2b | PENDENTE |
| COR-02 (=T05) | Fronteira das APIs que devolvem Expression puro reportar FailureKind | failure.cpp | PENDENTE |
| COR-03 (=T02) | `evaluate_numeric` com politicização + avaliação controlada de precisão | structural.cpp | PENDENTE |
| COR-04 | Promover cancelamento racional ao equivalent() público (D01/D04 adversariais no caminho) | decisões D02 | AGUARDA-DECISÃO (DEC-01) |
| COR-05 | Canal pleno de condições downstream: substitute/simplify recebendo GuardedExpression | F4b | AGUARDA-DECISÃO (DEC-05) |
| COR-06 | Parciais mistas irrepresentíveis: Derivative canônico com variáveis no DiffVar | F6b | PENDENTE |

## LONG — Longo prazo (doc de design obrigatório antes)

| ID | Item | Condição |
|----|------|----------|
| LONG-01 | Hermite Reduction para integrais racionais | doc de design aprovado |
| LONG-02 | Algoritmo de Risch | missão dedicada; depende 1–11 maduros |
| LONG-03 | Arena/ponteiro intrusivo substituindo shared_ptr em Node (custo embarcado) | decisão de representação |

## DES — Decisões de projeto do apêndice D de API.md (pendentes/parciais)

| ID | Item | Estado registrado em API.md | Status |
|----|------|------------------------------|--------|
| DES-01 (=D11) | Internalizar `Node` + fábricas validadas | pendente — **pré-requisito** do alvo embarcado | PENDENTE (alta prioridade embarcado) |
| DES-02 (=D12) | Normalização NA CONSTRUÇÃO (escolha registrada; exceção obrigatória Hold/Inactive) | pendente | PENDENTE |
| DES-03 (=D15) | Semântica dos relacionais: faltam valor de verdade, dobra entre literais e impressão matemática | parcial | PENDENTE |
| DES-04 (=D25) | Orçamento restrito completo: arena/nó compacto/traversal iterativo (tetos de bytes já existem) | parcial | PENDENTE (casa com LONG-03) |
| DES-05 (=D27) | Identifier sem heap até o fim: `<sstream>` do formatador ainda pendente | parcial | PENDENTE |

## DEC — Decisões pendentes do usuário

| ID | Decisão | Destrava |
|----|---------|----------|
| DEC-01 | Cancelamento racional no equivalent() público? (manterstatus quo-correto: oráculo forte vs promover com hipóteses) | COR-04; provas diretas A05/A06 |
| DEC-02 | poly_canon/equivalent com coeficientes ℚ(i)? | CPL-05 |
| DEC-03 | IntegrateOverRegion: criar API ou remover do enum Operation? | promessa órfã no enum |
| DEC-04 | Política única de ramos log/arcsin/potências reais+complexas | TRG-02, CPL-02, valores especiais |
| DEC-05 | Canal de condições: Assumptions genérico vs API dedicada p/ GuardedExpression; tags F9 | COR-05, SLD-04 |
| DEC-06 | Kinds Sec/Csc na AST (fábricas aditivas)? | INT-06 |
| DEC-07 | Double-policy p/ avaliadores numéricos | NUM-05 |
| DEC-08 | Renome poly-canon→canonical-kernel (cosmético) | higiene |

---

## Triagem de marcadores antigos removidos (implementados/superados)

- `composition.hpp`: map_terms (traversal REAL via rewrite_levels), fixed_point/nest_while
  (contrato de parada documentado no topo de composition.cpp com default_limits()),
  map_thread (all_lists/aligned_lengths tratam listas desiguais) — todos reais desde a Fase 2.
- `patterns.hpp`: replace_all tem traversal real por níveis (walk.cpp, Fase 2).
- `complexity.cpp`: best_candidate escolhe candidato por custo real em simplify.cpp (Fase 3).
- `engine/limits.cpp`: marcado no próprio código como "ATENDIDO na fase runtime".
- `index.cpp`: extração de partes REAL vive em algebra/structural.cpp (contrato em core/index.hpp).

## Arquivos obsoletos arquivados (não apagar histórico — mover para docs/archive/)

- docs/archive/notes_unit5_design.md — UNIDADE 5 concluída (recorrências implementadas);
  pendentes extraídos: TRG-05 (pythagorean_rule) e INT-06 (sec/sech kinds)
- docs/archive/notes_unit6_design.md — UNIDADE 6 concluída (linha √-quadrática);
  pendentes extraídos: INT-12 (multi-radical); SR-27 já coberto por INT-11
- docs/feedback.txt removido: 0 bytes desde o estágio esqueleto
- Mantido ativo: notes_unit7_design.md (retails INT-01 em aberto)