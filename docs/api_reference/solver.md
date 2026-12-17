# solver/ — equações exatas, números algébricos, canal numérico acotado, EDO simbólicas

Fontes: `solver/{solve,algebraic,numeric,ode_exact,ode_families}.hpp`.
O eixo EXATO vive em solve(); o numérico fica ISOLADO em solver/numeric.hpp (limit/integrate recusam
aproximação no núcleo); as assintóticas ficam fora. Refusals nomeados do solver são CANAL TIPADO
(enums SolveStatus/ProjectionStatus) — sem literais na matriz normativa (linhas `reason==nullptr` por norma).

## solve (`solver/solve.hpp`) — um núcleo + projeções finas

Equações são Expressions (`cond_equal/cond_*`). Taxonomia Wolfram vira UM núcleo (`solve` →
SolutionSet rico) + projeções (SolveValues/Reduce/FindInstance), não quatro algoritmos.

- `SolveMode {Generic, Complete}` (ÚNICO controle de alcance — não há flag redundante);
  `SolveDomain {Complex, Real, Integer}` (+ name); `ClosedFormPolicy {Radicals, RootObjects}` (+ name):
  radicais ou RootOf para cubics/quartics+.
- `SolveStatus {Complete, Generic, BranchLimited, Unknown}` (+ name): BranchLimited = "válido apenas no
  ramo principal de uma função inversa"; Generic = "vale no espaço genérico de parâmetros".
- `SolutionSet{solutions: vector<vector<Replacement>>, status, conditions, failure}`: cada solução é
  lista de ligações APLICÁVEIS DIRETO em `substitute()`; `conditions` restringem o espaço de parâmetros.
  - `empty()` só diz que nada foi encontrado; **`proven_empty()`** exige status Complete ∧ failure None
    ∧ vazio — ausência vira FATO, não silêncio (anti-overclaim DEC-04=B: `sin(x)=2` em Real → vazio
    PROVADO pois |2|>1 em Q exato).
- `ReductionResult{statement, status, conditions, failure}` + `resolved()`: forma lógica completa como
  Expression booleana (não lista).

| Função | Projeção | Contrato |
|---|---|---|
| `solve(eqs, unknowns[, assumptions, options])` | núcleo | resolve sistema; mode/domain/closed_form controlam alcance |
| `solve_one(eqs, unknown, …)` [ROM-06] | escalar | exatamente um desconhecido explícito; MESMA validação/motivos de recusa na mesma ordem; roteia direto ao caminho escalar. Saída real: x²=1 → tamanho=2 complete, `x=-1 x=1` |
| `solve_values(…)` | SolveValues | LOSSY por contrato: `{}` cobre PROVA de ausência E busca parcial indistinguíveis |
| `solve_values_report(…, SolveProvenance&)` [DEC-15] | idem + procedência | `ProjectionStatus {Values, ProvenEmpty, NotSupported, Partial}` mapeado documentado; valores idênticos à projeção lossy |
| `reduce_equations(…)` | Reduce | condição lógica completa; HOJE devolve `<null>`/Unknown (reducer não implementa — ausência honesta, saída real do tour) |
| `find_instance(…)` | FindInstance | LOSSY: nullopt cobre prova E "não decidí" |
| `find_instance_report(…, prov&)` | idem + procedência | mesmo mapeamento de DEC-15. Saída real: x²=2 → `mul(-1,pow(2,1/2))` |

Comportamentos reais notáveis: cúbico/quártico fecham com radicais sob domain Real; acima do grau 4
sai família `rootof(p, k)` com RootOf monicizado (SLD-03) e status Complete (saída real: x⁵−x−1 →
5 gerações rootof(...,0..4)); paramétrica `ax²+bx+c=0` publica Bhaskara SIMBÓLICA (SLD-02, sem casus
inventado); `sin(x)=1/2` em Real completa sob domínios n∈Z com cond `integer(k)` (F2/DES-09);
`sin(x)=0` em modo Complete → **BranchLimited tamanho=0** (conjunto VAZIO = ausencia ≠ prova de vazias);
equação racional `(x²−1)/(x−1)=3/2` publica `nonzero(x−1)` (COR-05).

## algebraic (`solver/algebraic.hpp`) — AlgebraicNumber `[F4]`, radicais puros exatos

