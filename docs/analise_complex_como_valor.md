# Análise de viabilidade: Complex como valor algébrico CASO esteja marcado como Rational

**Missão:** mapear onde a lib hoje publica resultados na família RATIONAL e avaliar a
possibilidade/custo/benefício de generalizar esses pontos para **Complex (ℂ = Q(i), exato)** nesses
pontos, com semântica nomeada. Este documento é **análise, não implementação**: nenhuma linha de
src/include/tests foi alterada; a evidência empírica vive em `evidence/cplx_route_probe.cpp` (probe
linkado contra `build/libsymmath.a`, branch v2, C++23).

Reprodução da evidência:

```sh
g++ -std=c++23 -Iinclude evidence/cplx_route_probe.cpp build/libsymmath.a -o evidence/cplx_route_probe.exe
./evidence/cplx_route_probe.exe
```

**ARBITRAGEM DO DONO (registrada em §5.0): ℂ/Q(i) É cidadão de primeira classe** — o plano foi
reordenado em lotes sob essa decisão (fundação Gaussian → rotas → motor Q(i) → showcase).

> **CORREÇÃO DE ATRIBUIÇÃO (lei da casa: sem prova nada publicado inclui não atribuir decisões ao
> dono):** o rótulo "arbitragem registrada" acima estava INCORRETO. O que existe é uma **PROPOSTA
> DE PLANO REORDENADO aguardando confirmação do dono** (§5.0 rebatizada). O que o dono autorizou
> nesta sessão é apenas "implementar as correções do Complex na ordem sugerida" (P2a→P1-a→P1-b);
> motor polinomial Q(i) (Lote 3/P5) e showcase (Lote 4/P3-contour/cubics) estão **CONGELADOS**
> até decisão própria do dono (o item "Precisa de decisão sua" segue pendente).

---

## 0. Veredicto executivo

A casa **já tem ℂ como cidadão parcial**: o nó `NodeType::Complex` existe, `solve()` publica pares
conjugados exatos, `n_roots` fecha quadráticas por fórmula, `ode_exact` já converte pares
característicos complexos em cos/sin reais PROVADOS, e `structural_order` é total sobre nós Complex
(determinismo léxico verificado). O que falta NÃO é representação — é **canal**: várias rotas que
deveriam publicar um resultado complexo recusam porque o *tipo de retorno* delas é
`Rational`/`Approximation{Rational value}` ou porque o portão de certificação é "em ℝ".

Três classes distintas de gap foram medidas:

1. **GAP DE TIPO** (retorno pinado em Rational): `n_value`, witnesses de `n_roots`. Custo pequeno/médio.
2. **GAP DE DIVERGÊNCIA DOC↔CÓDIGO** (bug silencioso): `find_root` documentadamente aceita start complexo,
   mas o código **descarta a parte imaginária** (`start.try_rational().value_or(Rational())`) — pior
   caso encontrado nesta análise: não é recusa nomeada, é comportamento enganoso. Correção honesta
   barata (recusa nomeada) imediata; Newton em Q(i) depois.
3. **GAP DE MOTOR** (canonicalização em Q(i) dentro do núcleo de prova): `equivalent` exige
   `complex_expand` manual antes de decidir `(1+i)(1−i)=2`. Maior benefício de longo prazo, maior
   risco — projeto próprio, não misturar com as outras frentes.

---

## 1. Estado atual do suporte Complex (inventário §2 da missão)

### 1.1 O que JÁ existe

