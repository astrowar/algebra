# Famílias de EDO do solver simbólico — matriz família → estado (EDO-010)

> **Estado verificado em HEAD `32b52bad` (2026-12-25):** a matriz abaixo
> confere com `ode_family_support_status` (`src/solver/ode_families.cpp:93`):
> Lagrange/ReductionOfOrder/GreenFunction/Frobenius seguem sem face
> (recusa nomeada); Riccati segue `Recognized` (requer particular
> verificada); Cauchy–Euler homogênea `Solvable`, forcante recusa.

**Escopo:** as famílias-alvo do catálogo (`LinearFirstOrder` … `GreenFunction`) na superfície
`ode_solve_exact`/`OdeClass` de `include/symmath/solver/ode_exact.hpp`.
**Método:** corpus de referência do Mathematica 12.3 mantido pelo agente `ode-oracle`
(`evidence/ode_oracle/`: `cases.txt` + `oracle_out.txt`, hoje 166 casos com confirmações direcionadas).
**Disciplina da casa (inegociável):** nada é publicado sem PROVA DE RESÍDUO — a família é
substituída na EDO original e o resíduo canonicaliza em zero (`residual_is_zero`). Ausência ≠
palpite: toda recusa carrega canal nomeado (`FailureKind`) e classe identificável via
`ode_class_name`. Pins: `tests/ode_target_families_test.cpp` (alvo ctest
`math_ode_target_families`).

## Medida desta entrega (RED-FIRST) — retrato histórico da entrega EDO-010

> Os números abaixo são do momento da entrega (ctest 17/17 era o total da
> época). O estado atual é medido por `ctest` (41/41 na lib) e pelas
> seções "Detecção automática" e "Integrais indefinidas não avaliadas"
> abaixo; esta seção é mantida como registro da entrega, não como estado.

| Métrica | Antes | Depois |
|---|---|---|
| Suite `ode_target_families` (pins novos) | **39 falhas / 57 verificações** | **0 falhas / 58 verificações** |
| Suites EDO vizinhas (`ode_families` 82, `ode_advanced` 61) | verde | verde (não-regressão) |
| ctest completo | 16/16 | **17/17** |

Correções estruturais que destravaram casos legados (todas gateadas por prova de resíduo):

1. **Desdobramento exp∘log** na rota `FirstOrderLinear` (integrando do fator integrante):
   `e^{Σ c_k·log u_k} → Π u_k^{c_k}` para expoentes INTEIROS (identidade exata; parcela sem log
   fica de fora conservadoramente). Fecha **LFO05–07/LFO14** do corpus do oráculo (coef. ∝ 1/x).
2. **Mapa de potências inteiras por base** no combinador-local do provador-de-resíduo:
   `b^m·b^n = b^{m+n}` (inteiros, produto iterado), torres `pow(pow(x,2),−1)` dobradas na chave
   da base, símbolo puro conta como base¹. Destrava resíduos com aritmética de potências
   (Cauchy-Euler de raízes distintas, Riccati reduzido). ADITIVO na prova: só amplia capacidade
   de canonicalizar; publicação continua gateada.
3. **Componentes canonicizados** antes de entregar sub-problemas ao núcleo (Riccati→linear):
   spelling não-aplacado (`add(0,…)`, `mul(-1,1)`) derrubava o oráculo de primitivas.
4. **Apresentação com prova própria**: desdobramento/dobra (`e^{−∫0}→1`) só substitui a forma
   publicada se o resíduo provar ZERO de novo contra a nova spelling.

## Matriz família → estado

Legenda: ✔ implementado com prova · ◐ parcial (fatia publicada, resto recusa nomeada) ·
✘ SEM face (recusa nomeada `NotSupported` + literal estável de classe).

