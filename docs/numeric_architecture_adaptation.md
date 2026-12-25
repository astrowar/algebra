# Especificação do Sistema Numérico v1.0 — adaptação ao estado medido do SymMath

> **Verificado em HEAD `32b52bad` (2026-12-25):** `ArbitraryReal` segue
> ausente (nenhum `BigFloat`/`ArbitraryReal` no código); `NumericalResult`
> existe como contrato canônico com pontes `result_from_*` (migração das
> faces segue pendente — decisão D-11 em `docs/decisoes_pendentes_api.md`).

A especificação arquitetural do dono (dez/2026) descreve o sistema numérico alvo: NumericCore /
NumericalEngine / SymbolicEngine separados, NumericValue unificado, Complex = dois Reais, promoções
explícitas sem conversão automática para float. Este documento mapeia cada peça da spec sobre o que
JÁ EXISTE (com medição), registra os conflitos a arbitrar e propõe a ordem de execução grounded na
disciplina da casa. Nada aqui reescreve a spec — traduz ida e volta entre vocabulários.

## 1. Mapa spec → estado atual

| Pieçda da spec | Estado hoje | Lacuna real |
|---|---|---|
| `Integer` (BigInt) | **existe**: `core/integer.hpp` — limbs base 2³², precisão arbitrária, reject em overflow (`to_long_long` lança), gcd/divmod/Bareiss prontos | nenhuma — só renomear no vocabulário |
| `Rational` normalizado (sinal no numerador, gcd=1, den≠0) | **existe exatamente** com os invariantes da spec: normalização única na fábrica (`rational_value.cpp`), zero→0/1, den=0 reject | nenhuma |
| `MachineReal` (double nativo) | **existe** como ilha opt-in D29: `NodeType::Numeric`, `approximate()`, rótulo `~`, contrato [B2] bit-exato, falha fechada | nenhuma; adotar o nome MachineReal como alias conceitual |
| `ArbitraryReal` (BigFloat) | **NÃO existe** — maior capacidade ausente da spec | módulo próprio (Fase 3 da execução abaixo) |
| `Algebraic` {polinômio mínimo, isolamento} | Representado HOJE simbolicamente: nó `RootOf` + índice, `solve_detail`/`cardano_detail` provam identidades exatas; isolamento NUMÉRICO já existe em `src/numeric/roots.cpp` (bisseção + witness + multiplicidade por Ruffini) | domínio dedicado é capacidade própria (Fase 4) — a prova exata já vive em outro formato |
| `Complex` = dois Reais | **existe** como `NodeType::Complex`: par [real, imag], hoje exigidos REAIS (racionais ou folds); aritmética ℚ(i) em `algebra/complex.cpp` com corpo fechado | estender componentes p/ variant Real (exato+aproximado mistos) — evolutivo |
| `Extended` (4 kinds) | **existe idêntico**: `ExtendedKind{PosInfinity, NegInfinity, Indeterminate, ComplexInfinity}` como nó AST + canais FTC/SYM-BOUND | nenhum |
| `Interval` [a,b] | **existe parcialmente**: `BoundedValue`/witness `[lo,hi]` + `BoundKind{Rigorous, Estimated}` (DEC-07=B) em `src/numeric/` — apresentação, não aritmética intervalar | aritmética intervalar com arredondamento direcionado é capacidade nova (Fase 5) |
| `NumericalResult` {valor, erro, resíduo, precisão, método, status} | Distribuído: `Approximation`, `NumericStatus`, `NumericWarning`, witnesses de `find_root`/`n_roots` com intervalo+cotagem; `ode.cpp` tem error-norm/dense output | UNIFICAÇÃO (refactor de superfície pública, Fase 2) |
| Promoção explícita, sem auto-conversão p/ float | **Disciplina já vigente e pinada**: D29 (ilha rotulada), "JAMAIS fabricamos um Rational falso a partir de um double", pins `numeric_injection`; `canon_rat_*` promove Integer→Rational internamente | formalizar a tabela de promoção COM marcação exato/aproximado explícita (Fase 1) |
| Separar Engine de Core | Já separada: `src/numeric/` (engines RK/Adams/simplex/bisseção/otimização) consome core; nada numérico-do-engine vaza em publicação sem BoundKind | mantida |

