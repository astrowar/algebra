// calc_detail.cpp — implementação dos helpers privados do módulo calculus-integral-series.
// Ver o header para o contrato; resumo: substituição estrutural, dobra EXATA, verificação por
// derivação pública e leitura de forma afim via poly_canon compartilhado.
#include "internal/ast_args.hpp"
#include "calc_detail.hpp"

#include "integ_radical.hpp"
#include "integ_trigpow.hpp"
#include "internal/node_build.hpp"
#include "internal/notable_angles.hpp"
#include "internal/poly_canon.hpp"
#include "internal/special_values.hpp"   // pi_scaled (versão única)
#include "numeric/num_detail.hpp"

#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/core/format.hpp"
#include "symmath/core/trap.hpp"
#include <algorithm>

#include <map>
#include <vector>

namespace symmath {
namespace calc_detail {
// Declaracoes locais (uso so neste TU; removidas do header de detalhe).
Expression combine_same_base_powers(const Expression& expression);


// O núcleo de dobra exata (fold_exact/fold_sum/fold_product/fold_pow, subst_var, eval_at,
// scale_by, merge_same_base_powers, normalize_container, free_of) vive em
// src/algebra/arith_fold.cpp (módulo de aritmética); este arquivo guarda só os helpers
// específicos do calculus (verificação por derivação, forma afim, provador de radicais).
bool band_declared(const Expression& ratio, const Assumptions& hypotheses) {
  bool below_one = false;
  bool above_minus_one = false;
  for (const Assumption& item : hypotheses.items()) {
    if (item.kind == PredicateKind::Less && expr_equal(item.lhs, ratio) &&
        expr_equal(item.rhs, number(1)))
      below_one = true;
    if (item.kind == PredicateKind::Greater && expr_equal(item.lhs, ratio) &&
        expr_equal(item.rhs, number(-1)))
      above_minus_one = true;
  }
  return below_one && above_minus_one;
}

// Normalizador de PROVA (não-canônico): combina potências da MESMA base somando os
// expoentes — b^e1·b^e2 → b^(e1+e2) e (b^e)^m → b^(e·m) para m inteiro. Sob a convenção
// log-principal da casa (pow(b,z) = exp(z·ln b)) a soma de expoentes vale sem restrição de
// ramo (soma de exponenciais); a torre só colapsa com expoente externo inteiro (produto
// iterado). expand()/fold_exact só combinam expoentes INTEIROS (medido: x^(I+1)·x^(-1) ficava
// sem dobrar e o oráculo rejeitava primitivas corretas de x^p). Prova-side apenas: o
// contrato público de expand permanece intacto.
Expression combine_same_base_powers(const Expression& expression) {
  if (expression.is_null()) return expression;
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expression.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add: {
          std::vector<Expression> arguments;
          for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
            arguments.push_back(combine_same_base_powers(ast_arg_at(expression, i)));
          // rebuild_node preserva o payload do nó-fonte (fn_kind de Fn etc.) — rebuild() o perderia.
          return Expression(rebuild_node(expression, arguments, "combine_same_base_powers"));
        }
        case AlgebraicNodeType::Pow:
          if (ast_arg_count(expression) == 2) {
            // Torre (b^e)^m com m inteiro: colapsa antes da varredura de fatores.
            const Expression base = combine_same_base_powers(ast_arg_at(expression, 0));
            const Expression exponent = combine_same_base_powers(ast_arg_at(expression, 1));
            if (base.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(base) == 2) {
              if (const auto m = exponent.try_rational(); m && m->is_integer()) {
                const Expression merged = fold_exact(
                    make_mul({ast_arg_at(base, 1), number(m->numerator().to_long_long())}));
                if (!merged.is_null())
                  return combine_same_base_powers(make_pow(ast_arg_at(base, 0), merged));
              }
            }
            return make_pow(base, exponent);
          }
          return expression;
        case AlgebraicNodeType::Mul: break;
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: return expression;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn: {
          std::vector<Expression> arguments;
          for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
            arguments.push_back(combine_same_base_powers(ast_arg_at(expression, i)));
          // rebuild_node preserva o payload do nó-fonte (fn_kind de Fn etc.) — rebuild() o perderia.
          return Expression(rebuild_node(expression, arguments, "combine_same_base_powers"));
        }
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: return expression;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Complex:
        case NumericNodeType::Approximate:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: return expression;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expression.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: return expression;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expression.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: return expression;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expression.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: return expression;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expression.type().subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: return expression;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(expression.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: return expression;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expression.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: return expression;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: return expression;
  }
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  std::vector<Expression> bases;
  std::vector<Expression> exponents;
  std::vector<Expression> plain;
  for (const Expression& factor : factors) {
    const Expression normalized = combine_same_base_powers(factor);
    Expression base;
    Expression exponent;
    if (normalized.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(normalized) == 2) {
      base = ast_arg_at(normalized, 0);
      exponent = ast_arg_at(normalized, 1);
    } else {
      // Fator nu vale como expoente 1 (b·b^e → b^(e+1)); o fold_exact final simplifica
      // b^1 → b quando o grupo não funde com nada.
      base = normalized;
      exponent = number(1);
    }
    std::size_t slot = 0;
    while (slot < bases.size() && !expr_equal(bases[slot], base)) ++slot;
    if (slot == bases.size()) {
      bases.push_back(base);
      exponents.push_back(exponent);
    } else {
      const Expression merged = fold_exact(make_add({exponents[slot], exponent}));
      if (!merged.is_null()) exponents[slot] = merged;
      else plain.push_back(normalized);
    }
  }
  std::vector<Expression> result = plain;
  for (std::size_t i = 0; i < bases.size(); ++i) {
    if (expr_equal(exponents[i], number(0))) continue;   // b^0 = 1: some do produto
    result.push_back(make_pow(bases[i], exponents[i]));
  }
  if (result.empty()) return number(1);
  if (result.size() == 1) return result.front();
  return fold_exact(make_mul(result));
}

/**
 * @details Expansão que desce em argumentos de Fn (só para o oráculo): expand/expand_all tratam exp(...) como átomo — e^{−(x²+y²)} só colapsa quando o expoente aninhado é distribuído.
 * @return Expression produzido pela operação.
 */
Expression expand_fn_args(const Expression& expr) {
  if (ast_arg_count(expr) == 0) return expand_all(expr);
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    Expression child = expand_fn_args(ast_arg_at(expr, i));
    changed = changed || !expr_equal(child, ast_arg_at(expr, i));
    children.push_back(child);
  }
  const Expression rebuilt = changed ? Expression(rebuild_node(expr, children, "oracle_expand"))
                                     : expr;
  return expand_all(rebuilt);
}

/**
 * @details Ordem canônica de filhos Add (só para a comparação do oráculo): `fold_exact` preserva a ordem de encontro — exp(−x²−y²) chega como add(−y², −x²) num lado e add(−x², −y²) no outro, e expr_equal é sensível a ordem.
 * @return Expression produzido pela operação.
 * @note Ordenar recursivamente por format() (determinístico) fecha a lacuna sem tocar o contrato público de expand/fold (prova-side, como as outras pernas).
 */
Expression sort_add_children(const Expression& expr) {
  if (ast_arg_count(expr) == 0) return expr;
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    Expression child = sort_add_children(ast_arg_at(expr, i));
    changed = changed || !expr_equal(child, ast_arg_at(expr, i));
    children.push_back(child);
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Add)) {
    std::stable_sort(children.begin(), children.end(),
                     [](const Expression& a, const Expression& b) {
                       return format(a) < format(b);
                     });
    changed = true;   // reconstruir sempre: a ordenação pode ter permutado
  }
  return changed ? Expression(rebuild_node(expr, children, "oracle_sort")) : expr;
}

