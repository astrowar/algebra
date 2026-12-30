// Geometria de vetores — implementacao. Ver include/symmath/linalg/vector_geometry.hpp para as
// decisoes de design. O fold Q-exato aqui segue o mesmo molde documentado em matrix.cpp
// ([ROAD-002/SYM-005]): canon_rat_* e a unica verdade aritmetica; nada redistribui produtos nem
// reescreve formas — normalizacao polinomial continua sendo papel do poly_canon/expand.
#include "symmath/linalg/vector_geometry.hpp"

#include "symmath/core/equivalence.hpp"   // equivalent — prova QᵀQ == I

#include <algorithm>
#include <optional>
#include <string>

#include "internal/rat_detail.hpp"
#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"   // canon_rat_* (aritmética Rational compartilhada)
#include "internal/sqrt_detail.hpp"  // detail::exact_sqrt — raiz perfeita é PROVA, nao palpite

namespace symmath {

namespace {

/**
 * @details Avalia uma árvore puramente racional (soma, produto, Pow inteira ou raiz perfeita) como racional exato.
 * @return Racional, ou nullopt se há folha não racional.
 */
std::optional<Rational> rational_tree_value(const Expression& expr) {
  if (expr.is_null()) return std::nullopt;
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expr.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expr.type().subtype)) {
        case NumericNodeType::Rational:
          return expr.rational_value();
        case NumericNodeType::Approximate:
          return std::nullopt;
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
        case AlgebraicNodeType::Add: {
          Rational total;
          if (ast_arg_count(expr) == 0) return std::nullopt;
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
            const auto value = rational_tree_value(ast_arg_at(expr, ast_arg_i));
            if (!value) return std::nullopt;
            total = canon_rat_add(total, *value);
          }
          return total;
        }
        case AlgebraicNodeType::Mul: {
          Rational product(1);
          if (ast_arg_count(expr) == 0) return std::nullopt;
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
            const auto value = rational_tree_value(ast_arg_at(expr, ast_arg_i));
            if (!value) return std::nullopt;
            product = canon_rat_mul(product, *value);
          }
          return product;
        }
        case AlgebraicNodeType::Pow: {
          if (ast_arg_count(expr) != 2u) return std::nullopt;
          const auto exponent = rational_tree_value(ast_arg_at(expr, 1));
          if (!exponent || !exponent->numerator().fits_long_long()) return std::nullopt;
          /* [POW-POW] (a^b)^c = a^(b*c) para a racional > 0 e b,c racionais:
           * colapsa a torre ANTES da avaliacao — (6^(1/2))^(-1) so vira racional
           * apos a segunda potencia; sem o colapso, norm/project_onto de vetores
           * normalizados (1/sqrt(n)) nao dobravam. */
          if (ast_arg_at(expr, 0).type() == identity_of(AlgebraicNodeType::Pow)) {
            const Expression inner = ast_arg_at(expr, 0);
            if (ast_arg_count(inner) == 2u && ast_arg_at(inner, 0).type() == identity_of(NumericNodeType::Rational) &&
                ast_arg_at(inner, 0).rational_value().sign() > 0) {
              const auto inner_exp = rational_tree_value(ast_arg_at(inner, 1));
              if (inner_exp) {
                const Rational merged = canon_rat_mul(*inner_exp, *exponent);
                return rational_tree_value(pow(ast_arg_at(inner, 0), canon_rat_expr(merged)));
              }
            }
          }
          const auto base = rational_tree_value(ast_arg_at(expr, 0));
          if (!base) return std::nullopt;
          if (!exponent->is_integer()) {
            /* expoente racional a/b (forma reduzida): base^a deve ser b-esima
             * potencia perfeita nos dois lados — senao, irracional (nullopt). */
            // REVIEW(defect)[confirmed]: rational_tree_value on pow(4, 1/10^40) -> exponent->denominator().to_long_long() traps/aborts, although only the numerator was checked with fits_long_long(); expected a denominator fits check returning nullopt.
            const long long b = exponent->denominator().to_long_long();
            if (b <= 0 || b > 64) return std::nullopt;
            const long long a = exponent->numerator().to_long_long();
            if (a < -64 || a > 64) return std::nullopt;
            const Integer num_pow = base->numerator().pow(static_cast<unsigned>(a < 0 ? -a : a));
            const Integer den_pow = base->denominator().pow(static_cast<unsigned>(a < 0 ? -a : a));
            // Dono único detail::integer_nth_root (R2/SC-40): b>=2 garantido aqui
            // (expoente não-inteiro tem denominador >= 2); budget cobre a busca binária.
            const auto num_root = detail::integer_nth_root(
                num_pow, static_cast<unsigned>(b),
                static_cast<long long>(num_pow.bit_length()) + 2);
            const auto den_root = detail::integer_nth_root(
                den_pow, static_cast<unsigned>(b),
                static_cast<long long>(den_pow.bit_length()) + 2);
            if (!num_root || !den_root) return std::nullopt;
            Rational root(*num_root, *den_root);
            if (a < 0) root = Rational(root.denominator(), root.numerator());
            return root;
          }
          const long long n = exponent->numerator().to_long_long();  /* caminho de expoente inteiro */
          /* Integer::pow preserva o sinal da base nativamente; expoente grande estoura o contrato
           * local — ausência honesta aqui é suficiente (o cap de workload vive na ilha numérica). */
          if (n < -64 || n > 64) return std::nullopt;
          const Integer powered = base->numerator().pow(static_cast<unsigned>(n < 0 ? -n : n));
          const Integer denominator = base->denominator().pow(static_cast<unsigned>(n < 0 ? -n : n));
          // REVIEW(defect)[confirmed]: rational_tree_value on pow(0, -1) (and pow(0, -1/2)) -> Rational with denominator 0 traps/aborts; expected nullopt for a zero base with a negative exponent.
          if (n < 0) return Rational(denominator, powered);   // 1/(b^|n|) com normalização de sinal
          return Rational(powered, denominator);
        }
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expr.type().subtype)) {
        case AtomicNodeType::Symbol:
          return std::nullopt;
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expr.type().subtype)) {
        case FunctionalNodeType::Fn:
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expr.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expr.type().subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(expr.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expr.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return std::nullopt;  // demais tipos: fora do domínio racional (nunca valor indeterminado)
}

/**
 * @details Testa se a base de uma potência tem sinal positivo provado.
 * @return true se racional > 0 ou Pow de base positiva.
 */
bool base_positive(const Expression& b) {
  if (b.type() == identity_of(NumericNodeType::Rational)) return b.rational_value().sign() > 0;
  if (b.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(b) == 2u)
    return base_positive(ast_arg_at(b, 0));
  return false;
}

/**
 * @details Multiplica dois fatores com fold racional e combinação de potências de mesma base positiva.
 * @return Produto dobrado.
 */
Expression fold_product(const Expression& left_factor, const Expression& right_factor) {
  const auto lv = rational_tree_value(left_factor);
  const auto rv = rational_tree_value(right_factor);
  if ((lv && lv->is_zero()) || (rv && rv->is_zero())) return number(0);
  /* [POW-COMBINE] achata os fatores dos dois lados e combina potencias de
   * MESMA base somando expoentes — (1/sqrt(2))*(1/sqrt(2)) vira 2^(-1) exato
   * e o colapso POW-POW de rational_tree_value avalia o quadrado. Sem isto,
   * dot/norm de vetores normalizados ficavam em forma crua e estouravam
   * text_capacity. Combinacao so quando a base e racional > 0 (potencias
   * racionais de base negativa sao ramos complexos — fora do escopo real). */
  {
    // Copias no stack: ponteiros para args() (temporario) morreriam ao fim do for
    // (UAF medido sob ASan em math_linalg).
    std::vector<Expression> flat;
    std::vector<Expression> stack{left_factor, right_factor};
    while (!stack.empty()) {
      const Expression f = stack.back();
      stack.pop_back();
      if (f.type() == identity_of(AlgebraicNodeType::Mul)) {
        for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(f); ++ast_arg_i) {
          const Expression g = ast_arg_at(f, ast_arg_i);
          stack.push_back(g);
        }
      } else {
        flat.push_back(f);
      }
    }
    bool combined = false;
    std::vector<Expression> out;
    for (const Expression& f : flat) {
      bool merged = false;
      if (f.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(f) == 2u && base_positive(ast_arg_at(f, 0))) {
        for (Expression& o : out) {
          if (o.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(o) == 2u &&
              expr_equal(ast_arg_at(o, 0), ast_arg_at(f, 0))) {
            o = pow(ast_arg_at(o, 0), add({ast_arg_at(o, 1), ast_arg_at(f, 1)}));
            merged = true;
            combined = true;
            break;
          }
        }
      }
      if (!merged) out.push_back(f);
    }
    if (combined) {
      const auto cv = rational_tree_value(make_mul(out));
      if (cv) return canon_rat_expr(*cv);
      return out.size() == 1u ? out.front() : make_mul(out);
    }
  }
  if (!lv && !rv) return make_mul({left_factor, right_factor});
  Rational coeff(1);
  if (lv) coeff = *lv;
  if (rv) coeff = canon_rat_mul(coeff, *rv);
  const bool folded_unit = coeff.is_one();
  /* [fold_product] coeficiente 1 some e fica o fator NÃO-racional: neste ramo é o
   * ESQUERDO (antes devolvia right_factor — fold_product(1/sqrt(2), 1) saía 1, o que
   * corrompia project_onto com pivô normalizado; correção simétrica do ramo abaixo). */
  if (!lv) return folded_unit ? left_factor : make_mul({left_factor, canon_rat_expr(coeff)});
  /* [fold_product] simétrico ao ramo acima: coeficiente 1 some e fica o fator
   * NÃO-racional (antes devolvia left_factor — fold_product(1, 1/sqrt(2)) saía
   * 1, o que corrompia project_onto com pivô normalizado). */
  if (!rv) return folded_unit ? right_factor : make_mul({canon_rat_expr(coeff), right_factor});
  return canon_rat_expr(coeff);
}

