// diff_probe.cpp — auditoria SHC-DIF (frente DERIVADAS) @467de06. Report-only.
// Uma linha JSON por caso; verificador independente em verify_diff.py (mpmath).
// Serializador PRÓPRIO no esquema de tools/audit/calc_probe.cpp + extensões:
//   ["deriv", f, ordens...] / ["inact", e] / ["approx","<decimal>"] / ["list", ...] / ["other"]
#include "symmath/symmath.hpp"

#include <cstdio>
#include <string>
#include <vector>

using namespace symmath;

namespace {

Expression X() { return symbol("x"); }
Expression Y() { return symbol("y"); }
Identifier id(const char* s) { return Identifier{s}; }
Expression sq_add1(const Expression& e) { return pow(e, 2LL) + 1; }
Expression negated(const Expression& e) { return number(-1) * e; }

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
    case NodeType::List: return qa("list");
    case NodeType::Derivative: {
      // args[0] = funcao; args[1] = List de ordens
      std::string out = "[\"deriv\"," + ser(e.args()[0]);
      if (e.args().size() > 1) {
        for (const Expression& o : e.args()[1].args())
          out += ",[" + o.rational_value().numerator().to_decimal() + "," +
                  o.rational_value().denominator().to_decimal() + "]";
      }
      return out + "]";
    }
    case NodeType::Inactive: return qa("inact");
    case NodeType::Numeric: {
      char buf[40];
      std::snprintf(buf, sizeof buf, "%.17g", e.numeric_payload());
      return "[\"approx\",\"" + std::string(buf) + "\"]";
    }
    default: return "[\"other\"]";
  }
}

std::string esc(const std::string& s) {
  std::string out;
  for (char c : s) {
    if (c == '"' || c == '\\') out += '\\';
    out += c;
  }
  return out;
}

struct Case {
  std::string id, family, expect, hyp;
  Expression f, v;
  std::vector<Expression> syms;    // ordem dos pontos multi-symbolicos (vazio => usa v)
  std::vector<std::vector<std::string>> points;   // pontos já serializados ["rat",n,d]
  std::string engine;              // serialização do resultado (ou "null")
  std::string note;
};

std::vector<Case> cases;
std::string rat(long long n, long long d = 1) {
  return "[\"rat\"," + std::to_string(n) + "," + std::to_string(d) + "]";
}

void emit(const Case& input, const std::string& extra = "") {
  // Normaliza troca acidental engine<->note (aggregate de 9 args): engine só é valor
  // se começa com '[', 'null' ou '{'; caso contrário o texto vai para note.
  Case c = input;
  if (!c.engine.empty() && c.engine[0] != '[' && c.engine[0] != 'n' && c.engine[0] != '{') {
    c.note = c.engine;
    c.engine.clear();
  }
  std::string j = "{\"id\":\"" + c.id + "\",\"family\":\"" + c.family + "\"";
  j += ",\"expect\":\"" + c.expect + "\",\"hyp\":\"" + c.hyp + "\"";
  j += ",\"f\":" + ser(c.f) + ",\"v\":" + ser(c.v.is_null() ? X() : c.v);
  if (!c.syms.empty()) {
    j += ",\"syms\":[";
    for (const Expression& s : c.syms) j += ser(s) + ",";
    j += "]";
  }
  j += ",\"points\":[";
  for (const auto& pt : c.points) {
    j += "[";
    for (const std::string& p : pt) j += p + ",";
    j += "],";
  }
  j += "],\"engine\":" + c.engine;
  if (!c.note.empty()) j += ",\"note\":\"" + esc(c.note) + "\"";
  if (!extra.empty()) j += "," + extra;
  while (j.find(",]") != std::string::npos) j.erase(j.find(",]"), 1);
  j += "}";
  std::printf("%s\n", j.c_str());
}

std::optional<Expression> run_diff(const Expression& f, const Expression& v,
                                   const Assumptions& hyp) {
  return differentiate(f, v, hyp);
}

std::string res_json(const std::optional<Expression>& d) {
  return (d && !d->is_null()) ? ser(*d) : std::string("null");
}

}  // namespace

