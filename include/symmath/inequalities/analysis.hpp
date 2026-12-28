// Desigualdades — análise de sinal e verificação por instanciação (§13 da spec do dono;
// docs/spec_desigualdades.md). SignAnalysis é a DECISÃO FUNDAMENTAL da missão: nenhuma
// inversão de sentido nasce sem condição de sinal ESTABELECIDA aqui ou por hipótese.
#pragma once
#include "symmath/core/api.hpp"

#include <vector>

#include "symmath/algebra/structural.hpp"   // Replacement (ligações {from,to})
#include "symmath/core/assumptions.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/inequalities/inequality.hpp"

namespace symmath {

/// §13 — classificação de sinal. Categorias DISTINTAS de propósito:
/// Negative (<0) ⊂ NonPositive (<=0); Positive (>0) ⊂ NonNegative (>=0); Zero; NonZero (!=0).
/// **Unknown significa que o sistema NÃO conseguiu determinar o sinal** — nunca que a
/// expressão seja matematicamente indeterminada. Unknown é a ausência honesta desta face.
enum class Sign { Negative, NonPositive, Zero, NonNegative, Positive, NonZero, Unknown };

/**
 * @details Retorna o nome ASCII canônico de um sinal.
 * @param sign Sinal a nomear.
 * @return Nome ASCII do sinal, por exemplo "positive" ou "unknown".
 * @note Valor fora do enumerador devolve "unknown".
 */
SYMMATH_API std::string_view sign_name(Sign sign);

/**
 * @details Indica se todo valor com sinal conhecido também tem o sinal desejado.
 * @param known Sinal estabelecido.
 * @param wanted Sinal a verificar.
 * @return true quando `known` implica `wanted` no lattice de sinais.
 * @note Positive implica NonNegative e NonZero; Negative implica NonPositive e NonZero; Zero implica NonNegative e NonPositive. Unknown não implica nenhum sinal, e qualquer sinal implica Unknown.
 */
SYMMATH_API bool sign_implies(Sign known, Sign wanted);

/**
 * @details Classifica o sinal de uma expressão sob hipóteses declaradas.
 * @param expression Expressão a classificar.
 * @param hypotheses Hipóteses declaradas de sinal.
 * @return Sinal estabelecido, ou Unknown quando o sinal não é determinado.
 * @note Sem prova retorna Unknown, nunca um palpite; operandos Complex devolvem Unknown, pois o domínio é real. Racionais são decididos exatamente e somas/produtos combinam os sinais dos filhos de forma conservadora.
 */
SYMMATH_API Sign sign_of(const Expression& expression, const Assumptions& hypotheses = {});

/// Gate que sustentou (ou falhou em sustentar) uma decisão de sinal. Distingue
/// "sem prova" de "orçamento cortado" e de "singularidade": a face bare-`Sign`
/// de `sign_of` colapsava os três em `Unknown`; `SignVerdict` os separa.
enum class SignGate { Structural, Hypothesis, Proof, Budget, ComplexOperand, Singularity, Undecided };

/// Decisão de sinal com a prova nomeada (T-24, §1 A). `sign` é a projeção que
/// `sign_of` devolve; `gate`/`failure` dizem por quê quando `sign == Unknown`:
/// `Budget`/`BudgetExhausted` (teto de expoente cortou), `Singularity`/
/// `SingularityEncountered` (pólo/0^0 — DEC-13: 0^0 nunca é dobrado para 1),
/// `ComplexOperand` (domínio real) ou `Undecided`/`NotProven` (sem prova).
/// Decidido implica `failure == FailureKind::None`.
struct SignVerdict {
  Sign sign = Sign::Unknown;
  SignGate gate = SignGate::Undecided;
  FailureKind failure = FailureKind::None;
  bool decided() const { return sign != Sign::Unknown; }
  bool budget_exhausted() const { return failure == FailureKind::BudgetExhausted; }
};

/**
 * @details Decisão de sinal com a prova nomeada (T-24), por baixo da face bare-`Sign` de `sign_of`.
 * @param expression Expressão a classificar.
 * @param hypotheses Hipóteses declaradas de sinal.
 * @return Veredicto com `sign`, `gate` e `failure`; `sign_of` é a projeção `.sign`.
 * @note Mesma decisão das camadas de `sign_of` (prove + classificação estrutural); só a ausência ganha nome.
 */
SYMMATH_API SignVerdict sign_of_verdict(const Expression& expression,
                                        const Assumptions& hypotheses = {});

// --- Verificação por INSTANCIÁÇÃO (missão desigualdades, fase 1b) -------------------------

/// Verdito tri-estado de uma decisão: True_/False_ decididas; Undecided = NÃO decidida
/// (o motivo nomeado em RelationWitness::reason diz por quê — ausência ≠ palpite).
enum class RelationVerdict { True_, False_, Undecided };

/**
 * @details Retorna o nome ASCII canônico de um veredicto de relação.
 * @param verdict Veredicto a nomear.
 * @return Nome ASCII do veredicto: "true", "false" ou "undecided".
 * @note Valor fora do enumerador devolve "undecided".
 */
SYMMATH_API const char* relation_verdict_name(RelationVerdict verdict);

/// Causa tipada de uma recusa de `verify_relation`/`verify_constraint` (E-02, §1 B).
/// Append-only: `None` primeiro; cada valor tem UM literal canônico em
/// `relation_witness_refusal_name()` (projeção em `RelationWitness::reason`) e
/// UM `FailureKind` em `relation_witness_refusal_kind()` — a recusa nunca mais
/// nasce como `const char*` solto. `WithinMachineTolerance` é `Incomplete`
/// (decisão parcial, não provada); `OrderingNotDecidable` é `NotProven`
/// (não suportado ≠ não provado); entrada/ligação malformadas seguem
/// `InvalidArgument`.
enum class RelationWitnessRefusal {
  None,
  RelationExpected,
  BindingIncomplete,
  WithinMachineTolerance,
  OrderingNotDecidable
};

/**
 * @details Nome ASCII canônico da causa de recusa de um witness de relação.
 * @param refusal Causa a nomear.
 * @return Literal estável (idêntico ao histórico de `reason`); "none" para `None`.
 * @note Valor fora do enumerador devolve "unclassified_relation_witness_refusal".
 */
SYMMATH_API const char* relation_witness_refusal_name(RelationWitnessRefusal refusal);

/**
 * @details Mapeia a causa tipada de recusa para o `FailureKind` correspondente (E-01/E-02).
 * @param refusal Causa a mapear.
 * @return `None` para sem recusa; `InvalidArgument` para entrada/ligação malformadas;
 * `Incomplete` para tolerância de máquina; `NotProven` para ordem indecidível.
 * @note Valor fora do enumerador devolve `NotSupported`.
 */
SYMMATH_API FailureKind relation_witness_refusal_kind(RelationWitnessRefusal refusal);

/// Witness de UMA verificação. Campos:
///   verdict — o veredicto;
///   exact   — true quando a decisão foi em ℚ (lados dobram em racional exato e a ordem
///             canônica decide); false quando o laço decidiu por double ROTULADO HONESTAMENTE
///             (valores em lhs/rhs são a base approximate — promoção silenciosa é proibida);
///   lhs/rhs — valores numéricos usados na decisão (só significativos quando !exact);
///   reason  — projeção de `refusal` (literal canônico via `relation_witness_refusal_name()`;
///             nullptr fora de recusa — mantido para consumidores existentes);
///   refusal — causa tipada quando Undecided (append-only; `None` fora de recusa).
struct RelationWitness {
  RelationVerdict verdict = RelationVerdict::Undecided;
  bool exact = false;
  double lhs = 0.0;
  double rhs = 0.0;
  const char* reason = nullptr;
  RelationWitnessRefusal refusal = RelationWitnessRefusal::None;
};

/**
 * @details Verifica uma relação binária após substituição simultânea das ligações.
 * @param relation Nó relacional binário a verificar.
 * @param bindings Ligações {from,to} aplicadas simultaneamente.
 * @return Witness com veredicto, exatidão e valores usados; Undecided com motivo nomeado quando não decide.
 * @note Decide primeiro exatamente em ℚ e depois por double rotulado (exact=false); nunca chuta.
 */
SYMMATH_API RelationWitness verify_relation(const Expression& relation,
                                            const std::vector<Replacement>& bindings);

/**
 * @details Verifica um InequalityConstraint após substituição simultânea das ligações.
 * @param constraint Constraint tipada a verificar.
 * @param bindings Ligações {from,to} aplicadas simultaneamente.
 * @return Witness da verificação.
 * @note Reusa verify_relation via o nó AST do constraint; constraint inválido devolve Undecided com "relation_expected".
 */
SYMMATH_API RelationWitness verify_constraint(const InequalityConstraint& constraint,
                                              const std::vector<Replacement>& bindings);

// --- Decisão simbólica de desigualdades estritas via prove() (L-INEQ, fatia) -----------------
// decide_strict_inequality(lhs, rhs, assumptions) decide `lhs < rhs` SEM instanciação:
// forma `diff = rhs - lhs` e prova de sinal por prove(diff, Property::Positive,
// assumptions) — o motor conservador de batch 21 (intervalos racionais de sin/cos em
// [-1,1], discriminante de quadrática, potências pares; ver docs/inequalities_redesign.md).
// Positive ⇒ True_; Negative ⇒ False_; Unknown ⇒ Undecided com motivo nomeado
// "strict_sign_not_proved" (Inequalities/NotSupported na matriz normativa) — Unknown NÃO
// é False: ausência honesta, nunca palpite. `lhs > rhs` normaliza-se trocando os lados
// (o chamador chama com (rhs, lhs)); relações não estritas ficam fora desta fatia.
struct StrictInequalityDecision {
  RelationVerdict verdict = RelationVerdict::Undecided;
  const char* reason = nullptr;   // nullptr quando decidida; literal nomeado quando Undecided
};

/**
 * @details Decide `lhs < rhs` por prova de sinal de `rhs - lhs` via `prove()` (sem avaliação double).
 * @param lhs Lado esquerdo da desigualdade estrita.
 * @param rhs Lado direito da desigualdade estrita.
 * @param assumptions Hipóteses sob as quais a prova de sinal é tentada.
 * @return True_ quando `rhs - lhs` é provado positivo; False_ quando provado negativo;
 * Undecided com "strict_sign_not_proved" quando `prove()` devolve Unknown (e com
 * "relation_expected" quando um lado é nulo).
 * @note Conservador por construção: intervalo fechado que toca zero (ex.: `sin(x) < 1`,
 * cuja diferença tem cota inferior 0 não estrita) devolve Undecided, nunca False_.
 */
SYMMATH_API StrictInequalityDecision decide_strict_inequality(const Expression& lhs,
                                                              const Expression& rhs,
                                                              const Assumptions& assumptions = {});

// --- Camada 2: partição por pontos críticos (L-INEQ, docs/inequalities_redesign.md §3) ----
// decide_strict_inequality_by_intervals(lhs, rhs, variable) decide `lhs < rhs`
// REGIÃO A REGIÃO para expressões racionais univariadas: `together(rhs - lhs)`
// vira num/den polinomiais, os zeros de num e de den são pontos críticos via
// solve() da casa (com prova de rootness por substituição; irracionais via
// isolamento Sturm de isolate_real_roots), e o sinal de cada célula aberta
// é decidido por UM ponto racional derivado dos certificados (pontas -1/+1,
// ponto médio (hi_i + lo_{i+1})/2 em ℚ), avaliado exatamente. A resposta
// é a partição completa da reta menos os pontos críticos: cada intervalo
// aberto carrega True_ (lhs < rhs em toda a célula), False_ (falso em toda
// a célula) ou Undecided (amostra não decidível). `complete` só é true
// quando TODAS as células decidem e a partição fecha a reta.
// Fora da família racional univariada (ex.: sin(x) < 1 — trig ainda fora
// desta camada) devolve intervalos vazios com motivo nomeado, nunca
// decisão por amostragem. Relações não estritas ficam fora (estrito só).
struct StrictInequalityInterval {
  Expression lower;  // negative_infinity() na primeira célula; senão ponto crítico exato
  Expression upper;  // positive_infinity() na última célula; senão ponto crítico exato
  RelationVerdict verdict = RelationVerdict::Undecided;
};

struct StrictInequalityIntervalDecision {
  std::vector<StrictInequalityInterval> intervals;  // partição ordenada das células abertas
  std::vector<Expression> critical_points;           // pontos críticos exatos, em ordem
  bool complete = false;                             // todas as células decididas e partição completa
  const char* reason = nullptr;                      // literal nomeado quando !complete / fora da família
};

/**
 * @details Decide `lhs < rhs` por células abertas entre os zeros de `rhs - lhs` (camada de intervalos).
 * @param lhs Lado esquerdo da desigualdade estrita.
 * @param rhs Lado direito da desigualdade estrita.
 * @param variable Variável univariada da partição.
 * @return Partição com veredito por célula aberta; recusa nomeada em `reason` fora da família racional univariada.
 */
SYMMATH_API StrictInequalityIntervalDecision decide_strict_inequality_by_intervals(
    const Expression& lhs, const Expression& rhs, const Expression& variable);

// --- L-INEQ residual (a): não-estritos por decomposição estrito + igualdade -------
// decide_non_strict_inequality(lhs, rhs, assumptions) decide `lhs <= rhs`:
//   * prove(rhs-lhs, NonNegative) => True_; prove(rhs-lhs, Negative) => False_;
//   * igualdade provada (simplify(diff)==0 ou NonNegative e NonPositive provados)
//     => True_; diff <= 0 provado sem nunca ser zero (NonPositive e NonZero) => False_;
//   * estrito provado (decide_strict_inequality True_) => True_.
// Qualquer outro caso devolve Undecided + "non_strict_sign_not_proved". A
// decomposição é sobre o sinal de rhs-lhs, nunca sobre double.
struct NonStrictInequalityDecision {
  RelationVerdict verdict = RelationVerdict::Undecided;
  const char* reason = nullptr;   // nullptr quando decidida; literal nomeado quando Undecided
};

/**
 * @details Decide `lhs <= rhs` por prova de sinal não-estrito de `rhs - lhs` via `prove()` (estrito + igualdade).
 * @param lhs Lado esquerdo da desigualdade não-estrita.
 * @param rhs Lado direito da desigualdade não-estrita.
 * @param assumptions Hipóteses sob as quais a prova de sinal é tentada.
 * @return True_ quando `rhs - lhs` é provado não-negativo (ou estrito/igualdade); False_ quando provado negativo; Undecided com "non_strict_sign_not_proved" caso contrário.
 */
SYMMATH_API NonStrictInequalityDecision decide_non_strict_inequality(const Expression& lhs,
                                                                      const Expression& rhs,
                                                                      const Assumptions& assumptions = {});

// decide_non_strict_inequality_by_intervals: reutiliza a partição aberta de
// decide_strict_inequality_by_intervals e reinterpreta cada célula aberta
// (estrito True_ => não-estrito True_; estrito False_ => não-estrito False_),
// classificando cada ponto crítico como igualdade (diff == 0 => True_ no
// ponto) ou não-classificado (polo: diff não avaliável). `complete` exige
// células decididas e todos os pontos críticos classificados como igualdade;
// o conjunto solução é exatamente a união das células True_ e dos pontos
// críticos True_. Ex.: x^2-1 <= 0: células False_/True_/False_, críticos -1,1 True_.
struct NonStrictInequalityInterval {
  Expression lower;
  Expression upper;
  RelationVerdict verdict = RelationVerdict::Undecided;
};

struct NonStrictInequalityIntervalDecision {
  std::vector<NonStrictInequalityInterval> intervals;   // células abertas (não-estrito)
  std::vector<Expression> critical_points;              // pontos críticos exatos, em ordem
  std::vector<RelationVerdict> critical_verdicts;       // paralelo a critical_points (True_ = igualdade)
  bool complete = false;
  const char* reason = nullptr;
};

/**
 * @details Decide `lhs <= rhs` por células abertas entre os zeros de `rhs - lhs`, com pontos críticos classificados por igualdade.
 * @param lhs Lado esquerdo da desigualdade não-estrita.
 * @param rhs Lado direito da desigualdade não-estrita.
 * @param variable Variável univariada da partição.
 * @return Partição com veredito por célula aberta e por ponto crítico; recusa nomeada fora da família racional univariada.
 */
SYMMATH_API NonStrictInequalityIntervalDecision decide_non_strict_inequality_by_intervals(
    const Expression& lhs, const Expression& rhs, const Expression& variable);

// --- L-INEQ residual (b): rede pi/2 para sin/cos de argumento afim ------------------
// decide_strict_inequality_by_pi_lattice(lhs, rhs, variable) decide `lhs < rhs`
// célula a célula sobre UMA período da rede de pontos críticos: para cada
// sin/cos(a*x+b) (a,b racionais), os pontos críticos são x com a*x+b múltiplo
// de pi/2. Dentro de uma célula aberta, cada sin/cos é monótono entre dois
// múltiplos consecutivos de pi/2, logo seu valor vive num intervalo aberto
// exato de extremos em {-1,0,1}; a soma de intervalos racionais decide o
// sinal sem double e sem amostra pontual (intervalo aberto que não toca
// zero decide; que toca zero é Undecided na célula). Só aceita diferenças
// que são soma de constantes racionais e termos c*sin/cos(argumento afim).
// `cells` cobre exatamente um período (period_pi * pi); o padrão se repete.
// ATENÇÃO: a decisão é sobre células ABERTAS — nos pontos críticos a
// diferença pode ser zero (ex.: sin(x) < 1: todas as células True_, mas
// sin(pi/2) = 1), logo isto NÃO promove decide_strict_inequality global.
struct TrigPiLatticeCell {
  Rational lower_pi;   // limite inferior em unidades de pi (limite = lower_pi * pi)
  Rational upper_pi;
  RelationVerdict verdict = RelationVerdict::Undecided;  // veredito na célula aberta
};

struct TrigPiLatticeDecision {
  std::vector<TrigPiLatticeCell> cells;  // células de um período, em ordem
  Rational period_pi;                     // período em unidades de pi (2 => 2*pi); zero quando indecidido
  bool complete = false;                  // todas as células de um período decididas
  const char* reason = nullptr;
};

/**
 * @details Decide `lhs < rhs` por células abertas entre múltiplos consecutivos de pi/2 dos argumentos afins de sin/cos, por intervalos exatos de valores monotônicos.
 * @param lhs Lado esquerdo da desigualdade estrita.
 * @param rhs Lado direito da desigualdade estrita.
 * @param variable Variável univariada dos argumentos afins.
 * @return Células de um período com veredito aberto; recusa nomeada fora da família sin/cos afim.
 */
SYMMATH_API TrigPiLatticeDecision decide_strict_inequality_by_pi_lattice(
    const Expression& lhs, const Expression& rhs, const Expression& variable);

// --- L-INEQ residual (b, polynomial): rede pi/2 para sin/cos(g(x)), g polinomio ---
// decide_strict_inequality_by_pi_lattice_poly(lhs, rhs, variable) decide
// `lhs < rhs` célula a célula no espaço u = g(x) (não em x): para cada
// sin/cos(g(x)) com o MESMO polinômio univariado g de grau >= 2, os pontos
// críticos são u = k*pi/2; dentro de uma célula aberta (k*pi/2, (k+1)*pi/2)
// cada sin/cos é monótono entre dois múltiplos consecutivos de pi/2, logo
// seu valor vive num intervalo aberto exato de extremos em {-1,0,1} e a
// soma de intervalos racionais decide o sinal, pela mesma regra exata do
// lattice afim. Como sin/cos depende só de u, o veredito vale para todo x
// com g(x) na célula aberta, seja qual for o ramo de x. `cells` cobre um
// período de 2*pi em u (4 células); `complete` exige as 4 células decididas
// E que as 5 equações g(x) = k*pi/2 (k=0..4) sejam decididas por solve()
// (Complete ou proven_empty); caso contrário `complete=false` com motivo
// nomeado "trig_lattice_poly_partition_incomplete" (partição não fechada
// por ausência de prova, nunca por amostragem). Nos pontos críticos u
// múltiplo de pi/2 a diferença pode ser zero, logo isto também NÃO promove
// decide_strict_inequality global. Argumentos polinomiais distintos entre
// termos, grau < 2 ou termo fora da família: recusa nomeada.
struct TrigPiLatticePolyCell {
  Rational lower_u_pi;   // u/pi inferior da célula aberta (múltiplo de 1/2)
  Rational upper_u_pi;   // u/pi superior da célula aberta
  RelationVerdict verdict = RelationVerdict::Undecided;  // veredito na célula aberta em u
};

struct TrigPiLatticePolyDecision {
  std::vector<TrigPiLatticePolyCell> cells;  // 4 células de um período em u=g(x)
  Rational period_u_pi;                      // 2 => período 2*pi em u; zero quando indecidido
  std::vector<Expression> critical_points;   // raízes reais coletadas por solve() p/ k=0..4, na ordem de k
  bool complete = false;                     // 4 células decididas e partição g(x)=k*pi/2 decidida
  const char* reason = nullptr;
};

/**
 * @details Decide `lhs < rhs` por células abertas (k*pi/2, (k+1)*pi/2) em u=g(x) para sin/cos de polinômio univariado comum de grau >= 2, por intervalos exatos.
 * @param lhs Lado esquerdo da desigualdade estrita.
 * @param rhs Lado direito da desigualdade estrita.
 * @param variable Variável univariada do polinômio g.
 * @return Células de um período em u com veredito aberto; recusa nomeada fora da família polinomial comum.
 */
SYMMATH_API TrigPiLatticePolyDecision decide_strict_inequality_by_pi_lattice_poly(
    const Expression& lhs, const Expression& rhs, const Expression& variable);

// --- L-INEQ residual (b, mixed): rede pi/2 com g distinto por termo -------
// decide_strict_inequality_by_pi_lattice_poly_mixed decide `lhs < rhs`
// quando cada termo c*sin/cos(g_i(x)) tem seu PRÓPRIO polinômio univariado
// g_i de grau >= 1 (ex.: sin(x^2) + cos(x)). A partição é em x: a união
// dos pontos críticos de cada g_i, isto é, as soluções de g_i(x) = k*pi/2
// para todo k inteiro. Dentro de uma célula aberta dessa união, cada
// g_i(x) fica estritamente dentro de um quadrante (k*pi/2, (k+1)*pi/2),
// logo cada sin/cos fica estritamente entre seus valores de extremidade
// em {-1,0,1} e a soma de intervalos racionais decide o sinal pela mesma
// regra exata do lattice polinomial comum. O veredito de uma célula
// depende só do resíduo k mod 4 de cada g_i, então `cells` enumera as
// 4^d combinações de quadrantes dos d polinômios distintos (d <= 3);
// `complete` exige que TODAS as combinações decidam E que as equações
// g_i(x) = k*pi/2 (k = 0..4, um período de cada g_i) sejam decididas por
// solve() (Complete ou proven_empty), caso contrário `complete=false` com
// motivo nomeado ("trig_lattice_poly_mixed_partition_incomplete" /
// "trig_lattice_cell_not_decided"). Como as decisões são sobre células
// abertas, isto também NÃO promove decide_strict_inequality global (nos
// pontos críticos algum termo pode atingir ±1). Argumento não polinomial,
// termo fora da família ou d > 3: recusa nomeada, nunca amostragem.
struct TrigPiLatticeMixedCell {
  std::vector<Rational> lower_u_pi;   // um por polinômio distinto: k/2 do quadrante
  std::vector<Rational> upper_u_pi;   // (k+1)/2 do quadrante
  RelationVerdict verdict = RelationVerdict::Undecided;
};

struct TrigPiLatticeMixedDecision {
  std::vector<TrigPiLatticeMixedCell> cells;    // uma por combinação de quadrantes
  std::vector<Expression> distinct_arguments;    // polinômios g_i, em ordem de primeira aparição
  std::vector<Expression> critical_points;       // união das raízes por solve() p/ k=0..4
  bool complete = false;                         // todas as combinações e a partição decididas
  const char* reason = nullptr;
};

/**
 * @details Decide `lhs < rhs` por células abertas da união dos pontos críticos g_i(x)=k*pi/2 de polinômios univariados distintos, por intervalos exatos de quadrantes.
 * @param lhs Lado esquerdo da desigualdade estrita.
 * @param rhs Lado direito da desigualdade estrita.
 * @param variable Variável univariada dos polinômios g_i.
 * @return Uma célula por combinação de quadrantes com veredito aberto; recusa nomeada fora da família polinomial distinta.
 */
SYMMATH_API TrigPiLatticeMixedDecision decide_strict_inequality_by_pi_lattice_poly_mixed(
    const Expression& lhs, const Expression& rhs, const Expression& variable);

// --- L-INEQ residual (c): sistemas multi-incógnita AND/OR ---------------------------
// decide_strict_inequality_system decide um InequalitySystem de átomos
// ESTRITOS por decisão de cada átomo (prove + soma de quadrados + fatia de
// intervalos univariados quando o átomo é univariado numa variável). AND:
// True_ só se todos os átomos forem True_; False_ se algum átomo for False_.
// OR: True_ se algum átomo for True_; False_ só se todos forem False_.
// Qualquer átomo indecidido (variável que não se elimina: ex. x < y sem
// hipóteses) deixa o sistema Undecided com o motivo do átomo. Átomos não
// estritos => Undecided + "multi_inequality_non_strict_atom".
struct StrictInequalitySystemDecision {
  RelationVerdict verdict = RelationVerdict::Undecided;
  const char* reason = nullptr;
  std::vector<RelationVerdict> atom_verdicts;  // um por constraint, na ordem do sistema
};

/**
 * @details Decide um sistema AND/OR de desigualdades estritas por decisão de átomos com fatia de intervalos univariados.
 * @param system Sistema AND/OR de InequalityConstraint estritas.
 * @param assumptions Hipóteses sob as quais os átomos são provados.
 * @return Veredito do sistema e veredito por átomo; Undecided quando algum átomo não se decide.
 */
SYMMATH_API StrictInequalitySystemDecision decide_strict_inequality_system(
    const InequalitySystem& system, const Assumptions& assumptions = {});

}  // namespace symmath