/**
 * @details Acumula uma soma com fold racional.
 * @return Acumulado.
 */
Expression accumulate_folded(const std::optional<Expression>& accumulator,
                             const Expression& term) {
  if (!accumulator) return term;   // sem termos ainda: ausência é optional, não Expression() nula
  const auto av = rational_tree_value(*accumulator);
  const auto tv = rational_tree_value(term);
  if (av && tv) return canon_rat_expr(canon_rat_add(*av, *tv));
  return add({*accumulator, term});
}

/**
 * @details Subtrai com fold racional.
 * @return Diferença.
 */
Expression combine_sub(Expression left_term, const Expression& right_term) {
  const auto lv = rational_tree_value(left_term);
  const auto rv = rational_tree_value(right_term);
  if (lv && rv) {
    const Rational sum = canon_rat_add(*lv, canon_rat_neg(*rv));
    return sum.is_zero() ? number(0) : canon_rat_expr(sum);
  }
  const auto rv_zero = rv && rv->is_zero();
  if (rv_zero) return left_term;
  const auto lv_zero = lv && lv->is_zero();
  if (lv_zero) return make_mul({number(-1), right_term});
  return add({left_term, make_mul({number(-1), right_term})});
}

/**
 * @details Divide com fold quando ambos os lados são racionais.
 * @return Quociente exato, 0 se numerador zero, ou mul(n, pow(d, -1)).
 * @note Denominador zero não chega aqui: o chamador decide o pivô.
 */
