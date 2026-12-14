// delta3_b3_probes.cpp — Onda 2 / Delta 3: B3 (atalho × caminho geral) nas técnicas
// AUSENTES no topo do §3 do relatório Onda-1:
//   (F1) recuperar Q(x) em `apart` [S1 ALG-001]: atalho publica só a parte proper;
//        aqui rodeamos uma FAMÍLIA de frações impróprias e comparamos contra o
//        caminho geral (sympy.apart completo, exato) no verificador Python.
//   (F2) caso-base Symbol em `symbolic_square_root`/parciais paramétricas [S3 INT-001]:
//        família (Mx+N)/(Ax²+Bx+C) — motor vs caminho geral (sympy integrate/apart).
// Saída: JSONL consumido por delta3_verify.py. Base @467de06 (worktree w2).
#include "symmath/symmath.hpp"

#include <cstdio>
#include <string>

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
Expression inv(const Expression& e) { return pow(e, number(-1)); }
Expression sq(const Expression& e) { return pow(e, number(2)); }

void emit_apart(const char* id, const Expression& f) {
  const FrontierReport rep = apart_report(f);
  const Expression v = apart(f);
  std::printf("{\"id\":\"%s\",\"family\":\"F1-apart-improper\",\"op\":\"apart\","
              "\"input\":%s,\"engine\":{\"value\":%s,\"failed\":%s,\"reason\":\"%s\"}}\n",
              id, ser(f).c_str(), v.is_null() ? "null" : ser(v).c_str(),
              rep.failed() ? "true" : "false", rep.reason ? rep.reason : "");
  std::fflush(stdout);
}

void emit_integrate(const char* id, const Expression& f, const char* family) {
  const IntegrationResult r = integrate(f, X());
  std::printf("{\"id\":\"%s\",\"family\":\"%s\",\"op\":\"integrate\",\"input\":%s,"
              "\"engine\":{\"status\":\"%s\",\"failure\":\"%s\",\"value\":%s,\"ncond\":%d}}\n",
              id, family, ser(f).c_str(), integration_status_name(r.status),
              failure_kind_name(r.failure), r.value.is_null() ? "null" : ser(r.value).c_str(),
              static_cast<int>(r.conditions.items().size()));
  std::fflush(stdout);
}

}  // namespace

int main() {
  // ===== F1: família de frações IMPRÓPRIAS (deg(num) > deg(den)) — Q(x) descartado? =====
  // F1-00 é o golden cristulado (§10.1): fronteer_apart_gap_resolvido_des12f.
  emit_apart("F1-00-(x2+1)/(x2+x)", (sq(X()) + number(1)) / (sq(X()) + X()));
  emit_apart("F1-01-(x2)/(x+1)", sq(X()) / (X() + number(1)));
  emit_apart("F1-02-(x3-1)/(x-1)", (pow(X(), 3) - number(1)) / (X() - number(1)));
  emit_apart("F1-03-(2x2+3x+1)/(x+2)", (number(2) * sq(X()) + number(3) * X() + number(1)) / (X() + number(2)));
  emit_apart("F1-04-(x4+x)/(x2-1)", (pow(X(), 4) + X()) / (sq(X()) - number(1)));
  emit_apart("F1-05-(3x2-x)/x2", (number(3) * sq(X()) - X()) / sq(X()));
  // controles PRÓPRIOS (deg num < deg den): o atalho deve coincidir com o caminho geral
  emit_apart("F1-06-(x+1)/(x2+x)-proper-control", (X() + number(1)) / (sq(X()) + X()));
  emit_apart("F1-07-(2x+3)/(x2-1)-proper-control", (number(2) * X() + number(3)) / (sq(X()) - number(1)));
  // denom quadrado repetido (caso-limite da rota de parciais)
  emit_apart("F1-08-(x2+1)/(x+1)2-improper-repeated",
             (sq(X()) + number(1)) / sq(X() + number(1)));

  // ===== F2: parciais paramétricas — símbolo como coeficiente (caso-base Symbol ausente) =====
  const Expression a = symbol("a"), b = symbol("b"), c = symbol("c");
  // PQ-paramétrico raiz dupla simbólica: disc = b² é QUADRADO de símbolo simples (INT-001)
  emit_integrate("F2-01-(ax+b)/(x2+bx)-disc-b2", (make_mul({a, X()}) + b) / (sq(X()) + make_mul({b, X()})),
                 "F2-parametric-quadratic");
  emit_integrate("F2-02-(ax+b)/(x2-b2)-diff-squares", (make_mul({a, X()}) + b) / (sq(X()) - sq(b)),
                 "F2-parametric-quadratic");
  emit_integrate("F2-03-1/(x2-a2)-PQ02-control-closes", number(1) / (sq(X()) - sq(a)),
                 "F2-parametric-quadratic");
  emit_integrate("F2-04-x/(x2-a2)-control", X() / (sq(X()) - sq(a)), "F2-parametric-quadratic");
  // quadrática genérica simbólica (disc não-quadrado): ausência esperada nos dois builds
  emit_integrate("F2-05-1/(x2+a*x+1)", number(1) / (sq(X()) + make_mul({a, X()}) + number(1)),
                 "F2-parametric-quadratic");
  emit_integrate("F2-06-(2x+1)/(x2+x)-relacao-coef",
                 (number(2) * X() + number(1)) / (sq(X()) + X()), "F2-parametric-quadratic");
  // controle racional concreto MESMA forma (a=b=1): a rota não-paramétrica fecha?
  emit_integrate("F2-07-(x+1)/(x2+x)-concrete", (X() + number(1)) / (sq(X()) + X()),
                 "F2-concrete-control");
  emit_integrate("F2-08-1/(x2-4)-concrete", number(1) / (sq(X()) - number(4)),
                 "F2-concrete-control");

  // ===== F3: limites — CPL-hooks × técnica série/termo-líder (variantes não-paramétricas) =====
  // Gatilhos estruturais das CPL-08/09/10 com termo-líder calculável independentemente.
  {
    auto limj = [&](const char* id, const Expression& f, DirectionKind dir) {
      const LimitPoint pt{X(), number(0), Direction{dir}};
      const LimitResult r = limit(f, pt);
      std::printf("{\"id\":\"%s\",\"family\":\"F3-limit-series\",\"op\":\"limit\",\"input\":%s,"
                  "\"direction\":\"%s\",\"engine\":{\"status\":\"%s\",\"failure\":\"%s\","
                  "\"value\":%s}}\n",
                  id, ser(f).c_str(), direction_kind_name(dir), limit_status_name(r.status),
                  failure_kind_name(r.failure), r.value.is_null() ? "null" : ser(r.value).c_str());
      std::fflush(stdout);
    };
    limj("F3-01-(sin3x)/(2x)", sin(number(3) * X()) / (number(2) * X()), DirectionKind::TwoSided);
    limj("F3-02-(exp(x)-1-exp(-x))/(3x)",
         (exp(X()) - number(1) - exp(-X())) / (number(3) * X()), DirectionKind::TwoSided);
    limj("F3-03-(1/cos(x)-1)/x2", (inv(cos(X())) - number(1)) / sq(X()), DirectionKind::TwoSided);
    limj("F3-04-tan(x)/x", tan(X()) / X(), DirectionKind::TwoSided);
    limj("F3-05-(log(1+2x))/x", log(number(1) + number(2) * X()) / X(), DirectionKind::TwoSided);
    limj("F3-06-(sqrt(1+x)-1)/x", (sqrt(number(1) + X()) - number(1)) / X(),
         DirectionKind::FromAbove);
  }
  return 0;
}