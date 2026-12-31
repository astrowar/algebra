// Transformações trigonométricas REAIS: expansão de argumentos soma (fórmulas de adição),
// redução de potências pares (ângulo duplo) e conversões exponenciais nos dois sentidos
// (definições de Euler / hiperbólicas). Tudo puro e determinístico (C1); formas fora do
// alcance das fórmulas permanecem FIÉIS à entrada (ausência honesta, D3).
#include "internal/ast_args.hpp"
#include "internal/hold_scope.hpp"
#include "symmath/algebra/trigonometric.hpp"

#include "internal/poly_canon.hpp"
#include "internal/rat_detail.hpp"  // [DEC-02] detail::rational_nth_root: raízes exatas de Q
#include "internal/fn_catalog.hpp"
#include "symmath/algebra/expand.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/constants.hpp"

#include <algorithm>
#include <climits>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "algebra/expand_factor_detail.hpp"
#include "internal/small_sort.hpp"

namespace symmath {

namespace {

// Teto de orçamento da recomposição pós-redução (trig_reduce): contido, puro e determinístico.
constexpr std::size_t kRecombineBudget = 4096;

/**
 * @details Reconstrói um nó com novos filhos preservando o payload do nó.
 * @param expr Nó reconstruído.
 * @param children Novos filhos.
 * @return Cópia do nó com os argumentos substituídos.
 */
Expression rebuild_with(const Expression& expr, const std::vector<Expression>& children) {
  // [MEM] Atalho de identidade (mesmo de rebuild_node): filhos ponteiro-a-
  // ponteiro iguais aos da fonte => devolver a fonte, sem alocar.
  if (expr.node() != nullptr && expr.node()->arg_size() == children.size()) {
    bool identical = true;
    for (std::size_t i = 0; i < children.size(); ++i) {
      if (children[i].node() != expr.node()->arg_at(i)) { identical = false; break; }
    }
    if (identical) return expr;
  }
  Node copy = *expr.node();
  copy.arg_clear();
  copy.depth = 1;
  for (const Expression& child : children) {
    copy.arg_push_back(child.node());
    if (child.node()->depth >= copy.depth) copy.depth = static_cast<std::uint16_t>(child.node()->depth + 1);
  }
  return Expression(symmath::IntrusivePtr<symmath::Node>::make(std::move(copy)));
}

/**
 * @details Testa se um argumento é uma soma de exatamente dois termos extraindo seus operandos.
 * @param arg Argumento testado.
 * @return Par (primeiro, segundo) somente para Add de dois argumentos; nullopt caso contrário.
 */
std::optional<std::pair<Expression, Expression>> is_add_two_term_sum(const Expression& arg) {
  if (arg.type() != identity_of(AlgebraicNodeType::Add) || ast_arg_count(arg) != 2) return std::nullopt;
  return std::pair<Expression, Expression>{ast_arg_at(arg, 0), ast_arg_at(arg, 1)};
}

/**
 * @details Aplica a fórmula de quociente de tan(a+b) ou tanh(a+b).
 * @param kind Função de quociente.
 * @param fa Valor da função em a.
 * @param fb Valor da função em b.
 * @return (fa + fb) / (1 - fa*fb) para Tan; (fa + fb) / (1 + fa*fb) para Tanh.
 */
std::optional<Expression> quotient_formula(FnKind kind, const Expression& fa,
                                           const Expression& fb) {
  const Expression cross = make_mul({fa, fb});
  const Expression denominator =
      kind == FnKind::Tan ? make_add({number(1), make_mul({number(-1), cross})})
                          : make_add({number(1), cross});
  return make_mul({make_add({fa, fb}), make_pow(denominator, number(-1))});
}

/**
 * @details Aplica a fórmula de adição de uma função trigonométrica ou hiperbólica.
 * @param kind Função de adição.
 * @param a Primeiro argumento.
 * @param b Segundo argumento.
 * @return Forma expandida por identidade exata do catálogo clássico; nullopt para espécie sem fórmula.
 */
std::optional<Expression> addition_formula(FnKind kind, const Expression& a,
                                           const Expression& b) {
  const Expression fa = make_fn(kind, {a});
  const Expression fb = make_fn(kind, {b});
  switch (kind) {
    case FnKind::Sin:
      return make_add({make_mul({fa, make_fn(FnKind::Cos, {b})}),
                       make_mul({make_fn(FnKind::Cos, {a}), fb})});
    case FnKind::Cos:
      return make_add({make_mul({fa, make_fn(FnKind::Cos, {b})}),
                       make_mul({number(-1), make_fn(FnKind::Sin, {a}),
                                 make_fn(FnKind::Sin, {b})})});
    case FnKind::Sinh:
      return make_add({make_mul({fa, make_fn(FnKind::Cosh, {b})}),
                       make_mul({make_fn(FnKind::Cosh, {a}), fb})});
    case FnKind::Cosh:
      return make_add({make_mul({fa, make_fn(FnKind::Cosh, {b})}),
                       make_mul({make_fn(FnKind::Sinh, {a}), make_fn(FnKind::Sinh, {b})})});

    case FnKind::Tan:
    case FnKind::Tanh:
      return quotient_formula(kind, fa, fb);

    case FnKind::None:

    case FnKind::ArcSin:

    case FnKind::ArcCos:

    case FnKind::ArcTan:

    case FnKind::Exp:

    case FnKind::Log:

    case FnKind::Gamma:

    case FnKind::Abs:

    case FnKind::Erf:

    case FnKind::Floor:

    case FnKind::Sign:








    case FnKind::BigO:





    case FnKind::Binomial:

    case FnKind::HarmonicNumber:

    case FnKind::Zeta:

    case FnKind::PolyGamma:

    case FnKind::Beta:

    case FnKind::Si:

    case FnKind::Ei:

    case FnKind::LambertW:

    case FnKind::LambertWm1:

    case FnKind::ZetaDeriv:

    default:
      return std::nullopt;   // fora da família trig6: sem fórmula (o gate do chamador
                             // já restringe, mas default nunca deve inventar Tan/Tanh)
  }
}

/**
 * @details Expande uma função da família trigonométrica ou hiperbólica de soma de dois termos.
 * @param node Nó Fn candidato.
 * @return Forma expandida pela fórmula de adição; nullopt fora da família ou sem soma de dois termos.
 */
std::optional<Expression> addition_fn_rule(const Expression& node) {
  if (node.type() != identity_of(FunctionalNodeType::Fn) || ast_arg_count(node) != 1) return std::nullopt;
  const FnKind kind = node.fn_kind();
  // [CAT-C] porta de família via CATÁLOGO (TRA-04): trig6 = kTrigExpansionMates, declarado UMA
  // vez em src/internal/fn_catalog.cpp — mesma lista do gate antigo e da duplicata trig_family().
  if (!internal::fn_in_family(kind, internal::kTrigExpansionMates)) return std::nullopt;
  const auto operands = is_add_two_term_sum(ast_arg_at(node, 0));
  if (!operands) return std::nullopt;
  return addition_formula(kind, operands->first, operands->second);
}

/**
 * @details Expande recursivamente uma árvore aplicando a regra de adição aos nós reconstruídos.
 * @param expr Árvore expandida.
 * @return Árvore com as fórmulas de adição aplicadas; entrada preservada quando nada muda.
 */
Expression expand_tree(const Expression& expr) {
  if (expr.is_null()) return expr;
  // Switch por família -> subtipo (guarda de Evaluation: Inactive/Hold).
  switch (expr.type().family) {
    case NodeFamily::Numeric:
    case NodeFamily::Atomic:
    case NodeFamily::Algebraic:
    case NodeFamily::Functional:
    case NodeFamily::Structural:
    case NodeFamily::Calculus:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Inactive: return expr;  // inerte: nunca desce
        case EvaluationNodeType::Hold: {
    std::vector<Expression> children;
    bool changed = false;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const Expression arg = ast_arg_at(expr, i);
      const Expression next = hold_child_evaluated(expr, i) ? expand_tree(arg) : arg;
      changed = changed || next != arg;
      children.push_back(next);
    }
    return changed ? rebuild_with(expr, children) : expr;  // HoldFirst/HoldRest: só posições avaliadas
        }
        case EvaluationNodeType::Count: break;
      }
      break;
  }
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const Expression next = expand_tree(arg);
    changed = changed || next != arg;
    children.push_back(next);
  }
  const Expression base = changed ? rebuild_with(expr, children) : expr;
  // [C-F10] Múltiplo de ângulo: f(2x) = f(x+x), f(3x) = f(2x+x) — reescreve o
  // argumento Mul por inteiro 2/3 como soma e deixa addition_fn_rule expandir
  // (recursão em expand_tree trata o sin(2x) intermediário).
  if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
      internal::fn_in_family(base.fn_kind(), internal::kTrigExpansionMates)) {
    const Expression arg = ast_arg_at(base, 0);
    if (arg.type() == identity_of(AlgebraicNodeType::Mul) && ast_arg_count(arg) == 2) {
      const auto mult = ast_arg_at(arg, 0).try_rational();
      const auto mult2 = ast_arg_at(arg, 1).try_rational();
      // REVIEW(defect)[UNCERTAIN]: expand_tree multiple-angle with integer factor numerator > LLONG_MAX -> to_long_long() without a fits_long_long guard; expected refuse (only factors 2 and 3 are rewritten).
      const long long factor = mult && mult->is_integer() ? mult->numerator().to_long_long() : 0;
      const long long factor2 = mult2 && mult2->is_integer() ? mult2->numerator().to_long_long() : 0;
      const Expression angle = factor == 2 || factor == 3 ? ast_arg_at(arg, 1) :
                                (factor2 == 2 || factor2 == 3 ? ast_arg_at(arg, 0) : Expression());
      const long long n = factor == 2 || factor == 3 ? factor : factor2;
      if (!angle.is_null() && (n == 2 || n == 3)) {
        Expression sum = n == 2 ? make_add({angle, angle})
                                : make_add({make_add({angle, angle}), angle});
        return expand_tree(make_fn(base.fn_kind(), {sum}));
      }
    }
  }
  if (auto hit = addition_fn_rule(base)) return expand_tree(*hit);   // [C-F10] re-expande sin(2x) de sin(3x)
  return base;
}

// --- redução de potências pares (ângulo duplo) ----------------------------------