namespace {

/**
 * @details Coleta as bases de todos os nós Abs da primitiva (deduplicadas por igualdade estrutural,
 * em ordem pré-ordem: o próprio nó antes dos filhos, filhos em ordem de índice).
 * @param node nó examinado.
 * @return Bases coletadas, sem repetidas.
 */
std::vector<Expression> collect_abs_fn_bases(const Expression& node) {
  std::vector<Expression> bases;
  if (node.is_null()) return bases;
  if (node.type() == identity_of(FunctionalNodeType::Fn) && node.fn_kind() == FnKind::Abs &&
      ast_arg_count(node) == 1) {
    const Expression base = ast_arg_at(node, 0);
    bool seen = false;
    for (const Expression& existing : bases) seen = seen || expr_equal(existing, base);
    if (!seen) bases.push_back(base);
  }
  for (std::size_t i = 0; i < ast_arg_count(node); ++i) {
    for (const Expression& child_base : collect_abs_fn_bases(ast_arg_at(node, i))) {
      bool seen = false;
      for (const Expression& existing : bases) seen = seen || expr_equal(existing, child_base);
      if (!seen) bases.push_back(child_base);
    }
  }
  return bases;
}

}  // namespace

bool confirms_antiderivative(const Expression& integrand, const Expression& primitive,
                             const Expression& var) {
  if (integrand.is_null() || primitive.is_null()) return false;
  // Dobra os DOIS lados após expand: funde associações e números exatos, tornando
  // identidades com divisão (f'/f, potências racionais) prováveis por igualdade
  // estrutural sem segundo normalizador — fold/poly_canon são a camada compartilhada.
  // combine_same_base_powers fecha a lacuna de expoentes não-inteiros (x^(I+1)·x^(-1) →
  // x^I) que expand() não cobre; prova-side, sem tocar o contrato público.
  // expand_fn_args: distribui também DENTRO de argumentos de Fn — e^{−(x²+y²)} só colapsa
  // ao lado expandido do derivado quando o expoente aninhado é distribuído.
  const Expression right = sort_add_children(combine_same_base_powers(fold_exact(expand_fn_args(integrand))));
  auto matches = [&](const Expression& derived) -> bool {
    const Expression left = sort_add_children(combine_same_base_powers(fold_exact(expand_fn_args(derived))));
    if (expr_equal(left, right)) return true;
    if (equivalent(left, right)) return true;
    // [L1] Terceira perna: cancelamento RACIONAL canônico (produto cruzado num/den da camada
    // compartilhada). Prova k*f'/f ≡ numer/f que equivalent() público não prova por contrato de
    // domínio D01/D04 — aqui o contexto é confirmação matemática genérica (polos excetuados),
    // então a forma mais forte é correta; o contrato público do core permanece intacto.
    CanonBudget budget{4096};
    if (canon_rat_functions_equal(left, right, Assumptions{}, budget)) return true;
    // [Provador de radicais] Quarta perna: identidades que exigem a RELAÇÃO algébrica da única
    // família de raízes pow(b, p/q) dos dois lados — ex. (1+x/Q^{1/2})/(x+Q^{1/2}) ≡ Q^{-1/2},
    // verdadeira só porque (√Q)² = Q. Prova em Q(atomos)[S]/(S^q − b), tudo EXATO via poly_canon;
    // bases distintas / q > 6 / forma fora do domínio → false honesto.
    CanonBudget radical_budget{4096};
    if (calc_integ::radical_forms_equal(left, right, var, radical_budget)) return true;
    // [Unidade 5] Quinta perna: normalização de BASE DE POTÊNCIAS — potências de sen/cos/sinh/
    // cosh reescritas na base piragráfica (cos²→1−sin², cosh²→1+sinh², peel ímpar) antes da
    // comparação canônica; prova as recorrências G&R 2.414/2.511/2.512 sem tocar o core.
    CanonBudget power_budget{4096};
    return calc_integ::power_basis_equal(left, right, power_budget);
  };
  const Expression derived = differentiate(primitive, var);
  if (!derived.is_null() && matches(derived)) return true;
  /* [log|·|] Segunda perna: primitiva com Abs (log(|base|) do book) só deriva sob guarda
   * nonzero(base) — o público differentiate sem hipóteses devolve null. Re-tenta com
   * nonzero de CADA base Abs coletada (polos excetuados, como nas pernas acima; as
   * condições viajam publicadas por pole_conditions em integrate()), e depois dobra
   * sign(base)/|base| = 1/base via simplify sob as MESMAS guardas. */
  const std::vector<Expression> abs_bases = collect_abs_fn_bases(primitive);
  if (!abs_bases.empty()) {
    Assumptions guarded;
    for (const Expression& base : abs_bases) guarded = guarded.with(nonzero(base));
    const Expression guarded_derived = differentiate(primitive, var, guarded);
    if (!guarded_derived.is_null()) {
      if (matches(guarded_derived)) return true;
      const Expression folded = simplify(guarded_derived, guarded);
      if (!folded.is_null() && matches(folded)) return true;
    }
  }
  return false;
}

