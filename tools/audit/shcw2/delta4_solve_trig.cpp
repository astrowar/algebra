// delta4_solve_trig.cpp — Onda 2 / Delta 4: enumeração das formas de equação TRIG sob solve
// (domain=Real, mode=Complete) para transformar os "SKIP-sem-spec" em julgamento auditável.
// Serializa: status, failure, proven_empty, nsol e as ligações (from->to) de cada solução.
#include "symmath/symmath.hpp"

#include <cstdio>
#include <string>
#include <vector>

using namespace symmath;

namespace {

std::string ser(const Expression& e) {
  if (e.is_null()) return "null";
  auto qa = [&](const std::string& tag) {
    std::string out = "[\"" + tag + "\"";
    for (const Expression& a : e.args()) out += "," + ser(a);
    return out + "]";
  };
  switch (e.type()) {
    case NodeType::Rational: {
      const Rational r = e.rational_value();
      return "[\"rat\"," + r.numerator().to_decimal() + "," + r.denominator().to_decimal() + "]";
    }
    case NodeType::Symbol: return "[\"sym\",\"" + std::string(e.symbol_identity().text()) + "\"]";
    case NodeType::Constant: return "[\"const\",\"" + std::string(e.symbol_identity().text()) + "\"]";
    case NodeType::Add: return qa("add");
    case NodeType::Mul: return qa("mul");
    case NodeType::Pow: return qa("pow");
    case NodeType::Fn: return qa(std::string(fn_kind_name(e.fn_kind())));
    case NodeType::Extended:
      return "[\"ext\",\"" + std::string(extended_kind_name(extended_kind_of(e))) + "\"]";
    default: return "[\"other\"]";
  }
}

Expression X() { return symbol("x"); }

void run_case(const char* id, const char* shape, const std::vector<Expression>& eqs,
              const std::vector<Expression>& unknowns) {
  SolveOptions opt;
  opt.mode = SolveMode::Complete;
  opt.domain = SolveDomain::Real;
  const SolutionSet s = solve(eqs, unknowns, {}, opt);
  std::string j = "{\"id\":\""; j += id; j += "\",\"shape\":\""; j += shape;
  j += "\",\"eqs\":[";
  for (size_t i = 0; i < eqs.size(); ++i) { if (i) j += ","; j += ser(eqs[i]); }
  j += "],\"unknowns\":[";
  for (size_t i = 0; i < unknowns.size(); ++i) { if (i) j += ","; j += ser(unknowns[i]); }
  j += "],\"engine\":{\"status\":\""; j += solve_status_name(s.status);
  j += "\",\"failure\":\""; j += failure_kind_name(s.failure);
  j += "\",\"proven_empty\":"; j += s.proven_empty() ? "true" : "false";
  j += ",\"nsol\":" + std::to_string(s.solutions.size());
  j += ",\"ncond\":" + std::to_string(s.conditions.items().size());
  j += ",\"solutions\":[";
  for (size_t i = 0; i < s.solutions.size(); ++i) {
    if (i) j += ",";
    j += "[";
    for (size_t b = 0; b < s.solutions[i].size(); ++b) {
      if (b) j += ",";
      j += "[[" + ser(s.solutions[i][b].from) + "]," + ser(s.solutions[i][b].to) + "]";
    }
    j += "]";
  }
  j += "]}}";
  std::printf("%s\n", j.c_str());
  std::fflush(stdout);
}

}  // namespace

