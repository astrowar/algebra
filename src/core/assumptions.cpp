// ESQUELETO: hipoteses sao comparadas por igualdade estrutural. A impressao vive
// no formatador (core/format.hpp), nunca aqui.
#include "symmath/core/assumptions.hpp"

#include <algorithm>
#include <vector>

namespace symmath {

const char* predicate_kind_name(PredicateKind kind) {
  switch (kind) {
    case PredicateKind::Real: return "real";
    case PredicateKind::Integer: return "integer";
    case PredicateKind::Positive: return "positive";
    case PredicateKind::Nonzero: return "nonzero";
    case PredicateKind::Greater: return "greater";
    case PredicateKind::Less: return "less";
    case PredicateKind::Equal: return "equal";
    case PredicateKind::Even: return "even";
    case PredicateKind::Odd: return "odd";
    case PredicateKind::Periodic: return "periodic";
  }
  return "?";
}

Assumptions Assumptions::with(const Assumption& item) const {
  std::vector<Assumption> merged = items_;
  merged.push_back(item);
  return Assumptions(std::move(merged));
}

bool Assumptions::has_real(const Expression& x) const {
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    return a.kind == PredicateKind::Real && expr_equal(a.subject, x);
  });
}

bool Assumptions::has_integer(const Expression& n) const {
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    return a.kind == PredicateKind::Integer && expr_equal(a.subject, n);
  });
}

// COR-07: inferencia Sound e trivial embutida na consulta — greater(x, c) com c racional
// nao-negativo prova x > 0, logo has_positive responde por declaracao OU por essa unica regra.
bool Assumptions::has_positive(const Expression& x) const {
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    if (a.kind == PredicateKind::Positive && expr_equal(a.subject, x)) return true;
    if (a.kind != PredicateKind::Greater || !expr_equal(a.lhs, x)) return false;
    const auto bound = a.rhs.try_rational();
    return bound && !bound->is_negative();   // x > c >= 0 => x > 0; c < 0 nada prova
  });
}

bool Assumptions::has_nonzero(const Expression& x) const {
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    return a.kind == PredicateKind::Nonzero && expr_equal(a.subject, x);
  });
}

// [ABSTRACT] Token de função para matching por identidade: Fn custom → fn_identity;
// Symbol/Constant → symbol_id; demais → vazio (match cai para igualdade estrutural).
Identifier function_token_of(const Expression& e) {
  if (is_custom_function(e)) return custom_function_name(e);
  if (e.type() == NodeType::Symbol || e.type() == NodeType::Constant)
    return e.symbol_identity();
  return Identifier();
}

bool parity_item_matches(const Assumption& a, PredicateKind kind, const Expression& f) {
  if (a.kind != kind) return false;
  if (expr_equal(a.subject, f)) return true;
  const Identifier declared = function_token_of(a.subject);
  return !declared.empty() && declared == function_token_of(f);
}

bool Assumptions::has_even(const Expression& f) const {
  return std::any_of(items_.begin(), items_.end(),
                     [&](const Assumption& a) { return parity_item_matches(a, PredicateKind::Even, f); });
}

bool Assumptions::has_odd(const Expression& f) const {
  return std::any_of(items_.begin(), items_.end(),
                     [&](const Assumption& a) { return parity_item_matches(a, PredicateKind::Odd, f); });
}

// Sem motor generalizado: apenas declaracao direta + a unica regra sound de COR-07.
bool Assumptions::implies_positive(const Expression& x) const { return has_positive(x); }

bool Assumptions::has_equal(const Expression& lhs, const Expression& rhs) const {
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    return a.kind == PredicateKind::Equal && expr_equal(a.lhs, lhs) &&
           expr_equal(a.rhs, rhs);
  });
}

Assumptions conjunction(const Assumptions& a, const Assumptions& b) {
  std::vector<Assumption> merged = a.items();
  merged.insert(merged.end(), b.items().begin(), b.items().end());
  return Assumptions(std::move(merged));
}

Assumptions operator&&(const Assumptions& a, const Assumptions& b) {
  return conjunction(a, b);
}

#define SYMMATH_PREDICATE(fname, k)   \
  Assumption fname(const Expression& x) { \
    Assumption a;                      \
    a.kind = k;                        \
    a.subject = x;                     \
    return a;                          \
  }

SYMMATH_PREDICATE(real, PredicateKind::Real)
SYMMATH_PREDICATE(integer, PredicateKind::Integer)
SYMMATH_PREDICATE(positive, PredicateKind::Positive)
SYMMATH_PREDICATE(nonzero, PredicateKind::Nonzero)
SYMMATH_PREDICATE(even, PredicateKind::Even)
SYMMATH_PREDICATE(odd, PredicateKind::Odd)

#undef SYMMATH_PREDICATE

// [ABSTRACT] QV2-8: período no campo lhs existente — zero mudança na struct pública.
Assumption periodic(const Expression& f, const Expression& period) {
  Assumption a;
  a.kind = PredicateKind::Periodic;
  a.subject = f;
  a.lhs = period;
  return a;
}

Assumption greater(const Expression& lhs, const Expression& rhs) {
  Assumption a;
  a.kind = PredicateKind::Greater;
  a.lhs = lhs;
  a.rhs = rhs;
  return a;
}

Assumption less(const Expression& lhs, const Expression& rhs) {
  Assumption a;
  a.kind = PredicateKind::Less;
  a.lhs = lhs;
  a.rhs = rhs;
  return a;
}

Assumption equal(const Expression& lhs, const Expression& rhs) {
  Assumption a;
  a.kind = PredicateKind::Equal;
  a.lhs = lhs;
  a.rhs = rhs;
  return a;
}

Assumptions assumptions(std::initializer_list<Assumption> items) { return Assumptions(items); }

const char* condition_policy_name(ConditionPolicy policy) {
  switch (policy) {
    case ConditionPolicy::Automatic: return "automatic";
    case ConditionPolicy::Always: return "always";
    case ConditionPolicy::Never: return "never";
    case ConditionPolicy::RejectConditional: return "reject-conditional";
  }
  return "?";
}

}  // namespace symmath