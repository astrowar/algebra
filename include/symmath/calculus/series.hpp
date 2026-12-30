// Series — ESQUELETO (superficie da pagina de referencia de Series).
//
// Fonte: https://reference.wolfram.com/language/ref/Series.html (conteudo real, obtido por
// curl). O que a pagina mostra e vira contrato aqui:
//
//   Series[f, {x, x0, n}]         ponto de expansao arbitrario;
//   Series[f, {n, Infinity, 5}]   expansao NO INFINITO — o ponto nao é um long long;
//   resultado carrega O[x]^n      truncamento visível na própria árvore;
//   Normal / ComposeSeries        operar sobre a serie sem descartar o residual.
//
// Semântica de `order` alinhada à Wolfram: O[x]^n retém os expoentes ESTRTITAMENTE menores
// que n, logo n é o primeiro expoente OMITIDO (limite exclusivo), não "maior grau guardado".
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/assumptions.hpp"   // [SER-SUM] Assumptions viaja como conditions do outcome
#include "symmath/core/error.hpp"        // ErrorInfo (parâmetro err das faces de retorno nu)
#include "symmath/core/expression.hpp"
#include "symmath/core/failure_enums.hpp"       // [SER-SUM] FailureKind nomeia a recusa

namespace symmath {

struct SeriesData {
  Expression expression;      // termos conhecidos + residual O(...)^order
  Expression variable;
  std::optional<Expression> expansion_point;   // nullopt = 0 (Maclaurin); pode ser positive_infinity()
  long long order = 0;        // primeiro expoente omitido (limite exclusivo)
  // [LOTE-2] Canal tipado de ausência: ponto estendido, log inválido duplicado ou avaliação
  // inexata no ponto nomeiam-se aqui em vez de colapsar em `expression` nulo. `order == 0` é
  // vazio LEGÍTIMO (failure == None, sem termos nem residual). Default None preserva o layout.
  FailureKind failure = FailureKind::None;

