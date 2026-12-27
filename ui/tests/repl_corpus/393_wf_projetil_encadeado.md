# 393 — Projétil (balística, encadeado)

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste caso: W6 teto de 8 bindings (`SYM_UI_MAX_VARS 8`) segue aberto; W7/W8 contornados com workarounds neste caso.

**Problema.** Lançamento a 45° com v0 = 20 m/s, g = 49/5 m/s². Gabaritos:
alcance R ≈ 40.816327 m, tempo de voo T ≈ 2.886150 s, altura máxima
H ≈ 10.204082 m, velocidade de impacto = 20 m/s (conservação).

**Encadeamento.** Parâmetros entram como bindings (`v0`, `g`) e cada etapa
consome a anterior: `vx`, `vy` (com √2/2 embutido), `R`, `T`, `H` derivados
de `vx`/`vy`/`g`; `numv` avalia cada resultado encadeado; a identidade
H = gT²/8 é verificada simbolicamente após `clear`.

**Achados de workflow.**
- **W6 — teto de 8 bindings** (`SYM_UI_MAX_VARS`): a primeira versão com
  `c`/`s` separados estourava (`too many session bindings`); a solução foi
  embutir √2/2 em `vx`/`vy`. Workflows longos precisam de `clear` por fase.
- **W7 — verificação via bindings estoura profundidade**: `simplify(H-g*T^2/8)`
  (com H/T expandindo para vx/vy/v0/g) dá `nesting too deep`; a identidade
  só fecha com símbolos soltos (após `clear`). A expansão textual de
  bindings aninhados não simplifica antes de reparsear.
- **W8 — `numv` não digita trigonométricas**: `numv(cos(pi/4))` recusa
  `transcendent_not_digitized`; decimais de 10 dígitos nem parseiam. O
  workflow contorna com a forma racional √2/2.
