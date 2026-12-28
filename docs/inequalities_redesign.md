# L-INEQ — Desigualdades: avaliação de redesenho e fatia entregue

> Avaliação de redesenho (pendência L-INEQ, `docs/PENDENCIAS.md` §L, fontes
> `docs/desigualdades.md:107,280`). Estado medido contra HEAD `e2716d7f`
> (branch `v2`), preset `host-dev`. **Este documento não fecha L-INEQ**: ele
> registra os gaps, a arquitetura escolhida e a fatia contida entregue.
> `docs/PENDENCIAS.md` continua sendo o índice vivo (não editado aqui).
> O documento predecessor `docs/desigualdades.md` é snapshot histórico das
> fases 1–3; os trechos dele citados abaixo são re-verificados aqui.

## 1. Estado atual (medido)

| Face | Onde vive | O que decide |
|---|---|---|
| Tipos / pontes AST | `include/symmath/inequalities/inequality.hpp`, `src/inequalities/inequality.cpp` | `Relation` (6 relações), `InequalityConstraint`, `InequalitySystem` (AND/OR local). Uma só verdade em AST: nós `Logic::Relation` (`cond_less`/`cond_greater`/`cond_leq`/`cond_geq`, …). |
| SignAnalysis | `include/symmath/inequalities/analysis.hpp`, `src/inequalities/analysis.cpp` (`sign_of`/`classify`) | Sinal conservador de uma expressão sob hipóteses declaradas (`Sign` com `Unknown` distinto de qualquer sinal). Regras: racionais exatos, hipóteses, somas/produtos conservadores, `x² → NonNegative`, `exp → Positive`. **Não usa `prove()`** — é um classificador próprio, anterior ao motor de propriedades. |
| Verificação por instanciação | `verify_relation`/`verify_constraint` (`analysis.cpp`) | Decide **após substituição** de ligações `{from,to}`: camada exata em ℚ (com `pi_special_at` para múltiplos racionais de π), depois camada double **rotulada** (`exact=false`). Recusas nomeadas: `relation_expected`, `binding_incomplete`, `ordering_not_decidable`, `comparison_within_machine_tolerance`. Não decide `a < b` com símbolos livres. |
| Regras de transformação | `src/inequalities/transformations.cpp` | Transitividade, aditiva, multiplicativa/divisão (inversão só com sinal estabelecido), combinações; condições publicadas via `Assumptions`. |
| Resolução univariada racional | `include/symmath/inequalities/inequality_solve.hpp`, `src/inequalities/inequality_solve.cpp` (`reduce_inequality`) | **É o único motor que decide desigualdades simbólicas de verdade**: `together(lhs−rhs)`, fronteiras críticas exatas (solve + isolamento Sturm), amostragem racional exata por segmento aberto. Domínio: átomo univariado em função racional. `==`/`!=` fora por contrato nomeado. |
| Motor de propriedades | `prove()` em `src/core/assumptions.cpp` (`include/symmath/core/assumptions.hpp`) | Conservador, `TruthValue::{True,False,Unknown}` (`Unknown ≠ negativo`). Intervalos racionais: `sin`/`cos ∈ [−1,1]`, discriminante de quadrática de grau ≤ 2 num único símbolo, potências pares, produtos, `sin²+cos²=1`, hipóteses. Consumido hoje por `integrate` (`make_log_abs`, `integ_detail.cpp`) e pela simplificação de predicados — **não pelo módulo de desigualdades**. |

## 2. Gaps (por que não fecha por patch)

1. **Duas máquinas de sinal desconectadas.** `sign_of` (inequalities) e
   `prove()` (core) provam fatos de sinal por rotas diferentes e com
   expressividade diferente. `prove()` já cobre intervalos de `sin`/`cos` e
   discriminante de quadrática — exatamente os casos que `sign_of` deixa
   `Unknown` (ex.: `2+sin(x)`, `x²+1`). Nenhuma das duas consome a outra.
2. **Nenhuma decisão simbólica de `a < b`.** `verify_relation` exige
   instanciação; `reduce_inequality` exige família racional univariada.
   `sin(x) < 2`, `x²+1 > 0` (como decisão de relação, não como redução de
   conjunto) e qualquer `a < b` com transcendental são hoje recusa genérica
   ou exigem reduzir o conjunto inteiro. Não existe API que responda
   "esta desigualdade estrita vale para todo o domínio?".