int main() {
  const Expression x = X(), y = Y();
  const Expression fx = custom_function(id("f"), {x});

  auto add = [&](Case c) { cases.push_back(std::move(c)); };

  // ============ A — funções customizadas/abstratas (assento D[f,(1)]) ============
  add({"DER-A1-f(x)", "A-custom-fn", "operator", "", fx, x, {}, {}, ""});
  add({"DER-A2-f(2x+1)", "A-custom-fn", "operator", "", custom_function(id("f"), {2 * x + 1}), x, {}, {}, ""});
  add({"DER-A3-f(sin x)", "A-custom-fn", "operator", "", custom_function(id("f"), {sin(x)}), x, {}, {}, ""});
  add({"DER-A4-f(x)-re-y", "A-custom-fn", "zero", "", fx, y, {}, {}, ""});
  add({"DER-A5-x*f(x)", "A-custom-fn", "operator", "", x * fx, x, {}, {}, ""});
  add({"DER-A6-f(x)^2", "A-custom-fn", "operator", "", pow(fx, 2LL), x, {}, {}, ""});
  add({"DER-A7-f(f(x))", "A-custom-fn", "operator2", "", custom_function(id("f"), {fx}), x, {}, {}, "",
       "composição abstrata 2 níveis"});
  add({"DER-A8-f(x,y)-arity", "A-custom-fn", "absent", "",
       custom_function(id("f"), {x, y}), x, {}, {}, "DEC-D=D1 aridade!=1 ausente"});
  {
    Case c{"DER-A9-order2-f(x)", "A-custom-fn", "absent", "", fx, x, {}, {}, "",
           "ordem>1 sobre nó Derivative — gap documentado diff_detail.cpp:218"};
    c.engine = res_json(differentiate(fx, x, 2LL));
    emit(c);
  }
  {
    Case c{"DER-A10-substitute-point", "A-custom-fn", "operator-at-point", "", fx, x, {}, {}, "", ""};
    auto d = run_diff(fx, x, {});
    c.engine = res_json(d);
    Expression sub = d ? substitute(*d, x, number(2)) : Expression();
    emit(c, "\"sub\":" + ser(sub));
  }
  add({"DER-A11-abstract-g-zeroargs", "A-custom-fn", "absent", "", abstract_function(id("g")), x, {}, {},
       "abstract_function() sem argumentos: ausência silenciosa (sem canal de motivo no API escalar)"});
  {
    // A12: tabela do usuário h(t_) := sin(t) ANTES de derivar; controle: nativo sin nunca despacha.
    Pattern pat;
    pat.kind = PatternKind::Any;
    pat.parts = {variable(id("t"))};
    RewriteTable table = RewriteTable{}.with_rule(
        id("h"), rule_delayed(1u, pat,
                              [](const MatchResult& m) { return m.bound(id("t")) + number(1); }));
    Expression hx = custom_function(id("h"), {x});
    auto d = differentiate(hx, x, table);
    add({"DER-A12-user-rule-h", "A-custom-fn", "value", "", hx, x, {},
         {{rat(1)}}, res_json(std::move(d)), "h(t_):=t+1 => d/dx=1; golden 1/1"});
    auto d2 = differentiate(sin(x), x,
                            RewriteTable{}.with_rule(
                                id("sin"), rule_delayed(1u, any(), [](const MatchResult&) { return number(7); })));
    add({"DER-A12b-native-sin-immune", "A-custom-fn", "value", "", sin(x), x, {},
         {{rat(1)}}, res_json(std::move(d2)),
         "controle: definição sob subject 'sin' NÃO toca função nativa"});
  }

  // ============ B — potências de expoente variável ============
  add({"DER-B1-x^x", "B-variable-power", "value", "", pow(x, x), x, {}, {{rat(3, 2)}, {rat(27, 10)}}, ""});
  add({"DER-B2-(sin x)^x", "B-variable-power", "value", "", pow(sin(x), x), x, {}, {{rat(7, 10)}}, ""});
  add({"DER-B3-2^x", "B-variable-power", "value", "", pow(number(2), x), x, {}, {{rat(-13, 10)}, {rat(3, 5)}}, ""});
  add({"DER-B4-x^(ln x)", "B-variable-power", "value", "", pow(x, log(x)), x, {}, {{rat(5, 2)}}, ""});
  add({"DER-B5-x^(-x)", "B-variable-power", "value", "", pow(x, negated(x)), x, {}, {{rat(14, 10)}}, ""});
  add({"DER-B6-(x^2+1)^x", "B-variable-power", "value", "", pow(sq_add1(x), x), x, {}, {{rat(9, 10)}}, ""});
  add({"DER-B7a-sqrt(x)", "B-variable-power", "value", "", sqrt(x), x, {}, {{rat(33, 10)}}, "ramo racional"});
  add({"DER-B7b-x^-1", "B-variable-power", "value", "", pow(x, number(-1)), x, {}, {{rat(22, 10)}}, ""});
  add({"DER-B7c-x^(2/3)", "B-variable-power", "value", "", pow(x, rational(2, 3)), x, {}, {{rat(8)}}, ""});
  add({"DER-B8-(x+1)^(x-1)", "B-variable-power", "value", "", pow(x + 1, x - 1), x, {}, {{rat(12, 10)}}, ""});
  add({"DER-B9-tan(x)^2", "B-variable-power", "value", "", pow(tan(x), 2LL), x, {}, {{rat(9, 10)}}, "cadeia catálogo+potência"});

  // ============ C — composição profunda >=3 níveis ============
  add({"DER-C1-sin(cos(tan x))", "C-composition-depth", "value", "", sin(cos(tan(x))), x, {}, {{rat(3, 10)}}, ""});
  add({"DER-C2-log(sin(exp x))", "C-composition-depth", "value", "", log(sin(exp(x))), x, {}, {{rat(-7, 10)}}, ""});
  add({"DER-C3-arctan(log(x+2))", "C-composition-depth", "value", "", arctan(log(x + 2)), x, {}, {{rat(8, 10)}}, ""});
  add({"DER-C4-sinh(cosh(tanh x))", "C-composition-depth", "value", "", sinh(cosh(tanh(x))), x, {}, {{rat(1, 2)}}, ""});
  add({"DER-C5-exp(sin(x^2+1))", "C-composition-depth", "value", "", exp(sin(pow(x, 2) + 1)), x, {}, {{rat(2, 5)}}, ""});
  add({"DER-C6-tanh(sinh(log(x+3)))", "C-composition-depth", "value", "", tanh(sinh(log(x + 3))), x, {}, {{rat(2, 5)}}, ""});
  add({"DER-C7-sec(x)^2", "C-composition-depth", "value", "", pow(sec(x), 2LL), x, {}, {{rat(3, 5)}}, "sugar DEC-06 via Pow chain"});
  add({"DER-C8-arcsin(tanh x)", "C-composition-depth", "value", "", arcsin(tanh(x)), x, {}, {{rat(3, 10)}}, ""});

  // ============ D — somas grandes ============
  {
    Expression s = number(0);
    for (long long k = 1; k <= 50; ++k) s = s + number(k) * pow(x, k);
    add({"DER-D1-sum-50-poly", "D-large-sums", "value", "", s, x, {}, {{rat(31, 100)}}, ""});
  }
  {
    Expression s = number(0);
    for (long long k = 1; k <= 30; ++k) s = s + sin(number(k) * x) * pow(number(k), number(-1));
    add({"DER-D2-sum-30-sin-over-k", "D-large-sums", "value", "", s, x, {}, {{rat(7, 10)}}, ""});
  }

  // ============ E — vizinhança honesta / gates estruturais ============
  add({"DER-E1-pi*x^2", "E-misc-absence", "value", "", pi() * pow(x, 2), x, {}, {{rat(11, 10)}}, ""});
  add({"DER-E2-e^x*x", "E-misc-absence", "value", "", exp(x) * x, x, {}, {{rat(1, 2)}}, ""});
  add({"DER-E3-abs(x*y)-nonzero-x", "E-misc-absence", "absent", "nonzero(x)", abs(x * y), x, {}, {},
       "diff_abs exige same_var(u,var): |x·y| cai em ausência mesmo com hipótese (diff_detail.cpp:179)"});
  add({"DER-E4-inactive-sin", "E-misc-absence", "absent", "", inactive(sin(x)), x, {}, {}, ""});
  add({"DER-E5-list-scalar", "E-misc-absence", "absent", "", list({x, x}), x, {}, {}, "pin XD1d"});
  {
    DerivativeVectorResult vr = derive_vector(list({x, sin(x), abs(x)}), x);
    std::string j = "{\"id\":\"DER-E6-vector-channel\",\"family\":\"E-misc-absence\",\"expect\":\"vector-blocked\"";
    j += ",\"engine\":{\"n\":" + std::to_string(vr.derivatives.size());
    j += ",\"blocked_at\":" + (vr.blocked_at ? std::to_string(*vr.blocked_at) : std::string("-1"));
    j += ",\"failure\":\"" + std::string(failure_kind_name(vr.failure)) + "\"}}";
    std::printf("%s\n", j.c_str());
  }
  add({"DER-E7-approx-leaf", "E-misc-absence", "record", "", approximate(Numeric(2.5)) * x, x, {}, {},
       "ilha Numeric: observamos se Mul colapsa ou deriva ausente"});
  add({"DER-E8-pos-infinity", "E-misc-absence", "absent", "", positive_infinity(), x, {}, {}, ""});

  // ============ F — ordens superiores e parciais mistas ============
  {
    Expression f1 = sin(2 * x + 1);
    add({"DER-F1-order2-sin(2x+1)", "F-orders", "value", "", f1, x, {}, {{rat(3, 10)}},
         res_json(differentiate(f1, x, 2LL)), "op order=2; esperado -4sin(2x+1)"});
  }
  {
    Expression f2 = pow(x, 5) - 2 * pow(x, 2) + 7;
    add({"DER-F2-order3-poly", "F-orders", "value", "", f2, x, {}, {{rat(7, 10)}},
         res_json(differentiate(f2, x, 3LL)), "order=3; esperado 60x"});
  }
  {
    Expression f3 = exp(3 * x);
    add({"DER-F3-order4-exp(3x)", "F-orders", "value", "", f3, x, {}, {{rat(1, 5)}},
         res_json(differentiate(f3, x, 4LL)), "order=4; esperado 81exp(3x)"});
  }
  {
    Expression fxy = pow(x, 2) * pow(y, 3);
    Expression d1 = differentiate(fxy, std::initializer_list<DiffVar>{diff_var(x, number(2)), diff_var(y, number(1))});
    Expression d2 = differentiate(fxy, std::initializer_list<DiffVar>{diff_var(y, number(1)), diff_var(x, number(2))});
    add({"DER-F4-mixed-partial-xy", "F-orders", "exact-num", "", fxy, x, {x, y}, {{rat(13, 10), rat(-7, 10)}},
         res_json(std::move(d1)), "D[{x,2},{y,1}]: duas em x -> 2y^3, uma em y -> 6y^2; golden 147/50 em y=-7/10"});
    add({"DER-F4b-mixed-swapped", "F-orders", "exact-num", "", fxy, x, {x, y}, {{rat(13, 10), rat(-7, 10)}},
         res_json(std::move(d2)), "ordem invertida deve dar MESMO valor (Clairaut polinomial)"});
  }
  {
    auto d5 = differentiate(sq_add1(x), std::initializer_list<DiffVar>{diff_var(x, rational(1, 2))});
    add({"DER-F5-fractional-order", "F-orders", "absent", "", sq_add1(x), x, {}, {}, {},
         "DiffVar{x,1/2}: ausência honesta (não há prova de integralidade)"});
    auto cc = cases.back();
    cc.engine = res_json(std::move(d5));
    cases.pop_back();
    emit(cc);
  }
  {
    bool rejected = false;
    try {
      differentiate(x, x, -1LL);
    } catch (...) {
      rejected = true;
    }
    std::printf("{\"id\":\"DER-F6-negative-order\",\"family\":\"F-orders\",\"expect\":\"reject\","
                "\"engine\":{\"rejected\":%s}}\n", rejected ? "true" : "false");
  }
  {
    Expression f7 = sq_add1(x);
    add({"DER-F7-order0-identity", "F-orders", "same", "", f7, x, {}, {}, {}, "ordem 0 devolve entrada"});
    auto cc = cases.back();
    cc.engine = res_json(differentiate(f7, x, 0LL));
    cases.pop_back();
    emit(cc);
  }
  {
    Expression f8 = sq_add1(x) / (x - 1);
    add({"DER-F8-order2-quotient", "F-orders", "value", "", f8, x, {}, {{rat(5, 2)}}, {}, "order2"});
    auto cc = cases.back();
    cc.engine = res_json(differentiate(f8, x, 2LL));
    cases.pop_back();
    emit(cc);
  }

  // ============ G — gates de catálogo (nativos fora das regras) ============
  add({"DER-G1-erf", "G-catalog-gates", "absent", "", make_fn(FnKind::Erf, {x}), x, {}, {}, ""});
  add({"DER-G2-gamma", "G-catalog-gates", "absent", "", gamma(x), x, {}, {}, ""});
  add({"DER-G3-floor", "G-catalog-gates", "absent", "", make_fn(FnKind::Floor, {x}), x, {}, {}, ""});
  add({"DER-G4-sign-native", "G-catalog-gates", "absent", "", make_fn(FnKind::Sign, {x}), x, {}, {},
       "mesmo Sign QUE diff_abs publica sob nonzero(x) — segunda aplicação ausente"});
  add({"DER-G5-abs-x-nohyp", "G-catalog-gates", "absent", "", abs(x), x, {}, {}, ""});
  add({"DER-G6-abs-x-nonzero", "G-catalog-gates", "value-sign", "nonzero(x)", abs(x), x, {},
       {{rat(4, 5)}, {rat(-3, 5)}}, "",
       "resultado sign(x): ±1 segundo o ponto"});
  add({"DER-G7-abs-x-positive", "G-catalog-gates", "one", "positive(x)", abs(x), x, {}, {}, ""});
  add({"DER-G8-abs-2x-nonzero", "G-catalog-gates", "absent", "nonzero(x)", abs(2 * x), x, {}, {},
       "NARROW: same_var(2x,x) falha → ausência embora sign(2x)*2=2sign(x) exista (CAL-S5-misc)"});
  add({"DER-G9-abs-x-times-x", "G-catalog-gates", "value", "nonzero(x)", abs(x) * x, x, {},
     {{rat(4, 5)}, {rat(-3, 5)}}, "",
     "produto ABSORVE: regra fator-a-fator dá sign(x)*x+|x| (=2|x| p/ x!=0) sem regra própria de sign"});
  add({"DER-G10-derivative-of-operator", "G-catalog-gates", "record", "", derivative_of(fx, {1, 2}), x, {}, {},
       "canal operador: orders={1,2}; observamos forma"});

  // ============ H — produto/quociente/potências compostas ============
  add({"DER-H1-quotient", "H-product-quotient", "value", "", sq_add1(x) / (x - 1), x, {}, {{rat(5, 2)}}, ""});
  add({"DER-H2-1/log(x)", "H-product-quotient", "value", "", pow(log(x), number(-1)), x, {}, {{rat(2)}}, ""});
  add({"DER-H3-x/tan(x)", "H-product-quotient", "value", "", x / tan(x), x, {}, {{rat(9, 10)}}, ""});
  {
    Expression a = symbol("a"), b = symbol("b");
    add({"DER-H4-(a+x)(b+x)", "H-product-quotient", "value", "", (a + x) * (b + x), x, {a, b, x},
         {{rat(13, 10), rat(-7, 10), rat(1, 2)}}, ""});
    add({"DER-H5-(x+a)/(x-a)", "H-product-quotient", "value", "", (x + a) / (x - a), x, {a, x},
         {{rat(13, 10), rat(1, 2)}}, ""});
  }
  add({"DER-H6-square-of-quotient", "H-product-quotient", "value", "", pow(sq_add1(x) / (x - 1), 2), x, {}, {{rat(5, 2)}}, ""});
  add({"DER-H7-triple-product", "H-product-quotient", "value", "", x * sin(x) * exp(x), x, {}, {{rat(3, 5)}}, ""});
  add({"DER-H8-(x+1)^-2", "H-product-quotient", "value", "", pow(x + 1, number(-2)), x, {}, {{rat(3, 10)}}, ""});

  auto hyp_for = [](const std::string& tag) {
    if (tag == "nonzero(x)") return assumptions({nonzero(X())});
    if (tag == "positive(x)") return assumptions({positive(X())});
    return Assumptions{};
 };

  for (Case c : cases) {
    if (!c.engine.empty() && c.engine[0] != '[' && c.engine[0] != 'n' && c.engine[0] != '{') {
      c.note = c.engine;
      c.engine.clear();
    }
    if (c.engine.empty()) {
      auto d = differentiate(c.f, c.v.is_null() ? X() : c.v, hyp_for(c.hyp));
      c.engine = res_json(std::move(d));
    }
    emit(c);
  }
  return 0;
}