# calculus/ — diferenciação, integração, limites, séries

Fontes: `calculus/{differentiate,integrate,limit,series}.hpp`.
Convenção A3 da casa: **`assumptions` é parâmetro POSICIONAL imediatamente ANTES de options**, nunca
campo dentro de options. Famílias com canal tipado (enum + `*_name()`) não usam literais `reason`
(regra 4 da matriz normativa).

## differentiate (`calculus/differentiate.hpp`) — regras formais reais

Duas visões distintas: derivada como EXPRESSÃO (`differentiate(f,x)` = D[f,x]) e derivada como
OPERADOR (`derivative_of`). Regras cobertas: produto/cadeia/potências/trig/exp/log.
Tipos numéricos aceitos: Rational/Integer/Constant/Numeric (constantes derivam zero; linearity
propaga payload estruturalmente; podas por valor dentro de Mul/Add continuam só em Rational).

| Função | O que devolve | Domínio/recusa |
|---|---|---|
| `diff_var(var[, order])` | `{variable, order}`; order default `number(1)`, aceita expressão inteira simbólica | — |
| `differentiate(e, x)` / `(e, x, assumptions)` | Expression derivada | fora das regras (função do usuário sem definição, \|x\| sem hipótese) ⇒ PRÓPRIA ENTRADA; motivo nomeado via derive_vector |
| `differentiate(e, x, long long order)` | ordem explícita; 0 = identidade legítima | NEGATIVA é entrada inválida → `std::domain_error` com mensagem real: "ordem negativa — use integrate(); ordem zero eh identidade" |
| `differentiate(e, {DiffVar…})` | parciais mistas D[f, {{x,2},{y,1}}] | — |
| `differentiate(e, x, RewriteTable)` | regras do usuário como VALOR explícito, sem estado global | — |
| `derive_vector(List, var)` → `DerivativeVectorResult{derivatives[], blocked_at?, failure}` | D[elem, var] por elemento na ordem literal; `complete()` = sem bloqueio nem motivo | primeiro componente fora das regras BLOQUEIA o canal com motivo (NotSupported); entrada não-List ⇒ InvalidArgument; lista vazia = sucesso com zero componentes |
| `derivative_of(f, ordens)` | nó operador `Derivative[ordens][f]` SEM aplicar regra (representação, não avaliação); ordens zero em tudo devolvem f | — |
| `is_derivative_operator(e)` / `is_derivative(e)` | predicados puros | — |
| `derivative_orders(e)` | leitura LEGADA silenciosa: elementos não-Rational são pegados pelo numerador sem verificar | para recusa NOMEADA use try_* |
| `try_derivative_orders(e, orders&, failure&)` → bool | true+orders+None = leitura exata | false+InvalidArgument quando algum elemento não é Rational (símbolo 'n'), tem denominador ≠ 1, ou não cabe em long long; também false para nó MISTO (lista de pares) — nenhuma rota lê ordens cruas sobre variáveis sem declarar a perda |
| `total_order(op)` | soma das ordens | pré-condição: nó Derivative legível (fora disso trap) |
| `operator_form(op)` → `ExprFunction` | análogo OperatorForm: função-valor pronta para compor/map_terms | saída real: `apply(derivative(sin(x),list(1)),cos(x))` |
| `mixed_partial_of(f, {DiffVar…})` | forma autodescritiva CANÔNICA `Derivative[f, list(list(x,2),list(y,1))]` (COR-06: preserva quanto-a-quê) | ordens negativas = reject; fracionária/simbólica/fora-intervalo = AUSÊNCIA (Expression()); variável repetida é legítima |
| `try_mixed_partial(op, entries&, failure&)` | leitor nomeado da forma acima; round-trip exato pela fábrica | false+InvalidArgument para operador só-de-ordens (variáveis ali não existem — jamais fabricar), nó malformado, par ilegível |

