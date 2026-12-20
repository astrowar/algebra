// square_collapse.cpp — ver square_collapse.hpp.
#include "internal/square_collapse.hpp"

#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"

#include "symmath/core/constants.hpp"

namespace symmath {
namespace {

bool is_number(const Expression& expr, long long value) {
  return expr_equal(expr, number(value));
}

Expression negated(const Expression& expr) { return mul({number(-1), expr}); }

std::vector<Expression> flatten_mul(const Expression& expr) {
  std::vector<Expression> factors;
  canon_flatten(expr, NodeType::Mul, factors);
  return factors;
}


struct SquareHit {
  Rational coefficient;
  Expression angle;
};

// Casa `term` = coeficiente · kind(ângulo)²; coeficientes não unitários são aceitos no
// casamento mas o colapso só dispara com coeficiente unitário (decisão documentada).
bool match_squared(const Expression& term, FnKind kind, SquareHit& hit) {
  Rational coefficient(1);
  const Expression* body = &term;
  // [DEC-54] O armazenamento precisa viver alem do bloco if: `body` aponta para dentro dele
  // e o uso final (`body->type()`/`body->args()`) acontece DEPOIS do '}'. Declarado dentro
  // do if, o vetor morre antes da leitura = heap-use-after-free (RED medido sob ASAN:
  // evidence/investigate-uaf/red_asan_pre_edit.log, READ size 8 em :770 liberado por :769).
  std::vector<Expression> factors;
  if (term.type() == NodeType::Mul) {
    // [BUG-MATCH-SQUARED-LIFETIME] flatten_mul devolve o vetor POR VALOR: endereços tirados
    // dos elementos morreriam com o temporário ao fim do range-for — `body` leria memória
    // liberada (UB medido sob alocador de quarentena: bloco não-vivo em trig_identities.cpp:765).
    // O armazenamento NOMEADO mantem os fatores vivos: agora no escopo da FUNCAO (DEC-54).
    factors = flatten_mul(term);
    std::vector<const Expression*> rest;
    for (const Expression& factor : factors) {
      const auto rational_factor = factor.try_rational();
      if (rational_factor) coefficient = canon_rat_mul(coefficient, *rational_factor);
      else rest.push_back(&factor);
    }
    if (rest.size() != 1) return false;
    body = rest.front();
  }
  const auto args = body->type() == NodeType::Pow ? body->args()
                                                  : std::vector<Expression>{};
  if (args.size() != 2 || !is_number(args[1], 2)) return false;
  if (args[0].type() != NodeType::Fn || args[0].fn_kind() != kind ||
      args[0].args().size() != 1)
    return false;
  hit = {coefficient, args[0].args()[0]};
  return true;
}

bool is_unit(const Rational& value) {
  return value == Rational(1) || value == Rational(-1);
}

// Regras exatas de colapso (só coeficiente unitário dispara; o resto permanece honesto).
// As QUATRO combinações de sinal são distintas — regressão EQU-001/EQU-HYP (auditoria
// soundness @47e1016): antes a ramificação circular devolvia 1 para todas (engolindo os
// casos mistos) e o ramo hiperbólico caía em +doubled também em (−,+)/(−,−):
//   circular:   +sin²+cos² → 1 ; −sin²−cos² → −1 ; +sin²−cos² → −cos(2t) ; −sin²+cos² → cos(2t)
//   hiperbólica:+cosh²−sinh² → 1 ; −cosh²+sinh² → −1 ; ±(cosh²+sinh²) → ±cosh(2t)
std::optional<Expression> collapse_circular(const SquareHit& first, const SquareHit& second,
                                            const Expression& doubled) {
  if (!is_unit(first.coefficient) || !is_unit(second.coefficient)) return std::nullopt;
  const bool first_pos = first.coefficient.sign() > 0;
  const bool second_pos = second.coefficient.sign() > 0;
  if (first_pos != second_pos) return first_pos ? negated(doubled) : doubled;
  return first_pos ? number(1) : negated(number(1));
}

std::optional<Expression> collapse_hyper(const SquareHit& first, const SquareHit& second,
                                         const Expression& doubled) {
  if (!is_unit(first.coefficient) || !is_unit(second.coefficient)) return std::nullopt;
  const int first_sign = first.coefficient.sign();
  const int second_sign = second.coefficient.sign();
  if (first_sign > 0 && second_sign < 0) return number(1);      // cosh² − sinh² = 1
  if (first_sign < 0 && second_sign > 0) return negated(number(1));
  return first_sign > 0 ? doubled : negated(doubled);           // ±(cosh² + sinh²) = ±cosh(2t)
}

std::optional<Expression> collapse_hit(const SquareHit& first, const SquareHit& second,
                                       bool circular) {
  const Expression doubled =
      make_fn(circular ? FnKind::Cos : FnKind::Cosh, {mul({number(2), first.angle})});
  return circular ? collapse_circular(first, second, doubled)
                  : collapse_hyper(first, second, doubled);
}

// Par canônico por KIND (não por posição do vetor): o PRIMEIRO lado é sempre Sen²/Cosh²,
// o SEGUNDO Cos²/Sinh² — nas DUAS orientações de operandos da soma. A ordem em que os
// termos chegam ao colapso nunca decide se ele dispara (simetria exigida pela regressão
// EQU-001/EQU-HYP: sin²−cos² e −cos²+sin² são a MESMA expressão).
struct SquaredPair {
  SquareHit first;
  SquareHit second;
  bool circular;
};

std::optional<SquaredPair> match_squared_pair(const Expression& left, const Expression& right) {
  const std::pair<FnKind, FnKind> combos[] = {{FnKind::Sin, FnKind::Cos},
                                              {FnKind::Cos, FnKind::Sin},
                                              {FnKind::Cosh, FnKind::Sinh},
                                              {FnKind::Sinh, FnKind::Cosh}};
  for (const auto& combo : combos) {
    SquareHit lhs_hit{};
    SquareHit rhs_hit{};
    if (!match_squared(left, combo.first, lhs_hit)) continue;
    if (!match_squared(right, combo.second, rhs_hit)) continue;
    if (!expr_equal(lhs_hit.angle, rhs_hit.angle)) continue;
    // Papéis canônicos independentes da posição no vetor: FIRST é sempre o lado
    // PRIMÁRIO (Sen²/Cosh²) e SECOND o secundário — collapse_circular/hyper documentam
    // as regras de sinal nessa atribuição (ex. (+sin²,−cos²) → −cos(2t)).
    const bool circular = combo.first == FnKind::Sin || combo.first == FnKind::Cos;
    const bool lhs_is_primary = combo.first == FnKind::Sin || combo.first == FnKind::Cosh;
    return lhs_is_primary ? SquaredPair{lhs_hit, rhs_hit, circular}
                          : SquaredPair{rhs_hit, lhs_hit, circular};
  }
  return std::nullopt;
}

}  // namespace

std::optional<std::vector<Expression>> collapse_terms(std::vector<Expression> terms,
                                                      CanonBudget& budget) {
  for (std::size_t i = 0; i < terms.size(); ++i)
    for (std::size_t j = i + 1; j < terms.size(); ++j) {
      const auto pair = match_squared_pair(terms[i], terms[j]);
      if (!pair) continue;
      if (!canon_budget_spend(budget, 2)) return std::nullopt;
      const auto replacement = collapse_hit(pair->first, pair->second, pair->circular);
      if (!replacement) continue;
      terms.erase(terms.begin() + static_cast<long>(j));
      terms.erase(terms.begin() + static_cast<long>(i));
      terms.push_back(*replacement);
      if (terms.size() == 1) return terms;
    }
  return std::nullopt;
}

}  // namespace symmath
