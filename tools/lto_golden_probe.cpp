// Probe DEDICADO da missão LTO (Ponto 3): imprime as saídas numéricas douradas do SymMath em
// forma determinística e byte-comparável, para prova de identidade nolto-vs-LTO.
// Não faz parte da library nem dos testes — usa só API pública + stdio (fora do escopo NO_IO).
//   g++ -std=c++17 -Iinclude tools/lto_golden_probe.cpp <build>/libsymmath.a -o probe-<cfg>
// Diff das saídas entre builds = identidade byte-a-byte dos caminhos numéricos.
#include <symmath/symmath.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::numeric;

namespace {

Expression X() { return symbol("x"); }
Expression one() { return number(1); }

void print_rat(const char* tag, const Rational& r) {
  std::printf("%s=%s\n", tag, format(rational(r.numerator(), r.denominator())).c_str());
}

void print_approx(const char* tag, const Approximation& a) {
  print_rat(tag, a.value);
  const std::string err_tag = std::string(tag) + "_err";
  print_rat(err_tag.c_str(), a.error);
  std::printf("%s_bound=%d exact=%d\n", tag, static_cast<int>(a.bound),
              static_cast<int>(a.exact()));
}

void print_complex(const char* tag, const ComplexApproximation& c) {
  const std::string re_tag = std::string(tag) + "_re";
  const std::string im_tag = std::string(tag) + "_im";
  print_approx(re_tag.c_str(), c.re);
  print_approx(im_tag.c_str(), c.im);
}

void case_bissection() {
  // Bissection RIGOROSA: x^2-2 em [1,2] -> sqrt(2), cota exata por bisection rational.
  const Expression f = make_add({make_pow(X(), number(2)), number(-2)});
  const FindRootResult r = find_root_bracketed(f, X(), Rational(1), Rational(2));
  std::printf("bissection.status=%d failure=%d iterations=%lld evaluations=%lld points=%zu\n",
              static_cast<int>(r.status), static_cast<int>(r.failure), r.iterations,
              r.evaluations, r.point.size());
  for (size_t i = 0; i < r.point.size(); ++i) {
    char tag[64];
    std::snprintf(tag, sizeof(tag), "bissection.p%zu", i);
    print_complex(tag, r.point[i]);
  }
}

void case_bounded_roots() {
  // bounded_roots sobre x^3-x: raizes racionais exatas (cotas com BoundKind esperado).
  const Expression poly =
      make_add({make_pow(X(), number(3)), make_mul({number(-1), X()})});
  const std::vector<BoundedValue> values = bounded_roots({poly}, {X()});
  std::printf("bounded_roots.count=%zu\n", values.size());
  for (size_t i = 0; i < values.size(); ++i) {
    char tag[64];
    std::snprintf(tag, sizeof(tag), "bounded_roots.%zu", i);
    std::printf("%s.converged=%d failure=%d status=%d bound=%d\n", tag,
                static_cast<int>(values[i].converged), static_cast<int>(values[i].failure),
                static_cast<int>(values[i].status), static_cast<int>(values[i].bound));
    std::printf("%s.midpoint=%s lower=%s upper=%s\n", tag, format(values[i].midpoint).c_str(),
                format(values[i].lower).c_str(), format(values[i].upper).c_str());
  }
}

void case_definite_integral() {
  // Integral definida (quadratura adaptativa Simpson => Estimated; F10 nunca promovido).
  const Expression f = make_pow(X(), number(2));  // integral de x^2 em [0,1] = 1/3
  const BoundedValue v = definite_integral(f, X(), number(0), number(1));
  std::printf("defint.converged=%d failure=%d status=%d bound=%d\n",
              static_cast<int>(v.converged), static_cast<int>(v.failure),
              static_cast<int>(v.status), static_cast<int>(v.bound));
  std::printf("defint.midpoint=%s lower=%s upper=%s\n", format(v.midpoint).c_str(),
              format(v.lower).c_str(), format(v.upper).c_str());
}

OdeSystem exponential_system() {
  // y' = y, y(0) = 1 (mesma cena do golden test_ode_rk4).
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(y, {1}), custom_function(y.symbol_identity(), {X()}))};
  system.conditions = {cond_equal(custom_function(y.symbol_identity(), {number(0)}), one())};
  system.unknowns = {y};
  system.variable = X();
  return system;
}

void case_ode_rk4() {
  OdeOptions options;
  options.starting_step = Rational(1, 50);
  options.method = OdeMethod::ExplicitRungeKutta;
  const OdeSolution solution = ode_solve_numeric(exponential_system(), OdeRange{number(0), one()},
                                                 options);
  std::printf("rk4.status=%d failure=%d reached=%s steps=%lld evaluations=%lld branches=%zu\n",
              static_cast<int>(solution.status), static_cast<int>(solution.failure),
              format(rational(solution.reached.numerator(), solution.reached.denominator())).c_str(),
              solution.steps, solution.evaluations, solution.branches.size());
  if (!solution.branches.empty()) {
    std::printf("rk4.nodes=%zu\n", solution.branches[0].nodes.size());
    for (const Rational& point : {Rational(1), Rational(1, 2)}) {
      const Approximation at = interpolate(solution.branches[0], 0, point);
      std::printf("rk4.at(%s)=", format(rational(point.numerator(), point.denominator())).c_str());
      print_approx("rk4.val", at);
    }
  }
}

void case_nroots() {
  // nroots de x^2-2: raizes complexas aproximadas + completude provada (multiplicidades).
  const Expression poly = make_add({make_pow(X(), number(2)), number(-2)});
  const RootsResult r = nroots(poly, X());
  long long sum = 0;
  for (long long m : r.multiplicities) sum += m;
  std::printf("nroots.complete=%d status=%d failure=%d roots=%zu mult_sum=%lld\n",
              static_cast<int>(r.complete), static_cast<int>(r.status),
              static_cast<int>(r.failure), r.roots.size(), sum);
  for (size_t i = 0; i < r.roots.size(); ++i) {
    char tag[64];
    std::snprintf(tag, sizeof(tag), "nroots.root%zu", i);
    print_complex(tag, r.roots[i]);
  }
}

void case_symbolic_integrate() {
  // Caminho simbolico: integrate(x*cos x) + integrate(x/(x^2-1)) — forma canonica estavel.
  const Expression f1 = make_mul({X(), make_fn(FnKind::Cos, {X()})});
  const IntegrationResult i1 = integrate(f1, X());
  std::printf("integrate.xcos=%s status=%d failure=%d\n", format(i1.value).c_str(),
              static_cast<int>(i1.status), static_cast<int>(i1.failure));
  const Expression f2 = make_mul({X(), make_pow(make_add({make_pow(X(), number(2)), number(-1)}),
                                                number(-1))});
  const IntegrationResult i2 = integrate(f2, X());
  std::printf("integrate.x_div_x2m1=%s status=%d failure=%d\n", format(i2.value).c_str(),
              static_cast<int>(i2.status), static_cast<int>(i2.failure));
}

}  // namespace

int main() {
  case_bissection();
  case_bounded_roots();
  case_definite_integral();
  case_ode_rk4();
  case_nroots();
  case_symbolic_integrate();
  return 0;
}