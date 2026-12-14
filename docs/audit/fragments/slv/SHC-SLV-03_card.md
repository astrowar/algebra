# SHC-SLV-03 — SLVF-003 · S3 (gap declarado, ausência honesta) · gate refused.size()==1 perde sistemas multi-recusa

| Campo | Valor |
|---|---|
| Atalho | dispatch `refusal_solution` |
| File:line | `src/solver/solve.cpp:541` e `:545` (ambos exigem `refused.size() == 1`); multi-recusa/misto cai em `failed_set(NotSupported)` |
| Evidência | SY-01 `[sin(x)=1/2, cos(x)=1/2]` → NotSupported ainda que cada componente fecha sozinho pela família; SY-02 `[x²−4, sin(x)=1/2]` idem. Ablação: invariantes (nada muda sem o dispatch) |
| Julgamento | Ausência honesta CONFIRMADA — nenhuma resposta errada nem perda silenciosa. Lacuna de CAPACIDADE já enfileirada como SLD-06 (docs/solver_engine_report_fecho.md §5) |
| Severidade | S3 (vizinho ausente = lacuna, nunca defeito) |
