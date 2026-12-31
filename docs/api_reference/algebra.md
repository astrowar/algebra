# algebra/ — expansão, fatoração, polinômios, racionais, simplificação, estrutura, trig, complexos

Fontes: `algebra/{expand,factor,polynomial,rational,simplify,structural,trigonometric,complex}.hpp`.
Contratos gerais da família: puramente funcional (C1); fora do domínio, as faces puras devolvem a
PRÓPRIA ENTRADA como identidade honesta (classe-L) ou ausência tipada por tipo (ver cada função);
o canal de recusa nomeada vive nas irmãs `*_report` (`FrontierReport`, ver
[core_formatacao_diagnostico.md](core_formatacao_diagnostico.md)).

## expand (`algebra/expand.hpp`) — distribuição real sobre poly_canon

| Função | Semântica | Ausência |
|---|---|---|
| `expand(e)` / `expand(e, assumptions)` | distribui em nível SUPERIOR; subárvores não-canonicalizáveis viram átomos intactos | nunca devolve nulo por "não sei": apenas identidade ou forma expandida |
| `expand_all(e[, assumptions])` | recursivo em todas as subestruturas (mesma política de átomos nas folhas) | idem |
| `expand_report(e[, assumptions])` / `expand_all_report(...)` | FrontierReport | único sítio de recusa da família: entrada nula → InvalidArgument `"null_expression"`; em sucesso `.expression` é byte-idêntico à face pura |

Hipóteses: `positive(b)` habilita `(b^m)^q → b^(m*q)` dentro da expansão.
Saída real: `expand((x+1)^3)` = `add(1,mul(3,x),mul(3,pow(x,2)),pow(x,3))`;
`inactive(expand(cubo))` preserva a forma expandida inertemente.

## factor (`algebra/factor.hpp`) — fatoração REAL sobre Q

| Função | O que devolve | Ausência |
|---|---|---|
| `factor(e[, assumptions])` | fatores sobre Q (content + trinômio + diferença de quadrados) | não-polinomial/irredutível ⇒ entrada intacta; para NOMEAR por que nada mudou use `factor_report` |
| `factor_terms(e, var)` | fatores que NÃO dependem da var | fora do domínio ⇒ entrada intacta |
| `factor_list(e)` → `vector<FactorEntry{base, exponent}>` | análogo FactorList | entrada zero/não-polinomial ⇒ vetor VAZIO (ausência por contêiner) |
| `factor_list_report(e)` → `FactorListReport{entries, failure, reason}` | `factor_list` com recusa nomeada (D-06) | zero ⇒ `InvalidArgument` `"zero_polynomial_has_no_factors"`; orçamento ⇒ `BudgetExhausted`; parcial de domínio ⇒ `Incomplete` com entradas preservadas |
| `factor_with_remainder(dividend, divisor, variable)` → `{factorization, remainder}` | divide em `variable` (Symbol ou Fn) e fatora o quociente; invariante `dividend == divisor * factorization + remainder` | não-univariado/divisor zero ⇒ campos NULOS |
| `factor_complete(e[, assumptions])` | fatoração completa na extensão algébrica permitida pelas hipóteses (sem hipóteses = mesmo alcance de Q) | mesma disciplina; raízes acima do alcance vivem em solver/solve.hpp |
| `factor_content_and_primitive(e)` → `{content, primitive_part}` | conteúdo racional de Gauss (positivo) + parte primitiva; recomposição fecha exata | fora do domínio ⇒ campos NULOS |
| `factor_report(e[, assumptions])` | FrontierReport com literais nomeados | InvalidArgument `"outside_polynomial_domain"`; ResourceLimit: `"scan_interrupted_by_budget"`, `"divisor_enumeration_over_budget"`, `"coefficient_outside_long_long"`, `"root_candidate_cap_exceeded"`, `"total_scan_work_over_budget"`, `"degree_ceiling_exceeded"`; irredutível PROVEN = None (classe-L, não erro) |
| `factor_details(e[, assumptions])` → `FactorizationDetails{factored, factors[{base, exponent}], residual, status, verified}` | Fatoração parcial: `c * f1^m1 * ... * fn^mn * Q` com cofator residual `Q` (1 se completa); `verified` = recomposição `expand(factored) == expand(e)` | `Unsupported`/`ResourceLimit`: `factored` ecoa a entrada, `factors` vazio, `verified=false` |
| `factor_complex(e[, assumptions])` | Fatoração sobre Q(i): Q + abre quadráticos (discriminante negativo quadrado racional) e biquadrados pares `x^4 + p*x^2 + q` | grau 3 irredutível sobre Q continua irredutível; verificação `expand` falhada devolve `factor()` |