## 2. Conflitos a arbitrar (decisão do dono pendente)

### 2.1 Layout do `Node` (§9 da spec) vs NODE-UNION (`c9df75a`)
O esboço da spec mantém campos paralelos (`numeric_value` + `symbol_id` + `fn` + `fn_identity`) —
reabriria o desperdício medido (192 B/nó; union trouxe 96 B). **Adaptação proposta**: `NumericValue`
entra COMO payload da união anônima existente — um campo por nó:

```cpp
union {
  NumericValue value;   // nós numéricos: Integer|Rational|MachineReal|…(variant interno)
  Identifier symbol_id; // Symbol/Constant
  FnPayload fn_payload; // Fn (kind + identidade coabitando)
};
```

Os "nós compostos utilizam args / imutabilidade preservada" da spec permanem intactos. O ciclo de
vida manual da união substitui o `std::optional<NumericValue>` mentioned como evolução futura — já
está feito, medido e pinado (`[CONTRACT-NODE-BUDGET]` ≤ 96 B).

### 2.2 `BigFloat` — RESOLVIDO pelo dono
Decisão: **não há módulo BigFloat** — o mundo aproximado é `double` (`MachineReal` = ilha D29 atual).
O plano F3 (ArbitraryReal) sai da fila; promoção cruzada exato↔aproximado AUTORIZEADA inclusive
silenciosa dentro do mundo aproximado (Rational + MachineReal → MachineReal [sim]) — desde que o
rótulo `[aproximado]` da publicação acompanhe o operando aproximado (disciplina [exato]/[~] intacta).

### 2.2b `BigInt` — RESOLVIDO pelo dono: "sem BigInt então"
Interpretação executada (a única sem regressão): a **camada numérica NOVA** (facade NumericValue,
F1) usa tipos NATIVOS — inteiros `long long`, reais `double`; o mundo exato-grande continua na API
`Integer`/`Rational` existente (que mantém os 150+ guards fits_long_long e os pins de 2⁸⁰).
A fronteira facade↔API é uma RECUSA NOMEADA (`numeric_accepts` → "inteiro_fora_de_long_long"),
jamais truncamento silencioso. Se a intenção for o downgrade GLOBAL do Integer da AST, isso exige
reabrir ~30 pins e reintroduzir truncamento na fronteira 2⁶³ — registrado como reversão possível,
não executado.

F1 ENTREGUE: `include/symmath/core/numeric_core.hpp` + `src/core/numeric_core.cpp` — domínio
Integer/Rational/MachineReal com armazenamento discriminado (um campo por valor, disciplina
NODE-UNION), tabela de promoção da spec §10 pinada linha a linha (1/3+1/3=2/3 EXATO; qualquer+
double→MachineReal autorizada; div-zero = ausência nomeada; approx→exact inexistente;
to_double explícito nos dois sentidos; conversão p/ double via decimal exato sem overflow
prematuro). Pins: suite core_numbers (12 verificações novas); ctest 13/13.

**F1 ROLLOUT ENTREGUE**: bordas AST↔facade nas duas direções (`numeric_from_expression` /
`expression_from_numeric` com `NumericRefusal` nomeado). Regras pinadas: só literais entram
(Rational dentro de long long + nó Numeric da ilha D29); símbolo, constante simbólica (pi()/e() —
coerente com numv(pi) recusante), forma composta e Extended são RECUSAS por nome;
saída volta exata pelo mundo exato e ROTULADA ~ (~D29) pelo mundo aproximado; magnitude além do
contrato é ausência nos dois sentidos. Pins: suite core_numbers agora com 52 verificações; ctest 13/13.

### 2.3 Reorganização de módulos (§12)
A árvore proposta renomeia everything. Custos: churn em 270+ sítios, history TSV do ledger, includes
do adaptador. **Recomendação**: adotar os CONCEITOS (NumericCore/NumericalEngine já existem como
`core/numeric_value` + `src/numeric/`), mantendo os caminhos atuais; renomear dirs seria cosmético
caro. Se o dono quiser a árvore nova, faz-se num commit mecânico separado, nunca junto de mudança
semântica.

