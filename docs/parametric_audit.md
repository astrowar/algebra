# Auditoria paramétrica da biblioteca SymMath (missão 'parametricos', Parte B)

> Sistemaática: cada família testada com entradas simbólicas (parâmetros além da incógnita),
> classificada como **BUG** (viola contrato declarado → correção aplicada ou registrada),
> **GAP-declarado** (ausência honesta com razão) ou **POR-DESIGN** (contrato documentado).
> Probe executável único: `tools/probe_audit.cpp` (30 casos; compila com
> `g++ -std=c++17 -I include -I src tools/probe_audit.cpp build-f3/libsymmath.a`). Toda linha
> abaixo cita o CASE correspondente na saída do probe. Portões de cada lote: ctest 100%
> (build-f3), function_length --check verde, module_budget --check build-embed verde.

## Legenda

| Código | Significado |
| --- | --- |
| CORRIGIDO | bug/gap dentro do perímetro da missão A; correção aplicada + golden de regressão |
| GAP | ausência honesta mantida e DECLARADA (com razão técnica) |
| DESIGN | comportamento é o contrato documentado do módulo |

## Tabela módulo → comportamento-paramétrico → classificação → ação

### algebra (factor/factor_list/polynomial_gcd/degree/coefficient)

| Caso (probe) | Comportamento observado | Classificação | Ação |
| --- | --- | --- | --- |
| `factor(x²−a²)` | `(x+a)(x−a)` — diferença de quadrados multi-átomo da Fase 3 (`try_diff_squares`) funciona com parâmetros | DESIGN | — (reaproveitada pela camada paramétrica de integração) |
| `factor(a·x+b)` | forma preservada (irredutível sobre Q; sem decisão de fatoração em Q(a)) | DESIGN | — |
| `factor_list(x²−a²)` | 2 fatores `(x+a)¹ (x−a)¹` ✓ | DESIGN | — |
| `polynomial_gcd(x²−a², x−a)` | `<null>` — gcd só decide coeficientes RACIONAIS | GAP | Registrado: gcd sobre Q(parâmetros)[x] exige normalização de coeficientes racionais em expressões — fora do perímetro A; plano: reusar `expr_poly_read`+canon no módulo algebra-poly-core |
| `degree(a·x²+b·x, x)` | `is_poly=1 degree=2` ✓ (grau em x independente de coeficientes simbólicos) | DESIGN | — |
| `coefficient(a·x²+b·x, x)` / `(…, x, 1)` | `b` em ambos ✓ | DESIGN | — |

### calculus/integrate

| Caso (probe) | Comportamento | Classificação | Ação |
| --- | --- | --- | --- |
| `∫dx/(x²−a²)` | **closed**: `(1/(2a))·log(x−a) − (1/(2a))·log(x+a)` + canal F4 publica `nonzero(x−a)`, `nonzero(x+a)` | CORRIGIDO | Nova camada paramétrica (L8/L9): divisão euclidiana provada por expand (`param_divide`), raízes simbólicas ±E/(2A) via discriminante quadrado estrutural (`read_param_quadratic`+`symbolic_square_root`), parciais com shares limpos (`reduce_param_quotient`); goldens em `calculus_integral_series_test.cpp::camada-parametrica-integracao` |
| `∫ln(x²−a²)dx` (caso-gatilho) | **closed**: `x·log(x²−a²) − [2x + a·log(x−a) − a·log(x+a)] + C` = `x·ln(x²−a²) − 2x + a·ln((x+a)/(x−a)) + C`, confirmado pelo oráculo de derivação | CORRIGIDO | Idem acima (partes LIATE-alone + divisão paramétrica + parciais simbólicas). NOTA: a forma do enunciado da missão trazia coeficiente "2"; o oráculo prova que o coeficiente correto é **a** (o "2" só vale para a=2 — ver `parametric_trigger_and_gap`) |
| `∫2ax/(x²+a²)dx` | **closed**: `a·log(x²+a²)` | CORRIGIDO | `proportional_scale_expr`: escala monomial simbólica (diferença de expoentes + razão racional de coeficientes) com guarda `free_of(scale, var)` — s jamais depende da incógnita |
| `∫e^{ax}dx` | **closed**: `e^{ax}/a` | CORRIGIDO | Ramo Fn: fallback de jacobiana paramétrica quando `affine_shape` (slope racional) falha; proposta confirmada pelo oráculo |
| `∫x/(x+a)dx` | **closed**: `x − a·log(x+a)` | CORRIGIDO | Coberto pela divisão paramétrica (imprópria) |
| `∫ln(x²+a²)dx` | unevaluated | GAP | Registrado: discriminante `−4a²` não é quadrado estrutural em Q(a) sem decisão de ramo (atanh-form complexa exigiria política de ramos); teste fixa a AUSÊNCIA (`golden_absence("param-ln-x2-plus-a2")`) |
| L9 genérico `(x+y)/(x+1)` | agora **closed** `x+(y−1)·log(x+x)`-forma (antes: ausência declarada) | CORRIGIDO | O golden antigo `golden_absence("L9 parametrico em y")` foi convertidos em `golden_case` — a missão muda explicitamente esse gap declarado |
| `calc_detail::fold_sum` deduplica termos idênticos (`a+a→a`) em vez de combinar | risco latente de aritmética incorreta em formas puras | GAP (refino pendente) | Registrado: tentativa de correção por multiplicidade regrediu a absorção assintótica `O(x²)+O(x²)` usada por `series/truncate_to_order`. Segurança atual: o ORÁCULO de derivação barra qualquer proposta incorreta (vira ausência, nunca publicação). Refino correto exige fusão de termos semelhantes via poly_canon antes do fold — registrado para unidade futura |

