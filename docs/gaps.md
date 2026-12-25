# Gaps e recusas — inventário e classificação

Documento autossuficiente para revisão por quem **não tem acesso ao código**:
cada entrada traz o que a função deveria fazer matematicamente, o comando
reprodutor, o que o motor faz hoje e o que falta. Os gaps foram medidos por
probes contra o motor rebuildado, não presumidos por leitura de código.

Recusa **não** é sinônimo de ausência honesta. A classificação vem primeiro:

- **A — Erro de design**: o caso é computável e a recusa contradiz uma regra
  documentada, ou se comporta de forma inconsistente entre rotas. O fix é
  código — recusar aqui é o defeito.
- **B — Ausência honesta**: indecidível em geral ou exige maquinaria nova
  (nova rota, novo método, nova função no catálogo). A recusa nomeada é o
  comportamento correto por ora.
- **C — Dado defasado**: golden/pin obsoleto após melhoria legítima do motor.
  Não é bug nem gap — exige o fluxo de corpus, não edição de código.
- **D — Adiamento por decisão**: regra da casa (additive-only, snapshot
  vendorizado, toolchain). Não é gap; está registrado onde a decisão vive.

## Natureza do problema (coluna obrigatória de toda entrada)

Separar defeito de limitação e de contrato evita gastar esforço em
maquinaria nova quando o problema é uma conexão ausente entre componentes:

| Valor | Significado |
|---|---|
| `BUG` | O motor sabe fazer, mas não faz corretamente (A2–A5). |
| `CAPABILITY_GAP` | O motor ainda não sabe fazer (B1–B4, partes de B5). |
| `CONTRACT_DEFECT` | O motor não comunica corretamente o que sabe/não sabe (diagnóstico de B1, precisão de EDO em B5, domínio de `numv` em A4). |
| `STALE_CORPUS` | Golden/pin defasado (C). |
| `ARCHITECTURAL_DECISION` | Decisão registrada, não gap (D). |

## Fila de correção (bugs) — status: **fechada, exceto B3 (parcial)**

Classificação consolidada da revisão: A1–A6, B1 (canal de recusa), B2 e B4
estão corrigidos (medido por probes contra o motor rebuildado; os detalhes
das seções abaixo registram o antes/depois). Só B3 permanece aberto, na fatia
p=0 fechada e o restante na fila.

| Prioridade | Item | Natureza | Escopo da correção (pré-analisado) |
|---|---|---|---|
| 1 | A2 — `sqrt(4)` em `simplify`/`eq` | `BUG` | **Corrigido** (`fold_rational_powers` + pré-passo de `equivalent`). | A dobra de `Rational^(1/m)` já existe em `calc_detail::fold_exact` (`src/algebra/arith_fold.cpp`), mas nenhuma transformação de `simplify` a invoca e o normalizador de `equivalent` trata expoente fracionário como átomo opaco. Corrigir ligando a dobra às duas faces, sem nova matemática. |
| 2 | A3 — `intg(1/(1+a·x²))` com `a` transcendental | `BUG` (parcial) + `CAPABILITY_GAP` | **Corrigido** (`row_atan_transcendental_coeff`: atan/log de uma só família de radical, sinal por `numv_eval`). | A rota quadrática racional não admite coeficientes não-racionais. Ampliar com primitiva em `arctan` (`a>0`) e forma logarítmica (`a<0`), decidindo o sinal por avaliação numérica rigorosa com cota de erro (precedente: `inequality_solve.cpp`) — nunca por palpite de `double`. |
| 3 | A4/A5 — `numv` e `eq` com complexos | `BUG` (parcial) + `CONTRACT_DEFECT` | **Corrigido** (potência principal + `exp` complexo no `numv`, porta CMD não declarava ausência antes de tentar `numv_eval`; ramo principal no `equivalent`). | Definir o contrato de domínio de `numv` (complexo incluído) e ligar avaliação numérica e equivalência: potência fracionária de base negativa (ramo principal) e `exp` de argumento complexo. |
| 4 | B1 — recusa de otimização restrita sem motivo | `CONTRACT_DEFECT` | **Corrigido** (`OptimizationResult::reason = "unsupported_constraints"`). | Publicar `unsupported_constraints` em vez de `not_converged`; a capacidade restrita em si segue `CAPABILITY_GAP`. |
| 5 | B2 — `1/(1+x²)²` | `CAPABILITY_GAP` (implementação) | **Corrigido** (expansão do denominador em `row_rational` → via INT-03). | Primitiva elementar conhecida; falta rota (recorrência de redução de potências). |
| 6 | B4 — limites (dominância/log-exp) | `CAPABILITY_GAP` | **Corrigido** (`exp(x)/x² → +∞` via recíprocas dominadas; `(1+x)^(1/x) → e` via log-exp). | Regras assintóticas novas. |
| 7 | B3 — equações transcendentais | `CAPABILITY_GAP` | **Parcial** (cúbica p=0 fechada; demais casos seguem na fila). | Maior complexidade; provavelmente nova maquinaria. |