Expression fold_quotient(const Expression& numerator, const Expression& denominator) {
  const auto nv = rational_tree_value(numerator);
  const auto dv = rational_tree_value(denominator);
  // REVIEW(defect)[uncertain]: fold_quotient(0, 0) -> returns number(0) before checking a zero denominator, although 0/0 is undefined; expected the denominator-zero case to be refused, not annihilated by the numerator shortcut.
  if (nv && nv->is_zero()) return number(0);   // numerador zero PROVADO anula antes de qualquer forma
  if (nv && dv) {
    const Integer qn = nv->numerator() * dv->denominator();
    const Integer qd = dv->numerator() * nv->denominator();
    if (qn.is_zero()) return number(0);
    return canon_rat_expr(Rational(qn, qd));
  }
  return make_mul({numerator, pow(denominator, number(-1))});
}

/**
 * @details Calcula o produto interno com fold.
 * @return Produto interno.
 */
Expression folded_dot(const Vector& a, const Vector& b) {
  std::optional<Expression> acc;   // vazio = nenhum termo somado ainda (não Expression() nula)
  for (std::size_t i = 0; i < a.size(); ++i) {
    acc = accumulate_folded(acc, fold_product(a[i], b[i]));
  }
  // Antes: devolvia Expression() nula para vetores vazios, que vazava para
  // fold_quotient como numerador nulo e recusava em push_operand. Chamadores
  // conferem não-vazio; o zero vazio agora é explícito e inofensivo.
  return acc.value_or(number(0));
}

/**
 * @details Indica se ambos os vetores são não vazios e de mesmo tamanho.
 * @return true se não vazios e de mesmo tamanho.
 */
bool require_square_dim(const Vector& a, const Vector& b) {
  return !a.empty() && !b.empty() && a.size() == b.size();
}

}  // namespace