/**
 * @details Obtém um expoente inteiro par maior ou igual a dois de um nó Pow.
 * @param expr Nó consultado.
 * @return Valor do expoente quando par e maior ou igual a 2; nullopt caso contrário.
 */
std::optional<long long> even_exponent_at_least_pow_two(const Expression& expr) {
  if (expr.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(expr) != 2) return std::nullopt;
  const auto exponent = ast_arg_at(expr, 1).try_rational();
  if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long())
    return std::nullopt;
  const long long value = exponent->numerator().to_long_long();
  if (value < 2 || value % 2 != 0) return std::nullopt;
  return value;
}

/**
 * @details Reescreve potências pares de Sin, Cos, Sinh ou Cosh pela forma de meia potência.
 * @param node Nó Pow consultado.
 * @param exponent Expoente par.
 * @return Forma-base elevada a exponent/2; nullopt quando o nó não é potência de função de ângulo.
 */
std::optional<Expression> half_angle_fn_power(const Expression& node, long long exponent) {
  if (ast_arg_count(node) != 2 || ast_arg_at(node, 0).type() != identity_of(FunctionalNodeType::Fn) ||
      ast_arg_count(ast_arg_at(node, 0)) != 1)
    return std::nullopt;
  const Expression base_fn = ast_arg_at(node, 0);
  const Expression doubled = make_mul({number(2), ast_arg_at(base_fn, 0)});
  FnKind inner = FnKind::Cos;
  int sign = 1;
  switch (base_fn.fn_kind()) {
    case FnKind::Sin:  inner = FnKind::Cos;  sign = -1; break;   // sin²t =(1−cos2t)/2
    case FnKind::Cos:  inner = FnKind::Cos;  sign = 1;  break;
    case FnKind::Sinh: inner = FnKind::Cosh; sign = -1; break;   // sinh²t=(cosh2t−1)/2
    case FnKind::Cosh: inner = FnKind::Cosh; sign = 1;  break;

    case FnKind::None:

    case FnKind::Tan:

    case FnKind::ArcSin:

    case FnKind::ArcCos:

    case FnKind::ArcTan:

    case FnKind::Tanh:

    case FnKind::Exp:

    case FnKind::Log:

    case FnKind::Gamma:

    case FnKind::Abs:

    case FnKind::Erf:

    case FnKind::Floor:

    case FnKind::Sign:








    case FnKind::BigO:





    case FnKind::Binomial:

    case FnKind::HarmonicNumber:

    case FnKind::Zeta:

    case FnKind::PolyGamma:

    case FnKind::Beta:

    case FnKind::Si:

    case FnKind::Ei:

    case FnKind::LambertW:

    case FnKind::LambertWm1:

    case FnKind::ZetaDeriv:

    
    default: return std::nullopt;
  }
  const Expression core = make_fn(inner, {doubled});
  // sinh² é o único par cuja forma canônica é (cosh2t − 1)/2: termo núcleo primeiro.
  const Expression summand =
      base_fn.fn_kind() == FnKind::Sinh ? make_add({core, number(-1)})
                                        : make_add({number(1), number(sign) * core});
  const Expression base = make_mul({rational(1, 2), summand});
  const long long half = exponent / 2;
  return half == 1 ? base : make_pow(base, number(half));
}

/**
 * @details Reduz recursivamente potências pares de funções trigonométricas ou hiperbólicas por ângulo duplo.
 * @param expr Árvore reduzida.
 * @return Árvore com potências pares reduzidas; entrada preservada quando nenhuma redução se aplica.
 */
// Aplaina Mul aninhados e funde os fatores racionais num único (2 * (1/2 * S) -> S;
// 4 * (1/2 * S) -> 2 * S). Sem isto, rebuild_with deixava mul(2, mul(1/2, ...)) e a
// saída imprimia "2 * 1/2 * ..." em vez de dobrar os coeficientes.
Expression flatten_mul_rationals(const Expression& expr) {
  if (expr.type() != identity_of(AlgebraicNodeType::Mul) || ast_arg_count(expr) < 2) return expr;
  Rational coeff{1};
  std::vector<Expression> rest;
  const auto collect = [&](const Expression& node, auto&& self) -> void {
    if (node.type() == identity_of(AlgebraicNodeType::Mul) && ast_arg_count(node) >= 2) {
      for (std::size_t i = 0; i < ast_arg_count(node); ++i) self(ast_arg_at(node, i), self);
      return;
    }
    if (const auto rat = node.try_rational()) {
      coeff = canon_rat_mul(coeff, *rat);
      return;
    }
    rest.push_back(node);
  };
  collect(expr, collect);
  if (!coeff.is_one()) rest.insert(rest.begin(), canon_rat_expr(coeff));
  if (rest.empty()) return canon_rat_expr(coeff);
  return rest.size() == 1u ? rest.front() : make_mul(rest);
}

Expression reduce_tree(const Expression& expr) {
  if (expr.is_null()) return expr;
  // Switch por família -> subtipo (guarda de Evaluation: Inactive/Hold).
  switch (expr.type().family) {
    case NodeFamily::Numeric:
    case NodeFamily::Atomic:
    case NodeFamily::Algebraic:
    case NodeFamily::Functional:
    case NodeFamily::Structural:
    case NodeFamily::Calculus:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Inactive: return expr;  // inerte: nunca desce
        case EvaluationNodeType::Hold: {
    std::vector<Expression> children;
    bool changed = false;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const Expression arg = ast_arg_at(expr, i);
      const Expression next = hold_child_evaluated(expr, i) ? reduce_tree(arg) : arg;
      changed = changed || next != arg;
      children.push_back(next);
    }
    return changed ? rebuild_with(expr, children) : expr;  // HoldFirst/HoldRest: só posições avaliadas
        }
        case EvaluationNodeType::Count: break;
      }
      break;
  }
  if (const auto exponent = even_exponent_at_least_pow_two(expr)) {
    if (auto hit = half_angle_fn_power(expr, *exponent)) return *hit;
  }
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const Expression next = reduce_tree(arg);
    changed = changed || next != arg;
    children.push_back(next);
  }
  const Expression rebuilt = changed ? rebuild_with(expr, children) : expr;
  // Mul reconstruído com filho Mul (ex.: coeficiente externo vezes forma de meia
  // potência): aplaina e funde racionais para não imprimir "2 * 1/2 * ...".
  if (rebuilt.type() == identity_of(AlgebraicNodeType::Mul))
    return flatten_mul_rationals(rebuilt);
  // [C-F10] Composição sin(atan x) = x/√(1+x²) — reescrita trigonométrica (não
  // simplificação por custo: vive em trig_reduce, não no gate de simplify).
  if (rebuilt.type() == identity_of(FunctionalNodeType::Fn) && rebuilt.fn_kind() == FnKind::Sin &&
      ast_arg_count(rebuilt) == 1 && ast_arg_at(rebuilt, 0).fn_kind() == FnKind::ArcTan &&
      ast_arg_count(ast_arg_at(rebuilt, 0)) == 1) {
    const Expression arg = ast_arg_at(ast_arg_at(rebuilt, 0), 0);
    return make_mul({arg, make_pow(make_add({number(1), make_pow(arg, number(2))}), rational(-1, 2))});
  }
  return rebuilt;
}

/**
 * @details Recombina somas após redução de potências pares normalizando como polinômio sobre átomos transcendentes.
 * @param reduced Expressão reduzida inspecionada.
 * @return Forma recombinada somente quando o count cai estritamente; nullopt caso contrário.
 */
std::optional<Expression> recombine_add_sums(const Expression& reduced) {
  if (reduced.type() != identity_of(AlgebraicNodeType::Add)) return std::nullopt;   // só somas recompoem
  CanonAtoms registry;
  CanonBudget budget{kRecombineBudget};
  const auto poly = canon_polynomial(reduced, Assumptions{}, budget, &registry);
  if (!poly) return std::nullopt;
  const auto rendered = canon_render(*poly, registry, CanonRenderOrder::DegreeDesc);
  if (!rendered || rendered->is_null()) return std::nullopt;
  if (count_nodes(*rendered) >= count_nodes(reduced)) return std::nullopt;
  return *rendered;
}

// --- trig_to_exp: definições exponenciais ----------------------------------------
// sinh/cosh/tanh pelas DEFINIÇÕES; sen/cos/tan por EULER com i COMO CONSTANT SIMBÓLICA
// (token opaco — sem máquina complexa aqui; senh(ix)=i·sin x completa fica como gap).

/**
 * @details Nega um ângulo multiplicando por −1.
 * @return Produto de −1 pelo ângulo.
 */
Expression negated_argument(const Expression& angle) { return make_mul({number(-1), angle}); }

/**
 * @details Monta o par de exponenciais de um ângulo com soma ou diferença conforme o sinal alternante.
 * @param angle Ângulo das exponenciais.
 * @param alternating true para diferença; false para soma.
 * @return Soma ou diferença de exp(angle) e exp(−angle).
 */
Expression exp_pair(const Expression& angle, bool alternating) {
  const Expression first = make_fn(FnKind::Exp, {angle});
  const Expression second = make_fn(FnKind::Exp, {negated_argument(angle)});
  return alternating ? make_add({first, make_mul({number(-1), second})})
                   : make_add({first, second});
}

/**
 * @details Constrói o inverso simbólico da unidade imaginária.
 * @return Potência de constant("I") com expoente −1.
 */
Expression imaginary_inverse() { return pow(constant("I"), number(-1)); }

/**
 * @details Escreve seno ou cosseno por meio de exponenciais complexas de Euler.
 * @param kind FnKind Sin ou Cos.
 * @param angle Ângulo da fórmula.
 * @return Forma exponencial de seno ou cosseno; para outros FnKind, a forma de cosseno.
 */
std::optional<Expression> euler_form(FnKind kind, const Expression& angle) {
  const Expression scaled = make_mul({constant("I"), angle});
  if (kind == FnKind::Sin)
    return make_mul({make_mul({rational(1, 2), imaginary_inverse()}), exp_pair(scaled, true)});
  return make_mul({rational(1, 2), exp_pair(scaled, false)});   // Cos
}

/**
 * @details Escreve tangente como quociente das formas exponenciais de seno e cosseno.
 * @param angle Ângulo da tangente.
 * @return Quociente das formas exponenciais quando ambas são construídas; nullopt caso contrário.
 */
