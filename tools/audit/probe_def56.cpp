// probe_def56.cpp — MATRIZ BASE de 56 integrais definidas (spec do usuário, vereditos à mão).
// Worker 'matrizes-cruzadas' (posse única: tools/audit/, docs/reference/*).
// Uso: probe_def56.exe <definitas_56.jsonl> [--only ID]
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
Expression A() { return symbol("a"); }
Expression B() { return symbol("b"); }
Expression C() { return symbol("c"); }
Expression K() { return symbol("k"); }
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

void emit_def(const std::string& id, const std::string& expected, const Expression& f,
              const Expression& lo, const Expression& hi, bool principal_value = false) {
  IntegrateOptions options = no_const();
  options.principal_value = principal_value;
  const IntegrationResult r = integrate_definite(f, IteratedRange{X(), lo, hi}, options);
  std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"integrate_definite\","
              "\"measured\":\"%s\"}\n",
              id.c_str(), expected.c_str(), int_status(r).c_str());
}

bool has_free_symbol(const Expression& e, const std::string& name) {
  if (e.is_null()) return false;
  if (e.type() == NodeType::Symbol && std::string(e.symbol_identity().text()) == name) return true;
  for (const Expression& arg : e.args())
    if (has_free_symbol(arg, name)) return true;
  return false;
}

// def56-41: variável de integração igual ao símbolo externo NÃO pode contaminar o resultado.
void capture_check() {
  const IntegrationResult r =
      integrate_definite(pow(X(), 2), IteratedRange{X(), number(0), number(1)}, no_const());
  const bool contaminated = r.resolved() && has_free_symbol(r.value, "x");
  std::printf("{\"id\":\"def56-41\",\"expected\":\"CALCULA\",\"stage\":\"captura-variavel\","
              "\"measured\":\"%s\",\"contaminado\":%s}\n",
              int_status(r).c_str(), contaminated ? "true" : "false");
}

// def56-49/cross39-37: concordância simbólica×numérica com tolerância EXPLÍCITA 1e-7.
void cross_numeric() {
  struct Case { const char* id; Expression f; long long lo; long long hi; };
  const std::vector<Case> cases{
      {"def56-01", number(1), 0, 1},           {"def56-02", X(), 0, 1},
      {"def56-03", pow(X(), 2), 0, 2},         {"def56-06", make_add({make_mul({number(2), X()}), number(1)}), 1, 3},
      {"def56-13", pow(X(), -2), 1, 2},        {"def56-31", pow(make_add({X(), number(1)}), -2), 0, 1}};
  int ok = 0, mismatch = 0, absent = 0;
  for (const Case& cs : cases) {
    const IntegrationResult sym =
        integrate_definite(cs.f, IteratedRange{X(), number(cs.lo), number(cs.hi)}, no_const());
    const NIntegrationResult num =
        nintegrate(cs.f, {IteratedRange{X(), number(cs.lo), number(cs.hi)}});
    const auto sv = sym.resolved() ? sym.value.try_rational() : std::nullopt;
    const auto nv = trusted_value(num.value);
    if (!sv.has_value() || !nv.has_value()) {
      ++absent;
      continue;
    }
    // Janela ±1e-7 exata em Rational: |s − n| <= 1e-7 (cross-multiply sem double).
    const auto diff = Rational(sv->numerator() * nv->denominator() - nv->numerator() * sv->denominator(),
                               sv->denominator() * nv->denominator());
    const Rational tol(1, 10000000);
    // Janela ±tol via duas comparações (Rational não tem operator- público; numeração direta).
    const bool within = (diff.numerator() * tol.denominator() >= -tol.numerator() * diff.denominator()) &&
                        (diff.numerator() * tol.denominator() <= tol.numerator() * diff.denominator());
    within ? ++ok : ++mismatch;
  }
  std::printf("{\"id\":\"def56-49\",\"expected\":\"CALCULA\",\"stage\":\"cross-numeric-tol1e-7\","
              "\"casos\":%zu,\"concordam\":%d,\"divergem\":%d,\"ausentes\":%d}\n",
              cases.size(), ok, mismatch, absent);
}

Expression addv_ratio_sq();
bool is_zero_exact(const Expression& e);