### 2.4 Regras de promoção cruzando a fronteira exato↔aproximado
A tabela da spec está alinhada com a casa EXCETO um caso: `Rational + MachineReal → MachineReal`.
Hoje isso só acontece via `n_evaluate` (explícito, rotulado `~`). Proposta: a facade `NumericValue`
expõe promoção SILENCIOSA apenas dentro do mesmo mundo (exato↔exato); atravessar a fronteira exige
chamada rotulada (`approximate_add` ou flag), preservando o rótulo [exato]/[aproximado] das
publicações. Isso mantém todos os pins verdes.

## 3. Ordem de execução proposta (spec-fase → casa-fase)

| Fase casa | Conteúdo | Origem na spec | Risco |
|---|---|---|---|
| **F1** | Facade `NumericValue` (variant interno sobre Integer/Rational/Numeric/Extended) + tabela de promoção + `kind_of()`; ZERO mudança de Node | §8+§10 | baixo — camada nova, pins existentes验证 |
| **F2** | Unificação `NumericalResult` (witness/status/residual num struct único) refactorizando surfaces de `src/numeric/` existentes | §11 | médio — superfície pública |

**F2 ENTREGUE + ROLLOUT COMPLETO**: `include/symmath/numeric/result.hpp` + `src/numeric/result.cpp`
+ suite `numeric_result` (19 pins, ctest 13/13). **TODAS as faces escalares do módulo convergem
para o contrato**: find_root, roots, n_integrate/n_integrate_black_box (+contorno via componentes),
find_minimum/n_minimize/find_maximum/n_maximize, n_sum/n_product, e a ponte genérica
`result_from_approximation` cobre n_value/interpolate/tails. Trajetórias (OdeSolution) ficam FORA
de propósito: são dados de curva, não resultados escalares. Achado medido no rollout: pattern-search
devolve BoundKind UNKNOWN apesar de Converged — o contrato responde certo (sem rastreio não afirma
sucesso); a face é que merece follow-up de rotular Estimated.
| ~~F3~~ | ~~Módulo `ArbitraryReal`~~ — CANCELADO pelo dono: mundo aproximado = double | §3.5 | — |
| **F4** | `Algebraic` dedicado promovendo RootOf+isolamento a domínio com compararação exata | §3.3 | alto — toca solve/classification |

**F4 ENTREGUE (fatia v1)**: `include/symmath/solver/algebraic.hpp` + `src/solver/algebraic.cpp` +
suite `algebraic_domain` (alvo `math_algebra` REATIVADO, âncora R3; 12 pins; ctest 14/14 + 11/11).
Escopo v1 honesto e provável: radicais puros x^n−q (q∈Q>0) com gerador DEFLADO à forma mínima
(4^(1/4) chega ao MESMO testemunho de √2 — pin), isolamento por bisseção determinística de
profundidade fixa (mesma entrada ⇒ mesmo testemunho ⇒ igualdade ESTRUTURAL exata, sustentada pela
unicidade do polinômio mínimo). Recusas nomeadas: base negativa, expoente inválido, forma composta
(raiz de soma), símbolo/racional simples. Ordenação total entre algébricos distintos fica na fila
seguinte (consumidor futuro: refinamento de numeric/roots.cpp). Bug pego no caminho: reconhecimento
exigia expoente inteiro E recíproco inteiro (contradição) — √2 recusava; corrigido lendo 1/n direto.
| **F5** | Aritmética intervalar com arredondamento direcionado sobre BoundedValue | §7 | médio |
| **F6** | `Node` passa a guardar `NumericValue` na união (substitui rational+double+extended escalares); pin ≤96 B permanece | §9 adaptado | médio — toca核心, exige suíte completa |

Cada fase entra RED-first com pin próprio e medida antes/depois, conforme a disciplina do ledger.

## 4. O que a spec MELHOROU nesta casa (registrado)

- Nome/contrato explícito de promoção por tabela (§10) — hoje implícito em canon_rat_*.
- Complex com componentes heterogêneos (exato real + approx imag) — hoje restrito a pares racionais.
- NumericalResult unificado trazendo residual/erro/precisão como CONTRATO (hoje distribuídos).
- Princípio 4 ("não confundir aproximados com resultados de algoritmos") é literalmente a distinção
  D29/BoundKind já pinada — convergência confirmada por fonte externa.
## 5. Degrau do meio nas dobras trig — EXECUTADO (relato do dono)

