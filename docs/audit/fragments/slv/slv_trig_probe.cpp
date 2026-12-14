// slv_trig_probe.cpp — MISSÃO SHC-SLV (auditoria-atalhos frente SOLVE): malha B1 das famílias
// trig mono-termo/afim/zeros + herança SOLV-001/002 + pegadinhas. REPORT-ONLY: só lê o motor.
// Saída: uma linha JSONL por caso em stdout (campo "raw" traz o s-expression formatado do root).
#include "symmath/symmath.hpp"

#include <cstdio>
#include <string>

using namespace symmath;

static Expression X() { return symbol("x"); }

namespace {

struct Case {
  const char* id;
  std::vector<Expression> equations;   // já cond_equal(...,0)-ados ou sistema
  std::vector<Expression> unknowns;
  SolveDomain domain = SolveDomain::Real;
  Assumptions assumptions;
};

std::string json_escape(const std::string& s) {
  std::string out;
  for (char ch : s) {
    if (ch == '"' || ch == '\\') out += '\\';
    out += ch;
  }
  return out;
}

void run_case(const Case& c) {
  SolutionSet s;
  std::string err;
  bool threw = false;
  try {
    s = solve(c.equations, c.unknowns, c.assumptions,
              [&] { SolveOptions o; o.domain = c.domain; return o; }());
  } catch (const std::exception& e) {
    threw = true;
    err = e.what();
  }
  std::printf("{\"id\":\"%s\",\"domain\":\"%s\"", c.id, solve_domain_name(c.domain));
  if (threw) {
    std::printf(",\"threw\":\"%s\"}\n", json_escape(err).c_str());
    return;
  }
  std::printf(",\"status\":\"%s\",\"failure\":\"%s\",\"proven_empty\":%s,"
              "\"ncond\":%zu,\"nsol\":%zu",
              solve_status_name(s.status), failure_kind_name(s.failure),
              s.proven_empty() ? "true" : "false",
              s.conditions.items().size(), s.solutions.size());
  std::printf(",\"conds\":[");
  for (std::size_t i = 0; i < s.conditions.items().size(); ++i) {
    std::printf("%s\"%s\"", i ? "," : "", json_escape(format(s.conditions.items()[i])).c_str());
  }
  std::printf("],\"roots\":[");
  for (std::size_t i = 0; i < s.solutions.size(); ++i) {
    for (const auto& rep : s.solutions[i]) {
      std::printf("%s\"%s\"", i ? "," : "",
                  json_escape((format(rep.from) + "=" + format(rep.to)).c_str()).c_str());
    }
  }
  std::printf("]}\n");
}

Expression eq(Expression lhs) { return cond_equal(lhs, number(0)); }
Expression sin_eq(Expression c) { return eq(sin(X()) - c); }
Expression cos_eq(Expression c) { return eq(cos(X()) - c); }
Expression tan_eq(Expression c) { return eq(tan(X()) - c); }

}  // namespace