### linalg (rat_detail: só Racionais decidem — header declara)

| Caso (probe) | Comportamento | Classificação | Ação |
| --- | --- | --- | --- |
| `linear_solve([[a,1],[0,b]], [1,2])` | `consistency=unknown failure=not-supported` estruturado | DESIGN | `rat_detail.hpp` declara: "zeragem com pivôs desconhecidos exigiria normalização genérica; entrada não racional vira ausência estruturada, nunca palpite". Não é bug |
| `inverse([[a,1],[0,b]])` | `failure=not-supported` | DESIGN | idem |
| `determinant([[a,1],[0,b]])` | `failure=not-supported` | DESIGN | idem (Bareiss exige inteiros/racionais) |
| `matmul([[a,1],[0,b]]²)` | compõe a AST de produto sem decisão (termos cruos `a·a+1·0`) | DESIGN | Matmul é composição estrutural pura (sem semântica de igualdade); registrar no inventário que DO NOT usar matmul como verificação algébrica — usar `expand`+`equivalent` |

### solver/solve

| Caso (probe) | Comportamento | Classificação | Ação |
| --- | --- | --- | --- |
| `a·x²+b·x=0` (a,b símbolos) | `failure=not-supported` | GAP (superfície, DECISÃO registrada) | Bhaskara simbólico exige a hipótese `A≠0` publicável — `SolutionSet` não tem canal de condições (só `ReductionResult.conditions`, alimentado das ASSUNÇÕES de entrada, não das geradas). Sem esse canal, publicar raízes incondicionais seria ANTISSOUND em A=0. Header de solve.cpp já declara "coeficientes parametricos -> NotSupported". Plano: promover quando existir canal de condições-geradas (decisão D-solve-conditions) |
| `2·x+a=0` (linear paramétrica) | `failure=not-supported` | GAP (mesma raiz) | `coefficient_arrays`+`try_rational_grid` exige literais racionais; generalizar exige a mesma normalização paramétrica do linalg (gap relacionado acima) |

### calculus/limit + series em pontos paramétricos

| Caso (probe) | Comportamento | Classificação | Ação |
| --- | --- | --- | --- |
| `limit((x²−a²)/(x−a), x→a)` | `status=unknown value=<null>` (ausência honesta) | GAP | Motor de limites decide por avaliação direta + simplificação algébrica; análise de cancelamento em ponto paramétrico (x→a com a símbolo) exige rotina de limite paramétrico — registrado. Obs.: com substituição a=2 o caso fecha pelo caminho racional |
| `series(ln(x²−a²), x, 3, point=a)` | `expression=<null>` | GAP | Expansão em torno de ponto simbólico não implementada (pontos notáveis racionais apenas); ausência tipada correta |

### calculus/differentiate (verificação pedida pela missão: DEVE funcionar)

| Caso (probe) | Comportamento | Classificação | Ação |
| --- | --- | --- | --- |
| `d/dx(a·x²)` | `a·2x` ✓ | DESIGN (funciona) | — |
| `d/da(a·x²)` | `x²` ✓ | DESIGN (funciona) | Parâmetro tratado como variável de derivação legítima |

### numeric (nroots/find_root/optimize/ode — numérico POR DESIGN)

