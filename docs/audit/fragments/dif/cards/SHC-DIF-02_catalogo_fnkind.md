# SHC-DIF-02 — catálogo `FnKind`: gamma/erf/floor/sign fora das regras

**Severidade:** S3 · **Base:** `467de06` · **Frente:** shc-dif · **Fragmento:** `SHC-DIF-02`

## Atalho auditado (file:line @467de06)
- `src/calculus/diff_detail.cpp:231-232` (comentário declares: *"gamma/erf/floor/sign/relacionais estão FORA das regras: ausência honesta"*)
- `src/calculus/diff_detail.cpp:240-254` — `switch` cobre Sin/Cos/Tan/Arc*/Sinh/Cosh/Tanh/Exp/Log/Abs; **`:254 default: return std::nullopt;`**

## Evidência
| Caso | Função | Engine | Veredito |
|---|---|---|---|
| DER-G1-erf | `erf(x)` | ausente | ABSENT-HONEST |
| DER-G2-gamma | `gamma(x)` | ausente | ABSENT-HONEST |
| DER-G3-floor | `floor(x)` | ausente | ABSENT-HONEST |
| DER-G4-sign-native | reaplicar sobre `Sign` já publicado | ausente | ABSENT-HONEST |
| DER-G9-abs-x-times-x | `\|x\|·x` | regra fator-a-fator `sign(x)·x+\|x\|` (=2\|x\| p/ x≠0) | SKIP (verificador não avalia nó nativo `Sign`) |

Derivadas conhecidas não publicadas: `2e^{-x²}/√π`, `γ(x)ψ(x)`, `0` em ℝ∖{0}.

## Nota metodológica
G6/G9 ficaram **SKIP** porque o verificador independente não tem catálogo para o nó `sign`
native — isso é limite do verificador e **não** é acusação ao produto.

## Bloqueados nesta ficha
Nenhum caso BLOQUEADO (2 SKIP registrados acima, com motivo).
