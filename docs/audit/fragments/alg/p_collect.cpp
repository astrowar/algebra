// p_collect.cpp — SEMENTE (iii)-collect: o agrupamento de collect é GENÉRICO ou FORMA-CASADA?
// Malha de vizinhança B1: coeficientes simbólicos, potências negativas/fracionárias,
// variáveis múltiplas, termos transcendentes/O(...), parâmetros. Saidas: collect + collect_report.
#include "probe_common.hpp"

using namespace probe;

static void row(const char* id, const char* desc, const Expression& in, const Expression& out,
                const FrontierReport& rep) {
  emit(Row{id, "COLLECT", desc, f(in), f(out),
           ",\"report_failed\":" + std::string(rep.failed() ? "true" : "false") +
               ",\"reason\":" + (rep.reason ? "\"" + esc(rep.reason) + "\"" : "null")});
}

int main() {
  const Expression x = X(), y = Y(), a = symbol("a"), b = symbol("b");

  // CL-01 baseline univariado
  {
    Expression in = number(3) * sq(x) + number(2) * x + number(5);
    auto rep = collect_report(in, x);
    row("CL-01", "baseline 3x^2+2x+5", in, collect(in, x), rep);
  }
  // CL-02 coeficiente simbolico outro e termo residual (2xy+5x -> x(2y+5))
  {
    Expression in = number(2) * x * y + number(5) * x + number(3) * y;
    auto rep = collect_report(in, x);
    row("CL-02", "coef simb y: 2xy+5x+3y em x", in, collect(in, x), rep);
  }
  // CL-03 parametros a,b puros
  {
    Expression in = a * sq(x) + b * x + a + b;
    auto rep = collect_report(in, x);
    row("CL-03", "parametros a,b: ax^2+bx+(a+b) em x", in, collect(in, x), rep);
  }
  // CL-04 potencia negativa
  {
    Expression in = pow(x, -1) + x;
    auto rep = collect_report(in, x);
    row("CL-04", "x^-1 + x", in, collect(in, x), rep);
  }
  // CL-05 raiz (expoente fracionario)
  {
    Expression in = sqrt(x) + x;
    auto rep = collect_report(in, x);
    row("CL-05", "sqrt(x)+x", in, collect(in, x), rep);
  }
  // CL-06 dois fracionarios distintos
  {
    Expression in = pow(x, rational(1, 2)) + pow(x, rational(1, 3));
    auto rep = collect_report(in, x);
    row("CL-06", "x^(1/2)+x^(1/3)", in, collect(in, x), rep);
  }
  // CL-07 atomo transcendental como coeficiente
  {
    Expression in = sin(x) * x + sin(x);
    auto rep = collect_report(in, x);
    row("CL-07", "sin(x)*x + sin(x) em x", in, collect(in, x), rep);
  }
  // CL-08 transc + polinomio misturados
  {
    Expression in = sq(sin(x)) + x * sin(x) + x;
    auto rep = collect_report(in, x);
    row("CL-08", "sen^2 x + x sen x + x", in, collect(in, x), rep);
  }
  // CL-09 exp como coeficiente
  {
    Expression in = exp(x) * x + exp(x);
    auto rep = collect_report(in, x);
    row("CL-09", "exp(x)*x+exp(x) em x", in, collect(in, x), rep);
  }
  // CL-10 diferenca de quadrados paramétrica
  {
    Expression in = sq(x) - sq(a);
    auto rep = collect_report(in, x);
    row("CL-10", "x^2-a^2 em x", in, collect(in, x), rep);
  }
  // CL-11 multiplas variables (API vetor)
  {
    Expression in = sq(x) * y + x * sq(y) + y;
    std::vector<Expression> vars{x, y};
    auto rep = collect_report(in, vars);
    row("CL-11", "x^2 y + x y^2 + y em {x,y}", in, collect(in, vars), rep);
  }
  // CL-12 variavel nao atomica -> recusa nomeada
  {
    Expression in = sq(x) + x;
    auto rep = collect_report(in, x + number(1));
    row("CL-12", "variavel composta (x+1)", in, collect(in, x + number(1)), rep);
  }
  // CL-13 termo O(...) na arvore
  {
    Expression in = big_o(x, 3) * x + big_o(x, 3);
    auto rep = collect_report(in, x);
    row("CL-13", "O(x)^3*x + O(x)^3 em x", in, collect(in, x), rep);
  }
  // CL-14 numerico puro
  {
    Expression in = number(5);
    auto rep = collect_report(in, x);
    row("CL-14", "constante 5 em x", in, collect(in, x), rep);
  }
  // CL-15 coefficient n=0/n=1 com coeficiente simbólico
  {
    Expression in = number(2) * x * y + number(5) * x + number(3) * y;
    emit(Row{"CL-15a", "COEFF", "coefficient(2xy+5x+3y, x, 1)", f(in),
             f(coefficient(in, x, 1))});
    emit(Row{"CL-15b", "COEFF", "coefficient(2xy+5x+3y, x, 0)", f(in),
             f(coefficient(in, x, 0))});
    {
      Expression in = sq(x) * y + x * sq(y) + y;
      std::string s = "[";
      const auto l = coefficient_list(in, x);
      for (std::size_t i = 0; i < l.size(); ++i) s += (i ? "," : "") + f(l[i]);
      emit(Row{"CL-15c", "COEFF", "coefficient_list(x^2 y + x y^2 + y, x)", f(in), esc(s)});
    }
  }
  // CL-16 degree com fn elementar
  {
    Expression in = sin(x) + x;
    auto d = degree(in, x);
    emit(Row{"CL-16", "DEGREE", "degree(sen x + x, x) is_poly?", f(in), d.is_polynomial ? "true" : "false",
             ",\"degree\":" + std::to_string(d.degree)});
  }
  // CL-17 produto de parametros como coeficiente
  {
    Expression in = a * b * sq(x) + a * b * x;
    auto rep = collect_report(in, x);
    row("CL-17", "ab x^2 + ab x em x", in, collect(in, x), rep);
  }
  // CL-18 fusao de potencias semelhantes antes de render (2x^2+3x^2 -> 5x^2)
  {
    Expression in = number(2) * sq(x) + number(3) * sq(x);
    auto rep = collect_report(in, x);
    row("CL-18", "2x^2+3x^2 (fusao)", in, collect(in, x), rep);
  }
  return 0;
}