| Família | Estado | Rota de solução | Exemplo pinado (referência MM confirmada) | Gaps declarados |
|---|---|---|---|---|
| LinearFirstOrder | ✔ (+correção e^{log}) | fator integrante μ=e^{∫p} | `y'−y/x=x ⇒ y=C·x+x²` (MM LFO05) | — |
| Separable | ✔ | G(y)=F(x)+C implícita | `y'=xy ⇒ log y = x²/2+C` | raízes irracionais de g fora (gap histórico) |
| Bernoulli | ✔ (detecção automática) | v = y^{1−n} → linear | `y'+y=x·y² ⇒ v'=−x·v+1` | expoente n simbólico fora |
| HomogeneousFirstOrder | ✔ (detecção automática) | v = y/x, deg-0 provado | `y'=(y²−x²)/(x·y) ⇒ v'=(v²−1)/v` | integral de F(v) sem forma fechada recusa nomeada |
| ExactDifferential | ✔ (detecção automática) | M·dx+N·dy=0, ∂M/∂y ≡ ∂N/∂x provado | `2x+y+(x−2y)y'=0` | potencial sem forma fechada recusa nomeada |
| LinearHigherOrder | ✔ (rota existente) | `DirectIntegrate` (ordem n) / `ConstantCoefficients` ordens 2–4 | `y''=x`; ordem 3/4 vía variação de ordem ≥3 | coef. variável (Airy LHO14) fora da classe |
| ConstantCoefficients | ✔ | característica P(r); par conjugado direto √Δ irracional | `y''+(2/5)y=0 ⇒ cos(√(2/5)x)…` | forcing polinomial puro/ressonante ainda espelha lacunas do oráculo (follow-up oráculo #2) |
| CauchyEuler | ✔ NOVO (EDO-010) | equação INDICIAL via y=xʳ; raiz real ρ→xʳ(log x)^j; par α±βi→x^α cos/sin(β ln x) | dupla: `x²y''−3xy'+4y=0 ⇒ x²(C₁+C₂ln x)`; CE01 `(C₁+C₂ln x)/x`; CE03 `cos(ln x), sin(ln x)`; EXTRA1 `x·cos(2ln x)…`; EXTRA2 ±i√5/2 | forcante qx NOT SUPPORTED (variação-de-parâmetros Euler = follow-up); raízes múltiplas complexas usam fallback cardinal declarado |
| VariationOfParameters | ✔ (rota dentro de ConstantCoefficients) | mesma variação .6/.7 (J₁/J₂, cofatores ordens ≥3) | `y''−y=x` publica | forcing sec/csc/tan: primitiva não fecha no oráculo (VOP01/02/04/05) |
| UndeterminedCoefficients | ✔ (rota equivalente à variação) | idem acima (método alternativo, mesma família provada) | polinômio×sen(2x) passa | UC01/04–07 seguem recusa do oráculo de primitivas |
| Logistic | ✔ NOVO (ODO-LOGISTIC) | face `ode_solve_logistic`: canônica EXPLÍCITA y=K/(1+C·e^(−r·x)) gateada por prova de substituição direta; plano B = implícita verificada do núcleo; equilíbrios y=0/y=K em `singular` só verificados ([OAD-102]); K≡0/r ausente ⇒ InvalidArgument | `y'=y(1−y)` implícita+{0,1}; `y'=2y(1−y/3)` e simbólico(r,K) EXPLÍCITAS provadas | forma explícita p/ r=1,K=1 caiu no plano B (medido — oráculo não fecha a cadeia); envoltória/dinâmica assintótica fora |
| Riccati | ◐ NOVO (EDO-010) + degeneradas (C3) | COM yp: z=y−yp, w=1/z → linear; DEGENERADAS append-only: q2≡0 ⇒ rota Linear preferida (R3), q1≡0 sem yp ⇒ Separável (PSY07 arctan) | RIC03 `y'=2y²/x²−1, yp=x`; R3 `y'=1+y⇒Ceˣ−1`; PSY07 `y'=1+y²⇒arctan(y)=x+C#1` | SEM yp não-degenerada ⇒ NotSupported+status Recognized (OAS-18); hint espúrio declarado mantém ResourceLimit legado |
| Clairaut | ✔ NOVO (família geral) | y=C·x+f(C); resíduo fecha estruturalmente p/ QUALQUER f(p) | CLA01 `y=C·x+C²` (MM C₁(x+C₁)); CLA04 `y=C·x+e^C` | envelope SINGULAR (eliminação paramétrica x+f'(p)=0) omitido honestamente (mesma postura do DSolve) |
| Lagrange | ✘ recusa nomeada | (futuro: paramétrica via linear em x(p)) | — | `lagrange` — saída Do Solve é paramétrica/Root (LAG03/04) |
| Autonomous | ✔ NOVO (roteamento) | Separable com fator-x unitário (prova herdada das primitivas) | AUT02 `arctan(y)=x+C` (MM 2·ArcTan[e^{x+C}]) | ∫dy/sin(y) não fecha no oráculo (AUT03) — espelha ausência |
| ReductionOfOrder | ✘ recusa nomeada | (futuro: subst. p(y) p/ F(y,y',y'')) | — | `order-reduction` |
| PowerSeriesGlobal | ◐ (face OAF-004) | série local formal truncada + O(xⁿ) honesto, recorrência verificada diferenciando o corpo | coef. EXATOS batendo com MM (4/7 do corpus PSG) | coeficientes não-racionais fora da classe contratual (PSG03–05) |
| Frobenius | ✘ (sem face própria) | (camada 2 do EDO-008 declarada mas inoperante — achado do oráculo) | — | ponto singular regular exige série deslocada; follow-up dedicado |
| GreenFunction | ✘ recusa nomeada | (limitante documentado: kernel resolvente p/ operador 2ª ordem coef. constantes é o mínimo compromisso; Delta/Heaviside fora da AST atual) | — | `green-function`; requer nó custom p/ δ(x−t) — decisão pendente do dono |



## Detecção automática de primeira ordem (fallback)

`classify_ode_equation` mantém o classificador linear histórico intacto
(coleta de termos por derivada). Só quando a coleta linear recusa é que
roda o fallback de primeira ordem, provando cada candidato por
canonização antes de publicar um `OdeSpec` pronto:

- **Separable** `y' = f(x)·g(y)`: extração de fator comum + verificação
  `dR/dy` livre de `y` (linear-by-slope) como subcaso;
- **Bernoulli** `y' + P(x)·y = Q(x)·yⁿ`: potências puras do dependente;
- **Homogênea** `y' = F(y/x)`: invariância de escala `R(kx, ky) ≡ R(x, y)`
  de grau 0 + round-trip `F(v) = R(1, v)`;
- **Exata** `M·dx + N·dy = 0`: `∂M/∂y ≡ ∂N/∂x` provado por diferenciação.

Antes da classificação, uma dobra de disfarces (`full_simplify` + `cancel`
+ cancelamento de pares recíprocos, depois distribuição) colapsa
`cos(0·x) → 1`, `exp(0·x) → 1` e `(x+1)/(x+cos(0·x)) → 1`. Cada família
detectada despacha para as faces já provadas de `ode_families.cpp`; a
prova de resíduo continua sendo o portão de publicação. Sem prova, a
recusa segue nomeada (nunca palpite de família). Pins:
`tests/ode_classify_test.cpp` (`suite_ode_classify_first_order_fallback`,
`suite_ode_classify_disguises`) e o grupo de mutação `families`/
`disguises` de `tools/repl_dsolve_mutation_test.py`.

## Integrais indefinidas não avaliadas (`intg`)

Quando `integrate()` não tem forma fechada para um integrando com função
declarada desconhecida (`f = function(x)`), as rotas direct/separável/
linear preservam a primitiva como o nó append-only
`FnKind::IndefiniteIntegral` — `intg(f(x), x)` — em vez de demotar `f`
para constante (`exp(f·x)` é errado quando `f` depende de `x`). A família
é PROVADA por FTC (`d/dx intg(g, x) = g`, regra em `diff_fn`), então
`y' = f(x)·y ⇒ C·exp(intg(f(x), x))`, `y' = f(x) ⇒ C + intg(f(x), x)` e
as variantes separável/linear com `J` não avaliado publicam verificadas.
O solver nunca alimenta um nó `intg` de volta ao integrador (iteradas
envolvem: `intg(intg(f(x), x), x)`). O nome `intg` é só impressão:
`fn_kind_of` o reconhece para roundtrip SHC-024, mas a porta de expressão
o barra via `is_expression_op_name` — o nó só nasce programaticamente.
No REPL, `deq_restore_declared` restaura `f(x)` a partir do header `f`
nas rotas do `dsolve` (exceto o dependente). Pins:
`tests/ode_target_families_test.cpp`
(`suite_ode_target_unevaluated_integral`) e o grupo de mutação
`unevaluated_integral`.

O `dsolve` também tem forma-expressão (paridade CMD ≡ expressão):
`deq_class_solve` devolve a família como `Expression`, componível com
`diff`/`intg`/`simplify`/`at`; a forma por equação exige a variável
explicitamente (`dsolve(eq, y, x)`).

## Convenções de recusa (canais distintos)

* `InvalidArgument` — entrada fora do domínio da classe (campo obrigatório ausente, líder nulo,
  Riccati com ≠3 coeficientes, Autonomous sem g(y), Clairaut sem f(p)).
* `NotSupported` — forma/classe fora da fatia publicada (CauchyEuler com forcante; Riccati sem yp;
  Lagrange/OrderReduction/GreenFunction sem face). A classe é sempre identificável pelo literal
  estável de `ode_class_name` (`cauchy-euler`, `clairaut`, `riccati`, `autonomous`, `lagrange`,
  `order-reduction`, `green-function`).
* `ResourceLimit` — "não provei dentro do orçamento": proposta existe, o oráculo de resíduo não
  fechou (ex.: yp Riccati não-verificada). Nunca palpite publicado.

## Follow-ups registrados (com dona-de-obra declarado)

1. Cauchy-Euler NÃO-homogênea por variação de parâmetros (CE08/CE11 do corpus).
2. Riccati genérico por parâmetro simbólico (PSY07 tan-path do oráculo; RIC05/RIC08 Bessel/Airy).
3. Envelope singular de Clairaut (ramo paramétrico).
4. Frobenius (séries em ponto singular regular) — depende da camada 2 do EDO-008 estar de fato
   operante (achado #3 do relatório do oráculo).
5. GreenFunction: introduzir nó Delta/pecuária ou publicar kernel resolvente por faces dedicadas.
6. Oráculo de primitivas: ∫dy/sin(y), ∫sec, ∫csc (AUT03/VOP) e forcing polinomial puro/ressonante
   em ConstantCoefficients (achados #1/#2 do relatório — o desdobramento exp∘log desta entrega já
   fechou o achado de fator integrante 1/x).

## Atualização ODO-fases-2 (pós spec do dono — enumeração ampliada + OAS-001)

Commits d6f1734 (C1 API/statuses) e b9b780e (C2 logística + C3 Riccati degeneradas + blocos OAS):

1. **ENUMERAÇÃO AMPLIADA** (`OdeFamily` append-only, 16 nomes da spec) + separações ortogonais
   `OdeSolutionMethod` (métodos simbólicos; colisão de nome com o `OdeMethod` numérico medida e
   documentada — aguardando confirmação final do dono) + `OdeProblemType` + **REGRA DE OURO**
   `OdeSupportStatus{Unsupported,Recognized,Solvable,Solved}`: tabela DECLARADA por família
   (`ode_family_support_status`) + medição INDIVIDUAL por chamada (`ode_support_status`).
   Reconhecimento ≠ capacidade — cada rota reporta seu status real.
2. **Suíte adversarial OAS-001** — alvo ctest `math_ode_adversarial`, organização §19 em
   `tests/ode/{api,logistic,riccati,domain,classification/negative}/`. Tabela de casos completa em
   `evidence/oas001_case_table.md` (revisão do dono); recusa-correta É resultado esperado (§20).
3. Follow-ups desta rodada (anti-bloqueio registrado):
   - **LH1 multiplicidade ≥3 na característica** ⇒ hoje ResourceLimit nomeado (medição `(r−2)⁴`);
     suporte de bases com multiplocidade é dedicação grande no núcleo de raízes — [ADIADO].
   - **IVP em ponto singular** (L3 `xy'+2y=x²,y(0)=0`; CE3 dados em x=0): recusa com canal nomeado
     é o comportamento honesto atual; regularização contínua (ramo C=0) fica para face dedicada.
   - **CE raiz dupla**: spelling publicada usa log(x) — ramificação |x| para x<0 não coberta
     (ausência declarada > módulo chutado).
   - **Logística r=1,K=1**: canônica explícita não fechou no oráculo p/ essa spelling específica
     (plano B implícito provado assumiu) — dobra exp∘logFollow-up #6 candidato.
   - VariableCoefficients genérica e Lagrange paramétrico: seguem Recognized/Unsupported na tabela;
     [ADIADO] documentado em evidence/ode_families_spec_progress.md §6.
