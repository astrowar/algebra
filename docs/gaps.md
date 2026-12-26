# Gaps e recusas — inventário e classificação

> Registro unificado de pendências: `docs/PENDENCIAS.md` (C-G01…G06). Este doc guarda o detalhe; o estado vive lá.

Estado verificado em HEAD `32b52bad` (2026-12-25). Documento autossuficiente para revisão por quem **não tem acesso ao código**:
cada entrada traz o que a função deveria fazer matematicamente, o comando
reprodutor, o que o motor faz hoje e o que falta. Os gaps foram medidos por
probes contra o motor rebuildado, não presumidos por leitura de código.

Somente itens abertos são listados aqui. Itens já corrigidos foram removidos
(A1–A6, B2 `1/(1+x²)²`, B4, `accuracy_digits` de EDO) — o histórico vive nos
commits e em `LAMBERT_W_FINDINGS.md` §3.

Recusa **não** é sinônimo de ausência honesta. A classificação vem primeiro:

- **B — Ausência honesta**: indecidível em geral ou exige maquinaria nova
  (nova rota, novo método, nova função no catálogo). A recusa nomeada é o
  comportamento correto por ora.
- **C — Dado defasado**: golden/pin obsoleto após melhoria legítima do motor.
  Não é bug nem gap — exige o fluxo de corpus, não edição de código.
- **D — Adiamento por decisão**: regra da casa (additive-only, snapshot
  vendorizado, toolchain). Não é gap; está registrado onde a decisão vive.

## Natureza do problema

| Valor | Significado |
|---|---|
| `CAPABILITY_GAP` | O motor ainda não sabe fazer (B1–B3, partes de B5). |
| `STALE_CORPUS` | Golden/pin defasado (C). |
| `ARCHITECTURAL_DECISION` | Decisão registrada, não gap (D). |

---

## B — Ausências honestas (maquinaria nova ou indecidível)

### B1. Otimização com restrições: capacidade ausente

`n_minimize`/`find_minimum` (e os análogos `n_maximize`/`find_maximum`)
calculam um **mínimo numérico local** de uma função objetivo `f(x₁, …, xₙ)`
por *compass search* (busca por padrão): a cada passo tenta deslocamentos
`±h` em cada coordenada separadamente, aceita o primeiro que melhora o
valor, e reduz `h` até uma resolução mínima. O resultado é sempre rotulado
como **estimativa** — amostragem numérica não prova otimalidade (nem local
com rigor), e o resultado carrega um aviso explícito de "convergência não
verificada".

**O que "restrições" significam aqui.** A API aceita uma lista de
restrições expressas como relações algébricas nas variáveis — por
exemplo, minimizar `f(x, y)` sujeito a:

- desigualdades: `x ≥ 2`, `x² + y² ≤ 1`, `x < y`;
- igualdades: `x − y = 0`, `x + y = 1`.

O conjunto viável é o conjunto de pontos que satisfazem **todas** as
restrições simultaneamente. O ótimo *restrito* pode ser diferente do
ótimo irrestrito: minimizar `x²` sem restrições dá `x = 0`; com a
restrição `x ≥ 2`, o mínimo viável é `x = 2` (o ótimo fica na fronteira).

**O que o motor faz hoje.** Se a lista de restrições é **não vazia**, a
chamada devolve **nenhum resultado**, com motivo nomeado
`OptimizationResult::reason = "unsupported_constraints"` (distinto de
`NotConverged`). O método de busca ainda não tem mecanismo algum de
viabilidade: ele só avalia a função objetivo nos pontos candidatos.
Recusar é mais honesto do que ignorar as restrições em silêncio e publicar
um "mínimo" que pode estar fora do conjunto viável.

**O que uma implementação correta exigiria.**

1. **Desigualdades**: testar a viabilidade de cada ponto candidato
   (avaliar cada relação no ponto amostrado e rejeitar candidatos
   inviáveis); garantir que o ponto inicial seja viável (ou projetá-lo
   para dentro do conjunto viável); aceitar apenas passos que
   permanecem viáveis.
2. **Igualdades**: uma busca por coordenadas não pode se manter sobre
   um hiperplano `x − y = 0` deslocando uma coordenada por vez — é
   preciso parametrizar a variedade (substituição) ou um método de
   projeção/KKT. Isso é uma camada de maquinaria nova, não um filtro.
3. **Critério de otimalidade**: com restrições ativas na fronteira, a
   condição de primeira ordem é a de Karush–Kuhn–Tucker (gradiente da
   objetivo é combinação das restrições ativas, com multiplicadores
   não-negativos para desigualdades) — não basta "nenhum deslocamento
   coordenado melhora".
4. **Ausências nomeadas**: conjunto viável vazio, ponto inicial
   inviável e restrições não suportadas precisam de motivos próprios,
   distintos de "não convergido".