std::optional<Expression> tangent_euler(const Expression& angle) {
  const auto sine = euler_form(FnKind::Sin, angle);
  const auto cosine = euler_form(FnKind::Cos, angle);
  if (!sine || !cosine) return std::nullopt;
  return make_mul({*sine, make_pow(*cosine, number(-1))});
}

/**
 * @details Converte um nó de função trigonométrica ou hiperbólica em sua forma exponencial.
 * @param node Nó Fn candidato.
 * @return Forma exponencial para Sin, Cos, Tan, Sinh, Cosh e Tanh; nullopt caso contrário.
 */
std::optional<Expression> exponential_fn_conversion(const Expression& node) {
  if (node.type() != identity_of(FunctionalNodeType::Fn) || ast_arg_count(node) != 1) return std::nullopt;
  const Expression angle = ast_arg_at(node, 0);
  switch (node.fn_kind()) {
    case FnKind::Sin: return euler_form(FnKind::Sin, angle);
    case FnKind::Cos: return euler_form(FnKind::Cos, angle);
    case FnKind::Tan: return tangent_euler(angle);
    case FnKind::Sinh: return make_mul({rational(1, 2), exp_pair(angle, true)});
    case FnKind::Cosh: return make_mul({rational(1, 2), exp_pair(angle, false)});
    case FnKind::Tanh:
      return make_mul({exp_pair(angle, true), make_pow(exp_pair(angle, false), number(-1))});

    case FnKind::None:

    case FnKind::ArcSin:

    case FnKind::ArcCos:

    case FnKind::ArcTan:

    case FnKind::Exp:

    case FnKind::Log:

    case FnKind::Gamma:

    case FnKind::Abs:

    case FnKind::Erf:

    case FnKind::Floor:

    case FnKind::Sign:








    case FnKind::BigO:





    case FnKind::Binomial:

    case FnKind::HarmonicNumber:

    case FnKind::Zeta:

    case FnKind::PolyGamma:

    case FnKind::Beta:

    case FnKind::Si:

    case FnKind::Ei:

    case FnKind::LambertW:

    case FnKind::LambertWm1:

    case FnKind::ZetaDeriv:

    
    default: return std::nullopt;
  }
}

/**
 * @details Converte recursivamente uma árvore em formas exponenciais de funções trigonométricas e hiperbólicas.
 * @param expr Árvore convertida.
 * @return Árvore com as conversões exponenciais aplicadas; entrada preservada quando nada muda.
 */
Expression to_exp_tree(const Expression& expr) {
  if (expr.is_null()) return expr;
  // Switch por família -> subtipo (guarda de Evaluation: Inactive/Hold).
  switch (expr.type().family) {
    case NodeFamily::Numeric:
    case NodeFamily::Atomic:
    case NodeFamily::Algebraic:
    case NodeFamily::Functional:
    case NodeFamily::Structural:
    case NodeFamily::Calculus:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Inactive: return expr;  // inerte: nunca desce
        case EvaluationNodeType::Hold: {
    std::vector<Expression> children;
    bool changed = false;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const Expression arg = ast_arg_at(expr, i);
      const Expression next = hold_child_evaluated(expr, i) ? to_exp_tree(arg) : arg;
      changed = changed || next != arg;
      children.push_back(next);
    }
    return changed ? rebuild_with(expr, children) : expr;  // HoldFirst/HoldRest: só posições avaliadas
        }
        case EvaluationNodeType::Count: break;
      }
      break;
  }
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const Expression next = to_exp_tree(arg);
    changed = changed || next != arg;
    children.push_back(next);
  }
  const Expression base = changed ? rebuild_with(expr, children) : expr;
  if (auto hit = exponential_fn_conversion(base)) return *hit;
  return base;
}

// --- exp_to_trig: reconhecimento CONSERVADOR da imagem de trig_to_exp ------------
// Aceita exatamente os formatos gerados acima: (e^u±e^(−u))/2 → cosh/sinh(u); com fator
// 1/(2i) e expoente contendo o token i: (e^{iu}∓e^{−iu}) forms → sin/cos(ângulo sem i).
// Qualquer desvio devolve a entrada intacta (ausência honesta).
//
// [A.4/L-DEC-STACK] Exponencial ÚNICA de Euler (identidade de Euler, válida para todo
// ângulo): exp(I·a) → cos(a) + I·sin(a); exp(b + I·a) → exp(b)·(cos(a) + I·sin(a)); e
// potências de expoente INTEIRO literal n ≠ 0: exp(I·a)^n → cos(n·a) + I·sin(n·a)
// (com a parte real escalada, exp(b)^n·(...), quando presente). Só a unidade imaginária
// tipada constant("I") conta (DEC-02): symbol("i") é átomo opaco e nunca é dobrado;
// termo com dois fatores I no mesmo produto também é recusado. Expoente sem parte
// imaginária tipada (exp(x), exp(b + x)) e expoente não inteiro em potências ficam
// intactos.

struct EulerShape {
  Rational coefficient;
  bool inverted_i = false;
  bool circular = false;
  bool alternating = false;
  Expression angle;
  // Escalar RACIONAL literal raspado do expoente circular i·k·u (SHC-GAP-S): guarda k separado
  // do coeficiente externo — foldé-los fazia sin(k·x) chegar com coef k/2 ≠ 1/2 e cair em recusa
  // assimétrica vs hiperbólicos (que não passam por strip_imaginary). k volta AO ÂNGULO na montagem.
  Rational scale{1};
};

struct ExpTerm {
  int sign = 1;
  Expression exponent;
};

/**
 * @details Extrai sinal e expoente de um termo exponencial simples.
 * @param term Termo inspecionado.
 * @return Sinal e expoente quando há exatamente um núcleo Exp; nullopt caso contrário.
 */
std::optional<ExpTerm> peel_exp_term(const Expression& term) {
  ExpTerm result;
  bool found_exp = false;
  std::vector<Expression> factors;
  canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  for (const Expression& factor : factors) {
    const auto literal = factor.try_rational();
    if (literal) {
      // Só coeficientes unitários (±1) são permitidos: a magnitude é parte da
      // forma (2·e^u não é ±e^u), e descartá-la publicaria um termo errado.
      if (*literal != Rational(1) && *literal != Rational{-1}) return std::nullopt;
      if (literal->is_negative()) result.sign = -result.sign;
      continue;
    }
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Exp &&
        ast_arg_count(factor) == 1) {
      if (found_exp) return std::nullopt;   // exatamente um núcleo Exp
      found_exp = true;
      result.exponent = ast_arg_at(factor, 0);
      continue;   // fatores seguintes ainda precisam ser validados
    }
    return std::nullopt;
  }
  return found_exp ? std::optional<ExpTerm>{result} : std::nullopt;
}

/**
 * @details Declaração antecipada que achata um produto nos fatores diretos.
 * @param expr Expressão achatada.
 * @return Fatores diretos da forma Mul ou lista unitária.
 */
std::vector<Expression> flatten_mul_factors(const Expression& expr);   // fwd

/**
 * @details Testa se um expoente contém o token imaginário i.
 * @param exponent Expoente inspecionado.
 * @return true quando algum fator é o constante i.
 */
bool contains_imaginary(const Expression& exponent) {
  for (const Expression& factor : flatten_mul_factors(exponent))
    if (is_constant_named(factor, "I")) return true;
  return false;
}

struct StrippedExponent {
  Expression exponent;
  Rational scale;
};

/**
 * @details Remove o token i de um expoente reportando o escalar raspado separadamente.
 * @param exponent Expoente inspecionado.
 * @return Expoente sem o token i e escalar raspado quando há resto; nullopt quando o expoente é só i.
 */
std::optional<StrippedExponent> strip_imaginary(const Expression& exponent) {
  std::vector<Expression> rest;
  Rational multiplier(1);
  for (const Expression& factor : flatten_mul_factors(exponent)) {
    if (is_constant_named(factor, "I")) continue;
    const auto literal = factor.try_rational();
    if (literal) multiplier = canon_rat_mul(multiplier, *literal);
    else rest.push_back(factor);
  }
  if (rest.empty()) return std::nullopt;
  // k fica SEPARADO do coeficiente externo (que permanece o fator literal 1/2)
  return StrippedExponent{rest.size() == 1 ? rest[0] : make_mul(rest), multiplier};
}

/**
 * @details Achata um produto em sua lista de fatores.
 * @param expr Expressão achatada.
 * @return Fatores do produto em ordem, sem achatar outros tipos de nó.
 */
std::vector<Expression> flatten_mul_factors(const Expression& expr) {
  std::vector<Expression> factors;
  canon_flatten(expr, identity_of(AlgebraicNodeType::Mul), factors);
  return factors;
}

/**
 * @details Reconhece uma soma de dois expoentes com expoentes opostos para montar a forma de Euler.
 * @param sum Soma inspecionada.
 * @param shape Forma de Euler já acumulada (coeficiente e fator 1/i preservados).
 * @return Forma de Euler completada somente para dois expoentes opostos com sinais consistentes; nullopt caso contrário.
 */
std::optional<EulerShape> peel_add_summand(const Expression& sum, const EulerShape& shape) {
  std::vector<Expression> terms;
  canon_flatten(sum, identity_of(AlgebraicNodeType::Add), terms);
  if (terms.size() != 2) return std::nullopt;
  const auto first = peel_exp_term(terms[0]);
  if (!first) return std::nullopt;
  const auto second = peel_exp_term(terms[1]);
  if (!second) return std::nullopt;
  if (!expr_equal(second->exponent, negated_argument(first->exponent))) return std::nullopt;
  EulerShape result = shape;
  result.alternating = second->sign != first->sign;
  result.circular = contains_imaginary(first->exponent);
  Expression first_exponent = first->exponent;
  if (result.circular) {
    const auto stripped = strip_imaginary(first_exponent);
    if (!stripped) return std::nullopt;
    first_exponent = stripped->exponent;
    result.scale = stripped->scale;
  }
  result.angle = first_exponent;
  return result;
}

/**
 * @details Reconhece uma expressão como imagem da forma exponencial de Euler de uma função trigonométrica.
 * @param node Expressão candidata.
 * @return EulerShape com coeficiente, ângulo e espécie quando a forma é reconhecida; nullopt caso contrário.
 */