  SYMMATH_API bool resolved() const { return !expression.is_null() && failure == FailureKind::None; }
  /// True somente quando o ponto de expansão é `+∞` (Extended::PosInfinity).
  SYMMATH_API bool at_infinity() const { return expansion_point && is_extended(*expansion_point) && extended_kind_of(*expansion_point) == ExtendedKind::PosInfinity; }
};

/**
 * @details Series[f, {x, x0, n}]. `expansion_point` aceita qualquer Expression, incluindo positive_infinity(); use number(0) para Maclaurin.
 * @return SeriesData produzido pela operação.
 */
SYMMATH_API SeriesData series(const Expression& expression, const Expression& variable, long long order,
                  const Expression& expansion_point = Expression());

/**
 * @details Conveniência: `series(e, x, order, number(0))` — expansão de Maclaurin em torno de zero.
 * @return SeriesData produzido pela operação.
 * @note Mesma ausência/falha da irmã genérica (ordem negativa é entrada inválida, reject()).
 */
SYMMATH_API SeriesData taylor(const Expression& expression, const Expression& variable, long long order);

/**
 * @details Normal: descarta o residual O(...) e devolve a expressão polinomial correspondente; sem residual na árvore, devolve o corpo conhecido tal qual (identidade legítima).
 * @return Expression produzido pela operação.
 */
SYMMATH_API Expression normal_series(const SeriesData& data);

/**
 * @details ComposeSeries: usa uma série como função aplicada a outra; a ordem resultante é min(outer, inner) e o residual vive na escala COMPOSTA O(g^ordem).
 * @return Result com o valor ou Error com falha estrutural.
 * @note Ausência honesta: se a externa não tem residual determinável, devolve a própria externa
 * (variável indeterminável — nunca um palpite de composição).
 */
SYMMATH_API Result<Expression> compose_series(const Expression& outer_series, const Expression& inner_series);

/**
 * @details Trunca numa ordem dada, acrescentando o residual tipado O(x^n).
 * @return Result com o valor ou Error com falha estrutural.
 * @note Ordem negativa é entrada inválida: Error{InvalidArgument, reason} (sem parâmetro `err` —
 * a recusa já viaja no Result).
 */
SYMMATH_API Result<Expression> truncate_to_order(const Expression& expression, const Expression& variable,
                            long long order);

/**
 * @details Termo residual O(termo)^ordem como nó Fn (FnKind::BigO) — truncamento visível na árvore.
 * @return Result com o valor ou Error com falha estrutural.
 * @note Ordem negativa: Error{InvalidArgument, reason} no Result.
 */
SYMMATH_API Result<Expression> big_o(const Expression& term, long long order);

/**
 * @details Indica se a expressão contém um termo residual de ordem (O(...)) em alguma parte da árvore.
 * @param expression expressão examinada
 * @return True somente se houver um nó residual na árvore.
 */
SYMMATH_API bool has_residual_term(const Expression& expression);   // presença de O(...) na árvore

/**
 * @details [SER-CROSS-I] Integração termo-a-termo de série (FTC formal em Q): antiderivada formal que vanece no ponto de expansão — cada monômio c·u^k vira c/(k+1)·u^(k+1) sobre a base u do próprio residual O(u^n), e o resíduo sobe UMA ordem (integrar eleva todo expoente a 1).
 * @return SeriesData produzido pela operação.
 * @note Família coberta: coeficientes CONSTANTES FECHADAS exatas (racionais ou Fn/constantes
 * avaliadas no ponto — ex.: sin(e), cos(e) em centro 1), incluindo polos Laurent inteiros (k≤−2).
 * A divisão por k+1 preserva a exatidão (é racional). Fora da família ⇒ AUSÊNCIA honesta
 * (expressão nula): polo simples u⁻¹ (∫du/u=log), coeficiente com variável livre, corpo já
 * expandido em torno de centro ≠ 0 (formas estruturais reindexadas pelo fold — gap declarado)
 * e expansão no infinito. Ordem no teto local (64) estoura ao somar +1 → reject_overflow nomeado.
 */
SYMMATH_API SeriesData integrate_series(const SeriesData& data);

/**
 * @details [SER-CROSS-D] Derivada termo-a-termo de série (espelho de integrate_series): monômio c·u^k vira k·c·u^{k−1} sobre a base u do próprio residual O(u^n), e o resíduo cai UMA ordem (O(u^n) → O(u^{n−1})); ordem 1 ⇒ série vazia de ordem 0 (só o resíduo O(u) era retido).
 * @return SeriesData produzido pela operação.
 * @note Família: coeficientes CONSTANTES FECHADAS exatas sobre a base do residual (mesma de
 * integrate_series, incl. polos Laurent inteiros). Fora da família ⇒ AUSÊNCIA honesta
 * (expression nula + failure nomeado), nunca palpite.
 */
SYMMATH_API SeriesData differentiate_series(const SeriesData& data);

/**
 * @details [C-G02] Antiderivada em série: expande `expression` com series() em `expansion_point`
 * FINITO e integra termo-a-termo (integrate_series). A primitiva publicada é a série de
 * antiderivada que se ANULA no ponto de expansão, com truncamento nomeado pelo residual
 * O(u^(order+1)) sobre u = variable − expansion_point (order = ordem da expansão do
 * integrando; a antiderivada retém expoentes ESTRITAMENTE menores que order+1).
 * @return SeriesData produzido pela operação.
 * @note Fatia contida para integráveis sem primitiva elementar (ex.: sin(exp(x)) em x₀=1, cujos
 * coeficientes sin(e)/cos(e) são constantes fechadas exatas). Recusa nomeada (expression nula +
 * failure): ponto estendido/infinito, ponto simbólico, order < 0, expansão sem coeficiente exato
 * no ponto (ex.: sin(exp(x)) em x₀=0, onde sin(1) não dobra para racional — gate histórico de
 * series()) ou resíduo sem ordem determinável. A rota fechada integrate() segue recusando os
 * mesmos integrandos: esta face publica SÓ a truncatura de série, nunca uma primitiva exata.
 */
SYMMATH_API SeriesData antiderivative_series(const Expression& expression, const Expression& variable,
                                             long long order, const Expression& expansion_point);

/**
 * @details [SER-COEFF] Acessor nomeado do coeficiente c_k (M7 de docs/reference/ gap_series_limites_wolfram.md): delega para coefficient() da álgebra sobre normal_series(data) — normalizar ANTES é necessário porque um nó BigO contamina coefficient() direto (medido: c₀ lido da árvore crua devolve O(x^n)).
 * @return Result com o valor ou Error com falha estrutural.
 * @note Coeficiente zero omitido da árvore devolve AUSÊNCIA (nulo), mesma semântica de coefficient(); índice negativo é recusa nomeada. Em centro ≠ 0 o corpo é publicado já expandido na variável — leitura por potências da variável (pass-through).
 */
SYMMATH_API Result<Expression> series_coefficient(const SeriesData& data, long long k);

// [SER-SUM-slice] Fatia geométrica de somas infinitas: Σ_{k≥lower} a·r^k → forma fechada EXATA
// a/(1−r) CONDITIONALMENTE (|r|<1). CONTRATO DE HONESTIDADE (DEC-32): divergentes NUNCA viram
// número — |r|≥1 (incluindo as bordas r=±1: divergente / oscilante) saem como RefusedDivergent
// com value nulo; Abel/Cesàro é proibido sem declaração explícita. Famílias fora da estrutura
// a·r^k (harmônica, 1/n², n!, alternante geral...) saem como RefusedOutOfFamily — ausência
// nomeada, jamais valor plausível.
// SEMÂNTICA DE PUBLICAÇÃO (DEC-32, coerente com DEC-09/DEC-S2):
//   * r racional LITERAL decide-se por aritmética exata: |r|<1 provado ⇒ publica o valor exato
//     com conditions VAZIAS-provadas (nada a declarar — precedentes solve.cpp nonzero-literal);
//   * átomo livre em r OU em a (letra de DEC-32(ii)) exige hypothesis DECLARADA do chamador que
//     prove a convergência (par less(r,1) ∧ greater(r,−1): sandbox de |r|<1); a hipótese declarada
//     viaja em `conditions`. Sem declaração/insuficiente ⇒ AUSÊNCIA nomeada
//     (value nulo + FailureKind), nunca valor silencioso. Observação reportada ao QA no PACKAGE:
//     a convergência matematicamente depende só da razão; a letra da decisão cobre também o
//     coeficiente simbólico, e a implementação segue a letra (fail-closed).
// RAIO DA FAMÍLIA (UX-RAD parcial): nesta fatia a condição é |r|<1 sobre a RAZÃO literal/declarada;
// acessor público de raio de convergência segue no card SER-RAD separado (NÃO inclua aqui).
enum class SeriesSumStatus { ConvergedConditional, RefusedDivergent, RefusedOutOfFamily };

struct SeriesSumOutcome {
  Expression value;        // nulo = AUSÊNCIA nomeada (nunca um divergente disfarçado)
  SeriesSumStatus status = SeriesSumStatus::RefusedOutOfFamily;
  FailureKind failure = FailureKind::NotProven;   // E-01: default = prova não fechada (ver nota abaixo)
  Assumptions conditions;  // condições sob as quais o valor vale (viajam do chamador/prova)