---

## A — Erros de design (recusa indevida)

### A1. `numv` recusava valores exatos puros — **corrigido**

`numv` é a face de avaliação numérica ("valor numérico" de uma expressão).
O avaliador recursivo da biblioteca já computava racionais exatos
(`999`, `1/2`, `1/3`) com cota de erro zero. Mas as duas portas do REPL
filtraram o resultado e só publicavam quando a origem era
*aproximação de máquina* — ou seja, o puro-exato caía numa recusa genérica
("operacao nao suportada pelo motor").

```
numv(999)   → recusado          numv(1/2) → recusado
numv(1/3)   → recusado (corpus 33)
```

**Corrigido**: as portas publicam a trilha `double` de tudo avaliável
(inclusive racionais puros), rotulada como aproximação de máquina com cota
de erro declarada (a conversão é rotulada, sem promoção silenciosa). Agora:

```
numv(999) → ~999.000000      numv(1/2) → ~0.500000      numv(pi) → ~3.141593
```

Goldens 33 e 121 re-pinados; `INDEX.md` atualizado.

### A2. `sqrt(4)` não dobrava para `2` em `simplify`/`eq` — **corrigido**

A raiz quadrada de um literal racional cujo resultado é racional não era
reduzida: `simplify(sqrt(4))` devolvia `4^(1/2)` e `eq(sqrt(4), 2)` ficava
indeciso. Inconsistente: a integração de `sqrt(4)*x` **já** dobrava
internamente e devolvia `x² + C` — a mesma dobra existia, só não estava
ligada nas faces `simplify`/`eq`.

**Corrigido**: dobra de `Rational^(1/m)` quando o radicando é potência
perfeita de ordem `m` (mesma maquinaria que a integração já usa). Medido:

```
simplify(sqrt(4)) → 2          eq(sqrt(4), 2) → <decidido> verdadeiro
```

### A3. `intg(1/(1 + a·x²), x)` só fechava para `a` racional — **corrigido**

A primitiva de `1/(1+x²)` é `arctan(x)`. Por substituição `t = √a·x`, para
qualquer `a > 0` vale

```
∫ dx/(1 + a·x²) = (1/√a) · arctan(√a·x) + C
```

e o motor só fazia isso para `a` **racional** (`intg(1/(1+2·x²))` fechava).
Para `a` transcendental (`e`, `π`, `cos(2)` em módulo) a rota exigia
coeficiente racional e recusava com `no_verified_primitive`. Para `a < 0`
(por exemplo `cos(2) ≈ −0,416`) a primitiva correta é em `artanh` (ou na
forma logarítmica `log((1+√(−a)·x)/(1−√(−a)·x))`); o catálogo de funções
não tem `artanh`, mas a forma logarítmica usa apenas `log`, já presente.