std::optional<EulerShape> parse_euler(const Expression& node) {
  std::vector<Expression> factors;
  canon_flatten(node, identity_of(AlgebraicNodeType::Mul), factors);
  EulerShape shape;
  shape.coefficient = Rational(1);
  const Expression* summand = nullptr;
  for (const Expression& factor : factors) {
    const auto literal = factor.try_rational();
    if (literal) {
      shape.coefficient = canon_rat_mul(shape.coefficient, *literal);
    } else if (expr_equal(factor, imaginary_inverse())) {
      shape.inverted_i = true;
    } else if (factor.type() == identity_of(AlgebraicNodeType::Add) && !summand) {
      summand = &factor;
    } else {
      return std::nullopt;
    }
  }
  if (!summand) return std::nullopt;
  return peel_add_summand(*summand, shape);
}

/**
 * @details Monta o ângulo escalado circular sin/cos(k*u) de uma forma de Euler.
 * @param shape Forma de Euler analisada.
 * @return k*u para k inteiro literal não nulo; nullopt para k fracionário, simbólico ou zero.
 */
std::optional<Expression> scaled_circular_angle(const EulerShape& shape) {
  const Rational& k = shape.scale;
  if (!k.is_integer() || k.is_zero()) return std::nullopt;
  if (k.is_one()) return shape.angle;   // borda k=1: ângulo estruturalmente idêntico ao PRE
  return make_mul({canon_rat_expr(k), shape.angle});
}

/**
 * @details Reconstrói uma função trigonométrica a partir de uma forma de Euler reconhecida.
 * @param shape Forma de Euler analisada.
 * @return Função Sin, Cos, Sinh ou Cosh correspondente quando coeficiente e fator imaginário são consistentes; nullopt caso contrário.
 */
std::optional<Expression> assemble_trig(const EulerShape& shape) {
  const Rational expected_half = Rational(1, 2);
  if (shape.coefficient != expected_half) return std::nullopt;   // só a forma canônica exata
  // Consistência do fator 1/i com a espécie: só sen(o circular alternante) usa 1/(2i).
  const bool consistent = shape.inverted_i == (shape.circular && shape.alternating);
  if (!consistent) return std::nullopt;
  if (shape.circular) {
    const auto angle = scaled_circular_angle(shape);
    if (!angle) return std::nullopt;
    return make_fn(shape.alternating ? FnKind::Sin : FnKind::Cos, {*angle});
  }
  return make_fn(shape.alternating ? FnKind::Sinh : FnKind::Cosh, {shape.angle});
}

struct ImaginaryTerm {
  bool is_imaginary = false;
  Expression contribution;
};

/**
 * @details Separa um termo de expoente em contribuição imaginária (restante após remover
 * exatamente um fator constant("I")) ou termo real (sem o fator).
 * @param term Termo do expoente inspecionado (Mul achatado ou folha).
 * @return is_imaginary true quando o termo carrega exatamente um fator I tipado,
 *         com contribution o resto sem o I (number(1) se o termo é só I), ou o
 *         termo intacto quando real; nullopt quando há dois ou mais fatores I
 *         tipados no mesmo produto (recusa: o coeficiente de I seria ambíguo).
 *         symbol("i") não é I tipado (DEC-02) e o termo segue real.
 */
std::optional<ImaginaryTerm> split_imaginary_term(const Expression& term) {
  std::vector<Expression> rest;
  std::size_t i_count = 0;
  for (const Expression& factor : flatten_mul_factors(term)) {
    if (is_constant_named(factor, "I")) {
      ++i_count;
      continue;
    }
    rest.push_back(factor);
  }
  if (i_count > 1) return std::nullopt;
  if (i_count != 1) return ImaginaryTerm{false, term};
  return ImaginaryTerm{true, rest.empty() ? number(1)
                                         : (rest.size() == 1 ? rest.front() : make_mul(rest))};
}

struct ImaginaryExponent {
  Expression angle;
  Expression real_part;
  bool has_real = false;
};

/**
 * @details Separa um expoente em parte imaginária I·a e parte real b, somando as
 * contribuições de cada termo de Add (ou o expoente único).
 * @param exponent Expoente inspecionado.
 * @return angle = a (soma das contribuições imaginárias sem o I), real_part = b
 *         quando has_real (há pelo menos um termo sem fator I); nullopt quando
 *         não há parte imaginária tipada ou algum termo tem dois ou mais
 *         fatores I (recusa honesta: expoente real ou ambíguo).
 */
std::optional<ImaginaryExponent> split_imaginary_exponent(const Expression& exponent) {
  std::vector<Expression> terms;
  canon_flatten(exponent, identity_of(AlgebraicNodeType::Add), terms);
  std::vector<Expression> angle_terms;
  std::vector<Expression> real_terms;
  for (const Expression& term : terms) {
    const auto split = split_imaginary_term(term);
    if (!split) return std::nullopt;
    (split->is_imaginary ? angle_terms : real_terms).push_back(split->contribution);
  }
  if (angle_terms.empty()) return std::nullopt;
  const bool has_real = !real_terms.empty();
  return ImaginaryExponent{
      angle_terms.size() == 1 ? angle_terms.front() : make_add(angle_terms),
      has_real ? (real_terms.size() == 1 ? real_terms.front() : make_add(real_terms))
               : Expression(),
      has_real};
}

/**
 * @details Escala uma expressão por um inteiro literal (n == 1 deixa intacta).
 * @param expr Expressão escalada.
 * @param n Fator inteiro.
 * @return n·expr, ou expr quando n == 1.
 */
Expression scale_by_integer(const Expression& expr, long long n) {
  return n == 1 ? expr : make_mul({number(n), expr});
}

/**
 * @details Monta o lado trigonométrico de Euler cos(a) + I·sin(a) com a unidade
 * imaginária tipada constant("I").
 * @param angle Ângulo a.
 * @return cos(a) + I·sin(a).
 */
Expression euler_trig_part(const Expression& angle) {
  return make_add({make_fn(FnKind::Cos, {angle}),
                   make_mul({constant("I"), make_fn(FnKind::Sin, {angle})})});
}

/**
 * @details Converte exp(b + I·a) → exp(b)·(cos(a) + I·sin(a)) (ou só cos(a) + I·sin(a)
 * quando b está ausente) pela identidade de Euler.
 * @param node Nó Fn candidato.
 * @return Forma trigonométrica quando o expoente tem parte imaginária tipada;
 *         nullopt caso contrário (expoente real, I duplo ou fora da forma).
 */
std::optional<Expression> single_exp_to_trig(const Expression& node) {
  if (node.type() != identity_of(FunctionalNodeType::Fn) || node.fn_kind() != FnKind::Exp ||
      ast_arg_count(node) != 1)
    return std::nullopt;
  const auto split = split_imaginary_exponent(ast_arg_at(node, 0));
  if (!split) return std::nullopt;
  const Expression trig_part = euler_trig_part(split->angle);
  return split->has_real ? make_mul({make_fn(FnKind::Exp, {split->real_part}), trig_part})
                         : trig_part;
}

/**
 * @details Converte exp(b + I·a)^n → exp(n·b)·(cos(n·a) + I·sin(n·a)) para expoente
 * inteiro literal n ≠ 0 (só cos(n·a) + I·sin(n·a) quando b está ausente).
 * @param node Nó Pow candidato.
 * @return Forma trigonométrica quando a base é exp com parte imaginária tipada e o
 *         expoente é inteiro literal não nulo; nullopt caso contrário. n == 0 fica
 *         intacto (conservadorismo: só os potências especificados são reescritos).
 */
std::optional<Expression> exp_power_to_trig(const Expression& node) {
  if (node.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(node) != 2)
    return std::nullopt;
  const Expression base = ast_arg_at(node, 0);
  if (base.type() != identity_of(FunctionalNodeType::Fn) || base.fn_kind() != FnKind::Exp ||
      ast_arg_count(base) != 1)
    return std::nullopt;
  const auto exponent_value = ast_arg_at(node, 1).try_rational();
  if (!exponent_value || !exponent_value->is_integer() ||
      !exponent_value->numerator().fits_long_long())
    return std::nullopt;
  const long long n = exponent_value->numerator().to_long_long();
  if (n == 0) return std::nullopt;
  const auto split = split_imaginary_exponent(ast_arg_at(base, 0));
  if (!split) return std::nullopt;
  const Expression trig_part = euler_trig_part(scale_by_integer(split->angle, n));
  return split->has_real ? make_mul({make_fn(FnKind::Exp, {scale_by_integer(split->real_part, n)}), trig_part})
                         : trig_part;
}

/**
 * @details Converte recursivamente uma árvore de formas exponenciais de Euler de volta a funções trigonométricas.
 * @param expr Árvore convertida.
 * @return Árvore com as formas reconhecidas convertidas; entrada preservada quando nada muda.
 */
Expression to_trig_tree(const Expression& expr) {
  if (expr.is_null()) return expr;
  // Switch por família -> subtipo (guarda de Evaluation: Inactive/Hold).
  switch (expr.type().family) {
    case NodeFamily::Numeric:
    case NodeFamily::Atomic:
    case NodeFamily::Algebraic:
    case NodeFamily::Functional:
    case NodeFamily::Structural:
    case NodeFamily::Calculus:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Inactive: return expr;  // inerte: nunca desce
        case EvaluationNodeType::Hold: {
    std::vector<Expression> children;
    bool changed = false;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const Expression arg = ast_arg_at(expr, i);
      const Expression next = hold_child_evaluated(expr, i) ? to_trig_tree(arg) : arg;
      changed = changed || next != arg;
      children.push_back(next);
    }
    return changed ? rebuild_with(expr, children) : expr;  // HoldFirst/HoldRest: só posições avaliadas
        }
        case EvaluationNodeType::Count: break;
      }
      break;
  }
  // Exponencial única / potência inteira ANTES da descida: recursar primeiro
  // dobraria a base exp(I·a) em trig e perderia a potência exp(I·a)^n.
  if (auto hit = exp_power_to_trig(expr)) return *hit;
  if (auto hit = single_exp_to_trig(expr)) return *hit;
  // Potência de exp com parte imaginária que NÃO converteu (expoente não inteiro
  // ou n == 0): devolve intacta SEM descer na base — reescrever só o núcleo
  // exp(I·a) dentro de exp(I·a)^n (n fracionário) mudaria a forma especificada.
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    const Expression base = ast_arg_at(expr, 0);
    if (base.type() == identity_of(FunctionalNodeType::Fn) && base.fn_kind() == FnKind::Exp &&
        ast_arg_count(base) == 1) {
      if (split_imaginary_exponent(ast_arg_at(base, 0))) return expr;
    }
  }
  const auto shape = parse_euler(expr);
  if (shape && assemble_trig(*shape)) return *assemble_trig(*shape);
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const Expression next = to_trig_tree(arg);
    changed = changed || next != arg;
    children.push_back(next);
  }
  return changed ? rebuild_with(expr, children) : expr;
}

}  // namespace

