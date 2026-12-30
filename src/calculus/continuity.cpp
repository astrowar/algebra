// Continuidade em ponto — implementacao. Ver include/symmath/calculus/continuity.hpp.
#include "symmath/calculus/continuity.hpp"

#include "calc_detail.hpp"                  // fold_exact: dobra das formas publicadas
#include "internal/ast_args.hpp"            // ast_arg_at/count (varredura de Log no residuo)
#include "internal/atom_intern.hpp"          // atom_intern/canon_atom_key -> AtomId (mesmo transporte de rational_shape)
#include "internal/poly_canon.hpp"           // CanonPoly/CanonBudget/canon_is_zero (aritmetica canonica unica)
#include "limit_detail.hpp"                  // split_rat: decomposicao num/den canonica
#include "symmath/algebra/structural.hpp"   // substitute: f(a) nasce da face pública existente
#include "symmath/calculus/differentiate.hpp"  // differentiate(..., ordem): escada de polos do residuo
#include "symmath/core/equivalence.hpp"     // igualdade de valores sob prova (canonização real)
#include "symmath/solver/solve.hpp"         // solve_one: raizes do denominador (dominio Complex)
#include "symmath/algebra/simplify.hpp"   // full_simplify: cancelamento de (x-point)^m * f

namespace symmath {

namespace {

/**
 * @details Indica se o valor é um infinito estendido (+∞ ou −∞), e não nulo, finito ou de outro tipo.
 * @param value valor examinado
 * @return True somente para Extended PosInfinity/NegInfinity.
 */
bool is_infinite_extended_value(const Expression& value) {
  if (value.is_null()) return false;
  if (value.type() != identity_of(NumericNodeType::Extended)) return false;
  const auto kind = extended_kind_of(value);
  return kind == ExtendedKind::PosInfinity || kind == ExtendedKind::NegInfinity;
}

/**
 * @details Coincidência entre dois valores publicados: estrutura primeiro (barato e determinístico), canonização a jusante quando estrutural não fecha (mesma disciplina de equivalent()).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool values_equal(const Expression& left, const Expression& right) {
  if (left.is_null() || right.is_null()) return false;
  if (left == right) return true;
  return equivalent(left, right);
}

}  // namespace

ContinuityClass classify_from_sides(const Expression& from_below_value,
                                    const Expression& from_above_value,
                                    const Expression& value_at_point) {
  // Um lateral sem medição pública ⇒ metade da prova: nada classifica (ausencia != palpite).
  // Vale inclusive contra o polo: +∞ de UM lado só, sem o outro medido, não fecha o veredicto.
  if (from_below_value.is_null() || from_above_value.is_null()) {
    return ContinuityClass::Undetermined;
  }
  // Ambos medidos e algum em ±∞ ⇒ polo (Infinita), qualquer que seja o sinal do outro lado.
  if (is_infinite_extended_value(from_below_value) || is_infinite_extended_value(from_above_value)) {
    return ContinuityClass::Infinite;
  }
  if (!values_equal(from_below_value, from_above_value)) {
    return ContinuityClass::Jump;   // laterais existem e diferem
  }
  // Laterais coincidem: continua ⇔ f(a) existe E coincide; caso contrário é buraco/removível
  // (f(a) ausente ou divergente do limite — redefinível em um ponto).
  if (!value_at_point.is_null() && values_equal(value_at_point, from_below_value)) {
    return ContinuityClass::Continuous;
  }
  return ContinuityClass::Removable;
}

ContinuityClass classify_from_sides(const LimitResult& from_below,
                                    const LimitResult& from_above,
                                    const Expression& value_at_point) {
  // Oscilação HONESTA: ambos os laterais Bounded COM faixa de acumulação provada.
  // Bounded sem faixa, ou Bounded de um lado só, não prova oscilação — cai na forma por
  // valores (sem Exists ⇒ lateral nulo ⇒ Undetermined), nunca em palpite.
  if (from_below.status == LimitStatus::Bounded && from_above.status == LimitStatus::Bounded &&
      from_below.accum_bounds.has_value() && from_above.accum_bounds.has_value()) {
    return ContinuityClass::Oscillatory;
  }
  const std::optional<Expression> below_publication =
      from_below.status == LimitStatus::Exists ? std::optional<Expression>{from_below.value}
                                               : std::nullopt;
  const std::optional<Expression> above_publication =
      from_above.status == LimitStatus::Exists ? std::optional<Expression>{from_above.value}
                                               : std::nullopt;
  return classify_from_sides(below_publication.value_or(Expression()),
                             above_publication.value_or(Expression()), value_at_point);
}

ContinuityReport classify_continuity_at(const Expression& f, const Expression& variable,
                                        const Expression& point) {
  ContinuityReport report;
  if (f.is_null() || variable.is_null() || point.is_null()) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = FailureDetail::ContinuityNullOperand;
    return report;
  }
  Direction below_dir;
  below_dir.kind = DirectionKind::FromBelow;
  Direction above_dir;
  above_dir.kind = DirectionKind::FromAbove;
  report.from_below = limit(f, limit_point(variable, point, below_dir));
  report.from_above = limit(f, limit_point(variable, point, above_dir));
  if (report.from_below.failure != FailureKind::None) {
    report.failure = report.from_below.failure;
    return report;
  }
  if (report.from_above.failure != FailureKind::None) {
    report.failure = report.from_above.failure;
    return report;
  }
  // Valor no ponto: substitute + n_evaluate (avaliação local honesta; indeterminados ficam NULOS).
  const Expression substituted = substitute(f, variable, point);
  report.value_at_point = substituted.is_null() ? Expression() : n_evaluate(substituted);
  // Limite comum quando os dois laterais foram medidos com Exists e coincidem.
  if (report.from_below.status == LimitStatus::Exists &&
      report.from_above.status == LimitStatus::Exists &&
      !report.from_below.value.is_null() && !report.from_above.value.is_null() &&
      values_equal(report.from_below.value, report.from_above.value)) {
    report.limit_value = report.from_below.value;
  }
  // Status-aware: Bounded com faixa provada nos dois lados ⇒ Oscillatory (antes, a
  // publicação por valores apagava o Bounded e o caso caía em Undetermined).
  report.kind = classify_from_sides(report.from_below, report.from_above, report.value_at_point);
  return report;
}

// --- Singularidades [C-F19] ---------------------------------------------------
SingularitiesReport singularities(const Expression& f, const Expression& variable) {
  SingularitiesReport report;
  if (f.is_null() || variable.is_null()) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = FailureDetail::SingularitiesNullOperand;
    return report;
  }
  CanonBudget budget{65536};
  const auto parts = limit_detail::split_rat(f, variable, budget);
  if (!parts) {
    report.failure = FailureKind::NotSupported;
    report.reason = FailureDetail::SingularitiesNotRational;
    return report;
  }
  if (canon_is_zero(parts->den)) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = FailureDetail::SingularitiesDenominatorZero;
    return report;
  }
  const auto var_key = canon_atom_key(variable, budget);
  if (!var_key) {
    report.failure = FailureKind::NotSupported;
    report.reason = FailureDetail::SingularitiesNotRational;
    return report;
  }
  const AtomId var_atom = atom_intern(*var_key);
  // Denominador CanonPoly -> Expression (monomios unicos da variavel; outro
  // atomo seria fora da familia univariada, embora split_rat ja a garanta).
  std::vector<Expression> terms;
  for (const auto& entry : parts->den) {
    Expression term = canon_rat_expr(entry.second);
    if (!entry.first.empty()) {
      if (entry.first.size() != 1 || entry.first.front().first != var_atom) {
        report.failure = FailureKind::NotSupported;
        report.reason = FailureDetail::SingularitiesNotRational;
        return report;
      }
      const auto exponent = entry.first.front().second;
      if (exponent != 1) term = make_mul({term, pow(variable, number(static_cast<long long>(exponent)))});
      else term = make_mul({term, variable});
    }
    terms.push_back(term);
  }
  if (terms.empty()) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = FailureDetail::SingularitiesDenominatorZero;
    return report;
  }
  const Expression denominator = terms.size() == 1 ? terms.front() : make_add(terms);
  if (auto constant = denominator.try_rational(); constant && !constant->is_zero()) {
    report.complete = true;  // denominador constante nao nula: nenhuma singularidade
    return report;
  }
  SolveOptions options;
  options.mode = SolveMode::Complete;
  options.domain = SolveDomain::Complex;
  options.closed_form = ClosedFormPolicy::Auto;
  const SolutionSet solved = solve_one({cond_equal(denominator, number(0))}, variable, {}, options);
  for (const auto& solution : solved.solutions)
    for (const Replacement& repl : solution) {
      if (!repl.to.is_null() && expr_equal(repl.from, variable)) {
        bool duplicate = false;
        for (const Expression& seen : report.points) duplicate = duplicate || expr_equal(seen, repl.to);
        if (!duplicate) report.points.push_back(repl.to);
      }
    }
  report.complete = solved.status == SolveStatus::Complete && solved.failure == FailureKind::None;
  if (!report.complete) {
    report.failure = solved.failure != FailureKind::None ? solved.failure : FailureKind::NotSupported;
    report.reason = FailureDetail::SingularitiesSolvePartial;
  }
  return report;
}

// --- Residuos [C-F20] ---------------------------------------------------------
namespace {
/// True quando a árvore contém algum nó Fn(Log) (resíduo com log é recusado).
bool contains_log_fn_node(const Expression& expression) {
  if (expression.is_null()) return false;
  if (expression.type() == identity_of(FunctionalNodeType::Fn) &&
      expression.fn_kind() == FnKind::Log)
    return true;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
    if (contains_log_fn_node(ast_arg_at(expression, i))) return true;
  return false;
}
}  // namespace

ResidueResult residue(const Expression& f, const Expression& variable, const Expression& point) {
  ResidueResult result;
  if (f.is_null() || variable.is_null() || point.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::ResidueNullOperand;
    return result;
  }
  if (contains_log_fn_node(f)) {
    result.failure = FailureKind::NotSupported;
    result.reason = FailureDetail::ResidueLogNotMeromorphic;
    return result;
  }
  constexpr unsigned kPoleCap = 4;
  const Expression offset = calc_detail::fold_exact(make_add({variable, make_mul({number(-1), point})}));
  for (unsigned order = 1; order <= kPoleCap; ++order) {
    Expression scaled = calc_detail::fold_exact(make_mul({pow(offset, number(static_cast<long long>(order))), f}));
    // Cancelamento antes de derivar/limitar: sem ele, x^2 * (x^2(x+1))^-1
    // chega cru ao motor de limites, que nao cancela 2/x - 2/x (medido:
    // publicava 0 em vez de -1). full_simplify e identidade provada pela
    // casa; nulo => mantem a forma crua (conservador).
    if (const Expression simplified = full_simplify(scaled); !simplified.is_null())
      scaled = simplified;
    if (order > 1) {
      const Result<Expression> derived = differentiate(scaled, variable, static_cast<long long>(order - 1));
      if (!ok(derived)) {
        result.failure = FailureKind::NotSupported;
        result.reason = FailureDetail::ResidueDerivativeUnavailable;
        return result;
      }
      scaled = value_of(derived);
    }
    const LimitResult lim = limit(scaled, limit_point(variable, point));
    if (lim.status == LimitStatus::Exists && !lim.value.is_null()) {
      // REVIEW(defect)[LIKELY]: if lim.value is Extended Indeterminate, the code below publishes it as the residue instead of climbing the pole ladder.
      // Indeterminate means the scaled limit is not a finite value; continue/refuse rather than return it.
      // Infinito estendido em qualquer forma (+/-inf OU complex_infinity de
      // polo impar bilateral, C-F01): divergente, sobe a escada de polos.
      if (lim.value.type() == identity_of(NumericNodeType::Extended) &&
          extended_kind_of(lim.value) != ExtendedKind::Indeterminate)
        continue;
      Expression value = lim.value;
      if (order > 1) {
        long long factorial = 1;
        for (unsigned k = 2; k <= order - 1; ++k) factorial *= static_cast<long long>(k);
        value = calc_detail::fold_exact(make_mul({value, rational(1, factorial)}));
      }
      result.value = value;
      result.failure = FailureKind::None;
      // Limite 0 em m=1: (x-point)*f -> 0 prova ausencia de polo (ordem 0).
      result.pole_order = (order == 1 && value.try_rational().value_or(Rational{1}).is_zero()) ? 0 : order;
      return result;
    }
    if (lim.status == LimitStatus::DoesNotExist) continue;  // diverge: ordem maior
    result.failure = lim.failure != FailureKind::None ? lim.failure : FailureKind::NotSupported;
    result.reason = FailureDetail::ResidueLimitUnknown;
    return result;
  }
  result.failure = FailureKind::NotSupported;
  result.reason = FailureDetail::ResiduePoleOrderAboveCap;
  return result;
}

}  // namespace symmath