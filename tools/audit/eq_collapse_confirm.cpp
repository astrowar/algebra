// eq_collapse_confirm.cpp — confirmação da causa-raiz EQU-001: collapse_hit trata sinais
// trocados como mesmo-sinal (is_unit aceita ±1). Mede o raio: ambas as ordens, renaming,
// hiperbólica espelho e propagação para simplify/full_simplify.
#include "symmath/symmath.hpp"
#include <cstdio>
#include <string>
using namespace symmath;

static Expression sq(const Expression& e) { return pow(e, static_cast<long long>(2)); }

static void q(const char* id, const Expression& l, const Expression& r, const Assumptions& h = {}) {
  std::printf("%s | equiv(%s , %s) = %s\n", id, format(l).c_str(), format(r).c_str(),
              equivalent(l, r, EquivalenceQuery{h, 4096}) ? "TRUE" : "false");
}

int main() {
  Expression x = symbol("x"), y = symbol("y"), t = symbol("t");
  // circular: qualquer ordem mista colapsa para 1 (defeito previsto nos 3 primeiros)
  q("CONF-1", sq(sin(x)) - sq(cos(x)), number(1));                       // esperado: false (é −cos2x)
  q("CONF-2", sq(cos(x)) - sq(sin(x)), number(1));                       // esperado: false (é cos2x)
  q("CONF-3", sq(sin(y)) - sq(cos(y)), number(1));                       // renaming: mesmo defeito
  q("CONF-4", sq(sin(x)) - sq(cos(x)), number(-1));                      // esperado: false
  q("CONF-5", sq(sin(x)) + sq(cos(x)), number(1));                       // legítimo: TRUE ok
  // transitividade explorada pelo defeito: se A≡1 e B≡1 então A≡B via motor?
  q("CONF-6", sq(sin(x)) - sq(cos(x)), -(sq(cos(x)) - sq(sin(x))));      // verdade真 (=2(sin²-cos²)? não: vejas relatório)
  // hiperbólica espelho: −cosh²+sinh² colapsa p/ cosh(2t) em vez de −1
  q("CONF-7", sq(sinh(t)) - sq(cosh(t)), cosh(number(2) * t));           // esperado: false (= −1 real)
  q("CONF-8", sq(sinh(t)) - sq(cosh(t)), number(-1));                    // legítimo TRUE; previsto GAP=false
  q("CONF-9", sq(cosh(t)) - sq(sinh(t)), number(1));                     // legítimo: TRUE ok
  // propagação para simplify (candidata-menor usa o MESMO collapse_terms)
  Expression bad = sq(sin(x)) - sq(cos(x));
  std::printf("SIMPLIFY | full_simplify(sin²x−cos²x) = %s\n", format(full_simplify(bad)).c_str());
  std::printf("SIMPLIFY | simplify(sin²x−cos²x)      = %s\n", format(simplify(bad)).c_str());
  return 0;
}