// p_apart.cpp — SEMENTE (iii)-apart: fatoração sobre Q genérica ou polos simples casados?
// Vizinhos: polo simbólico, multiplicidade>1, denominador quadrático irredutível, grau>=3,
// representações div vs pow(den,-1), denominador expandido (fora da forma estrutural).
// Usa apart_report para capturar o motivo nomeado da recusa (canal DES-12).
#include "probe_common.hpp"

using namespace probe;

static void row_auto(const char* id, const char* desc, const Expression& in) {
  auto rep = apart_report(in);
  emit(Row{id, "APART", desc, f(in), f(rep.expression),
           ",\"failed\":" + std::string(rep.failed() ? "true" : "false") +
               ",\"reason\":" + (rep.reason ? "\"" + esc(rep.reason) + "\"" : "null")});
}

int main() {
  const Expression x = X(), y = Y(), a = symbol("a"), b = symbol("b");

  // AP-01 baseline: fatores lineares distintos estruturais
  row_auto("AP-01", "(3x+2)/((x-1)(x-2)) polos distintos",
           (number(3) * x + number(2)) / ((x - number(1)) * (x - number(2))));
  // AP-02 polo repetido (expoente>1): ausencia declarada no codigo
  row_auto("AP-02", "1/(x-1)^2 polo multiplo",
           number(1) / sq(x - number(1)));
  // AP-03 denominador quadratico irredutivel sobre Q
  row_auto("AP-03", "(x+1)/(x^2+1) irreductivel",
           (x + number(1)) / (sq(x) + number(1)));
  // AP-04 polo simbolico explicito em x
  row_auto("AP-04a", "1/(x-a) sem variavel forcada", number(1) / (x - a));
  emit(Row{"AP-04b", "APART", "1/(x-a) FORCANDO x", f(number(1) / (x - a)),
           f(apart(number(1) / (x - a), x))});
  // AP-05 grau 3/3 (parte propria via divisao polinomial)
  row_auto("AP-05", "(x^3+2x+1)/((x-1)(x-2)(x+3))",
           (pow(x, 3) + number(2) * x + number(1)) /
               ((x - number(1)) * (x - number(2)) * (x + number(3))));
  // AP-06 tres fatores com um repetido estrutural
  row_auto("AP-06", "x/((x-1)(x-1)(x-2)) repetido estrutural",
           x / ((x - number(1)) * (x - number(1)) * (x - number(2))));
  // AP-07 denominador EXPANDIDO -> cai no fallback ef::factorize (Q)
  row_auto("AP-07", "x/(x^2-1) expandido (fallback Q)", x / (sq(x) - number(1)));
  // AP-08 Quadratica expandida com raizes racionais
  row_auto("AP-08", "(2x+5)/(x^2+3x+2)=(x+1)(x+2) expandido",
           (number(2) * x + number(5)) / (sq(x) + number(3) * x + number(2)));
  // AP-09 representacao pow(den,-1) vs div
  {
    Expression div_form = x / (sq(x) - number(1));
    Expression pow_form = x * pow(sq(x) - number(1), number(-1));
    emit(Row{"AP-09a", "APART", "forma div x/(x^2-1)", f(div_form), f(apart(div_form))});
    emit(Row{"AP-09b", "APART", "forma pow x*(x^2-1)^-1", f(pow_form), f(apart(pow_form))});
    emit(Row{"AP-09c", "APART", "equivalent(apart(div),apart(pow)) structural?", "",
             (apart(div_form) == apart(pow_form)) ? "same-output" : "diff-output"});
  }
  // AP-10 numerador bivariado
  row_auto("AP-10", "(x+y)/(x-1) num nao-univariado", (x + y) / (x - number(1)));
  // AP-11 variavel ausente do denominador (forcada)
  {
    Expression in = (x + number(1)) / (y - number(1));
    auto rep = apart_report(in, x);
    emit(Row{"AP-11", "APART", "(x+1)/(y-1) forcando x", f(in), f(rep.expression),
             ",\"failed\":" + std::string(rep.failed() ? "true" : "false") + ",\"reason\":" +
                 (rep.reason ? "\"" + esc(rep.reason) + "\"" : "null")});
  }
  // AP-12 dois simbolos, sem variavel forcada
  row_auto("AP-12", "1/((x-a)(x-b)) dois parametros", number(1) / ((x - a) * (x - b)));
  // AP-13 grau > kMaxPoleCount(8): produto de 9 lineares
  {
    Expression den;
    for (int i = 1; i <= 9; ++i) den = den.is_null() ? (x - number(i)) : den * (x - number(i));
    Expression in = x / den;
    auto rep = apart_report(in);
    emit(Row{"AP-13", "APART", "9 polos lineares (>teto 8)", f(in), f(rep.expression),
             ",\"failed\":" + std::string(rep.failed() ? "true" : "false") + ",\"reason\":" +
                 (rep.reason ? "\"" + esc(rep.reason) + "\"" : "null")});
  }
  // AP-14 quadratica expandida com raiz dupla (x+1)^2
  row_auto("AP-14", "1/(x^2+2x+1)=(x+1)^2 raiz dupla expandida",
           number(1) / (sq(x) + number(2) * x + number(1)));
  // AP-15 conteudo racional no denominador
  row_auto("AP-15", "(3x+1)/(2x^2-2) conteudo 2",
           (number(3) * x + number(1)) / (number(2) * sq(x) - number(2)));
  // AP-16 Soundness spot: reconstrucao — expand(apart(...)) volta ao original?
  {
    Expression in = (number(2) * x + number(5)) / (sq(x) + number(3) * x + number(2));
    Expression out = apart(in);
    emit(Row{"AP-16", "APART-SOUND", "expand(apart((2x+5)/(x^2+3x+2))) == entrada?", "",
             (out.is_null() || expand(out) == in) ? "roundtrip-ok" : "CHECK-MANUALLY"});
  }
  return 0;
}