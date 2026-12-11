#include <algebra/equality/equality.hpp>
#include <algebra/derivative/derivative.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/manipulation/manipulation.hpp>
#include <algebra/parser/parser.hpp>
#include <algebra/systems/systems.hpp>

#include <iostream>

int main() {
    using namespace algebra;

    // The numeric module renders into a caller buffer; this demo frontend is
    // where std::string is born (the lib itself never manipulates text).
    const auto num_text = [](const NumValue& v) -> std::string {
        char buf[96];
        const std::size_t n = to_string(v, buf, sizeof buf);
        return std::string(buf, n < sizeof buf ? n : sizeof buf - 1);
    };

    std::cout << "=== Manipulation layer ===\n";

    auto e1 = parse("1+1");
    std::cout << e1->print() << " = " << num_text(e1->evaluate()) << "\n";

    auto e2 = parse("2+x+x+x*x");
    std::cout << e2->print() << "\n";
    auto e2s = simplify(std::move(e2));
    std::cout << "  -> " << e2s->print() << "\n";

    auto e3 = parse("-(-(-1))");
    auto e3s = simplify(std::move(e3));
    std::cout << "  -> " << e3s->print() << "\n";

    // Mixed numeric kinds in one tree: Int + Real leaves (1 + 3.14).
    auto e4 = parse("1+3.14");
    std::cout << e4->print() << " = " << num_text(e4->evaluate()) << "\n";

    // Exact rational arithmetic — 1/3 is stored exactly, so three of them
    // sum to exactly 1 (a double would give 0.999999...).
    auto e5 = simplify(parse("1/3 + 1/3 + 1/3"));
    std::cout << "1/3 + 1/3 + 1/3 = " << e5->print() << "   (exact Rational)\n";

    // pi is a reserved constant (Variable) that evaluates to a Real.
    auto e6 = parse("1+pi");
    std::cout << e6->print() << " = " << num_text(e6->evaluate()) << "\n";

    // Fixed trig relation table: reduce composes, expand splits.
    auto t1 = trig_reduce(parse("2*tan(x)/(1+tan(x)^2)"));
    std::cout << "TrigReduce 2*tan(x)/(1+tan(x)^2) = " << t1->print() << "\n";
    auto t2 = trig_reduce(parse("sin(x)^2 - cos(x)^2"));
    std::cout << "TrigReduce sin(x)^2 - cos(x)^2  = " << t2->print() << "\n";
    auto t3 = trig_expand(parse("sin(2*x)"));
    std::cout << "TrigExpand sin(2x)               = " << t3->print() << "\n";

    std::cout << "\n=== Derivatives (d/dx) ===\n";
    auto d1 = derivative(parse("x^2 + 2*x + 5"), "x");
    std::cout << "d/dx  x^2 + 2*x + 5          = " << d1->print() << "\n";
    auto d2 = derivative(parse("sin(x^2)"), "x");
    std::cout << "d/dx  sin(x^2)               = " << d2->print() << "\n";
    auto d3 = derivative(parse("x^x"), "x");
    std::cout << "d/dx  x^x                    = " << d3->print()
              << "   (general power rule)\n";
    auto d4 = derivative(parse("sin(exp(sqrt(log(x^2+1))))"), "x");
    std::cout << "d/dx  sin(exp(sqrt(log(x^2+1))))\n      = " << d4->print() << "\n";

    std::cout << "\n=== Equality engine: context-aware proofs ===\n";

    EqualityContext plain;   // exact arithmetic, no symbol constraints
    EqualityContext pos;     // same, but asserts x > 0
    pos.symbols["x"].push_back(Constraint::Positive);

    // 1. A context changes the verdict: abs(x) == x is false in general
    //    (disproved at a witness, e.g. x = -1) but provable under x > 0.
    auto absx = parse("abs(x)");
    auto xvar = parse("x");
    auto r0 = check_equality(*absx, *xvar, plain);  // no sign fact -> witness x < 0
    auto r1 = check_equality(*absx, *xvar, pos);    // x > 0 lets abs(x) -> x fire
    std::cout << "abs(x) == x   without context : " << to_string(r0.status)
              << "  (reason: " << to_string(r0.reason) << ")\n";
    std::cout << "abs(x) == x   under x > 0     : " << to_string(r1.status)
              << "  (method: " << to_string(*r1.method) << ")\n";

    // 2. The SAME pair, two verdicts — the domain policy changes the question.
    auto num = parse("(2*x)/x");
    auto den = parse("2");
    auto sd = check_equality(*num, *den, plain);  // SameDomain (default)
    EqualityOptions cd;                           // CommonDomain
    cd.domain_policy = DomainPolicy::CommonDomain;
    auto ce = check_equality(*num, *den, plain, cd);
    std::cout << "(2*x)/x == 2   SameDomain     : " << to_string(sd.status)
              << "  (" << sd.domain_note << ")\n";
    std::cout << "(2*x)/x == 2   CommonDomain   : " << to_string(ce.status)
              << "  (method: " << to_string(*ce.method) << ")\n";

    // 3. Human-readable explanation, then independent verification.
    std::cout << "\n  explain(" << to_string(ce.status) << "):\n"
              << "    " << explain(ce) << "\n";
    auto rep = verify_result(ce, *num, *den, plain, cd);
    std::cout << "  verify_result -> " << to_string(rep.status) << ": " << rep.detail
              << "\n";

    // 4. A NotEqual verdict carries a verified value witness. Tamper with the
    //    certificate and the independent checker rejects it.
    auto p1 = parse("x+1");
    auto p2 = parse("x+2");
    auto ne = check_equality(*p1, *p2, plain);
    std::cout << "\nx+1 == x+2 -> " << to_string(ne.status) << "  (method: "
              << to_string(*ne.method) << ")\n";
    std::cout << "  verify_result            -> "
              << to_string(verify_result(ne, *p1, *p2).status) << "\n";
    // Copy only the certificate's copyable evidence fields (it owns
    // unique_ptr snapshots, so the whole struct is not copyable) and flip
    // the claimed verdict — a textbook tamper.
    Certificate tampered;
    tampered.schema_version = ne.certificate->schema_version;
    tampered.math_semantics_version = ne.certificate->math_semantics_version;
    tampered.kind = ne.certificate->kind;
    tampered.claimed_status = EqualityStatus::Equal;  // the tamper
    tampered.claimed_method = ne.certificate->claimed_method;
    tampered.witness = ne.certificate->witness;
    tampered.left_value = ne.certificate->left_value;
    tampered.right_value = ne.certificate->right_value;
    tampered.witness_side = ne.certificate->witness_side;
    auto rej = verify_certificate(tampered, *p1, *p2, plain, {});
    std::cout << "  verify_certificate(tampered) -> " << to_string(rej.status) << ": "
              << rej.detail << "\n";

    // 5. Honesty of the three-way verifier: an elementary rewrite has no
    //    independent checker yet, so verification is Unsupported — never a
    //    false Verified. The verdict itself still stands.
    auto unsup = verify_result(r1, *absx, *xvar, pos, {});
    std::cout << "\nverify_result(abs(x) == x under x > 0) -> "
              << to_string(unsup.status) << ": " << unsup.detail << "\n";

    // 6. A deterministic, budget-bounded trace (Detailed mode) of a proof.
    EqualityOptions trace;
    trace.domain_policy = DomainPolicy::CommonDomain;
    trace.evidence_mode = EvidenceMode::Detailed;
    auto traced = check_equality(*num, *den, plain, trace);
    std::cout << "\n  render_trace((2*x)/x == 2, CommonDomain, Detailed):\n"
              << render_trace(traced.trace);

    // 7. Stable machine-readable Unknown + always-populated resource usage.
    auto f = parse("f(x)");   // f, g are not in the function registry
    auto g = parse("g(x)");
    auto unk = check_equality(*f, *g, plain);
    std::cout << "f(x) == g(x) -> " << to_string(unk.status)
              << "  (reason: " << to_string(unk.reason) << ")\n";
    std::cout << "  usage: witness_candidates=" << unk.usage.witness_candidates
              << "  rewrite_steps=" << unk.usage.rewrite_steps
              << "  ast_nodes_peak=" << unk.usage.ast_nodes_peak << "\n";

    // 8. The layers compose: compute a derivative, then prove the result
    //    with the equality engine.
    auto ddx = derivative(parse("x^2"), "x");
    auto twox = parse("2*x");
    auto rder = check_equality(*ddx, *twox, plain);
    std::cout << "d/dx(x^2) == 2*x -> " << to_string(rder.status)
              << "  (method: " << to_string(*rder.method) << ")\n";

    std::cout << "\n=== Integer systems (Phase 7) ===\n";
    // Diophantine solve: the condition is parsed with parse_condition
    // (WL-style: ==, !=, <, <=, >, >=, &&, ||, !).
    auto cond = parse_condition("x^2 + 2 y^3 == 3681 && x > 0 && y > 0");
    auto sys = solve_systems(std::move(cond), {"x", "y"});
    std::cout << "Solve[x^2 + 2 y^3 == 3681 && x > 0 && y > 0, {x, y}, Integers]\n";
    std::cout << "  " << sys.print_summary();
    // A pure-linear system: the Gauss-Jordan rule pins the unique point
    // (x = 1, y = 1) — no enumeration involved.
    auto linear = solve_systems(parse_condition("x + y == 2 && x - y == 0"), {"x", "y"});
    std::cout << "Solve[x + y == 2 && x - y == 0, {x, y}, Integers]\n  "
              << linear.print_summary();
    // An unbounded system is reported honestly — never a false "Solved".
    auto unbounded = solve_systems(parse_condition("x + y == 1"), {"x", "y"});
    std::cout << "Solve[x + y == 1, {x, y}, Integers]\n  "
              << unbounded.print_summary();

    return 0;
}