/**
 * @details Expande somas de argumentos trigonométricos.
 * @param expression Expressão expandida.
 * @return Resultado de expand_tree.
 */
Expression trig_expand(const Expression& expression) { return expand_tree(expression); }

// --- TRG-04: trig_factor (fatoração de anel sobre átomos trigonométricos) -------------
// INTERPRETAÇÃO DE CONTRATO (conservadora, arbitrada): trig_factor é FATORAÇÃO ALGÉBRICA pura —
// a expressão entra como polinômio sobre ÁTOMOS opacos {sin t, cos t, tan t, sinh t, cosh t,
// tanh t} e sai fatorada pelo pipeline canônico compartilhado (conteúdo de Gauss, try-division
// por raízes racionais e diferença de quadrados multivariada — ef::factorize de factor.cpp) MAIS
// extração do GCD de monômios (fator comum entre termos, ex.: s·c+s² -> s·(c+s)).
// COLAPSAR ÂNGULO-DUPLO (cos²x−sin²x -> −cos 2x; 1−cos 2x -> 2sen²x) NÃO pertence a esta porta:
// essas identidades já têm porta estabelecida em simplify/trig_reduce/refine (trig_identities);
// criar uma segunda porta para a MESMA identidade seria drift futuro (fila: extensão aditiva
// reservada, decisão registrada com o orquestrador). Soundness INCONDICIONAL: todas as regras são
// identidades de anel — nenhuma exige hipótese de domínio (DEC-04/DEC-09 não participam).
// Entrada não-trig ou fora do domínio polinomial permanece FIEL (D3, ausência honesta).
namespace {

/**
 * @details Testa se um FnKind pertence à família trigonométrica ou hiperbólica de expansão.
 * @param kind FnKind consultado.
 * @return true somente para os FnKind da família do catálogo.
 */
bool trig_family(FnKind kind) {
  // [CAT-C] duplicata literal do gate de addition_fn_rule fundida no CATÁLOGO (TRA-04 ≡ TRA-09):
  // UM critério consultável, mesmo conjunto {Sen,cos,tan,sinh,cosh,tanh} de antes.
  return internal::fn_in_family(kind, internal::kTrigExpansionMates);
}

/**
 * @details Testa se uma árvore contém alguma função da família trigonométrica em qualquer profundidade.
 * @param expression Árvore inspecionada.
 * @return true somente quando há Fn de família trig/hiperbólica.
 */
bool has_trig_fn_surface(const Expression& expression) {
  if (expression.is_null()) return false;
  if (expression.type() == identity_of(FunctionalNodeType::Fn) && trig_family(expression.fn_kind())) return true;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
    if (has_trig_fn_surface(ast_arg_at(expression, i))) return true;
  return false;
}

/**
 * @details Calcula o conteúdo monomial mínimo coordenada a coordenada de um polinômio.
 * @param poly Polinômio consultado.
 * @return Expoente mínimo por chave-átomo, tratando ausência como zero.
 */
MonoKey monomial_content(const CanonPoly& poly) {
  // [ALLOC-R1] o universo de chaves agora e uma lista de AtomIds ordenada pela ordem Lexica
  // do CONTEUDO das chaves (atom_key_less reproduz o operador< historico das strings):
  // mesma ordem, sem construir/copiar nenhuma string.
  std::vector<AtomId> keys;
  for (const auto& entry : poly)
    for (const auto& pair : entry.first) keys.push_back(pair.first);
  std::sort(keys.begin(), keys.end(),
            [](AtomId left, AtomId right) { return atom_key_less(left, right); });
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
  MonoKey gcd;
  for (const AtomId key : keys) {
    long long minimum = INT_MAX;
    for (const auto& entry : poly) {
      long long exponent = 0;
      for (const auto& pair : entry.first)
        if (pair.first == key) exponent = pair.second;   // igualdade de id (univoca na tabela)
      minimum = std::min(minimum, exponent);
    }
    if (minimum > 0)
      gcd.emplace_back(key, static_cast<std::uint32_t>(minimum));
  }
  return gcd;
}

/**
 * @details Divide cada monômio pelo conteúdo monomial comum.
 * @param poly Polinômio dividido.
 * @param common Conteúdo monomial comum.
 * @return Quociente monômio a monômio; o resto é sempre >= 0 por construção.
 */
CanonPoly strip_monomial(const CanonPoly& poly, const MonoKey& common) {
  CanonPoly quotient;
  for (const auto& entry : poly) {
    MonoKey rest;
    for (const auto& pair : entry.first) {
      long long removed = 0;
      for (const auto& factor : common)
        if (factor.first == pair.first) removed = factor.second;   // [ALLOC-R1] igualdade de id
      // Expoente em largo: conteudo e sempre minimo por chave, resto >= 0 (invariante local).
      if (static_cast<long long>(pair.second) - removed > 0)
        rest.emplace_back(pair.first,
                          static_cast<std::uint32_t>(pair.second - removed));
    }
    quotient[rest] = entry.second;
  }
  return quotient;
}

/**
 * @details Reconstrói as peças fatoradas como fatores do produto final.
 * @param pieces Peças fatoradas reconstruídas.
 * @param atoms Registro de átomos para reconstrução.
 * @return Fatores reconstruídos; peças nulas ou unitárias são omitidas e expoentes maiores que 1 viram potências.
 */
std::vector<Expression> push_factored_pieces(const std::vector<ef::FactorPiece>& pieces,
                                             const CanonAtoms& atoms) {
  std::vector<Expression> parts;
  for (const ef::FactorPiece& piece : pieces) {
    const auto base = ef::rebuild(piece.poly, atoms);
    if (!base || *base == number(1)) continue;   // unidade: não aparece no produto
    parts.push_back(piece.exponent > 1 ? make_pow(*base, number(piece.exponent)) : *base);
  }
  return parts;
}

/**
 * @details Monta as peças fatoradas em ordem determinística.
 * @param factored Resultado de fatoração.
 * @param common Conteúdo monomial comum.
 * @param atoms Registro de átomos.
 * @return Fatores em ordem: conteúdo racional, conteúdo monomial e peças fatoradas.
 */
std::vector<Expression> collect_trig_factors(const ef::FactorResult& factored,
                                             const MonoKey& common, const CanonAtoms& atoms) {
  std::vector<Expression> parts;
  const Rational unit(static_cast<long long>(1));
  if (!(factored.content == unit)) parts.push_back(canon_rat_expr(factored.content));
  if (!common.empty())
    if (const auto common_factor = ef::rebuild(CanonPoly{{common, unit}}, atoms))
      parts.push_back(*common_factor);
  const auto pieces = push_factored_pieces(factored.pieces, atoms);
  parts.insert(parts.end(), pieces.begin(), pieces.end());
  return parts;
}

// [B4/DES12-F] VERSÃO ROTULADA do pipeline: MESMA aritmética e MESMA ordem de checagens, agora com
// o motivo canônico em cada sítio. `value` carrega SEMPRE o que a face pública devolve hoje
// (identidade fiel quando não há forma montável), logo a API pura continua intacta por construção.
struct TrigFactorResult {
  Expression value;
  FailureKind failure = FailureKind::None;
  FailureDetail reason = FailureDetail::None;
};

/**
 * @details Fatora uma expressão sobre átomos trigonométricos rotulando o motivo de ausência.
 * @param expression Expressão fatorada.
 * @return TrigFactorResult com o valor fatorado em sucesso, ou com a entrada fiel e o motivo nomeado da recusa.
 */
TrigFactorResult trig_factor_labeled(const Expression& expression) {
  TrigFactorResult out;
  out.value = expression;                                          // identidade fiel por padrão (D3)
  if (!has_trig_fn_surface(expression)) {                             // não-trig: domínio de factor()
    out.failure = FailureKind::InvalidArgument;
    out.reason = FailureDetail::OutsideTrigFamily;
    return out;
  }
  const auto normalized = ef::normalize(expression, Assumptions{});
  if (!normalized || canon_is_zero(normalized->poly)) {            // ausências honestas
    out.failure = FailureKind::InvalidArgument;
    out.reason = FailureDetail::OutsidePolynomialDomain;
    return out;
  }
  const MonoKey common = monomial_content(normalized->poly);
  CanonBudget budget{ef::kDefaultBudget};
  const CanonPoly quotient =
      common.empty() ? normalized->poly : strip_monomial(normalized->poly, common);
  const auto factored = ef::factorize(quotient, budget);
  // Varredura interrompida POR ORÇAMENTO nunca se publica como fatoração completa (ALG-BUDGET-PARTIAL).
  if (!factored) {
    out.failure = FailureKind::ResourceLimit;
    out.reason = FailureDetail::ScanInterruptedByBudget;
    return out;
  }
  const auto parts = collect_trig_factors(*factored, common, normalized->atoms);
  if (parts.empty()) return out;   // nada a montar => identidade legítima classe-L (NÃO é recusa)
  out.value = parts.size() == 1 ? parts.front() : make_mul(parts);
  return out;
}

}  // namespace

/**
 * @details Fatora uma expressão trigonométrica sobre átomos trigonométricos.
 * @param expression Expressão fatorada.
 * @return Valor de trig_factor_labeled; fiel à entrada fora do domínio ou superfície.
 */
Expression trig_factor(const Expression& expression) {
  return trig_factor_labeled(expression).value;   // fora do domínio/superfície => fiel (D3)
}

/**
 * @details Relata a fatoração trigonométrica com canal estruturado de recusa.
 * @param expression Expressão fatorada.
 * @return FrontierReport de trig_factor_labeled com motivo nomeado em recusa.
 */
