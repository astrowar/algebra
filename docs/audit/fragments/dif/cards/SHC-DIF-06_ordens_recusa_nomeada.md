# SHC-DIF-06 — ordens fracionária/negativa/zero: recusa NOMEADA (controle positivo)

**Severidade:** OK · **Base:** `467de06` · **Frente:** shc-dif · **Fragmento:** `SHC-DIF-06`

## Atalho auditado (file:line @467de06)
- `src/calculus/differentiate.cpp:20-22` — `integral_order()` exige inteiro não-negativo
- `src/calculus/differentiate.cpp:69` e `:80` — `reject("differentiate: ordem negativa ...")`
- `src/calculus/differentiate.cpp:99-100` — mesma recusa em `derivative_of`

## Evidência
| Caso | Entrada | Engine | Veredito |
|---|---|---|---|
| DER-F5-fractional-order | `DiffVar{x,1/2}` | ausente (sem prova de integralidade) | ABSENT-HONEST |
| DER-F6-negative-order | ordem < 0 | `rejected` com mensagem | OK |
| DER-F7-order0-identity | ordem 0 | devolve a entrada | OK |

Sem ação proposta: técnica genérica sound. Esta ficha existe como **controle negativo positivo**
da frente — prova que o canal de recusa nomeada *existe* e é usado, o que dá peso à assimetria
registrada em SHC-DIF-04.

## Bloqueados nesta ficha
Nenhum.