std::optional<AffineShape> affine_shape(const Expression& expr, const Expression& var) {
  CanonBudget budget{512};
  const auto key = canon_atom_key(var, budget);
  if (!key) return std::nullopt;
  const auto poly = canon_polynomial(expr, Assumptions{}, budget);
  if (!poly) return std::nullopt;
  AffineShape shape{Rational{}, Expression()};
  Rational intercept;
  bool seen_slope = false;
  for (const auto& entry : *poly) {
    int degree = 0;
    for (const auto& atom : entry.first) {
      // [ALLOC-R1] borda string<->id via tabela inversa do interner.
      if (atom_key_text(atom.first) != *key) return std::nullopt;   // átomo estranho
      if (atom.second > 1u) return std::nullopt;                   // grau >= 2: não é afim
      degree = static_cast<int>(atom.second);
    }
    if (degree == 1) {
      if (seen_slope) return std::nullopt;                 // dois termos lineares: inconsistente
      seen_slope = true;
      shape.slope = entry.second;
    } else {
      intercept = canon_rat_add(intercept, entry.second);
    }
  }
  if (!seen_slope || shape.slope.is_zero()) return std::nullopt;
  shape.intercept = canon_rat_expr(intercept);
  return shape;
}

namespace {

/**
 * @details Domínio REAL de um nó Pow racional: base q e expoente m/n.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note q>0 sempre definido; q<0 exige expoente INTEIRO (ramo real); q=0 exige expoente positivo
 * (0^0 fica fora por soundness EQN-R09 — o núcleo não prova identidade sem nonzero(base)).
 */
bool pow_domain_real(const Rational& base, const Rational& power) {
  if (base.is_zero()) return power.sign() > 0;
  if (base.sign() > 0) return true;
  return power.is_integer();                            // base negativa: expoente inteiro
}

/**
 * @details Verifica recursivamente se um nó é um valor fechado bem-definido nos reais, sem símbolos livres e sem log/potência fora de domínio.
 * @param node nó examinado
 * @return False para símbolos, log de racional não-positivo ou potência racional fora do domínio real.
 */
bool closed_form_node(const Expression& node) {
  if (node.is_null()) return false;
  if (node.type() == identity_of(AtomicNodeType::Symbol)) return false;      // variável livre ≠ valor fechado
  if (node.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(node) == 2) {
    const auto base = ast_arg_at(node, 0).try_rational();
    const auto power = ast_arg_at(node, 1).try_rational();
    if (base && power && !pow_domain_real(*base, *power)) return false;
  }
  // Beta(a, b) tem polos quando QUALQUER argumento e inteiro nao-positivo: verificar
  // ambos aqui (o switch abaixo so ve o primeiro quando ele e racional). Se ambos
  // sao racionais sem polo, e um valor fechado; caso contrario, cair na recursao.
  if (node.type() == identity_of(FunctionalNodeType::Fn) && node.fn_kind() == FnKind::Beta &&
      ast_arg_count(node) == 2) {
    bool all_rational = true;
    for (std::size_t i = 0; i < 2; ++i) {
      if (const auto arg_i = ast_arg_at(node, i).try_rational()) {
        if (arg_i->is_integer() && (arg_i->is_negative() || arg_i->is_zero())) return false;
      } else {
        all_rational = false;
      }
    }
    if (all_rational) return true;
  }
  if (node.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(node) != 0) {
    const auto arg = ast_arg_at(node, 0).try_rational();
    if (arg) {
      switch (node.fn_kind()) {
        case FnKind::Log: return arg->sign() <= 0 ? false : true;  // log(q≤0): fora do domínio real
        case FnKind::ArcSin: case FnKind::ArcCos:
          return arg->is_negative() ? canon_rat_neg(*arg) <= Rational{1} : *arg <= Rational{1};
        case FnKind::ArcCosh: return *arg >= Rational{1};        // arccosh(q<1) é complexo
        case FnKind::ArcTanh: return *arg > Rational{-1} && *arg < Rational{1};  // |q| ≥ 1: complexo/divergente
        case FnKind::Gamma: case FnKind::PolyGamma:
          return !(arg->is_integer() && (arg->is_negative() || arg->is_zero()));  // polos em Z≤0
        case FnKind::Zeta: return *arg != Rational{1};            // polo em 1
        case FnKind::Beta:
          // Polos racionais ja decididos no pre-cheque acima (ambos os argumentos);
          // argumento nao-racional cai na recursao em vez de publicar true cego.
          break;
        case FnKind::Ci: case FnKind::BesselY:
          return !arg->is_zero();                                 // divergem em 0 (log / 1/x); Ei(0) = -γ é finito
        default: break;
      }
    }
  }
  const std::size_t arg_count = ast_arg_count(node);
  for (std::size_t i = 0; i < arg_count; ++i)
    if (!closed_form_node(ast_arg_at(node, i))) return false;
  return true;
}

}  // namespace

