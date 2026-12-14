// probe_audit.cpp — auditoria PARAMÉTRICA da SymMath: comportamento observável sob símbolos
// além da incógnita 'x'. Ferramenta de desenvolvimento: fora do build da biblioteca.
//
// MODO DE USO: g++ -fsyntax-only -std=c++17 -I include probe_audit.cpp   (só checagem de sintaxe;
// o binário é compilado/rodado pela missão, não por este arquivo).
//
// REGRAS DE OUTPUT: cada caso imprime UMA linha
//     CASE | <familia> | <descrição curta> | <resultado observável>
// usando somente retornos ESTRUTURADOS (status/failure/nullopt/null/containers). Sem try/catch:
// neste projeto entrada inválida passa por core/trap.hpp (`reject`) e lança em builds padrão ou
// faz TRAP sem unwind sob SYMMATH_NO_EXCEPTIONS (ver tests/harness.hpp EXPECT_REJECT) — logo este
// probe evita deliberadamente chamadas com entrada potencialmente inválida (ex.: dimensões erradas
// em matmul) e cobre apenas superfícies que DEVOLVERAM estruturado, seja sucesso seja ausência.
//
// Fontes das headers usadas (todas incluídas via symmath/symmath.hpp):
//   * core/expression.hpp ......... symbol/pow/exp/log/mul/add/cond_equal/custom_function/format
//   * core/format.hpp ............. format(Expression|Assumptions) — única fronteira textual
//   * core/failure.hpp ............ FailureKind {None,NotSupported,InvalidArgument,ResourceLimit}
//   * core/assumptions.hpp ........ Assumptions, nonzero(), real()/positive()
//   * core/trap.hpp ............... reject(): lança ou trap; motivo de NÃO usar try/catch aqui
//   * core/equivalence.hpp ........ equivalent(l, r [, assumptions])
//   * algebra/factor.hpp .......... factor, factor_list, factor_terms(_list)
//   * algebra/polynomial.hpp ...... degree(DegreeResult), coefficient, polynomial_gcd
//   * calculus/integrate.hpp ...... IntegrationResult {value,status,failure,conditions}
//   * calculus/differentiate.hpp .. differentiate(f, var)
//   * calculus/limit.hpp .......... limit, limit_point, LimitResult {value,status}
//   * calculus/series.hpp ......... series(f, x, order, point), SeriesData
//   * solver/solve.hpp ............ solve(equations, unknowns), SolutionSet {solutions,status,failure}
//   * linalg/matrix.hpp ........... Matrix::from_rows, matmul, trace, to_expression
//   * linalg/solve.hpp ............ linear_solve, inverse, determinant (Matriz simbólica)
//   * numeric/value.hpp ........... Approximation/NumericStatus/BoundKind (rastreamento de erro)
//   * numeric/roots.hpp ........... nroots, find_root, RootsResult/FindRootResult
//   * numeric/optimize.hpp ........ find_minimum, OptimizationResult
//   * numeric/ode.hpp ............. OdeSystem/OdeRange/ode_solve_numeric, OdeSolution
// Estilo de construção de AST follow tools/gr_probe.cpp e tests/*_test.cpp..
// (solver_solve_test.cpp: solve({cond_equal(p, 0)}, {X()}); numeric_solver_test.cpp: OdeSystem
//  com derivative_term/custom_function; gr_probe.cpp: IntegrateOptions.constants=None.)

#include "symmath/symmath.hpp"

#include "internal/poly_canon.hpp"
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

using namespace symmath;

