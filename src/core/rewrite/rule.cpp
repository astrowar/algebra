// ── Definitions for <algebra/rewrite/rule.hpp> (compiled once, not per TU) ──────
// Pattern/Replacement compilation, user-name translation, make_rule validation.
#include <algebra/rewrite/rule.hpp>

#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <string_view>

namespace algebra {

namespace {

auto collect_variables(const Expr& n) -> std::set<std::string> {
    std::set<std::string> out;
    std::function<void(const Expr&)> walk = [&](const Expr& e) {
        switch (e.op) {
            case Expr::Op::Variable: out.insert(std::string(e.name())); break;
            case Expr::Op::Neg:      walk(*e.lhs); break;
            case Expr::Op::Add:
            case Expr::Op::Sub:
            case Expr::Op::Mul:
            case Expr::Op::Div:
            case Expr::Op::Pow:      walk(*e.lhs); walk(*e.rhs); break;
            case Expr::Op::Apply:   for (auto& a : e.args()) walk(*a); break;
            case Expr::Op::Number:  break;
        }
    };
    walk(n);
    return out;
}

// Rebuild the tree renaming every Variable node whose name is in `rename`;
// every other node is cloned verbatim.
auto rename_tree(const Expr& n, const std::map<std::string, std::string>& rename)
    -> UExpr {
    if (n.op == Expr::Op::Variable) {
        auto it = rename.find(std::string(n.name()));
        return Expr::variable(it == rename.end() ? n.name() : it->second);
    }
    auto e = Expr::shell(n);   // shape copied inside the expr module
    if (n.lhs) e->lhs = rename_tree(*n.lhs, rename);
    if (n.rhs) e->rhs = rename_tree(*n.rhs, rename);
    for (const auto& a : n.args()) e->args().push_back(rename_tree(*a, rename));
    return e;
}

} // namespace

Pattern::Pattern(UExpr tree, std::set<std::string> metas) {
    const auto literals = collect_variables(*tree);
    std::map<std::string, std::string> rename; // user name → internal name
    for (const auto& m : metas) { // std::set: sorted, deterministic
        MetaVar v;
        v.id   = static_cast<int>(vars_.size());
        v.name = m;
        // Internal names use a private namespace (\x01 prefix) that is
        // avoided when it collides with a literal occurring in the tree.
        std::string cand = std::string("\x01meta") + std::to_string(v.id);
        while (literals.count(cand)) {
            ++v.id;
            cand = std::string("\x01meta") + std::to_string(v.id);
        }
        v.compiled = cand;
        rename[m]      = cand;
        vars_.push_back(v);
        internal_to_user_[cand] = m;
        internal_.insert(cand);
    }
    auto compiled = rename_tree(*tree, rename);
    // Move the node's contents into the by-value member and let the unique_ptr
    // free the now-empty root. `compiled.release()` here leaked that root object
    // on every Pattern built (found by the ASan CI job).
    tree_ = std::move(*compiled);
}

auto Pattern::user_name(const std::string& internal_name) const -> std::string {
    auto it = internal_to_user_.find(internal_name);
    return it == internal_to_user_.end() ? internal_name : it->second;
}

auto Pattern::user_bindings(const MatchResult& m) const -> Bindings {
    // Keys cross as SYMBOL IDS: the internal (meta<n>) id decodes once here,
    // maps back to the user name, and interns to the user-name id so condition
    // atoms (written in user text) resolve against the bindings.
    Bindings out;
    for (const auto& [k, v] : m.bindings) {
        const std::string internal{name_of(k)};
        out[intern_name(user_name(internal))] = v;
    }
    return out;
}

Replacement::Replacement(UExpr template_tree, std::set<std::string> metas,
                         const Pattern& pattern) {
    std::map<std::string, std::string> rename; // user name → internal name
    for (const auto& m : metas) {
        bool known = false;
        for (const auto& v : pattern.variables())
            if (v.name == m) {
                rename[m] = v.compiled;
                to_user_[v.compiled] = m;
                known = true;
                break;
            }
        if (!known)
            ok_ = false;   // undeclared meta: degraded, not fatal (no-exceptions)
    }
    auto compiled = rename_tree(*template_tree, rename);
    tree_ = std::move(*compiled);   // same ownership rule as Pattern
}

auto Replacement::instantiate(const MatchResult& m) const -> UExpr {
    std::function<UExpr(const Expr&)> rec = [&](const Expr& n) -> UExpr {
        if (n.op == Expr::Op::Variable) {
            auto it = m.bindings.find(n.sym_id());
            if (it != m.bindings.end())
                return it->second->clone();
            auto tu = to_user_.find(std::string(n.name()));
            if (tu != to_user_.end())
                return Expr::variable(tu->second); // unbound capture fallback
            return n.clone();
        }
        auto e = Expr::shell(n);   // shape copied inside the expr module
        if (n.lhs) e->lhs = rec(*n.lhs);
        if (n.rhs) e->rhs = rec(*n.rhs);
        for (const auto& a : n.args()) e->args().push_back(rec(*a));
        return e;
    };
    return rec(tree_);
}

auto make_rule(UExpr pattern_tree, std::set<std::string> pattern_metas,
               UExpr template_tree, std::set<std::string> template_metas,
               std::string name) -> std::optional<Rule> {
    // A template metavariable must be declared by the pattern (MT-10).
    for (const auto& t : template_metas)
        if (!pattern_metas.count(t))
            return std::nullopt;
    Rule r;
    r.name = intern_ptr(name);   // store-owned pointer (P4 ownership rule)
    r.pattern = Pattern(std::move(pattern_tree), std::move(pattern_metas));
    r.replacement =
        Replacement(std::move(template_tree), std::move(template_metas), r.pattern);
    return r;
}

} // namespace algebra
