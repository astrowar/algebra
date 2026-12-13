// integ_detail.cpp — planejamento algébrico das técnicas L7/L8/L9 de integração.
// Ver o header para o contrato. Resumo: divisão imprópria via camada canônica compartilhada
// (canon_poly_div), frações parciais sobre Q por teorema das raízes racionais + Ruffini
// (primitivas READ-ONLY de solver/solve_detail.cpp; a técnica espelha solve.cpp sem editá-lo),
// coeficientes por cover-up (G&R 2.102), quadrática por 2.103-5, classificação LIATE pura.
// Nenhuma função daqui FECHA resultado: tudo é proposta confirmada pelo oráculo em integrate.cpp.
#include "integ_detail.hpp"

#include "calc_detail.hpp"
#include "internal/poly_canon.hpp"
#include "solver/solve_detail.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace symmath {
namespace calc_integ {

using calc_detail::scale_by;

namespace {

using solver_detail::DensePoly;

constexpr std::size_t kCanonBudget = 4096;
constexpr std::size_t kMaxRootProbes = 1024;    // teto honesto de sondagens (ausência > loop)
constexpr std::size_t kMaxPoleConditions = 16;

// --- utilidades densas (grau CRESCENTE, mesma convenção de solver_detail) ------------------

Rational poly_at(const DensePoly& poly, const Rational& point) {
  return solver_detail::poly_value(poly, point);
}

DensePoly scalar_times(const DensePoly& poly, const Rational& factor) {
  DensePoly out;
  out.reserve(poly.size());
  for (const Rational& coeff : poly) out.push_back(canon_rat_mul(coeff, factor));
  return out;
}

// a − b com padding de zeros: base do passo "phi ← phi − A·ĥ" do cover-up.
DensePoly poly_minus(const DensePoly& left, const DensePoly& right) {
  const std::size_t size = std::max(left.size(), right.size());
  DensePoly out(size, Rational{});
  for (std::size_t i = 0; i < size; ++i) {
    const Rational a = i < left.size() ? left[i] : Rational{};
    const Rational b = i < right.size() ? right[i] : Rational{};
    out[i] = canon_rat_add(a, canon_rat_neg(b));
  }
  while (!out.empty() && out.back().is_zero()) out.pop_back();
  return out;
}

bool is_zero_poly(const DensePoly& poly) {
  for (const Rational& coeff : poly)
    if (!coeff.is_zero()) return false;
  return true;
}

// --- L9: normalização par Num/Den + divisão -----------------------------------------------

struct NormalizedRational {
  CanonPoly num;
  CanonPoly den;
  CanonAtoms atoms;      // registro único compartilhado (canon_render reconstrói Expressions)
  std::string var_key;
};

// Ambos lados polynomializáveis E univariados em `var`; registra átomos p/ canon_render.
std::optional<NormalizedRational> normalize_pair(const Expression& numerator,
                                                 const Expression& denominator,
                                                 const Expression& var) {
  CanonBudget budget{kCanonBudget};
  const auto key = canon_atom_key(var, budget);
  if (!key) return std::nullopt;
  NormalizedRational pair;
  pair.var_key = *key;
  const auto num_poly = canon_polynomial(numerator, Assumptions{}, budget, &pair.atoms);
  const auto den_poly = canon_polynomial(denominator, Assumptions{}, budget, &pair.atoms);
  if (!num_poly || !den_poly) return std::nullopt;
  pair.num = *num_poly;
  pair.den = *den_poly;
  if (pair.num.empty() && pair.den.empty()) return std::nullopt;
  for (const CanonPoly* side : {&pair.num, &pair.den})
    for (const auto& entry : *side)
      if (entry.first.size() > 1 ||
          (entry.first.size() == 1 && entry.first[0].first != *key))
        return std::nullopt;   // outro átomo: paramétrico/multi-variado — ausência honesta
  return pair;
}

long long degree_in_var(const CanonPoly& poly) {
  long long degree = 0;
  for (const auto& entry : poly)
    if (!entry.first.empty())
      degree = std::max(degree, static_cast<long long>(entry.first[0].second));
  return degree;
}

// --- sondagem de raízes racionais (teorema das raízes racionais; técnica de solve.cpp) ------

Integer lcm_two(const Integer& a, const Integer& b) {
  const Integer g = igcd(a, b);
  return g.is_zero() ? Integer{1} : a / g * b;
}

Integer coefficient_scale(const DensePoly& poly) {
  Integer scale{1};
  for (const Rational& coeff : poly) scale = lcm_two(scale, coeff.denominator());
  return scale;
}

struct RootProbe {
  std::optional<Rational> root;
  bool probe_budget_hit = false;
};

// Próxima raiz racional: candidatos p/q com p | (L·a₀) e q | (L·aₙ), L = mmc dos denominadores
// (raízes de f são raízes de L·f). Ordem determinística: q crescente, p crescente, + antes de −;
// teto de sondagens devolve probe_budget_hit (ausência honesta, nunca lista truncada silenciosa).
RootProbe next_rational_root(const DensePoly& poly) {
  RootProbe probe;
  if (poly.size() < 2) return probe;
  if (poly[0].is_zero()) probe.root = Rational{0};
  const Integer scale = coefficient_scale(poly);
  const auto tops = solver_detail::divisor_candidates(
      canon_rat_mul(poly[0], Rational(scale)).numerator(), kMaxRootProbes);
  const auto leads = solver_detail::divisor_candidates(
      canon_rat_mul(poly.back(), Rational(scale)).numerator(), kMaxRootProbes);
  if (!tops || !leads) {
    probe.probe_budget_hit = true;
    return probe;
  }
  std::size_t probes = 0;
  for (const Rational& q : *leads)
    for (const Rational& p : *tops) {
      const auto quotient = canon_rat_div(p, q);
      if (!quotient) continue;
      for (int sign = 0; sign < 2; ++sign) {
        if (++probes > kMaxRootProbes) return RootProbe{std::nullopt, true};
        const Rational candidate = sign == 0 ? *quotient : canon_rat_neg(*quotient);
        if (poly_at(poly, candidate).is_zero()) return RootProbe{candidate, false};
      }
    }
  return probe;
}

// Remove (x−root)^mult de `poly` (Ruffini repetido); mult sai por referência.
DensePoly strip_factor(DensePoly poly, const Rational& root, int& multiplicity) {
  multiplicity = 0;
  while (true) {
    const auto deflated = solver_detail::deflate_by_root(poly, root);
    if (!deflated) break;
    poly = *deflated;
    ++multiplicity;
  }
  return poly;
}

// Fatoração em lineares (x−a)^m até residuar grau ≤ 2; supported=false quando resta grau >= 3
// sem raiz racional (território Cardano — fora do escopo L8, ausência honesta).
struct LinearFactorization {
  std::vector<std::pair<Rational, int>> groups;   // (raiz, multiplicidade) ordem determinística
  DensePoly residual;                             // constante (tudo extraído) ou quadrática
  bool supported = true;
};

LinearFactorization factor_linear_part(const DensePoly& denominator) {
  LinearFactorization result;
  result.residual = denominator;
  while (result.residual.size() >= 2) {
    const RootProbe probe = next_rational_root(result.residual);
    if (!probe.root) {
      result.supported = !probe.probe_budget_hit && result.residual.size() != 2;
      break;
    }
    int multiplicity = 0;
    result.residual = strip_factor(result.residual, *probe.root, multiplicity);
    result.groups.emplace_back(*probe.root, multiplicity);
  }
  return result;
}

// Termo elementar A/(x−a)^j pronto para recursão na tabela de integrate.cpp.
Expression linear_term(const Rational& coeff, const Rational& root, int power,
                       const Expression& var) {
  const Expression base = make_add({var, canon_rat_expr(canon_rat_neg(root))});
  return make_mul({canon_rat_expr(coeff), make_pow(base, number(-power))});
}

struct CoverUpResult {
  std::vector<Expression> terms;   // frações elementares emitidas
  DensePoly tail_num;              // numerador restante
  DensePoly tail_den;              // denominador restante (constante ou quadrática)
};
// Família A_m..A_1 de um fator na posição atual do cover-up (helper isolado para manter os
// corpos curtos; qualquer falha de exatidão aborta a decomposição inteira).
bool emit_linear_family(DensePoly& current, const DensePoly& cofactor, const Rational& root,
                        int multiplicity, const Expression& var, CoverUpResult& result) {
  for (int power = multiplicity; power >= 1; --power) {
    const Rational cofactor_at_root = poly_at(cofactor, root);
    if (cofactor_at_root.is_zero()) return false;
    const auto coeff = canon_rat_div(poly_at(current, root), cofactor_at_root);
    if (!coeff) return false;
    if (!coeff->is_zero()) result.terms.push_back(linear_term(*coeff, root, power, var));
    current = poly_minus(current, scalar_times(cofactor, *coeff));
    if (current.empty()) break;
    const auto deflated = solver_detail::deflate_by_root(current, root);
    if (!deflated) return false;
    current = *deflated;
  }
  return true;
}

// Método do cover-up (G&R 2.102): para cada fator (x−a)^m, da ordem máxima para a mínima,
//   A_j = phi(a)/ĥ(a)  com ĥ = den sem (x−a)^m;  phi ← (phi − A_j·ĥ)/(x−a).
// Toda aritmética é racional EXATA; qualquer desalinhamento vira nullopt (nunca palpite).
std::optional<CoverUpResult> cover_up(const DensePoly& denominator, const DensePoly& numerator,
                                      const std::vector<std::pair<Rational, int>>& groups,
                                      const Expression& var) {
  CoverUpResult result;
  DensePoly rest = denominator;
  DensePoly current = numerator;
  for (const auto& [root, multiplicity] : groups) {
    DensePoly cofactor = rest;
    for (int j = 0; j < multiplicity; ++j) {
      const auto divided = solver_detail::deflate_by_root(cofactor, root);
      if (!divided) return std::nullopt;
      cofactor = *divided;
    }
    if (!emit_linear_family(current, cofactor, root, multiplicity, var, result))
      return std::nullopt;
    rest = cofactor;
  }
  result.tail_num = current;
  result.tail_den = rest;
  return result;
}

// Encerramento do plano próprio: valida o resíduo e carrega a parcela quadrática (Mx+N)/Q.
std::optional<ProperPlan> assemble_plan(const CoverUpResult& covered) {
  ProperPlan plan;
  plan.terms = covered.terms;
  const bool has_quadratic = covered.tail_den.size() == 3;
  if (covered.tail_den.size() > 3) return std::nullopt;               // resíduo estranho
  if (!has_quadratic && !is_zero_poly(covered.tail_num)) return std::nullopt;
  if (!has_quadratic) return plan;                                    // só frações lineares
  if (covered.tail_num.size() > 2) return std::nullopt;               // numerador > grau 1
  plan.quadratic = true;
  plan.quad = covered.tail_den;                                      // [C, B, A] crescente
  plan.n_coeff = covered.tail_num.empty() ? Rational{} : covered.tail_num[0];
  plan.m_coeff = covered.tail_num.size() == 2 ? covered.tail_num[1] : Rational{};
  return plan;
}

// --- montagem das Expressões da parte quadrática (G&R 2.103-5) ------------------------------

// Q(x) = A·x² + B·x + C lida de plan.quad (grau CRESCENTE).
Expression quadratic_body(const ProperPlan& plan, const Expression& var) {
  return calc_detail::fold_exact(make_add({canon_rat_expr(plan.quad[0]),
                                           make_mul({canon_rat_expr(plan.quad[1]), var}),
                                           make_mul({canon_rat_expr(plan.quad[2]),
                                                     make_pow(var, number(2))})}));
}

// parcela atan de (Mx+N)/Q: R·(2/t)·arctan((2Ax+B)/t), t = sqrt(4AC−B²) > 0.
// Argumento na forma inclin Intercepto EXATA f·(x+g) (dobrável sem aproximação): se f = 1,
// vira x + g puro — a mesma forma canônica das linhas lineares existentes.
Expression atan_piece(const Rational& root_t, const Rational& coeff,
                      const ProperPlan& plan, const Expression& var) {
  if (coeff.is_zero()) return number(0);
  const auto slope = canon_rat_div(canon_rat_mul(Rational{2}, plan.quad[2]), root_t);   // 2A/t
  const auto intercept = canon_rat_div(plan.quad[1], canon_rat_mul(Rational{2}, plan.quad[2]));  // B/2A
  if (!slope || !intercept) return number(0);   // guardas defensivas (denominadores não-nulos)
  Expression inner = calc_detail::fold_exact(make_add({var, canon_rat_expr(*intercept)}));
  if (!slope->is_one())
    inner = calc_detail::fold_exact(make_mul({canon_rat_expr(*slope), inner}));
  const auto amplitude = canon_rat_div(canon_rat_mul(coeff, Rational{2}), root_t);
  return scale_by(canon_rat_expr(amplitude.value_or(Rational{})),
                  make_fn(FnKind::ArcTan, {inner}));
}

// --- canal F4: coleta de polos ------------------------------------------------------------

// Todas as raízes racionais de um polinômio (extração repetida; canal informacional F4).
std::vector<Rational> all_rational_roots(const DensePoly& poly) {
  std::vector<Rational> roots;
  DensePoly current = poly;
  while (current.size() >= 2 && roots.size() <= current.size()) {
    const RootProbe probe = next_rational_root(current);
    if (!probe.root) break;
    int multiplicity = 0;
    current = strip_factor(current, *probe.root, multiplicity);
    roots.push_back(*probe.root);
  }
  return roots;
}

// Walker recursivo: coleta nonzero(x − raiz) para cada denominador com raízes racionais.
void collect_poles(const Expression& node, const Expression& var, Assumptions& conditions,
                   std::size_t& found) {
  if (node.is_null() || found >= kMaxPoleConditions) return;
  if (node.type() == NodeType::Pow && node.args().size() == 2) {
    if (const auto power = node.args()[1].try_rational())
      if (power->is_negative())
        if (const auto dense =
                solver_detail::univariate_coeffs(node.args()[0], var, Assumptions{}))
          for (const Rational& root : all_rational_roots(*dense)) {
            const Expression shifted = make_add({var, canon_rat_expr(canon_rat_neg(root))});
            conditions = conditions.with(nonzero(shifted));
            ++found;
          }
  }
  for (const auto& arg : node.args()) collect_poles(arg, var, conditions, found);
}

}  // namespace

bool on_trail(const IntegrationTrail& trail, const Expression& e) {
  for (const Expression& seen : trail)
    if (expr_equal(seen, e)) return true;
  return false;
}

std::optional<ImproperSplit> split_improper(const Expression& numerator,
                                            const Expression& denominator,
                                            const Expression& var) {
  auto normalized = normalize_pair(numerator, denominator, var);
  if (!normalized) return std::nullopt;
  const long long num_degree = degree_in_var(normalized->num);
  const long long den_degree = degree_in_var(normalized->den);
  if (den_degree < 1 || num_degree < den_degree) return std::nullopt;   // própria: fora daqui
  CanonBudget budget{kCanonBudget};
  const auto division = canon_poly_div(normalized->num, normalized->den, budget);
  if (!division) return std::nullopt;
  const auto quotient = canon_render(division->first, normalized->atoms, CanonRenderOrder::DegreeDesc);
  const auto remainder = canon_render(division->second, normalized->atoms,
                                      CanonRenderOrder::DegreeDesc);
  if (!quotient || !remainder) return std::nullopt;
  return ImproperSplit{*quotient, *remainder};
}

std::optional<ProperPlan> plan_proper_rational(const Expression& numerator,
                                               const Expression& denominator,
                                               const Expression& var) {
  const auto dense_den = solver_detail::univariate_coeffs(denominator, var, Assumptions{});
  const auto dense_num = solver_detail::univariate_coeffs(numerator, var, Assumptions{});
  if (!dense_den || !dense_num || dense_den->size() < 2) return std::nullopt;
  const LinearFactorization factorization = factor_linear_part(*dense_den);
  if (!factorization.supported) return std::nullopt;   // resíduo grau>=3: Cardano, fora do escopo
  auto covered = cover_up(*dense_den, *dense_num, factorization.groups, var);
  if (!covered) return std::nullopt;
  return assemble_plan(*covered);
}

std::optional<Expression> quadratic_antiderivative(const ProperPlan& plan, const Expression& var) {
  if (!plan.quadratic || plan.quad.size() != 3) return std::nullopt;
  const Rational disc4 = canon_rat_add(
      canon_rat_mul(Rational{4}, canon_rat_mul(plan.quad[2], plan.quad[0])),
      canon_rat_neg(canon_rat_mul(plan.quad[1], plan.quad[1])));
  if (disc4.is_negative() || disc4.is_zero()) return std::nullopt;   // ramo log 2.103-4: gap
  const auto root = solver_detail::exact_sqrt(disc4);
  if (!root) return std::nullopt;                                    // sqrt irracional: ausência
  const auto log_coeff = canon_rat_div(plan.m_coeff, canon_rat_mul(Rational{2}, plan.quad[2]));
  if (!log_coeff) return std::nullopt;
  const Rational atan_coeff = canon_rat_add(
      plan.n_coeff, canon_rat_neg(canon_rat_mul(*log_coeff, plan.quad[1])));
  Expression total = scale_by(canon_rat_expr(*log_coeff),
                              make_fn(FnKind::Log, {quadratic_body(plan, var)}));
  total = calc_detail::fold_exact(
      make_add({total, atan_piece(*root, atan_coeff, plan, var)}));
  return calc_detail::fold_exact(total);
}

std::optional<int> liate_rank(const Expression& factor, const Expression& var) {
  if (factor.type() != NodeType::Fn) {
    CanonBudget budget{256};
    if (!canon_polynomial(factor, Assumptions{}, budget)) return std::nullopt;
    return Algebraic;
  }
  const auto args = factor.args();
  if (args.size() != 1) return std::nullopt;
  if (!calc_detail::affine_shape(args[0], var)) return std::nullopt;   // arg não afim: fora
  switch (factor.fn_kind()) {
    case FnKind::Log:     return Log;
    case FnKind::ArcSin:
    case FnKind::ArcCos:
    case FnKind::ArcTan:  return InverseTrig;
    case FnKind::Sin:
    case FnKind::Cos:
    case FnKind::Tan:
    case FnKind::Sinh:
    case FnKind::Cosh:
    case FnKind::Tanh:    return Trig;
    case FnKind::Exp:     return Exponential;
    default:              return std::nullopt;
  }
}

namespace {

// (assemble_plan vive no namespace principal anônimo, antes do uso.)

}  // namespace

std::optional<Assumptions> pole_conditions(const Expression& integrand, const Expression& var) {
  Assumptions conditions;
  std::size_t found = 0;
  collect_poles(integrand, var, conditions, found);
  if (found == 0) return std::nullopt;
  return conditions;
}

}  // namespace calc_integ
}  // namespace symmath