ESCOPO v1 honesto: radicais PUROS `pow(q, 1/n)` com q ∈ Q>0, n inteiro ≥ 2 (√2, ∛5). O gerador é
sempre REDUZIDO à forma mínima (deflation: `4^(1/4)` defla para `√2`), dando IGUALDADE ESTRUTURAL
confiável: mínimo polinômico é único e o testemunho determinístico — witnesses iguais ⇔ mesmo número,
sem epsilon. Include EXPLÍCITO necessário (fora do umbrela).

- Testemunho bem-formado: polinômio mínimo ASCENDENTE `[-q,0,…,1]` em Inteiros, gcd=1, líder positivo;
  isolamento `[lower,upper]` com troca de sinal PROVADA nos extremos (bisseção determinística).
- `algebraic_from_expression(e)` → `{value?, refusal}` com `AlgebraicRefusal`:
  `NaoRadicalPuro` (forma composta/símbolo/racional simples/expoente inválido),
  `BaseNaoPositiva` (q ≤ 0), — saídas reais confirmam os três canais.
- Acessores: `polynomial()`, `lower()/upper()`, `to_expression()` (volta à AST radical canônica:
  saída real `pow(2,1/2)`), `equals(other)` (igualdade estrutural exata),
  `algebraic_numbers_equal(l,r)` global.
- `algebraic_compare(l, r)` → `{status: Decided|BudgetExhausted, order?: Less|Equal|Greater}`:
  intervalos disjuntos decidem na hora; sobrepostos REFINAM por bisseção exata (encolhe o MAIS LARGO
  primeiro); orçamento esgotado é AUSÊNCIA nomeada, nunca palpite. Saída real: compare(√2, ∛3) = Decided/Less.

## numeric (`solver/numeric.hpp`) — canal aproximado com cota TIPADA (namespace `symmath::numeric`)

Divergência deliberada da Wolfram: nada de double solto — intervalos RACIONAIS com cota de erro;
incerteza explícita no tipo. GAP F10 fechado: resultados carregam FailureKind+NumericStatus+BoundKind.

- `BoundedValue{midpoint, lower, upper (Expressions), converged, failure=NotSupported(default!),
  status=NotConverged(default), bound=Unknown(default)}` — default é AUSÊNCIA explícita, nunca sucesso mudo.
- `bounded_roots(eqs, unknowns)` → vetorial NSolve-análogo: varredura de sinais + bisseção racional;
  raízes REAIS amostráveis com cotas RIGOROSAS; unknowns vazios ⇒ símbolo livre derivado da própria
  equação. Projection honesta: use outcome quando precisar distinguir "não suportado" de "nenhuma raiz real".
- `bracketed_root(eq, unknown, initial_estimate)`: FindRoot análogo — expande `[est±2^k]` até bracket
  verificável (Bolzano) e bissecciona (cota RIGOROSA). Estimativa NÃO racional é entrada inválida (reject);
  sem bracket demonstrável perto ⇒ ausência tipada. Saída real: mid=`3184525836262887/2251799813685248`,
  bounds exatos, converged=sim, cota rigorous.
- `definite_integral(f, var, from, to)`: Simpson adaptativo ligado a numeric/integrate.cpp; value±error
  estimado viram `[lower,upper]`; singularidades/divergência chegam como status/failure; cota
  **Estimated ≠ Rigorous — o tipo distingue**. Saída real: ∫₀¹e^{−x²} mid=`186706033203107/250000000000000`, cota estimated.
- `bounded_roots_outcome(eqs, unknowns)` → `{roots[], status, failure}`: roots vazio + NotSupported =
  não suportado; vazio + None + Converged = varredura concluída SEM raiz real amostrável (completude/prova
  vivem em numeric/roots.hpp; aqui há só testemunhas utilitárias).
- `approximation_of(bounded)` → Approximation [DEC-07=B]: midpoint somente se RACIONAL; error=(upper−lower)/2
  em aritmética racional exata; bound PRESERVADO jamais promovido (Estimated nunca vira prova); convergência
  ausente ⇒ Unknown. Saída real: confiavel=sim exato=nao.

## ode_exact (`solver/ode_exact.hpp`) — DSolve restrito: famílias com PROVA por substituição

Arquitetura central: toda família publicada passou pelo oráculo de substituição — a família é
diferenciada e o resíduo da EDO canonicaliza ZERO (full_simplify + igualdade estrutural); sem prova não
há publicação (ausência tipada ResourceLimit = "não provei dentro do orçamento"). Include EXPLÍCITO.