**Classificação**: ausência honesta de capacidade (o método não suporta
restrições). Passos recomendados: filtro de viabilidade para
desigualdades; igualdades por último.

### B2. Integrais sem primitiva elementar conhecida

- `∫ sin(exp(x)) dx` — não elementar (classe de Liouville).
- `∫ erf(x²) dx` — `erf` só tem primitiva afim implementada.

### B3. Resolução de equações transcendentais

- ~~`solve(exp(x³) == exp(1))`: Cardano com ramos principais pode trocar
  de folha~~ — **FECHADO** (medido 2026-12-25): publica família
  paramétrica completa por ramos, 3 soluções `x = ω^j·(1+2πik)^{1/3}`
  (Complete, pin em `tests/gaps_refusals_test.cpp`).
- `solve(exp(sin(x)) == exp(sin(1)))`: reduziria a `sin(x) = 1 + 2πik`,
  com o lado direito transcendental — injetividade de `exp` sobre `sin`.
- `solve(sin(x²) == 0)`: as raízes são `x = ±√(kπ)` com ramificação por
  sinal — fronteira SLD-07 (famílias trigonométricas não-lineares).
- `solve(log(A) == afim)` sob domínio **Real**: publicar o segundo ramo
  `W₋₁` exigiria decidir se o argumento está em `[−1/e, 0)` — indecidível
  em geral para argumentos com funções de `e`/`π`.
- `solve(log(A) == c)` com `c` simbólico: a faixa de `Im(c)` é
  indecidível; o gate atual (DEC-28) recusa o que não é literal real.

### B5. Capacidades numéricas adiadas

- **Euler–Maclaurin explícito** para somas infinitas (`n_sum`): método
  declarado mas não implementado (`src/numeric/sum.cpp:314`: recusa
  nomeada). A Euler–Maclaurin **já existe** para `zeta`/`zeta_deriv`
  (`src/numeric/num_detail.cpp`) — não confundir: falta a versão de
  somas com derivadas/corretivos de Bernoulli e cota própria de erro.
- **Composição de transcendentes** `[ADIADO R6]`: avaliar `sin(π)`,
  `exp(π)` etc. como folhas digitadas exige reabrir uma porta de
  avaliação já pinada por teste.
- **Pares complexos na grade real** (`find_roots` numérico): a grade
  real é cega para pares complexos conjugados sem motivo declarado
  quando o isolamento falha.

---

## C — Dados defasados (não é bug)

**RESOLVIDO (2026-12-25):** as 11 falhas eram defasagem de golden, não
regressão. Os 9 goldens de corpus foram regenerados via fluxo oficial
(`corpus_runner --record`) após auditoria da primeira divergência de
cada um (melhorias legítimas: `intg(erf)` fechado, `2147483648` exato,
`ln` afim resolvido, guarda de nome reservado `W`, cotas de `numv`
refinadas); os 2 pins embutidos (`test_session`: banner 86→123 funcs;
`test_regressions_c45`: `ln(2x+1)==0` agora `<complete> x=0`) foram
atualizados com justificativa. Adapter: 396/396.

---

## D — Adiamentos por decisão (não são gaps)

- **Faces públicas com ponteiro de saída** (`relation_from_expression`,
  `differentiate_with_reason`, `failure_matrix_lookup`, …): regra
  additive-only — migração por overload novo. Ver
  `docs/design_review.md` A1.
- **`esp32/repl_cardputer_slim/src/lib`**: snapshot vendorizado
  congelado e divergente de `src/` (falta Si/Ei/Beta/Lambert W). Ver
  `esp32/README.md`.
- **Build host com Clang 14**: pega headers do libstdc++ 13, que usam
  C++23 que ele não suporta — usar `-nostdinc++` com headers do
  libstdc++ 11 (precedente `build-embed-clang`) ou o GCC 13 padrão.
  Ver `CMakeLists.txt` (bloco de compilador).
- **Acumuladores de recursão** (`canon_polynomial(..., CanonAtoms*)`,
  `alpha_rename(..., SubstituteCtx*)`, `append_residual_entries`) e
  canais de relatório (`find_rational_root(..., truncated, abort)`):
  o ponteiro é estado compartilhado entre chamadas recursivas, não
  valor de retorno — por design.

---

## Referências (não duplicadas aqui)

- Paridade Wolfram: `docs/reference/gap_series_limites_wolfram.md`,
  `gap_numeros_wolfram.md`, `gap_ode_ndsolve.md`,
  `fronteira_cobertura_integracao.md`.
- Decisões de API pendentes: `docs/decisoes_pendentes_api.md` (D-01…D-14).
- Gaps pinados em teste: `tools/expr_mutation_test.py`
  (`check_known_gaps`, `number_mutation`).