Saídas reais: `differentiate(sin(x²), x)` = `mul(2,cos(pow(x,2)),x)`; 3ª derivada de sin =
`mul(-1,cos(x))`; mista de `x²+sin(y·x)` = `add(mul(-2,sin(mul(y,x)),x),mul(-1,cos(mul(y,x)),pow(x,2),y))`;
`mixed_partial_of(f,{x²,y¹})` = `derivative(lambda(f,pow(f,1)),list(list(x,2),list(y,1)))` com
round-trip `try_mixed_partial` ok=true/none.

**D(y,x,n)**: a sintaxe canônica de derivada do projeto materializa-se como `differentiate(y, x, n)`
ou o operador `derivative_term(y, {n})` — sempre nós tipados, nunca strings.

## integrate (`calculus/integrate.hpp`) — primitivas fechadas COM prova por derivação

Validadas no oráculo interno de substituição; SEM fallback numérico silencioso (o caminho numérico
vive em numeric/, separada). Assumptions posicionais antes de options.

- `ConstantPolicy {NamedConstant, IndexedConstants, None}` (GeneratedParameters); domínio da
  primitiva `AntiderivativeDomain {Complex, Real}` é escolha EXPLÍCITA (Tan vale em domínios diferentes).
- `IntegrationStatus`: `Unresolved, Closed, Conditional, ConditionalUnchecked, PrincipalValueOnly,
  Divergent, ProvenNonElementary, Unevaluated` (+ `integration_status_name`).
- `IntegrateOptions{conditions=Automatic, constants=NamedConstant, domain=Complex, principal_value=false, limits}`.
  `principal_value=true` (opt-in DEC-FUT-01): polos reais internos SIMPLES provados tentam PV de
  Cauchy por parciais Q (todos racionais simples ⇒ valor EXATO PrincipalValueOnly; ordem ≥ 2/borda
  ⇒ Divergent mesmo-PV; caudas irredutíveis sobre Q ⇒ recusa tipada). Polo TRANSCENDENTAL catalogado
  (tan/sec/csc/cot e produtos/potências) sob a flag sai `Unevaluated`+`NotSupported` ([OAD-104]).
- `IteratedRange{variable, lower, upper}`: listas em ordem — a PRIMEIRA entrada é a mais externa
  (feita por último); limites internos podem depender das externas.
- `IntegrationResult{value?, status, conditions, has_free_constant, next_generator, failure, refusal}`
  + `resolved()/needs_conditions()/unverified()`.
- `IntegrationRefusal` (append-only; alias legado `DefiniteRefusal`): causa TIPADA da recusa definida
  — `SymbolicBounds, NoVerifiedPrimitive, PolePlacementInconclusive, ClosedFormNotCertified,
  FormalSubstitutionUnverified, QuadraticSignUndetermined, NegativeParameterBranch, QuadraticRuleAbsent`
  + `integration_refusal_name` (TOTAL: todo valor tem literal; fora de faixa = `"unclassified_definite_refusal"`).
  Literal único do canal nesta família vive nesse enum, não em matriz de motivos.

| Função | Semântica | Ausência |
|---|---|---|
| `integrate(e, var[, assumptions, options])` | primitiva com status tipado do que foi PROVADO | não resolvido ⇒ `value` nulo + status/failure nomeiam (ex.: e^{x²} → Unevaluated + not-supported; PROVEN_NONELEMENTARY reservado p/ prova formal) |
| `integrate_definite(e, range[, …])` | intervalo simples; convergência segue ConditionPolicy | mesmo canal |
| `integrate_iterated(e, ranges[, …])` | aninhadas; nada de palpite sobre ordem | idem |

Política C sob XDO-07: pedido GERAL sem flag `principal_value` também é lido como PV (ausência de
flag NÃO rebaixa para divergente) — polo interior simples `c/(ax+b)` publica `PrincipalValueOnly`
com valor exato; borda/ordem-par seguem `Divergent` (CAL-001).

Saídas reais: `∫sin = add(mul(-1,cos(x)),C)` closed; `∫1/x = add(log(x),C)` cond `nonzero(add(x,0))`;
`∫tan = add(mul(-1,log(cos(x))),C)` cond `nonzero(cos(x))` (polos publicados como cond, DEC-11A);
`∫₀¹ 1/x² dx` divergent; PV `∫₋₁¹ 1/x` (com e sem flag) = PrincipalValueOnly resolvida=sim valor=0;
`∫xy iterada [0,1]²` = `1/4`; `∫1/(1+x²) = add(arctan(x),C)`.

