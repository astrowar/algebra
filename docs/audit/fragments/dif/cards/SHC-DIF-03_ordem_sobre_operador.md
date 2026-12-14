# SHC-DIF-03 — ordem > 1 sobre nó `Derivative` ausente (contraste: funciona em todo o resto)

**Severidade:** S3 · **Base:** `467de06` · **Frente:** shc-dif · **Fragmento:** `SHC-DIF-03`

## Atalho auditado (file:line @467de06)
- `src/calculus/diff_detail.cpp:~218` — gap documentado: *"Ordem >1 sobre nó Derivative continua ausente"*
- `src/calculus/differentiate.cpp:29-32` — `apply_order()` itera sobre a expressão mas **não desce** em nós `Derivative`

## Evidência — contraste medido (técnica geral existe, falta só o caso-base)
| Caso | Entrada | Veredito |
|---|---|---|
| DER-A9-order2-f(x) | `d/dx D[f(x),(2)]`, f abstrata | **ABSENT-HONEST** |
| DER-F8-order2-quotient | ordem 2 sobre `(x²+1)(x−1)⁻¹` | OK (exact-evidence) |
| DER-F1-order2-sin(2x+1) | ordem 2 → `−4sin(2x+1)` | OK (exact-evidence) |
| DER-F2-order3-poly | ordem 3 → `60x` | OK (exact-evidence) |
| DER-F3-order4-exp(3x) | ordem 4 → `81e^{3x}` | OK (exact-evidence) |
| DER-F4/F4b parciais mistas | `D[{x,2},{y,1}]` = `6y²` = 147/50 em y=−7/10; Clairaut confere | OK / OK(exact-evidence) |

Ou seja: ordens 2–4, derivadas parciais múltiplas e a convenção ODE-generalizada
(`D[f(u),(1)]·u'`, citada em `diff_detail.cpp:224-226`) funcionam; **apenas** aplicar ordem
rema sobre um assento operador cai em ausência.

## Correção de evidência anterior (importante)
A corrida pré-retomada reportava `FAIL` para F1/F2/F8/H4/H5. Esses FAIL eram **artefato do
verificador** (diferença central iterada com h=1e-6 ⇒ cancelamento catastrófico). Com referência
exata (SymPy) todos viram OK. **Nenhuma ficha S1/S2 deve ser aberta a partir deles.**

## Bloqueados nesta ficha
Nenhum caso BLOQUEADO.
