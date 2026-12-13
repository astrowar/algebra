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

#undef SYMMATH_PREDICATE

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