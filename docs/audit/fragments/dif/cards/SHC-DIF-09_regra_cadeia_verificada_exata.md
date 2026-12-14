# SHC-DIF-09 — regra da cadeia / potências de variável / somas grandes: SOUND sob referência exata

**Severidade:** OK · **Base:** `467de06` · **Frente:** shc-dif · **Fragmento:** `SHC-DIF-09`

## Escopo
47 casos das famílias `B-variable-power` (11), `C-composition-depth` (8), `D-large-sums` (2),
`H-product-quotient` (8) + núcleos concretos A/E — todos verificados contra a **derivada nth
exata** (SymPy 1.14 aplicada à mesma gramática do probe), tolerância explícita 1e-14 relativa.

Exemplos: `x^x`, `(sin x)^x`, `x^(ln x)`, `x^(-x)`, `(x²+1)^x`, `(x+1)^(x−1)`, `tan(x)²`,
`sin(cos(tan x))`, `log(sin(exp x))`, `sinh(cosh(tanh x))`, `sec(x)²`, `arcsin(tanh x)`,
soma de 50 termos polinomiais, soma de 30 termos `sin/k`, quocientes, `(a+x)(b+x)`, `(x+a)/(x−a)`,
`(x+1)^(−2)`.

## Correção de evidência (achado central desta retomada)
| Caso | Corrida anterior | Retomada | Causa |
|---|---|---|---|
| DER-F1/F2/F8/H4/H5 (ordem ≥ 2) | `FAIL` | **OK (exact-evidence)** | O verificador comparava contra diferença central **iterada** com h=1e-6 → cancelamento catastrófico (ruido ≫ sinal; ex.: F2 difnum=1.17e7 vs motor correto 29.4). Artefato do verificador, **não** defeito do produto. |
| DER-F3-order4-exp(3x) | trava (RC=124 na corrida inteira) | OK (exact-evidence), 0.02s | mesmo `ndiff` iterado; substituído por referência exata |

Consequência prática: **nenhum S1/S2 da frente derivadas se sustenta**. As lacunas reais são
ausências honestas (SHC-DIF-01..05).

## Rotulagem de evidência
- `exact-evidence`: referência derivada pela gramática simbólica traduzível.
- `numeric-evidence`: apenas diferença central + FTC numérica (DER-B1-x^x, DER-B3-2^x) — rotulado
  como evidencia numerica, nunca tratado como prova.

## Bloqueados nesta ficha
Nenhum caso BLOQUEADO dentro deste escopo (o bloqueio da frente está em SHC-DIF-10).