namespace {

// --- fábricas curtas ---------------------------------------------------------

Expression X() { return symbol("x"); }
Expression A() { return symbol("a"); }   // parâmetro-símbolo além da incógnita
Expression B() { return symbol("b"); }

// Expressões comuns reutilizadas nos casos.
Expression sq(const Expression& e) { return pow(e, static_cast<long long>(2)); }
Expression x_minus_a_squared() { return sq(X()) - sq(A()); }          // x² − a²
Expression quad_param() { return A() * sq(X()) + B() * X(); }         // a·x² + b·x

// Impressão defensiva: null estrutural tem marca própria (ausência visível na evidência).
std::string show(const Expression& e) { return e.is_null() ? std::string("<null>") : format(e); }

std::string show_all(const std::vector<Expression>& items) {
  std::ostringstream os;
  for (std::size_t i = 0; i < items.size(); ++i) {
    if (i != 0) os << ", ";
    os << show(items[i]);
  }
  return items.empty() ? std::string("<empty>") : os.str();
}

// Nomes tipados dos enums estruturados — só diagnostico, já previsto nas headers.
std::string nm(FailureKind v)        { return failure_kind_name(v); }
std::string nm(IntegrationStatus v)  { return integration_status_name(v); }
std::string nm(LimitStatus v)        { return limit_status_name(v); }
std::string nm(MatrixStatus v)       { return matrix_status_name(v); }
std::string nm(Consistency v)        { return consistency_name(v); }
std::string nm(SolveStatus v)        { return solve_status_name(v); }
static std::string fmt_rat(const symmath::Rational& r) {
  return symmath::format(symmath::canon_rat_expr(r));
}

std::string nm(NumericStatus v)      { return numeric_status_name(v); }
std::string nm(BoundKind v)          { return bound_kind_name(v); }

// --- descrições por tipo de resultado ----------------------------------------

std::string desc_degree(const DegreeResult& d) {
  std::ostringstream os;
  os << "is_poly=" << d.is_polynomial << " is_zero=" << d.is_zero << " degree=" << d.degree;
  return os.str();
}

std::string desc_integration(const IntegrationResult& r) {
  std::ostringstream os;
  os << "status=" << nm(r.status) << " failure=" << nm(r.failure)
     << " resolved=" << r.resolved() << " value=" << show(r.value)
     << " conditions=" << r.conditions.size();
  return os.str();
}

std::string desc_linear_solution(const LinearSolution& sol) {
  std::ostringstream os;
  os << "consistency=" << nm(sol.consistency) << " failure=" << nm(sol.failure)
     << " rank=" << sol.rank << " null_space=" << sol.null_space.size()
     << " unique=" << sol.unique() << " conditions=" << show(sol.conditions)
     << " particular=";
  if (sol.particular.empty()) {
    os << "<empty>";
  } else {
    for (const auto& entry : sol.particular) os << show(entry) << " ";
  }
  return os.str();
}

std::string desc_inverse(const InverseResult& r) {
  std::ostringstream os;
  os << "status=" << nm(r.status) << " failure=" << nm(r.failure)
     << " conditions=" << show(r.conditions) << " value=" << format(to_expression(r.value));
  return os.str();
}

std::string desc_det(const DetResult& r) {
  std::ostringstream os;
  os << "failure=" << nm(r.failure) << " value=" << show(r.value);
  return os.str();
}

std::string desc_solution_set(const SolutionSet& set) {
  std::ostringstream os;
  os << "size=" << set.size() << " status=" << nm(set.status) << " failure=" << nm(set.failure)
     << " proven_empty=" << set.proven_empty() << " conditions=" << set.conditions.size();
  if (!set.empty()) {
    os << " first=[";
    for (const auto& rep : set.solutions.front()) {
      os << show(rep.from) << "=" << show(rep.to) << ", ";
    }
    os << "]";
  }
  return os.str();
}

std::string desc_limit(const LimitResult& r) {
  std::ostringstream os;
  os << "status=" << nm(r.status) << " failure=" << nm(r.failure)
     << " value=" << show(r.value) << " conditions=" << r.conditions.size();
  return os.str();
}

std::string desc_series(const SeriesData& data) {
  std::ostringstream os;
  os << "order=" << data.order << " point=" << show(data.expansion_point)
     << " expr=" << show(data.expression);
  return os.str();
}

std::string desc_roots(const RootsResult& r) {
  std::ostringstream os;
  os << "complete=" << r.complete << " status=" << nm(r.status) << " failure=" << nm(r.failure)
     << " roots=" << r.roots.size();
  if (!r.roots.empty()) {
    const auto& root = r.roots.front();  // primeira raiz (parte real + cota)
    os << " first=" << fmt_rat(root.re.value) << "+-" << fmt_rat(root.re.error)
       << "(" << nm(root.re.bound) << ")";
  }
  return os.str();
}

std::string desc_find_root(const FindRootResult& r) {
  std::ostringstream os;
  os << "status=" << nm(r.status) << " failure=" << nm(r.failure)
     << " iterations=" << r.iterations << " evaluations=" << r.evaluations
     << " point=" << r.point.size();
  return os.str();
}

std::string desc_optimization(const OptimizationResult& r) {
  std::ostringstream os;
  os << "scope=" << optimization_scope_name(r.scope) << " status=" << nm(r.status)
     << " failure=" << nm(r.failure) << " value=" << fmt_rat(r.value.value) << "+-"
     << fmt_rat(r.value.error) << " (" << nm(r.value.bound) << ")" << " point=" << r.point.size();
  return os.str();
}

std::string desc_ode(const OdeSolution& sol) {
  std::ostringstream os;
  os << "status=" << nm(sol.status) << " failure=" << nm(sol.failure)
     << " branches=" << sol.branches.size() << " reached=" << fmt_rat(sol.reached)
     << " steps=" << sol.steps;
  return os.str();
}

}  // namespace

