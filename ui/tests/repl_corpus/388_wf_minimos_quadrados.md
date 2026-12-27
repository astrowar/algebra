# 388 — Regressão linear por mínimos quadrados (A1, cap. 12)

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste caso: sem porta nomeada `least_squares` segue aberto (L-LS) — o workflow fecha manualmente via `transpose`/`matmul`/`inverse`.

**Problema.** Ajustar y = a + b·x aos pontos (0,1), (1,2), (2,2), (3,4) por
mínimos quadrados. Gabarito: a = 0.9, b = 0.9 (equações normais
AᵀA·[a,b]ᵀ = Aᵀy, com AᵀA = [[4,6],[6,14]] e Aᵀy = [9,18]).

**Passos.** `transpose` da matriz de projeto, `matmul` para AᵀA e Aᵀy,
`inverse` de AᵀA e produto final.

**Resultado.** Correto: `list(list(9/10), list(9/10))`. O REPL fecha o
workflow completo de mínimos quadrados com as portas de matriz atuais
(sem porta nomeada `least_squares` — achado de design: costura pura,
candidato barato, ver análise).
