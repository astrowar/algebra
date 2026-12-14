// probe_cross39.cpp — MATRIZ CROSS-DOMÍNIO 39 (limites × integrais × integrais definidas).
// Worker 'matrizes-cruzadas' (posse única: tools/audit/, docs/reference/cross_*, definitas/series irmãos).
// Uso: probe_cross39.exe <cross_dominio_39.jsonl> [--only ID]
// Uma linha JSON por caso: id + veredito esperado (do JSONL, spec do usuário) + medição do motor.
// Vereditos esperados são derivação à mão do USUÁRIO — nunca lookup no produto.
#include "symmath/symmath.hpp"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace symmath;

namespace {

Expression X() { return symbol("x"); }
Expression T() { return symbol("t"); }
Expression N() { return symbol("n"); }
Expression A() { return symbol("a"); }
Expression one_over(const Expression& e) { return number(1) / e; }

IntegrateOptions no_const() {
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  return options;
}

std::string field(const std::string& line, const std::string& key) {
  const std::string token = "\"" + key + "\":\"";
  const size_t start = line.find(token);
  if (start == std::string::npos) return "";
  const size_t from = start + token.size();
  const size_t end = line.find('"', from);
  return line.substr(from, end - from);
}

std::string val(const Expression& e) { return e.is_null() ? "<null>" : format(e); }

std::string int_status(const IntegrationResult& r) {
  std::ostringstream out;
  out << integration_status_name(r.status) << "/" << failure_kind_name(r.failure)
      << "/" << val(r.value) << "/cond=" << r.conditions.items().size();
  return out.str();
}

std::string lim_status(const LimitResult& r) {
  std::ostringstream out;
  out << limit_status_name(r.status) << "/" << failure_kind_name(r.failure) << "/" << val(r.value);
  return out.str();
}

LimitPoint pt(const Expression& var, const Expression& target,
              DirectionKind kind = DirectionKind::TwoSided) {
  return LimitPoint{var, target, Direction{kind}};
}

// §1: primitiva da integral interna + diferença formal nas bordas + quociente + limite.
void emit_limit_of_integral(const std::string& id, const std::string& expected,
                            const Expression& integrand, const Expression& lower,
                            const Expression& upper, const Expression& denom,
                            const LimitPoint& point, const Expression& extra = Expression()) {
  const IntegrationResult anti = integrate(integrand, T(), no_const());
  std::ostringstream inner;
  inner << int_status(anti);
  std::string outer = "pipeline-parado-no-estagio-interno";
  if (anti.resolved()) {
    const Expression fu = substitute(anti.value, T(), upper);
    const Expression fl = substitute(anti.value, T(), lower);
    Expression numer = make_add({fu, make_mul({number(-1), fl})});
    if (!extra.is_null()) numer = make_add({numer, extra});
    outer = lim_status(limit(numer / denom, point));
  }
  std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"integrale-limit\",\"inner\":\"%s\","
              "\"outer\":\"%s\"}\n",
              id.c_str(), expected.c_str(), inner.str().c_str(), outer.c_str());
}

void emit_def(const std::string& id, const std::string& expected, const Expression& f,
              const Expression& lo, const Expression& hi, bool principal_value = false,
              const char* note = "") {
  IntegrateOptions options = no_const();
  options.principal_value = principal_value;
  const IntegrationResult r = integrate_definite(f, IteratedRange{X(), lo, hi}, options);
  std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"integrate_definite\","
              "\"measured\":\"%s\",\"note\":\"%s\"}\n",
              id.c_str(), expected.c_str(), int_status(r).c_str(), note);
}

bool is_zero_exact(const Expression& e) {
  const auto r = expand(e).try_rational();
  if (r.has_value()) return r->is_zero();
  return equivalent(expand(e), number(0));
}

// cross39-35: ∫ₐᵇf + ∫ᵇₐf == 0 EXATO em Q quando ambos os lados resolvem.
void property_antisymmetry() {
  int ok = 0, absent = 0, violation = 0;
  const std::vector<Expression> fam{
      number(1),       X(),                  pow(X(), 2),        pow(X(), 3),
      pow(X(), -2),    make_add({X(), number(1)}), pow(make_add({X(), number(1)}), -1)};
  for (const Expression& f : fam) {
    const IntegrationResult d1 =
        integrate_definite(f, IteratedRange{X(), number(1), number(3)}, no_const());
    const IntegrationResult d2 =
        integrate_definite(f, IteratedRange{X(), number(3), number(1)}, no_const());
    if (!d1.resolved() || !d2.resolved()) {
      ++absent;
    } else if (is_zero_exact(make_add({d1.value, d2.value}))) {
      ++ok;
    } else {
      ++violation;
    }
  }
  std::printf("{\"id\":\"cross39-35\",\"expected\":\"CALCULA\",\"stage\":\"property_antisymmetry\","
              "\"familia\":7,\"ok\":%d,\"ausente\":%d,\"violacao\":%d}\n",
              ok, absent, violation);
}

