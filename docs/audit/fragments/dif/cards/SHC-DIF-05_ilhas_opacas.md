# SHC-DIF-05 — ilhas opacas (Numeric/approx, Hold/inactive, lista→escalar, ±∞)

**Severidade:** S3 · **Base:** `467de06` · **Frente:** shc-dif · **Fragmento:** `SHC-DIF-05`

## Atalho auditado (file:line @467de06)
- `src/calculus/diff_detail.cpp:283` — `// Numeric/Lambda/Apply/Hold/Piecewise/...: ausencia honesta` (switch cai em `default`)
- `src/calculus/diff_detail.cpp:236` — `if (args.size() != 1) return std::nullopt;` (lista→escalar, pin XD1d)

## Evidência
| Caso | Entrada | Engine | Veredito |
|---|---|---|---|
| DER-E4-inactive-sin | `sin` inerte (Hold) | ausente | ABSENT-HONEST |
| DER-E5-list-scalar | lista em API escalar | ausente | ABSENT-HONEST (pin XD1d confirmado) |
| DER-E8-pos-infinity | ponto `+∞` | ausente | ABSENT-HONEST |
| DER-E7-approx-leaf | folha `Numeric` aproximada | registrado | **SKIP** (probe é somente-registro por design) |

## Lacuna
Nenhuma rota canônica converte representações aproximadas/inertes em símbolo derivável antes de
`differentiated()` — o usuário recebe ausência sem caminho de normalização sugerido.

## Bloqueados nesta ficha
Nenhum caso BLOQUEADO (E7 SKIP intencional).
