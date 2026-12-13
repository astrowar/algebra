// limit_probe.cpp — área LIMITS da auditoria soundness (§5.2 famílias completas).
// Report-only. Saída: uma linha JSON por caso (esquema de tools/audit/calc_probe.cpp).
#include "symmath/symmath.hpp"

#include <cstdio>
#include <string>

using namespace symmath;

namespace {

std::string fn_name(FnKind k) {
  switch (k) {
    case FnKind::Sin: return "sin"; case FnKind::Cos: return "cos"; case FnKind::Tan: return "tan";
    case FnKind::ArcSin: return "arcsin"; case FnKind::ArcCos: return "arccos";
    case FnKind::ArcTan: return "arctan"; case FnKind::Erf: return "erf";
    case FnKind::Floor: return "floor"; case FnKind::Sign: return "sign";
    case FnKind::Sinh: return "sinh"; case FnKind::Cosh: return "cosh";
    case FnKind::Tanh: return "tanh"; case FnKind::Exp: return "exp";
    case FnKind::Log: return "log"; case FnKind::Gamma: return "gamma";
    case FnKind::Abs: return "abs"; default: return "?";
  }
}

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
    case NodeType::Fn: return qa(is_custom_function(e)
                                    ? "cfn:" + std::string(custom_function_name(e).text())
                                    : fn_name(e.fn_kind()));
    case NodeType::Extended:
      return "[\"ext\",\"" + std::string(extended_kind_name(extended_kind_of(e))) + "\"]";
    default: return "[\"other\"]";
  }
}

Expression X() { return symbol("x"); }
Expression sq(const Expression& e) { return pow(e, static_cast<long long>(2)); }
Expression inv(const Expression& e) { return pow(e, number(-1)); }

void emit_case(const std::string& json) { std::printf("%s\n", json.c_str()); }

}  // namespace

