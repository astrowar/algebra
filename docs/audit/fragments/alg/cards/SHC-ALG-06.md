# SHC-ALG-06 · engine rules.cpp — SEMENTE (v-a): ORDEM-DE-IF decide resultado? + confluência

**Atalho auditado:** `step_node` prime-regra-que-produz-vence por nó (src/engine/rules.cpp
l.186-196); sets fixos algebraic/poly/rational/trig/complex/special (l.246-266).

**Catálogo (RW-01..09, ids aplicados medidos):** kAddZero(101) x+0→x · kMulZero(102) · kMulOne(103)
· kPowOne(201) · kPowZero(202) · kReciprocalCancel(301) b·b⁻¹→1 · kSinZero/kCosZero/kTanZero
(401-403, argumento ZERO LITERAL) · kComplexRealOnly(501) · kExpZero/kLogOne/kAbsZero(601-603).

**Hipótese ordem-de-if: REFUTADA para ORDEM entre sets.** Gemeos estruturalmente permutados
(RW-T1..T9: zeros posicionais, cancelamentos recíprocos em ordens distintas, árvore mista) sob
`transformation_rules` direta vs REVERSA → **confluentes em todos os 9** (`confluent=true`,
saídas idênticas). Motivo estrutural: os predicados particionam por tipo de nó; a única sobreposição
(Mul: kMulZero/kMulOne/kReciprocalCancel) converge independentemente da ordem testada (zero sempre
domina; um nunca destrói o par do outro antes dele vencer na rodada seguinte — ponto fixo).

## Mas: SHAPE-DEPENDÊNCIA real encontrada (S4 fragilidade)
- RW-T4/T5/T9: `a·b·b⁻¹`, `b⁻¹·a·b`, duplo-cancel `x·y⁻¹·y·x⁻¹` construídos como mul ANINHADO
  (`mul(mul(a,b),b⁻¹)`) → **nenhuma regra dispara** (applied=∅, saída = entrada). kReciprocalCancel
  exige nós Mul FLAT (l.121-142 varre `e.args()` sem achatamento). O motor transforma o AST RAW,
  sem pré-canonicalização — pré-condição não documentada no header. Gemeos semanticamente iguais
  tratados differently conforme construção, não conforme ordem de regras.
- RW-08: `sin(pi)` inerte na camada engine (tabela literal-zero apenas); a generalização π
  (quartos racionais mod período) vive em OUTRA unidade (trig_identities `pi_special_value_rule`
  l.134-160) — motores paralelos, risco de drift S5 catalogado.

**Severidade: S4** (fragilidade shape-dependente undocumented) + nota S5 (π-table paralela).
Nenhum resultado ERRADO: saídas stuck são identidades fiéis (ausência), confluência mantida.