bool is_closed_form(const Expression& value) { return closed_form_node(value); }

// [ROM-08] Shared traversal owner for the duplicate-literal-invalid-log family (integration and
// limit). Semantics are exactly those of the two former local closures: every Log node with one
// operand whose argument folds to a negative rational counts, null nodes contribute nothing, and
// the walk covers the whole subtree. The refusal threshold stays with the caller.
long long count_literal_invalid_log_nodes(const Expression& root) {
  if (root.is_null()) return 0;
  long long occurrences = 0;
  if (root.type() == identity_of(FunctionalNodeType::Fn) && root.fn_kind() == FnKind::Log && ast_arg_count(root) == 1) {
    const auto arg = calc_detail::fold_exact(ast_arg_at(root, 0)).try_rational();
    if (arg && arg->is_negative()) ++occurrences;
  }
  const std::size_t arg_count = ast_arg_count(root);
  for (std::size_t i = 0; i < arg_count; ++i)
    occurrences += count_literal_invalid_log_nodes(ast_arg_at(root, i));
  return occurrences;
}

// [BUG-INT grupo 1] Regra de proporção MOVIDA de integrate.cpp (namespace anônimo) para cá:
// corpo idêntico, mesmo contrato — agora compartilhada com o provador de radicais (integ_radical)
// na absorção de bases escaladas. Sem segunda verdade: mesma camada canônica (poly_canon).
std::optional<Rational> proportional_scale(const Expression& numer, const Expression& den_prime) {
  // Normalização como FORMA RACIONAL (canon_rational_form): expoentes negativos/fracionários
  // entram como átomos — N = s·D' ⇔ numN·denD' = s·numD·denN monomial a monomial. Cobre
  // jacobianos x^{-1} (d log x) que o canon_polynomial estrito rejeitava.
  CanonBudget budget{512};
  const auto lhs_form = canon_rational_form(expand(numer), Assumptions{}, budget);
  const auto rhs_form = canon_rational_form(expand(den_prime), Assumptions{}, budget);
  if (!lhs_form || !rhs_form) return std::nullopt;
  const auto left = canon_poly_mul(lhs_form->num, rhs_form->den, budget);
  const auto right = canon_poly_mul(rhs_form->num, lhs_form->den, budget);
  if (!left || !right || left->empty()) return std::nullopt;
  std::optional<Rational> ratio;
  auto li = left->begin();
  auto ri = right->begin();
  while (li != left->end() && ri != right->end()) {
    if (li->first != ri->first) return std::nullopt;   // suportes distintos: sem escala constante
    const auto step = canon_rat_div(li->second, ri->second);
    if (!step) return std::nullopt;
    if (ratio && *ratio != *step) return std::nullopt;
    ratio = step;
    ++li;
    ++ri;
  }
  if (li != left->end() || ri != right->end()) return std::nullopt;
  return ratio;
}

}  // namespace calc_detail
}  // namespace symmath
