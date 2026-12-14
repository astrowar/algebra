# SHC-ALG-07 · engine × equivalence: regras "seguras" que equivalent() RECUSA — inconsistência cruzada

**Atalho auditado:** rule sets predefinidos rotulados "identidades seguras"
(src/engine/rules.cpp cabeçalho l.2; include/symmath/engine/rules.hpp) versus pins de contrato da
casa (D01/D04 pegadinhas; eq_probe F4d/F6e/f; DEC-09=A pendente).

**Medição (p_rules.jsonl RW-X1/X2/X3 — transform publica, depois equivalent() julga):**
| par | transform diz | equivalent() diz | pin da casa |
|---|---|---|---|
| RW-X1 `0·(1/x)` | → 0 (kMulZero) | **false** | D04/F4d: `0*(1/x)≢0` sem domínio |
| RW-X2 `x·x⁻¹` | → 1 (kReciprocalCancel) | **false** | D01/F4a: `x/x≢1` sem nonzero(x) |
| RW-X3 `0^0` | → 1 (kPowZero) | **false** | F6e/f: 0^0 indeterminado nos literais |
| (RW-05 `x^0`→1) | → 1 | true HOJE | DEC-09=A: canon vai exigir nonzero(x) — DESINCRIÇÃO programada |

**Análise:** o próprio motor de equivalência RECUSA cada identidade que as rules publicamente
rotuladas "seguras" reescrevem sem hipóteses. Enquanto `transform` for vendido só como reescrita
de forma (não prova), é tensão de contrato; mas o comentário do módulo chama os sets de
"identidades seguras" e consumidores de normalização podem usá-los como passo de simplificação —
nesse uso, X1/X2 produzem formas NÃO equivalentes no domínio da casa. X3 é inconsistência INTERNA
(classe engine aceita 0^0=1; classe core recusa). RW-05 é espelho do EQU-002: quando DEC-09(A)
落地 no canon, kPowZero vira violação de política sincronizada — registrar como debt.

**Severidade: S2-candidato** (contrato "identidades seguras" × política domain-honest; triagem
humana/arbitragem DEC — report-only, nada alterado).