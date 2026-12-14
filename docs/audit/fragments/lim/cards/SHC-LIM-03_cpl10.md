# SHC-LIM-03 — CPL-10 `difference_of_reciprocals` (src/calculus/limit_detail.cpp:748, ganho finite_limit:831)

**Hipótese:** mini-técnica-geral-vs-ataho-por-forma; vizinhança B1 exercita 3 termos, resíduos
irracions, zeros ordem≠1, potências ≠−1 e preempção M'(t)≠0.

**Veredito: PARCIALMENTE REFUTADA (no sentido forte) + classe única real confirmada.**
Todas as publicações verificadas CORRETAS. Mas a ablação prova que, para recíprocos com
denominadores POLINOMIAIS, o gancho é COMPORTAMENTALMENTE REDUNDANTE: a rota racional geral
(cancel_common_roots + pole_route) dá as MESMAS respostas em todos os casos testados. O valor
único do gancho existe somente para denominadores NÃO-polinomiais.

## Evidência (famílias C + probe_extra; out_base/out_noCPL10/out_extra*.jsonl)
Ablação B2/B3 decisiva: **desligar CPL-10 → 0 mudanças nas 55 variantes** (incl. C01/C07/C10
que disparam no baseline). Quem responde sem o atalho:
- C01 1/(x−1) − 2/(x²−1)@1 = 1/2 ✓ (rota racional: cancelamento de raízes comuns);
- C10 1/x − 1/(x+x²)@0 = 1 ✓; C07 1/(x−1)+1/(1−x)@1 = 0 ✓;
- Precedência documentada CONFIRMADA: C02 2/(x−1)−1/(2x−2)@1+ e C09 3/(x−1)−6/(3x−3)@1+
  (guard M'≠0 recusa publicar) → rota racional publica +∞ correto; D05 merge 3/(x−1)@1+ → +∞ ✓;
- C03 três recíprocos comuns@1 two-sided → DoesNotExist ✓ (verdadeiro: (7/6)/h);
- C05 1/(x−1)²+1/(x−1)@1 → Exists +∞ ✓ (paridade par da rota de polos); C06 1/x²+1/x@0 → +∞ ✓;
- C08 zeros distintos@1+ → +∞ ✓ honesto.

Classe ÚNICA do CPL-10 (probe_extra.cpp, denominadores opacos ao split_rat):
- E01 1/tan(x) − 1/x@0 = 0 (cot x − 1/x) — base=exists(0) SÓ com gancho; sem-CPL10=unknown ✓;
- E02 2/(sin x + x) − 1/x@0 = 0 — idem ✓;
- E03 1/(sin x+2x) − 3/x@0 (M'=1·1+(−3)… ≠0; real diverge ~−8/(3x)) → Unknown honesto ✓.
Ambos verificados numeric-evidence dps=60 (extrapolação bate com claim).

Vizinhança ausente honesta:
- C04 √2/(x−1) − 2√2/(2x−2)@1 (0) — escalar não-racional fora da classe (documentado). S3.

## Severidade
**OK (técnica sound)** dentro de sua classe; nota informacional: redundância demonstrada por
ablação na sub-classe polinomial ( Candidato a refusion futuro: manter só o caminho
não-polinomial ou delegar polynomial-case à rota racional — decisão do mantenedor, NÃO proposta
como correção nesta auditoria report-only ). Escalares irracionais (C04) = S3 menor.

## Proposal-if-any
Nenhuma remoção proposta: a ablação prova equivalência apenas NA sub-classe polinomial; o resto
depende do gancho. Eventual simplificação: fazer difference_of_reciprocals delegar quando ambos
os denominadores parseiam em split_rat (reduz código duplicado de path mental, mesmo resultado —
prerequisito: testes goldens do CPL-10 devem cobrir E01/E02 antes).