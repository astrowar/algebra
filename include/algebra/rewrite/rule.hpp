#pragma once
// ── Rule contracts (spec Regras_Transformacao_Funcoes_e_Testes.md §4) ──────
// Typed pattern → replacement pair.
//
// Metavariables (captures) have identity of their own in the Pattern: at
// construction each declared capture is compiled to a private internal
// name, so a capture can never be confused with a literal symbol in the
// tree (nor a literal with a capture). Literal variables in the pattern
// match by name only, exactly as the legacy match() does.
//
// The replacement is an immutable template prepared against a Pattern:
// only template variables whose names are captures of the pattern are
// captures; every other variable stays literal. Instantiation is a single,
// simultaneous pass: each occurrence of a capture is replaced by a fresh
// clone of the bound tree, and the captured tree itself is never re-scanned
// (a capture that is itself a variable keeps its name).
//
// make_rule() validates the pair and refuses a template that names a
// metavariable the pattern never declared (MT-10).
//
#include <algebra/matching/matching.hpp>

#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace algebra {

// ── Metavariable identity ───────────────────────────────────────────────────
// One declared capture of a Pattern. `name` is the name the caller
// declared; `compiled` is the private internal variable name used in the
// compiled pattern tree (and the key used in match() bindings).
struct MetaVar {
    int         id       = -1;
    std::string name;
    std::string compiled;
};

// ── Pattern ─────────────────────────────────────────────────────────────────
// An Expr tree plus the set of variable names that act as captures.
// Construction compiles the tree: every capture is renamed to a private
// internal name (chosen not to collide with any literal occurring in the
// tree), so the legacy match() can be reused without ambiguity.
// Move-only, like Expr.
class Pattern {
public:
    Pattern() = default;
    // `metas` names the captures; every other Variable node is literal.
    Pattern(UExpr tree, std::set<std::string> metas);

    // The compiled tree: captures already renamed to internal names.
    [[nodiscard]] auto compiled_tree() const -> const Expr& { return tree_; }
    // Internal names that match() must treat as metavariables.
    [[nodiscard]] auto internal_names() const -> const std::set<std::string>& { return internal_; }
    // Same set as SYMBOL IDS — what match()/match_ac() take since the P4 id
    // migration (interning the internal names once, cached).
    [[nodiscard]] auto pattern_var_ids() const -> const std::set<SymbolId>& {
        if (ids_.empty())
            for (const auto& n : internal_) ids_.insert(intern_name(n));
        return ids_;
    }
    // Declared captures, in declaration (sorted) order.
    [[nodiscard]] auto variables() const -> const std::vector<MetaVar>& { return vars_; }
    // Translate one internal name back to the user-declared name
    // (names that are not internal names are returned unchanged).
    [[nodiscard]] auto user_name(const std::string& internal_name) const -> std::string;
    // MatchResult bindings (keyed by internal names) → user-declared names.
    [[nodiscard]] auto user_bindings(const MatchResult& m) const -> Bindings;

private:
    Expr                    tree_{};
    std::set<std::string>   internal_{};
    std::vector<MetaVar>    vars_{};
    std::map<std::string, std::string> internal_to_user_{};
    mutable std::set<SymbolId> ids_{};   // cache do pattern_var_ids()
};

// ── Replacement ──────────────────────────────────────────────────────────────
// Immutable template prepared against a Pattern. Template variables whose
// names are captures of the pattern are compiled to the pattern's internal
// names; every other variable stays literal.
class Replacement {
public:
    Replacement() = default;
    // `metas` names the captures used in the template; they must all be
    // declared by `pattern` (make_rule enforces this). A direct violation is
    // reported through ok() (never thrown); the offending capture is simply
    // left un-renamed so the compiled tree stays well-formed.
    Replacement(UExpr template_tree, std::set<std::string> metas,
               const Pattern& pattern);

    // Single, simultaneous instantiation: every occurrence of a capture is
    // replaced by a fresh clone of the bound tree; captured trees are never
    // re-scanned. Unbound captures fall back to the user-declared name
    // (a programming error; the result stays well-formed).
    [[nodiscard]] auto instantiate(const MatchResult& m) const -> UExpr;

    // False when a declared meta was missing from the pattern (degraded rename).
    [[nodiscard]] auto ok() const -> bool { return ok_; }

private:
    Expr tree_{};
    bool ok_ = true;
    std::map<std::string, std::string> to_user_{}; // compiled name → user name
};

// ── Rule ────────────────────────────────────────────────────────────────────
// pattern -> replacement. No condition yet: typed conditions
// (Proven/Disproven/Unknown) are a later step; a rule without a guard means
// "always approved".
struct Rule {
    // Borrowed immutable label — interned by make_rule() from the caller's text
    // (symbol store owns the memory; process lifetime). See rewrite.hpp.
    const char* name = nullptr;
    Pattern     pattern;
    Replacement replacement;
};

// ── make_rule ───────────────────────────────────────────────────────────────
// Validates the pair and compiles both sides. Returns nullopt when the
// template names a metavariable the pattern never declared.
[[nodiscard]] auto make_rule(UExpr pattern_tree, std::set<std::string> pattern_metas,
                             UExpr template_tree, std::set<std::string> template_metas,
                             std::string name = "") -> std::optional<Rule>;

} // namespace algebra