void run(const std::string& id, const std::string& expected) {
  const Expression two_pi = make_mul({pi(), number(2)});
  if (id == "cross39-01")
    emit_limit_of_integral(id, expected, sin(T()), number(0), X(), pow(X(), 2), pt(X(), number(0)));
  else if (id == "cross39-02")
    emit_limit_of_integral(id, expected, make_add({exp(make_pow(T(), number(2))), number(-1)}), number(0), X(),
                           pow(X(), 3), pt(X(), number(0)));
  else if (id == "cross39-03")
    // (Int[0,x]cos(t²)dt − x)/x⁵: o termo extra −x entra via parâmetro extra do pipeline.
    emit_limit_of_integral(id, expected, cos(make_pow(T(), number(2))), number(0), X(), pow(X(), 5),
                           pt(X(), number(0)), make_mul({number(-1), X()}));
  else if (id == "cross39-04")
    emit_limit_of_integral(id, expected, exp(make_pow(T(), number(2))), number(1), X(),
                           make_add({X(), number(-1)}), pt(X(), number(1)));
  else if (id == "cross39-05-two")
    emit_limit_of_integral(id, expected, sin(sqrt(T())), number(0), make_pow(X(), number(2)), pow(X(), 3),
                           pt(X(), number(0)));
  else if (id == "cross39-05-above")
    emit_limit_of_integral(id, expected, sin(sqrt(T())), number(0), make_pow(X(), number(2)), pow(X(), 3),
                           pt(X(), number(0), DirectionKind::FromAbove));
  else if (id == "cross39-05-below")
    emit_limit_of_integral(id, expected, sin(sqrt(T())), number(0), make_pow(X(), number(2)), pow(X(), 3),
                           pt(X(), number(0), DirectionKind::FromBelow));
  else if (id == "cross39-06")
    emit_limit_of_integral(id, expected, sin(T()), number(0), X(), X(), pt(X(), positive_infinity()));
  else if (id == "cross39-07")
    emit_limit_of_integral(id, expected, sin(T()), number(0), X(), number(1),
                           pt(X(), positive_infinity()));
  else if (id == "cross39-08")
    emit_limit_of_integral(id, expected, log(T()), number(1), X(), make_mul({X(), log(X())}),
                           pt(X(), positive_infinity()));
  else if (id == "cross39-09")
    emit_limit_of_integral(id, expected, one_over(T()), X(), number(1), log(one_over(X())),
                           pt(X(), number(0), DirectionKind::FromAbove));
  else if (id == "cross39-10") emit_def(id, expected, pow(X(), -2), number(1), positive_infinity());
  else if (id == "cross39-11") emit_def(id, expected, pow(X(), -1), number(1), positive_infinity());
  else if (id == "cross39-12")
    emit_def(id, expected, pow(X(), rational(-1, 2)), number(0), number(1));
  else if (id == "cross39-13") emit_def(id, expected, pow(X(), -1), number(0), number(1));
  else if (id == "cross39-14") emit_def(id, expected, pow(X(), -2), number(-1), number(1));
  else if (id == "cross39-15") emit_def(id, expected, pow(X(), -1), number(-1), number(1), true);
  else if (id == "cross39-16a")
    emit_def(id, expected, exp(make_mul({number(-1), X()})), number(0), positive_infinity());
  else if (id == "cross39-16b")
    emit_def(id, expected, make_mul({X(), exp(make_mul({number(-1), X()}))}), number(0),
             positive_infinity());
  else if (id == "cross39-17") emit_def(id, expected, log(X()), number(0), number(1));
  else if (id == "cross39-18")
    emit_def(id, expected, one_over(make_add({number(1), pow(X(), 2)})), number(0),
             positive_infinity());
  else if (id == "cross39-19") emit_def(id, expected, tan(X()), number(0), two_pi);
  else if (id == "cross39-20")
    emit_def(id, expected, tan(X()), number(0), make_mul({pi(), rational(1, 3)}));
  else if (id == "cross39-21")
    emit_def(id, expected, one_over(make_add({number(2), sin(X())})), number(0), two_pi);
  else if (id == "cross39-22")
    emit_def(id, expected, sqrt(make_pow(sin(X()), number(2))), number(0), two_pi);
  else if (id == "cross39-23a") emit_def(id, expected, abs(X()), number(-1), number(2));
  else if (id == "cross39-23b")
    emit_def(id, expected, abs(make_add({X(), number(-1)})), number(0), number(2));
  else if (id == "cross39-24a")
    emit_def(id, expected, pow(X(), 3), make_mul({number(-1), A()}), A());
  else if (id == "cross39-24b")
    emit_def(id, expected, pow(X(), 2), make_mul({number(-1), A()}), A());
  else if (id == "cross39-25" || id == "cross39-26" || id == "cross39-27") {
    // Troca ordem com n paramétrico: medimos n CONCRETO grande (rota honesta sem canal n→∞).
    Expression fn;
    if (id == "cross39-25")
      fn = make_mul({N(), X(), exp(make_mul({make_mul({number(-1), N()}), pow(X(), 2)}))});
    else if (id == "cross39-26")
      fn = pow(X(), N());
    else
      fn = make_mul({N(), pow(X(), N())});
    const IntegrationResult big_n = integrate_definite(
        substitute(fn, N(), number(1000)), IteratedRange{X(), number(0), number(1)}, no_const());
    std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"limit_parametric-n1000\","
                "\"measured\":\"%s\",\"nota\":\"troca-de-ordem-daria-zero-em-25\"}\n",
                id.c_str(), expected.c_str(), int_status(big_n).c_str());
  } else if (id == "cross39-28") {
    const IntegrationResult a_small = integrate_definite(
        exp(make_mul({make_mul({number(-1), A()}), X()})),
        IteratedRange{X(), number(0), positive_infinity()}, no_const());
    std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"param-a-fixo\","
                "\"measured\":\"%s\",\"nota\":\"sem canal a->0+: medir 1/a formal\"}\n",
                id.c_str(), expected.c_str(), int_status(a_small).c_str());
  } else if (id == "cross39-29")
    emit_def(id, expected, exp(make_mul({make_mul({number(-1), A()}), X()})), number(0),
             positive_infinity());
  else if (id == "cross39-30") emit_def(id, expected, pow(X(), N()), number(0), A());
  else if (id == "cross39-31" || id == "cross39-32") {
    const Expression integrand = (id == "cross39-31") ? make_mul({T(), exp(T())}) : one_over(T());
    const IntegrationResult anti = integrate(integrand, T(), no_const());
    std::string d = "parado-no-estagio-interno";
    bool agree = false;
    if (anti.resolved()) {
      if (id == "cross39-31") {
        // TFC direta: d/dx F(x) deve ser f(x) = x e^x.
        const Expression fx = substitute(anti.value, T(), X());
        d = val(differentiate(fx, X()));
        agree = equivalent(differentiate(fx, X()), make_mul({X(), exp(X())}));
      } else {
        // Leibniz com DOIS limites variáveis: d/dx [F(x²) − F(x)] = 2x/x² − 1/x = 1/x.
        const Expression hi = substitute(anti.value, T(), make_pow(X(), number(2)));
        const Expression lo = substitute(anti.value, T(), X());
        const Expression leibniz = differentiate(make_add({hi, make_mul({number(-1), lo})}), X());
        d = val(leibniz);
        agree = equivalent(expand(leibniz), pow(X(), -1));
      }
    }
    std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"tfc-derivada\","
                "\"primitiva\":\"%s\",\"derivada\":\"%s\",\"equiv_objetivo\":%s}\n",
                id.c_str(), expected.c_str(), int_status(anti).c_str(), d.c_str(),
                agree ? "true" : "false");
  } else if (id == "cross39-33") {
    const IntegrationResult anti = integrate(make_pow(X(), A()), X(), no_const());
    std::string d = "parado-no-estagio-interno";
    if (anti.resolved()) d = val(differentiate(anti.value, A()));
    std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"derivada-sob-integral\","
                "\"primitiva\":\"%s\",\"derivada-a\":\"%s\"}\n",
                id.c_str(), expected.c_str(), int_status(anti).c_str(), d.c_str());
  } else if (id == "cross39-34")
    emit_def(id, expected, make_add({make_mul({number(3), pow(X(), 2)}), number(-1)}), A(), X());
  else if (id == "cross39-35")
    property_antisymmetry();
  else if (id == "cross39-ux2") {
    const IntegrationResult cond = integrate_definite(
        exp(make_mul({make_mul({number(-1), A()}), X()})),
        IteratedRange{X(), number(0), positive_infinity()}, no_const());
    const IntegrationResult casus =
        integrate_definite(pow(X(), N()), IteratedRange{X(), number(0), A()}, no_const());
    std::printf("{\"id\":\"%s\",\"stage\":\"usabilidade-condicao\",\"param_exp\":\"%s\","
                "\"param_pot\":\"%s\",\"needs_conditions\":%s}\n",
                id.c_str(), int_status(cond).c_str(), int_status(casus).c_str(),
                cond.needs_conditions() ? "true" : "false");
  }
  // Demais ids (36-39, ux1/3/4/5): cobertos por inspeção estrutural dos statuses acima + testes.
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    std::printf("uso: probe_cross39.exe <jsonl> [--only ID]\n");
    return 1;
  }
  std::string only;
  if (argc >= 4 && std::string(argv[2]) == "--only") only = argv[3];
  std::ifstream in(argv[1]);
  std::string line;
  while (std::getline(in, line)) {
    if (line.empty()) continue;
    const std::string id = field(line, "id");
    const std::string expected = field(line, "expected");
    if (!only.empty() && id != only) continue;
    run(id, expected);
  }
  return 0;
}