- `OdeClass`: `Unspecified` (detecção automática entre formas suportadas), `DirectIntegrate` (y⁽ⁿ⁾=f(x)),
  `Separable` (y'=f(x)g(y)), `FirstOrderLinear`, `ConstantCoefficients` (pₖ∈Q), `SpecialODE` (EDO-008:
  Σcₖ(x)y⁽ᵏ⁾=0 casada com função especial DEFINIDA por EDO), `CauchyEuler`, `Clairaut`, `Riccati`,
  `Autonomous`, e classes SEM face publicada ainda (`Lagrange`, `OrderReduction`, `GreenFunction` — recusa nomeada).
  + `ode_class_name`.
- `OdeSpec{kind, order, fx, gy, px, qx, coeffs[], variable(nulo⇒x), unknown(nulo⇒y), parameter(SpecialODE: ν), particular(Riccati: yp verificada antes da redução)}`:
  campos inexistentes na classe pedida são ignorados; obrigatórios ausentes ⇒ failure=InvalidArgument
  (ausência tipada, nunca lançamento).
- `SymbolicOdeResult{family, implicit_form(bool: family é cond_equal(G,F+C), sem fingir explicitabilidade),
  constants[], singular[] (perdidas por divisão, NUNCA silenciosas), status, conditions, failure,
  residual_verified}`. SolveStatus::Complete só com cobertura por contagem construtiva (SOLV-002);
  default conservador Generic.
- `OdeInitialValue{order, point, value}`; `SymbolicIvResult{solution, general, determined, inconsistent,
  conditions, failure}` — canais DISTINTOS de ausência: `inconsistent` ⇒ PROVADAMENTE sem solução (fato,
  via linear_solve); `!determined` ⇒ busca parcial (general preservado íntegro); failure≠None ⇒ recusa.
- Funções especiais DEFINIDAS pela EDO (EDO-008): `SpecialFunction{None, BesselJ, BesselY,
  ModifiedBesselI, ModifiedBesselK}` (+ name); `special_function(kind, order, arg)` constrói o nó Fn
  custom `Z(ν,x)` (gate de nomes da casa se aplica); `is_special_function`; `special_function_kind`
  (None se não é); `special_derivative(e, var)` aplica a regra do descritor com regra da cadeia
  (formar fora do descritor ⇒ Expression() nula). Saída real: `BesselJ(0,x)`; d/dx(2·J₀) =
  `mul(mul(2,BesselJ(add(0,-1),x),x),pow(x,-1))` (=−2J₁/x expandido estruturalmente).
- `ode_solve_exact(spec)`: publica família SOMENTE com resíduo provadamente zero; SpecialODE casa em
  CAMADAS (forma direta → transformações paramétricas escala/peso/x^c → AUSÊNCIA honesta). Família
  publicada é sempre `{Z_ν, segunda-kind}`; `{J_ν, J_{−ν}}` NUNCA é publicada como completa
  (colapsa quando ν∈ℤ).
- `ode_solve_ivp(spec, conditions)`: fixa constantes por sistema LINEAR EXATO (coefficient_arrays +
  linear_solve). Sobre famílias SpecialODE responde NotSupported honesto (fixar exigiria AVALIAR Z —
  avaliação numérica opt-in desligada por decisão do dono).

Saídas reais (probe): `y''=x` → status generic (default conservador), provada=sim, família
`add(mul(1/6,pow(x,3)),C#1,mul(C#2,pow(x,1)))` com 2 constantes; exata `(2x+y)dx+(x−2y)dy=0` →
relação implícita `==(add(mul(-1,pow(y,2)),pow(x,2),mul(x,y)),C#1)` provada nos dois lados.

## ode_families (`solver/ode_families.hpp`) — famílias do roadmap §3, additive-only

Reusam OdeSpec/SymbolicOdeResult/SymbolicIvResult/canais de falha da casa. Triagem completa em
docs/tests/ode_familias_simbolicas.md. Canais: InvalidArgument (domínio da classe), NotSupported
(forma fora da família publicada), ResourceLimit ("não provei no orçamento").

