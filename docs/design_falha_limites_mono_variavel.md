# Falha de design: motor de limites mono-variável (derivada pela definição é inalcançável)

Data: 19/dez/2026 · Severidade: ALTO (bloqueia um workflow canônico) ·
Status: **aberto** (feature de lib; não é bug de borda)

## Sintoma

```text
> lim(((x+h)^2−x^2)/h, h, 0)      ausente: <unknown>
> lim((sin(x+h)−sin(x))/h, h, 0)  ausente: <unknown>
> lim(x+h, h, 0)                  ausente: <unknown>
> lim(sin(h)/h, h, 0)             <exists> 1
> lim(exp(−t), t, inf)            ausente: <unknown>
```

A definição de derivada — o workflow que os livros ensinam primeiro —
não fecha no REPL. O motor só resolve limites de expressões construídas
**apenas** na variável do limite.

## Causa raiz (design, não defeito pontual)

O motor de limites (`src/calculus/limit.cpp`, `limit_detail.cpp`) foi
projetado sobre `CanonPoly` (`src/internal/poly_canon.hpp`):

```cpp
using CanonPoly = flat_ordered_map<MonoKey, Rational>;  // monômio -> coeficiente
```

Os coeficientes são `Rational` por construção. Consequências encadeadas:

1. `eval_at` (avaliação direta no alvo) só aceita `Rational`, a variável do
   limite, e operações sobre eles — qualquer outro símbolo devolve
   `unsupported()`.
2. `parts_of`/`parse_expr` (decomposição racional) só aceitam `Rational` e a
   variável do limite; qualquer outro átomo é rejeitado.
3. `single_variable` exige que todo monômio seja na variável do limite.
4. Limites em ±∞ roteiam para `infinite_limit`, que herda a mesma
   restrição (e, na prática, não fecha nem `exp(−t)` em +∞).

Ou seja: o motor não tem um conceito de **parâmetro** — símbolos livres
não são tratados como coeficientes simbólicos, são rejeitados. Isso é uma
decisão de arquitetura (simplicidade + prova racional), não um esquecimento:
toda a cadeia de cancelamento/prova foi construída sobre aritmética exata
em ℚ.

## Por que é falha de design (e não apenas lacuna)

- A derivada pela definição é o workflow canônico de cálculo; um REPL de
  matemática que não a fecha perde credibilidade pedagógica (o `diff` da
  lib funciona, mas a *definição* não é auditável no REPL).
- A recusa é honesta (`<unknown>`, nunca palpite) — o problema é que a
  fronteira é estrutural e invisível: o usuário só descobre que `x` livre
  invalida qualquer limite quando tenta.
- O mesmo bloqueio impede limites em ±∞ (impróprios, assíntotas, decaimento)
  e qualquer limite com parâmetros (famílias de curvas, integrais dependentes
  de parâmetro).

## O que resolveria

Generalizar o motor de limites para **coeficientes simbólicos**:

1. `CanonPoly` com coeficientes `Expression` (ou uma camada de "polinômio
   em h com coeficientes em ℚ[x]") — `parts_of` aceita outros símbolos como
   coeficientes constantes em h.
2. `eval_at` simbólico: substituir a variável do limite e devolver uma
   `Expression` (não só `Rational`), com as mesmas regras de continuidade
   (Add/Mul/Pow/Fn com expoentes racionais), mantendo a honestidade de
   domínio (Fn sem valor notável → `unsupported`).
3. `leading_quotient_limit`/`pole_route` com coeficientes simbólicos: a
   razão de líderes `a/b` passa a ser uma expressão em `x` — a derivada
   pela definição é exatamente esse caso (`(2xh + h²)/h → 2x`).
4. `infinite_limit` com os mesmos coeficientes simbólicos (exp(−t) → 0,
   arctan → π/2, erf → ±1 exigem tabelas de valores no infinito).

Alternativa descartada: detectar o padrão `(F(x+h)−F(x))/h` e chamar
`differentiate` — seria fraude (a derivada não seria *por limites*).

## Evidência

- Workflow 396 (`ui/tests/repl_corpus/396_wf_pendulo_limites`): o limite
  `sin θ/θ → 1` funciona como justificativa; a derivada pela definição é
  marcada como fronteira W10.
- Achado W10 em `docs/workflows_engineering_physics.md`.
- Integrais impróprias (workflow 390) esbarram no mesmo motor: `inf`
  fica em substituição formal não avaliada (`erf(inf)`, `arctan(inf)`).

## Registro

Anotado a pedido do dono em 19/dez/2026 como **falha de design** (não
bug): comportamento honesto, arquitetura que precisa mudar. Não corrigir
por patch na borda — qualquer "fix" que faça `lim` chamar `diff` seria
falso anúncio.

É a entrada **D1** do registro consolidado em `docs/design_falhas.md`
(outras falhas de design: iteração ausente, expansão textual, registro
process-global, `dsolve` sem IC, decimais, digitação, dualidade CMD).
