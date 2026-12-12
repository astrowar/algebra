#include "symmath/linalg/solve.hpp"

namespace symmath {

const char* zero_kind_name(ZeroKind kind) {
  switch (kind) {
    case ZeroKind::Zero: return "zero";
    case ZeroKind::NonZero: return "non-zero";
    case ZeroKind::Unknown: return "unknown";
  }
  return "?";
}

ZeroKind default_zero_test(const Expression& value) {
  // Só literal decide. Símbolo exige prova, e prova vive em equivalent() — que hoje é igualdade
  // estrutural, logo devolve Unknown em vez de afirmar nonzero.
  if (!value.is_null() && value.type() == NodeType::Rational)
    return value.rational_value().is_zero() ? ZeroKind::Zero : ZeroKind::NonZero;
  return ZeroKind::Unknown;
}

const char* consistency_name(Consistency consistency) {
  switch (consistency) {
    case Consistency::Consistent: return "consistent";
    case Consistency::Inconsistent: return "inconsistent";
    case Consistency::Unknown: return "unknown";
  }
  return "?";
}

LinearSolution linear_solve(const Matrix&, const Vector&, const LinalgOptions&) {
  return LinearSolution{};
}

LUFactors lu_factor(const Matrix&, const LinalgOptions&) { return LUFactors{}; }

LinearSolution lu_solve(const LUFactors&, const Vector&) { return LinearSolution{}; }

RowReduceResult row_reduce(const Matrix&, const LinalgOptions&) { return RowReduceResult{}; }

LinearSystem coefficient_arrays(const std::vector<Expression>&, const std::vector<Expression>&) {
  return LinearSystem{};
}

const char* matrix_status_name(MatrixStatus status) {
  switch (status) {
    case MatrixStatus::Invertible: return "invertible";
    case MatrixStatus::ConditionallyInvertible: return "conditionally-invertible";
    case MatrixStatus::Singular: return "singular";
    case MatrixStatus::Unknown: return "unknown";
  }
  return "?";
}

InverseResult inverse(const Matrix&, const LinalgOptions&) { return InverseResult{}; }

DetResult determinant(const Matrix&, const LinalgOptions&) { return DetResult{}; }

}  // namespace symmath
