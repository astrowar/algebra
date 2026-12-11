// ── Definitions for <algebra/domain_detail.hpp> (compiled once, not per TU)───────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <domain.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/domain/domain.hpp>
#include <algebra/core/key_list.hpp>     // um corpo de sort para a biblioteca inteira
#include <algebra/matching/matching.hpp>     // structurally_equal
#include <algebra/canonicalize/canonicalize.hpp>
#include "core/domain/domain_detail.hpp"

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
                && (fl::kind_of(a.sym_id()) == fl::Kind::Sqrt
                    || fl::kind_of(a.sym_id()) == fl::Kind::Abs))
                return true;
            return false;
        case GuardKind::Positive:
        case GuardKind::NonZero:
            // exp is strictly positive (hence nonzero) everywhere.
            return a.op == E::Op::Apply && a.args().size() == 1 && fl::kind_of(a.sym_id()) == fl::Kind::Exp;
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
        case E::Op::Variable: return LinearForm{Rational{1}, Rational{0}, std::string(e.name())};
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
// Multiset identity WITHOUT text: guards match pairwise (order-free) and the
// soundness flags agree. Compares the `unresolved` FLAG, never
// `unresolved_reason` — the reason is diagnostic prose (P5), and letting prose
// decide whether two domains are equivalent is exactly the debt this replaces.
[[nodiscard]] auto same_domain(const DomainInfo& a, const DomainInfo& b) -> bool {
    if (a.unresolved != b.unresolved || a.empty_domain != b.empty_domain) return false;
    if (a.guards.size() != b.guards.size()) return false;
    std::size_t matched = 0;
    for (std::size_t i = 0; i < a.guards.size(); ++i) {
        for (std::size_t j = matched; j < b.guards.size(); ++j)
            if (same_guard(a.guards[i], b.guards[j])) { matched = j + 1; break; }
    }
    return matched == a.guards.size();
}

}  // namespace algebra::detail::domain

// ── Bodies moved out of the public header (dedupe: one TU, not per includer —
// TODO_PRIORITARIO.md P4). The inline forms dragged string/sort machinery into
// every domain user's object file.
namespace algebra {

auto DomainGuard::key() const -> std::string {
    return std::string(to_string(kind)) + ":" + detail::canonicalize::sort_key(*arg);
}

// Identity without text: same kind, same argument. Fast path is structural
// equality (no allocation); only when that fails do we canonicalize both sides
// and compare canonically — the notion the old textual key was approximating.
auto same_guard(const DomainGuard& a, const DomainGuard& b) -> bool {
    if (a.kind != b.kind || !a.arg || !b.arg) return a.kind == b.kind && !a.arg && !b.arg;
    if (structurally_equal(*a.arg, *b.arg)) return true;
    auto ca = algebra::canonicalize(a.arg->clone());
    auto cb = algebra::canonicalize(b.arg->clone());
    return ca && cb && structurally_equal(*ca, *cb);
}

auto DomainGuard::print() const -> std::string {
    return arg->print() + " " + std::string(to_string(kind));
}

auto detail::domain::DomainInfo::key() const -> std::string {
    // Keys live in the ONE key store of the library (core/key_list.hpp): the sort
    // body is instantiated once, not per TU. Text stays a FINGERPRINT input —
    // logical identity goes through same_guard()/same_domain().
    detail::KeyList keys;
    for (const auto& g : guards) keys.add(g.key());
    keys.sort_asc();
    std::string s;
    for (std::size_t i = 0; i < keys.size(); ++i) { s += std::string(keys.at(i)); s += ";"; }
    if (unresolved) s += "UNRESOLVED:" + unresolved_reason;
    if (empty_domain) s += "EMPTY";
    return s;
}

auto detail::domain::DomainInfo::describe() const -> std::string {
    if (empty_domain) return "undefined everywhere";
    if (guards.empty()) return "total";
    std::string s;
    for (const auto& g : guards) { if (!s.empty()) s += " and "; s += g.print(); }
    return s;
}

}  // namespace algebra
