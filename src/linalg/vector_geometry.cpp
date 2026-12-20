// Geometria de vetores — implementacao. Ver include/symmath/linalg/vector_geometry.hpp para as
// decisoes de design. O fold Q-exato aqui segue o mesmo molde documentado em matrix.cpp
// ([ROAD-002/SYM-005]): canon_rat_* e a unica verdade aritmetica; nada redistribui produtos nem
// reescreve formas — normalizacao polinomial continua sendo papel do poly_canon/expand.
#include "symmath/linalg/vector_geometry.hpp"

#include <functional>
#include <optional>
#include <stdexcept>
#include <string>

#include "internal/ast_args.hpp"
#include "internal/expr_fold.hpp"  // folds Q-exatos (dona unica)
#include "internal/poly_canon.hpp"   // canon_rat_* (aritmética Rational compartilhada)
#include "internal/sqrt_detail.hpp"  // detail::exact_sqrt — raiz perfeita é PROVA, nao palpite

namespace symmath {

namespace {

// Leitura RACIONAL RECURSIVA: a gramática do REPL publica divisão como potências negativas
 // ('3/2' vira mul(3,pow(2,-1))), então o fold exige ler árvores PURAMENTE racionais (soma,
 // produto, potência inteira, troca-sinal por mul(-1,·)) como um único racional EXATO.
 // Qualquer folha não-racional ⇒ nullopt (composição estrutural honesta continua sendo o caminho).
// Aritmética 100% em canon_rat_*/Integer::pow: zero aproximação, zero palpite.
// Raiz inteira exata de ordem b: devolve r com r^b == n, ou nullopt (prova por
// quadratura; busca binaria sobre Integer, b limitado pelo chamador).
void require_square_dim(const Vector& a, const Vector& b) {
  if (a.empty() || b.empty() || a.size() != b.size()) {
    reject("vector geometry: vetores precisam ter a mesma dimensao positiva");
  }
}

}  // namespace

Vector cross(const Vector& a, const Vector& b) {
  if (a.size() != 3u || b.size() != 3u) {
    reject("cross: exige exatamente 3 entradas em cada vetor (dimensao errada e entrada invalida)");
  }
  // (a2*b3 - a3*b2, a3*b1 - a1*b3, a1*b2 - a2*b1) — ordem determinística fixa, fold Q-exato.
  Vector value;
  value.reserve(3);
  value.push_back(internal::combine_sub(internal::fold_product_deep(a[1], b[2]), internal::fold_product_deep(a[2], b[1])));
  value.push_back(internal::combine_sub(internal::fold_product_deep(a[2], b[0]), internal::fold_product_deep(a[0], b[2])));
  value.push_back(internal::combine_sub(internal::fold_product_deep(a[0], b[1]), internal::fold_product_deep(a[1], b[0])));
  return value;
}

Expression norm_sq(const Vector& v) {
  if (v.empty()) reject("norm_sq: exige ao menos uma coordenada");
  return internal::folded_dot(v, v);
}

Expression norm(const Vector& v) {
  const Expression squared = norm_sq(v);
  const auto sq = internal::rational_tree_value(squared);
  if (sq) {
    if (sq->is_zero()) return number(0);
    if (const std::optional<Rational> root = detail::exact_sqrt(*sq)) {
      return canon_rat_expr(*root);   // quadrada perfeita: DOBRA como prova exata
    }
  }
  return pow(squared, rational(1, 2));   // forma fechada exata; decimal jamais
}

AngleCosResult angle_cos(const Vector& a, const Vector& b) {
  AngleCosResult result;
  require_square_dim(a, b);
  // Norma zero PROVADA impede o cosseno: recusa nomeada, jamais divisão muda. Símbolos seguem
  // a forma genérica dot/(‖a‖‖b‖) — identidade válida onde as normas não anulam.
  const ZeroKind za = default_zero_test(norm_sq(a));
  const ZeroKind zb = default_zero_test(norm_sq(b));
  if (za == ZeroKind::Zero || zb == ZeroKind::Zero) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = "angle_cos_zero_norm";
    return result;
  }
  result.cos_theta = internal::fold_quotient(internal::folded_dot(a, b), internal::fold_product_deep(norm(a), norm(b)));
  return result;
}

ProjectionResult project_onto(const Vector& v, const Vector& axis, const LinalgOptions& options) {
  ProjectionResult result;
  require_square_dim(v, axis);
  const Expression pivot = norm_sq(axis);   // e·e — o divisor cuja decisão é CONTRATO, não palpite
  const ZeroKind pz = options.zero_test(pivot);
  if (pz == ZeroKind::Zero) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = "project_onto_zero_axis";
    return result;
  }
  const Expression coefficient = internal::fold_quotient(internal::folded_dot(v, axis), pivot);
  Vector value;
  value.reserve(axis.size());
  for (std::size_t i = 0; i < axis.size(); ++i) {
    value.push_back(internal::fold_product_deep(coefficient, axis[i]));
  }
  result.value = value;
  if (pz == ZeroKind::Unknown) {
    // Condição propagada (padrão ConditionallyInvertible de solve.hpp): o valor vale ONDE e·e ≠ 0.
    result.conditions = cond_not_equal(pivot, number(0));
  }
  return result;
}

Vector vector_add(const Vector& a, const Vector& b) {
  require_square_dim(a, b);
  Vector value;
  value.reserve(a.size());
  for (std::size_t i = 0; i < a.size(); ++i) {
    value.push_back(internal::accumulate_folded_deep(a[i], b[i]));
  }
  return value;
}

Vector vector_sub(const Vector& a, const Vector& b) {
  require_square_dim(a, b);
  Vector value;
  value.reserve(a.size());
  for (std::size_t i = 0; i < a.size(); ++i) {
    value.push_back(internal::combine_sub(a[i], b[i]));
  }
  return value;
}

}  // namespace symmath