`factor_details` — estados (`FactorStatus`): `Complete` (residual 1, fatores irredutíveis sobre Q), `Irreducible` (busca completa, grau ≤ 3 univariado sem raiz racional), `Partial` (fatores encontrados, residual ≠ 1), `Unknown` (nenhum fator, sem prova de irredutibilidade — ex. `x^4+4`), `Unsupported` (fora do domínio polinomial) e `ResourceLimit` (orçamento cortou a varredura; nada publicado). Ex.: `factor_details(x^3+x^2+x+1)` → `Complete`, fatores `(x+1)`, `(x^2+1)`, residual `1`; `factor_details(x^5+x)` → `Partial`, fator `x`, residual `x^4+1`; `factor_details(x^3+4x^2-x-3)` → `Irreducible`, residual == entrada.

Saídas reais: `factor((x+1)^3)` = `pow(add(1,x),3)`; `factor_content_and_primitive(6·(3x+2y))` →
conteudo=`6`, primitiva=`add(mul(3,x),mul(2,y))`.

## polynomial (`algebra/polynomial.hpp`) — Collect/Coefficient/GCD/resultante/discriminante/square-free

Implementado sobre a camada canônica compartilhada; NÃO é esqueleto. Canais de ausência por tipo:
consultas → Expression nulo ("não achei" ≠ "achei zero"); listas → vetor vazio; degree → struct
triestado; gcd → report nomeado.