// Macro própria: família | descrição | observação (linha única, sem exceção envolvida).
#define CASE(family, description, observation) \
  std::printf("CASE | %s | %s | %s\n", family, description, (observation).c_str())

int main() {
  // ---- família a) factor / polinômios com coeficiente-símbolo ------------------
  CASE("factor", "factor(x^2-a^2)", show(factor(x_minus_a_squared())));
  CASE("factor", "factor(a*x+b)", show(factor(A() * X() + B())));
  {
    const std::vector<FactorEntry> entries = factor_list(x_minus_a_squared());
    std::ostringstream os;
    os << entries.size() << " fator(es):";
    for (const auto& entry : entries) os << " (" << show(entry.base) << ")^" << entry.exponent;
    CASE("factor", "factor_list(x^2-a^2)", os.str());
  }
  CASE("factor", "polynomial_gcd(x^2-a^2, x-a)",
       show(polynomial_gcd(x_minus_a_squared(), X() - A())));
  CASE("factor", "degree(a*x^2+b*x, x)", desc_degree(degree(quad_param(), X())));
  CASE("factor", "coefficient(a*x^2+b*x, x) sem ordem",
       show(coefficient(quad_param(), X())));
  CASE("factor", "coefficient(a*x^2+b*x, x, 1)",
       show(coefficient(quad_param(), X(), 1)));

  // ---- família b) integrate sob parâmetros ------------------------------------
  {
    IntegrateOptions options;               // ConstantPolicy::None: sem "+C" poluindo a evidência
    options.constants = ConstantPolicy::None;
    CASE("integrate", "int 1/(x^2-a^2) dx",
         desc_integration(integrate(number(1) / (sq(X()) - sq(A())), X(), options)));
    CASE("integrate", "int 2*a*x/(x^2+a^2) dx (row_log_ratio parametrico)",
         desc_integration(integrate(number(2) * A() * X() / (sq(X()) + sq(A())), X(), options)));
    CASE("integrate", "int ln(x^2-a^2) dx (caso-gatilho)",
         desc_integration(integrate(log(x_minus_a_squared()), X(), options)));
    CASE("integrate", "int exp(a*x) dx (composite/LIATE com parametro)",
         desc_integration(integrate(exp(A() * X()), X(), options)));
    CASE("integrate", "int x/(x+a) dx",
         desc_integration(integrate(X() / (X() + A()), X(), options)));
  }

  // ---- família c) linalg com entradas expressao nao-racionais -----------------
  {
    const Matrix m = Matrix::from_rows({{A(), number(1)}, {number(0), B()}});
    CASE("linalg", "matmul([[a,1],[0,b]], mesma matriz)",
         format(to_expression(matmul(m, m))));
    CASE("linalg", "linear_solve([[a,1],[0,b]], [1,2])",
         desc_linear_solution(linear_solve(m, {number(1), number(2)})));
    CASE("linalg", "inverse([[a,1],[0,b]])", desc_inverse(inverse(m)));
    CASE("linalg", "determinant([[a,1],[0,b]])", desc_det(determinant(m)));
  }

  // ---- família d) solve com a,b,c simbolos ------------------------------------
  {
    const SolutionSet quad = solve({cond_equal(quad_param(), number(0))}, {X()});
    CASE("solve", "a*x^2+b*x=0 (a,b simbolos)", desc_solution_set(quad));
    const SolutionSet lin = solve({cond_equal(number(2) * X() + A(), number(0))}, {X()});
    CASE("solve", "2*x+a=0 (linear parametrica)", desc_solution_set(lin));
  }

  // ---- família e) limit / series em ponto parametrico --------------------------
  CASE("limit", "limit((x^2-a^2)/(x-a), x->a)",
       desc_limit(limit((sq(X()) - sq(A())) / (X() - A()), limit_point(X(), A()))));
  CASE("limit-series", "series(ln(x^2-a^2), x, 3, a)",
       desc_series(series(log(x_minus_a_squared()), X(), 3, A())));

  // ---- família f) differentiate com parametro ---------------------------------
  CASE("differentiate", "d/dx (a*x^2)", show(differentiate(A() * sq(X()), X())));
  CASE("differentiate", "d/da (a*x^2)", show(differentiate(A() * sq(X()), A())));

  // ---- família g) nroots/find_root com entrada simbolica ----------------------
  CASE("numeric-roots", "nroots(x^2-a^2, x)", desc_roots(nroots(x_minus_a_squared(), X())));
  CASE("numeric-roots", "find_root(x^2-a^2, start=1)",
       desc_find_root(find_root({x_minus_a_squared()}, {StartPoint{X(), number(1)}})));

  // ---- família h) optimize / ode com objetivo-parametro -----------------------
  CASE("numeric-optimize-ode", "find_minimum(x^2-a*x, start=1)",
       desc_optimization(find_minimum(sq(X()) - A() * X(), {StartPoint{X(), number(1)}})));
  {
    // y' = a*y, y(0) = 1: RHS carrega o parametro 'a' dentro da funcao desconhecida.
    const Expression y = symbol("y");
    OdeSystem system;
    system.equations = {cond_equal(derivative_term(y, {1}),
                                   A() * custom_function(y.symbol_identity(), {X()}))};
    system.conditions = {cond_equal(custom_function(y.symbol_identity(), {number(0)}), number(1))};
    system.unknowns = {y};
    system.variable = X();
    CASE("numeric-optimize-ode", "ode_solve_numeric(y'=a*y, y(0)=1)",
         desc_ode(ode_solve_numeric(system, OdeRange{number(0), number(1)})));
  }

  // ---- família i) simplify / equivalent sob hypotheses ------------------------
  {
    const Expression target = sqrt(sq(X() - A()));
    CASE("simplify-equiv", "simplify(sqrt((x-a)^2)) sem hypotheses", show(simplify(target)));
    CASE("simplify-equiv", "simplify(sqrt((x-a)^2)) com nonzero(x-a)",
         show(simplify(target, assumptions({nonzero(X() - A())}))));
    const Expression left = number(1) / X() + number(1) / A();
    const Expression right = (A() + X()) / (X() * A());
    CASE("simplify-equiv", "equivalent(1/x+1/a, (a+x)/(x*a)) sem hypotheses",
         std::string(equivalent(left, right) ? "true" : "false"));
    CASE("simplify-equiv", "equivalent(1/x+1/a, (a+x)/(x*a)) com nonzero(x),nonzero(a)",
         std::string(equivalent(left, right, assumptions({nonzero(X()), nonzero(A())}))
                     ? "true" : "false"));
  }

  std::printf("probe_audit: fim\n");
  return 0;
}