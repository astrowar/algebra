# SHC-SLV-04 — SLVF-004/005 · S5 (cosmético/informativo) · degenerados e c-opaco fora do range

- **SLVF-004 (S5):** c=±1 nas dobras mono gera DOIS geradores idênticos (arccos(1)=−arccos(1)=0 ⇒ {0+2πk} duplicado; idem sin ±1, cos −1). Verificação numérica OK (resíduo 0). Semântica-de-conjunto já documentada (SOLV-D2); dedupe = higiene.
- **SLVF-005 (S5-info):** `sin(x)=pi()` / `cos(x)=pi()` → BranchLimited POPULADO com arcsin/arccos(π) (ramos complexos; em ℝ não há solução pois π>1). Bound de range só decide nó Rational (`rational_within_unit` trig_solve.cpp:59) — \|π\|>1 não provado. BranchLimited é honesto (não alega completude), mas nsol>0 pode enganar consumidor. Eco do resíduo conhecido F2 §3 itens 5–6 ("zero hole conhecido" + nota de rechechar simplify×radicais).
