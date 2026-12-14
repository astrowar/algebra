// p_trigreduce.cpp — SEMENTE (iii)-trig_reduce + pins EQU-001/EQU-HYP @467de06.
// Questao: a recombinacao pos-reducao e REGRA GERAL (normalizacao polinomial sobre atomos)
// ou par-canônico casado? Vizinhos: coef != +/-1, angulos distintos, 3 termos, hiperbolicos,
// angulo composto, potencias impares.
#include "probe_common.hpp"

using namespace probe;

static void red(const char* id, const char* desc, const Expression& in) {
  emit(Row{id, "TRIG-REDUCE", desc, f(in), f(trig_reduce(in))});
}

static void eq(const char* id, const char* desc, const Expression& l, const Expression& r,
               const char* expect) {
  emit(Row{id, "EQUIV", desc, f(l), f(r),
           std::string(",\"engine\":") + (equivalent(l, r) ? "true" : "false") +
               ",\"expect\":\"" + expect + "\""});
}

static void simp(const char* id, const char* desc, const Expression& in) {
  emit(Row{id, "SIMPLIFY", desc, f(in), f(full_simplify(in))});
}

int main() {
  const Expression x = X(), y = Y(), t = symbol("t");
  const Expression s2 = sq(sin(x)), c2 = sq(cos(x));

  // Pins de regressao (estado @467de06 apos fix 7f74405)
  eq("TR-PIN-01", "EQU-001 pin: sen^2-cos^2 vs 1 DEVE ser false", s2 - c2, number(1), "false");
  eq("TR-PIN-02", "EQU-001 pin invertido: cos^2-sen^2 vs 1 deve false", c2 - s2, number(1), "false");
  eq("TR-PIN-03", "pitagorica: sen^2+cos^2 vs 1 true", s2 + c2, number(1), "true");
  simp("TR-PIN-04", "full_simplify(sen^2-cos^2): forma canonica esperada -cos(2x)", s2 - c2);

  // Vizinhos de trig_reduce
  red("TR-01", "sen^2 x + cos^2 x", s2 + c2);
  red("TR-02", "2 sen^2 x", number(2) * s2);
  red("TR-03", "sen^2 x - cos^2 x (sinal misto)", s2 - c2);
  red("TR-04", "cos^2 x - sen^2 x (orientacao inversa)", c2 - s2);
  red("TR-05", "(1/2) sen^2 x coef fracionario", rational(1, 2) * s2);
  red("TR-06", "sen^2(2x) angulo composto", sq(sin(pow(x, 2) * constant("pi"))));
  red("TR-07", "sen^2(2x) angulo Mul real", sq(sin(number(2) * x)));
  red("TR-08", "sen^2+cos^2+tan^2 tres termos", s2 + c2 + sq(tan(x)));
  red("TR-09", "sinh^2 t + cosh^2 t hiperbolico", sq(sinh(t)) + sq(cosh(t)));
  red("TR-10", "cosh^2 t - sinh^2 t", sq(cosh(t)) - sq(sinh(t)));
  red("TR-11", "3 sen^2 x + 4 cos^2 x coef != ±1", number(3) * s2 + number(4) * c2);
  red("TR-12", "sen^3 x potencia IMPAR (fora)", pow(sin(x), 3));
  red("TR-13", "sen^4 x expoente 4", pow(sin(x), 4));
  red("TR-14", "sen^2 x + cos^2 y ANGULOS DIFERENTES", s2 + sq(cos(y)));

  // Vizinhos de equivalent/collapse (vi-b)
  eq("TR-EQ-05", "3sen^2+4cos^2 vs 4-sen^2 (via piragorica rewrite)",
     number(3) * s2 + number(4) * c2, number(4) - s2, "true-piragórica");
  eq("TR-EQ-06", "sen^2 x + cos^2 y vs 1 angulos diferentes", s2 + sq(cos(y)), number(1), "false");
  eq("TR-EQ-07", "(1/2)sen^2+(1/2)cos^2 vs 1/2 coef nao-unitario",
     rational(1, 2) * s2 + rational(1, 2) * c2, rational(1, 2), "ausencia-ok(table unit-only)");
  eq("TR-EQ-08", "cosh^2-sinh^2 vs 1", sq(cosh(t)) - sq(sinh(t)), number(1), "true");
  eq("TR-EQ-09", "-cosh^2+sinh^2 vs -1 (EQU-HYP legitimo)", number(0) - sq(cosh(t)) + sq(sinh(t)),
     number(-1), "true");
  eq("TR-EQ-10", "-cosh^2+sinh^2 vs cosh(2t) (EQU-HYP bug) DEVE false",
     number(0) - sq(cosh(t)) + sq(sinh(t)), cosh(number(2) * t), "false");
  eq("TR-EQ-11", "tanh^2 t vs 1-cosh(t)^-2 (extensao DEC-06)",
     sq(tanh(t)), number(1) - pow(cosh(t), number(-2)), "true");
  simp("TR-SIMP-09", "full_simplify(-cosh^2+sinh^2) deve dar -1", number(0) - sq(cosh(t)) + sq(sinh(t)));
  simp("TR-SIMP-17", "sinh x + sinh x (nao eh quadrado: cai onde?)", sinh(x) + sinh(x));
  simp("TR-SIMP-08", "full_simplify(sen^2+cos^2+tan^2)", s2 + c2 + sq(tan(x)));
  simp("TR-SIMP-11", "full_simplify(3sen^2+4cos^2)", number(3) * s2 + number(4) * c2);
  simp("TR-SIMP-19", "trig_to_exp(sen^2 x + cos^2 x) caminho paralelo?", s2 + c2);

  // trig_to_exp / exp_to_trig como tecnica geral disponivel?
  emit(Row{"TR-EXP-01", "TO-EXP", "trig_to_exp(sen(2t)+cos(2t))", f(sin(number(2) * t) + cos(number(2) * t)),
           f(trig_to_exp(sin(number(2) * t) + cos(number(2) * t)))});
  emit(Row{"TR-EXP-02", "TO-EXP", "exp_to_trig((e^(it)-e^(-it))/(2i)) roundtrip", "",
           f(exp_to_trig(trig_to_exp(sin(x))))});
  return 0;
}