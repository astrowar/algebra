// ── Symbolic integration: polynomial * log(polynomial) by parts ───────────────
// Evaluates int P(x) * log(Q(x)) dx = v(x) * log(Q(x)) - int (v(x) * Q'(x)) / Q(x) dx
// by routing the secondary integral into the complete rational function integrator.
#include <algebra/integration/integration_detail.hpp>
#include <algebra/derivative/derivative.hpp>
#include <algebra/simplify/simplify.hpp>

#include <string>
#include <string_view>
#include <utility>

namespace algebra::detail::integration {

using E = Expr;

namespace {

auto integrate_monomial(const E& p, std::string_view var, UExpr& v) -> bool {
    if (p.is_one()) {
        v = var_node(var);
        return true;
    }
    if (p.is_var(var)) {
        v = div2(pow2(var_node(var), number_int(2)), number_int(2));
        return true;
    }
    if (p.op == E::Op::Pow && p.lhs && p.rhs && p.lhs->is_var(var)) {
        if (auto n = is_int_number(*p.rhs)) {
            if (*n >= 1 && *n <= 10) {
                auto np1_exp = number_int(*n + 1);
                auto np1_div = number_int(*n + 1);
                v = div2(pow2(var_node(var), std::move(np1_exp)), std::move(np1_div));
                return true;
            }
        }
    }
    return false;
}

} // namespace

auto try_poly_log(const E& f, std::string_view var) -> TermOutcome {
    using C = IntegrationCompletion;
    TermOutcome o;

    const E* p_node = nullptr;
    const E* log_node = nullptr;

    if (f.op == E::Op::Apply && f.name() == "log" && f.args().size() == 1) {
        p_node = nullptr; // implies P = 1
        log_node = &f;
    } else if (f.op == E::Op::Mul && f.lhs && f.rhs) {
        if (f.rhs->op == E::Op::Apply && f.rhs->name() == "log" && f.rhs->args().size() == 1) {
            p_node = f.lhs.get();
            log_node = f.rhs.get();
        } else if (f.lhs->op == E::Op::Apply && f.lhs->name() == "log" && f.lhs->args().size() == 1) {
            p_node = f.rhs.get();
            log_node = f.lhs.get();
        }
    }

    if (!log_node) return o;
    const E* Q = log_node->args()[0].get();
    if (!has_free_var(*Q, var)) return o;

    UExpr v;
    if (p_node) {
        if (!integrate_monomial(*p_node, var, v)) return o;
    } else {
        v = var_node(var);
    }

    auto v_clone = UExpr(v->clone());
    auto q_prime = algebra::derivative(UExpr(Q->clone()), var);
    if (!q_prime) return o;

    auto rat = div2(mul2(std::move(v), std::move(q_prime)), UExpr(Q->clone()));
    auto rs = integrate_rational(*rat, var);
    if (!rs.fired || rs.completion != C::Complete || !rs.primitive) return o;

    auto uv = mul2(std::move(v_clone), UExpr(log_node->clone()));
    o.primitive = sub2(std::move(uv), std::move(rs.primitive));
    o.completion = C::Complete; o.fired = true;
    o.coverage = IntegrationCoverage::ConditionalRegion;
    o.conditions.push_back(Q->print() + " > 0");
    for (auto& c : rs.conditions) o.conditions.push_back(std::move(c));

    return o;
}

} // namespace algebra::detail::integration
