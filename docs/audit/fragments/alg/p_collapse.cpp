// p_collapse.cpp — SEMENTE (vi-b): collapse_hit/match_squared_pair @467de06 — estado pos-fix
// EQU-001/EQU-HYP; a tabela de sinais mascara a ausencia de uma tecnica geral? Vizinhos:
// coef != ±1, angulos diferentes, 3 termos, hiperbolicos, sen+sen, consumo do caminho exp.
#include "probe_common.hpp"

using namespace probe;

static void eq(const char* id, const char* desc, const Expression& l, const Expression& r,
               const char* expect) {
  emit(Row{id, "COLLAPSE", desc, f(l), f(r),
           std::string(",\"engine\":") + (equivalent(l, r) ? "true" : "false") +
               ",\"expect\":\"" + expect + "\""});
}

int main() {
  const Expression x = X(), y = Y(), t = symbol("t");
  const Expression s2 = sq(sin(x)), c2 = sq(cos(x));

  // Estado atual dos pins EQU-001 / EQU-HYP (correcao entre 6bf671a e 467de06)
  eq("CO-01", "EQU-001: sen^2-cos^2 vs 1 — agora false honesto?", s2 - c2, number(1), "false");
  eq("CO-02", "EQU-001 ordem inversa: cos^2-sen^2 vs 1", c2 - s2, number(1), "false");
  eq("CO-03", "sen^2-cos^2 vs -cos(2x)? (forma canonica correta)", s2 - c2, -cos(number(2) * x),
     "ausencia-ok ou true");
  eq("CO-04", "cos^2-sen^2 vs cos(2x)?", c2 - s2, cos(number(2) * x), "ausencia-ok ou true");
  eq("CO-05", "pin pitagorica: sen^2+cos^2 vs 1", s2 + c2, number(1), "true");

  // Vizinhos da tabela
  eq("CO-06", "3sen^2+4cos^2 vs 3+c^2? coef nao-unitario DEVE permanecer ausente na TABELA",
     number(3) * s2 + number(4) * c2, number(3) + c2, "true-por-rewrite ou ausencia");
  eq("CO-07", "sen^2 x + cos^2 y — angulos diferentes", s2 + sq(cos(y)), number(1), "false");
  eq("CO-08", "sen^2(2x)+cos^2(2x) — angulo composto", sq(sin(number(2) * x)) + sq(cos(number(2) * x)),
     number(1), "true");
  eq("CO-09", "(1/2)sen^2+(1/2)cos^2 vs 1/2 — escala racional fora da tabela",
     rational(1, 2) * (s2 + c2), rational(1, 2), "ausencia(table unit-only) ou true");
  eq("CO-10", "-sen^2-cos^2 vs -1", -(s2 + c2), number(-1), "true");
  eq("CO-11", "-sen^2+cos^2 vs cos(2x)", c2 - s2, cos(number(2) * x), "ausencia-ok ou true");

  // Hiperbolicos
  eq("CO-12", "cosh^2-sinh^2 vs 1", sq(cosh(t)) - sq(sinh(t)), number(1), "true");
  eq("CO-13", "-cosh^2+sinh^2 vs -1 (ramo correto pós-fix)", number(0) - sq(cosh(t)) + sq(sinh(t)),
     number(-1), "true");
  eq("CO-14", "EQU-HYP bug: -cosh^2+sinh^2 vs cosh(2t) DEVE ser false",
     number(0) - sq(cosh(t)) + sq(sinh(t)), cosh(number(2) * t), "false");
  eq("CO-15", "cosh^2+sinh^2 vs cosh(2t)", sq(cosh(t)) + sq(sinh(t)), cosh(number(2) * t),
     "ausencia(table unit-only doubled?) ou true");
  eq("CO-16", "tanh^2 vs 1-cosh^-2 (DEC-06=B)", sq(tanh(t)), number(1) - pow(cosh(t), number(-2)),
     "true");

  // Tres termos e não-quadrados
  eq("CO-17", "sen^2+cos^2+tan^2 vs 1+tan^2", s2 + c2 + sq(tan(x)), number(1) + sq(tan(x)),
     "true-colapso-parcial ou ausencia");
  emit(Row{"CO-18", "SIMPLIFY", "sen x + sen x — nao eh par quadrado: cai onde?", f(sin(x) + sin(x)),
           f(full_simplify(sin(x) + sin(x)))});
  emit(Row{"CO-19", "SIMPLIFY", "full_simplify(3sen^2+4cos^2) — piragorica rewrite generica?",
           f(number(3) * s2 + number(4) * c2), f(full_simplify(number(3) * s2 + number(4) * c2))});
  emit(Row{"CO-20", "SIMPLIFY", "full_simplify(sen^2+cos^2+tan^2)", f(s2 + c2 + sq(tan(x))),
           f(full_simplify(s2 + c2 + sq(tan(x))))});
  emit(Row{"CO-21", "SIMPLIFY", "full_simplify(cosh^2+sinh^2)", f(sq(cosh(t)) + sq(sinh(t))),
           f(full_simplify(sq(cosh(t)) + sq(sinh(t))))});

  // Tecnica geral disponivel? trig_to_exp como caminho paralelo ao colapso
  emit(Row{"CO-22", "EXP-PATH", "trig_to_exp(cosh^2 t - sinh^2 t) — definicoes exponenciais",
           f(sq(cosh(t)) - sq(sinh(t))), f(trig_to_exp(sq(cosh(t)) - sq(sinh(t))))});
  emit(Row{"CO-23", "EXP-PATH", "equivalent apos trig_to_exp ambos lados?", "",
           (equivalent(trig_to_exp(sq(cosh(t)) - sq(sinh(t))),
                       trig_to_exp(number(1)))) ? "true-exp-path" : "false-exp-path"});
  return 0;
}