Result<Vector> cross(const Vector& a, const Vector& b) {
  if (a.size() != 3u || b.size() != 3u) {
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::CrossExigeExatamente3EntradasEmCadaVetor};
  }
  // (a2*b3 - a3*b2, a3*b1 - a1*b3, a1*b2 - a2*b1) — ordem determinística fixa, fold Q-exato.
  Vector value;
  value.reserve(3);
  value.push_back(combine_sub(fold_product(a[1], b[2]), fold_product(a[2], b[1])));
  value.push_back(combine_sub(fold_product(a[2], b[0]), fold_product(a[0], b[2])));
  value.push_back(combine_sub(fold_product(a[0], b[1]), fold_product(a[1], b[0])));
  return value;
}

Result<Expression> norm_sq(const Vector& v) {
  if (v.empty())
    return Error{FailureKind::InvalidArgument, FailureDetail::NormSqExigeAoMenosUmaCoordenada};
  return folded_dot(v, v);
}

Result<Expression> norm(const Vector& v) {
  const auto squared = norm_sq(v);
  if (!ok(squared)) return error_of(squared);
  const Expression squared_value = value_of(squared);
  const auto sq = rational_tree_value(squared_value);
  if (sq) {
    if (sq->is_zero()) return number(0);
    if (const std::optional<Rational> root = detail::exact_sqrt(*sq)) {
      return canon_rat_expr(*root);   // quadrada perfeita: DOBRA como prova exata
    }
  }
  return pow(squared_value, rational(1, 2));   // forma fechada exata; decimal jamais
}

AngleCosResult angle_cos(const Vector& a, const Vector& b) {
  AngleCosResult result;
  if (!require_square_dim(a, b)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::AngleCosDimensionMismatch;
    return result;
  }
  // Norma zero PROVADA impede o cosseno: recusa nomeada, jamais divisão muda. Símbolos seguem
  // a forma genérica dot/(‖a‖‖b‖) — identidade válida onde as normas não anulam.
  const ZeroKind za = default_zero_test(value_of(norm_sq(a)));
  const ZeroKind zb = default_zero_test(value_of(norm_sq(b)));
  if (za == ZeroKind::Zero || zb == ZeroKind::Zero) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::AngleCosZeroNorm;
    return result;
  }
  result.cos_theta =
      fold_quotient(folded_dot(a, b), fold_product(value_of(norm(a)), value_of(norm(b))));
  return result;
}

ProjectionResult project_onto(const Vector& v, const Vector& axis, const LinalgOptions& options) {
  ProjectionResult result;
  if (!require_square_dim(v, axis)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::ProjectOntoDimensionMismatch;
    return result;
  }
  const Expression pivot = value_of(norm_sq(axis));   // e·e — o divisor cuja decisão é CONTRATO, não palpite
// REVIEW(defect)[confirmed]: project_onto with LinalgOptions.zero_test == nullptr -> calling the empty std::function throws std::bad_function_call; expected a named refusal, as zero_test_disagrees_on_literals does in solve.cpp.
  const ZeroKind pz = options.zero_test(pivot);
// REVIEW(defect)[confirmed]: project_onto of (1, 2) onto (0, 0) with a zero_test returning Unknown for the provable literal 0 pivot -> publishes value {0, 0} with the false condition 0 != 0; expected refusal, because a literal zero pivot is provable without trusting the injected test.
  if (pz == ZeroKind::Zero) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::ProjectOntoZeroAxis;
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

Result<Vector> vector_add(const Vector& a, const Vector& b) {
  if (!require_square_dim(a, b))
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::VectorGeometryVetoresPrecisamTerAMesmaDimensaoPositiva};
  Vector value;
  value.reserve(a.size());
  for (std::size_t i = 0; i < a.size(); ++i) {
    value.push_back(accumulate_folded(std::optional<Expression>{a[i]}, b[i]));
  }
  return value;
}

Result<Vector> vector_sub(const Vector& a, const Vector& b) {
  if (!require_square_dim(a, b))
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::VectorGeometryVetoresPrecisamTerAMesmaDimensaoPositiva};
  Vector value;
  value.reserve(a.size());
  for (std::size_t i = 0; i < a.size(); ++i) {
    value.push_back(combine_sub(a[i], b[i]));
  }
  return value;
}

