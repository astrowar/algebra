# SHC-DIF-08 — canal vetor: bloqueio posicional nomeado (controle positivo)

**Severidade:** OK · **Base:** `467de06` · **Frente:** shc-dif · **Fragmento:** `SHC-DIF-08`

## Atalho auditado (file:line @467de06)
- `src/calculus/differentiate.cpp:50` — `result.blocked_at = index;`
- `src/calculus/differentiate.cpp:136-139` — `derive_vector()`, `invalid_container()` para não-lista

## Evidência
| Caso | Entrada | Engine | Veredito |
|---|---|---|---|
| DER-E6-vector-channel | lista de 2 componentes, 2º sem suporte | `{n:2, blocked_at:2, failure:'not-supported'}` | OK |

O contrato reporta **onde** parou e **por quê**; nenhum valor parcial silencioso. Serve de
contraste direto para SHC-DIF-04 (API escalar sem canal de motivo).

## Bloqueados nesta ficha
Nenhum.