**Corrigido** (`row_atan_transcendental_coeff`: atan/log de uma só família
de radical, sinal por `numv_eval`). Medido:

```
intg(1/(1+2*x^2), x)      → fecha (arctan)
intg(1/(1+e*x^2), x)      → fecha (arctan): e^(-1/2) * arctan(e^(1/2) * x) + C
intg(1/(1+cos(2)*x^2), x) → fecha (forma logarítmica em (-cos(2))^(-1/2))
```

### A4. `numv` não avaliava `sqrt(-1)` nem `exp` de argumento complexo — **corrigido**

`numv(sqrt(-1))` devolvia ausência e `numv(exp(I*pi/2))` recusava. Ambos
são computáveis: `√(−1) = I` (principal) e `exp(I·π/2) = I`. A potência
fracionária de base negativa com denominador ímpar (única forma real de
raiz de negativo) e a exponencial de argumento puramente imaginário não
tinham ramo no avaliador numérico.

**Corrigido** (potência principal + `exp` complexo no `numv`; porta CMD
declarava ausência antes de tentar `numv_eval`). Medido: ambos devolvem
`~0.000000+~1.000000I` com cota de erro declarada.

### A5. `eq` não decidia identidades com `I` via raiz/exponencial — **corrigido**

`eq(sqrt(-1), I)` e `eq(exp(I*pi/2), I)` ficavam indecisos. Era consequência
de A2/A4: o oráculo de equivalência não provava essas identidades porque
as dobras que as sustentam não existiam.

**Corrigido** (ramo principal no `equivalent`). Medido: ambos devolvem
`<decidido> verdadeiro`.

### A6. `solve(exp(x) == x+1)` publicava `x=0` duplicado — **corrigido**

No ponto de ramificação da função de Lambert (`w_arg = −1/e`), os dois
ramos reais `W₀` e `W₋₁` coincidem: ambos valem `−1`, logo as duas formas
dobram para a mesma raiz `x = 0` (raiz tangente única de `exp(x) = x+1`).
A lib publicava os dois ramos como se fossem raízes distintas.

**Corrigido**: `lambert_route` deduplica quando as duas formas dobram para
a mesma raiz. Agora `solve(exp(x)==x+1, x)` devolve um único `x=0`
(também na orientação trocada `x+1 == exp(x)`).

---

## B — Ausências honestas (maquinaria nova ou indecidível)

### B1. Otimização com restrições: o que falta, em linguagem matemática

**O que a função faz.** `n_minimize`/`find_minimum` (e os análogos
`n_maximize`/`find_maximum`) calculam um **mínimo numérico local** de uma
função objetivo `f(x₁, …, xₙ)` por *compass search* (busca por padrão):
a cada passo tenta deslocamentos `±h` em cada coordenada separadamente,
aceita o primeiro que melhora o valor, e reduz `h` até uma resolução
mínima. O resultado é sempre rotulado como **estimativa** — amostragem
numérica não prova otimalidade (nem local com rigor), e o resultado
carrega um aviso explícito de "convergência não verificada".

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
chamada devolve **nenhum resultado** — mas a recusa agora carrega o
motivo nomeado `OptimizationResult::reason = "unsupported_constraints"`
(corrigido; distinto de `NotConverged`). O método de busca ainda não tem
mecanismo algum de viabilidade: ele só avalia a função objetivo nos
pontos candidatos. Recusar é mais honesto do que ignorar as restrições
em silêncio e publicar um "mínimo" que pode estar fora do conjunto
viável. Resta a capacidade (passos 1–3 abaixo), não o diagnóstico.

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

**Classificação**: ausência honesta de capacidade (o método não
suporta restrições); o defeito de design secundário no canal de recusa
(nome da recusa) está corrigido. Passos recomendados: filtro de
viabilidade para desigualdades; igualdades por último.

### B2. Integrais sem primitiva elementar conhecida