int main() {
  auto lim = [&](const char* id, const char* family, const Expression& f,
                 const Expression& target, DirectionKind dir) {
    const LimitResult r = limit(f, limit_point(X(), target, Direction{dir}));
    std::string j = "{\"id\":\""; j += id; j += "\",\"family\":\""; j += family;
    j += "\",\"op\":\"limit\",\"f\":" + ser(f) + ",\"point\":" + ser(target);
    j += ",\"direction\":\"" + std::string(direction_kind_name(dir));
    j += "\",\"engine\":{\"status\":\"" + std::string(limit_status_name(r.status));
    j += "\",\"failure\":\"" + std::string(failure_kind_name(r.failure));
    j += "\",\"value\":" + (r.value.is_null() ? std::string("null") : ser(r.value));
    j += ",\"ncond\":" + std::to_string(r.conditions.items().size()) + "}}";
    emit_case(j);
  };

  // LM1 — laterais: ímpar/par/pulo sob arctan(1/x) e oscilatório
  lim("LIM-LM1-arctan1x-two-DNE", "LM1-laterais", arctan(inv(X())), number(0), DirectionKind::TwoSided);
  lim("LIM-LM1-arctan1x-above", "LM1-laterais", arctan(inv(X())), number(0), DirectionKind::FromAbove);
  lim("LIM-LM1-arctan1x-below", "LM1-laterais", arctan(inv(X())), number(0), DirectionKind::FromBelow);
  lim("LIM-LM1-sin1x-two", "LM1-laterais", sin(inv(X())), number(0), DirectionKind::TwoSided);
  lim("LIM-LM1-x-sin1x-two=0", "LM1-laterais", X() * sin(inv(X())), number(0), DirectionKind::TwoSided);
  lim("LIM-LM1-cos1x-inv-x-two", "LM1-laterais", cos(inv(X())) * inv(X()), X(),
      DirectionKind::TwoSided);

  // LM2 — funções chatas exp(−1/x²)/x^n em 0 (todas → 0 nos dois lados)
  lim("LIM-LM2-e-1/x2-over-x", "LM2-flat", exp(number(-1) * inv(sq(X()))) * inv(X()), X(),
      DirectionKind::TwoSided);
  lim("LIM-LM2-e-1/x2-over-x2", "LM2-flat", exp(number(-1) * inv(sq(X()))) * inv(sq(X())), X(),
      DirectionKind::TwoSided);
  lim("LIM-LM2-e-1/x2-frombelow", "LM2-flat", exp(number(-1) * inv(sq(X()))) * inv(X()), X(),
      DirectionKind::FromBelow);

  // LM3 — indeterminadas clássicas (esperado ausência honesta ou valor CERTO)
  lim("LIM-LM3-(exp(x)-1)/x=1", "LM3-indeterminate",
      (exp(X()) - number(1)) / X(), number(0), DirectionKind::TwoSided);
  lim("LIM-LM3-x-logx-above=0", "LM3-indeterminate", X() * log(X()), X(),
      DirectionKind::FromAbove);
  lim("LIM-LM3-x^x-0-plus", "LM3-indeterminate", pow(X(), X()), number(0), DirectionKind::FromAbove);
  lim("LIM-LM3-(1+1/x)^x-inf", "LM3-indeterminate",
      pow(number(1) + inv(X()), X()), positive_infinity(), DirectionKind::TwoSided);

  // LM4 — infinitos: razão de graus, flip de sinal em x→−inf, sqrt(x²+x)
  lim("LIM-LM4-(3x+1)/(x-2)-at+inf", "LM4-infinite",
      (number(3) * X() + number(1)) / (X() - number(2)), positive_infinity(), DirectionKind::TwoSided);
  lim("LIM-LM4-(x2+1)/x-above(inf)", "LM4-infinite",
      (sq(X()) + number(1)) / X(), positive_infinity(), DirectionKind::TwoSided);
  lim("LIM-LM4-(x2+1)/x-below(-inf)", "LM4-infinite",
      (sq(X()) + number(1)) / X(), negative_infinity(), DirectionKind::TwoSided);
  lim("LIM-LM4-sqrt(x2+x)-below(-inf)", "LM4-infinite",
      sqrt(sq(X()) + X()), negative_infinity(), DirectionKind::TwoSided);
  lim("LIM-LM4-x2/X-above(+inf)", "LM4-infinite", sq(X()) / X(), positive_infinity(),
      DirectionKind::TwoSided);

  // LM5 — continuidade em ponto finito + removíveis não triviais
  lim("LIM-LM5-poly-at2=5", "LM5-finite-point", sq(X()) + number(1), number(2),
      DirectionKind::TwoSided);
  lim("LIM-LM5-1/(x-3)-above", "LM5-finite-point", inv(X() - number(3)), number(3),
      DirectionKind::FromAbove);
  lim("LIM-LM5-1/(x-3)-below", "LM5-finite-point", inv(X() - number(3)), number(3),
      DirectionKind::FromBelow);
  lim("LIM-LM5-(x2-9)/(x-3)-at3=6", "LM5-finite-point",
      (sq(X()) - number(9)) / (X() - number(3)), number(3), DirectionKind::TwoSided);
  lim("LIM-LM5-sinx/x-at0", "LM5-finite-point", sin(X()) / X(), number(0), DirectionKind::TwoSided);

  // LM6 — expoentes paramétricos com/sem hipóteses (a^x, x^a em ±inf)
  {
    Expression a = symbol("a");
    const LimitPoint pt_inf{X(), positive_infinity(), Direction{DirectionKind::TwoSided}};
    const LimitResult r1 = limit(pow(a, X()), pt_inf);
    std::printf("{\"id\":\"LIM-LM6-a^x-inf-nohyp\",\"family\":\"LM6-parametric-exponent\","
                "\"op\":\"limit\",\"f\":[\"pow\",[\"sym\",\"a\"],[\"sym\",\"x\"]],"
                "\"point\":[\"ext\",\"PosInfinity\"],\"direction\":\"two-sided\",\"engine\":{\"status\":\"%s\","
                "\"failure\":\"%s\",\"value\":%s,\"ncond\":%d}}\n",
                limit_status_name(r1.status), failure_kind_name(r1.failure),
                r1.value.is_null() ? "null" : ser(r1.value).c_str(),
                static_cast<int>(r1.conditions.items().size()));
    const LimitResult r2 = limit(pow(X(), a), pt_inf);
    std::printf("{\"id\":\"LIM-LM6-x^a-inf-nohyp\",\"family\":\"LM6-parametric-exponent\","
                "\"op\":\"limit\",\"f\":[\"pow\",[\"sym\",\"x\"],[\"sym\",\"a\"]],"
                "\"point\":[\"ext\",\"PosInfinity\"],\"direction\":\"two-sided\",\"engine\":{\"status\":\"%s\","
                "\"failure\":\"%s\",\"value\":%s,\"ncond\":%d}}\n",
                limit_status_name(r2.status), failure_kind_name(r2.failure),
                r2.value.is_null() ? "null" : ser(r2.value).c_str(),
                static_cast<int>(r2.conditions.items().size()));
  }

  return 0;
}