FrontierReport trig_factor_report(const Expression& expression) {
  const TrigFactorResult result = trig_factor_labeled(expression);
  if (result.reason != FailureDetail::None)
    return FrontierReport{expression, result.failure, result.reason};
  return FrontierReport{result.value, FailureKind::None, FailureDetail::None};
}

/**
 * @details Reduz potências trigonométricas e recombina somas quando há ganho estrito.
 * @param expression Expressão reduzida.
 * @return Forma recombinada quando há ganho estrito; caso contrário, a forma reduzida.
 */
Expression trig_reduce(const Expression& expression) {
  const Expression reduced = reduce_tree(expression);
  if (const auto recomposed = recombine_add_sums(reduced)) return *recomposed;
  return reduced;   // sem ganho estrito: forma reduzida permanece (ausência honesta)
}

/**
 * @details Converte funções trigonométricas para suas definições exponenciais.
 * @param expression Expressão convertida.
 * @return Resultado de to_exp_tree.
 */
Expression trig_to_exp(const Expression& expression) { return to_exp_tree(expression); }

/**
 * @details Converte exponenciais em funções trigonométricas.
 * @param expression Expressão convertida.
 * @return Resultado de to_trig_tree.
 */
Expression exp_to_trig(const Expression& expression) { return to_trig_tree(expression); }

// --- T03 (GAP): expansao de potencias GUARDADA por hypotheses ----------------
// Politicas sound, sem motor de inferencia: as provas vem direto da colecao Assumptions
// (igualdade estrutural). Sem prova demonstrada a transformacao nao ocorre (ausencia honesta).
namespace {

/**
 * @details Testa se um expoente é demonstravelmente inteiro por hipótese ou literal.
 * @param exponent Expoente consultado.
 * @param assume Hipóteses consultadas.
 * @return true quando há Integer declarada ou o literal é inteiro.
 */
bool integer_proof(const Expression& exponent, const Assumptions& assume) {
  if (assume.has_integer(exponent)) return true;
  const auto value = exponent.try_rational();
  return value && value->is_integer();
}

/**
 * @details Distribui uma potência sobre um produto sob fatores positivos ou expoente inteiro.
 * @param base Base produto.
 * @param exponent Expoente consultado.
 * @param assume Hipóteses consultadas.
 * @return Produto das potências dos fatores; nullopt fora das guardas.
 */
std::optional<Expression> product_power_mul_rule(const Expression& base, const Expression& exponent,
                                             const Assumptions& assume) {
  if (base.type() != identity_of(AlgebraicNodeType::Mul) || ast_arg_count(base) < 2) return std::nullopt;
  bool positive_factors = true;
  for (std::size_t i = 0; i < ast_arg_count(base); ++i) {
    if (!assume.has_positive(ast_arg_at(base, i))) {
      positive_factors = false;
      break;
    }
  }
  if (!positive_factors && !integer_proof(exponent, assume)) return std::nullopt;
  std::vector<Expression> parts;
  for (std::size_t i = 0; i < ast_arg_count(base); ++i)
    parts.push_back(make_pow(ast_arg_at(base, i), exponent));
  return make_mul(parts);
}

/**
 * @details Colapsa uma potência aninhada sob base positiva.
 * @param node Nó Pow consultado.
 * @param assume Hipóteses consultadas.
 * @return Base elevada ao produto dos expoentes racionais; nullopt sem positividade ou expoentes racionais.
 */
std::optional<Expression> nested_power_rule(const Expression& node, const Assumptions& assume) {
  if (node.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(node) != 2) return std::nullopt;
  const Expression inner = ast_arg_at(node, 0);
  if (inner.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(inner) != 2) return std::nullopt;
  const Expression root = ast_arg_at(inner, 0);
  if (!assume.has_positive(root)) return std::nullopt;
  const auto m = ast_arg_at(inner, 1).try_rational();
  const auto n = ast_arg_at(node, 1).try_rational();
  if (!m || !n) return std::nullopt;
  return make_pow(root, rational(m->numerator() * n->numerator(),
                                 m->denominator() * n->denominator()));
}

/**
 * @details Aplica as regras de potência guardadas recursivamente.
 * @param expr Expressão percorrida.
 * @param assume Hipóteses consultadas.
 * @return Expressão com as regras aplicadas nos filhos e no nó atual; nós fora das guardas permanecem fiéis.
 */
Expression power_tree(const Expression& expr, const Assumptions& assume) {
  if (expr.is_null()) return expr;
  // Switch por família -> subtipo (guarda de Evaluation: Inactive/Hold).
  switch (expr.type().family) {
    case NodeFamily::Numeric:
    case NodeFamily::Atomic:
    case NodeFamily::Algebraic:
    case NodeFamily::Functional:
    case NodeFamily::Structural:
    case NodeFamily::Calculus:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Inactive: return expr;  // inerte: nunca desce
        case EvaluationNodeType::Hold: {
    std::vector<Expression> children;
    bool changed = false;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const Expression arg = ast_arg_at(expr, i);
      const Expression next = hold_child_evaluated(expr, i) ? power_tree(arg, assume) : arg;
      changed = changed || next != arg;
      children.push_back(next);
    }
    return changed ? rebuild_with(expr, children) : expr;  // HoldFirst/HoldRest: só posições avaliadas
        }
        case EvaluationNodeType::Count: break;
      }
      break;
  }
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const Expression next = power_tree(arg, assume);
    changed = changed || next != arg;
    children.push_back(next);
  }
  const Expression base = changed ? rebuild_with(expr, children) : expr;
  if (base.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(base) == 2) {
    if (auto hit = product_power_mul_rule(ast_arg_at(base, 0), ast_arg_at(base, 1), assume)) return *hit;
    if (auto hit = nested_power_rule(base, assume)) return *hit;
  }
  return base;
}

/**
 * @details Extrai o radicando de uma raiz quadrada provadamente positiva.
 * @param factor Fator consultado.
 * @param assume Hipóteses consultadas.
 * @return Radicando somente para raiz quadrada com base provadamente positiva; nullopt caso contrário.
 */
std::optional<Expression> radicand_of_pow_root(const Expression& factor, const Assumptions& assume) {
  if (factor.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(factor) != 2)
    return std::nullopt;
  const auto exponent = ast_arg_at(factor, 1).try_rational();
  if (!exponent || *exponent != Rational(1, 2)) return std::nullopt;
  const Expression base = ast_arg_at(factor, 0);
  if (!assume.has_positive(base)) return std::nullopt;
  return base;
}

/**
 * @details Funde raízes quadradas positivas de um Mul em uma raiz do produto.
 * @param node Nó Mul consultado.
 * @param assume Hipóteses consultadas.
 * @return Raiz fundida (mantendo os outros fatores) quando há ao menos duas
 * raízes positivas; nullopt caso contrário. Radicandos literais racionais
 * dobram em um único literal (sqrt(2)*sqrt(3) -> sqrt(6)).
 */
std::optional<Expression> fuse_root_mul_factors(const Expression& node, const Assumptions& assume) {
  if (node.type() != identity_of(AlgebraicNodeType::Mul) || ast_arg_count(node) < 2)
    return std::nullopt;
  std::vector<Expression> radicands;
  std::size_t first_root = static_cast<std::size_t>(-1);
  for (std::size_t i = 0; i < ast_arg_count(node); ++i) {
    if (const auto radicand = radicand_of_pow_root(ast_arg_at(node, i), assume)) {
      if (first_root == static_cast<std::size_t>(-1)) first_root = i;
      radicands.push_back(*radicand);
    }
  }
  if (radicands.size() < 2) return std::nullopt;
  Expression fused;
  bool all_literal = true;
  Integer numerator_product(1);
  Integer denominator_product(1);
  for (const Expression& radicand : radicands) {
    const auto value = radicand.try_rational();
    if (!value) {
      all_literal = false;
      break;
    }
    numerator_product = numerator_product * value->numerator();
    denominator_product = denominator_product * value->denominator();
  }
  if (all_literal) {
    fused = make_pow(rational(numerator_product, denominator_product), rational(1, 2));
  } else {
    const Expression product = radicands.size() == 1 ? radicands.front() : make_mul(radicands);
    fused = make_pow(product, rational(1, 2));
  }
  std::vector<Expression> parts;
  for (std::size_t i = 0; i < ast_arg_count(node); ++i) {
    if (i == first_root) {
      parts.push_back(fused);
      continue;
    }
    if (!radicand_of_pow_root(ast_arg_at(node, i), assume)) parts.push_back(ast_arg_at(node, i));
  }
  return parts.size() == 1 ? parts.front() : make_mul(parts);
}

/**
 * @details Percorre a árvore deninhando potências e fundindo raízes positivas.
 * @param expr Expressão percorrida.
 * @param assume Hipóteses consultadas.
 * @return Expressão deninhada; distribuição em Pow tem precedência sobre a
 * fusão em Mul (uma forma produzida por power_tree não é re-fundida).
 */
Expression powdenest_tree(const Expression& expr, const Assumptions& assume) {
  if (expr.is_null()) return expr;
  switch (expr.type().family) {
    case NodeFamily::Numeric:
    case NodeFamily::Atomic:
    case NodeFamily::Algebraic:
    case NodeFamily::Functional:
    case NodeFamily::Structural:
    case NodeFamily::Calculus:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Inactive: return expr;
        case EvaluationNodeType::Hold: {
          std::vector<Expression> children;
          bool changed = false;
          for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
            const Expression arg = ast_arg_at(expr, i);
            const Expression next = hold_child_evaluated(expr, i) ? powdenest_tree(arg, assume) : arg;
            changed = changed || next != arg;
            children.push_back(next);
          }
          return changed ? rebuild_with(expr, children) : expr;
        }
        case EvaluationNodeType::Count: break;
      }
      break;
  }
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const Expression next = powdenest_tree(arg, assume);
    changed = changed || next != arg;
    children.push_back(next);
  }
  const Expression base = changed ? rebuild_with(expr, children) : expr;
  if (base.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(base) == 2) {
    if (auto hit = product_power_mul_rule(ast_arg_at(base, 0), ast_arg_at(base, 1), assume)) return *hit;
    if (auto hit = nested_power_rule(base, assume)) return *hit;
  }
  if (base.type() == identity_of(AlgebraicNodeType::Mul))
    if (auto hit = fuse_root_mul_factors(base, assume)) return *hit;
  return base;
}