| Face | Classe | Contratos reais medidos |
|---|---|---|
| `ode_solve_exact_differential(OdeExactSpec{mx,nx,x_var?,y_var?})` | OAF-001 exata M dx+N dy=0 | ∂M/∂y=∂N/∂x PROVADA antes de publicar; potencial em duas primitivas encadeadas (ConstantPolicy::None, nada de +C enterrado); familia = relação IMPLÍCITA `==(F,C#1)` provada dos DOIS lados; NÃO-exata → NotSupported (fator integrante fora do escopo); campo ausente → InvalidArgument. Probe: `(2x+y)dx+(x−2y)dy=0` → `x²+xy−y²=C#1` provada |
| `ode_solve_homogeneous(OdeHomogeneousSpec{ratio_function=F(v), variable?, dependent?})` | OAF-002 y'=F(y/x) | F(v) é ÁRVORE EM V (símbolo auxiliar); prova = primitivas do núcleo + derivada total auditada localmente; domínio que viaja: nonzero(x), F(v)−v≠0 no ramo; soluções perdidas por divisão entram em `singular` SOMENTE verificadas por substituição direta (OAD-102) — nunca verificável hoje ⇒ OMITIDA. Probe: F(v)=1+v → `==(y/x, log(x)+C#1)` provada, cond `nonzero(x)` |
| `ode_solve_bernoulli(OdeBernoulliSpec{px,qx,exponent,...})` | OAF-003 y'+Py=Qyⁿ | n=0/n=1 ⇒ É linear: família do núcleo com prova por IDENTIDADE DE FORMA; n geral ⇒ z=y^(1−n) e resíduo try DIRETO — não fecha hoje por normalização de Pow aninhado (medido) ⇒ ResourceLimit (ausência certa; follow-up OAF-003b). exponent precisa ser RACIONAL senão NotSupported. Probe: n=1 delegado publica família com prova; n=2 geral → resource-limit |
| `ode_solve_power_series(OdePowerSeriesSpec{coefficients=p₀..p_m, variable?, expansion_point? (racional ordinal), terms=6, initial_data (EXATAMENTE m entradas)})` | OAF-004 séries locais | Σpₖy⁽ᵏ⁾=0, todos pₖ∈Q, p_m≠0; recorrência = EDO avaliada em x₀; corpo truncado VISIVEL (`truncated_at` exclusivo); `recurrence_verified` só quando cada derivada ≥m foi INDEPENDENTEMENTE re-conferida. Teto declarado `kOdePowerSeriesMaxTerms=32` (acima → recusa nomeada). Gates: coefficients <2 ⇒ InvalidArgument; coef não-racional/lider nulo/ponto não-racional ⇒ NotSupported; terms fora de [1,32] ⇒ InvalidArgument; initial_data ≠ ordem ⇒ InvalidArgument. Probe: y''+y=0, y(0)=A y'(0)=B, terms=5 → `A + B·x − A·x²/2 − B·x³/6 + A·x⁴/24` truncado_em=5 verificado=sim |
| `ode_solve_ivp_laplace(OdeSpec, conditions)` | OAF-005 Laplace | face DECLARADA, facility AUSENTE (grep medido: a casa não tem transformada). Validação de forma ANTES da recusa: malformada ⇒ InvalidArgument; forma válida ⇒ NotSupported. Nunca InvalidArgument disfarcado |

`OdeFamily{name...}` existe para diagnóstico; `Unspecified` devolve literal próprio porque nesta
superfície NÃO há detecção automática (cada face pede sua forma explicitamente — ausência declarada > chute).

## Notas do auditor

1. **OdeHomogeneousSpec.ratio_function**: o header diz "árvore em v", mas o átomo esperado não é
   nomeado no struct — na prática a família só fecha quando a árvore usa o símbolo auxiliar canônico
   (probe: árvore em `x` não provou; árvore em `v` provou). Nome/discovery deveria estar explícito na
   surface; registrado como ambiguidade, não corrigido.
2. **OdePowerSeriesSpec.coefficients** carrega p₀..p_m onde m = coefficients.size()−1 e
   initial_data deve ter EXATAMENTE m entradas — passar 2 coeficientes para uma EDO de 2ª ordem
   produz InvalidArgument silencioso-vs-confuso (ordem interpretada como 1). O gate está correto, mas
   a inferência de ordem pelo tamanho do vetor merece nota na referência do usuário.
3. `ode_solve_ivp_laplace` com spec mínimo (`Unspecified`+fx) cai em InvalidArgument (validação antes
   da recusa de capacidade) — documentado como ordem do contrato, mas o consumidor deve montar a forma
   ConstantCoefficients válida para enxergar o NotSupported "laplace ausente".
4. Bernoulli n=1 publicado trouxe `add(C#1,0)` (termo zero não foldado na composição exponencial) —
   cosmético, registrador.
5. `solve_values`/`find_instance` são LOSSY por contrato (BUG-17): `{}`/nullopt mesclam prova e busca
   parcial — quem diferencia DEVE usar as faces `*_report` (DEC-15); fácil de errar por conveniência.