| Função | O que devolve | Ausência/domínio |
|---|---|---|
| `collect(e, var)` / `collect(e, {vars})` | coleta por átomo/multi-variável | variável não atômica ou fora do domínio ⇒ identidade; report marca InvalidArgument se QUALQUER variável cai fora (política conservadora: saída parcial nunca parece coleta completa) |
| `collect_report(...)` | FrontierReport | `"non_atomic_variable"`, `"collect_render_failed"`, `"outside_polynomial_domain"` |
| `coefficient(e, var[, n])` | coeficiente da ordem 0/n exata | monômio ausente da árvore ⇒ Expression() nulo |
| `coefficient_list(e, var)` | coeficientes em expoente crescente | sem leitura polinomial ⇒ lista vazia. Saída real: `coefficient_list((x+1)^2展开, x)` = `1 2 1` |
| `coefficient_rules(e)` → `{exponents[], coefficient}` | CoefficientRules | vetor vazio = ausência |
| `monomial_list(e)` / `terms_list(e)` | monômios distintos / termos somados | vazia = ausência |
| `exponent(e, var)` | expoente máximo | fora do alcance ⇒ nulo |
| `degree(e, var)` → `DegreeResult{is_polynomial,is_zero,degree}` | TRIESTADO explícito | inteiros simples não carregam os 3 significados |
| `polynomial_quotient(num, den, var)` / `polynomial_remainder(...)` | divisão exata sobre Q[v] (coeficientes racionais arbitrários) | pré-condição: divisível em Q[v]; fora do domínio ⇒ identidade honesta |
| `polynomial_gcd(a, b)` | MDC polinomial; `gcd(a,0)==a` normalizado | fora do domínio ⇒ identidade; seis frentes de ausência indistinguíveis na face pura saem NOMEADAS no report |
| `polynomial_gcd_report(a,b)` | FrontierReport | `"outside_polynomial_domain"`, `"gcd_no_shared_atom"`, `"gcd_euclid_over_budget"`, `"gcd_parametric_split_failed"`, `"gcd_unit_not_published"` (NotSupported — coprime: a casa NÃO publica unidade), `"gcd_render_failed"`, `"gcd_parametric_render_failed"` |
| `polynomial_resultant(a, b, var)` | matriz de Sylvester + Bareiss racional [ROAD-008] | ambos lados grau ≥ 1 e coeficientes em Q; fora ⇒ nulo |
| `polynomial_discriminant(poly, var)` | `(-1)^{n(n-1)/2}·Res(f,f')/lc(f)` [ROAD-009] | exige grau ≥ 2, coeficientes Q; fora ⇒ nulo |
| `square_free_decomposition(poly, var)` → `{content, parts[{multiplicity,factor}], failure}` | deflação por gcd(f,f'); partes ordenadas por multiplicidade crescente [ROAD-010] | fora de Q[v] ou grau < 1 ⇒ parts vazio + failure nomeado |

Saídas reais: `polynomial_quotient(x³−1, x−1, x)` = `add(pow(x,2),x,1)`;
`polynomial_gcd(x²−1, x²−1)` = `add(pow(x,2),-1)`; `degree((x+1)², x).degree = 2`.

## rational (`algebra/rational.hpp`) — Together/Cancel/Apart com domínio guardado

| Função | Semântica | Recusa |
|---|---|---|
| `together(e)` | soma de frações sobre denominador comum único | fora do domínio ⇒ identidade; motivo via `together_report` |
| `apart(e[, var])` | frações parciais por cover-up rationel exato | motivo via `apart_report` |
| `cancel(e)` | cancela fatores comuns num↔denom | ATENÇÃO: pode valer em MAIS pontos que a original — quem precisa preservar domínio usa `cancel_with_domain` |
| `*_report` | FrontierReport | InvalidArgument com literais DES-12 §2.1: `"not_rationalizable"`, `"no_unique_symbol"`, `"variable_absent_from_denominator"`, `"numerator_not_univariate"`, `"denominator_base_not_matched"`, `"pole_shape_unsupported"`, `"poles_not_distinct"`, `"degree_out_of_range"`, `"poly_division_failed"`, `"partial_fractions_failed"`, `"rebuild_failed"`, `"reduce_failed"` |
| `domain_restrictions(e)` → `vector<DomainRestriction{condition}>` | restrições Nonzero dos denominadores sintáticos | sem restrições ⇒ vetor VAZIO |
| `cancel_with_domain(e)` → `GuardedExpression{expression, conditions}` | cancelar com o DOMÍNIO VIAGRANDO JUNTO (impossível descartar um sem o outro) | entrada nula ⇒ GuardedExpression default (tudo nulo) |
| `rational_equivalent(lhs, rhs, premisas={})` → `optional<GuardedExpression>` | prova por multiplicação cruzada no motor canônico; conditions = premissas + todos os Nonzero dos denominadores dos DOIS lados | **nullopt = "sem prova"** (Numeric aproximado, Lambda/Hold/List, orçamento esgotado, funções genuinamente distintas); atomos transcendentes entram opacos (somando condição de não-anulação do próprio átomo); identidades transcendentes externas (sen²+cos²=1) NÃO passam por este canal |

Saídas reais: `rational_equiv((x²−1)/(x−1), x+1)` tem prova com cond `nonzero(add(x,mul(-1,1)))`;
`cancel_with_domain` = `add(x,1)` sob a mesma cond; `domain_restrictions` publica 1 restrição;
`together/apart(1/x + 1/y)` = `mul(add(y,x),pow(mul(x,y),-1))`.

## simplify (`algebra/simplify.hpp`) — Simplify/FullSimplify/Refine auditáveis

Motor real desde Fase 3: escolhe a menor-candidata com desempate determinístico via
`structural_order`. Sem garantia de forma mínima (igual ao Wolfram documentado).

- `RewriteFunctor{call, context}`: callback C puro sem std::function na superfície; `call==nullptr`
  é ausência nomeada. `apply_rewrite(functor, e)` aplica; functor ausente ⇒ Expression() nula.
- `default_rewrite_functors(scope)` → ordem OBSERVÁVEL (decide desempate); `default_transformations`
  é a face legada (lambda com captura) mantida para consumidores antigos.
- `SimplifyOptions{cost=node_count_cost(), transformations=vazio⇒default, limits, scope}`.
- `simplify(e)` / `simplify(e, assumptions)` / `simplify(e, assumptions, options)`;
  `full_simplify(...)` idem com escopo Extended (regras mais amplas, custo potencialmente muito maior).
- `candidate_forms(e, assumptions, options)` → vetor AUDITÁVEL das candidatas na ordem de avaliação;
  vetor vazio = nenhuma gerada. `best_candidate(...)` → melhor pelo critério; identidade classe-L
  (devolve a ENTRADA quando nada supera) não é falha.
- `refine(e, assumptions)`: regras do motor ligadas às hipóteses declaradas (paridade/periodicidade,
  cancelamento guardado coberto); SEM hipótese cobertura a saída tende à identidade.
- `simplify(GuardedExpression, premisas={})` → GuardedExpression: CONSUME as condições como premissas
  e REPROPAGA a restrição na saída (premissas ∧ originais ∧ Nonzero dos sobreviventes). Entrada nula
  ⇒ GuardedExpression{} explícito.
- `simplify_report(...)` / `full_simplify_report(...)`: corte por ResourceLimits sai como ResourceLimit
  `"candidate_search_truncated"`; entrada nula como InvalidArgument `"null_expression"`.

Saídas reais: `simplify(sqrt(x*x))` sem hipótese permanece `pow(mul(x,x),1/2)`;
`full_simplify(sin/cos)` = `mul(sin(x),pow(cos(x),-1))`; `candidate_forms` do cubo = 4 candidatas,
melhor == entrada; `simplify(guardado)` de (x²−1)/(x−1) = `add(x,1)`;
`substitute(guardado com Nonzero(x), x→1)` = `add(1,y)` cond `nonzero(1)` (a condição VIAJA).

## structural (`algebra/structural.hpp`) — partes, substituição, n_evaluate

| Função | Semântica | Ausência/recusa |
|---|---|---|
| `numerator(e)` / `denominator(e)` | leitura de fração reconhecível (Rational ou quotient polinomial) | outra forma ⇒ Expression() nulo |
| `part(e, Index)` / `first(e)` / `last(e)` | extração por endereço tipado (core/index.hpp) | fora do alcance ⇒ nulo |
| `part_path(e, {indices…})` | extração aninhada por caminho | idem |
| `length(e)` | aridade da raiz; raiz atômica = 0 | expressão nula é ENTRADA INVÁLIDA (reject) |
| `substitute(e, {{from,to},…})` (+ overload vector e escalar) | substituição PROFUNDA e SIMULTÂNEA (x→y e y→z aplicados de uma vez, sem reação em corrente); ocorrências ausentes não mudam nada (identidade legítima) | nunca reduz numericamente automaticamente (papel de n_evaluate) |
| `substitute(GuardedExpression, …)` (3 overloads) | canal duplo COR-05: hipóteses transportam pelo MESMO reemplazo; ponto que cai dentro do domínio vetado (Nonzero colapsa a Nonzero(0)) ⇒ AUSÊNCIA explícita GuardedExpression{}; denominadores novos registrados | "quem entra com domínio sai com domínio" |
| `n_evaluate(e[, assumptions])` | avaliação NUMÉRICA local: converte o exatamente avaliável em nós numéricos, preserva o restante | subárvores não avaliáveis permanecem intactas; distinta de rewrite e do caminho aproximado |

Ponte solve→substitute: links chegam como `vector<vector<Replacement>>` direto do SolutionSet.
Saídas reais: `part(sin(x²+1), span(1,1))` = `list(add(pow(x,2),1))`; `first/last(add{x,y})` = `x y`;
`replace_all(pow(x,2), zera_pow)` = `42`; `n_evaluate(1+1/2)` = `3/2`.

## trigonometric (`algebra/trigonometric.hpp`) — transformações trig fiéis

Política geral: fora da família coberta, devolvem a entrada INTACTA — nunca identidade "quase certa".
Critério declarado de superfície: só `trig_factor` ganha irmã report (é onde há recusas reais);
para trig_expand/trig_reduce/trig_to_exp/exp_to_trig/function_expand/power_expand uma irmã report
sempre seria `failure==None` — ruído.

| Função | Semântica | Nota |
|---|---|---|
| `trig_expand(e)` | produtos/potências → somas lineares dos mesmos ângulos (tan via sin/cos) | `trig_expand(sin(x+y))` = `add(mul(sin(x),cos(y)),mul(cos(x),sin(y)))` (real) |
| `trig_factor(e)` | fatoração de combinações trig | fora da família ⇒ identidade; `trig_factor_report`: `"outside_trig_family"`, `"outside_polynomial_domain"`, `"scan_interrupted_by_budget"` |
| `trig_reduce(e)` | potências/argumento-duplo na direção inversa | fiel fora de potências pares: `trig_reduce(sin(x))` = `sin(x)`; `trig_reduce(sin²x)` = `mul(1/2,add(1,mul(-1,cos(mul(2,x)))))` |
| `trig_to_exp(e)` / `exp_to_trig(e)` | conversões trig↔exponenciais complexas | formas já canônicas saem fiéis: `exp_to_trig(exp(i·x))` = `exp(mul(i,x))` |
| `function_expand(e)` | STUB FIEL DECLARADO: devolve a entrada; `operation_is_stub(FunctionExpand)` reporta em runtime | existe para congelar assinatura futura |
| `power_expand(e, assumptions)` / `power_expand(e, allow_conditional=false)` | `(x·y)^p → x^p·y^p` EXIGE hipóteses adequadas ou allow_conditional explícito | `(xy)^{1/2}` sob positive(x)+positive(y) = `mul(pow(x,1/2),pow(y,1/2))` (real) |

## complex (`algebra/complex.hpp`) — Q(i) exato (D28/D29)

| Função | Semântica | Ausência |
|---|---|---|
| `complex_expand(e[, assumptions])` | uniformiza somas/produtos sobre partes real/imaginária | formas fora do alcance reconhecido permanecem intactas |
| `complex_conjugate(z)` | inverte sinal da im when z é literal Q(i); distribui sobre soma/produto/potência inteira de operandos redutíveis | fora do alcance ⇒ Expression() (sem representação de conj inerte, devolver z seria mentira) |
| `complex_abs(z)` | `sqrt(re²+im²)`: RACIONAL EXATO quando quadrado perfeito (\|3+4i\|=5), senão forma simbólica (\|1+i\|=√2) | confia no par informado por construção (não há prova pública de realidade) |

Saídas reais: `1+ii` → re=`1`, im=`i`; conjugado de 1+i imprime `1+mul(-1,i)i`; abs de 1+i =
`pow(add(1,pow(i,2)),1/2)`; `exp(pi·i)` NÃO colapsa para −1 (checagem de identidade π-transcendente
ainda não existe — gap declarado).

## Notas do auditor

1. **`refine(sqrt(x*x), {positive(x)})` devolve a identidade** (`pow(mul(x,x),1/2)`), embora
   `equivalent(sqrt(x²),x,{positive,real})` prove a igualdade (saídas reais do tour). O canal refine
   cobre paridade/periodicidade e cancelamento guardado — cancelling de sqrt sob positividade ainda
   não está no seu preset. Surpresa registrada, não corrigida.
2. **Face pura × report**: para TODA família aqui, a face pura entrega identidade/silêncio e o report
   nomeia. Consumidores devem escolher conscientemente; a paridade `.expression ≡ face pura em
   sucesso` é pinada por construção (mesmo corpo).
3. `complex_conjugate(1+i)` produz `1 + (-1·i) + i` sem collapse para `1` — fold trivial não
   canonicaliza somas de Complex; equivalência a jusante exige expand+equivalent. Registrado.
4. `apart(soma, x)` na saída real do tour retorna a MESMA forma de `together` para `1/x+1/y`
   (`mul(add(y,x),pow(mul(x,y),-1))`) — decomposição em frações parciais de soma com dois polos só
   é publicada de forma composta;Behaviour dentro do contrato mas contraintuitivo vs Wolfram.