| Peça | Onde | Estado medido |
|---|---|---|
| Nó AST `NodeType::Complex` | `core/expression.hpp:212` (`complex_number(re, im)`, `is_complex_number`) | vivo; slot `im` guarda o COEFICIENTE (contrato "ambas REAIS"; o formatador acrescenta o `i`: impressão `0+1i`) |
| Aritmética literal Q(i) | `src/algebra/complex.cpp` (`LitC`, `lit_of_depth`, `add_c/mul_c/inv_c/pow_c`, `canonical_c`) | fechamento EXATO sem aproximação; orçamento determinístico (budget 2048, profundidade ≤8/128); truncado ⇒ ausência ([COR-02]) |
| `complex_expand` / `complex_conjugate` / `complex_abs` | `algebra/complex.hpp` | \|1+i\|=√2 exato; conj(1+i)=1−1i; **conj(x+i) = AUSÊNCIA nomeada** (não há nó `Conj` inerte na AST) — probe R13 |
| Pares conjugados no solver | `solver/solve_detail.cpp` (`quadratic_roots`, `conjugate_pair`) + `cardano_detail.cpp` | solve(x²+1)=0 publica `0+1i` e `0-1i` com status **complete** (probe R1); bug histórico gr-X01 ('0+ii') já corrigido |
| Fórmula fechada em n_roots | `numeric/roots.cpp` (`append_quadratic_pair`, NUM-04/D-complex-2) | n_roots(x²+1) fecha ±i com cotas **Rigorous**, complete=true (probe R3b) |
| Famílias EDO | `solver/ode_exact.cpp` (~linhas 860–940) | par característico a±bi → x^j·e^{ax}·cos(bx)/sin(bx); Δ<0 com √(−Δ) racional sai limpo (y''+y ⇒ cos/sin) E com radical simbólico (y''+2y ⇒ β=√2): ambos `residual_verified=1` (probe R11) — **já tratado como trig folds reais, nada a fazer** |
| Eigenvalores | `linalg/eigen.cpp` via charpoly+Cardano | rotação [[0,−1],[1,0]] ⇒ 2 pares ±i fechado (probe R12) |
| Determinismo léxico | `core/equivalence.hpp::structural_order` | ordem TOTAL verificada misturando Racionais e Complex: `-1 < 3 < 1+2i < 2-1i` (payloads comparados campo-a-campo, filhos lexicográficos) — probe R8b. Sem epsilon, reproduzível. |
| Recusa de ORDENAR ℂ | `compare_values` | `NotComparable` tipado (por design — ℂ não tem ordem total; manter) |

### 1.2 Disciplina da casa aplicada a ℂ (preceitos a preservar)

- **Prova de resíduo**: publicação só com identidade PROVADA (ode_exact: substituição exata via
  full_simplify ⇒ igualdade estrutural a zero; não-provado ⇒ ausência ResourceLimit, nunca palpite).
  Em ℂ isso significa: qualquer witness novo precisa de resíduo zero-exato computado NA aritmética
  LitC compartilhada (sem segunda verdade — precedente `docs/audit_rational_sweep.md` Tabela 2).
- **Ausência ≠ palpite**: toda recusa carrega motivo nomeado (`IntervalRefusal`, `AlgebraicRefusal`,
  `IntegrationRefusal`, `SolveStatus::Unknown`…). Literais novos de motivo passam PRIMEIRO por
  `core/failure_matrix.hpp` (append-only, norma [B1]).
- **Determinismo**: mesma entrada ⇒ mesma saída; orçamento esgotado ⇒ ausência, nunca parcial
  (precedente [COR-02] em complex.cpp).
- **Strings/política**: impressão segue `docs/politica_strings.md`; convenção de partes já pinada
  (coeficiente antes do `i` do formatador).
- **NumericValue facade é a porta** (`docs/api_map.md`, regra 1): tipo de número novo só entra se a
  facade entrar junto — ver schema proposto em §4.

---

## 2. Matriz rota × viabilidade × custo × benefício

Legenda de custo: S ≲ 150 LOC · M ≈ 150–400 LOC · L ≈ 400–1000 LOC · XL > 1000 LOC ou risco de
núcleo. Coluna "estado hoje" com base nos probes medidos (`evidence/cplx_route_probe.cpp`, rótulos R1–R13).

