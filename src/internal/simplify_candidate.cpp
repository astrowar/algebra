// simplify_candidate.cpp — ver simplify_candidate.hpp.
#include "internal/simplify_candidate.hpp"

#include "internal/ast_args.hpp"
#include "internal/complex_rules.hpp"
#include "internal/hold_scope.hpp"
#include "internal/fn_catalog.hpp"
#include "internal/special_values.hpp"
#include "internal/conditional_rules.hpp"
#include "internal/exp_rules.hpp"
#include "internal/node_build.hpp"
#include "internal/power_rules.hpp"
#include "internal/square_collapse.hpp"
#include "internal/gauss_rat.hpp"      // gauss_of: leitura de literais em Q(i) (Add/Mul/Complex/I)

#include "symmath/algebra/complex.hpp"  // complex_abs: |re+im·I| = sqrt(re²+im²) em Q(i)
#include "symmath/algebra/expand.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/core/gaussian_value.hpp"  // fachada Q(i): gaussian_pow_signed / gaussian_mul / gaussian_add

namespace symmath {
namespace {


// flatten_add: versão única em poly_canon.hpp (via exp_rules.hpp).

// --- Dobra de literais gaussianos em Q(i) ---
// Literais (re, im) racionais como Add/Mul de termos racionais e I (ex.: 3+4*I)
// ou Complex(re, im): a aritmetica vive na fachada GaussianValue (gaussian_mul/add/
// pow_signed sobre canon_rat_*); aqui so a leitura (gauss_of, dono unico) e a
// renderizacao canonica, espelhando canonical_c de src/algebra/complex.cpp:
// im==0 colapsa para Rational, (0, +-1) vira +-I, o restante vira Complex(re, im).
// Chamada sobre o no ja reconstruido com filhos dobrados (bottom-up): um
// Pow(gauss, -1) filho ja virou Complex antes do Mul pai, logo a divisao
// (Mul(a, Pow(b,-1))) racionaliza por composicao, sem no Div proprio.
Expression gaussian_literal_expr(const GaussianValue& value) {
  const Rational& re = value.real_part();
  const Rational& im = value.imaginary_part();
  if (im.is_zero()) return canon_rat_expr(re);
  if (re.is_zero() && im == Rational{1}) return imaginary_unit();
  if (re.is_zero() && im == Rational{-1}) return make_mul({number(-1), imaginary_unit()});
  return complex_number(canon_rat_expr(re), canon_rat_expr(im));
}

std::optional<GaussianValue> gaussian_literal_of(const Expression& expr) {
  const auto pair = gauss_of(expr);
  if (!pair) return std::nullopt;
  return gaussian_value(pair->first, pair->second);
}

bool is_gaussian_unit_base(const GaussianValue& value) {
  const Rational& re = value.real_part();
  const Rational& im = value.imaginary_part();
  if (!im.is_zero()) return re.is_zero() && (im == Rational{1} || im == Rational{-1});
  return re == Rational{1} || re == Rational{-1};
}

long long integer_mod_4(const Integer& value) {
  Integer residue = value % Integer{4};
  if (residue.is_negative()) residue = residue + Integer{4};
  return residue.to_long_long();  // 0..3
}

// Pow(literal gaussiano, inteiro) via GaussianValue. Expoente zero -> 1 so com base
// nao-nula (0^0 intacto, DEC-13). Bases unitarias (+-1, +-I) reduzem o expoente mod 4
// sobre o Integer bruto: expoentes acima de 2^53/2^63 nunca viram long long nem iteram.
// Demais bases: |expoente| <= 4096 (teto de complex_expand) e gaussian_pow_signed
// (potencia binaria, depois reciproca por conjugado/norma para expoente negativo:
// (a+bi)^(-1) = (a-bi)/(a^2+b^2)). Base zero com expoente negativo e ausencia
// (gaussian_pow_signed -> nullopt), nunca inf/NaN.
std::optional<Expression> gaussian_pow_candidate(const Expression& base) {
  if (base.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(base) != 2)
    return std::nullopt;
  const auto exponent = ast_arg_at(base, 1).try_rational();
  if (!exponent || !exponent->is_integer()) return std::nullopt;
  const auto value = gaussian_literal_of(ast_arg_at(base, 0));
  if (!value) return std::nullopt;
  if (exponent->is_zero()) {
    if (value->is_zero()) return std::nullopt;  // DEC-13: 0^0 permanece intacto
    return number(1);
  }
  if (is_gaussian_unit_base(*value)) {
    const auto powered = gaussian_pow_signed(*value, integer_mod_4(exponent->numerator()));
    return powered ? std::optional<Expression>{gaussian_literal_expr(*powered)} : std::nullopt;
  }
  const Integer& count = exponent->numerator();
  if (!count.fits_long_long() || count > Integer{4096} || count < Integer{-4096})
    return std::nullopt;
  const auto powered = gaussian_pow_signed(*value, count.to_long_long());
  if (!powered) return std::nullopt;  // 0^negativo: ausencia (DEC-13), sem inf/NaN
  return gaussian_literal_expr(*powered);
}

// Mul de fatores gaussianos literais (produto em Q(i)). Produto puramente racional
// fica de fora: a dobra racional existente (fold_product/collect_canonical) e a dona;
// aqui exige-se um fator com parte imaginaria nao-nula.
std::optional<Expression> gaussian_mul_candidate(const Expression& base) {
  if (base.type() != identity_of(AlgebraicNodeType::Mul) || ast_arg_count(base) == 0)
    return std::nullopt;
  GaussianValue product = gaussian_value(Rational{1}, Rational{});
  bool any_imaginary = false;
  for (std::size_t i = 0; i < ast_arg_count(base); ++i) {
    const auto factor = gaussian_literal_of(ast_arg_at(base, i));
    if (!factor) return std::nullopt;
    any_imaginary = any_imaginary || !factor->imaginary_part().is_zero();
    product = gaussian_mul(product, *factor);
  }
  if (!any_imaginary) return std::nullopt;
  return gaussian_literal_expr(product);
}

// Add de literais ja canonicos: Rational e Complex de partes racionais. Restrita a
// termos Rational/Complex: Add(3, 4*I) (forma Add/Mul do literal) nao e re-renderizado
// aqui -- gauss_of o le direto em Pow/Mul. Fecha a composicao de Pow(-1) ja dobrados,
// ex.: (1+I)^(-2) - (1-I)^(-2) -> Complex + Complex.
std::optional<Expression> gaussian_add_candidate(const Expression& base) {
  if (base.type() != identity_of(AlgebraicNodeType::Add) || ast_arg_count(base) < 2)
    return std::nullopt;
  std::optional<GaussianValue> sum;
  bool any_complex = false;
  for (std::size_t i = 0; i < ast_arg_count(base); ++i) {
    const Expression& term = ast_arg_at(base, i);
    if (!term.try_rational() && term.type() != identity_of(NumericNodeType::Complex))
      return std::nullopt;
    const auto value = gaussian_literal_of(term);
    if (!value) return std::nullopt;
    if (term.type() == identity_of(NumericNodeType::Complex)) any_complex = true;
    sum = sum ? std::optional<GaussianValue>{gaussian_add(*sum, *value)} : value;
  }
  if (!any_complex || !sum) return std::nullopt;
  return gaussian_literal_expr(*sum);
}

/**
 * @details Produz a candidata menor para simplificação por recursão bottom-up e despacho ordenado por família de regra.
 * @param expr Expressão a avaliar.
 * @param budget Orçamento consumido pela recursão e pelas regras.
 * @return Candidata reescrita, ou std::nullopt quando nenhuma regra se aplica.
 */
std::optional<Expression> candidate_impl(const Expression& expr, CanonBudget& budget) {
  if (expr.is_null() || !canon_budget_spend(budget, 1)) return std::nullopt;
  if (is_kind(expr.type(), EvaluationNodeType::Inactive)) return std::nullopt;
  // Hold: desce só nas posições avaliadas (First/Rest); All/None ficam intactos
  // (rebuilt abaixo é no-op quando nada muda; as regras de topo não casam Hold).
  const bool is_hold = is_kind(expr.type(), EvaluationNodeType::Hold);
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const auto next = (!is_hold || hold_child_evaluated(expr, i)) ? candidate_impl(arg, budget)
                                                                    : std::nullopt;
    if (next && *next != arg) {
      changed = true;
      children.push_back(*next);
    } else {
      children.push_back(arg);
    }
  }
  Expression base = changed ? Expression(rebuild_node(expr, children, "candidate_impl")) : expr;
  // Fold de argumento CONSTANTE canônico: -0*x, 2-2, sin(0)*x... dobram para um Rational
  // via a camada canônica única (Fn viram átomos; polinômio vazio = zero). Sem isso,
  // expand() não desce em Fn e log(-sin(0)*x) ficava log(-0 * x) em vez de log(0).
  if (base.type() == identity_of(FunctionalNodeType::Fn) && internal::covered_kind(base.fn_kind()) && ast_arg_count(base) == 1) {
    CanonBudget fold_budget{256};
    const auto arg_poly = canon_polynomial(ast_arg_at(base, 0), Assumptions{}, fold_budget);
    if (arg_poly) {
      std::optional<Rational> constant;
      if (arg_poly->empty())
        constant = Rational{0};
      else if (arg_poly->size() == 1 && arg_poly->begin()->first.empty())
        constant = arg_poly->begin()->second;
      if (constant && !expr_equal(ast_arg_at(base, 0), canon_rat_expr(*constant))) {
        base = Expression(rebuild_node(base, {canon_rat_expr(*constant)}, "candidate_impl"));
        changed = true;
      }
    }
  }
  // Decisões de infinito delegadas aos blocos ÚNICOS extended_product_value /
  // extended_sum_value (mesmos de fold_product/fold_sum): c · (±∞)^k e ±∞ + finito real
  // canonicizam para o literal; 0·∞ e ∞ − ∞ ficam intactos (indeterminado).
  if (base.type() == identity_of(AlgebraicNodeType::Mul) || base.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> children;
    for (std::size_t i = 0; i < ast_arg_count(base); ++i) children.push_back(ast_arg_at(base, i));
    if (const auto infinity = base.type() == identity_of(AlgebraicNodeType::Mul) ? extended_product_value(children)
                                                           : extended_sum_value(children))
      return std::optional<Expression>(*infinity);
  }
  // Dobra de literais gaussianos em Q(i): Pow/Mul/Add de literais com partes
  // racionais (ex.: (3+4*I)^(-1) -> (3-4*I)/25, i^n mod 4). Antes de
  // complex_candidate/power_candidate: o guarda 0^0 (DEC-13) do Pow gaussiano
  // precisa preceder o a^0 -> 1 genérico de power_candidate.
  if (auto hit = gaussian_literal_candidate(base)) return hit;
  // Regras de Complex (escalar×Complex, Add com Complex): módulo próprio
  // (complex_rules.cpp) — não são trigonométricas.
  if (auto hit = complex_candidate(base)) return hit;
  // Regras de produto/potência de exp (também em trig_id_node_rule): antes só viviam
  // no caminho de equivalência — simplify(exp(x)*exp(-x)) ficava intacto (medido).
  if (auto hit = exp_product_rule(base, budget)) return hit;
  if (auto hit = exp_power_rule(base, Assumptions{}, budget)) return hit;
  // Regras de potência/i (1^r, i^n cíclico): módulo próprio (power_rules.cpp).
  if (auto hit = power_candidate(base)) return hit;
  // Só regras REDUTORAS aqui: a piragórica/tan-expansivo CRESCEMos o nó e são domínio da
  // prova de equivalência, não da candidata-menor (o colapso abaixo trata os quadrados).
  if (base.type() == identity_of(FunctionalNodeType::Fn)) {
    if (auto hit = special_value_rule(base)) return hit;
    if (auto hit = pi_special_value_rule(base)) return hit;   // TRG-03: caminho do simplify
    if (auto hit = extended_value_rule(base)) return hit;     // exp/log(±infinito)
    if (auto hit = inverse_value_rule(base)) return hit;      // inversas trigonométricas notáveis
    if (auto hit = inverse_rule(base)) return hit;
    // Composição log(exp u)=u / exp(log u)=u sob Assumptions{}: dispara só para u literal
    // racional (has_real/has_positive literais em core/assumptions.cpp); u simbólico exige
    // declaração e fica com o caminho refine. Antes só trig_id_node_rule chamava isto.
    if (auto hit = conditional_rule(base, Assumptions{})) return hit;
    // abs de literal racional: |r| por aritmética (abs(3)->3, abs(-1)->1). absolute_rule
    // só roda sob refine; ±∞ já cai em extended_value_rule. Argumento gaussiano
    // exato (Complex de partes racionais ou Add/Mul de literais em Q(i), ex.
    // 3+4*I) usa o módulo canônico complex_abs: sqrt(re²+im²) com raiz exata
    // quando é quadrado perfeito (3+4I -> 5); fora de Q(i) fica intacto.
    if (base.fn_kind() == FnKind::Abs && ast_arg_count(base) == 1) {
      if (const auto lit = ast_arg_at(base, 0).try_rational())
        return lit->sign() < 0 ? make_mul({number(-1), ast_arg_at(base, 0)})
                                : ast_arg_at(base, 0);
      if (const auto magnitude = complex_abs(ast_arg_at(base, 0))) return *magnitude;
    }
    // floor/sign de literal racional: mesma disciplina (só literal; domínio estendido
    // já cai em extended_value_rule). floor truncando: ajuste -1 só p/ negativos.
    if (ast_arg_count(base) == 1) {
      if (const auto lit = ast_arg_at(base, 0).try_rational()) {
        if (base.fn_kind() == FnKind::Sign) return number(lit->sign());
        if (base.fn_kind() == FnKind::Floor) {
          const Integer quotient = lit->numerator() / lit->denominator();  // truncado
          Rational floored{quotient};
          if (floored > *lit) floored = canon_rat_add(floored, Rational{Integer{-1}});
          return canon_rat_expr(floored);
        }
        if (base.fn_kind() == FnKind::Ceiling) {
          // [C-F14] Teto: truncação em direção a 0, +1 quando há fração (lit > trunc).
          const Integer quotient = lit->numerator() / lit->denominator();  // truncado
          Rational ceiled{quotient};
          if (*lit > ceiled) ceiled = canon_rat_add(ceiled, Rational{Integer{1}});
          return canon_rat_expr(ceiled);
        }
      }
    }
  }
  if (base.type() != identity_of(AlgebraicNodeType::Add)) {
    /* Propaga a reconstrucao quando um filho foi reduzido: medido — descartava-se a forma
     * reconstruida de Mul/Pow, logo simplify(exp(-sin(0)*x)) nunca via o fold aninhado
     * (special_value_rule so chegava ao topo se o topo fosse Fn/Add). Re-expande a forma
     * reconstruida para compor folds (1^(-1)*cos(pi) -> 1^(-1)*(-1) -> -1): simplify e
     * single-pass, sem segunda passada o fold do filho nunca encontra o fold aritmetico. */
    if (!changed) return std::nullopt;
    const Expression reexpanded = expand(base);
    return std::optional<Expression>(reexpanded != base ? reexpanded : base);
  }
  const auto collapsed = collapse_terms(flatten_add(base), budget);
  if (!collapsed || collapsed->size() == ast_arg_count(base))
    return changed ? std::optional<Expression>(base) : std::nullopt;
  if (collapsed->size() == 1) return (*collapsed)[0];
  return make_add(*collapsed);
}

}  // namespace

std::optional<Expression> gaussian_literal_candidate(const Expression& expression) {
  // Helper anonimo acima; aqui a face publica (namespace symmath) usada pelo
  // post-pass de simplify_recursive (mesma funcao, sem duplicacao).
  if (auto hit = gaussian_pow_candidate(expression)) return hit;
  if (auto hit = gaussian_mul_candidate(expression)) return hit;
  return gaussian_add_candidate(expression);
}

/**
 * @details Devolve a candidata menor para simplificação de uma expressão, ou std::nullopt quando nenhuma regra redutora se aplica.
 * @param expression Expressão a avaliar.
 * @param budget Orçamento consumido pela recursão e pelas regras.
 */
std::optional<Expression> trig_id_candidate(const Expression& expression, CanonBudget& budget) {
  return candidate_impl(expression, budget);
}

}  // namespace symmath