// --- [DEC-02] Desaninhamento sqrt/cbrt só com prova de sinal/ramo -------------------
// √ (a ± b√d) = √x ± √y com x+y = a e 4xy = b²d: discriminante a²-b²d
// quadrado perfeito racional e x,y ≥ 0 (a ≥ 0). O sinal segue b e a ordem
// x ≥ y, logo o resultado é ≥ 0 (ramo principal). ∛(a ± b√d) = u + v√d
// exige cubo exato de a²-d·b² e radicando provadamente positivo (ramo
// principal só é real positivo); cubo negativo fica fiel. Sem as provas
// exatas, a forma permanece intacta.
constexpr long long kDenestRootBudget = 512;

std::optional<Rational> exact_nth_root_rational(const Rational& value, unsigned degree) {
  if (value.is_negative()) {
    if (degree % 2U == 0U) return std::nullopt;
    const auto root = detail::rational_nth_root(canon_rat_neg(value), degree, kDenestRootBudget);
    return root ? std::optional<Rational>(canon_rat_neg(*root)) : std::nullopt;
  }
  return detail::rational_nth_root(value, degree, kDenestRootBudget);
}

Expression sqrt_of_rational(const Rational& value) {
  if (const auto root = exact_nth_root_rational(value, 2)) return canon_rat_expr(*root);
  return make_pow(canon_rat_expr(value), rational(1, 2));
}

Expression neg_sqrt_of_rational(const Rational& value) {
  if (const auto root = exact_nth_root_rational(value, 2)) return canon_rat_expr(canon_rat_neg(*root));
  return make_mul({number(-1), make_pow(canon_rat_expr(value), rational(1, 2))});
}

struct SqrtTerm {
  Rational coefficient;
  Rational d;
};

std::optional<SqrtTerm> parse_sqrt_term(const Expression& term) {
  if (term.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(term) == 2) {
    const auto exponent = ast_arg_at(term, 1).try_rational();
    const auto d = ast_arg_at(term, 0).try_rational();
    if (exponent && *exponent == Rational(1, 2) && d) return SqrtTerm{Rational(1), *d};
    return std::nullopt;
  }
  if (term.type() != identity_of(AlgebraicNodeType::Mul) || ast_arg_count(term) < 2) return std::nullopt;
  Rational coefficient_product = Rational(1);
  bool saw_sqrt = false;
  Rational d;
  for (std::size_t i = 0; i < ast_arg_count(term); ++i) {
    const Expression factor = ast_arg_at(term, i);
    if (const auto literal = factor.try_rational()) {
      coefficient_product = canon_rat_mul(coefficient_product, *literal);
      continue;
    }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      const auto d_value = ast_arg_at(factor, 0).try_rational();
      if (!saw_sqrt && exponent && *exponent == Rational(1, 2) && d_value) {
        saw_sqrt = true;
        d = *d_value;
        continue;
      }
    }
    return std::nullopt;
  }
  if (!saw_sqrt) return std::nullopt;
  return SqrtTerm{coefficient_product, d};
}

struct RadicandAdd {
  Rational a;
  Rational b;
  Rational d;
};

std::optional<RadicandAdd> parse_radicand_add(const Expression& base) {
  if (base.type() != identity_of(AlgebraicNodeType::Add) || ast_arg_count(base) != 2) return std::nullopt;
  const Expression first = ast_arg_at(base, 0);
  const Expression second = ast_arg_at(base, 1);
  if (const auto literal = first.try_rational()) {
    const auto parsed = parse_sqrt_term(second);
    if (!parsed || parsed->coefficient.is_zero()) return std::nullopt;
    return RadicandAdd{*literal, parsed->coefficient, parsed->d};
  }
  if (const auto literal = second.try_rational()) {
    const auto parsed = parse_sqrt_term(first);
    if (!parsed || parsed->coefficient.is_zero()) return std::nullopt;
    return RadicandAdd{*literal, parsed->coefficient, parsed->d};
  }
  return std::nullopt;
}

std::optional<Expression> denest_sqrt_node(const Expression& node) {
  if (const auto literal = ast_arg_at(node, 0).try_rational()) {
    if (literal->sign() >= 0)
      if (const auto root = exact_nth_root_rational(*literal, 2)) return canon_rat_expr(*root);
    return std::nullopt;
  }
  const auto radicand = parse_radicand_add(ast_arg_at(node, 0));
  if (!radicand || radicand->d.sign() <= 0) return std::nullopt;
  const Rational a = radicand->a;
  const Rational b = radicand->b;
  const Rational d = radicand->d;
  if (const auto inner_root = exact_nth_root_rational(d, 2)) {
    // √d racional: o radicando vira um racional; só a raiz perfeita desaninha.
    const Rational outer_value = canon_rat_add(a, canon_rat_mul(b, *inner_root));
    if (outer_value.sign() < 0) return std::nullopt;
    return sqrt_of_rational(outer_value);
  }
  if (a.sign() < 0) return std::nullopt;
  const Rational discriminant =
      canon_rat_sub(canon_rat_mul(a, a), canon_rat_mul(canon_rat_mul(b, b), d));
  if (discriminant.sign() < 0) return std::nullopt;
  const auto sqrt_discriminant = exact_nth_root_rational(discriminant, 2);
  if (!sqrt_discriminant) return std::nullopt;
  const auto half = [&](const Rational& value) { return canon_rat_div(value, Rational(2)); };
  const auto x = half(canon_rat_add(a, *sqrt_discriminant));
  const auto y = half(canon_rat_sub(a, *sqrt_discriminant));
  if (!x || !y || x->sign() < 0 || y->sign() < 0) return std::nullopt;
  if (b.sign() > 0) return make_add({sqrt_of_rational(*x), sqrt_of_rational(*y)});
  return make_add({sqrt_of_rational(*x), neg_sqrt_of_rational(*y)});  // x ≥ y: resultado ≥ 0
}

bool radicand_positive_proof(const Rational& a, const Rational& b, const Rational& d) {
  const Rational a_sq = canon_rat_mul(a, a);
  const Rational b_sq_d = canon_rat_mul(canon_rat_mul(b, b), d);
  if (b.sign() > 0) return a.sign() >= 0 || b_sq_d > a_sq;
  if (b.sign() < 0) return a.sign() > 0 && a_sq > b_sq_d;
  return a.sign() > 0;
}

std::vector<long long> positive_divisors(long long n) {
  std::vector<long long> divisors;
  if (n <= 0) return divisors;
  for (long long i = 1; i <= n / i; ++i) {
    if (n % i == 0) {
      divisors.push_back(i);
      if (i != n / i) divisors.push_back(n / i);
    }
  }
  return divisors;
}

std::optional<Expression> denest_cbrt_node(const Expression& node, const Assumptions& assume) {
  const Expression base = ast_arg_at(node, 0);
  if (const auto literal = base.try_rational()) {
    // Cubo perfeito positivo é a raiz principal; negativo fica fiel.
    if (literal->sign() > 0)
      if (const auto root = exact_nth_root_rational(*literal, 3)) return canon_rat_expr(*root);
    return std::nullopt;
  }
  const auto radicand = parse_radicand_add(base);
  if (!radicand || radicand->d.sign() <= 0) return std::nullopt;
  const Rational a = radicand->a;
  const Rational b = radicand->b;
  const Rational d = radicand->d;
  if (const auto inner_root = exact_nth_root_rational(d, 2)) {
    const Rational outer_value = canon_rat_add(a, canon_rat_mul(b, *inner_root));
    // Só o cubo de racional positivo é a raiz principal (real); negativo fica fiel.
    if (outer_value.sign() > 0)
      if (const auto root = exact_nth_root_rational(outer_value, 3)) return canon_rat_expr(*root);
    return make_pow(canon_rat_expr(outer_value), rational(1, 3));
  }
  if (!radicand_positive_proof(a, b, d) && !assume.has_positive(base)) return std::nullopt;
  const Rational norm = canon_rat_sub(canon_rat_mul(a, a), canon_rat_mul(d, canon_rat_mul(b, b)));
  const auto m = exact_nth_root_rational(norm, 3);
  if (!m) return std::nullopt;
  // u resolve 4u³ - 3mu - a = 0 (de (u+v√d)³ = a+b√d e u²-dv² = m).
  // Limpa denominadores: C3 u³ + C1 u + C0 = 0 com C inteiro; raiz racional
  // r/s tem r | C0 e s | C3 (teorema da raiz racional) — enumera-se só isso.
  const Integer da = a.denominator();
  const Integer dm = m->denominator();
  const Integer c3_int = Integer(4) * da * dm;
  const Integer c1_int = Integer(-3) * m->numerator() * da;
  const Integer c0_int = Integer(-1) * a.numerator() * dm;
  if (!c3_int.fits_long_long() || !c0_int.fits_long_long() || !c1_int.fits_long_long())
    return std::nullopt;
  const long long c3 = c3_int.to_long_long();
  const long long c1 = c1_int.to_long_long();
  const long long c0 = c0_int.to_long_long();
  std::vector<long long> numerators;
  if (c0 == 0) {
    numerators.push_back(0);
  } else {
    for (const long long divisor : positive_divisors(c0 < 0 ? -c0 : c0)) {
      numerators.push_back(divisor);
      numerators.push_back(-divisor);
    }
  }
  for (const long long numerator : numerators) {
    for (const long long denominator : positive_divisors(c3 < 0 ? -c3 : c3)) {
      const Rational u(numerator, denominator);
      const Rational u2 = canon_rat_mul(u, u);
      const Rational poly = canon_rat_add(
          canon_rat_add(canon_rat_mul(Rational(c3), canon_rat_mul(u2, u)),
                        canon_rat_mul(Rational(c1), u)),
          Rational(c0));
      if (!poly.is_zero()) continue;
      const auto v_squared = canon_rat_div(canon_rat_sub(u2, *m), d);
      if (!v_squared || v_squared->sign() < 0) continue;
      const auto v_abs = exact_nth_root_rational(*v_squared, 2);
      if (!v_abs) continue;
      const std::vector<Rational> v_candidates =
          v_abs->is_zero() ? std::vector<Rational>{Rational(0)}
                           : std::vector<Rational>{*v_abs, canon_rat_neg(*v_abs)};
      for (const Rational& v : v_candidates) {
        const Rational v2 = canon_rat_mul(v, v);
        const Rational first_part = canon_rat_add(canon_rat_mul(u2, u),
                                                  canon_rat_mul(canon_rat_mul(Rational(3), u),
                                                                canon_rat_mul(v2, d)));
        const Rational second_part = canon_rat_add(canon_rat_mul(canon_rat_mul(Rational(3), u2), v),
                                                   canon_rat_mul(d, canon_rat_mul(v2, v)));
        if (first_part != a || second_part != b) continue;
        if (v.is_zero()) return canon_rat_expr(u);
        const Expression sqrt_d = make_pow(canon_rat_expr(d), rational(1, 2));
        if (u.is_zero()) return make_mul({canon_rat_expr(v), sqrt_d});
        return make_add({canon_rat_expr(u), make_mul({canon_rat_expr(v), sqrt_d})});
      }
    }
  }
  return std::nullopt;
}