| Caso (probe) | Comportamento | Classificação | Ação |
| --- | --- | --- | --- |
| `nroots(x²−a², x)` | `not-converged / not-supported`, 0 raízes | DESIGN — **contrato fixado** | Núcleo numérico exige funções amostráveis em ponto racional; símbolo livre não é amostrável → ausência estruturada. FIXADO como contrato no relatório (header numeric/value.hpp: "sample ... ausência, nunca palpite") |
| `find_root(x²−a², start=1)` | idem | DESIGN | idem |
| `find_minimum(x²−a·x, start=1)` | ANTES: `converged value=−1/4` (PARÂMETRO DESCARTADO EM SILÊNCIO como elemento neutro!) → AGORA: `not-converged / not-supported` | **BUG CORRIGIDO** | `num_detail::combine` devolvia o acumulador quando um operando não era amostrável (`if (!next) return acc`), transformando `b` em 1 silenciosamente — violava o comentário-demonio do próprio arquivo ("não amostrável => nullopt: ausência, NUNCA palpite"). Correção: propagação estrita de `nullopt`; golden `numeric_solver_test.cpp::otimizacao-parametrica-ausente` fixa o contrato |
| `ode_solve_numeric(y'=a·y, y(0)=1)` | `step-too-small / resource-limit` estruturado (nenhum número fabricado) | DESIGN/GAP | RHS paramétrica não é amostrável; RK4 devolve ausência tipada. Status textually impreciso ("step-too-small" vs "não amostrável") — registrado como polish futuro, sem impacto de soundness |

### simplify / equivalent sob parâmetros + hypotheses

| Caso (probe) | Comportamento | Classificação | Ação |
| --- | --- | --- | --- |
| `simplify(sqrt((x−a)²))` sem/com `nonzero(x−a)` | forma preservada nos dois casos | DESIGN | CORRETO: `sqrt(u²)=u` exige `positive(u)` — `nonzero` não determina sinal; a política honesta "sem hypothesis suficiente → forma preservada" está sendo respeitada |
| `equivalent(1/x+1/a, (a+x)/(x·a))` sem/com hypotheses | `false` nos dois | DESIGN (decisão D02) | §3 D02-b do plano de conformidade: `equivalent()` público NÃO prova cancelamento racional de domínio (D01/D04); a prova vive em `canon_rat_functions_equal` (camada interna do oráculo — é ela que confirma as integrais paramétricas acima). Promoção ao público = decisão do usuário, já registrada |

## Resumo executivo

- **Bugs corrigidos: 1** (núcleo numérico `combine` descartava operandos não-amostráveis — número
  fabricado sob objetivo paramétrico). Correção com golden de contrato.
- **Gaps→corrigidos nesta missão (perímetro A): 6 frentes** — divisão euclidiana paramétrica (L9),
  parciais simbólicas com discriminante quadrado (L8, inclui o caso-gatilho ∫ln(x²−a²)), sibling
  ∫dx/(x²−a²) com polos F4, log-ratio com escala simbólica, u-sub com jacobiana paramétrica,
  conversão do golden de ausência L9-paramétrico em dourado.
- **Gaps declarados mantidos: 6** — ∫ln(x²+a²) (ramo), solve paramétrico (canal de condições),
  polynomial_gcd multi-átomo, limit/series em ponto paramétrico, refino de fold_sum.
- **Por-design (contratos fixados): 8 famílias** — linalg racionais-apenas (3 APIs), matmul
  composicional, nroots/find_root numéricos, optimize/ode ausências tipadas, sqrt/negative-sinal,
  equivalent-D02, factor/degree/coefficient multi-átomo corretos.

## Arquivos tocados (Parte A+B)

- `src/calculus/integ_detail.{hpp,cpp}` — camada paramétrica: `expr_poly_read/render`,
  `param_divide` (prova por expand), `symbolic_square_root`, `read_param_quadratic`,
  `reduce_param_quotient`; fallback paramétrico em `split_improper`; polos F4 simbólicos.
- `src/calculus/integrate.cpp` — linha `row_param_quadratic` (Mul+Pow), `proportional_scale_expr`
  (+guarda free_of), fallback de jacobiana paramétrica no ramo Fn.
- `src/numeric/num_detail.cpp` — `combine`: propagação estrita de ausência (bug corrigido).
- `tests/modules/calculus_integral_series_test.cpp` — cenário `camada-parametrica-integracao`
  (goldens trigger/siblings/F4/gap/regressão); L9-paramétrico convertido em golden.
- `tests/modules/numeric_solver_test.cpp` — cenário `otimizacao-parametrica-ausente` (contrato do bug).
- `tools/probe_audit.cpp` — probe da auditoria (30 casos; evidência citada acima).

Bytes compilados (module_budget --check build-embed): calculus-integral-series 120 736 B,
numeric-methods 17 744 B — todos ≤ 200 KiB por módulo.