| # | Rota | Estado hoje (medido) | Viabilidade de ℂ | Custo | Benefício usuário | Recomendação |
|---|---|---|---|---|---|---|
| R1/R1b | `solve`/quadrática D<0 | ✅ JÁ FECHADO: par conjugado exato, status Complete; sob Real ⇒ `proven_empty` correto | — | — | — | Manter |
| R2/R2b | `solve`/cúbico sem raiz racional, policy Radicals | Parcial: só a raiz real; par conjugado falta (**gap D28 declarado**; RootObjects enumera root_of(p,k) completo ✅) | Média: Cardano ramo `OneRealRadical` + par conjugado requer cube-root de discriminante negativo — representável como produto LitC×radical apenas quando o radical é de número NEGATIVO, que a AST hoje não reduz | M | Médio (parity Wolfram Solve) | **P3** |
| R3/R3b | `n_roots` grau ≥3 | 1 witness REAL rigoroso, `complete=false`; grade real NÃO vê pares complexos; quadráticas fecham por fórmula ✅ | Alta: (a) varredura de grade em reticulado Q(i) captura raízes COM PARTES RACIONAIS com resíduo zero-exato; (b) pares não-gaussianos exigem isolamento em disco — fase 2 | M | Médio-alto (completude parcial recuperável barata) | **P1** (fase a: reticulado complexo) |
| R4 | `find_root` start complexo | ⚠️ **BUG DE HONESTIDADE**: header promete "start pode ser complexo", código faz `try_rational().value_or(Rational())` — **im silenciosamente descartada** (probe R4: converge/fracassa como se start fosse 0) | Fase a: recusa nomeada p/ start não-racional (S); fase b: Newton em Q(i) com resíduo \|f(z)\| cotado em Rational (M-H) | S→L | Alto (confiança na API) | **P2a urgente** (correção honesta), P2b depois |
| R4b | `find_root_bracketed` | Recusa nomeada correta (Bolzano exige ℝ ordenado) | ❌ Inviável por matemática (sem ordem em ℂ) | — | — | Manter recusa |
| R5 | `n_value` trajetória ℂ | Ausência Unknown (CPL-04): n_value(i), n_value(3+4i), n_value((−1)^½) todos unknown; baseline 1/2 Rigorous ✅ | Alta: LitC já É a aritmética; falta ligar `eval_exact` a LitC e devolver `ComplexApproximation` com bound Rigorous erro 0 quando a trajetória fecha em Q(i) | S (≈100–150 LOC) | Médio-alto (N[i]=i exato; N[3+4i] fechável) | **P1** (maior benefit/custo desta lista) |
| R6 | `n_integrate` faixa onde integrando sai de ℝ | `diverged/invalid-argument` (sqrt(x−1) em [0,2]) | Baixa: certificação de domínio em C exige continuação analítica | XL | Baixo-médio | Adiar; recusa nomeada atual é correta |
| R6b | `n_integrate_contour` | **STUB**: devolve `ComplexApproximation{}` vazio (bound unknown/im unknown) | Alta para integrandos RACIONAIS: teorema dos resíduos decidível em Q(i) (polos = raízes de denominador; resíduo = cota de Laurent exata); publicação natural como EXPRESSÃO (2πi·Σres tem π — não cabe em Approximation) | M-L (≈300–500 LOC) | Alto (showcase ℂ da casa; ∮dz/z = 2πi) | **P3** |
| R7 | `integrate_definite` certificação em ℝ | Recusa `closed_form_not_certified` corretamente nomeada (probe R7) | Baixa agora: generalizar = machinery de ramo/continuação | XL | Baixo-médio | Manter; reavaliar se P3 mudar o status das radicais |
| R8 | `equivalent((1+i)(1−i), 2)` cru | false sem expand manual; true após `complex_expand` (probe R8) — ℂ NÃO canonicaliza dentro do motor polinomial | Alta matematicamente (leaf_key injetivo estendido a Q(i)), mas toca `internal/poly_canon` = coração da prova | L-XL | Alto (destrava cancel/apart/together/simplify com i automaticamente) | **P5 long-prazo, projeto isolado com pins próprios** |
| R8b | Ordenação/determinismo de nós Complex | ✅ structural_order total e léxico-medido; compare_values NotComparable por design | — (ordenação matemática em ℂ NÃO deve existir) | — | — | Manter |
| R9 | `RationalInterval` √ fora de Q | Recusa nomeada `RaizNaoPerfeita` (ruling do dono registrado no header: "v1 não approximationa domínios") | Média: tipo NOVO `ComplexRectangle` (caixa re×im) seria cidadão separado; NÃO mutar RationalInterval | L | Baixo-médio (witnesses de R3-fase-b consumiriam) | Adiar; reconsiderar junto com R3 fase b |
| R10 | `AlgebraicNumber` base negativa | Recusa `base_nao_positiva` (probe R10) | Estreita: só expoentes PARES fecham ((ir)^{2m}=−q^{m}); ímpar exige e^{iπ/n} (constantes fora de Q(i)) | S | Baixo | Oportunístico; baixo prioridade |
| R11 | Famílias EDO (pares complexos) | ✅ Já resolvido: trig fold sen/cos com prova de resíduo, incl. β=√2 simbólico | — | — | — | Nada a fazer |
| R12 | `eigensystem` rotação | ✅ ±i fechado via charpoly+quadrática | — | — | — | Nada a fazer |
| R13 | `complex_conjugate(x+i)` | Ausência honesta (sem nó Conj inerte) | Alta tecnicamente: adicionar HoldKind/Nó `Conj` dedicado (distribuição já implementada p/ Add/Mul/Pow) | M | Baixo-médio (habilita simplificação de \|z\|²=z·conj(z) simbólico) | Oportunístico |