## limit (`calculus/limit.hpp`) — Direction tipada, convenções pinadas

`limit` NUNCA aceita entrada aproximada (cancelamento numérico documentado na Wolfram).
Valores estendidos (±∞, Indeterminate) são NodeType::Extended.

- `Direction{kind, angle?}`: `TwoSided, FromAbove, FromBelow, Complex, Angle` (+ name).
- `LimitPoint{variable, target, direction}`; `target = Expression()` = limite no infinito;
  fábrica `limit_point(var, target, dir={})`.
- `LimitStatus {Exists, DoesNotExist, Bounded, Unknown}`: distingue "não existe", "tem cotas"
  (oscilante) e "não consegui calcular".
- `LimitResult{value?, status, conditions, failure}` + `resolved()/needs_conditions()`.
- `LimitOptions{conditions=Automatic, limits}`.

| Função | Semântica | Nota |
|---|---|---|
| `limit(e, point[, assumptions, options])` | limite simples | KNOWN LIMITATION DEC-10=C: NÃO checa domínio lateral — `sqrt(x)` em 0 bilateral publica Exists 0 (convenção temporária PINADA como golden; quando DEC-04/A chegar vira Unknown) |
| `limit_nested(e, {points…}, …)` | aninhados; ORDEM do vetor importa literalmente | — |
| `limit_multivariate(e, {points…}, …)` | simultâneo multivariado; existência NÃO se deduz dos iterados | — |
| `limit_vector(List, point, …)` → `LimitVectorResult{components[], blocked_at?, failure}` | escalar-N4: o MESMO point vale para todos os elementos; propagação honesta (bloqueante entra com seu status) | `limit(List,…)` escalar continua ausente estruturado; lista vazia = completo com zero componentes |

Técnicas reais medidas: GLD-01 cociente dos líderes de Taylor (geral, não caso-especializado).
Saídas reais: `lim sin(x)/x@0 = 1 exists`; `lim 1/x 0+ = +infinity exists from-above`;
`lim √x 0 bilat = 0 exists` (DEC-10=C pin); `lim sen3x/2x = 3/2`; `lim (tanx−x)/x³ = 1/3`;
`lim sin(+∞) = unknown` (oscila: UNKNOWN honesto, não 0); vetorial: comp0=1, comp1=does-not-exist,
bloqueada_em=1.

## series (`calculus/series.hpp`) — residual O(x^n) como nó tipado

Semântica Wolfram: `O[x]^n` retém expoentes ESTRITAMENTE menores que n (n = primeiro expoente OMITIDO,
limite exclusivo). Residual BigO é FnKind dedicado — truncamento visível na própria árvore.