Expression denest_radical_tree(const Expression& expr, const Assumptions& assume) {
  if (expr.is_null()) return expr;
  switch (expr.type().family) {
    case NodeFamily::Numeric:
    case NodeFamily::Atomic:
    case NodeFamily::Algebraic:
    case NodeFamily::Functional:
    case NodeFamily::Structural:
    case NodeFamily::Calculus:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Inactive: return expr;
        case EvaluationNodeType::Hold: {
          std::vector<Expression> children;
          bool changed = false;
          for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
            const Expression arg = ast_arg_at(expr, i);
            const Expression next = hold_child_evaluated(expr, i) ? denest_radical_tree(arg, assume) : arg;
            changed = changed || next != arg;
            children.push_back(next);
          }
          return changed ? rebuild_with(expr, children) : expr;
        }
        case EvaluationNodeType::Count: break;
      }
      break;
  }
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const Expression next = denest_radical_tree(arg, assume);
    changed = changed || next != arg;
    children.push_back(next);
  }
  const Expression base = changed ? rebuild_with(expr, children) : expr;
  if (base.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(base) == 2) {
    const auto exponent = ast_arg_at(base, 1).try_rational();
    if (exponent && *exponent == Rational(1, 2))
      if (const auto hit = denest_sqrt_node(base)) return *hit;
    if (exponent && *exponent == Rational(1, 3))
      if (const auto hit = denest_cbrt_node(base, assume)) return *hit;
  }
  return base;
}

// --- [A.4/L-DEC-STACK] function_expand: gamma em argumentos racionais ----------------------
// Regras (exatas, sem hipótese — identidades de Gamma sobre Q):
//   * inteiro positivo n: gamma(n) = (n-1)!  (gamma(1) = gamma(2) = 1, gamma(5) = 24);
//   * meio-inteiro positivo k+1/2 (k >= 0): gamma(k+1/2) = (2k)!/(4^k*k!) * sqrt(pi)
//     (gamma(1/2) = sqrt(pi), gamma(3/2) = sqrt(pi)/2, gamma(5/2) = (3/4)*sqrt(pi));
//   * inteiro <= 0 é POLO de Gamma: recusa honesta — o nó fica intacto;
//   * todo outro racional (1/4, 3/4, 1/3, -1/2, ...) fica intacto: sem forma radical
//     elementar no escopo desta face, e a recorrência gamma(z+1) = z*gamma(z) pertence
//     a simplify (gammasimp), não a esta porta.
// Teto de recurso (mesma disciplina das tabelas de valores especiais): argumento <= 1000
// e numerador/denominador cabendo em long long; acima disso o nó fica intacto. Rational
// é de precisão arbitrária, logo (n-1)! é exato para todo n dentro do teto. DEC-13:
// nenhuma regra dobra 0^0 — o fatorial começa em 1 e o meio-inteiro em k = 0.
constexpr long long kGammaExpandCap = 1000;

/**
 * @details Calcula n! exato em Rational (n >= 0), pela aritmética canônica única.
 * @param n Valor não negativo.
 * @return Fatorial de n.
 */
Rational gamma_factorial_rat(long long n) {
  Rational result(1);
  for (long long k = 2; k <= n; ++k) result = canon_rat_mul(result, Rational(k));
  return result;
}

/**
 * @details Expande um nó Fn Gamma de argumento racional literal pelas regras acima.
 * @param node Nó Fn candidato.
 * @return Forma expandida (fatorial exato ou coeficiente racional vezes sqrt(pi)), ou
 *         std::nullopt quando o argumento não é racional literal coberto (simbólico,
 *         polo, 1/4, 3/4, teto excedido, ...): o chamador mantém o nó intacto.
 */
std::optional<Expression> gamma_rational_expand_node(const Expression& node) {
  if (node.type() != identity_of(FunctionalNodeType::Fn) || node.fn_kind() != FnKind::Gamma ||
      ast_arg_count(node) != 1)
    return std::nullopt;
  const auto literal = ast_arg_at(node, 0).try_rational();
  if (!literal || !literal->numerator().fits_long_long() ||
      !literal->denominator().fits_long_long())
    return std::nullopt;
  const long long num = literal->numerator().to_long_long();
  const long long den = literal->denominator().to_long_long();
  if (den == 1) {
    if (num < 1 || num > kGammaExpandCap) return std::nullopt;  // polo (num <= 0) ou teto
    return canon_rat_expr(gamma_factorial_rat(num - 1));
  }
  if (den == 2 && num > 0 && num % 2 == 1 && num <= 2 * kGammaExpandCap + 1) {
    const long long k = (num - 1) / 2;  // argumento = k + 1/2
    Rational four_pow(1);
    for (long long i = 0; i < k; ++i) four_pow = canon_rat_mul(four_pow, Rational(4));
    const auto coeff = canon_rat_div(gamma_factorial_rat(2 * k),
                                     canon_rat_mul(four_pow, gamma_factorial_rat(k)));
    if (!coeff) return std::nullopt;
    const Expression sqrt_pi = pow(pi(), rational(1, 2));
    return coeff->is_one() ? sqrt_pi : make_mul({canon_rat_expr(*coeff), sqrt_pi});
  }
  return std::nullopt;
}

/**
 * @details Percorre a árvore (bottom-up) expandindo nós Gamma racionais cobertos,
 * respeitando Hold/Inactive como as demais árvores deste arquivo.
 * @param expr Árvore percorrida.
 * @return Árvore com os Gamma cobertos expandidos; nós fora do escopo ficam fiéis.
 */
Expression gamma_expand_tree(const Expression& expr) {
  if (expr.is_null()) return expr;
  switch (expr.type().family) {
    case NodeFamily::Numeric:
    case NodeFamily::Atomic:
    case NodeFamily::Algebraic:
    case NodeFamily::Functional:
    case NodeFamily::Structural:
    case NodeFamily::Calculus:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Inactive: return expr;  // inerte: nunca desce
        case EvaluationNodeType::Hold: {
          std::vector<Expression> children;
          bool changed = false;
          for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
            const Expression arg = ast_arg_at(expr, i);
            const Expression next = hold_child_evaluated(expr, i) ? gamma_expand_tree(arg) : arg;
            changed = changed || next != arg;
            children.push_back(next);
          }
          return changed ? rebuild_with(expr, children) : expr;
        }
        case EvaluationNodeType::Count: break;
      }
      break;
  }
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const Expression next = gamma_expand_tree(arg);
    changed = changed || next != arg;
    children.push_back(next);
  }
  const Expression base = changed ? rebuild_with(expr, children) : expr;
  if (auto hit = gamma_rational_expand_node(base)) return *hit;
  return base;
}

}  // namespace

/**
 * @details Expande fórmulas de adição trigonométricas e distribui sobre a forma nova,
 * e expande gamma em argumento racional literal: gamma(n) = (n-1)! para inteiro
 * positivo n e gamma(k+1/2) = (2k)!/(4^k*k!) * sqrt(pi) para k >= 0 (ver
 * gamma_rational_expand_node). Polos (inteiro <= 0) e racionais sem forma radical
 * elementar (1/4, 3/4, ...) ficam intactos, assim como formas sem superfície
 * trigonométrica nem gamma coberta.
 * @param expression Expressão expandida.
 * @return Forma expandida; entrada fiel fora dos padrões cobertos.
 */
Expression function_expand(const Expression& expression) {
  const Expression angles = expand_tree(expression);            // sen(a+b) -> sen a cos b + ...
  const Expression expanded = gamma_expand_tree(angles);        // gamma(racional) -> forma elementar
  if (!has_trig_fn_surface(expanded)) return expanded;          // sem superfície trig: fiel
  return expand(expanded);                                      // distribuição sobre a forma nova
}

/**
 * @details Expande potências guardadas sob hipóteses demonstradas.
 * @param expression Expressão expandida.
 * @param assumptions Hipóteses das guardas.
 * @return Resultado de power_tree; entrada intacta sem prova.
 */
Expression power_expand(const Expression& expression, const Assumptions& assumptions) {
  return power_tree(expression, assumptions);
}

/**
 * @details Expande potências guardadas quando condicionais são permitidas.
 * @param expression Expressão expandida.
 * @param allow_conditional Flag de permissão de condicionais.
 * @return Resultado de power_tree com hipóteses vazias quando permitido; entrada quando não.
 */
Expression power_expand(const Expression& expression, bool allow_conditional) {
  if (!allow_conditional) return expression;
  return power_tree(expression, Assumptions{});
}

/**
 * @details Deninha potências sob hipóteses: distribuição de power_tree mais
 * fusão de raízes quadradas positivas em Mul.
 * @param expression Expressão deninhada.
 * @param assumptions Hipóteses das guardas.
 * @return Resultado de powdenest_tree; entrada intacta sem prova.
 */
Expression powdenest(const Expression& expression, const Assumptions& assumptions) {
  return powdenest_tree(expression, assumptions);
}

/**
 * @details Desaninha `√(a ± b√d)` e `∛(a ± b√d)` só com prova exata de
 * sinal/ramo (DEC-02); ver o header para o contrato.
 * @param expression Expressão percorrida.
 * @param assumptions Hipóteses só para positividade do radicando cúbico.
 * @return Resultado de denest_radical_tree; entrada fiel sem prova.
 */
Expression denest_radical(const Expression& expression, const Assumptions& assumptions) {
  return denest_radical_tree(expression, assumptions);
}

}  // namespace symmath