// ── Definitions for <algebra/canonicalize_detail.hpp> (compiled once, not per TU)─────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/canonicalize/canonicalize_detail.hpp>

#include <algorithm>
#include <limits>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace algebra::detail::canonicalize {

auto format_number(const NumValue& v) -> std::string {
    std::ostringstream os;
    if (v.is_real())
        os.precision(std::numeric_limits<double>::max_digits10);
    os << v;
    return os.str();
}

auto sort_key(const Expr& e) -> std::string {
    using E = Expr;
    switch (e.op) {
        case E::Op::Number:   return "n:" + format_number(e.num);
        case E::Op::Variable: return "v:" + e.name;
        case E::Op::Neg:      return "(neg " + sort_key(*e.lhs) + ")";
        case E::Op::Add:      return "(add " + sort_key(*e.lhs) + " " + sort_key(*e.rhs) + ")";
        case E::Op::Sub:      return "(sub " + sort_key(*e.lhs) + " " + sort_key(*e.rhs) + ")";
        case E::Op::Mul:      return "(mul " + sort_key(*e.lhs) + " " + sort_key(*e.rhs) + ")";
        case E::Op::Div:      return "(div " + sort_key(*e.lhs) + " " + sort_key(*e.rhs) + ")";
        case E::Op::Pow:      return "(pow " + sort_key(*e.lhs) + " " + sort_key(*e.rhs) + ")";
        case E::Op::Apply: {
            std::string s = "(call " + e.name;
            for (auto& a : e.args) s += " " + sort_key(*a);
            s += ")";
            return s;
        }
    }
    return {};
}

auto has_variable(const Expr& e) -> bool {
    using E = Expr;
    switch (e.op) {
        case E::Op::Variable: return true;
        case E::Op::Number:   return false;
        case E::Op::Neg:      return has_variable(*e.lhs);
        case E::Op::Add:
        case E::Op::Sub:
        case E::Op::Mul:
        case E::Op::Div:
        case E::Op::Pow:      return has_variable(*e.lhs) || has_variable(*e.rhs);
        case E::Op::Apply:
            for (auto& a : e.args)
                if (has_variable(*a)) return true;
            return false;
    }
    return false;
}

auto has_division(const Expr& e) -> bool {
    using E = Expr;
    switch (e.op) {
        case E::Op::Div:  return true;
        case E::Op::Neg:  return has_division(*e.lhs);
        case E::Op::Add:
        case E::Op::Sub:
        case E::Op::Mul:
        case E::Op::Pow:  return has_division(*e.lhs) || has_division(*e.rhs);
        case E::Op::Apply:
            for (auto& a : e.args)
                if (has_division(*a)) return true;
            return false;
        case E::Op::Number:
        case E::Op::Variable:
            return false;
    }
    return false;
}

auto operand_order(const Expr& e) -> std::pair<int, std::string> {
    return {has_variable(e) ? 0 : 1, sort_key(e)};
}

auto gather(UExpr node, bool is_add,
            std::vector<UExpr>& out) -> void {
    using E = Expr;
    const auto target = is_add ? E::Op::Add : E::Op::Mul;
    if (node->op == target) {
        gather(std::move(node->lhs), is_add, out);
        gather(std::move(node->rhs), is_add, out);
    } else {
        out.push_back(algebra::canonicalize(std::move(node)));
    }
}

auto build_chain(std::vector<UExpr>& terms,
                 bool is_add) -> UExpr {
    using E = Expr;
    auto acc = std::move(terms.front());
    for (std::size_t i = 1; i < terms.size(); ++i) {
        auto next = std::move(terms[i]);
        if (is_add) acc = E::add(std::move(acc), std::move(next));
        else        acc = E::mul(std::move(acc), std::move(next));
    }
    return acc;
}
}  // namespace algebra::detail::canonicalize
