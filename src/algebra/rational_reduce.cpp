// rational_reduce.cpp — redução de frações racionais por coleta de fatores
// (distribuição produto-sobre-soma + combinação por bases denominadoras).
// Extraído de rational.cpp (apart/together/cancel): API pública em rational.hpp.
#include "symmath/algebra/rational.hpp"

#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"
#include "internal/small_sort.hpp"

namespace symmath {
namespace {

constexpr std::size_t kRegistryBudget = 4096;   // registro de átomos (canon_rational_form)
constexpr std::size_t kReduceBudget = 16384;    // aritmética CanonPoly da combinação
constexpr std::size_t kCertificateBudget = 65536;   // prova cruzada final
constexpr long long kMaxExponent = 64;          // cota de expoente da onda 1
constexpr std::size_t kMaxLeaves = 64;          // cota de folhas distribuídas
constexpr std::size_t kMaxBases = 8;            // cota de bases denominadoras distintas

struct ReduceTerm {
  bool ok = true;
  std::vector<Expression> fragment_parts;                 // fatores do numerador (produto)
  std::vector<std::pair<Expression, long long>> denoms;   // (base, expoente NEGATIVO)
};

// Caminha os FATORES de um produto: Pow(b,k) inteiro => base em denoms (k<0) ou fragmento;
// qualquer outra forma (símbolo/constante/Fn/Add residual) segue para o fragmento — o canon
// polynomializa/expande/atravessa como átomo opaco quando couber.
void collect_product_factors(const Expression& node, ReduceTerm& out) {
  if (!out.ok) return;
  if (node.type() == NodeType::Mul) {
    for (std::size_t i = 0; i < ast_arg_count(node); ++i)
      collect_product_factors(ast_arg_at(node, i), out);
    return;
  }
  if (node.type() == NodeType::Pow) {
    if (ast_arg_count(node) != 2) { out.ok = false; return; }
    const auto exponent = ast_arg_at(node, 1).try_rational();
    if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long()) {
      out.ok = false;   // expoente fracionário/simbólico: fora da dobra da onda 1
      return;
    }
    const long long value = exponent->numerator().to_long_long();
    if (value < -kMaxExponent || value > kMaxExponent) { out.ok = false; return; }
    if (value < 0)
      out.denoms.emplace_back(ast_arg_at(node, 0), value);
    else
      out.fragment_parts.push_back(node);
    return;
  }
  out.fragment_parts.push_back(node);
}

// Distribuição produto-sobre-soma até folhas puras de PRODUTO (+ assoc./comm.; distribuição
// exata). Cotas duras: acima delas a redução declara ausência (domínio da onda 1).
std::vector<Expression> distribute_sums(const Expression& root, bool& too_big) {
  if (root.type() == NodeType::Add) {
    std::vector<Expression> leaves;
    for (std::size_t i = 0; i < ast_arg_count(root); ++i) {
      auto part = distribute_sums(ast_arg_at(root, i), too_big);
      for (Expression& leaf : part) leaves.push_back(std::move(leaf));
      if (leaves.size() > kMaxLeaves) { too_big = true; return leaves; }
    }
    return leaves;
  }
  if (root.type() == NodeType::Mul) {
    std::vector<Expression> products{number(1)};
    for (std::size_t i = 0; i < ast_arg_count(root); ++i) {
      auto factors = distribute_sums(ast_arg_at(root, i), too_big);
      std::vector<Expression> next;
      for (const Expression& left : products)
        for (const Expression& right : factors) {
          next.push_back(make_mul({left, right}));
          if (next.size() > kMaxLeaves) { too_big = true; return next; }
        }
      products = std::move(next);
    }
    return products;
  }
  return {root};
}

CanonPoly reduce_one_poly() {
  CanonPoly one;
  one.emplace(MonoKey{}, Rational(1));
  return one;
}

bool poly_is_unit(const CanonPoly& poly) {
  return poly.size() == 1 && poly.begin()->first.empty();
}

FrontierReport rational_reduce_impl(const Expression& expression) {
  FrontierReport report;
  report.expression = expression;   // REGRA DE PRECEDÊNCIA D14: sob recusa ecoa a entrada
  if (expression.is_null()) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = "null_expression";
    return report;
  }
  // Registro de átomos para render determinístico DegreeDesc: a própria normalização canônica
  // grava cada átomo (mesmo padrão BUG-19/20); a forma devolvida por ela é descartada — aqui
  // só o registry é consumido.
  CanonBudget registry_budget{kRegistryBudget};
  CanonAtoms atoms;
  if (!canon_rational_form(expression, Assumptions{}, registry_budget, &atoms)) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = "outside_polynomial_domain";   // approx NS-05/Lambda/Hold... fora do canon
    return report;
  }
  bool too_big = false;
  std::vector<Expression> leaves = distribute_sums(expression, too_big);
  if (too_big || leaves.empty()) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = "outside_polynomial_domain";   // cotas da onda 1 são domínio declarado
    return report;
  }
  std::vector<ReduceTerm> terms;
  terms.reserve(leaves.size());
  for (const Expression& leaf : leaves) {
    ReduceTerm parsed;
    collect_product_factors(leaf, parsed);
    if (!parsed.ok) {
      report.failure = FailureKind::InvalidArgument;
      report.reason = "outside_polynomial_domain";
      return report;
    }
    terms.push_back(std::move(parsed));
  }
  // Bases denominadoras globais com E_j = max expoente (igualdade estrutural entre bases).
  std::vector<Expression> bases;
  std::vector<long long> max_exponents;
  for (const ReduceTerm& term : terms)
    for (const auto& entry : term.denoms) {
      bool seen = false;
      for (std::size_t k = 0; k < bases.size(); ++k)
        if (bases[k] == entry.first) {
          max_exponents[k] = std::max(max_exponents[k], -entry.second);
          seen = true;
          break;
        }
      if (!seen) {
        if (bases.size() >= kMaxBases) {
          report.failure = FailureKind::InvalidArgument;
          report.reason = "outside_polynomial_domain";
          return report;
        }
        bases.push_back(entry.first);
        max_exponents.push_back(-entry.second);
      }
    }
  CanonBudget budget{kReduceBudget};
  std::vector<std::vector<CanonPoly>> powers(bases.size());
  for (std::size_t k = 0; k < bases.size(); ++k) {
    CanonBudget base_budget{kRegistryBudget};
    const auto base_poly = canon_polynomial(bases[k], Assumptions{}, base_budget);
    if (!base_poly) {
      report.failure = FailureKind::InvalidArgument;
      report.reason = "outside_polynomial_domain";
      return report;
    }
    powers[k].push_back(reduce_one_poly());
    for (long long e = 1; e <= max_exponents[k]; ++e) {
      auto next = canon_poly_mul(powers[k].back(), *base_poly, budget);
      if (!next) {
        report.failure = FailureKind::ResourceLimit;
        report.reason = "scan_interrupted_by_budget";   // orçamento vigente da família algebra
        return report;
      }
      powers[k].push_back(std::move(*next));
    }
  }
  // Numerador: soma dos fragmentos × prod bases^(E_j − e_ij). Denominador: prod bases^E_j.
  CanonPoly numerator;
  for (const ReduceTerm& term : terms) {
    CanonPoly fragment = reduce_one_poly();
    for (const Expression& part : term.fragment_parts) {
      CanonBudget part_budget{kRegistryBudget};
      const auto part_poly = canon_polynomial(part, Assumptions{}, part_budget);
      if (!part_poly) {
        report.failure = FailureKind::InvalidArgument;
        report.reason = "outside_polynomial_domain";
        return report;
      }
      auto product = canon_poly_mul(fragment, *part_poly, budget);
      if (!product) {
        report.failure = FailureKind::ResourceLimit;
        report.reason = "scan_interrupted_by_budget";
        return report;
      }
      fragment = std::move(*product);
    }
    for (std::size_t k = 0; k < bases.size(); ++k) {
      long long present = 0;
      for (const auto& entry : term.denoms)
        if (bases[k] == entry.first) present = std::max(present, -entry.second);
      const long long needed = max_exponents[k] - present;
      if (needed > 0) {
        auto product = canon_poly_mul(fragment, powers[k][static_cast<std::size_t>(needed)], budget);
        if (!product) {
          report.failure = FailureKind::ResourceLimit;
          report.reason = "scan_interrupted_by_budget";
          return report;
        }
        fragment = std::move(*product);
      }
    }
    numerator = numerator.empty() ? std::move(fragment)
                                  : canon_poly_add(numerator, fragment);
  }
  CanonPoly denominator = reduce_one_poly();
  for (std::size_t k = 0; k < bases.size(); ++k) {
    auto product = canon_poly_mul(denominator, powers[k][static_cast<std::size_t>(max_exponents[k])], budget);
    if (!product) {
      report.failure = FailureKind::ResourceLimit;
      report.reason = "scan_interrupted_by_budget";
      return report;
    }
    denominator = std::move(*product);
  }
  const auto numerator_expr = canon_render(numerator, atoms, CanonRenderOrder::DegreeDesc);
  const auto denominator_expr = canon_render(denominator, atoms, CanonRenderOrder::DegreeDesc);
  if (!numerator_expr || !denominator_expr) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = "rebuild_failed";
    return report;
  }
  Expression reduced =
      poly_is_unit(denominator)
          ? *numerator_expr
          : make_mul({*numerator_expr, make_pow(*denominator_expr, number(-1))});
  if (canon_is_zero(numerator)) reduced = number(0);   // zero tem prova estrutural (num nulo)
  // CERTIFICADO: publicação somente mediante prova de igualdade como função racional.
  CanonBudget certificate{kCertificateBudget};
  if (!canon_rat_functions_equal(reduced, expression, Assumptions{}, certificate)) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = "rebuild_failed";   // defensivo: forma NÃO provada jamais é publicada
    return report;
  }
  report.expression = reduced;
  return report;
}

}  // namespace

Expression rational_reduce(const Expression& expression) {
  const FrontierReport report = rational_reduce_report(expression);
  return report.failed() ? Expression() : report.expression;
}

FrontierReport rational_reduce_report(const Expression& expression) {
  return rational_reduce_impl(expression);
}

}  // namespace symmath