3. **Âmbito de `prove()` estreito.** `interval_of` só trata quadráticas de
   grau ≤ 2 num único símbolo; polinômios de grau ≥ 3, soma de quadrados
   (SOS), produtos de intervalos de dois lados e argumentos afins de
   `sin`/`cos` (ex.: `sin(2x+1)` usa o mesmo `[-1,1]`, mas `sin(x²)` não tem
   argumento restrito) não provam nada além de `Unknown`. Case-splitting
   por pontos críticos não existe fora de `reduce_inequality` (racional).
4. **Multi-incógnita AND/OR ausente.** `InequalitySystem` é só a ponte
   tipada; não há decisão de sistema (nem conjunção, nem disjunção).
   Decidir `a < b ∨ c < d` exige partição do espaço de sinais dos dois
   lados, não duas decisões independentes.
5. **Predicado `nonnegative` não alimenta a prova.** `PredicateKind::Nonnegative`
   e a fábrica `nonnegative(x)` existem (batch PRED-SIMPL), mas `prove()`
   não consulta `has_nonnegative`/`has_negative` para `NonNegative`/`Positive`
   (só `has_positive`/`has_negative`/`has_nonzero`). Tautologias polinomiais
   (`x² ≥ 0`, `x²+y² ≥ 0`) dependem disso e de SOS — hoje só `x²` cai por
   regra de potência par.
6. **Não-estritas não têm semântica de decisão.** `<`/`>` estritos e
   `≤`/`≥` misturam-se na fronteira de zero: provar `≥ 0` exige
   `NonNegative` **e** decidir se o zero é atingido (strictness). Nenhuma
   das faces atuais expressa essa decomposição.

## 3. Arquitetura escolhida

Princípio invariante (da casa, mantido): **sem prova, ausência nomeada;
`Unknown` nunca é `False`; double nunca decide uma desigualdade simbólica.**

1. **Normalização.** Toda relação vira `diff = rhs − lhs` (para `<`; `>`
   troca os lados; `≤`/`≥` decompõem-se em estrito + caso de igualdade
   provada). A decisão é sempre sobre o sinal de `diff`, sob um conjunto
   de hipóteses explícito.
2. **Camada 1 — inferência de sinal por `prove()`.** `prove(diff, Positive)`
   ⇒ `True`; `prove(diff, Negative)` ⇒ `False`; `Unknown` ⇒ recusa
   nomeada. Isso reusa intervalos de `sin`/`cos`, discriminante de
   quadrática, potências pares e hipóteses, sem duplicar a máquina de
   intervalos de `src/core/assumptions.cpp`. `sign_of` deve, numa migração
   posterior, delegar a `prove()` onde os dois se sobrepõem (mantendo a
   API `Sign`); esta fatia não o faz, para não arriscar as regras de
   transformação que dependem dele.
3. **Camada 2 — limites de intervalo para `diff`.** Generalizar
   `interval_of` (ou um irmão em inequalities) para polinômios univariados
   de grau ≥ 3 via partição por pontos críticos: zeros de `diff` e de
   `diff'` (solve da casa + isolamento Sturm, como em
   `inequality_solve.cpp`), amostragem racional exata por célula aberta,
   e decisão da fronteira pelas estritas (`lo_strict`/`hi_strict`).
   Publica-se só se **todas** as células concordam.
4. **Camada 3 — case-splitting.** Para famílias transcendental
   (`sin`, `exp`, …) sem intervalo suficiente, dividir o domínio por
   pontos críticos (`π`-lattice para `sin`/`cos`, zeros de `diff`) e
   decidir célula a célula com a Camada 1. Se qualquer célula não
   decidir, recusa nomeada — nunca decisão por amostragem.
5. **Multi-incógnita.** AND = todas as átomos decidem `True` (recusa
   propaga o primeiro motivo). OR = nenhum contraexemplo: partição de
   sinais das diferenças; uma célula em que todos os `diff`s são
   `≤ 0` (estrito: `< 0` de todos, ou `= 0` de todos) refuta; células
   indecididas ⇒ recusa. Sem partição completa, nada.
6. **Tautologias / `nonnegative`.** Certificado SOS (soma de quadrados
   com coeficientes em ℚ) para `diff ≥ 0` em polinômios, e consumo de
   `has_nonnegative`/`has_negative` em `prove()` (gap 5). Só publicar
   `NonNegative` com certificado ou prova de intervalo; nunca por
   "parece".

