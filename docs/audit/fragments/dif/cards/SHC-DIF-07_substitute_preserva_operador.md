# SHC-DIF-07 — `substitute` preserva o assento operador (comportamento documentado)

**Severidade:** OK · **Base:** `467de06` · **Frente:** shc-dif · **Fragmento:** `SHC-DIF-07`

## Atalho auditado (file:line @467de06)
- `src/calculus/diff_detail.cpp:~214-218` (comentário): *"substitute x→a produz D[f(a),(1)] (=f'(a))
  sem tocar o engine (replace_deep desce em Derivative preservando fn_identity)"*

## Evidência
| Caso | Entrada | Engine | Veredito |
|---|---|---|---|
| DER-A10-substitute-point | `substitute(D[f(x),(1)], x=2)` | `D[f(2),(1)]` | OK (evidência estrutural; forma == expectativa registrada no probe) |

A forma observada coincide com a intencao declarada no próprio produto ⇒ **não** é defeito.

## Observação registrada (não-classificada)
A convenção mantém o assento operador sobre operando **constante**. Se o mantenedor preferir
avaliar cedo (`f'(2)` como valor), é decisão de design com impacto em goldens — registrado como
observação, sem severidade atribuída.

## Bloqueados nesta ficha
Nenhum.