GramSchmidtResult gram_schmidt(const std::vector<Vector>& vecs, const LinalgOptions& options) {
  GramSchmidtResult result;
  if (vecs.empty()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GsEmptyInput;
    return result;
  }
  const std::size_t dim = vecs.front().size();
  if (dim == 0 || std::any_of(vecs.begin(), vecs.end(), [&](const Vector& v) { return v.size() != dim; })) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GsDimensionMismatch;
    return result;
  }
  // Ortogonalizar SEM normalizar: resíduos ficam em aritmética racional exata
  // (projeção por coeficientes dobrados); a normalização (única raiz por vetor)
  // acontece uma só vez no fim, sobre o vetor já ortogonal.
  std::vector<Vector> orthogonal;
  for (const Vector& input : vecs) {
    Vector w = input;
    for (const Vector& q : orthogonal) {
      const Expression denom = folded_dot(q, q);
      // REVIEW(defect)[likely]: gram_schmidt calls options.zero_test without a null check, as project_onto does; a null LinalgOptions.zero_test throws std::bad_function_call; expected a named refusal before the call.
      if (options.zero_test(denom) == ZeroKind::Zero) {
        result.failure = FailureKind::InvalidArgument;
        result.reason = FailureDetail::GsInputLinearlyDependent;
        return result;
      }
      const Expression coeff = fold_quotient(folded_dot(w, q), denom);
      for (std::size_t i = 0; i < w.size(); ++i)
        w[i] = combine_sub(w[i], fold_product(coeff, q[i]));
    }
    const auto sq = norm_sq(w);
    if (!ok(sq)) { result.failure = FailureKind::InvalidArgument; result.reason = FailureDetail::GsDimensionMismatch; return result; }
    const auto folded_sq = rational_tree_value(value_of(sq));
    if (options.zero_test(value_of(sq)) == ZeroKind::Zero ||
        (folded_sq && folded_sq->is_zero())) {
      // Resíduo zero PROVADO (inclusive com radicais dobrados, ex.: (1,2),(2,4)):
      // dependência linear — nunca normalizar vetor nulo.
      result.failure = FailureKind::InvalidArgument;
      result.reason = FailureDetail::GsInputLinearlyDependent;
      return result;
    }
    orthogonal.push_back(std::move(w));
  }
  std::vector<Vector> columns;
  for (const Vector& w : orthogonal) {
    const auto sq = norm_sq(w);
    if (!ok(sq)) { result.failure = FailureKind::InvalidArgument; result.reason = FailureDetail::GsDimensionMismatch; return result; }
    Vector q;
    if (const auto folded = rational_tree_value(value_of(sq))) {
      // 1/√(p/q) decomposto em bases INTEIRAS √q/√p (pow(p,-1/2)·pow(q,1/2)):
      // fold_product combina potências de mesma base e dobra o QᵀQ na verificação.
      const Expression root_num = make_pow(canon_rat_expr(Rational(folded->numerator(), Integer{1})), rational(-1, 2));
      const Expression root_den = make_pow(canon_rat_expr(Rational(folded->denominator(), Integer{1})), rational(1, 2));
      for (const Expression& component : w)
        q.push_back(fold_product(fold_product(component, root_den), root_num));
    } else {
      const auto n = norm(w);
      if (!ok(n)) { result.failure = FailureKind::InvalidArgument; result.reason = FailureDetail::GsDimensionMismatch; return result; }
      for (const Expression& component : w) q.push_back(fold_quotient(component, value_of(n)));
    }
    columns.push_back(std::move(q));
  }
  auto columns_to_matrix = [&](const std::vector<Vector>& cols) {
    std::vector<Vector> rows(dim);
    for (std::size_t row = 0; row < dim; ++row)
      for (const Vector& col : cols) rows[row].push_back(col[row]);
    return Matrix::from_rows(rows);
  };
  const auto q = columns_to_matrix(columns);
  if (!ok(q)) { result.failure = FailureKind::InvalidArgument; result.reason = FailureDetail::GsDimensionMismatch; return result; }
  result.q = value_of(q);
  const auto original = columns_to_matrix(vecs);
  if (!ok(original)) { result.failure = FailureKind::InvalidArgument; result.reason = FailureDetail::GsDimensionMismatch; return result; }
  result.original = value_of(original);
  const auto r = matmul(result.q.transpose(), result.original);
  if (ok(r)) result.r = value_of(r);
  // Verificação por folded_dot (combina potências de mesma base: (2^-1/2)^2 dobra
  // a 1/2) — matmul usa fold só-racional e deixaria o produto em forma crua.
  {
    bool verified = true;
    for (std::size_t row = 0; verified && row < columns.size(); ++row)
      for (std::size_t col = 0; verified && col < columns.size(); ++col) {
        const Expression entry = folded_dot(columns[row], columns[col]);
        const Rational expected(row == col ? 1 : 0);
        const auto folded = rational_tree_value(entry);
        verified = equivalent(entry, number(row == col ? 1 : 0)) ||
                   (folded && *folded == expected);
      }
    result.orthonormal_verified = verified;
  }
  return result;
}

}  // namespace symmath