// def56-43: inversão ∫ₐᵇf = −∫ᵇₐf em pares concretos; soma deve ser EXATAMENTE 0 em Q.
void inversion_check() {
  const std::vector<Expression> fam{number(1),     X(),                 pow(X(), 2),
                                    pow(X(), 3),   make_add({X(), number(1)}),
                                    pow(addv_ratio_sq(), -1), sin(X()), cos(X())};
  int ok = 0, absent = 0, violation = 0;
  for (const Expression& f : fam) {
    const IntegrationResult d1 =
        integrate_definite(f, IteratedRange{X(), number(1), number(2)}, no_const());
    const IntegrationResult d2 =
        integrate_definite(f, IteratedRange{X(), number(2), number(1)}, no_const());
    if (!d1.resolved() || !d2.resolved()) {
      ++absent;
    } else if (is_zero_exact(make_add({d1.value, d2.value}))) {
      ++ok;
    } else {
      ++violation;
    }
  }
  std::printf("{\"id\":\"def56-43\",\"expected\":\"CALCULA\",\"stage\":\"property-inversao\","
              "\"familia\":%zu,\"ok\":%d,\"ausente\":%d,\"violacao\":%d}\n",
              fam.size(), ok, absent, violation);
}

Expression addv_ratio_sq() { return make_add({pow(X(), 2), number(1)}); }

bool is_zero_exact(const Expression& e) {
  const auto r = expand(e).try_rational();
  if (r.has_value()) return r->is_zero();
  return equivalent(expand(e), number(0));
}

// def56-42/44/45/46/47/48: propriedades com valores concretos verificáveis À MÃO.
void properties_block() {
  // 42 linearidade: ∫₀¹(x + x²) = 1/2 + 1/3 = 5/6; ∫₀¹3x² = 1 = 3·(1/3).
  const IntegrationResult lin = integrate_definite(
      make_add({X(), pow(X(), 2)}), IteratedRange{X(), number(0), number(1)}, no_const());
  const IntegrationResult sc = integrate_definite(
      make_mul({number(3), pow(X(), 2)}), IteratedRange{X(), number(0), number(1)}, no_const());
  std::printf("{\"id\":\"def56-42\",\"stage\":\"linearidade\",\"soma\":\"%s\",\"escalar\":\"%s\"}\n",
              int_status(lin).c_str(), int_status(sc).c_str());
  // 44 aditividade: ∫₀³x² = 9 = ∫₀¹(1/3) + ∫₁³(26/3); polo: 1/x²[-1,1] dividido em 0.
  const IntegrationResult whole =
      integrate_definite(pow(X(), 2), IteratedRange{X(), number(0), number(3)}, no_const());
  const IntegrationResult p1 =
      integrate_definite(pow(X(), 2), IteratedRange{X(), number(0), number(1)}, no_const());
  const IntegrationResult p2 =
      integrate_definite(pow(X(), 2), IteratedRange{X(), number(1), number(3)}, no_const());
  const IntegrationResult pole_a =
      integrate_definite(pow(X(), -2), IteratedRange{X(), number(-1), number(0)}, no_const());
  const IntegrationResult pole_b =
      integrate_definite(pow(X(), -2), IteratedRange{X(), number(0), number(1)}, no_const());
  std::printf("{\"id\":\"def56-44\",\"stage\":\"aditividade\",\"inteiro\":\"%s\",\"parte1\":\"%s\","
              "\"parte2\":\"%s\",\"polo_esq\":\"%s\",\"polo_dir\":\"%s\"}\n",
              int_status(whole).c_str(), int_status(p1).c_str(), int_status(p2).c_str(),
              int_status(pole_a).c_str(), int_status(pole_b).c_str());
  // 45 paridade: ímpar x³[−2,2]=0; par x²[−2,2]=16/3 = 2·∫₀²(8/3).
  const IntegrationResult odd =
      integrate_definite(pow(X(), 3), IteratedRange{X(), number(-2), number(2)}, no_const());
  const IntegrationResult even =
      integrate_definite(pow(X(), 2), IteratedRange{X(), number(-2), number(2)}, no_const());
  const IntegrationResult half_even =
      integrate_definite(pow(X(), 2), IteratedRange{X(), number(0), number(2)}, no_const());
  std::printf("{\"id\":\"def56-45\",\"stage\":\"paridade\",\"impar\":\"%s\",\"par\":\"%s\","
              "\"par_meade\":\"%s\"}\n",
              int_status(odd).c_str(), int_status(even).c_str(), int_status(half_even).c_str());
  // 46 monotonia: f=x² >= 0 => ∫₁²(7/3) >= 0 e ∫₁² <= ∫₁³(26/3).
  const IntegrationResult mono1 =
      integrate_definite(pow(X(), 2), IteratedRange{X(), number(1), number(2)}, no_const());
  const IntegrationResult mono2 =
      integrate_definite(pow(X(), 2), IteratedRange{X(), number(1), number(3)}, no_const());
  std::printf("{\"id\":\"def56-46\",\"stage\":\"monotonia\",\"menor\":\"%s\",\"maior\":\"%s\"}\n",
              int_status(mono1).c_str(), int_status(mono2).c_str());
  // 47 ida-e-volta TFC: f=x³−x => f'=3x²−1; ∫₀²(3x²−1) = 6 = f(2)−f(0).
  const IntegrationResult trip = integrate_definite(
      make_add({make_mul({number(3), pow(X(), 2)}), number(-1)}),
      IteratedRange{X(), number(0), number(2)}, no_const());
  std::printf("{\"id\":\"def56-47\",\"stage\":\"tfc-idavolta\",\"integral_f_prima\":\"%s\","
              "\"esperado_a_mao\":\"closed/none/6\"}\n",
              int_status(trip).c_str());
  // 48 TFC senso direto: d/dx[primitiva de sen] ≡ sen.
  const IntegrationResult anti = integrate(sin(T()), T(), no_const());
  std::string tfc = "parado-no-interno";
  if (anti.resolved()) {
    const Expression fx = substitute(anti.value, T(), X());
    const Expression derivada = differentiate(fx, X());
    std::printf("{\"id\":\"def56-48\",\"stage\":\"tfc-direta\",\"primitiva\":\"%s\","
                "\"derivada\":\"%s\",\"equiv_sin\":%s}\n",
                int_status(anti).c_str(), val(derivada).c_str(),
                equivalent(derivada, sin(X())) ? "true" : "false");
    return;
  }
  std::printf("{\"id\":\"def56-48\",\"stage\":\"tfc-direta\",\"primitiva\":\"%s\"}\n",
              int_status(anti).c_str());
  (void)tfc;
}

