// ── Definitions for <algebra/parser_condition.hpp> (compiled once, not per TU)────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <parser.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/parser/parser.hpp>
#include <algebra/parser/parser_condition.hpp>

#include <cstddef>
#include <memory>
#include <optional>
#include <set>
#include <string>

namespace algebra::detail::parser {

auto consume_cmp_op(Parser& p) -> std::optional<Condition::Op> {
    p.skip_space();
    if (p.pos + 1 < p.s.size()) {
        std::string_view two = p.s.substr(p.pos, 2);
        if (two == "==") { p.pos += 2; return Condition::Op::Eq; }
        if (two == "!=") { p.pos += 2; return Condition::Op::Ne; }
        if (two == "<=") { p.pos += 2; return Condition::Op::Le; }
        if (two == ">=") { p.pos += 2; return Condition::Op::Ge; }
    }
    char c = p.peek();
    if (c == '<') { ++p.pos; return Condition::Op::Lt; }
    if (c == '>') { ++p.pos; return Condition::Op::Gt; }
    return std::nullopt;
}

auto parse_comparison(Parser& p) -> std::optional<UCond> {
    p.skip_space();
    if (!p.eof() && p.peek() == '!') {
        ++p.pos;
        auto inner = parse_comparison(p);
        if (!inner) return std::nullopt;
        return Condition::not_c(std::move(*inner));
    }
    if (!p.eof() && p.peek() == '(') {
        // Boolean-vs-arithmetic '(' probe. Without exceptions this is a
        // save / attempt / restore rather than a try / catch: if the boolean
        // reading fails we rewind the cursor and the saved error state and let
        // the arithmetic primary handle the group.
        const std::size_t save = p.pos;
        const bool saved_failed = p.failed;
        const std::string saved_error = p.error;
        ++p.pos;                                    // consume '('
        auto inner = parse_boolean(p);
        p.skip_space();
        if (inner && !p.eof() && p.peek() == ')') {
            ++p.pos;
            return std::move(*inner);
        }
        p.pos = save;
        p.failed = saved_failed;
        p.error = saved_error;
    }
    auto e = p.expr();
    if (!e) return std::nullopt;
    Expr& en = **e;
    if (auto cmp = consume_cmp_op(p)) {
        auto rhs = p.expr();
        if (!rhs) return std::nullopt;
        return Condition::atom(*cmp, std::move(*e), std::move(*rhs));
    }
    // No comparison operator: only the True / False keywords are allowed in
    // boolean context (parsed as Variable nodes by the arithmetic level).
    if (en.op == Expr::Op::Variable) {
        if (name_eq(en.name(), "True")) return Condition::true_c();
        if (name_eq(en.name(), "False")) return Condition::false_c();
    }
    p.fail("expected a comparison operator (==, !=, <, <=, >, >=) at position "
        + std::to_string(p.pos));
    return std::nullopt;
}

auto combine(Condition::Op k,
             UCond a,
             UCond b)
    -> UCond {
    std::vector<UCond> cs;
    cs.push_back(std::move(a));
    cs.push_back(std::move(b));
    return Condition::connective(k, std::move(cs));
}

auto parse_and(Parser& p) -> std::optional<UCond> {
    auto left = parse_comparison(p);
    if (!left) return std::nullopt;
    while (true) {
        p.skip_space();
        if (p.pos + 1 < p.s.size() && p.s[p.pos] == '&' && p.s[p.pos + 1] == '&') {
            p.pos += 2;
            auto right = parse_comparison(p);
            if (!right) return std::nullopt;
            left = combine(Condition::Op::And, std::move(*left), std::move(*right));
        } else {
            return left;
        }
    }
}

auto parse_boolean(Parser& p) -> std::optional<UCond> {
    Parser::DepthGuard guard{p};
    // Bail when the ceiling is hit — like the expression parser's unary()/expr()
    // guards. Without this the '(' probe keeps recursing past the limit (3
    // frames per paren level) and overflows the stack under ASan before the
    // counter itself reaches max_depth (ROB-04 condition ceiling).
    if (guard.over) return std::nullopt;
    auto left = parse_and(p);
    if (!left) return std::nullopt;
    while (true) {
        p.skip_space();
        if (p.pos + 1 < p.s.size() && p.s[p.pos] == '|' && p.s[p.pos + 1] == '|') {
            p.pos += 2;
            auto right = parse_and(p);
            if (!right) return std::nullopt;
            left = combine(Condition::Op::Or, std::move(*left), std::move(*right));
        } else {
            return left;
        }
    }
}
}  // namespace algebra::detail::parser

namespace algebra {

auto parse_condition(std::string_view s,
                                         std::set<std::string> variables ,
                                         int max_nesting ,
                                         std::string* err)
    -> UCond {
    detail::parser::Parser p{s, std::move(variables), max_nesting};
    auto result = detail::parser::parse_boolean(p);
    p.skip_space();
    if (!p.eof())
        p.fail("trailing characters at position " + std::to_string(p.pos));
    if (p.failed || !result) {
        if (err) *err = p.failed ? p.error : std::string{"parse_condition: failed"};
        return nullptr;
    }
    return std::move(*result);
}
}  // namespace algebra
