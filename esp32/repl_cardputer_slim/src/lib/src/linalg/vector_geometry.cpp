// Geometria de vetores — implementacao. Ver include/symmath/linalg/vector_geometry.hpp para as
// decisoes de design. O fold Q-exato aqui segue o mesmo molde documentado em matrix.cpp
// ([ROAD-002/SYM-005]): canon_rat_* e a unica verdade aritmetica; nada redistribui produtos nem
// reescreve formas — normalizacao polinomial continua sendo papel do poly_canon/expand.
#include "symmath/linalg/vector_geometry.hpp"

#include <optional>
#include <stdexcept>
#include <string>

#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"   // canon_rat_* (aritmética Rational compartilhada)
#include "internal/sqrt_detail.hpp"  // detail::exact_sqrt — raiz perfeita é PROVA, nao palpite

namespace symmath {

namespace {

// Leitura RACIONAL RECURSIVA: a gramática do REPL publica divisão como potências negativas
 // ('3/2' vira mul(3,pow(2,-1))), então o fold exige ler árvores PURAMENTE racionais (soma,
 // produto, potência inteira, troca-sinal por mul(-1,·)) como um único racional EXATO.
 // Qualquer folha não-racional ⇒ nullopt (composição estrutural honesta continua sendo o caminho).
// Aritmética 100% em canon_rat_*/Integer::pow: zero aproximação, zero palpite.
std::optional<Rational> rational_tree_value(const Expression& expr) {
  if (expr.is_null()) return std::nullopt;
  switch (expr.type()) {
    case NodeType::Rational:
      return expr.rational_value();
    case NodeType::Add: {
      Rational total;
      const auto terms = expr.args();
      if (terms.empty()) return std::nullopt;
      for (const Expression& term : terms) {
        const auto value = rational_tree_value(term);
        if (!value) return std::nullopt;
        total = canon_rat_add(total, *value);
      }
      return total;
    }
    case NodeType::Mul: {
      Rational product(1);
      const auto factors = expr.args();
      if (factors.empty()) return std::nullopt;
      for (const Expression& factor : factors) {
        const auto value = rational_tree_value(factor);
        if (!value) return std::nullopt;
        product = canon_rat_mul(product, *value);
      }
      return product;
    }
    case NodeType::Pow: {
      const auto args = expr.args();
      if (args.size() != 2u) return std::nullopt;
      const auto base = rational_tree_value(args[0]);
      const auto exponent = rational_tree_value(args[1]);
      if (!base || !exponent || !exponent->is_integer() ||
          !exponent->numerator().fits_long_long()) {
        return std::nullopt;
      }
      const long long n = exponent->numerator().to_long_long();
      /* Integer::pow preserva o sinal da base nativamente; expoente grande estoura o contrato
       * local — ausência honesta aqui é suficiente (o cap de workload vive na ilha numérica). */
      if (n < -64 || n > 64) return std::nullopt;
      const Integer powered = base->numerator().pow(static_cast<unsigned>(n < 0 ? -n : n));
      const Integer denominator = base->denominator().pow(static_cast<unsigned>(n < 0 ? -n : n));
      if (n < 0) return Rational(denominator, powered);   // 1/(b^|n|) com normalização de sinal
      return Rational(powered, denominator);
    }
    default:
      return std::nullopt;
  }
}

// Troca de sinal de um racional (molde de rat_neg em src/core/equivalence.cpp).
Rational rat_neg(const Rational& a) { return Rational(-a.numerator(), a.denominator()); }

// Produto binário com fold: lado zero anula, lado um desaparece, dois racionais combinam EXATOS
// (mesmo molde de fold_product em matrix.cpp).
Expression fold_product(const Expression& left_factor, const Expression& right_factor) {
  const auto lv = rational_tree_value(left_factor);
  const auto rv = rational_tree_value(right_factor);
  if ((lv && lv->is_zero()) || (rv && rv->is_zero())) return number(0);
  if (!lv && !rv) return make_mul({left_factor, right_factor});
  Rational coeff(1);
  if (lv) coeff = *lv;
  if (rv) coeff = canon_rat_mul(coeff, *rv);
  const bool folded_unit = coeff.is_one();
  if (!lv) return folded_unit ? right_factor : make_mul({left_factor, canon_rat_expr(coeff)});
  if (!rv) return folded_unit ? left_factor : make_mul({canon_rat_expr(coeff), right_factor});
  return canon_rat_expr(coeff);
}

// Soma com fold: racionais acumulam EXATOS; resto permanece composição estrutural.
Expression accumulate_folded(Expression accumulator, const Expression& term) {
  if (accumulator.is_null()) return term;
  const auto av = rational_tree_value(accumulator);
  const auto tv = rational_tree_value(term);
  if (av && tv) return canon_rat_expr(canon_rat_add(*av, *tv));
  return add({accumulator, term});
}

// Subtração com fold: termos racionais combinam por soma do troca-sinal exato; zero cai em 0.
Expression combine_sub(Expression left_term, const Expression& right_term) {
  const auto lv = rational_tree_value(left_term);
  const auto rv = rational_tree_value(right_term);
  if (lv && rv) {
    const Rational sum = canon_rat_add(*lv, rat_neg(*rv));
    return sum.is_zero() ? number(0) : canon_rat_expr(sum);
  }
  const auto rv_zero = rv && rv->is_zero();
  if (rv_zero) return left_term;
  const auto lv_zero = lv && lv->is_zero();
  if (lv_zero) return make_mul({number(-1), right_term});
  return add({left_term, make_mul({number(-1), right_term})});
}

// Divisão com fold para os dois lados racionais (Quociente EXATO por aritmética de Integer:
// n1/d2 ÷ (d1/n2) = (n1·d2)/(d1·n2); Rational normaliza sinal internamente). Zero no numerador
// cai em number(0); denominador zero aqui NAO chega (o chamador decide o pivô antes).
Expression fold_quotient(const Expression& numerator, const Expression& denominator) {
  const auto nv = rational_tree_value(numerator);
  const auto dv = rational_tree_value(denominator);
  if (nv && nv->is_zero()) return number(0);   // numerador zero PROVADO anula antes de qualquer forma
  if (nv && dv) {
    const Integer qn = nv->numerator() * dv->denominator();
    const Integer qd = dv->numerator() * nv->denominator();
    if (qn.is_zero()) return number(0);
    return canon_rat_expr(Rational(qn, qd));
  }
  return make_mul({numerator, pow(denominator, number(-1))});
}

// Produto interno com fold (o dot público de matrix.hpp publica composição pura; aqui o consumo
// é interno da geometria e exige o fold que os pins do gabarito medem).
Expression folded_dot(const Vector& a, const Vector& b) {
  Expression acc;
  for (std::size_t i = 0; i < a.size(); ++i) {
    acc = accumulate_folded(acc, fold_product(a[i], b[i]));
  }
  return acc;
}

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
  value.push_back(combine_sub(fold_product(a[1], b[2]), fold_product(a[2], b[1])));
  value.push_back(combine_sub(fold_product(a[2], b[0]), fold_product(a[0], b[2])));
  value.push_back(combine_sub(fold_product(a[0], b[1]), fold_product(a[1], b[0])));
  return value;
}

Expression norm_sq(const Vector& v) {
  if (v.empty()) reject("norm_sq: exige ao menos uma coordenada");
  return folded_dot(v, v);
}

Expression norm(const Vector& v) {
  const Expression squared = norm_sq(v);
  const auto sq = rational_tree_value(squared);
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
  result.cos_theta = fold_quotient(folded_dot(a, b), fold_product(norm(a), norm(b)));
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
  const Expression coefficient = fold_quotient(folded_dot(v, axis), pivot);
  Vector value;
  value.reserve(axis.size());
  for (std::size_t i = 0; i < axis.size(); ++i) {
    value.push_back(fold_product(coefficient, axis[i]));
  }
  result.value = value;
  if (pz == ZeroKind::Unknown) {
    // Condição propagada (padrão ConditionallyInvertible de solve.hpp): o valor vale ONDE e·e ≠ 0.
    result.conditions = cond_not_equal(pivot, number(0));
  }
  return result;
}

}  // namespace symmath