Pergunta do dono: "por que não Real? se cabe 123424/746382, por que não 0.123 ou Sqrt(Pi)?".
Medição antes/depois revelou que a machinery JÁ aceitava qualquer slope (`read_symbolic_linear`,
sub-lote C) — o bloqueio era o gate `domain == Real` em `refusal_solution` que o adaptador nunca
abria (domínio padrão Complex),+caindo em NotSupported/branch-limited. Aberto o gate com registro:
zeros de sin/cos/tan são os MESMES sobre ℂ; cada pasta autocerta-se internamente.

Resultado medido: `sin(√2·x)==0` publica família `π·k/√2` sob `integer(k)+nonzero(√2)` [complete];
`cos(0.123·x)==0` fecha (decimal É racional exato na AST); `sin(π·x)==0` publica com `integer(k)`;
`sin(x)==0` promovi de branch-limited para FAMÍLIA COMPLETA. Pins: SOLVE-TRIG-COEFF em
test_regressions_c45; biblioteca 14/14 + adaptador 11/11.

Escada restante (decisão pendente): coeficiente MachineReal (~payload) só via rota ENGINE rotulada
(NumericalResult/BoundKind::Estimated), nunca canal [exato]; √π permanece recusa nomeada — π
transcendente ⇒ √π NÃO algébrico, a equação muda de classe.

## 6. Injeção Numeric×solve — MEDIDO e pinado (pergunta do dono)

"O que acontece se um Numeric de uma solução for injetado em algo que esperava Rational?"
Medição completa (suite `solver_numeric_injection`, alvo `math_solver` reativado, âncora R3):

- **Canais estruturais ACEITAM onde a matemática vale para qualquer domínio**: sin(~2·x)=0 publica
  família COMPLETA x=π·k/~2 sob `integer(k)+nonzero(~2)` (a completude dos zeros é estrutural);
  linear ~0.5 publica -1/~0.5; quadrática com ~ publica as duas raízes composicionais. O payload
  viaja DENTRO da publicação com rótulo ~ visível — nada corrompe, nada silencia.
- **Portões de decisão seguem exigindo Q** (classificação/resíduo/prova de raiz) — recusa nomeada.
- **[GAP EXECUTADO]**: a assimetria de condições foi FECHADA — `contains_numeric_leaf` entrou nos
  gates de emissão de `parametric_linear_root` e `parametric_formal_conditions`: pivô com payload ~
  agora carrega Nonzero(líder) nas rotas linear E quadrática (double opaco não prova ≠0; o racional
  prova por aritmética — só o aproximado precisa da obrigação). Pin CHARACTERIZATION→CONTRACT na
  suite solver_numeric_injection; goldens de coeficientes exatos inalterados (ctest tudo verde).
- **Ciclo fechado medido**: payload → recognize_racional (frações contínuas) → representante
  normalizado → canal exato resolve (-2). Reconhecer não promove a [exato].

Veredicto final para a pergunta do dono: injeção NÃO corrompe — cada canal decide seu papel
(recusa nomeada / propagação rotulada / aceitação estrutural com obrigação declarada).

## 7. Contrato de erro `EvalResult` — DECIDIDO agora, união do `Node` adiada (decisão do dono)

Separação explícita: o **contrato** de erro numérico é decidido agora; a **implementação**
intervalar (F5) e a mudança na união do `Node` (F6) vêm DEPOIS de `zeta_deriv` e `gamma`.
Interface independente da AST:

```cpp
struct EvalResult {
    NumericValue value;      // valor (exato ou aproximação rotulada)
    double abs_error;        // cota absoluta declarada
    ErrorKind error_kind;    // estimated | certified | unknown
    EvalStatus status;       // ok | pole | precision_not_met | overflow
};
```

Regras do contrato (vigentes desde já, sem tocar o `Node`):
- Até haver controle rigoroso de arredondamento E do resto da aproximação, `abs_error` é
  `estimated` (piso de acumulação medido, como ζ/ζ′/H hoje) ou `unknown` — nunca `certified`
  por presunção. Aritmética intervalar entra depois sem mudar o significado da API.
- `pole` distingue polo (ζ(1), ζ′(1)) de ausência genérica; `precision_not_met` cobre o caso
  em que o algoritmo não justifica a precisão pedida (perto de polo, a quantização do
  argumento double amplifica por |ζ′|~1/h² — hoje expressa por `effective_digits` reduzido
  e cota inflada pela propagação; `status` é a forma futura desse sinal).