- `∫ sin(exp(x)) dx` — não elementar (classe de Liouville).
- `∫ erf(x²) dx` — `erf` só tem primitiva afim implementada.
- `∫ dx/(1+x²)²` — **corrigido** (expansão do denominador em `row_rational`
  → via INT-03): devolve `1/2 * x * (1 + x^2)^(-1) + 1/2 * arctan(x) + C`.

### B3. Resolução de equações transcendentais

- `solve(exp(x³) == exp(1))`: `x³ = 1 + 2πik` — **fechado na fatia p=0**
  (cúbica deprimida com `p==0` ⇒ `ω^j·(1+2πik)^(1/3)`, `k∈ℤ`, Complete sob
  Complex). Cúbicas com `p≠0` seguem recusadas: Cardano com ramos principais
  pode trocar de folha e publicar raiz errada — ausência honesta até existir
  escolha de ramos provada.
- `solve(exp(sin(x)) == exp(sin(1)))`: reduziria a `sin(x) = 1 + 2πik`,
  com o lado direito transcendental — injetividade de `exp` sobre `sin`.
- `solve(sin(x²) == 0)`: as raízes são `x = ±√(kπ)` com ramificação por
  sinal — fronteira SLD-07 (famílias trigonométricas não-lineares).
- `solve(log(A) == afim)` sob domínio **Real**: publicar o segundo ramo
  `W₋₁` exigiria decidir se o argumento está em `[−1/e, 0)` — indecidível
  em geral para argumentos com funções de `e`/`π`.
- `solve(log(A) == c)` com `c` simbólico: a faixa de `Im(c)` é
  indecidível; o gate atual (DEC-28) recusa o que não é literal real.

### B4. Limites — **corrigido**

- `lim(exp(x)/x², x → ∞) = ∞` — dominância exponencial sobre polinômio
  (corrigido via recíprocas dominadas): devolve `<exists> +infinity`.
- `lim((1+x)^(1/x), x → 0) = e` — via `(1/x)·log(1+x) → 1` (corrigido
  via log-exp): devolve `<exists> e`.

### B5. Capacidades numéricas adiadas

- **`goals.accuracy_digits` de EDO numérica** (`n_ode_solve`): a opção
  de dígitos solicitados não é honrada — os dígitos dos nós vêm só da
  configuração de trabalho. Respeitá-la exige decisão coordenada sobre
  o contrato de precisão; até lá, é ausência declarada, não erro.
- **Euler–Maclaurin explícito** para somas infinitas: método declarado
  mas não implementado (exige derivadas e corretorios de Bernoulli com
  cota própria de erro).
- **Composição de transcendentes** `[ADIADO R6]`: avaliar `sin(π)`,
  `exp(π)` etc. como folhas digitadas exige reabrir uma porta de
  avaliação já pinada por teste.
- **Pares complexos na grade real** (`find_roots` numérico): a grade
  real é cega para pares complexos conjugados sem motivo declarado
  quando o isolamento falha.

---

## C — Dados defasados (não é bug)

11 testes de `ui/build-adapter` falham por goldens anteriores às
melhorias do motor (`intg(erf)`, contagem de funções do banner, `numv`
residuo/binding, `nonzero` como desigualdade, etc.): `test_session`,
`test_regressions_c45`, `repl_corpus_117`, `repl_corpus_120`,
`repl_corpus_123`, `repl_corpus_359`, `repl_corpus_393`,
`repl_corpus_400`, `repl_corpus_439`, `repl_corpus_441`,
`repl_corpus_444`. Lista e estado medido em `ui/README.md`
("Estado medido"). Atualizar expectativas via fluxo de corpus
(`corpus_runner --record`), nunca editar código para forçar verde.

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
- Decisões de API pendentes: `docs/decisoes_pendentes_api.md` (D-01…D-13).
- Recusas que eram bugs (fechadas): `LAMBERT_W_FINDINGS.md` §3.
- Gaps pinados em teste: `tools/expr_mutation_test.py`
  (`check_known_gaps`, `number_mutation`).
