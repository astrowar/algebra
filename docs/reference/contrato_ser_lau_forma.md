> **Status (revisão 2026-12-25, HEAD `32b52bad`):** decisão **implementada** conforme adotado (árvore aditiva com expoentes negativos no `expression` existente — ver `series.hpp:72`); documento mantido como registro da decisão.

# Contrato SER-LAU — forma do dado Laurent (decisão registrada ANTES do código)

Data: 2026-12-14 · Frente: impl-calculo (lote FASE-B cálculo/séries/integrais) · ID backlog: SER-LAU

## Decisão
A série de Laurent em polo real é representada **dentro do campo `expression` existente de
`SeriesData`** como árvore aditiva comum: termos `c·(x−x0)^e` com expoente INTEIRO `e`
(podendo ser negativo, nó `Pow` corrente do núcleo) + residual `O((x−x0))^order` no formato já
contractado. **NENHUM struct público novo e NENHUMA mudança de assinatura**: `series()` já aceita
`expansion_point`; o canal Laurent é uma rota interna de `src/calculus/series.cpp`.

## Opções avaliadas
1. **(adotada) Árvore aditiva com expoentes negativos no `expression` existente.**
   - Prós: footprint mínimo (prioridade do dono = TAMANHO); `normal_series`, `has_residual_term`,
     `coefficient()` e todo o consumidor existente funcionam sem mudanças; a régua HY-07 não exige
     regen de apêndices (zero adição em cabeçalho público).
   - Contras: expoentes negativos não são um campo tipado (consumidor que precisar de `(m, coeff[])`
     parseia a árvore — mesmo custo que qualquer struct irmã exigiria mapear para a árvore depois).
2. Struct irmã `LaurentData{ point, order, vector<pair<ll,Rational>> }` (rejeitada): superfície
   pública nova (expoentes negativos tipados), regen HY-07, dois caminhos de renderização para o
   mesmo matemático — byte extra sem caso consumidor hoje (resíduos dependem CPL-04/DEC-02, HOLD).

## Semântica (contrato público resultante)
- Gatilho: o integrando/série tem fator `Pow(base, k)` com `k` inteiro NEGATIVO no topo do produto
  (`f = g / Π b_i^{k_i}`). Expoente negativo NÃO-inteiro (raro/Puiseux) ⇒ recusa nomeada.
- Valoração `m` = primeira derivada não-nula de `h = Π b_i^{k_i}` em `x0` (janela honesta até o
  teto local); `m > order` ou valoração não detectada na janela ⇒ AUSÊNCIA (sem palpite).
- Coeficientes por divisão de séries de potências em Q exato (recorrência
  `c_j = (g_j − Σ_{i≥1} u_i c_{j−i}) / u_0`, `u = h/shift^m`); qualquer derivada sem valor RACIONAL
  EXATO aborta a expansão inteira (mesma base de confiança da rota de Taylor: derivação pública +
  dobra exata; nunca aproxima).
- Termos retidos: expoentes `e < order` (limite exclusivo, MESMA convenção de BigO da página);
  residual publicado `O((x−x0))^order`. Casos-cobertura medidos: `1/x@0`, `sin(x)/x@0`
  (removível), `1/sin(x)@0`, `cot(x)@0`, `1/(1−x)@1`, `1/x²@0`.
- CONTROLES SONOROS que permanecem ausentes: `sin(1/x)` (essencial), `√x@0` (Puiseux),
  `log(x)@0`, denominador com valoração não detectada (funções planas tipo `e^{−1/x²}`).

## Revisão
Se um consumidor futuro (ilha complexa CPL-04, teorema dos resíduos) exigir `(ponto, ordem,
[(expoente,coef)])` tipado, a migração árvore→struct é ADITIVA (novo overload), sem quebrar este
contrato.