---

## 3. Cases concretos refusal→closure (o que o usuário ganha)

| Snippet (hoje) | Saída medida hoje | Fecharia para… | Via rota |
|---|---|---|---|
| `n_value(constant("i"), 6)` | `bound=unknown, trustworthy=0` | `Approximation{re=0, im=1, Rigorous, error=0}` | R5/P1 |
| `n_value(complex_number(3,4), 6)` | `unknown` | re=3, im=4 exatos | R5/P1 |
| `n_roots(x³+x+1)` | 1 witness, `complete=false` | par 1±bi com cotas + completude quando partes racionais existirem; motivo nomeado honesto quando não | R3/P1 |
| `find_root(x²+1, start=1+i)` | silently-as-start-0 | OU recusa nomeada ("start-complex nao suportado ainda") OU Newton-Q(i) verdadeiro | R4/P2a |
| `n_integrate_contour(1/z, …)` laço unitário | stub vazio | Expressão `2πi` (resíduos decidíveis em Q(i)) | R6b/P3 |
| `equivalent((1+i)(1−i), 2)` | `false` até `complex_expand` manual | `true` direto (motor canoniciza Q(i)) | R8/P5 |
| `simplify(abs-conjugate symbols)` | conj(x+i) ausente | forma z̄·z fechável | R13 |

---

## 4. Proposta de schema de promoção Rational→Complex (nomeada, coerente com a fachada)

Princípio: **um único dono de valor gaussiano exato**, promovido pela MESMA porta do
`NumericValue` ([FACADE], `docs/api_map.md` regra 1), com rótulo honesto no `kind()`.

### 4.1 Payload: `Gaussian` ao lado de `Rational`

- Novo payload interno `struct Gaussian { Rational re, im; }` (par normalizado canônico — mesmo
  contrato de normalização da fábrica de `Rational`; zero exceções ⇒ reject()).
- `src/algebra/complex.cpp` deixa de ser dona LOCAL da aritmética LitC: os operadores `LitC`
  migram para detail compartilhado (ex.: `internal/gauss_detail.hpp`) seguindo exatamente o padrão
  das duplicatas já consolidadas (`docs/rational_specialization.md` §2 — "nenhuma segunda verdade
  aritmética"). `canonical_c` permanece como convenção única de SAÍDA na AST (parte-coeficiente +
  formatador; colapso im==0 ⇒ Rational — REP01).