int main() {
  const Expression half = rational(1, 2);
  // --- mono sin/cos/tan(x)=c com c RACIONAL concreto (dobra B) ---
  run_case("S1-sin-x-half", "mono-sin-rational", {cond_equal(sin(X()), half)}, {X()});
  run_case("S2-sin-x-neg-half", "mono-sin-rational", {cond_equal(sin(X()), rational(-1, 2))}, {X()});
  run_case("S3-sin-x-zero", "mono-sin-rational", {cond_equal(sin(X()), number(0))}, {X()});
  run_case("S4-sin-x-two-out-of-range", "mono-sin-rational", {cond_equal(sin(X()), number(2))}, {X()});
  run_case("S5-cos-x-half", "mono-cos-rational", {cond_equal(cos(X()), half)}, {X()});
  run_case("S6-cos-x-one", "mono-cos-rational", {cond_equal(cos(X()), number(1))}, {X()});
  run_case("S7-cos-x-three-out-of-range", "mono-cos-rational", {cond_equal(cos(X()), number(3))}, {X()});
  run_case("S8-tan-x-one", "mono-tan-rational", {cond_equal(tan(X()), number(1))}, {X()});
  run_case("S9-tan-x-neg2", "mono-tan-rational", {cond_equal(tan(X()), number(-2))}, {X()});
  // c NÃO racional concreto (BranchLimited POPULADO por gated_family)
  run_case("S10-sin-x-pi-over6-const-mul", "mono-sin-nonrational-c",
           {cond_equal(sin(X()), make_mul({rational(1, 2), pi()}))}, {X()});   // π/2 como mul — fora |c|≤1? π/2>1!
  run_case("S11-cos-x-sqrt2half-opaco", "mono-cos-nonrational-c",
           {cond_equal(cos(X()), sqrt(number(2)) / number(2))}, {X()}); // √2/2 opaco (não-Rational)
  // --- argumento AFIM concreto (dobra C) ---
  run_case("S12-sin-2x-half", "affine-concrete", {cond_equal(sin(make_mul({number(2), X()})), half)}, {X()});
  run_case("S13-sin-2x-plus-1-half", "affine-concrete",
           {cond_equal(sin(make_mul({number(2), X()}) + number(1)), half)}, {X()});
  run_case("S14-cos-3x-neg-half", "affine-concrete",
           {cond_equal(cos(make_mul({number(3), X()})), rational(-1, 2))}, {X()});
  run_case("S15-tan-2x-one", "affine-concrete", {cond_equal(tan(make_mul({number(2), X()})), number(1))}, {X()});
  run_case("S16-sin-half-x-div-form", "affine-concrete-div",
           {cond_equal(sin(X() / number(2)), half)}, {X()});            // operator/ vs *rational (§3#13)
  // --- família ZERO c=0 com incógnita/argumento simbólico (dobras B/C × capture; SLVF-001) ---
  run_case("S17-sin-k-zero-unknown-k", "zero-family-unknown-k", {cond_equal(sin(symbol("k")), number(0))},
           {symbol("k")});
  run_case("S18-cos-k-half-unknown-k", "mono-unknown-k", {cond_equal(cos(symbol("k")), half)},
           {symbol("k")});
  run_case("S19-sin-a-x-zero-symbolic-a", "zero-family-symbolic-arg",
           {cond_equal(sin(make_mul({symbol("a"), X()})), number(0))}, {X()});
  run_case("S20-sin-x-equal-symbolic-a", "mono-symbolic-c", {cond_equal(sin(X()), symbol("a"))}, {X()});
  // --- formas FORA das dobras (recusa/decaimento honesto esperado) ---
  run_case("S21-sin-x-plus-cos-x-zero", "outside-sum-two-fns",
           {cond_equal(sin(X()) + cos(X()), number(0))}, {X()});
  run_case("S22-sin-x-pow2-quarter", "outside-pow-of-fn",
           {cond_equal(pow(sin(X()), number(2)), rational(1, 4))}, {X()});
  run_case("S23-sin-2x-eq-sin-x", "outside-two-fns",
           {cond_equal(sin(make_mul({number(2), X()})), sin(X()))}, {X()});
  run_case("S24-sin-x-plus-1-eq-pi-six", "affine-nonliteral-c",
           {cond_equal(sin(X() + number(1)), make_mul({rational(1, 6), pi()}))}, {X()});
  // --- controles não-trig (baseline do fluxo DEC-04=B) ---
  run_case("S25-x2-eq-4-control", "control-polynomial", {cond_equal(pow(X(), number(2)), number(4))}, {X()});
  run_case("S26-exp-x-eq-2-control", "control-exp", {cond_equal(exp(X()), number(2))}, {X()});
  // --- sistema trig 2 incógnitas ---
  run_case("S27-system-sin-x-cos-y", "system-two-unknowns",
           {cond_equal(sin(X()), half), cond_equal(cos(symbol("y")), half)},
           {X(), symbol("y")});
  return 0;
}