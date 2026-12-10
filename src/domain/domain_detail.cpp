// ── Definitions for <algebra/domain_detail.hpp> (compiled once, not per TU)───────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <domain.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/domain/domain.hpp>
#include <algebra/domain/domain_detail.hpp>

#include <algorithm>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include <algebra/funclib/funclib.hpp>

namespace algebra::detail::domain {
namespace fl = algebra::funclib;


auto guard_trivially_true(const DomainGuard& g) -> bool {
    using E = Expr;
    const auto& a = *g.arg;
    switch (g.kind) {
        case GuardKind::NonNegative:
            // Even powers, principal roots, and absolute values are
            // nonnegative wherever defined.
            if (a.op == E::Op::Pow && a.rhs->op == E::Op::Number) {
                if (auto ex = try_eval(*a.rhs, {}))
                    if (ex->denominator() == 1 && static_cast<std::int64_t>(*ex) >= 2
                        && static_cast<std::int64_t>(*ex) % 2 == 0)
                        return true;
            }
            if (a.op == E::Op::Apply && a.args().size() == 1
                && (fl::kind_of(a.name()) == fl::Kind::Sqrt
                    || fl::kind_of(a.name()) == fl::Kind::Abs))
                return true;
            return false;
        case GuardKind::Positive:
        case GuardKind::NonZero:
            // exp is strictly positive (hence nonzero) everywhere.
            return a.op == E::Op::Apply && a.args().size() == 1 && fl::kind_of(a.name()) == fl::Kind::Exp;
    }
    return false;
}

auto merge_domain(DomainInfo& a, DomainInfo b) -> void {
    for (auto& g : b.guards) a.guards.push_back(std::move(g));
    if (b.unresolved) {
        if (a.unresolved && !a.unresolved_reason.empty()) a.unresolved_reason += "; ";
        a.unresolved_reason += b.unresolved_reason;
        a.unresolved = true;
    }
    a.empty_domain |= b.empty_domain;
}

auto simplify_guards(DomainInfo& info) -> void {
    if (info.empty_domain) { info.guards.clear(); return; }
    std::vector<DomainGuard> kept;
    kept.reserve(info.guards.size());
    for (auto& g : info.guards) {
        if (auto c = try_eval(*g.arg, {})) {
            if (g.satisfied_at(/*v*/ {})) continue;          // constant-true → drop
            info.empty_domain = true;
            info.guards.clear();
            return;                                          // constant-false
        }
        kept.push_back(std::move(g));
    }
    info.guards = std::move(kept);
}

auto linear_form(const Expr& e) -> std::optional<LinearForm> {
    using E = Expr;
    switch (e.op) {
        case E::Op::Number:
            if (e.num().is_real()) return std::nullopt;
            return LinearForm{Rational{0}, e.num().to_rational(), {}};
        case E::Op::Variable: return LinearForm{Rational{1}, Rational{0}, e.name()};
        case E::Op::Neg: {
            auto f = linear_form(*e.lhs);
            if (!f) return std::nullopt;
            f->a = -f->a; f->b = -f->b;
            return f;
        }
        case E::Op::Add:
        case E::Op::Sub: {
            auto l = linear_form(*e.lhs), r = linear_form(*e.rhs);
            if (!l || !r) return std::nullopt;
            if (!l->sym.empty() && !r->sym.empty() && l->sym != r->sym)
                return std::nullopt;
            Rational sign = e.op == E::Op::Add ? Rational{1} : Rational{-1};
            return LinearForm{l->a + sign * r->a, l->b + sign * r->b,
                              !l->sym.empty() ? l->sym : r->sym};
        }
        case E::Op::Mul: {
            if (auto lc = try_eval(*e.lhs, {})) {
                auto f = linear_form(*e.rhs);
                if (!f) return std::nullopt;
                f->a *= *lc; f->b *= *lc;
                return f;
            }
            if (auto rc = try_eval(*e.rhs, {})) {
                auto f = linear_form(*e.lhs);
                if (!f) return std::nullopt;
                f->a *= *rc; f->b *= *rc;
                return f;
            }
            return std::nullopt;
        }
        case E::Op::Div: {
            auto rc = try_eval(*e.rhs, {});
            if (!rc || *rc == Rational{0}) return std::nullopt;
            auto f = linear_form(*e.lhs);
            if (!f) return std::nullopt;
            f->a /= *rc; f->b /= *rc;
            return f;
        }
        case E::Op::Pow: {
            auto ex = try_eval(*e.rhs, {});
            if (ex && *ex == Rational{1}) return linear_form(*e.lhs);
            if (ex && *ex == Rational{0}) return LinearForm{Rational{0}, Rational{1}, {}};
            return std::nullopt;
        }
        case E::Op::Apply:
            return std::nullopt;
    }
    return std::nullopt;
}
}  // namespace algebra::detail::domain