| Função | Semântica | Recusa/ausência |
|---|---|---|
| `series(e, var, order, x0=null⇒0)` → `SeriesData{expression, variable, expansion_point, order}` | expansão em ponto arbitrário (inclusive `positive_infinity()`; `at_infinity()` detecta) | ausência null honesta Laurent fora da família |
| `taylor(e, var, order)` | Maclaurin (`number(0)`) | ordem negativa → reject |
| `normal_series(data)` | Normal: descarta o O(...) | sem residual ⇒ corpo tal qual (identidade) |
| `compose_series(outer, inner)` | ordem resultante min(outer,inner); residual na escala COMPOSTA O(g^ordem) | externa sem residual determinável ⇒ devolve a própria externa (nunca palpite) |
| `truncate_to_order(e, var, order)` | trunca acrescentando O(x^n) tipado | order < 0 → reject("ordem negativa é entrada inválida") |
| `big_o(termo, order)` | nó Fn(FnKind::BigO) | order < 0 → reject |
| `has_residual_term(e)` | presença de O(...) na árvore | — |
| `integrate_series(data)` → SeriesData | termo-a-termo em Q (FTC formal): c·u^k → c/(k+1)·u^(k+1); resíduo sobe UMA ordem | AUSÊNCIA (nula) p/ polo simples u⁻¹ (log), coeficiente não-racional, corpo expandido em centro ≠ 0, expansão no infinito; teto local 64 → reject_overflow nomeado |
| `series_coefficient(data, k)` | acessor nomeado: normaliza ANTES (BigO contamina coefficient() direto) e delega ao coefficient() | índice negativo → reject nomeado; k omitido da árvore ⇒ nulo |
| `series_sum(term, index, lower=0, hypotheses={})` → `SeriesSumOutcome{value?, status, failure, conditions}` | fatia GEOMÉTRICA Σ_{k≥lower} a·r^k → a/(1−r) CONDITIONALMENTE (\|r\|<1) | DEC-32: divergentes NUNCA viram número — \|r\|≥1 (bordas r=±1 incluídas) ⇒ `RefusedDivergent` value nulo (Abel/Cesàro proibido sem declaração); fora da estrutura a·r^k (harmônica, 1/n², n!) ⇒ `RefusedOutOfFamily`; r racional literal decide-se por aritmética exata (condições VAZIAS-provadas); átomo livre exige hipótese DECLARADA (less(r,1)∧greater(r,−1)); coeficiente literal ZERO publica 0 CONVERGIDO mesmo com \|r\|≥1 (termos identicamente nulos); `lower` inteira, teto ±64 |

`SeriesSumStatus {ConvergedConditional, RefusedDivergent, RefusedOutOfFamily}` — atenção: NÃO há
`series_sum_status_name()` pública hoje (apenas inteiros em diagnóstico; ver Notas do auditor).

Saídas reais: `series(sin@0,8)` = `add(x,mul(-1/6,pow(x,3)),mul(1/120,pow(x,5)),mul(-1/5040,pow(x,7)),O(pow(x,8)))`;
`taylor(exp,5)` idem padrão; `normal_series` descarta o O; `compose_series(O(x³),O(x⁵))` propaga o
residual mínimo `O(pow(x,3))`; Laurent `1/sin@0` = `<null>` (ausência honesta); ponto 1: expansão em
`(x−1)`; at_inf(+∞) detecta. Soma geométrica: `Σ(1/2)^k = 2` cond vazia (status ConvergedConditional);
`Σ2^k` → status 1 (RefusedDivergent) + not-supported + value nulo; coeficiente 0 com r=2 → publica 0.
`integrate_series(sin@0,5)` = `add(mul(1/2,pow(x,2)),mul(-1/24,pow(x,4)),O(pow(x,6)))` (resíduo 5→6);
`x^-2` → `add(mul(-1,pow(x,-1)),O(pow(x,4)))`; `x^-1` → nulo (família log fora).
`series_coefficient(sin@0,5, 3) = -1/6`; k=4 nulo.

## Notas do auditor

1. `SeriesSumStatus` é o ÚNICO enum de resultado da API pública sem função `*_name()` acompanhante
   (todas as outras famílias têm). Diagnóstico atual exige cast inteiro — candidato natural a aditivo futuro.
2. `integrate_series` eleva a ordem do residual em +1 por construção ("integrar eleva todo expoente
   a 1"): sair de O(x⁵) para O(x⁶) surpreende quem espera preservar a ordem. Está declarado no header.
3. Limit: a convenção DEC-10=C (bilateral sqrt→0 = Exists 0) é explicitamente TEMPORÁRIA e pinada
   como golden — quando DEC-04/A landear, goldens mudam e avisam. Não é comportamento final.
4. `IntegrationRefusal::NegativeParameterBranch` carrega histórico de correção: um literal anterior
   (`symbolic_sqrt_unverified`) deixou de ser verdade e foi corrigido no enum — exemplos de que os
   literaiscanais TAMBÉM evoluem com justificativa registrada, contra a regra geral append-only.
5. `differentiate(e, x, RewriteTable)` e `differentiate(e, x, assumptions)` compartilham arity 3 com
   tipos distintos — sobrecarga resolve por tipo, mas chamadas com initializer_list ambíguo merecem
   atenção do usuário.