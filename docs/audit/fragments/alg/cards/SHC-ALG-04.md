# SHC-ALG-04 · collapse_hit/match_squared_pair — SEMENTE (vi-b): estado @467de06 + ABLAÇÃO B2/B3

**Atalho auditado:** `collapse_circular`/`collapse_hyper` (src/internal/trig_identities.cpp
l.783-807): tabela de 8 combinações de sinais gateada por `is_unit` (±1); pareamento canônico por
KIND independentemente da ordem dos operandos (l.812-845, pós-fix EQU-001/EQU-HYP).

## Estado atual @467de06 (pins medidos, p_collapse.jsonl / p_trigreduce.jsonl)
- **EQU-001 FIXED-VERIFIED:** `equivalent(sen²x−cos²x, 1)` = **false** honesto nas DUAS ordens
  (CO-01/CO-02); `full_simplify(sen²−cos²)` = **−cos(2x)** (TR-PIN-04, forma canônica correta).
- **EQU-HYP-001 FIXED-VERIFIED:** `-cosh²+sinh² ≡ cosh(2t)` = **false** (CO-14); legítimos preservados:
  `-cosh²+sinh² ≡ −1` true (CO-13), `cosh²−sinh² ≡ 1` true (CO-12), `cosh²+sinh² ≡ cosh(2t)` true (CO-15).
- Tabela correta em TODAS as 8 combinações testadas; coef ≠ ±1 corretamente FORA (CO-06 resolvido
  por OUTRO caminho, ver abaixo); ângulos diferentes ausente honesto (CO-07 false);
  escala ½ resolvida por álgebra racional pura (CO-09 TRUE — não depende da tabela).
- DEC-06=B tanh² = 1−cosh⁻² confirmado (CO-16).

## ABLAÇÃO B2 (`ablation_1_collapse.patch`: tabela desligada) × malha completa (B3)
Diferenças medidas (p_*_ABL1.jsonl vs baseline):
1. **Provas GERAIS sobrevivem sem a tabela:** CO-05 (s²+c²≡1), CO-09 (escala ½), CO-06
   (3s²+4c²≡4−s²), TR-EQ-09… todos continuam TRUE — carregados por `pythagorean_rule`
   (rewrite cos²→1−sin², l.194+) + diferença racional EXATA (`rational_difference_zero`).
   → **A tabela NÃO mascara a prova geral para identidades de ELIMINAÇÃO.**
2. **O que morre sem a tabela (vira AUSÊNCIA HONESTA, nunca valor errado):** toda SÍNTESE de
   ângulo-duplo — CO-03/04/11 (`sen²−cos² ≡ −cos2x`) viram false; CO-15 hiperbólica idem;
   simplify perde PIN-04 (ecoa entrada). Nenhum outro caso muda.
3. Pin de segurança: nenhum caso flipou de false→true; zeros regressões de soundness pela remoção.

## Lacuna geral real descoberta na varredura (mesma raiz)
`equivalent(2·sen²x, 1−cos2x)` = **FALSE** MESMO COM a tabela (dbg4) — identidade textbook;
a síntese n·θ existe no repo apenas como (a) half-angle expansion e (b) esta tabela unit-only.
Não há motor geral de folding de argumento. O caminho exponencial genérico (`trig_to_exp`,
exp_power/exp_product rules) EXISTE mas NÃO é consumido por `equivalent()` (CO-22 mostra imagens;
CO-23 `false-exp-path` prova que a decisão não usa o anel exp) — implementações paralelas,
risco de drift catalogado.

**Classificação final:** regra geral disfarçada de tabela? **NÃO para provas; SIM para síntese.**
A tabela é camada estreita sobre método geral mais amplo; o que ela cobre sozinha (síntese
angle-doubled, coef unit-only) é exatamente a TÉCNICA GERAL AUSENTE nº2 do relatório.

**Severidade: OK** (estado corrigido, pins verificad) + **S3** lacunas de completude
(síntese n·θ; padrões k·sen²; consumo do caminho exp na decisão de equivalência) + **S5**
(paralelismo trig_to_exp × pythagorean_rule × π-table = três motores da mesma teoria).