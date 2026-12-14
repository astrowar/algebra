# SHC-DIF-01 — gate `same_var` em `diff_abs`: ausência mesmo com hipótese declarada

**Severidade:** S3 (lacuna declarada; ausência honesta — nenhum valor errado publicado)
**Base:** `467de06` · **Frente:** shc-dif · **Fragmento:** `SHC-DIF-01`

## Atalho auditado (file:line @467de06)
- `src/calculus/diff_detail.cpp:178-191` — `diff_abs(u, ctx)`
- **`:179`** `if (!same_var(u, *ctx.var)) return std::nullopt;`
- `src/calculus/diff_detail.cpp:18` — `same_var(a,b) { return expr_equal(a,b); }` (igualdade **sintática literal**)

## Evidência (probes verificados)
| Caso | Entrada | Engine | Veredito |
|---|---|---|---|
| DER-E3-abs(x*y)-nonzero-x | `\|x·y\|′` sob `nonzero(x)` | ausente | ABSENT-HONEST |
| DER-G8-abs-2x-nonzero | `\|2x\|′` sob `nonzero(x)` | ausente | ABSENT-HONEST |
| DER-G5-abs-x-nohyp | `\|x\|′` sem hipótese | ausente | ABSENT-HONEST (correto) |
| DER-G7-abs-x-positive | `\|x\|′` sob `positive(x)` | `1` | OK (exato) |

Nenhum caso publicou valor errado: o gate é **conservador**, não falsante.

## Por que é lacuna e não defeito (§4)
A regra da cadeia para `|u|` já existe no produto (`sign(u)·u'`, usado em G9 por absorção
fator-a-fator). O gate `:179` exige que o argumento seja **literalmente** a variável, logo
formas matematicamente equivalentes (`2x`, `x·y`) caem em ausência. Técnica geral ausente:
diferenciação de `|u|` via cadeia, com hipótese `nonzero(u)` em vez de `nonzero(var)`.

## Ablação/remoção
Não proposta. A remoção do gate exigiria prova de `nonzero(u)`; hoje a saída seria palpite.

## Bloqueados nesta ficha
Nenhum caso BLOQUEADO.