- Antes de incorporar `NumericValue` a todos os nós (F6): medir `sizeof(Node)`, alinhamento
  e RAM em expressões grandes. Sem essa medição, o teto Bernoulli 20 e o adiamento da
  união são decisões PROVISÓRIAS, não permanentes.
- Medição feita nesta fatia: a cota `32·eps`/`64·eps` das somas (ζ, ζ′) é meta de projeto,
  não prova — ζ′(0) difere 54 ulps da referência e é coberto pelo piso 64·eps, não por
  certificação.

## 8. Defeito de cota: propagação com fator fixo em vez de derivada (corrigido)

Defeito (medido contra mpmath): a cota de erro de `numv_eval` para funções usava
`arg_error · (1 + |f|)`, afirmando ser majorante — falso perto de singularidades, onde
`f′ → ∞` enquanto `1+|f|` fica finito (a quantização do argumento double amplifica por
`f′`, não por `1+|f|`). Casos medidos: `asin(1−2⁻⁵³)` errava 1.5e-8 com bound 1.5e-15;
`tan(π/2)` errava 3.6e16 com bound 13; `Γ(1e-8)` errava 2e-6 com bound 4.4e-8;
`Beta(1e-8,1)` errava ~2 com bound 2.2e-8; `exp(-745)` publicava bound 0.0 (subtransbordo
de `eps·|v|`) e `eff=15`.

Correção (pins `nv11`/`nv12` em tests/transcendent_test.cpp):
- Cota por derivada sobre o intervalo de erro do argumento: `L·δ` com `L = max|f′|` nas
  pontas (`fn_error_bound` em transcendent.cpp), na disciplina do endpoint de
  `numv_fractional_power`. Intervalo que toca polo/borda ⇒ recusa nomeada. `Γ` usa
  `L = 2·max|ψ·Γ|` com `digamma_real` (nova, num_detail); `Beta` usa
  `∂log Beta = ψ(a) − ψ(a+b)` e digitiza via `lgamma` (não `tgamma`: `Beta(200,200)`
  era recusado por overflow de `Γ`).
- `W`/`Wm1`: Newton com critério em `w` (`residual/|f′(w)|`), não residual cru — perto
  da ramificação `f′ → 0`, residual pequeno não limita o erro em `w`.
- Piso de 1 ulp em `numv_finish_approx`: bound 0.0 em trilha aproximada afirmaria
  exatidão; meio-ulp não serve (subtransborda no menor denormal).
- `ζ`/`HarmonicNumber` mantêm o caminho legacy com pisos próprios (pole floors já
  corrigidos em §7). Restantes conhecidos (não fatais): `numv_sum_bound` usa a fórmula
  do produto (conservadora, só infla bound), `fold_fn_trans` publica ilha sem bound por
  contrato D29, e as pontes de `result.cpp` perdem alguns avisos/métodos.

## 8. Medição F6 (sizeof/align) — pré-requisito da decisão de união

Medição executada (probe contra `build/libsymmath.a`, host binary64):

```
sizeof(Node)          = 88 B   alignof(Node)          = 8
sizeof(Expression)    =  8 B   alignof(Expression)    = 8   (handle intrusivo, 1 ponteiro)
sizeof(NumericValue)  = 56 B   alignof(NumericValue)  = 8
sizeof(Rational)      = 48 B
sizeof(Integer)       = 24 B
```

Implicação: o payload atual da união é `Rational` (48 B). Incorporar
`NumericValue` (56 B) como membro da união elevaria o teto do payload para
56 B e o `Node` para **96 B** — acima do pin vigente `[CONTRACT-NODE-BUDGET]
sizeof(Node) <= 88 B` (histórico 192→96→104→88). Portanto F6, na forma
"NumericValue no lugar de rational+double+extended", **custa +8 B/nó** e exige
reabrir o pin com justificativa medida (RAM em expressões grandes: 8 B × N nós).
Alternativa sem custo de layout: manter `NumericValue` como facade sobre o
payload atual (estado vigente desde F1/F2). Decisão de layout segue pendente
do dono; o teto Bernoulli 50 e o adiamento da união deixam de ser
"provisórios por falta de medição" — a medição está acima.
