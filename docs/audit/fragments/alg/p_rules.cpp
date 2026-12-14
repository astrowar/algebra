// p_rules.cpp — SEMENTE (v): ENGINE rules.cpp — ORDEM-DE-IF decide resultado?
// Cataloga regras, testa confluencia de pares gemeos permutados (ordem direta vs reversa dos
// rule sets) e casos-limite de soundness das regras individuais contra o contrato da casa
// (D01/D04: equivalent() recusa x/x≡1, 0*(1/x)≡0, 0^0).
#include "probe_common.hpp"
#include "symmath/engine/rules.hpp"

using namespace probe;
using namespace symmath;

static std::string ids_of(const std::vector<RuleId>& v) {
  std::string s;
  for (const RuleId id : v) s += std::to_string(id) + ",";
  return s.empty() ? "\"\"" : "\"" + s.substr(0, s.size() - 1) + "\"";
}

static void tw(const char* id, const char* desc, const Expression& expr) {
  const RuleSet forward = transformation_rules({algebraic_rules(), polynomial_rules(),
                                               rational_rules(), trigonometric_rules(),
                                               complex_rules(), special_function_rules()});
  const RuleSet reversed = transformation_rules({special_function_rules(), complex_rules(),
                                                trigonometric_rules(), rational_rules(),
                                                polynomial_rules(), algebraic_rules()});
  const TransformResult a = transform(expr, forward);
  const TransformResult b = transform(expr, reversed);
  emit(Row{id, "ENGINE-TWIN", desc, f(expr), f(a.expression),
           ",\"stop\":\"" + std::string(stop_reason_name(a.stop_reason)) +
               "\",\"applied\":" + ids_of(a.applied) + ",\"rev_output\":\"" + f(b.expression) +
               "\",\"confluent\":" + ((a.expression == b.expression) ? "true" : "FALSE")});
}

static void single(const char* id, const char* desc, const RuleSet& rs, const Expression& in) {
  const TransformResult r = transform(in, rs);
  emit(Row{id, "ENGINE-RULE", desc, f(in), f(r.expression),
           ",\"stop\":\"" + std::string(stop_reason_name(r.stop_reason)) + "\",\"applied\":" +
               ids_of(r.applied)});
}

int main() {
  const Expression x = X(), y = Y(), a = symbol("a"), b = symbol("b");

  // Catalogo individual (regras com id conhecido)
  single("RW-01", "kAddZero: x+0", algebraic_rules(), x + number(0));
  single("RW-02", "kMulZero: 0*(1/x) [casa D04: equivalente() RecUSA 0*(1/x)=0]", algebraic_rules(),
         number(0) * (number(1) / x));
  single("RW-03", "kReciprocalCancel: x*x^-1 [casa D01: equivalente() recusa x/x=1]",
         rational_rules(), x * pow(x, number(-1)));
  single("RW-04", "kPowZero: 0^0 -> 1 [motor recusa 0^0 em equivalent()]", polynomial_rules(),
         pow(number(0), number(0)));
  single("RW-05", "kPowZero: x^0 -> 1 sem nonzero(x) (espelho DEC-09 pendente)",
         polynomial_rules(), pow(x, number(0)));
  single("RW-06", "kPowOne: x^1", polynomial_rules(), pow(x, number(1)));
  single("RW-07", "kSinZero: sin(0) literal", trigonometric_rules(), sin(number(0)));
  single("RW-08", "sin(pi): tabela de pontos notaveis NESTA camada? (gap esperado)",
         trigonometric_rules(), sin(constant("pi")));
  single("RW-09", "kExpZero/kLogOne/kAbsZero: log(1)", special_function_rules(), log(number(1)));

  // Confluencia: gemeos structuralmente permutados, ordem direta vs reversa
  tw("RW-T1", "(x+0)*y^0", (x + number(0)) * pow(y, number(0)));
  tw("RW-T2", "0 + 0 + y*0 + x*0", number(0) + number(0) + y * number(0) + x * number(0));
  tw("RW-T3", "x*0 + y*0 + 0 + 0 (permutado)", x * number(0) + y * number(0) + number(0) + number(0));
  tw("RW-T4", "a*b*b^-1", a * b * pow(b, number(-1)));
  tw("RW-T5", "b^-1*a*b (permutado)", pow(b, number(-1)) * a * b);
  tw("RW-T6", "sen(0)+cos(0)+tan(0)+0", sin(number(0)) + cos(number(0)) + tan(number(0)) + number(0));
  tw("RW-T7", "tan(0)+sen(0)+cos(0)+0 (permutado)", tan(number(0)) + sin(number(0)) + cos(number(0)) + number(0));
  tw("RW-T8", "(x^1+0)*(y^0)*(x*x^-1+0) mista",
     (pow(x, number(1)) + number(0)) * pow(y, number(0)) * (x * pow(x, number(-1)) + number(0)));
  tw("RW-T9", "x*y^-1*y*x^-1 duplo cancelamento",
     x * pow(y, number(-1)) * y * pow(x, number(-1)));

  // Inconsistencia cruzada: transform publica a identidade que equivalent() recusa
  {
    const Expression lhs = number(0) * (number(1) / x);
    const TransformResult r = transform(lhs, algebraic_rules());
    emit(Row{"RW-X1", "ENGINE-CROSS", "transform(0*(1/x))=0 MAS equivalent(0*(1/x),0)?", f(lhs),
             f(r.expression),
             ",\"equiv_after\":" + std::string(equivalent(r.expression, lhs) ? "true" : "false")});
    const Expression lhs2 = x * pow(x, number(-1));
    const TransformResult r2 = transform(lhs2, rational_rules());
    emit(Row{"RW-X2", "ENGINE-CROSS", "transform(x*x^-1)=1 MAS equivalent(x*x^-1,1)?", f(lhs2),
             f(r2.expression),
             ",\"equiv_after\":" + std::string(equivalent(r2.expression, lhs2) ? "true" : "false")});
    const Expression lhs3 = pow(number(0), number(0));
    const TransformResult r3 = transform(lhs3, polynomial_rules());
    emit(Row{"RW-X3", "ENGINE-CROSS", "transform(0^0)=1 MAS equivalent(0^0,1)?", f(lhs3),
             f(r3.expression),
             ",\"equiv_after\":" + std::string(equivalent(r3.expression, lhs3) ? "true" : "false")});
  }
  return 0;
}