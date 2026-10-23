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
#include <stdexcept>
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

auto parse_comparison(Parser& p) -> UCond {
    p.skip_space();
    if (!p.eof() && p.peek() == '!') {
        ++p.pos;
        auto inner = parse_comparison(p);
        return Condition::not_c(std::move(inner));
    }
    if (!p.eof() && p.peek() == '(') {
        const std::size_t save = p.pos;
        try {
            ++p.pos;                                    // consume '('
            auto inner = parse_boolean(p);
            p.skip_space();
            if (!p.eof() && p.peek() == ')') {
                ++p.pos;
                return inner;
            }
        } catch (const std::exception&) {
            // not a boolean group — fall through to the arithmetic reading
        }
        p.pos = save;
    }
    auto e = p.expr();
    if (auto cmp = consume_cmp_op(p)) {
        auto rhs = p.expr();
        return Condition::atom(*cmp, std::move(e), std::move(rhs));
    }
    // No comparison operator: only the True / False keywords are allowed in
    // boolean context (parsed as Variable nodes by the arithmetic level).
    if (e->op == Expr::Op::Variable) {
        if (e->name == "True") return Condition::true_c();
        if (e->name == "False") return Condition::false_c();
    }
    throw std::runtime_error{
        "expected a comparison operator (==, !=, <, <=, >, >=) at position "
        + std::to_string(p.pos)};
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

auto parse_and(Parser& p) -> UCond {
    auto left = parse_comparison(p);
    while (true) {
        p.skip_space();
        if (p.pos + 1 < p.s.size() && p.s[p.pos] == '&' && p.s[p.pos + 1] == '&') {
            p.pos += 2;
            auto right = parse_comparison(p);
            left = combine(Condition::Op::And, std::move(left), std::move(right));
        } else {
            return left;
        }
    }
}

auto parse_boolean(Parser& p) -> UCond {
    Parser::DepthGuard guard{p};
    auto left = parse_and(p);
    while (true) {
        p.skip_space();
        if (p.pos + 1 < p.s.size() && p.s[p.pos] == '|' && p.s[p.pos + 1] == '|') {
            p.pos += 2;
            auto right = parse_and(p);
            left = combine(Condition::Op::Or, std::move(left), std::move(right));
        } else {
            return left;
        }
    }
}
}  // namespace algebra::detail::parser

namespace algebra {

auto parse_condition(std::string_view s,
                                         std::set<std::string> variables ,
                                         int max_nesting )
    -> UCond {
    detail::parser::Parser p{s, std::move(variables), max_nesting};
    auto result = detail::parser::parse_boolean(p);
    p.skip_space();
    if (!p.eof())
        throw std::runtime_error{"trailing characters at position " + std::to_string(p.pos)};
    return result;
}
}  // namespace algebra