int main(int argc, char** argv) {
  const bool heritage_only = argc > 1 && std::string(argv[1]) == "--heritage";
  if (!heritage_only) {
    // ==================== FAMÍLIA SIN MONO-TERMO (sub-lote B) ====================
    run_case({"SN-01-sin-half", {sin_eq(rational(1, 2))}, {X()}});
    run_case({"SN-02-sin-neg35", {sin_eq(rational(-3, 5))}, {X()}});
    run_case({"SN-03-sin-one-degen", {sin_eq(number(1))}, {X()}});
    run_case({"SN-04-sin-neg-one-degen", {sin_eq(number(-1))}, {X()}});
    run_case({"SN-05-sin-two-oOR", {sin_eq(number(2))}, {X()}});
    run_case({"SN-06-sin-73-oOR", {sin_eq(rational(7, 3))}, {X()}});
    run_case({"SN-07-sin-symbolic-c", {sin_eq(symbol("z"))}, {X()}});
    run_case({"SN-08-sin-irrational-c", {sin_eq(sqrt(rational(1, 2)))}, {X()}});
    run_case({"SN-09-sin-identity-self", {eq(sin(X()) - sin(X()))}, {X()}});
    run_case({"SN-10-sin-eq-cos", {eq(sin(X()) - cos(X()))}, {X()}});
    run_case({"SN-11-sin-plus-x-mixed", {eq(sin(X()) + X())}, {X()}});
    run_case({"SN-12-sin-zero", {sin_eq(number(0))}, {X()}});
    run_case({"SN-13-sin-pi-rhs", {sin_eq(pi())}, {X()}});
    // ==================== FAMÍLIA COS MONO-TERMO (sub-lote C) ====================
    run_case({"CN-01-cos-half", {cos_eq(rational(1, 2))}, {X()}});
    run_case({"CN-02-cos-neg45", {cos_eq(rational(-4, 5))}, {X()}});
    run_case({"CN-03-cos-one-degen", {cos_eq(number(1))}, {X()}});
    run_case({"CN-04-cos-neg-one-degen", {cos_eq(number(-1))}, {X()}});
    run_case({"CN-05-cos-two-oOR", {cos_eq(number(2))}, {X()}});
    run_case({"CN-06-cos-neg32-oOR", {cos_eq(rational(-3, 2))}, {X()}});
    run_case({"CN-07-cos-symbolic-w", {cos_eq(symbol("w"))}, {X()}});
    run_case({"CN-08-cos-pi-rhs", {cos_eq(pi())}, {X()}});
    run_case({"CN-09-cos-zero", {cos_eq(number(0))}, {X()}});
    run_case({"CN-10-cos-affine-hidden-a1", {eq(cos(X() * rational(1, 1)) - rational(1, 2))}, {X()}});
    // ==================== FAMÍLIA TAN MONO-TERMO (período π pinado) ====================
    run_case({"TN-01-tan-one", {tan_eq(number(1))}, {X()}});
    run_case({"TN-02-tan-neg3", {tan_eq(number(-3))}, {X()}});
    run_case({"TN-03-tan-zero", {tan_eq(number(0))}, {X()}});
    run_case({"TN-04-tan-big", {tan_eq(number(1000))}, {X()}});
    run_case({"TN-05-tan-irrational", {tan_eq(sqrt(rational(1, 2)))}, {X()}});
    run_case({"TN-06-tan-identity-self", {eq(tan(X()) - tan(X()))}, {X()}});
    run_case({"TN-07-tan-symbolic-z", {tan_eq(symbol("z"))}, {X()}});
    run_case({"TN-08-tan-neg-third", {tan_eq(rational(-1, 3))}, {X()}});
    // ==================== ARGUMENTO AFIM a,b concretos (sub-lote C) ====================
    run_case({"AF-01-sin-2x-half", {eq(sin(X() * number(2)) - rational(1, 2))}, {X()}});
    run_case({"AF-02-cos-3x-pio6-half",
              {eq(cos(X() * number(3) + pi() / number(6)) - rational(1, 2))}, {X()}});
    run_case({"AF-03-sin-halfx-pio3-one",
              {eq(sin(X() / number(2) - pi() / number(3)) - number(1))}, {X()}});
    run_case({"AF-04-sin-2x-two-oOR", {eq(sin(X() * number(2)) - number(2))}, {X()}});
    run_case({"AF-05-cos-2x-pio4-symbolic",
              {eq(cos(X() * number(2) - pi() / number(4)) - symbol("z"))}, {X()}});
    run_case({"AF-06-sin-x-pio3-half", {eq(sin(X() + pi() / number(3)) - rational(1, 2))}, {X()}});
    // b fora de Q∪π (símbolo) ⇒ recusa esperada (DEC-09=A)
    run_case({"SB-01-sin-2x-w-half", {eq(sin(X() * number(2) + symbol("w")) - rational(1, 2))}, {X()}});
    // ==================== SUB-LOTE D: ZEROS simólico-lineares ====================
    run_case({"DZ-01-sin-ax-zero", {eq(sin(symbol("a") * X()))}, {X()}});
    run_case({"DZ-02-sin-axb-zero", {eq(sin(symbol("a") * X() + symbol("b")))}, {X()}});
    run_case({"DZ-03-cos-ax-zero", {eq(cos(symbol("a") * X()))}, {X()}});
    run_case({"DZ-04-sin-axsq-nonlinear", {eq(sin(symbol("a") * pow(X(), 2)))}, {X()}});
    run_case({"DZ-05-sin-ax+x-twice", {eq(sin(symbol("a") * X() + X()))}, {X()}});
    run_case({"DZ-06-tan-ax-zero", {eq(tan(symbol("a") * X()))}, {X()}});
    // binder capture: parâmetro 'k' livre quando a incógnita é x, slope usa k
    run_case({"KN-01-sin-kx-zero", {eq(sin(symbol("k") * X()))}, {X()}});
    // ==================== PEGADINHA CRÍTICA: incógnita nomeada 'k' (shift fixo symbol k) ====
    run_case({"KN-02-sin-k-zero-UNKNOWN-k", {eq(sin(symbol("k")))}, {symbol("k")}});
    run_case({"KN-03-tan-k-zero-UNKNOWN-k", {eq(tan(symbol("k")))}, {symbol("k")}});
    run_case({"KN-04-sin-2k-half-UNKNOWN-k", {eq(sin(symbol("k") * number(2)) - rational(1, 2))}, {symbol("k")}});
    run_case({"KN-05-sin-n-zero-UNKNOWN-n", {eq(sin(symbol("n")))}, {symbol("n")}});
    // ==================== SISTEMAS / DUAS RECUSAS / MIXTO ====================
    run_case({"SY-01-two-trig-refused",
              {sin_eq(rational(1, 2)), cos_eq(rational(1, 2))}, {X()}});
    run_case({"SY-02-poly-plus-trig-mixed", {eq(pow(X(), 2) - number(4)), sin_eq(rational(1, 2))}, {X()}});
    run_case({"SY-03-sin-half-complex-domain", {sin_eq(rational(1, 2))}, {X()}, SolveDomain::Complex});
    run_case({"SY-04-sin-2x-zero-complex-domain", {eq(sin(X() * number(2)))}, {X()}, SolveDomain::Complex});
    // ==================== PEGADINHAS expoente nulo / denominador zero ====================
    run_case({"TR-01-pow-x0-minus-one", {eq(pow(X(), 0) - number(1))}, {X()}});
    run_case({"TR-02-rational-div-cancel", {eq((pow(X(), 2) - number(1)) / (X() - number(1)))}, {X()}});
    run_case({"TR-03-sin-inverse-x", {eq(sin(number(1) / X()) - rational(1, 2))}, {X()}});
    run_case({"TR-04-cos-squared-one", {eq(pow(cos(X()), 2) - number(1))}, {X()}});
    run_case({"TR-05-pow-sin-zero-exp", {eq(pow(sin(X()), 0) - number(2))}, {X()}});
    run_case({"TR-06-pow-sin-symbolic-exp", {eq(pow(sin(X()), symbol("z")) - number(1))}, {X()}});
  }
  // ==================== HERANÇA SOLV-001/002 ====================
  run_case({"H1-solv001-x2z4", {eq(pow(X(), 2) + symbol("z") - number(4))}, {X()}, SolveDomain::Complex});
  run_case({"H2-solv002-abc-symbolic",
            {eq(symbol("a") * pow(X(), 2) + symbol("b") * X() + symbol("c"))}, {X()},
            SolveDomain::Complex});
  run_case({"H3-solv002-zx2c-leading-sym", {eq(symbol("z") * pow(X(), 2) + symbol("c"))}, {X()},
            SolveDomain::Complex});
  run_case({"H4-solv002-abc-real-domain",
            {eq(symbol("a") * pow(X(), 2) + symbol("b") * X() + symbol("c"))}, {X()},
            SolveDomain::Real});
  return 0;
}