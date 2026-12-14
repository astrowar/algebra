// slv_followup_probe.cpp — SHC-SLV follow-ups: isolar a recusa de AF-03 (forma x/2 no
// argumento), variantes afim (a negativo, a decimal/Numeric-opaco) e domínio Integer.
#include "symmath/symmath.hpp"

#include <cstdio>
#include <string>

using namespace symmath;

static Expression X() { return symbol("x"); }

namespace {

std::string json_escape(const std::string& s) {
  std::string out;
  for (char ch : s) {
    if (ch == '"' || ch == '\\') out += '\\';
    out += ch;
  }
  return out;
}

void run_case(const char* id, const std::vector<Expression>& equations,
              SolveDomain domain = SolveDomain::Real) {
  SolutionSet s;
  try {
    SolveOptions o;
    o.domain = domain;
    s = solve(equations, {X()}, {}, o);
  } catch (const std::exception& e) {
    std::printf("{\"id\":\"%s\",\"threw\":\"%s\"}\n", id, json_escape(e.what()).c_str());
    return;
  }
  std::printf("{\"id\":\"%s\",\"status\":\"%s\",\"failure\":\"%s\",\"nsol\":%zu,\"roots\":[",
              id, solve_status_name(s.status), failure_kind_name(s.failure), s.solutions.size());
  for (std::size_t i = 0; i < s.solutions.size(); ++i)
    for (const auto& rep : s.solutions[i])
      std::printf("%s\"%s\"", i ? "," : "",
                  json_escape((format(rep.from) + "=" + format(rep.to)).c_str()).c_str());
  std::printf("]}\n");
}

Expression eq(Expression lhs) { return cond_equal(lhs, number(0)); }

}  // namespace

int main() {
  // forma DIVISION no argumento: sin(x/2)=0 vs sin(x*(1/2))=0 (mesma matemática)
  run_case("FU-01-sin-divx2-zero", {eq(sin(X() / number(2)))});
  run_case("FU-02-sin-mulhalf-x-zero", {eq(sin(X() * rational(1, 2)))});
  run_case("FU-03-cos-divx3-pio2-half",
           {eq(cos(X() / number(3) - pi() / number(2)) - rational(1, 2))});
  run_case("FU-04-sin-negx-half", {eq(sin(-X()) - rational(1, 2))});
  run_case("FU-05-sin-decimal-x-half", {eq(sin(X() * number(5) / number(10)) - rational(1, 2))});
  run_case("FU-06-sin-irrational-a-x", {eq(sin(sqrt(number(2)) * X()))});
  run_case("FU-07-sin-halfx-zero-domain-int", {eq(sin(X() / number(2)))},
           SolveDomain::Integer);
  run_case("FU-08-sin-half-complex-explicit", {eq(sin(X()) - rational(1, 2))},
           SolveDomain::Complex);
  return 0;
}