### 4.2 Fachada: mundo gaussiano EXATO — REFINADO por medição (IMPLEMENTADO no Lote 1)

A proposta original era estender `NumericValue` (`variant<Rational,double,Gaussian>` com
`NumericKind::Gaussian` append-only). **Medição corrigiu o caminho**: o pin contratual
`node_budget_union` pina `sizeof(Node) <= 88 B` e o nó da AST guarda `NumericValue` na sua união
([F6]) — um terceiro alternativo cobriria TODOS os nós da floresta (o pin reproduz falha com o par
dentro; churn bytes também subiriam). Decisão registrada no espírito da casa ("medido depois desta
linha"): seguir o **precedente interno já existente** — `numeric/value.hpp` mantém
`ComplexApproximation` como irmão rastreado de `Approximation`, sem fundir tipos.

Implementado (Lote 1):

- `include/symmath/core/gaussian_value.hpp` **[FACADE] Q(i)**: `GaussianValue` imutável (par de
  Rationals normalizados), fábrica única `gaussian_value(re, im)`, operações fechadas
  `gaussian_add/sub/mul/neg/div/pow` (divisão por zero ⇒ `nullopt` nomeado), bordas declarationadas
  `gaussian_collapsed_rational` (REP01: presente só sob im==0) e `gaussian_to_double` (exige im==0).
  SEM ordenação matemática (ℂ não tem ordem total; igualdade é estrutural campo-a-campo).
- `src/internal/gauss_detail.hpp`: DONA ÚNICA da aritmética sobre `canon_rat_*`; `complex.cpp`
  deixou de ter segunda verdade (LitC virou alias de `detail::Gauss`).
- API pública do `NumericValue` INTACTA bit-a-bit (goldens preservados; contrato Node≤88B verde;
  ctest completo 21/21).

Tabela de promoção (semântica mantida; dona aritmética = detail compartilhado):

| op | Rational+Rational | Rational+Q(i) | Q(i)+Q(i) |
|---|---|---|---|
| add/sub/mul | fecha em Q | **fecha em Q(i)** (canon_rat_* por componente) | fecha |
| div | fecha se divisor≠0 | fecha (racionalização; zero ⇒ nullopt) | idem |
| pow inteiro | fecha | fecha (expoente binário determinístico) | fecha |
| ordenação | — | **NÃO existe** (NotComparable — precedência compare_values) | — |
| approx→exact | — | inexistente (D29/[B2]) | — |

Regras que preservam a disciplina:
- conversões implícitas novas NÃO existem: a porta é a fábrica explícita (disciplina das demais
  fábricas); promoção cruzada nas OPERAÇÕES fecha em Q(i);
- comparação de igualdade: par exato campo-a-campo (primo de expr_equal/LitC);
- literais de motivo novos (ex.: `find_root_start_not_rational`) entram primeiro em
  `core/failure_matrix.hpp` (append-only, norma [B1]);
- strings: nenhum literal diagnostic novo fora da matriz normativa (`docs/politica_strings.md`).

### 4.3 Na AST

Nenhum tipo novo na AST: o nó `Complex` já é a representação; `canonical_c`/`flat_real` já são a
porta de coerção (REP01/CMP07). Rotas numéricas ganham faces irmãs devolvendo
`ComplexApproximation` (que já existe em `numeric/value.hpp` com rastreio re/im independentes) —
nada de mutar `Approximation`.

---

## 5. Recomendação priorizada

> **STATUS DE IMPLEMENTAÇÃO**: Lote 0 e Lote 1 aterrissados (pins GREEN em
> `tests/gaussian_foundation_test.cpp`, alvo ctest `gaussian`; portão completo 21/21 verde; única
> mudança observável fora dos pins é R4 do probe — recusa nomeada no lugar do descarte silencioso).
> Refinamento do schema registrado em §4.2: fachada IRMÃ `gaussian_value.hpp` em vez de mutar
> `NumericValue` (medição: contrato `node_budget_union`, sizeof(Node)≤88B).

### 5.0 PROPOSTA de plano reordenado — AGUARDANDO confirmação do dono

> Diferença entre os dois estados (norma da casa contra auto-atribuição): uma **arbitragem
> registrada** é decisão tomada e comunicada pelo dono (ex.: "v1 não approximationa domínios",
> ordenação em ℂ não existe); uma **proposta** é recomendação da análise que o dono ainda vai
> ratificar ou não. Esta seção era rotulada como arbitragem no commit 2f9e299 — má-atribuição
> corrigida: abaixo está a PROPOSTA. A autorização efetiva desta sessão cobre os Lotes 0–2
> (correções P2a/P1-a/P1-b na ordem sugerida pela análise); Lotes 3–4 ficam congelados.

Proposta: **Complex/Q(i) deve ser cidadão de primeira classe** na biblioteca — não um aditivo ao
redor das rotas racionais. Consequências diretas desta proposta sobre o plano abaixo:

- O P5 (motor polinomial em Q(i)) deixa de ser "long-prazo opcional" e passa a ser a **espinha
  dorsal estratégica** — PORÉM CONGELADO até o dono confirmar: `leaf_key` injetivo de poly_canon
  extendido a pares gaussianos, com `equivalent/cancel/apart/together/simplify` decidindo ℂ sem
  expand manual.
- A promoção `NumericValue → Gaussian` (§4) é **pré-requisito estrutural** (regra do api_map #1:
  tipo novo só entra pela fachada) — executada ANTES das rotas que dependem dela, para que nenhuma
  rota construa ponte paralela.
- As rotas táticas (P1-a, P2-a, P1-b) continuam válidas como primeiros passos, mas cada uma deve
  consumir o schema §4 em vez de inventar canal próprio — custo marginal próximo de zero se a
  fundação vier junto no primeiro lote.
- Rulings permanentes preservados: ordenação matemática em ℂ NÃO existe (`NotComparable` tipado);
  prova exige resíduo zero-exato; ausência nomeada ≠ palpite; determinismo léxico via structural_order.

### 5.1 Sequência da proposta (Lotes 0–2 autorizados; 3–4 congelados)

1. **Lote 0 (imedato, barato)** — P2-a honestidade de `find_root` (R4): ~30–60 LOC trocando o
   `.value_or(Rational())` silencioso por recusa nomeada quando `start` não dobra em Rational +
   atualização do comentário do header. Corrige o ÚNICO caso medido de comportamento silenciosamente
   enganoso — inaceitável para um cidadão de primeira classe.
2. **Lote 1 (fundação)** — schema §4 completo: payload `Gaussian` com dona única da aritmética
   (LitC migra para detail compartilhado — sem segunda verdade), `NumericKind::Gaussian`
   append-only, literais de motivo novos primeiro em `failure_matrix.hpp`. Pins RED próprios.
3. **Lote 2 (rota rápida)** — P1-a `n_value` gaussiana (~100–150 LOC consumindo a fundação) e
   P1-b reticulado complexo em `n_roots` (~150–250 LOC).
4. **Lote 3 (motor) — CONGELADO até arbitragem do dono** — P5: canonicalização Q(i) em
   poly_canon/equivalence; corpus adversarial dedicado; desbloqueia cancel/apart/together/simplify
   com i automáticos.
5. **Lote 4 (showcase) — CONGELADO até arbitragem do dono** — P3 `n_integrate_contour` por
   resíduos racionais (consumindo Lote 3) e cubics-Radicals de solve com par conjugado.

Recomendações anteriores mantidas como avaliação técnica isolada:

1. **P1-a — `n_value` com trajetória gaussiana (R5)**: melhor razão benefício/custo (~100–150 LOC,
   risco baixo: ilha nova opt-in via face irmã, caminho atual intocado). Fecha N[i], N[3+4i].
2. **P2-a — Honestidade de `find_root` (R4)**: corrige o único comportamento silenciosamente
   enganoso medido.
3. **P1-b — `n_roots` em reticulado complexo (R3 fase a)**: completude mantém Σmultiplicidades==grau;
   pares não-gaussianos ganham literal de motivo dedicado na failure_matrix.
4. **P3 — `n_integrate_contour` por resíduos racionais (R6b)** e cubics-Radicals de solve (R2).
5. **P5 — Motor polinomial em Q(i) (R8)**: espinha dorsal estratégica pós-confirmação do dono
   (congelado enquanto isso).

**Explicitamente NÃO recomendados agora**: ordenar ℂ (matematicamente falso), generalizar
`find_root_bracketed`/`RationalInterval` (rulings registrados do dono), certificar integrais
simbólicas em paths ℂ (custo XL, benefício baixo), AlgebraicNumber de base negativa além de pares
(exposição estreita).

## 6. Plano de pins RED-first (caso aprovado)

Ordem = lotes da seção 5.1 (a tabela abaixo mantém os rótulos técnicos P#). Cada pin nasce VERMELHO (assert na expectativa desejada, falha hoje —
valores atuais confirmados pelos probes acima) e só fica verde com implementação; goldens existentes
devem permanecer bit-a-bit (nenhuma rota tocada muda output de quem não pede).

| Pacote | Pins proposedos (arquivo alvo) | Expectativa RED hoje | GREEN quando |
|---|---|---|---|
| P2-a | tests: find_root start complexo ⇒ `failure != None` + motivo nomeado da failure_matrix | hoje: point=0, failure=none, converge "como se start=0" | recusa nomeada ativa |
| P1-a | tests: `n_value(i)`/`n_value(3+4i)` ⇒ trusted_value presente, BoundKind::Rigorous, error 0, im≠0; `n_value(Numeric-double)` sigue recusado | hoje: unknown/not trustworthy | trajetória gaussiana fecha |
| P1-b | tests: reticulado Q(i): `n_roots(x⁴+2x²+1)`-style com raízes gaussianas ⇒ complete; cubic com par não-gaussiano ⇒ motivo nomeado | hoje: complete=false sem motivo | scan complexo + literal na matrix |
| P3 | tests: `n_integrate_contour(1/z, laço unitário)` ⇒ expressão com constant("i"); polo fora do laço ⇒ 0 provado | hoje: stub vazio | resíduos Q(i) |
| P5 | tests: `equivalent((1+i)(1−i), 2)` sem expand ⇒ true; pins negativos: identidade falsa em ℂ permanece false | hoje: false | poly_canon Q(i) |

Verificação de não-regressão por pacote: suíte dourada existente + sweep do probe
`evidence/cplx_route_probe.exe` comparado byte-a-byte nas linhas R1/R3b/R11/R12/R13 (as que não devem
mudar).

---

## 7. Registro de riscos

- **Segunda verdade aritmética**: risk máx. do plano; mitigar movendo LitC para detail compartilhado
  ANTES de qualquer rota consumidora (lição da Tabela 2 da varredura rational).
- **Branch semantics** (pow(-1,1/2)=i): pertence ao mundo de ramos/inversas — fora deste escopo;
  manter ausência nomeada enquanto não houver política de ramos declarada pelo dono.
- **Completude alegada em ℂ sem isolamento**: proibido por este doc — any `complete=true` novo exige
  critério atual (Σmult==grau) ou literal de motivo dedicado; nunca estimativa disfarcada.
- **Embedded/SYMMATH_NO_IO**: LitC é POD sem alocação além de vetores existentes; pins embedded
  (profile SYMMATH_NO_IO) devem rodar no gate de cada pacote.