  // Valor publicado exige failure == None: ConvergedConditional + NotProven (hipótese |r|<1
  // não declarada) é família condicional sem prova — NÃO é sucesso.
  SYMMATH_API bool resolved() const { return !value.is_null() && failure == FailureKind::None; }
};

/**
 * @details Soma Σ_{k≥lower} term(k) na fatia geométrica. `index` é o símbolo do somatório, `lower` sua base (default 0; inteira, teto local ±64 — fora disso reject/reject_overflow nomeados).
 * @return SeriesSumOutcome produzido pela operação.
 * @note Leitor ESTRUTURAL privado em series.cpp — não é um motor CAS genérico de somas.
 * MAPEAMENTOS DE AUSÊNCIA (todos com value nulo; nunca valor silencioso):
 * * hipóteses INSUFICIENTES para um ratio simbólico ⇒ status ConvergedConditional (a família é
 * condicional) + FailureKind::NotProven — a condição |r|<1 não foi estabelecida (E-01: candidato
 * existe, gate de verificação não fechou; distinto de fora-de-família, que segue NotSupported);
 * * razão LITERAL zero ⇒ RefusedOutOfFamily nomeada: 0⁰ fica indeterminado em k=lower quando
 * lower≤0, fora da fatia por construção;
 * * coeficiente literal ZERO ⇒ publica 0 COMVERGIDO mesmo com |r|≥1: todos os termos são
 * identicamente nulos, logo a convergência NÃO depende da razão (prova elementar direta).
 */
SYMMATH_API SeriesSumOutcome series_sum(const Expression& term, const Expression& index,
                                        const Expression& lower = number(0),
                                        const Assumptions& hypotheses = {});

/**
 * @details Alias de big_o: o termo de ordem O(termo)^ordem como nó FnKind::BigO (OrderTerm).
 * @return Result com o valor ou Error com falha estrutural.
 */
SYMMATH_API Result<Expression> order_term(const Expression& term, long long order);

/**
 * @details Expansão assintótica em torno de +∞ via substituição x = 1/u: expande em u em torno de 0 com series() existente e traduz de volta (u^k → x^{-k}), resíduo O((1/x)^order).
 * @return SeriesData produzido pela operação.
 * @note `expansion_point` sai positive_infinity(); fora da família que series() prova em u (ex.:
 * função sem valor exato em 0) ⇒ failure nomeado, expression nula — nunca palpite.
 */
SYMMATH_API SeriesData asymptotic_series(const Expression& expression, const Expression& variable,
                                         long long order);

/**
 * @details Série multivariável para POLINÔMIOS: truncamento por grau TOTAL < order via canon_polynomial (grau total é a noção de ordem multivariável).
 * @return SeriesData produzido pela operação.
 * @note Não-polino ⇒ failure nomeado. A forma publicada é o polinômio truncado SEM resíduo BigO de variável única (não existe variável única para o resíduo); `order` e `variable` (= variables.front()) viajam como metadados. Variáveis vazias ou ordem ≤ 0 ⇒ reject.
 */
SYMMATH_API SeriesData multivariate_series(const Expression& expression,
                                           const std::vector<Expression>& variables, long long order);

// --- Raio de convergência (P-C / SER-RAD, S20 caps 10-11) -------------------
/// Como o raio foi decidido. Append-only.
enum class RadiusDecision { None, RatioTest };

struct RadiusOfConvergenceResult {
  Expression radius;  // R; positive_infinity() = ∞; nulo = indeterminado (ausência nomeada)
  RadiusDecision decided_by = RadiusDecision::None;
  FailureKind failure = FailureKind::NotProven;   // E-01: default = prova não fechada
  Assumptions conditions;

