# SHC-DIF-04 — fn abstrata: aridade ≠ 1 e ausência SEM canal de motivo

**Severidade:** S3 + **S4-candidato** (assimetria de observabilidade; triagem humana pendente)
**Base:** `467de06` · **Frente:** shc-dif · **Fragmento:** `SHC-DIF-04`

## Atalho auditado (file:line @467de06)
- `src/calculus/diff_detail.cpp:219-226` — `diff_abstract_fn`
- **`:221`** `if (args.size() != 1) return std::nullopt;   // D1: aridade 1; f(x,y) não diferenciável aqui`

## Evidência
| Caso | Entrada | Engine | Veredito |
|---|---|---|---|
| DER-A8-f(x,y)-arity | `d/dx f(x,y)` | ausente (DEC-D=D1) | ABSENT-HONEST |
| DER-A11-abstract-g-zeroargs | `abstract_function()` sem argumentos | ausente, **sem motivo visível** | ABSENT-HONEST |

Contraste positivo: o canal de recusa **nomeada** existe no produto (`reject()` em
`differentiate.cpp:69/:80/:99-100` para ordem negativa; `blocked_at`/`not-supported` no canal
vetor, `differentiate.cpp:50`). Em `:221` há apenas `std::nullopt` silencioso — o consumidor
escalar não distingue "não implementado" de "não aplicável".

## Por que NÃO é S2
Não há claim falso nem resultado incorreto: a saída é ausência. A assimetria é de
observabilidade/diagnóstico ⇒ registrada como S4-**candidato**, não promovida unilateralmente.

## Bloqueados nesta ficha
Nenhum caso BLOQUEADO; a classificação final S3 vs S4 fica **pendente de triagem humana**.