## 4. Fatia contida entregue

`decide_strict_inequality(lhs, rhs, assumptions)` em
`include/symmath/inequalities/analysis.hpp` /
`src/inequalities/analysis.cpp` — Camada 1 apenas, forma `a < b`:

- constrói `diff = rhs − lhs` (sem dobra) e chama
  `prove(diff, Property::Positive, assumptions)`;
- `True` ⇒ `RelationVerdict::True_`; `False` ⇒ `False_`;
- `Unknown` ⇒ `Undecided` + `"strict_sign_not_proved"` (novo literal
  `Inequalities`/`NotSupported` em `include/symmath/core/failure_matrix.hpp`);
- lado nulo ⇒ `Undecided` + `"relation_expected"` (literal pré-existente).

Pins (`tests/inequalities_test.cpp`, `test_decide_strict_inequality_via_prove`):

| Caso | Esperado | Via |
|---|---|---|
| `1 < 2` | `True_` | diferença `1` em ℚ |
| `x² + 1 > 0` (como `0 < x²+1`) | `True_`, sem hipóteses | discriminante `< 0` em `prove()` |
| `sin(x) < 2` | `True_` | intervalo `sin ∈ [−1,1]` |
| `sin(x) < 1` | `Undecided`, `strict_sign_not_proved` | intervalo só dá diferença `[0,2]` — cota inferior 0 não estrita; **não** é `False_` |
| `x² − 1 > 0` sem hipóteses | `Undecided`, `strict_sign_not_proved` | diferença toca zero em `x = ±1` |
| `2 < 1`, `0 < x` sob `positive(x)`, lado nulo | `False_` / `True_` / `relation_expected` | controles |

## 5. Residual (não entregue, por design)

- Relações não estritas (`≤`/`≥`) e decomposição estrito + igualdade.
- Camada 2: polinômios univariados de grau ≥ 3 e case-splitting por
  pontos críticos (transcendental).
- Sistemas multi-incógnita AND/OR; tautologias/SOS; consumo de
  `nonnegative`/`negative` em `prove()`.
- Migração de `sign_of` para delegar a `prove()`; ligação a `solve()`
  (filtro de soluções) e ao REPL.

Evidência: `cmake --build --preset host-dev -j8` + `ctest -R inequalities`
(ver relatório da sessão).

## 6. Residual entregue (lote seguinte)

- **Não-estritos (§2.6):** `decide_non_strict_inequality` (estrito +
  igualdade via `prove(NonNegative/Negative)` e `simplify(diff) == 0`) e
  `decide_non_strict_inequality_by_intervals` (reusa a partição aberta da
  Camada 2 e classifica os pontos críticos por igualdade; `x^2-1 <= 0`
  decide exatamente `[-1, 1]`, polos não são classificados como igualdade).
- **Trig (§2.3/§3.4):** `decide_strict_inequality_by_pi_lattice` — rede
  `pi/2` dos argumentos afins de `sin/cos`; dentro de uma célula aberta
  cada `sin/cos` é monótono entre dois múltiplos consecutivos de `pi/2`,
  logo seu intervalo de valores é aberto e exato em `{-1,0,1}`; a soma de
  intervalos racionais decide o sinal sem double. `sin(x) < 1` decide
  `True_` em **todas** as células abertas de um período `2pi` (não
  `Undecided`), mas a decisão é só sobre células abertas: nos pontos
  críticos `sin = 1`, logo `decide_strict_inequality` global continua
  conservador. Célula cujo intervalo de soma toca zero fica
  `trig_lattice_cell_not_decided`.
- **Multi-incógnita (§2.4):** `decide_strict_inequality_system` sobre
  `InequalitySystem` AND/OR de átomos estritos, por decisão de cada átomo
  (`prove` + soma de termos não-estritos com um termo estrito, ex.:
  `x^2+y^2 > 0` sob `nonzero(x)`, e fatia de intervalos univariados quando
  o átomo é univariado). `x < y` sem hipóteses é `Undecided`; átomo
  indecidido deixa o sistema `Undecided` (variável que não se elimina).

Residual restante: `nonnegative`/`negative` não alimentam `prove()` (gap 5
inalterado), `sign_of` não delega a `prove()`, argumentos não-afins de
`sin/cos`, termos `x·sin(x)` e potências de `sin/cos` na rede `pi/2`, e
sistemas cujos átomos precisam de partição conjunta (não só por átomo).