void run(const std::string& id, const std::string& expected) {
  const Expression two_pi = make_mul({pi(), number(2)});
  const auto pi_h = make_mul({pi(), rational(1, 2)});
  const auto pi_q = make_mul({pi(), rational(1, 4)});
  if (id == "def56-01") emit_def(id, expected, number(1), number(0), number(1));
  else if (id == "def56-02") emit_def(id, expected, X(), number(0), number(1));
  else if (id == "def56-03") emit_def(id, expected, pow(X(), 2), number(0), number(2));
  else if (id == "def56-04") emit_def(id, expected, pow(X(), 2), number(-1), number(1));
  else if (id == "def56-05") emit_def(id, expected, pow(X(), 3), number(-1), number(1));
  else if (id == "def56-06")
    emit_def(id, expected, make_add({make_mul({number(2), X()}), number(1)}), number(1), number(3));
  else if (id == "def56-07")
    emit_def(id, expected, make_add({pow(X(), 3), make_mul({number(-1), X()})}), number(0), number(1));
  else if (id == "def56-08")
    emit_def(id, expected, pow(make_add({number(1), make_mul({number(-1), X()})}), 3), number(0),
             number(1));
  else if (id == "def56-09") emit_def(id, expected, pow(X(), 5), number(2), number(2));
  else if (id == "def56-10") emit_def(id, expected, X(), number(3), number(1));
  else if (id == "def56-11") emit_def(id, expected, sqrt(X()), number(1), number(4));
  else if (id == "def56-12") emit_def(id, expected, pow(X(), rational(1, 3)), number(0), number(1));
  else if (id == "def56-13") emit_def(id, expected, pow(X(), -2), number(1), number(2));
  else if (id == "def56-14") emit_def(id, expected, one_over(X()), number(1), number(2));
  else if (id == "def56-15") emit_def(id, expected, one_over(X()), number(1), euler());
  else if (id == "def56-16") emit_def(id, expected, exp(X()), number(0), number(1));
  else if (id == "def56-17") emit_def(id, expected, exp(make_mul({number(2), X()})), number(0), number(1));
  else if (id == "def56-18") emit_def(id, expected, exp(make_mul({log(number(2)), X()})), number(0), number(1));
  else if (id == "def56-19") emit_def(id, expected, log(X()), number(1), euler());
  else if (id == "def56-20") emit_def(id, expected, make_mul({X(), exp(X())}), number(0), number(1));
  else if (id == "def56-21")
    emit_def(id, expected, make_mul({number(2), X(), exp(make_pow(X(), number(2)))}), number(0),
             number(1));
  else if (id == "def56-22") emit_def(id, expected, sin(X()), number(0), pi());
  else if (id == "def56-23") emit_def(id, expected, cos(X()), number(0), pi_h);
  else if (id == "def56-24") emit_def(id, expected, sin(X()), number(0), two_pi);
  else if (id == "def56-25") emit_def(id, expected, make_pow(sin(X()), number(2)), number(0), pi());
  else if (id == "def56-26") emit_def(id, expected, tan(X()), number(0), pi_q);
  else if (id == "def56-27")
    emit_def(id, expected, one_over(make_add({number(1), pow(X(), 2)})), number(0), number(1));
  else if (id == "def56-28")
    emit_def(id, expected, one_over(sqrt(make_add({number(1), make_mul({number(-1), pow(X(), 2)})}))),
             number(0), rational(1, 2));
  else if (id == "def56-29")
    emit_def(id, expected, one_over(make_add({pow(X(), 2), number(-1)})), number(2), number(3));
  else if (id == "def56-30")
    emit_def(id, expected, X() / make_add({pow(X(), 2), number(1)}), number(0), number(1));
  else if (id == "def56-31")
    emit_def(id, expected, pow(make_add({X(), number(1)}), -2), number(0), number(1));
  else if (id == "def56-32") emit_def(id, expected, abs(X()), number(-1), number(1));
  else if (id == "def56-33")
    emit_def(id, expected, abs(make_add({X(), number(-1)})), number(0), number(2));
  else if (id == "def56-34") {
    const IntegrationResult anti = integrate(T(), T(), no_const());
    std::printf("{\"id\":\"def56-34\",\"expected\":\"CALCULA\",\"stage\":\"borda-simbolica\","
                "\"primitiva\":\"%s\",\"forma_em_x\":\"%s\"}\n",
                int_status(anti).c_str(),
                anti.resolved() ? val(substitute(anti.value, T(), X())).c_str() : "<null>");
  } else if (id == "def56-35") emit_def(id, expected, X(), A(), B());
  else if (id == "def56-36") emit_def(id, expected, C(), A(), B());
  else if (id == "def56-37") emit_def(id, expected, one_over(X()), number(1), A());
  else if (id == "def56-38")
    emit_def(id, expected, sin(make_mul({K(), X()})), number(0), pi());
  else if (id == "def56-39a") {
    // Renomear: variável de integração 't' com faixas NA MESMA variável.
    const IntegrationResult r =
        integrate_definite(make_pow(T(), number(2)), IteratedRange{T(), number(0), number(1)},
                           no_const());
    std::printf("{\"id\":\"def56-39a\",\"expected\":\"CALCULA\",\"stage\":\"rename-t\","
                "\"measured\":\"%s\"}\n", int_status(r).c_str());
  } else if (id == "def56-39b") {
    const Expression u = symbol("u");
    const IntegrationResult r =
        integrate_definite(make_pow(u, number(2)), IteratedRange{u, number(0), number(1)}, no_const());
    std::printf("{\"id\":\"def56-39b\",\"expected\":\"CALCULA\",\"stage\":\"rename-u\","
                "\"measured\":\"%s\"}\n", int_status(r).c_str());
  } else if (id == "def56-40a")
    emit_def(id, expected, make_add({pow(X(), 2), number(1)}), number(0), number(1));
  else if (id == "def56-40b")
    emit_def(id, expected, make_add({number(1), pow(X(), 2)}), number(0), number(1));
  else if (id == "def56-41") capture_check();
  else if (id == "def56-42" || id == "def56-44" || id == "def56-45" || id == "def56-46" ||
           id == "def56-47" || id == "def56-48")
    properties_block();
  else if (id == "def56-43") inversion_check();
  else if (id == "def56-49") cross_numeric();
  else if (id == "def56-50") emit_def(id, expected, pow(X(), -2), number(-1), number(1));
  else if (id == "def56-51") emit_def(id, expected, one_over(X()), number(0), number(1));
  else if (id == "def56-52") emit_def(id, expected, one_over(X()), number(-1), number(1), true);
  else if (id == "def56-53") emit_def(id, expected, sqrt(X()), number(-1), number(0));
  else if (id == "def56-54") emit_def(id, expected, log(X()), number(-1), number(1));
  else if (id == "def56-55") emit_def(id, expected, tan(X()), number(0), pi());
  else if (id == "def56-56")
    emit_def(id, expected, one_over(make_add({X(), rational(-3, 2)})), number(1), number(2));
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    std::printf("uso: probe_def56.exe <jsonl> [--only ID]\n");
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