  SYMMATH_API bool resolved() const { return !radius.is_null() && failure == FailureKind::None; }
};

/**
 * @details Raio R de Σ_{k≥0} a_k·(x−a)^k dado o COEFICIENTE a_k como expressão em `index` (ex.: 1/k!, k!, 2^k, 1/k^p, constante).
 * @return RadiusOfConvergenceResult produzido pela operação.
 * @note Decisão pelo teste da razão: L = lim_{k→∞} |a_{k+1}/a_k| ⇒ R = 1/L (L = 0 ⇒ ∞; L = ∞ ⇒ 0).
 * Famílias estruturais decididas sem o motor de limites: a_k constante ≠ 0 (R = 1),
 * c^k·polinômio(k) com c racional literal (R = 1/|c|), 1/k! (∞) e k! (0).
 * A fronteira |x−a| = R NÃO é decidida aqui — só o raio (ausência honesta).
 * `index` não-símbolo ou coeficiente nulo ⇒ reject. Sem prova ⇒ radius nulo +
 * failure nomeado, nunca palpite. `hypotheses` reservado: c simbólico hoje ⇒ unknown.
 */
SYMMATH_API RadiusOfConvergenceResult radius_of_convergence(const Expression& coefficient,
                                                            const Expression& index,
                                                            const Assumptions& hypotheses = {});

// --- Convergência unificada (L-SER-CONV / SER-RAD) ---------------------------
/// Veredito de series_convergence. Append-only.
enum class SeriesConvergenceVerdict { ConvergesAbsolutely, DivergesByTermTest, DivergesByComparison,
                                BoundaryUndecided, NotDecided };

struct ConvergenceReport {
  SeriesConvergenceVerdict verdict = SeriesConvergenceVerdict::NotDecided;
  Expression radius;                     // R (Extended ∞ quando certável); nulo fora de séries de potências
  const char* decided_by_name = "none";  // literal canônico da origem (ratio_test, integral_test, …)
  Assumptions conditions;                // hipóteses declaradas viajando (disciplina DEC-32)
  FailureKind failure = FailureKind::NotProven;   // E-01: default = veredito não provado

  /// True somente quando o veredito de convergência foi decidido e sem falha.
  SYMMATH_API bool proven() const {
    return verdict != SeriesConvergenceVerdict::NotDecided && failure == FailureKind::None;
  }
};

/**
 * @details Veredito unificado de convergência de Σ_{index} term com variável
 * de série `about_var`: séries de potências a_k·(about_var−a)^k decidem o raio
 * R pela razão (interior |x−a| < R; fronteira |x−a| = R não decidida —
 * ausência honesta); séries sem about_var delegam a convergence_analysis
 * (termo, integral/p-série, razão, raiz). Sem prova ⇒ NotDecided nomeado.
 * @param term termo geral (coeficiente em `index` e/ou fator de potência em `about_var`).
 * @param index índice da soma.
 * @param about_var variável da série de potências (x em (x−a)^k).
 * @return ConvergenceReport produzido pela operação.
 */
SYMMATH_API ConvergenceReport series_convergence(const Expression& term,
                                                 const Expression& index,
                                                 const Expression& about_var);

}  // namespace symmath
