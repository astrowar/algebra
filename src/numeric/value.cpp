// Implementação dos tipos comuns do eixo numérico. Ver include/symmath/numeric/value.hpp.
//
// Política de n_value (D10/D29): só publica número quando a trajetória é EXATA e demonstrável
// (aritmética racional + potências inteiras + pontos notáveis unificados em num_detail). O que não
// reduz exatamente devolve ausência honesta (Approximation Unknown) — número sem rastreio é exatamente
// o que este módulo existe para impedir. A ilha double (approximate()/Numeric) nunca entra na
// trajetória exata; amostragens adaptativas vivem nos métodos de roots/integrate/etc.
#include "symmath/numeric/value.hpp"

#include "num_detail.hpp"
#include "internal/trace.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/trap.hpp"

namespace symmath {

namespace {

/**
 * @details Avalia a trajetória exata de uma expressão fechada em Q.
 * @return Valor racional exato, ou std::nullopt fora da aritmética exata.
 */
std::optional<Rational> exact_trajectory(const Expression& expression) {
  return num_detail::eval_exact(expression, Expression(), Rational(0));
}

/**
 * @details Avalia a trajetória real exata compartilhada por n_value e n_value_complex.
 * @return Valor racional exato, ou std::nullopt para expressão nula ou fora da aritmética exata.
 */
std::optional<Rational> exact_real_trajectory(const Expression& expression) {
  return expression.is_null() ? std::nullopt : exact_trajectory(expression);
}

}  // namespace

std::optional<Rational> trusted_value(const Approximation& approximation) {
  if (!approximation.trustworthy()) return std::nullopt;
  return std::optional<Rational>{approximation.value};
}

Result<Approximation> n_value(const Expression& expression, long long digits,
                              const Assumptions&) {
  if (digits <= 0)
    return Error{FailureKind::InvalidArgument, FailureDetail::NValueDigitosDeveSerPositivo};
  // Recusas nomeadas por espécie (NI-19): Apply/Piecewise têm canal próprio,
  // distinto da ausência genérica de trajetória exata.
  if (is_kind(expression.type(), FunctionalNodeType::Apply))
    return Error{FailureKind::NotSupported, FailureDetail::NValueApplyNotSupported};
  if (is_kind(expression.type(), StructuralNodeType::Piecewise))
    return Error{FailureKind::NotSupported, FailureDetail::NValuePiecewiseNotSupported};
  const auto exact = exact_real_trajectory(expression);
  // Canal de tracing (toggle de build): a trajetória exata vira passo auditável por valor.
  TRACE_STEP("numeric/exact_evaluation", expression,
             exact ? Expression(internal::trace_expression(*exact)) : Expression(),
             exact ? "trajetoria exata em Q (Rigorous)" : "ausencia honesta: fora da aritmetica exata");
  if (!exact)
    return Error{FailureKind::NotSupported, FailureDetail::NValueForaDaAritmeticaExata};
  return Approximation{*exact, Rational(0), BoundKind::Rigorous};
}

Result<ComplexApproximation> n_value_complex(const Expression& expression, long long digits,
                                     const Assumptions&) {
  if (digits <= 0)
    return Error{FailureKind::InvalidArgument, FailureDetail::NValueComplexDigitosDeveSerPositivo};
  // REVIEW(contract)[LIKELY]: n_value_complex on Apply/Piecewise -> falls through to the generic Q(i) absence, unlike n_value's named NValueApplyNotSupported/NValuePiecewiseNotSupported refusals; expected the same named refusals here or a documented distinction.
  // Caminho REAL primeiro: idêntico ao n_value (goldens bit-a-bit para trajetórias em Q).
  const auto real = exact_real_trajectory(expression);
  if (real)
    return ComplexApproximation{Approximation{*real, Rational(0), BoundKind::Rigorous},
                                Approximation{Rational(0), Rational(0), BoundKind::Rigorous}};
  // [P1-a] Trajetória gaussiana: só LITERAIS puros em Q(i) fecham (num_detail::eval_gauss sobre
  // a dona única gaussian_*); qualquer outra forma é AUSÊNCIA honesta — jamais aproximação
  // silenciosa nem descarte da parte imaginária (D29/[B2]; ausent ≠ palpite).
  const auto gauss = num_detail::eval_gauss(expression);
  TRACE_STEP("numeric/gauss_evaluation", expression,
             gauss ? Expression(complex_number(internal::trace_expression(gauss->real_part()),
                                               internal::trace_expression(gauss->imaginary_part())))
                   : Expression(),
             gauss ? "trajetoria exata em Q(i) (Rigorous erro 0)"
                   : "ausencia honesta: fora da aritmetica exata em Q(i)");
  if (!gauss)
    return Error{FailureKind::NotSupported, FailureDetail::NValueComplexForaDaAritmeticaExataEmQI};
  return ComplexApproximation{Approximation{gauss->real_part(), Rational(0), BoundKind::Rigorous},
                              Approximation{gauss->imaginary_part(), Rational(0), BoundKind::Rigorous}};
}

}  // namespace symmath